package ai.dak.beelzebub;

import java.io.ByteArrayOutputStream;
import java.io.DigestInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.PushbackInputStream;
import java.nio.channels.Channels;
import java.nio.channels.SeekableByteChannel;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.OpenOption;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.time.Duration;
import java.time.Instant;
import java.util.EnumSet;
import java.util.HexFormat;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.zip.ZipInputStream;

final class ScannerEngine {
    static final long MAX_FILE_BYTES = 1024L * 1024L * 1024L;
    static final int MAX_FILES = 100_000;
    static final int MAX_DEPTH = 64;
    private static final int BUFFER_BYTES = 65_536;
    private static final int SAMPLE_BYTES = 2 * 1024 * 1024;
    private static final byte[] EICAR = "X5O!P%@AP[4\\PZX54(P^)7CC)7}$EICAR-STANDARD-ANTIVIRUS-TEST-FILE!$H+H*"
            .getBytes(StandardCharsets.US_ASCII);
    private static final Set<OpenOption> NOFOLLOW_READ = Set.of(
            StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS
    );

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

        Instant start = Instant.now();
        List<ScanResult.Finding> findings = new java.util.ArrayList<>();
        long[] counts = new long[4];
        Files.walkFileTree(root, EnumSet.noneOf(java.nio.file.FileVisitOption.class),
                MAX_DEPTH, new java.nio.file.SimpleFileVisitor<>() {
                    @Override
                    public java.nio.file.FileVisitResult preVisitDirectory(
                            Path directory, BasicFileAttributes attributes
                    ) {
                        if (cancelled.get()) {
                            return java.nio.file.FileVisitResult.TERMINATE;
                        }
                        Path quarantineRoot = AppPaths.quarantine().toAbsolutePath().normalize();
                        if (Files.isSymbolicLink(directory) ||
                                directory.toAbsolutePath().normalize().equals(quarantineRoot)) {
                            return java.nio.file.FileVisitResult.SKIP_SUBTREE;
                        }
                        return java.nio.file.FileVisitResult.CONTINUE;
                    }

                    @Override
                    public java.nio.file.FileVisitResult visitFile(
                            Path file, BasicFileAttributes attributes
                    ) {
                        if (cancelled.get()) {
                            return java.nio.file.FileVisitResult.TERMINATE;
                        }
                        if (counts[0] >= MAX_FILES) {
                            counts[2]++;
                            return java.nio.file.FileVisitResult.TERMINATE;
                        }
                        if (!attributes.isRegularFile() || Files.isSymbolicLink(file) ||
                                attributes.size() > MAX_FILE_BYTES) {
                            counts[2]++;
                            return java.nio.file.FileVisitResult.CONTINUE;
                        }
                        try {
                            ScanResult.Finding finding = scanFile(file);
                            counts[0]++;
                            counts[1] += attributes.size();
                            if (finding != null) {
                                findings.add(finding);
                            }
                        } catch (IOException | SecurityException error) {
                            counts[3]++;
                        }
                        if (progress != null) {
                            progress.update(counts[0], counts[1], file);
                        }
                        return java.nio.file.FileVisitResult.CONTINUE;
                    }

                    @Override
                    public java.nio.file.FileVisitResult visitFileFailed(Path file, IOException error) {
                        counts[3]++;
                        return cancelled.get()
                                ? java.nio.file.FileVisitResult.TERMINATE
                                : java.nio.file.FileVisitResult.CONTINUE;
                    }
                });

        return new ScanResult(root, counts[0], counts[1], counts[2], counts[3],
                cancelled.get(), Duration.between(start, Instant.now()), List.copyOf(findings));
    }

    ScanResult.Finding scanFile(Path file) throws IOException {
        if (file == null) return null;
        BasicFileAttributes before;
        before = Files.readAttributes(file, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (!before.isRegularFile() || before.isSymbolicLink())
            throw new IOException("Цель сканирования должна быть обычным файлом без символических ссылок.");
        long size = before.size();
        if (size > MAX_FILE_BYTES)
            throw new IOException("Файл превышает допустимый лимит размера сканирования.");

        MessageDigest digest;
        try { digest = MessageDigest.getInstance("SHA-256"); }
        catch (NoSuchAlgorithmException impossible) { throw new IllegalStateException(impossible); }
        byte[] buffer = new byte[65536], tail = new byte[EICAR.length - 1];
        int tailLength = 0; boolean eicar = false;
        long bytesRead = 0;
        ByteArrayOutputStream sample = new ByteArrayOutputStream(65536);
        try (InputStream in = Files.newInputStream(file, StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS)) {
            int read;
            while ((read = in.read(buffer)) != -1) {
                bytesRead += read;
                if (bytesRead > MAX_FILE_BYTES)
                    throw new IOException("Файл превысил лимит размера во время сканирования.");
                digest.update(buffer, 0, read);
                patternScanner.feed(buffer, 0, read);
                if (!eicar) {
                    byte[] combined = new byte[tailLength + read];
                    System.arraycopy(tail, 0, combined, 0, tailLength);
                    System.arraycopy(buffer, 0, combined, tailLength, read);
                    eicar = contains(combined, EICAR);
                    tailLength = Math.min(tail.length, combined.length);
                    System.arraycopy(combined, combined.length - tailLength, tail, 0, tailLength);
                }
                DigestInputStream hashed = new DigestInputStream(input, digest);
                archive = AdvancedProbes.isZipHeader(prefix, prefix.length);
                if (archive) {
                    try (ZipInputStream zip = new ZipInputStream(hashed)) {
                        advancedFinding = AdvancedProbes.scanArchive(zip, signatures);
                        // ZipInputStream may stop before the central directory. Drain the
                        // underlying digest stream so the whole archive hash is authoritative.
                        AdvancedProbes.drain(hashed);
                    }
                } else {
                    int read;
                    while ((read = hashed.read(buffer)) != -1) {
                        if (read == 0) {
                            continue;
                        }
                        bytesRead += read;
                        if (bytesRead > MAX_FILE_BYTES) {
                            throw new IOException("File grew beyond the scan size limit.");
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
                }
            }
            if (channel.size() != before.size()) {
                throw new IOException("File changed while it was being scanned; retry the scan.");
            }
        }

        BasicFileAttributes after = Files.readAttributes(file, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        Object beforeKey = before.fileKey(), afterKey = after.fileKey();
        if (!after.isRegularFile() || after.isSymbolicLink()
                || bytesRead != size || after.size() != bytesRead
                || !before.lastModifiedTime().equals(after.lastModifiedTime())
                || (beforeKey != null && !beforeKey.equals(afterKey))) {
            throw new IOException("Файл изменился во время сканирования; вердикт не выдан.");
        }

        String hash = HexFormat.of().formatHex(digest.digest());
        SignatureCatalog.Indicator known = signatures.find(hash);
        if (known != null) return new ScanResult.Finding(file, hash, known.label(), known.severity(), "Совпадение SHA-256 с локальной базой", size);
        if (eicar) return new ScanResult.Finding(file, hash, "EICAR test file", "HIGH", "Обнаружена стандартная тестовая строка EICAR", size);
        BytePatternMatcher.Match pattern = patternScanner.match();
        if (pattern != null) return new ScanResult.Finding(file, hash,
                "Byte-pattern signature: " + pattern.label(), pattern.severity(),
                "Точное совпадение локальной байтовой сигнатуры", size);
        String name = file.getFileName().toString(); int dot = name.lastIndexOf('.');
        String ext = dot < 0 ? "" : name.substring(dot + 1).toLowerCase(Locale.ROOT);
        if (SCRIPT_EXT.contains(ext)) {
            String text = sample.toString(StandardCharsets.ISO_8859_1).toLowerCase(Locale.ROOT);
            int matches = 0; String last = "";
            for (String token : TOKENS) if (text.contains(token)) { matches++; last = token; }
            if (matches >= 2) return new ScanResult.Finding(file, hash, "Suspicious script pattern", "SUSPICIOUS",
                    "Несколько рискованных команд в скрипте; совпадение: " + last, size);
        }
        PeInspector.Inspection pe = PeInspector.inspect(file);
        verifyStable(file, before);
        if (!pe.findings().isEmpty()) {
            PeInspector.Finding selected = pe.findings().get(0);
            for (PeInspector.Finding candidate : pe.findings()) {
                if ("high".equals(candidate.severity())) {
                    selected = candidate;
                    break;
                }
            }
            String reason = selected.message();
            if (!pe.complete()) reason += "; PE inspection coverage is incomplete";
            return new ScanResult.Finding(file, hash, "PE heuristic: " + selected.ruleId(),
                    selected.severity().toUpperCase(Locale.ROOT), reason, size);
        }
        if (!pe.complete()) {
            return new ScanResult.Finding(file, hash, "PE inspection incomplete", "SUSPICIOUS",
                    "PE section analysis reached a configured resource budget; manual review is required", size);
        }
        return null;
    }

    private static void verifyStable(Path file, BasicFileAttributes before) throws IOException {
        BasicFileAttributes after = Files.readAttributes(file, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (after.isSymbolicLink() || !after.isRegularFile() || after.size() != before.size()
                || !after.lastModifiedTime().equals(before.lastModifiedTime())
                || (before.fileKey() != null && !before.fileKey().equals(after.fileKey()))) {
            throw new IOException("file changed while BAV was scanning it");
        }
    }

    private static boolean contains(byte[] data, byte[] pattern) {
        outer:
        for (int start = 0; start <= data.length - pattern.length; start++) {
            for (int index = 0; index < pattern.length; index++) {
                if (data[start + index] != pattern[index]) {
                    continue outer;
                }
            }
            return true;
        }
        return false;
    }
}
