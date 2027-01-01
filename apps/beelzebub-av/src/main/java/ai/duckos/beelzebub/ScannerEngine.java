package ai.duckos.beelzebub;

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
        if (file == null || Files.isSymbolicLink(file)) {
            return null;
        }
        BasicFileAttributes before = Files.readAttributes(
                file, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS
        );
        if (!before.isRegularFile() || before.size() > MAX_FILE_BYTES) {
            return null;
        }

        MessageDigest digest = newSha256();
        ByteArrayOutputStream sample = new ByteArrayOutputStream(BUFFER_BYTES);
        byte[] buffer = new byte[BUFFER_BYTES];
        byte[] tail = new byte[EICAR.length - 1];
        int tailLength = 0;
        long bytesRead = 0L;
        boolean eicar = false;
        boolean archive = false;
        AdvancedProbes.Detection advancedFinding = null;

        try (SeekableByteChannel channel = Files.newByteChannel(file, NOFOLLOW_READ)) {
            if (channel.size() != before.size()) {
                throw new IOException("File changed before scan began; retry the scan.");
            }
            InputStream raw = Channels.newInputStream(channel);
            try (PushbackInputStream input = new PushbackInputStream(raw, 4)) {
                byte[] prefix = input.readNBytes(4);
                if (prefix.length > 0) {
                    input.unread(prefix);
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

            budget.checkpoint();
            verifyUnchanged(file, before, channel);
        }

        BasicFileAttributes after = Files.readAttributes(
                file, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS
        );
        if (!after.isRegularFile() || after.size() != before.size() ||
                !after.lastModifiedTime().equals(before.lastModifiedTime()) ||
                (before.fileKey() != null && after.fileKey() != null &&
                        !before.fileKey().equals(after.fileKey()))) {
            throw new IOException("File identity or metadata changed during scan; retry the scan.");
        }
        if (!archive && bytesRead != before.size()) {
            throw new IOException("Read byte count did not match the initial file size.");
        }

        String hash = HexFormat.of().formatHex(digest.digest());
        SignatureCatalog.Indicator known = signatures.find(hash);
        if (known != null) {
            return finding(file, hash, "BAV-E-010", known.label(), known.severity(),
                    "SHA-256 совпал с локальной базой индикаторов.", before.size());
        }
        if (eicar) {
            return finding(file, hash, "BAV-E-001", "EICAR test file", "HIGH",
                    "Обнаружена стандартная тестовая строка EICAR.", before.size());
        }
        if (advancedFinding != null) {
            return finding(file, hash, advancedFinding.ruleId(), advancedFinding.name(),
                    advancedFinding.severity(), advancedFinding.reason(), before.size());
        }

        byte[] sampled = sample.toByteArray();
        AdvancedProbes.Detection script = AdvancedProbes.inspectScript(
                file.getFileName().toString(), sampled
        );
        if (script != null) {
            return finding(file, hash, script.ruleId(), script.name(), script.severity(),
                    script.reason(), before.size());
        }
        AdvancedProbes.Detection pe = AdvancedProbes.inspectPe(sampled, before.size());
        if (pe != null) {
            return finding(file, hash, pe.ruleId(), pe.name(), pe.severity(),
                    pe.reason(), before.size());
        }
        return null;
    }

    private static ScanResult.Finding finding(
            Path file, String hash, String ruleId, String name, String severity,
            String reason, long size
    ) {
        return new ScanResult.Finding(file, hash, ruleId, name, severity, reason, size);
    }

    private static MessageDigest newSha256() {
        try {
            return MessageDigest.getInstance("SHA-256");
        } catch (NoSuchAlgorithmException impossible) {
            throw new IllegalStateException("SHA-256 is unavailable", impossible);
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
