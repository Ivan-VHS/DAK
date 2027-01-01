package ai.duckos.beelzebub;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.channels.Channels;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.nio.file.FileVisitResult;
import java.nio.file.FileVisitOption;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.SimpleFileVisitor;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.time.Duration;
import java.util.EnumSet;
import java.util.HexFormat;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.concurrent.atomic.AtomicBoolean;

final class ScannerEngine {
    static final long MAX_FILE_BYTES = 1024L * 1024L * 1024L;
    static final long MAX_TOTAL_BYTES = 4L * 1024L * 1024L * 1024L;
    static final int MAX_FILES = 100_000;
    static final int MAX_VISITED_ENTRIES = 200_000;
    static final int MAX_DEPTH = 64;
    static final Duration MAX_SCAN_DURATION = Duration.ofMinutes(10);

    private static final int READ_BUFFER_BYTES = 64 * 1024;
    private static final int MAX_SCRIPT_SAMPLE_BYTES = 2 * 1024 * 1024;
    private static final byte[] EICAR = "X5O!P%@AP[4\\PZX54(P^)7CC)7}$EICAR-STANDARD-ANTIVIRUS-TEST-FILE!$H+H*"
            .getBytes(StandardCharsets.US_ASCII);
    private static final Set<String> SCRIPT_EXT = Set.of("ps1", "vbs", "js", "jse", "hta", "bat", "cmd", "sh", "py");
    private static final String[] TOKENS = {
            "downloadstring", "frombase64string", "invoke-expression", "iex(",
            "certutil -urlcache", "bitsadmin /transfer", "-windowstyle hidden", "powershell -enc",
            "encodedcommand", "/dev/tcp/", "curl | sh", "wget | sh"
    };

    interface Progress {
        void update(long files, long bytes, Path current);
    }

    record Limits(
            long maxFileBytes,
            long maxTotalBytes,
            int maxFiles,
            int maxVisitedEntries,
            int maxDepth,
            Duration maxDuration
    ) {
        Limits {
            if (maxFileBytes <= 0L || maxTotalBytes <= 0L || maxFiles <= 0
                    || maxVisitedEntries <= 0 || maxDepth <= 0 || maxDepth > 256
                    || maxDuration == null || maxDuration.isNegative()) {
                throw new IllegalArgumentException("Invalid BAV scan limits.");
            }
            maxDuration.toNanos();
        }

        static Limits defaults() {
            return new Limits(MAX_FILE_BYTES, MAX_TOTAL_BYTES, MAX_FILES,
                    MAX_VISITED_ENTRIES, MAX_DEPTH, MAX_SCAN_DURATION);
        }
    }

    private enum StopReason {
        CANCELLED,
        TIMEOUT,
        BYTE_LIMIT,
        FILE_LIMIT,
        ENTRY_LIMIT
    }

    private static final class ScanStopped extends IOException {
        private final StopReason reason;

        ScanStopped(StopReason reason) {
            super(reason.name());
            this.reason = reason;
        }

        StopReason reason() {
            return reason;
        }

        @Override
        public synchronized Throwable fillInStackTrace() {
            return this;
        }
    }

    private static final class ScanBudget {
        private final Limits limits;
        private final AtomicBoolean cancellation;
        private final long startedNanos = System.nanoTime();
        private final long maxDurationNanos;

        private long visitedEntries;
        private long filesScanned;
        private long bytesScanned;
        private long skipped;
        private long failures;
        private boolean cancelled;
        private boolean timedOut;
        private boolean budgetExceeded;
        private boolean stopped;

        ScanBudget(Limits limits, AtomicBoolean cancellation) {
            this.limits = limits;
            this.cancellation = cancellation;
            this.maxDurationNanos = limits.maxDuration().toNanos();
        }

        void checkpoint() throws ScanStopped {
            if (cancellation.get()) {
                throw new ScanStopped(StopReason.CANCELLED);
            }
            if (System.nanoTime() - startedNanos >= maxDurationNanos) {
                throw new ScanStopped(StopReason.TIMEOUT);
            }
        }

        void enterEntry() throws ScanStopped {
            checkpoint();
            if (visitedEntries >= limits.maxVisitedEntries()) {
                throw new ScanStopped(StopReason.ENTRY_LIMIT);
            }
            visitedEntries++;
        }

        void checkFileLimit() throws ScanStopped {
            checkpoint();
            if (filesScanned >= limits.maxFiles()) {
                throw new ScanStopped(StopReason.FILE_LIMIT);
            }
        }

        void consumeBytes(int count) throws ScanStopped {
            if (count < 0 || (long) count > limits.maxTotalBytes() - bytesScanned) {
                throw new ScanStopped(StopReason.BYTE_LIMIT);
            }
            bytesScanned += count;
        }

        long remainingBytes() {
            return limits.maxTotalBytes() - bytesScanned;
        }

        void markStopped(StopReason reason) {
            stopped = true;
            switch (reason) {
                case CANCELLED -> cancelled = true;
                case TIMEOUT -> {
                    timedOut = true;
                    budgetExceeded = true;
                }
                case BYTE_LIMIT, FILE_LIMIT, ENTRY_LIMIT -> budgetExceeded = true;
            }
        }

        Duration elapsed() {
            return Duration.ofNanos(Math.max(0L, System.nanoTime() - startedNanos));
        }
    }

    private final SignatureCatalog signatures;
    private final Limits limits;

    ScannerEngine(SignatureCatalog signatures) {
        this(signatures, Limits.defaults());
    }

    ScannerEngine(SignatureCatalog signatures, Limits limits) {
        this.signatures = signatures;
        this.limits = limits;
    }

    ScanResult scan(Path selected, AtomicBoolean cancelled, Progress progress) throws IOException {
        if (selected == null || Files.isSymbolicLink(selected)) {
            throw new IOException("Путь не должен быть символической ссылкой.");
        }

        Path root = selected.toAbsolutePath().normalize();
        if (!Files.isDirectory(root, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("Выберите существующую папку.");
        }

        ScanBudget budget = new ScanBudget(limits, cancelled);
        List<ScanResult.Finding> findings = new java.util.ArrayList<>();
        Path quarantine = AppPaths.quarantine().toAbsolutePath().normalize();

        Files.walkFileTree(root, EnumSet.noneOf(FileVisitOption.class), limits.maxDepth(),
                new SimpleFileVisitor<>() {
                    private FileVisitResult stop(ScanStopped stopped) {
                        budget.markStopped(stopped.reason());
                        budget.skipped++;
                        return FileVisitResult.TERMINATE;
                    }

                    @Override
                    public FileVisitResult preVisitDirectory(Path dir, BasicFileAttributes attrs) throws IOException {
                        Path normalized = dir.toAbsolutePath().normalize();
                        if (normalized.startsWith(quarantine)) {
                            budget.skipped++;
                            return FileVisitResult.SKIP_SUBTREE;
                        }
                        try {
                            budget.enterEntry();
                            return FileVisitResult.CONTINUE;
                        } catch (ScanStopped stopped) {
                            return stop(stopped);
                        }
                    }

                    @Override
                    public FileVisitResult visitFile(Path file, BasicFileAttributes attrs) {
                        try {
                            budget.enterEntry();
                            if (!attrs.isRegularFile() || attrs.isSymbolicLink() || Files.isSymbolicLink(file)) {
                                budget.skipped++;
                                return FileVisitResult.CONTINUE;
                            }
                            if (attrs.size() > limits.maxFileBytes()) {
                                budget.skipped++;
                                budget.budgetExceeded = true;
                                return FileVisitResult.CONTINUE;
                            }
                            if (attrs.size() > budget.remainingBytes()) {
                                budget.skipped++;
                                budget.budgetExceeded = true;
                                return FileVisitResult.CONTINUE;
                            }
                            budget.checkFileLimit();

                            ScanResult.Finding finding = scanFile(file, budget, attrs);
                            budget.filesScanned++;
                            if (finding != null) {
                                findings.add(finding);
                            }
                            if (progress != null) {
                                progress.update(budget.filesScanned, budget.bytesScanned, file);
                            }
                            return FileVisitResult.CONTINUE;
                        } catch (ScanStopped stopped) {
                            return stop(stopped);
                        } catch (IOException | SecurityException error) {
                            budget.failures++;
                            return FileVisitResult.CONTINUE;
                        }
                    }

                    @Override
                    public FileVisitResult visitFileFailed(Path file, IOException error) {
                        try {
                            budget.enterEntry();
                            budget.failures++;
                            return FileVisitResult.CONTINUE;
                        } catch (ScanStopped stopped) {
                            return stop(stopped);
                        }
                    }

                    @Override
                    public FileVisitResult postVisitDirectory(Path dir, IOException error) {
                        if (error != null) {
                            budget.failures++;
                        }
                        return FileVisitResult.CONTINUE;
                    }
                });

        if (!budget.stopped) {
            try {
                budget.checkpoint();
            } catch (ScanStopped stopped) {
                budget.markStopped(stopped.reason());
                budget.skipped++;
            }
        }

        return new ScanResult(root, budget.filesScanned, budget.bytesScanned, budget.skipped,
                budget.failures, budget.cancelled || cancelled.get(), budget.elapsed(),
                List.copyOf(findings), budget.timedOut, budget.budgetExceeded);
    }

    ScanResult.Finding scanFile(Path file) throws IOException {
        if (file == null || Files.isSymbolicLink(file)
                || !Files.isRegularFile(file, LinkOption.NOFOLLOW_LINKS)) {
            return null;
        }
        ScanBudget budget = new ScanBudget(limits, new AtomicBoolean(false));
        return scanFile(file, budget, null);
    }

    private ScanResult.Finding scanFile(
            Path file,
            ScanBudget budget,
            BasicFileAttributes expectedAttributes
    ) throws IOException {
        BasicFileAttributes before = Files.readAttributes(
                file, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (!before.isRegularFile() || before.isSymbolicLink()) {
            if (expectedAttributes != null) {
                throw new IOException("File type changed before scanning.");
            }
            return null;
        }
        if (expectedAttributes != null && !sameFileState(expectedAttributes, before)) {
            throw new IOException("File changed before scanning.");
        }

        long expectedSize = before.size();
        if (expectedSize > limits.maxFileBytes()) {
            return null;
        }
        if (expectedSize > budget.remainingBytes()) {
            throw new ScanStopped(StopReason.BYTE_LIMIT);
        }

        MessageDigest digest;
        try {
            digest = MessageDigest.getInstance("SHA-256");
        } catch (NoSuchAlgorithmException impossible) {
            throw new IllegalStateException(impossible);
        }

        byte[] buffer = new byte[READ_BUFFER_BYTES];
        byte[] tail = new byte[EICAR.length - 1];
        int tailLength = 0;
        boolean eicar = false;
        long bytesRead = 0L;
        ByteArrayOutputStream sample = new ByteArrayOutputStream(READ_BUFFER_BYTES);

        try (FileChannel channel = FileChannel.open(
                file, StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS)) {
            if (channel.size() != expectedSize) {
                throw new IOException("File size changed before scan opened it.");
            }

            InputStream input = Channels.newInputStream(channel);
            while (bytesRead < expectedSize) {
                budget.checkpoint();
                int requested = (int) Math.min(buffer.length, expectedSize - bytesRead);
                int read = input.read(buffer, 0, requested);
                if (read < 0) {
                    throw new IOException("File was truncated during scanning.");
                }
                if (read == 0) {
                    continue;
                }

                budget.consumeBytes(read);
                bytesRead += read;
                digest.update(buffer, 0, read);

                if (!eicar) {
                    int combinedLength = tailLength + read;
                    byte[] combined = new byte[combinedLength];
                    System.arraycopy(tail, 0, combined, 0, tailLength);
                    System.arraycopy(buffer, 0, combined, tailLength, read);
                    eicar = contains(combined, EICAR);
                    tailLength = Math.min(tail.length, combinedLength);
                    if (tailLength > 0) {
                        System.arraycopy(combined, combinedLength - tailLength, tail, 0, tailLength);
                    }
                }

                if (sample.size() < MAX_SCRIPT_SAMPLE_BYTES) {
                    sample.write(buffer, 0, Math.min(read, MAX_SCRIPT_SAMPLE_BYTES - sample.size()));
                }
            }

            budget.checkpoint();
            verifyUnchanged(file, before, channel);
        }

        String hash = HexFormat.of().formatHex(digest.digest());
        ScanResult.Finding finding = classify(source, entryName, hash, totalRead, eicar,
                patternScanner.match(), sample);
        return new StreamInspection(finding, totalRead, hash, detectArchiveType(head, headLength));
    }

    private ScanResult.Finding classify(Path source, String entryName, String hash, long size,
                                        boolean eicar, BytePatternMatcher.Match bytePattern,
                                        ByteArrayOutputStream sample) {
        SignatureCatalog.Indicator known = signatures.find(hash);
        if (known != null) {
            return new ScanResult.Finding(file, hash, known.label(), known.severity(),
                    "Совпадение SHA-256 с локальной базой", expectedSize);
        }
        if (eicar) {
            return new ScanResult.Finding(file, hash, "EICAR test file", "HIGH",
                    "Обнаружена стандартная тестовая строка EICAR", expectedSize);
        }

        String name = file.getFileName().toString();
        int dot = name.lastIndexOf('.');
        String extension = dot < 0 ? "" : name.substring(dot + 1).toLowerCase(Locale.ROOT);
        if (SCRIPT_EXT.contains(extension)) {
            String text = sample.toString(StandardCharsets.ISO_8859_1).toLowerCase(Locale.ROOT);
            int matches = 0;
            String last = "";
            for (String token : TOKENS) {
                if (text.contains(token)) {
                    matches++;
                    last = token;
                }
            }
            if (matches >= 2) {
                return new ScanResult.Finding(file, hash, "Suspicious script pattern", "SUSPICIOUS",
                        "Несколько рискованных команд в скрипте; совпадение: " + last, expectedSize);
            }
        }
        return null;
    }

    private static boolean sameFileState(BasicFileAttributes left, BasicFileAttributes right) {
        return left.isRegularFile() == right.isRegularFile()
                && left.size() == right.size()
                && left.lastModifiedTime().equals(right.lastModifiedTime())
                && (left.fileKey() == null || right.fileKey() == null
                    || left.fileKey().equals(right.fileKey()));
    }

    private static void verifyUnchanged(
            Path path,
            BasicFileAttributes before,
            FileChannel channel
    ) throws IOException {
        BasicFileAttributes after = Files.readAttributes(
                path, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (after.isSymbolicLink() || !after.isRegularFile() || after.size() != before.size()
                || !after.lastModifiedTime().equals(before.lastModifiedTime())
                || (before.fileKey() != null && !before.fileKey().equals(after.fileKey()))
                || channel.size() != before.size()) {
            throw new IOException("File changed while scan was in progress.");
        }
    }

    private static boolean contains(byte[] data, byte[] pattern) {
        outer:
        for (int index = 0; index <= data.length - pattern.length; index++) {
            for (int offset = 0; offset < pattern.length; offset++) {
                if (data[index + offset] != pattern[offset]) {
                    continue outer;
                }
            }
            return true;
        }
        return false;
    }

    private enum ArchiveType {
        NONE,
        ZIP,
        UNSUPPORTED
    }

    private record StreamInspection(ScanResult.Finding finding, long bytesRead, String sha256,
                                    ArchiveType archiveType) {
    }

    private static final class ScanBudget {
        private final AtomicBoolean cancelled;
        private final long deadlineNanos;
        private long bytesRead;
        private int archives;

        ScanBudget(AtomicBoolean cancelled) {
            this.cancelled = cancelled;
            this.deadlineNanos = System.nanoTime() + MAX_SCAN_NANOS;
        }

        void check() throws IOException {
            if (cancelled.get()) {
                throw new ScanCancelledException();
            }
            if (System.nanoTime() - deadlineNanos >= 0) {
                throw new ScanTimedOutException();
            }
        }

        void consume(long amount) throws IOException {
            check();
            if (amount < 0 || amount > MAX_TOTAL_BYTES - bytesRead) {
                throw new ScanBudgetExceededException();
            }
            bytesRead += amount;
        }

        void beginArchive() throws IOException {
            check();
            archives++;
            if (archives > MAX_ARCHIVES) {
                throw new ScanIncompleteException("В сканировании превышен лимит архивов.");
            }
        }

        long bytesRead() {
            return bytesRead;
        }
    }

    private static class ScanIncompleteException extends IOException {
        ScanIncompleteException(String message) {
            super(message);
        }
    }

    private static final class ScanBudgetExceededException extends IOException {
    }

    private static final class ScanTimedOutException extends IOException {
    }

    private static final class ScanCancelledException extends IOException {
    }
}
