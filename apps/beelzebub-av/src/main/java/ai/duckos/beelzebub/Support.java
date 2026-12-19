package ai.duckos.beelzebub;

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
                  boolean cancelled, boolean timedOut, boolean budgetExceeded,
                  Duration duration, List<Finding> findings) {
    record Finding(Path path, String sha256, String name, String severity, String reason, long size) {}
    long threatsFound() { return findings.size(); }
    boolean coverageComplete() {
        return !cancelled && !timedOut && !budgetExceeded && skipped == 0 && failures == 0;
    }
}

final class QuarantineService {
    private static final long MAX_METADATA_BYTES = 64L * 1024;
    private static final Pattern UUID_PATTERN = Pattern.compile(
            "^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}$");
    private static final Pattern SHA256_PATTERN = Pattern.compile("^[0-9a-f]{64}$");

    record Entry(String id, String name, String originalPath, String sha256, long size) {}

    QuarantineService() throws IOException {
        Files.createDirectories(AppPaths.dataDirectory());
        requireDirectory(AppPaths.dataDirectory(), "Каталог данных BAV должен быть обычной директорией.");
        secureDirectory(AppPaths.dataDirectory());

        Files.createDirectories(AppPaths.quarantine());
        requireDirectory(AppPaths.quarantine(), "Каталог карантина должен быть обычной директорией.");
        secureDirectory(AppPaths.quarantine());
    }

    synchronized Entry quarantine(Path selected) throws IOException {
        if (selected == null || Files.isSymbolicLink(selected)
                || !Files.isRegularFile(selected, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("В карантин можно переместить только обычный файл, не ссылку.");
        }

        Path file = selected.toAbsolutePath().normalize();
        Path quarantineRoot = AppPaths.quarantine().toAbsolutePath().normalize();
        if (file.startsWith(quarantineRoot)) {
            throw new IOException("Файл уже в карантине.");
        }

        java.nio.file.attribute.BasicFileAttributes before = readRegularFile(file);
        String hash = sha256(file);
        verifyStableFile(file, before);

        String id = UUID.randomUUID().toString();
        Path stored = quarantineRoot.resolve(id + ".blob");
        Path metadata = quarantineRoot.resolve(id + ".properties");
        Path metadataTemporary = Files.createTempFile(quarantineRoot, id + "-", ".tmp");
        boolean sourceMoved = false;
        boolean metadataPublished = false;

        Properties properties = new Properties();
        properties.setProperty("version", "1");
        properties.setProperty("id", id);
        properties.setProperty("name", file.getFileName().toString());
        properties.setProperty("original", file.toString());
        properties.setProperty("sha256", hash);
        properties.setProperty("size", Long.toString(before.size()));
        properties.setProperty("quarantined_utc", java.time.Instant.now().toString());

        try {
            writeMetadata(metadataTemporary, properties);
            moveWithoutReplacement(file, stored);
            sourceMoved = true;
            secureFile(stored);

            if (!hash.equals(sha256(stored))) {
                throw new IOException("Содержимое изменилось при перемещении в карантин.");
            }

            moveWithoutReplacement(metadataTemporary, metadata);
            metadataPublished = true;

            return new Entry(id, file.getFileName().toString(), file.toString(), hash,
                    Files.size(stored));
        } catch (IOException failure) {
            if (sourceMoved && !metadataPublished
                    && !Files.exists(file, LinkOption.NOFOLLOW_LINKS)) {
                try {
                    moveWithoutReplacement(stored, file);
                } catch (IOException rollbackFailure) {
                    failure.addSuppressed(rollbackFailure);
                }
            }
            throw failure;
        } finally {
            Files.deleteIfExists(metadataTemporary);
        }
    }

    synchronized List<Entry> list() throws IOException {
        List<Entry> result = new ArrayList<>();
        try (DirectoryStream<Path> stream =
                     Files.newDirectoryStream(AppPaths.quarantine(), "*.properties")) {
            for (Path metadata : stream) {
                if (Files.isSymbolicLink(metadata)
                        || !Files.isRegularFile(metadata, LinkOption.NOFOLLOW_LINKS)
                        || Files.size(metadata) > MAX_METADATA_BYTES) {
                    continue;
                }

                Properties properties;
                try {
                    properties = readMetadata(metadata);
                } catch (IOException | IllegalArgumentException malformed) {
                    continue;
                }

                String id = properties.getProperty("id", "");
                String name = properties.getProperty("name", "");
                String original = properties.getProperty("original", "");
                String hash = properties.getProperty("sha256", "");
                if (!UUID_PATTERN.matcher(id).matches()
                        || !metadata.getFileName().toString().equals(id + ".properties")
                        || name.isBlank() || name.length() > 255
                        || original.isBlank() || original.length() > 4096
                        || !SHA256_PATTERN.matcher(hash).matches()) {
                    continue;
                }

                Path blob = AppPaths.quarantine().resolve(id + ".blob");
                if (Files.isSymbolicLink(blob)
                        || !Files.isRegularFile(blob, LinkOption.NOFOLLOW_LINKS)
                        || Files.size(blob) > ScannerEngine.MAX_FILE_BYTES) {
                    continue;
                }
                result.add(new Entry(id, name, original, hash, Files.size(blob)));
            }
        }
        result.sort(Comparator.comparing(Entry::name, String.CASE_INSENSITIVE_ORDER));
        return result;
    }

    synchronized Path restore(String id) throws IOException {
        if (id == null || !UUID_PATTERN.matcher(id).matches()) {
            throw new IOException("Некорректный идентификатор.");
        }

        Path quarantineRoot = AppPaths.quarantine().toAbsolutePath().normalize();
        Path metadata = quarantineRoot.resolve(id + ".properties");
        Path blob = quarantineRoot.resolve(id + ".blob");
        if (Files.isSymbolicLink(metadata) || Files.isSymbolicLink(blob)
                || !Files.isRegularFile(metadata, LinkOption.NOFOLLOW_LINKS)
                || !Files.isRegularFile(blob, LinkOption.NOFOLLOW_LINKS)
                || Files.size(metadata) > MAX_METADATA_BYTES
                || Files.size(blob) > ScannerEngine.MAX_FILE_BYTES) {
            throw new IOException("Объект карантина не найден или имеет недопустимый формат.");
        }

        Properties properties = readMetadata(metadata);
        if (!id.equalsIgnoreCase(properties.getProperty("id", ""))
                || !"1".equals(properties.getProperty("version", ""))) {
            throw new IOException("Версия или идентификатор метаданных карантина не совпадают.");
        }

        String expectedHash = properties.getProperty("sha256", "");
        if (!SHA256_PATTERN.matcher(expectedHash).matches()
                || !expectedHash.equals(sha256(blob))) {
            throw new IOException("Хеш карантинного объекта не совпадает с метаданными.");
        }

        String original = properties.getProperty("original", "");
        if (original.isBlank() || original.length() > 4096) {
            throw new IOException("Некорректный исходный путь.");
        }
        Path destination;
        try {
            destination = Path.of(original).toAbsolutePath().normalize();
        } catch (InvalidPathException invalid) {
            throw new IOException("Исходный путь в метаданных некорректен.", invalid);
        }

        Path parent = destination.getParent();
        if (parent == null || destination.getFileName() == null) {
            throw new IOException("Некорректный исходный путь.");
        }
        rejectSymlinkParents(parent);
        Files.createDirectories(parent);
        rejectSymlinkParents(parent);
        if (Files.exists(destination, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("Исходный путь занят. Перезапись запрещена.");
        }

        moveWithoutReplacement(blob, destination);
        try {
            if (!expectedHash.equals(sha256(destination))) {
                throw new IOException("Восстановленный файл не прошёл повторную проверку целостности.");
            }
        } catch (IOException verificationFailure) {
            try {
                moveWithoutReplacement(destination, blob);
            } catch (IOException rollbackFailure) {
                verificationFailure.addSuppressed(rollbackFailure);
            }
            throw verificationFailure;
        }
        Files.delete(metadata);
        return destination;
    }

    private static java.nio.file.attribute.BasicFileAttributes readRegularFile(Path path)
            throws IOException {
        java.nio.file.attribute.BasicFileAttributes attributes = Files.readAttributes(
                path, java.nio.file.attribute.BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (!attributes.isRegularFile() || Files.isSymbolicLink(path)) {
            throw new IOException("Ожидался обычный файл без символической ссылки.");
        }
        return attributes;
    }

    private static void verifyStableFile(Path path,
            java.nio.file.attribute.BasicFileAttributes before) throws IOException {
        java.nio.file.attribute.BasicFileAttributes after = readRegularFile(path);
        if ((before.fileKey() != null && !Objects.equals(before.fileKey(), after.fileKey()))
                || before.size() != after.size()
                || !before.lastModifiedTime().equals(after.lastModifiedTime())) {
            throw new IOException("Файл изменился во время операции; действие отменено.");
        }
    }

    private static void rejectSymlinkParents(Path parent) throws IOException {
        Path root = parent.getRoot();
        Path current = root;
        for (Path part : parent) {
            current = current == null ? part : current.resolve(part);
            if (Files.exists(current, LinkOption.NOFOLLOW_LINKS)
                    && Files.isSymbolicLink(current)) {
                throw new IOException("Операция остановлена: путь содержит символическую ссылку.");
            }
        }
    }

    private static Properties readMetadata(Path path) throws IOException {
        if (Files.isSymbolicLink(path)
                || !Files.isRegularFile(path, LinkOption.NOFOLLOW_LINKS)
                || Files.size(path) > MAX_METADATA_BYTES) {
            throw new IOException("Метаданные карантина повреждены или превышают лимит.");
        }
        Properties properties = new Properties();
        try (InputStream input = Files.newInputStream(path, LinkOption.NOFOLLOW_LINKS)) {
            properties.load(input);
        }
        return properties;
    }

    private static void writeMetadata(Path path, Properties properties) throws IOException {
        try (java.nio.channels.FileChannel channel = java.nio.channels.FileChannel.open(
                path, StandardOpenOption.WRITE, StandardOpenOption.TRUNCATE_EXISTING,
                LinkOption.NOFOLLOW_LINKS)) {
            java.io.OutputStream output = java.nio.channels.Channels.newOutputStream(channel);
            properties.store(output, "Beelzebub AV quarantine metadata");
            output.flush();
            channel.force(true);
        }
        secureFile(path);
    }

    private static void moveWithoutReplacement(Path source, Path destination) throws IOException {
        if (Files.exists(destination, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException("Целевой объект уже существует; перезапись запрещена.");
        }
        // Do not request ATOMIC_MOVE here: providers may replace an existing target
        // during an atomic move. The default move semantics preserve no-clobber.
        Files.move(source, destination);
    }

    private static void requireDirectory(Path directory, String message) throws IOException {
        if (Files.isSymbolicLink(directory)
                || !Files.isDirectory(directory, LinkOption.NOFOLLOW_LINKS)) {
            throw new IOException(message);
        }
    }

    private static void secureDirectory(Path directory) throws IOException {
        try {
            Files.setPosixFilePermissions(directory, PosixFilePermissions.fromString("rwx------"));
        } catch (UnsupportedOperationException ignored) {
            // Windows ACLs are inherited from the user-profile data directory.
        }
    }

    private static void secureFile(Path file) throws IOException {
        try {
            Files.setPosixFilePermissions(file, PosixFilePermissions.fromString("rw-------"));
        } catch (UnsupportedOperationException ignored) {
            // Windows ACLs are inherited from the protected quarantine directory.
        }
    }

    static String sha256(Path file) throws IOException {
        java.nio.file.attribute.BasicFileAttributes before = readRegularFile(file);
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            Set<java.nio.file.OpenOption> options =
                    Set.of(StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS);
            try (java.nio.channels.SeekableByteChannel channel = Files.newByteChannel(file, options);
                 InputStream input = java.nio.channels.Channels.newInputStream(channel)) {
                byte[] buffer = new byte[65536];
                int read;
                while ((read = input.read(buffer)) != -1) {
                    digest.update(buffer, 0, read);
                }
            }
            verifyStableFile(file, before);
            return HexFormat.of().formatHex(digest.digest());
        } catch (NoSuchAlgorithmException impossible) {
            throw new IllegalStateException(impossible);
        }
    }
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
