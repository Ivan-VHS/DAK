package ai.duckos.beelzebub;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.channels.Channels;
import java.nio.channels.SeekableByteChannel;
import java.nio.charset.StandardCharsets;
import java.nio.file.FileVisitResult;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.SimpleFileVisitor;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.time.Duration;
import java.time.Instant;
import java.util.ArrayList;
import java.util.EnumSet;
import java.util.HexFormat;
import java.util.List;
import java.util.Locale;
import java.util.Objects;
import java.util.Set;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

final class ScannerEngine {
    static final long MAX_FILE_BYTES = 1024L * 1024 * 1024;
    static final long MAX_TOTAL_BYTES = 2L * 1024 * 1024 * 1024;
    static final long MAX_SCAN_NANOS = Duration.ofMinutes(5).toNanos();
    static final int MAX_FILES = 100_000;
    static final int MAX_DEPTH = 64;
    static final int MAX_ARCHIVES = 128;
    static final int MAX_ARCHIVE_ENTRIES = 4096;
    static final long MAX_ARCHIVE_ENTRY_BYTES = 64L * 1024 * 1024;
    static final long MAX_ARCHIVE_EXPANDED_BYTES = 256L * 1024 * 1024;
    static final long MAX_ARCHIVE_EXPANSION_RATIO = 100L;
    private static final int SAMPLE_BYTES = 2 * 1024 * 1024;
    private static final byte[] EICAR =
            "X5O!P%@AP[4\\PZX54(P^)7CC)7}$EICAR-STANDARD-ANTIVIRUS-TEST-FILE!$H+H*"
                    .getBytes(StandardCharsets.US_ASCII);
    private static final Set<String> SCRIPT_EXT = Set.of(
            "ps1", "vbs", "js", "jse", "hta", "bat", "cmd", "sh", "py");
    private static final String[] TOKENS = {
            "downloadstring", "frombase64string", "invoke-expression", "iex(",
            "certutil -urlcache", "bitsadmin /transfer", "-windowstyle hidden",
            "powershell -enc", "encodedcommand", "/dev/tcp/", "curl | sh", "wget | sh"
    };

    interface Progress {
        void update(long files, long bytes, Path current);
    }

    private final SignatureCatalog signatures;

    ScannerEngine(SignatureCatalog signatures) {
        this.signatures = signatures;
    }

    ScanResult scan(Path selected, AtomicBoolean cancelled, Progress progress) throws IOException {
        if (selected == null || Files.isSymbolicLink(selected)) {
            throw new IOException("Путь не должен быть символической ссылкой.");
        }

        Path root = selected.toAbsolutePath().normalize();
        if (!Files.isDirectory(root, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("Выберите существующую папку.");
        }
        Path quarantine = AppPaths.quarantine().toAbsolutePath().normalize();
        if (root.startsWith(quarantine)) {
            throw new IOException("Каталог BAV quarantine исключён из обычного сканирования.");
        }

        Instant started = Instant.now();
        ScanBudget budget = new ScanBudget(cancelled);
        List<ScanResult.Finding> findings = new ArrayList<>();
        long[] counts = new long[3]; // files scanned, skipped, failures
        boolean[] timedOut = {false};
        boolean[] budgetExceeded = {false};
        Files.walkFileTree(root, EnumSet.noneOf(java.nio.file.FileVisitOption.class), MAX_DEPTH,
                new SimpleFileVisitor<>() {
                    @Override
                    public FileVisitResult preVisitDirectory(Path directory, BasicFileAttributes attributes) {
                        try {
                            budget.check();
                        } catch (ScanCancelledException stopped) {
                            return FileVisitResult.TERMINATE;
                        } catch (ScanTimedOutException timeout) {
                            timedOut[0] = true;
                            return FileVisitResult.TERMINATE;
                        } catch (IOException failure) {
                            counts[2]++;
                            return FileVisitResult.TERMINATE;
                        }
                        if (Files.isSymbolicLink(directory)) {
                            counts[1]++;
                            return FileVisitResult.SKIP_SUBTREE;
                        }
                        if (directory.toAbsolutePath().normalize().equals(quarantine)) {
                            counts[1]++;
                            return FileVisitResult.SKIP_SUBTREE;
                        }
                        return FileVisitResult.CONTINUE;
                    }

                    @Override
                    public FileVisitResult visitFile(Path file, BasicFileAttributes attributes) {
                        if (cancelled.get()) {
                            return FileVisitResult.TERMINATE;
                        }
                        try {
                            budget.check();
                        } catch (ScanCancelledException stopped) {
                            return FileVisitResult.TERMINATE;
                        } catch (ScanTimedOutException timeout) {
                            timedOut[0] = true;
                            return FileVisitResult.TERMINATE;
                        } catch (IOException failure) {
                            counts[2]++;
                            return FileVisitResult.TERMINATE;
                        }

                        if (counts[0] >= MAX_FILES) {
                            counts[1]++;
                            budgetExceeded[0] = true;
                            return FileVisitResult.TERMINATE;
                        }
                        if (!attributes.isRegularFile() || Files.isSymbolicLink(file)
                                || attributes.size() > MAX_FILE_BYTES) {
                            counts[1]++;
                            return FileVisitResult.CONTINUE;
                        }

                        try {
                            inspectFile(file, budget, findings);
                            counts[0]++;
                        } catch (ScanIncompleteException incomplete) {
                            counts[0]++;
                            counts[1]++;
                        } catch (ScanBudgetExceededException exhausted) {
                            counts[0]++;
                            counts[1]++;
                            budgetExceeded[0] = true;
                            return FileVisitResult.TERMINATE;
                        } catch (ScanCancelledException stopped) {
                            return FileVisitResult.TERMINATE;
                        } catch (ScanTimedOutException timeout) {
                            timedOut[0] = true;
                            return FileVisitResult.TERMINATE;
                        } catch (IOException | SecurityException failure) {
                            counts[2]++;
                        }

                        if (progress != null) {
                            progress.update(counts[0], budget.bytesRead(), file);
                        }
                        return FileVisitResult.CONTINUE;
                    }

                    @Override
                    public FileVisitResult visitFileFailed(Path file, IOException failure) {
                        counts[2]++;
                        return cancelled.get() ? FileVisitResult.TERMINATE : FileVisitResult.CONTINUE;
                    }
                });

        return new ScanResult(root, counts[0], budget.bytesRead(), counts[1], counts[2],
                cancelled.get(), timedOut[0], budgetExceeded[0],
                Duration.between(started, Instant.now()), List.copyOf(findings));
    }

    ScanResult.Finding scanFile(Path file) throws IOException {
        List<ScanResult.Finding> findings = new ArrayList<>();
        inspectFile(file, new ScanBudget(new AtomicBoolean(false)), findings);
        return findings.isEmpty() ? null : findings.get(0);
    }

    private void inspectFile(Path file, ScanBudget budget, List<ScanResult.Finding> findings)
            throws IOException {
        if (file == null || Files.isSymbolicLink(file)) {
            throw new IOException("Файл не должен быть символической ссылкой.");
        }

        Path normalized = file.toAbsolutePath().normalize();
        BasicFileAttributes before = Files.readAttributes(
                normalized, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (!before.isRegularFile()) {
            throw new IOException("Разрешено сканировать только обычные файлы.");
        }
        if (before.size() > MAX_FILE_BYTES) {
            throw new ScanIncompleteException("Размер файла превышает лимит BAV.");
        }

        StreamInspection inspected;
        try (InputStream input = openNoFollow(normalized)) {
            inspected = inspectStream(input, normalized, null, MAX_FILE_BYTES, budget);
        }

        if (inspected.finding() != null) {
            findings.add(inspected.finding());
        }

        // Bounded PE structure/entropy checks produce review signals, not proof of malware.
        PeInspector.Inspection pe = PeInspector.inspect(normalized);
        for (PeInspector.Finding signal : pe.findings()) {
            findings.add(new ScanResult.Finding(normalized, inspected.sha256(),
                    "PE heuristic: " + signal.ruleId(), signal.severity().toUpperCase(Locale.ROOT),
                    signal.message(), before.size()));
        }
        if (pe.peImage() && !pe.complete() && pe.findings().isEmpty()) {
            findings.add(new ScanResult.Finding(normalized, inspected.sha256(),
                    "PE inspection incomplete", "SUSPICIOUS",
                    "PE section analysis reached a configured resource budget; manual review is required",
                    before.size()));
        }
        verifyStableFile(normalized, before);

        if (inspected.archiveType() == ArchiveType.ZIP) {
            inspectArchive(normalized, before, budget, findings);
        } else if (inspected.archiveType() == ArchiveType.UNSUPPORTED
                || hasUnsupportedArchiveExtension(normalized.getFileName().toString())) {
            throw new ScanIncompleteException("Формат архива не поддерживается этим профилем BAV.");
        }
    }

    private void inspectArchive(Path archivePath, BasicFileAttributes expected,
                                ScanBudget budget, List<ScanResult.Finding> findings)
            throws IOException {
        budget.beginArchive();
        BasicFileAttributes before = Files.readAttributes(
                archivePath, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if ((expected.fileKey() != null && !Objects.equals(expected.fileKey(), before.fileKey()))
                || expected.size() != before.size()
                || !expected.lastModifiedTime().equals(before.lastModifiedTime())) {
            throw new IOException("ZIP-файл был заменён между этапами сканирования.");
        }
        long compressedBytes = before.size();
        long expandedBytes = 0;
        int entries = 0;

        try (ZipInputStream zip = new ZipInputStream(openNoFollow(archivePath), StandardCharsets.UTF_8)) {
            ZipEntry entry;
            while ((entry = zip.getNextEntry()) != null) {
                budget.check();
                entries++;
                if (entries > MAX_ARCHIVE_ENTRIES) {
                    throw new ScanIncompleteException("В ZIP превышен лимит количества записей.");
                }
                if (entry.isDirectory()) {
                    zip.closeEntry();
                    continue;
                }

                String entryName = entry.getName();
                if (entryName == null || entryName.isBlank() || entryName.length() > 4096
                        || entryName.indexOf('\0') >= 0) {
                    throw new ScanIncompleteException("В ZIP обнаружено некорректное имя записи.");
                }
                if (entry.getSize() > MAX_ARCHIVE_ENTRY_BYTES) {
                    throw new ScanIncompleteException("ZIP-запись превышает лимит 64 МиБ.");
                }

                StreamInspection item = inspectStream(
                        zip, archivePath, entryName, MAX_ARCHIVE_ENTRY_BYTES, budget);
                expandedBytes += item.bytesRead();
                if (item.finding() != null) {
                    ScanResult.Finding finding = item.finding();
                    findings.add(new ScanResult.Finding(
                            archivePath, finding.sha256(), finding.name(), finding.severity(),
                            "ZIP entry " + safeEntryName(entryName) + ": " + finding.reason(),
                            finding.size()));
                }

                if (expandedBytes > MAX_ARCHIVE_EXPANDED_BYTES) {
                    throw new ScanIncompleteException("В ZIP превышен лимит распакованных данных.");
                }
                long ratioLimit = Math.max(1024L * 1024L,
                        compressedBytes * MAX_ARCHIVE_EXPANSION_RATIO);
                if (expandedBytes > ratioLimit) {
                    throw new ScanIncompleteException("ZIP превышает допустимый коэффициент распаковки.");
                }
                if (item.archiveType() != ArchiveType.NONE || nestedArchiveName(entryName)) {
                    throw new ScanIncompleteException(
                            "Вложенный архив обнаружен, но рекурсивная распаковка отключена.");
                }

                zip.closeEntry();
            }
        }

        if (entries == 0 && hasZipLocalHeader(archivePath)) {
            throw new ScanIncompleteException("ZIP содержит локальный заголовок без читаемых записей.");
        }
        verifyStableFile(archivePath, before);
    }

    private static boolean hasZipLocalHeader(Path archivePath) throws IOException {
        byte[] header = new byte[4];
        try (InputStream input = openNoFollow(archivePath)) {
            int read = input.read(header);
            return read == 4 && header[0] == 'P' && header[1] == 'K'
                    && header[2] == 3 && header[3] == 4;
        }
    }

    private StreamInspection inspectStream(InputStream input, Path source, String entryName,
                                           long maximumBytes, ScanBudget budget) throws IOException {
        MessageDigest digest = newDigest();
        BytePatternMatcher.Scanner patternScanner = signatures.newPatternScanner();
        byte[] buffer = new byte[65536];
        byte[] tail = new byte[EICAR.length - 1];
        byte[] head = new byte[8];
        int headLength = 0;
        int tailLength = 0;
        boolean eicar = false;
        long totalRead = 0;
        ByteArrayOutputStream sample = new ByteArrayOutputStream(65536);

        int read;
        while ((read = input.read(buffer)) != -1) {
            budget.check();
            if (read == 0) {
                continue;
            }
            if (read > maximumBytes - totalRead) {
                throw new ScanIncompleteException("Поток превышает установленный лимит.");
            }
            budget.consume(read);
            totalRead += read;
            digest.update(buffer, 0, read);
            patternScanner.feed(buffer, 0, read);

            if (headLength < head.length) {
                int copy = Math.min(head.length - headLength, read);
                System.arraycopy(buffer, 0, head, headLength, copy);
                headLength += copy;
            }

            if (!eicar) {
                byte[] combined = new byte[tailLength + read];
                System.arraycopy(tail, 0, combined, 0, tailLength);
                System.arraycopy(buffer, 0, combined, tailLength, read);
                eicar = contains(combined, EICAR);
                tailLength = Math.min(tail.length, combined.length);
                System.arraycopy(combined, combined.length - tailLength, tail, 0, tailLength);
            }

            if (sample.size() < SAMPLE_BYTES) {
                sample.write(buffer, 0, Math.min(read, SAMPLE_BYTES - sample.size()));
            }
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
            return new ScanResult.Finding(source, hash, known.label(), known.severity(),
                    "Совпадение SHA-256 с локальной базой", size);
        }
        if (eicar) {
            return new ScanResult.Finding(source, hash, "EICAR test file", "HIGH",
                    "Обнаружена стандартная тестовая строка EICAR", size);
        }
        if (bytePattern != null) {
            return new ScanResult.Finding(source, hash, "Byte-pattern signature: " + bytePattern.label(),
                    bytePattern.severity(), "Точное совпадение локальной байтовой сигнатуры", size);
        }

        String name = entryName == null
                ? source.getFileName().toString()
                : entryName;
        int dot = name.lastIndexOf('.');
        String extension = dot < 0 ? "" : name.substring(dot + 1).toLowerCase(Locale.ROOT);
        if (SCRIPT_EXT.contains(extension)) {
            String text = sample.toString(StandardCharsets.ISO_8859_1).toLowerCase(Locale.ROOT);
            int matches = 0;
            String lastMatch = "";
            for (String token : TOKENS) {
                if (text.contains(token)) {
                    matches++;
                    lastMatch = token;
                }
            }
            if (matches >= 2) {
                return new ScanResult.Finding(source, hash, "Suspicious script pattern", "SUSPICIOUS",
                        "Несколько рискованных команд в скрипте; совпадение: " + lastMatch, size);
            }
        }
        return null;
    }

    private static InputStream openNoFollow(Path path) throws IOException {
        Set<java.nio.file.OpenOption> options =
                Set.of(StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS);
        SeekableByteChannel channel = Files.newByteChannel(path, options);
        return Channels.newInputStream(channel);
    }

    private static void verifyStableFile(Path path, BasicFileAttributes before) throws IOException {
        BasicFileAttributes after = Files.readAttributes(
                path, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (!after.isRegularFile()
                || (before.fileKey() != null && !Objects.equals(before.fileKey(), after.fileKey()))
                || before.size() != after.size()
                || !before.lastModifiedTime().equals(after.lastModifiedTime())) {
            throw new IOException("Файл изменился во время проверки; результат не считается чистым.");
        }
    }

    private static MessageDigest newDigest() {
        try {
            return MessageDigest.getInstance("SHA-256");
        } catch (NoSuchAlgorithmException impossible) {
            throw new IllegalStateException(impossible);
        }
    }

    private static boolean nestedArchiveName(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        return lower.endsWith(".zip") || lower.endsWith(".jar") || lower.endsWith(".apk")
                || hasUnsupportedArchiveExtension(lower);
    }

    private static boolean hasUnsupportedArchiveExtension(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        return lower.endsWith(".gz") || lower.endsWith(".tgz") || lower.endsWith(".bz2")
                || lower.endsWith(".xz") || lower.endsWith(".7z") || lower.endsWith(".rar")
                || lower.endsWith(".zst") || lower.endsWith(".cab") || lower.endsWith(".tar");
    }

    private static String safeEntryName(String name) {
        String normalized = name.replace('\r', '_').replace('\n', '_').replace('\0', '_');
        return normalized.length() > 256 ? normalized.substring(0, 256) : normalized;
    }

    private static ArchiveType detectArchiveType(byte[] head, int length) {
        if (length >= 4 && head[0] == 'P' && head[1] == 'K'
                && ((head[2] == 3 && head[3] == 4)
                || (head[2] == 5 && head[3] == 6)
                || (head[2] == 7 && head[3] == 8))) {
            return ArchiveType.ZIP;
        }
        if ((length >= 2 && (head[0] & 0xff) == 0x1f && (head[1] & 0xff) == 0x8b)
                || (length >= 6 && head[0] == 'R' && head[1] == 'a' && head[2] == 'r'
                    && head[3] == '!' && (head[4] & 0xff) == 0x1a && head[5] == 7)
                || (length >= 6 && (head[0] & 0xff) == 0xfd && head[1] == '7'
                    && head[2] == 'z' && head[3] == 'X' && head[4] == 'Z' && head[5] == 0)
                || (length >= 6 && head[0] == 'B' && head[1] == 'Z' && head[2] == 'h')
                || (length >= 4 && (head[0] & 0xff) == 0x37 && head[1] == '7'
                    && (head[2] & 0xff) == 0xbc && (head[3] & 0xff) == 0xaf)
                || (length >= 4 && head[0] == 'M' && head[1] == 'S'
                    && head[2] == 'C' && head[3] == 'F')
                || (length >= 4 && (head[0] & 0xff) == 0x28 && (head[1] & 0xff) == 0xb5
                    && (head[2] & 0xff) == 0x2f && (head[3] & 0xff) == 0xfd)) {
            return ArchiveType.UNSUPPORTED;
        }
        return ArchiveType.NONE;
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
