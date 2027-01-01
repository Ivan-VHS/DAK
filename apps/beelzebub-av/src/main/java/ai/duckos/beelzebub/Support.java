package ai.duckos.beelzebub;

import java.nio.channels.FileChannel;

import java.nio.ByteBuffer;

import javax.crypto.spec.SecretKeySpec;

import javax.crypto.spec.GCMParameterSpec;

import javax.crypto.Cipher;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.nio.file.attribute.PosixFilePermissions;
import java.nio.file.attribute.BasicFileAttributes;
import java.security.*;
import java.time.*;
import java.util.*;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.function.Consumer;
import java.util.regex.Pattern;

final class AppPaths {
    private AppPaths() {}
    static Path dataDirectory() {
        String override = System.getProperty("dak.bav.data");
        if (override == null || override.isBlank()) override = System.getProperty("duckos.beelzebub.data");
        if (override == null || override.isBlank()) override = System.getenv("BAV_DATA_DIR");
        if (override != null && !override.isBlank()) return Path.of(override).toAbsolutePath().normalize();
        String os = System.getProperty("os.name", "").toLowerCase(Locale.ROOT);
        if (os.contains("win")) {
            String base = System.getenv("LOCALAPPDATA");
            return Path.of(base == null || base.isBlank() ? System.getProperty("user.home") + "/AppData/Local" : base,
                    "DAK", "BAV");
        }
        String base = System.getenv("XDG_DATA_HOME");
        return Path.of(base == null || base.isBlank() ? System.getProperty("user.home") + "/.local/share" : base,
                "dak", "bav");
    }
    static Path quarantine() { return dataDirectory().resolve("quarantine"); }
    static Path localSignatures() { return dataDirectory().resolve("signatures.local"); }
    static Path events() { return dataDirectory().resolve("events"); }
}

final class SignatureCatalog {
    private static final Pattern HASH = Pattern.compile("^[0-9a-fA-F]{64}$");
    private static final Pattern HEX = Pattern.compile("^[0-9a-fA-F]+$");
    private static final long MAX_FEED_BYTES = 32L * 1024 * 1024;
    private static final int MAX_INDICATORS = 250_000;
    private static final int MAX_PATTERN_COUNT = 10_000;
    private static final int MAX_PATTERN_BYTES = 128;
    private static final int MAX_LINE_CHARS = 1024;

    record Indicator(String sha256, String label, String severity) { }
    private final Map<String, Indicator> indicators = new LinkedHashMap<>();
    private final Map<String, BytePatternMatcher.PatternEntry> patterns = new LinkedHashMap<>();
    private BytePatternMatcher patternMatcher = new BytePatternMatcher(List.of());

    SignatureCatalog() throws IOException {
        try (InputStream in = getClass().getResourceAsStream("/signatures.sha256")) {
            if (in != null) try (BufferedReader reader = new BufferedReader(new InputStreamReader(in, StandardCharsets.UTF_8))) {
                read(reader);
            }
        }
        Path dataDirectory = AppPaths.dataDirectory();
        if (Files.exists(dataDirectory, LinkOption.NOFOLLOW_LINKS)) {
            if (Files.isSymbolicLink(dataDirectory) || !Files.isDirectory(dataDirectory, LinkOption.NOFOLLOW_LINKS)) {
                throw new IOException("BAV data directory must be a real directory, not a symbolic link.");
            }
            try {
                Files.setPosixFilePermissions(dataDirectory, PosixFilePermissions.fromString("rwx------"));
            } catch (UnsupportedOperationException ignored) {
                // Non-POSIX host permissions are managed by the operating system.
            }
        }
        Path local = AppPaths.localSignatures();
        if (Files.exists(local, LinkOption.NOFOLLOW_LINKS)) {
            if (Files.isSymbolicLink(local) || !Files.isRegularFile(local, LinkOption.NOFOLLOW_LINKS)) {
                throw new IOException("Локальная база индикаторов должна быть обычным файлом без символических ссылок.");
            }
            if (Files.size(local) > MAX_FEED_BYTES) throw new IOException("Локальная база индикаторов превышает 32 МиБ.");
            try (BufferedReader reader = new BufferedReader(new InputStreamReader(
                    Files.newInputStream(local, LinkOption.NOFOLLOW_LINKS), StandardCharsets.UTF_8))) {
                read(reader);
            }
        }
        if (indicators.size() + patterns.size() > MAX_INDICATORS) {
            throw new IOException("Combined signature catalogue exceeds 250,000 indicators.");
        }
        rebuildPatternMatcher();
    }

    private void read(BufferedReader reader) throws IOException {
        String line;
        long total = 0L;
        while ((line = reader.readLine()) != null) {
            total += line.length() + 1L;
            if (total > MAX_FEED_BYTES || line.length() > MAX_LINE_CHARS) {
                throw new IOException("Локальная база индикаторов превышает допустимый размер.");
            }
            String value = line.strip();
            if (value.isEmpty() || value.startsWith("#")) continue;
            String[] parts = value.split("\\|", 3);
            if (parts.length != 3) {
                throw new IOException("Некорректная строка базы индикаторов: ожидается FORMAT|HIGH|label.");
            }
            String severity = parts[1].toUpperCase(Locale.ROOT);
            if (!severity.equals("HIGH") && !severity.equals("CRITICAL")) {
                throw new IOException("Недопустимый уровень индикатора: HIGH или CRITICAL.");
            }
            String label = validateLabel(parts[2]);

            if (HASH.matcher(parts[0]).matches()) {
                String hash = parts[0].toLowerCase(Locale.ROOT);
                if (!indicators.containsKey(hash) && indicators.size() >= MAX_INDICATORS) {
                    throw new IOException("В базе превышен лимит в 250 000 SHA-256 индикаторов.");
                }
                indicators.put(hash, new Indicator(hash, label, severity));
            } else if (parts[0].startsWith("hex:")) {
                BytePatternMatcher.PatternEntry pattern = parsePattern(parts[0], severity, label);
                patterns.put(pattern.hex(), pattern);
                if (patterns.size() > MAX_PATTERN_COUNT) {
                    throw new IOException("В базе превышен лимит в 10 000 байтовых сигнатур.");
                }
            } else {
                throw new IOException("Неизвестный формат сигнатуры в локальной базе.");
            }
        }
    }

    private static String validateLabel(String value) throws IOException {
        String label = value.strip();
        if (label.isEmpty() || label.length() > 160
                || label.codePoints().anyMatch(codePoint -> Character.isISOControl(codePoint)
                || Character.getType(codePoint) == Character.FORMAT)) {
            throw new IOException("Signature label must be 1–160 printable characters without control/format codes.");
        }
        return label;
    }

    private static BytePatternMatcher.PatternEntry parsePattern(String token, String severity, String label)
            throws IOException {
        String hex = token.substring("hex:".length()).strip();
        if (hex.length() < 4 || (hex.length() & 1) != 0
                || hex.length() > MAX_PATTERN_BYTES * 2 || !HEX.matcher(hex).matches()) {
            throw new IOException("Некорректная hex-сигнатура: требуется 2–128 байт без разделителей.");
        }
        try {
            return new BytePatternMatcher.PatternEntry(hex.toLowerCase(Locale.ROOT),
                    HexFormat.of().parseHex(hex), label, severity);
        } catch (IllegalArgumentException invalid) {
            throw new IOException("Некорректная hex-сигнатура.", invalid);
        }
    }

    private void rebuildPatternMatcher() throws IOException {
        try {
            patternMatcher = new BytePatternMatcher(patterns.values());
        } catch (IllegalArgumentException invalid) {
            throw new IOException("Байтовая база не помещается в ограниченный автомат BAV.", invalid);
        }
    }

    Indicator find(String hash) { return indicators.get(hash.toLowerCase(Locale.ROOT)); }
    BytePatternMatcher.Scanner newPatternScanner() { return patternMatcher.newScanner(); }
    int size() { return indicators.size() + patterns.size(); }

    synchronized int importFile(Path source) throws IOException {
        if (source == null) throw new IOException("Выберите файл базы индикаторов.");
        BasicFileAttributes sourceBefore = Files.readAttributes(source, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (!sourceBefore.isRegularFile() || sourceBefore.isSymbolicLink()) {
            throw new IOException("Выберите обычный файл базы индикаторов, не символическую ссылку.");
        }
        if (sourceBefore.size() > MAX_FEED_BYTES) throw new IOException("Файл базы индикаторов превышает 32 МиБ.");

        Map<String, Indicator> importedHashes = new LinkedHashMap<>();
        Map<String, BytePatternMatcher.PatternEntry> importedPatterns = new LinkedHashMap<>();
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(
                Files.newInputStream(source, LinkOption.NOFOLLOW_LINKS), StandardCharsets.UTF_8))) {
            String line;
            int lineNumber = 0;
            long total = 0L;
            while ((line = reader.readLine()) != null) {
                lineNumber++;
                total += line.length() + 1L;
                if (total > MAX_FEED_BYTES || line.length() > MAX_LINE_CHARS) {
                    throw new IOException("Строка или размер базы индикаторов превышает лимит.");
                }
                String value = line.strip();
                if (value.isEmpty() || value.startsWith("#")) continue;
                String[] parts = value.split("\\|", 3);
                if (parts.length != 3) {
                    throw new IOException("Некорректная строка " + lineNumber
                            + ". Формат: SHA256|HIGH|label или hex:HEX_BYTES|HIGH|label");
                }
                String severity = parts[1].toUpperCase(Locale.ROOT);
                if (!severity.equals("HIGH") && !severity.equals("CRITICAL")) {
                    throw new IOException("Недопустимый уровень в строке " + lineNumber + ": HIGH или CRITICAL.");
                }
                String label = validateLabel(parts[2]);
                if (HASH.matcher(parts[0]).matches()) {
                    String hash = parts[0].toLowerCase(Locale.ROOT);
                    importedHashes.put(hash, new Indicator(hash, label, severity));
                } else if (parts[0].startsWith("hex:")) {
                    BytePatternMatcher.PatternEntry pattern = parsePattern(parts[0], severity, label);
                    importedPatterns.put(pattern.hex(), pattern);
                } else {
                    throw new IOException("Некорректный индикатор в строке " + lineNumber
                            + ": ожидается SHA-256 или hex:HEX_BYTES.");
                }
                if (importedHashes.size() + importedPatterns.size() > MAX_INDICATORS) {
                    throw new IOException("В импортируемой базе превышен общий лимит индикаторов.");
                }
                if (importedPatterns.size() > MAX_PATTERN_COUNT) {
                    throw new IOException("В импортируемой базе больше 10 000 байтовых сигнатур.");
                }
            }
        }
        BasicFileAttributes sourceAfter = Files.readAttributes(source, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (!sourceAfter.isRegularFile() || sourceAfter.isSymbolicLink()
                || sourceAfter.size() != sourceBefore.size()
                || !sourceAfter.lastModifiedTime().equals(sourceBefore.lastModifiedTime())
                || (sourceBefore.fileKey() != null && !sourceBefore.fileKey().equals(sourceAfter.fileKey()))) {
            throw new IOException("Файл базы индикаторов изменился во время импорта.");
        }
        if (importedHashes.isEmpty() && importedPatterns.isEmpty()) {
            throw new IOException("В файле нет корректных SHA-256 или байтовых индикаторов.");
        }

        Map<String, Indicator> mergedHashes = new LinkedHashMap<>(indicators);
        Map<String, BytePatternMatcher.PatternEntry> mergedPatterns = new LinkedHashMap<>(patterns);
        mergedHashes.putAll(importedHashes);
        mergedPatterns.putAll(importedPatterns);
        if (mergedHashes.size() + mergedPatterns.size() > MAX_INDICATORS) {
            throw new IOException("Объединённая база превышает 250 000 индикаторов.");
        }
        if (mergedPatterns.size() > MAX_PATTERN_COUNT) {
            throw new IOException("Объединённая база превышает 10 000 байтовых сигнатур.");
        }
        BytePatternMatcher rebuilt;
        try {
            rebuilt = new BytePatternMatcher(mergedPatterns.values());
        } catch (IllegalArgumentException invalid) {
            throw new IOException("Байтовая база не помещается в ограниченный автомат BAV.", invalid);
        }

        Path dataDirectory = AppPaths.dataDirectory();
        Files.createDirectories(dataDirectory);
        if (Files.isSymbolicLink(dataDirectory) || !Files.isDirectory(dataDirectory, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("BAV data directory must be a real directory, not a symbolic link.");
        }
        try {
            Files.setPosixFilePermissions(dataDirectory, PosixFilePermissions.fromString("rwx------"));
        } catch (UnsupportedOperationException ignored) {
            // Windows ACLs or another non-POSIX permission model are managed by the host.
        }
        Path destination = AppPaths.localSignatures();
        if (Files.isSymbolicLink(destination)) throw new IOException("Локальная база не должна быть символической ссылкой.");
        Path temporary = null;
        try {
            temporary = Files.createTempFile(dataDirectory, "signatures-", ".tmp");
            StringBuilder body = new StringBuilder("# DAK BAV local signature feed v1; unsigned user import\n");
            mergedHashes.values().forEach(item -> body.append(item.sha256()).append('|').append(item.severity()).append('|')
                    .append(item.label().replace('\n', ' ')).append('\n'));
            mergedPatterns.values().forEach(item -> body.append("hex:").append(item.hex()).append('|')
                    .append(item.severity()).append('|').append(item.label().replace('\n', ' ')).append('\n'));
            Files.writeString(temporary, body, StandardCharsets.UTF_8);
            try {
                Files.setPosixFilePermissions(temporary, PosixFilePermissions.fromString("rw-------"));
            } catch (UnsupportedOperationException ignored) {
                // The data directory remains private where POSIX permissions are supported.
            }
            try {
                Files.move(temporary, destination, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
            } catch (AtomicMoveNotSupportedException unsupported) {
                Files.move(temporary, destination, StandardCopyOption.REPLACE_EXISTING);
            }
        } finally {
            if (temporary != null) Files.deleteIfExists(temporary);
        }
        indicators.clear();
        indicators.putAll(mergedHashes);
        patterns.clear();
        patterns.putAll(mergedPatterns);
        patternMatcher = rebuilt;
        return importedHashes.size() + importedPatterns.size();
    }
}

record ScanResult(Path target, long filesScanned, long bytesScanned, long skipped, long failures,
                  boolean cancelled, Duration duration, List<Finding> findings,
                  boolean timedOut, boolean budgetExceeded) {
    record Finding(Path path, String sha256, String name, String severity, String reason, long size) {}
    ScanResult(Path target, long filesScanned, long bytesScanned, long skipped, long failures,
               boolean cancelled, Duration duration, List<Finding> findings) {
        this(target, filesScanned, bytesScanned, skipped, failures, cancelled, duration, findings, false, false);
    }
    long threatsFound() { return findings.size(); }
    boolean coverageComplete() {
        return !cancelled && !timedOut && !budgetExceeded && skipped == 0L && failures == 0L;
    }
}

final class QuarantineService {
    private static final byte[] MAGIC = {'B', 'A', 'V', 'Q', '2'};
    private static final String FORMAT = "BAVQ2-AES-256-GCM-CHUNKED";
    private static final long MAX_QUARANTINE_BYTES = 1024L * 1024L * 1024L;
    private static final int MAX_QUARANTINE_CHUNKS = 65_536;
    private static final int IV_BYTES = 12;
    private static final int TAG_BITS = 128;
    private static final int BUFFER_BYTES = 64 * 1024;
    private static final SecureRandom RANDOM = new SecureRandom();

    record Entry(String id, String name, String originalPath, String sha256, long size) { }
    private final SecretKeySpec key;

    QuarantineService() throws IOException {
        Files.createDirectories(AppPaths.dataDirectory());
        verifyPrivateDirectory(AppPaths.dataDirectory());
        Files.createDirectories(AppPaths.quarantine());
        verifyPrivateDirectory(AppPaths.quarantine());
        key = loadKey();
    }

    synchronized Entry quarantine(Path selected) throws IOException {
        if (selected == null || Files.isSymbolicLink(selected)
                || !Files.isRegularFile(selected, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("Only a regular non-symlink file can be quarantined");
        }
        Path source = selected.toAbsolutePath().normalize();
        Path qRoot = AppPaths.quarantine().toAbsolutePath().normalize();
        if (source.startsWith(qRoot)) throw new IOException("File is already in quarantine");
        BasicFileAttributes before = Files.readAttributes(source, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);

        String id = UUID.randomUUID().toString();
        Path blob = qRoot.resolve(id + ".blob");
        Path metadata = qRoot.resolve(id + ".properties");
        Path encryptedTemp = qRoot.resolve("." + id + ".blob.tmp");
        Path metadataTemp = qRoot.resolve("." + id + ".properties.tmp");
        boolean committed = false;
        try {
            DigestAndSize result = encrypt(source, encryptedTemp, id, source.toString(), before);
            Properties properties = new Properties();
            properties.setProperty("id", id);
            properties.setProperty("name", source.getFileName().toString());
            properties.setProperty("original", source.toString());
            properties.setProperty("sha256", result.sha256());
            properties.setProperty("size", Long.toString(result.size()));
            properties.setProperty("format", FORMAT);
            writeProperties(metadataTemp, properties);
            moveNew(encryptedTemp, blob);
            try {
                moveNew(metadataTemp, metadata);
            } catch (IOException metadataFailure) {
                Files.deleteIfExists(blob);
                throw metadataFailure;
            }
            verifyStable(source, before);
            if (!result.sha256().equalsIgnoreCase(sha256(source))) {
                throw new IOException("Source content changed before quarantine commit");
            }
            Files.delete(source);
            committed = true;
            return new Entry(id, source.getFileName().toString(), source.toString(), result.sha256(), result.size());
        } finally {
            Files.deleteIfExists(encryptedTemp);
            Files.deleteIfExists(metadataTemp);
            if (!committed) {
                Files.deleteIfExists(blob);
                Files.deleteIfExists(metadata);
            }
        }
    }

    synchronized List<Entry> list() throws IOException {
        List<Entry> entries = new ArrayList<>();
        try (DirectoryStream<Path> stream = Files.newDirectoryStream(AppPaths.quarantine(), "*.properties")) {
            for (Path metadata : stream) {
                if (Files.isSymbolicLink(metadata) || !Files.isRegularFile(metadata, LinkOption.NOFOLLOW_LINKS)) continue;
                Properties properties = readProperties(metadata);
                String id = properties.getProperty("id", "");
                if (!isUuid(id)) continue;
                Path blob = AppPaths.quarantine().resolve(id + ".blob");
                if (Files.isSymbolicLink(blob) || !Files.isRegularFile(blob, LinkOption.NOFOLLOW_LINKS)) continue;
                if (!FORMAT.equals(properties.getProperty("format"))) continue;
                long size;
                try { size = Long.parseLong(properties.getProperty("size", "-1")); }
                catch (NumberFormatException invalid) { continue; }
                if (size < 0) continue;
                entries.add(new Entry(id, properties.getProperty("name", "Unknown"),
                        properties.getProperty("original", ""), properties.getProperty("sha256", ""), size));
            }
        }
        entries.sort(Comparator.comparing(Entry::name, String.CASE_INSENSITIVE_ORDER));
        return List.copyOf(entries);
    }

    synchronized Path restore(String id) throws IOException {
        if (!isUuid(id)) throw new IOException("Invalid quarantine identifier");
        Path root = AppPaths.quarantine().toAbsolutePath().normalize();
        Path metadata = root.resolve(id + ".properties");
        Path blob = root.resolve(id + ".blob");
        if (Files.isSymbolicLink(metadata) || Files.isSymbolicLink(blob)
                || !Files.isRegularFile(metadata, LinkOption.NOFOLLOW_LINKS)
                || !Files.isRegularFile(blob, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("Quarantine entry not found");
        }
        Properties properties = readProperties(metadata);
        if (!id.equals(properties.getProperty("id"))
                || !FORMAT.equals(properties.getProperty("format"))) {
            throw new IOException("Quarantine metadata is invalid or unsupported");
        }
        String expectedHash = properties.getProperty("sha256", "");
        if (!expectedHash.matches("[0-9a-f]{64}")) throw new IOException("Quarantine metadata hash is invalid");
        Path destination = Path.of(properties.getProperty("original", "")).toAbsolutePath().normalize();
        if (destination.getParent() == null || destination.getFileName() == null
                || destination.startsWith(root)) throw new IOException("Invalid restore destination");
        validateParent(destination.getParent());
        Files.createDirectories(destination.getParent());
        validateParent(destination.getParent());
        if (Files.exists(destination, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("Restore destination already exists; overwrite is forbidden");
        }

        Path temporary = Files.createTempFile(destination.getParent(), ".bav-restore-", ".tmp");
        boolean restored = false;
        try {
            decrypt(blob, temporary, id, destination.toString());
            String actualHash = sha256(temporary);
            if (!expectedHash.equalsIgnoreCase(actualHash)) {
                throw new IOException("Quarantine authentication or digest verification failed");
            }
            if (Files.exists(destination, LinkOption.NOFOLLOW_LINKS)) {
                throw new IOException("Restore destination appeared during restore; overwrite is forbidden");
            }
            try {
                Files.move(temporary, destination);
            } catch (FileAlreadyExistsException collision) {
                throw new IOException("Restore destination already exists; overwrite is forbidden", collision);
            }
            if (!expectedHash.equalsIgnoreCase(sha256(destination))) {
                // Another actor may have replaced the destination after the no-overwrite move.
                // Preserve that path and keep the encrypted quarantine object for recovery.
                throw new IOException("Restored file failed post-move digest verification; quarantine entry retained");
            }
            restored = true;
            Files.delete(blob);
            Files.delete(metadata);
            return destination;
        } finally {
            Files.deleteIfExists(temporary);
            if (!restored) {
                // Keep the authenticated quarantine object available for another restore attempt.
            }
        }
    }

    private DigestAndSize encrypt(Path source, Path target, String id, String boundPath, BasicFileAttributes before) throws IOException {
        MessageDigest digest = digest();
        long size = 0L;
        int chunkIndex = 0;
        try (FileChannel input = FileChannel.open(source, StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS);
             FileChannel output = FileChannel.open(target, StandardOpenOption.CREATE_NEW, StandardOpenOption.WRITE)) {
            writeFully(output, ByteBuffer.wrap(MAGIC));
            ByteBuffer buffer = ByteBuffer.allocate(BUFFER_BYTES);
            while (true) {
                int count = input.read(buffer);
                if (count < 0) break;
                if (count == 0) continue;
                size = Math.addExact(size, count);
                if (size > MAX_QUARANTINE_BYTES) throw new IOException("Quarantine size limit exceeded");
                if (chunkIndex >= MAX_QUARANTINE_CHUNKS) throw new IOException("Quarantine chunk-count limit exceeded");
                buffer.flip();
                byte[] plain = new byte[buffer.remaining()];
                buffer.get(plain);
                digest.update(plain);

                byte[] iv = new byte[IV_BYTES];
                RANDOM.nextBytes(iv);
                byte[] encrypted;
                try {
                    Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
                    cipher.init(Cipher.ENCRYPT_MODE, key, new GCMParameterSpec(TAG_BITS, iv));
                    cipher.updateAAD(aad(id, boundPath, chunkIndex, plain.length));
                    encrypted = cipher.doFinal(plain);
                } catch (GeneralSecurityException failure) {
                    throw new IOException("AES-GCM quarantine chunk encryption failed", failure);
                }
                ByteBuffer length = ByteBuffer.allocate(Integer.BYTES).putInt(plain.length);
                length.flip();
                writeFully(output, length);
                writeFully(output, ByteBuffer.wrap(iv));
                writeFully(output, ByteBuffer.wrap(encrypted));
                chunkIndex++;
                buffer.clear();
            }
            ByteBuffer terminator = ByteBuffer.allocate(Integer.BYTES).putInt(0);
            terminator.flip();
            writeFully(output, terminator);
            output.force(true);
        } catch (ArithmeticException failure) {
            Files.deleteIfExists(target);
            throw new IOException("Quarantine size accounting overflow", failure);
        } catch (IOException failure) {
            Files.deleteIfExists(target);
            throw failure;
        }
        verifyStable(source, before);
        if (size != before.size()) {
            Files.deleteIfExists(target);
            throw new IOException("Source size changed during quarantine encryption");
        }
        return new DigestAndSize(HexFormat.of().formatHex(digest.digest()), size);
    }

    private void decrypt(Path source, Path target, String id, String boundPath) throws IOException {
        try (FileChannel input = FileChannel.open(source, StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS);
             FileChannel output = FileChannel.open(target, StandardOpenOption.WRITE, StandardOpenOption.TRUNCATE_EXISTING)) {
            if (input.size() < MAGIC.length + Integer.BYTES) {
                throw new IOException("Encrypted quarantine blob is truncated");
            }
            ByteBuffer magic = ByteBuffer.allocate(MAGIC.length);
            readFully(input, magic);
            magic.flip();
            byte[] actualMagic = new byte[MAGIC.length];
            magic.get(actualMagic);
            if (!MessageDigest.isEqual(MAGIC, actualMagic)) {
                throw new IOException("Unknown quarantine blob format");
            }

            long totalPlainBytes = 0L;
            int chunkIndex = 0;
            while (true) {
                ByteBuffer lengthBuffer = ByteBuffer.allocate(Integer.BYTES);
                readFully(input, lengthBuffer);
                lengthBuffer.flip();
                int plainLength = lengthBuffer.getInt();
                if (plainLength == 0) {
                    if (input.position() != input.size()) {
                        throw new IOException("Trailing data after quarantine stream terminator");
                    }
                    break;
                }
                if (plainLength < 1 || plainLength > BUFFER_BYTES) {
                    throw new IOException("Invalid quarantine chunk length");
                }
                if (chunkIndex >= MAX_QUARANTINE_CHUNKS) {
                    throw new IOException("Quarantine chunk-count limit exceeded");
                }
                long recordBytes = (long) IV_BYTES + plainLength + TAG_BITS / 8;
                if (recordBytes > input.size() - input.position()) {
                    throw new IOException("Truncated authenticated quarantine chunk");
                }
                byte[] iv = new byte[IV_BYTES];
                readFully(input, ByteBuffer.wrap(iv));
                byte[] encrypted = new byte[plainLength + TAG_BITS / 8];
                readFully(input, ByteBuffer.wrap(encrypted));

                byte[] plain;
                try {
                    Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
                    cipher.init(Cipher.DECRYPT_MODE, key, new GCMParameterSpec(TAG_BITS, iv));
                    cipher.updateAAD(aad(id, boundPath, chunkIndex, plainLength));
                    plain = cipher.doFinal(encrypted);
                } catch (GeneralSecurityException failure) {
                    throw new IOException("Quarantine chunk authentication failed", failure);
                }
                if (plain.length != plainLength) throw new IOException("Authenticated chunk length mismatch");
                totalPlainBytes = Math.addExact(totalPlainBytes, plain.length);
                if (totalPlainBytes > MAX_QUARANTINE_BYTES) {
                    throw new IOException("Restored quarantine object exceeds the configured size limit");
                }
                writeFully(output, ByteBuffer.wrap(plain));
                if (chunkIndex == Integer.MAX_VALUE) throw new IOException("Quarantine chunk counter exhausted");
                chunkIndex++;
            }
            output.force(true);
        } catch (ArithmeticException failure) {
            Files.deleteIfExists(target);
            throw new IOException("Quarantine restore size accounting overflow", failure);
        } catch (IOException failure) {
            Files.deleteIfExists(target);
            throw failure;
        }
    }

    private SecretKeySpec loadKey() throws IOException {
        Path path = AppPaths.dataDirectory().resolve("quarantine.key");
        if (Files.isSymbolicLink(path)) throw new IOException("Quarantine key must not be a symbolic link");
        if (Files.exists(path, LinkOption.NOFOLLOW_LINKS)) {
            if (!Files.isRegularFile(path, LinkOption.NOFOLLOW_LINKS) || Files.size(path) != 32) {
                throw new IOException("Quarantine key file is invalid; refusing to replace it automatically");
            }
            restrictFile(path);
            return new SecretKeySpec(Files.readAllBytes(path), "AES");
        }
        byte[] generated = new byte[32];
        RANDOM.nextBytes(generated);
        try (FileChannel channel = FileChannel.open(path, StandardOpenOption.CREATE_NEW, StandardOpenOption.WRITE)) {
            writeFully(channel, ByteBuffer.wrap(generated));
            channel.force(true);
        } catch (FileAlreadyExistsException race) {
            return loadKey();
        } catch (IOException failure) {
            Files.deleteIfExists(path);
            throw failure;
        }
        restrictFile(path);
        return new SecretKeySpec(generated, "AES");
    }

    private static byte[] aad(String id, String boundPath, int chunkIndex, int plainLength) {
        byte[] idBytes = id.getBytes(StandardCharsets.US_ASCII);
        byte[] pathBytes = boundPath.getBytes(StandardCharsets.UTF_8);
        ByteBuffer associated = ByteBuffer.allocate(Integer.BYTES + idBytes.length
                + Integer.BYTES + pathBytes.length + Integer.BYTES * 2);
        associated.putInt(idBytes.length).put(idBytes);
        associated.putInt(pathBytes.length).put(pathBytes);
        associated.putInt(chunkIndex).putInt(plainLength);
        return associated.array();
    }

    private static void verifyPrivateDirectory(Path path) throws IOException {
        if (Files.isSymbolicLink(path) || !Files.isDirectory(path, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("BAV data and quarantine directories must be real directories");
        }
        try { Files.setPosixFilePermissions(path, PosixFilePermissions.fromString("rwx------")); }
        catch (UnsupportedOperationException ignored) { }
    }

    private static void restrictFile(Path path) throws IOException {
        try { Files.setPosixFilePermissions(path, PosixFilePermissions.fromString("rw-------")); }
        catch (UnsupportedOperationException ignored) { }
    }

    private static void writeProperties(Path path, Properties properties) throws IOException {
        try (FileChannel channel = FileChannel.open(path, StandardOpenOption.CREATE_NEW, StandardOpenOption.WRITE)) {
            ByteArrayOutputStream bytes = new ByteArrayOutputStream();
            properties.store(bytes, "BAV encrypted quarantine metadata");
            writeFully(channel, ByteBuffer.wrap(bytes.toByteArray()));
            channel.force(true);
        }
        restrictFile(path);
    }

    private static Properties readProperties(Path path) throws IOException {
        Properties properties = new Properties();
        try (InputStream input = Files.newInputStream(path, LinkOption.NOFOLLOW_LINKS)) {
            properties.load(input);
        }
        return properties;
    }

    private static void validateParent(Path parent) throws IOException {
        Path current = parent.getRoot();
        for (Path component : parent) {
            current = current == null ? component : current.resolve(component);
            if (Files.exists(current, LinkOption.NOFOLLOW_LINKS) && Files.isSymbolicLink(current)) {
                throw new IOException("Restore refused because a parent path contains a symbolic link");
            }
        }
    }

    private static void moveNew(Path source, Path target) throws IOException {
        try { Files.move(source, target, StandardCopyOption.ATOMIC_MOVE); }
        catch (AtomicMoveNotSupportedException unsupported) { Files.move(source, target); }
    }

    private static void verifyStable(Path path, BasicFileAttributes before) throws IOException {
        BasicFileAttributes after = Files.readAttributes(path, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (after.isSymbolicLink() || !after.isRegularFile() || after.size() != before.size()
                || !after.lastModifiedTime().equals(before.lastModifiedTime())
                || (before.fileKey() != null && !before.fileKey().equals(after.fileKey()))) {
            throw new IOException("Source file changed during quarantine operation");
        }
    }

    private static void writeFully(FileChannel channel, ByteBuffer buffer) throws IOException {
        while (buffer.hasRemaining()) channel.write(buffer);
    }

    private static void readFully(FileChannel channel, ByteBuffer buffer) throws IOException {
        while (buffer.hasRemaining()) {
            int count = channel.read(buffer);
            if (count < 0) throw new IOException("Unexpected end of encrypted quarantine blob");
        }
    }

    private static MessageDigest digest() {
        try { return MessageDigest.getInstance("SHA-256"); }
        catch (NoSuchAlgorithmException impossible) { throw new IllegalStateException(impossible); }
    }

    static String sha256(Path file) throws IOException {
        MessageDigest digest = digest();
        try (InputStream input = Files.newInputStream(file, LinkOption.NOFOLLOW_LINKS)) {
            byte[] buffer = new byte[BUFFER_BYTES];
            int count;
            while ((count = input.read(buffer)) >= 0) if (count > 0) digest.update(buffer, 0, count);
        }
        return HexFormat.of().formatHex(digest.digest());
    }

    private static boolean isUuid(String value) {
        return value != null && value.matches("[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}");
    }

    private record DigestAndSize(String sha256, long size) { }
}

final class ScanWatcher implements AutoCloseable {
    private static final int MAX_WATCHED_DIRECTORIES = 4096;
    private final ScannerEngine engine;
    private final Consumer<ScanResult.Finding> findings;
    private volatile boolean running;
    private WatchService watch;
    private Thread thread;
    ScanWatcher(ScannerEngine engine, Consumer<ScanResult.Finding> findings) { this.engine = engine; this.findings = findings; }

    synchronized void start(Path selected) throws IOException {
        if (running) throw new IOException("Наблюдение уже запущено.");
        if (selected == null || Files.isSymbolicLink(selected) || !Files.isDirectory(selected, LinkOption.NOFOLLOW_LINKS))
            throw new IOException("Выберите существующую папку, не символическую ссылку.");
        watch = FileSystems.getDefault().newWatchService();
        Map<WatchKey, Path> keys = new HashMap<>();
        try (var paths = Files.walk(selected, ScannerEngine.MAX_DEPTH)) {
            paths.filter(p -> Files.isDirectory(p, LinkOption.NOFOLLOW_LINKS) && !Files.isSymbolicLink(p))
                    .limit(MAX_WATCHED_DIRECTORIES).forEach(p -> register(p, keys));
        }
        running = true;
        thread = new Thread(() -> loop(keys), "beelzebub-live-guard"); thread.setDaemon(true); thread.start();
    }
    private void register(Path path, Map<WatchKey, Path> keys) {
        if (keys.size() >= MAX_WATCHED_DIRECTORIES || keys.containsValue(path)) return;
        try { keys.put(path.register(watch, StandardWatchEventKinds.ENTRY_CREATE, StandardWatchEventKinds.ENTRY_MODIFY), path); }
        catch (IOException ignored) {}
    }
    private void loop(Map<WatchKey, Path> keys) {
        while (running) {
            WatchKey key;
            try { key = watch.take(); }
            catch (InterruptedException e) { Thread.currentThread().interrupt(); break; }
            catch (ClosedWatchServiceException e) { break; }
            Path parent = keys.get(key);
            if (parent != null) for (WatchEvent<?> event : key.pollEvents()) {
                if (event.kind() == StandardWatchEventKinds.OVERFLOW) continue;
                Path changed = parent.resolve((Path) event.context());
                try {
                    if (Files.isSymbolicLink(changed)) continue;
                    if (Files.isDirectory(changed, LinkOption.NOFOLLOW_LINKS) && event.kind() == StandardWatchEventKinds.ENTRY_CREATE) {
                        try (var paths = Files.walk(changed, ScannerEngine.MAX_DEPTH)) {
                            paths.filter(p -> Files.isDirectory(p, LinkOption.NOFOLLOW_LINKS) && !Files.isSymbolicLink(p)).limit(MAX_WATCHED_DIRECTORIES).forEach(p -> register(p, keys));
                        }
                    } else if (Files.isRegularFile(changed, LinkOption.NOFOLLOW_LINKS)) {
                        ScanResult.Finding finding = engine.scanFile(changed);
                        if (finding != null) findings.accept(finding);
                    }
                } catch (IOException | SecurityException ignored) {}
            }
            if (!key.reset()) keys.remove(key);
        }
    }
    boolean isRunning() { return running; }
    @Override public synchronized void close() {
        running = false;
        if (watch != null) try { watch.close(); } catch (IOException ignored) {}
        if (thread != null) thread.interrupt();
        watch = null; thread = null;
    }
}
