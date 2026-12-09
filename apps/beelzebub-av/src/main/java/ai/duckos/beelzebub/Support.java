package ai.duckos.beelzebub;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.nio.file.attribute.PosixFilePermissions;
import java.security.*;
import java.time.*;
import java.util.*;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.function.Consumer;
import java.util.regex.Pattern;

final class AppPaths {
    private AppPaths() {}
    static Path dataDirectory() {
        String override = System.getProperty("duckos.beelzebub.data");
        if (override == null || override.isBlank()) override = System.getenv("BAV_DATA_DIR");
        if (override != null && !override.isBlank()) return Path.of(override).toAbsolutePath().normalize();
        String os = System.getProperty("os.name", "").toLowerCase(Locale.ROOT);
        if (os.contains("win")) {
            String base = System.getenv("LOCALAPPDATA");
            return Path.of(base == null || base.isBlank() ? System.getProperty("user.home") + "/AppData/Local" : base,
                    "DuckOS", "BeelzebubAV");
        }
        String base = System.getenv("XDG_DATA_HOME");
        return Path.of(base == null || base.isBlank() ? System.getProperty("user.home") + "/.local/share" : base,
                "duckos", "beelzebub-av");
    }
    static Path quarantine() { return dataDirectory().resolve("quarantine"); }
    static Path localSignatures() { return dataDirectory().resolve("signatures.local"); }
    static Path events() { return dataDirectory().resolve("events"); }
}

final class SignatureCatalog {
    private static final Pattern HASH = Pattern.compile("^[0-9a-fA-F]{64}$");
    private static final long MAX_FEED_BYTES = 32L * 1024 * 1024;
    private static final int MAX_INDICATORS = 250_000;
    private static final int MAX_LINE_CHARS = 512;
    record Indicator(String sha256, String label, String severity) {}
    private final Map<String, Indicator> indicators = new LinkedHashMap<>();

    SignatureCatalog() throws IOException {
        try (InputStream in = getClass().getResourceAsStream("/signatures.sha256")) {
            if (in != null) try (BufferedReader reader = new BufferedReader(new InputStreamReader(in, StandardCharsets.UTF_8))) {
                read(reader);
            }
        }
        Path local = AppPaths.localSignatures();
        if (Files.isRegularFile(local, LinkOption.NOFOLLOW_LINKS) && !Files.isSymbolicLink(local)) {
            if (Files.size(local) > MAX_FEED_BYTES) throw new IOException("Локальная база индикаторов превышает 32 МиБ.");
            try (BufferedReader reader = Files.newBufferedReader(local, StandardCharsets.UTF_8)) { read(reader); }
        }
    }

    private void read(BufferedReader reader) throws IOException {
        String line; long total = 0;
        while ((line = reader.readLine()) != null) {
            total += line.length() + 1L;
            if (total > MAX_FEED_BYTES || line.length() > MAX_LINE_CHARS)
                throw new IOException("Локальная база индикаторов превышает допустимый размер.");
            String[] parts = line.strip().split("\\|", 3);
            if (parts.length != 3 || !HASH.matcher(parts[0]).matches()) continue;
            String severity = parts[1].toUpperCase(Locale.ROOT);
            if (!severity.equals("HIGH") && !severity.equals("CRITICAL")) continue;
            String hash = parts[0].toLowerCase(Locale.ROOT);
            if (!indicators.containsKey(hash) && indicators.size() >= MAX_INDICATORS)
                throw new IOException("В базе превышен лимит в 250 000 индикаторов.");
            indicators.put(hash, new Indicator(hash, parts[2].strip(), severity));
        }
    }
    Indicator find(String hash) { return indicators.get(hash.toLowerCase(Locale.ROOT)); }
    int size() { return indicators.size(); }

    synchronized int importFile(Path source) throws IOException {
        if (source == null || Files.isSymbolicLink(source) || !Files.isRegularFile(source, LinkOption.NOFOLLOW_LINKS))
            throw new IOException("Выберите обычный файл базы индикаторов, не символическую ссылку.");
        if (Files.size(source) > MAX_FEED_BYTES) throw new IOException("Файл базы индикаторов превышает 32 МиБ.");
        Map<String, Indicator> imported = new LinkedHashMap<>();
        try (BufferedReader reader = Files.newBufferedReader(source, StandardCharsets.UTF_8)) {
            String line; int n = 0; long total = 0;
            while ((line = reader.readLine()) != null) {
                n++; total += line.length() + 1L;
                if (total > MAX_FEED_BYTES || line.length() > MAX_LINE_CHARS) throw new IOException("Строка или размер базы индикаторов превышает лимит.");
                String value = line.strip();
                if (value.isEmpty() || value.startsWith("#")) continue;
                String[] parts = value.split("\\|", 3);
                if (parts.length != 3 || !HASH.matcher(parts[0]).matches())
                    throw new IOException("Некорректная строка " + n + ". Формат: SHA256|HIGH|label");
                String severity = parts[1].toUpperCase(Locale.ROOT);
                if (!severity.equals("HIGH") && !severity.equals("CRITICAL"))
                    throw new IOException("Недопустимый уровень в строке " + n + ": HIGH или CRITICAL.");
                String hash = parts[0].toLowerCase(Locale.ROOT);
                imported.put(hash, new Indicator(hash, parts[2].strip(), severity));
                if (imported.size() > MAX_INDICATORS) throw new IOException("В импортируемой базе больше 250 000 индикаторов.");
            }
        }
        if (imported.isEmpty()) throw new IOException("В файле нет корректных SHA-256 индикаторов.");
        Files.createDirectories(AppPaths.dataDirectory());
        Path destination = AppPaths.localSignatures();
        if (Files.isSymbolicLink(destination)) throw new IOException("Локальная база не должна быть символической ссылкой.");
        Map<String, Indicator> merged = new LinkedHashMap<>(indicators);
        long newHashes = imported.keySet().stream().filter(hash -> !merged.containsKey(hash)).count();
        if (merged.size() + newHashes > MAX_INDICATORS) throw new IOException("Объединённая база превышает 250 000 индикаторов.");
        merged.putAll(imported);
        Path temporary = Files.createTempFile(AppPaths.dataDirectory(), "signatures-", ".tmp");
        StringBuilder body = new StringBuilder("# DuckOS Beelzebub AV local SHA-256 indicators v1\n");
        merged.values().forEach(item -> body.append(item.sha256()).append('|').append(item.severity()).append('|')
                .append(item.label().replace('\n', ' ')).append('\n'));
        Files.writeString(temporary, body, StandardCharsets.UTF_8);
        try { Files.move(temporary, destination, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING); }
        catch (IOException noAtomicMove) { Files.move(temporary, destination, StandardCopyOption.REPLACE_EXISTING); }
        indicators.clear(); indicators.putAll(merged);
        return imported.size();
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
