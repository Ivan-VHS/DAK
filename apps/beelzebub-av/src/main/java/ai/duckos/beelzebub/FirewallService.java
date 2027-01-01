package ai.duckos.beelzebub;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.Inet6Address;
import java.net.InetAddress;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.attribute.PosixFilePermission;
import java.time.Duration;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Properties;
import java.util.Set;
import java.util.TreeSet;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.TimeoutException;

/**
 * BAV's optional Linux host-firewall adapter.
 *
 * It owns exactly one nftables table, keeps its base-chain policy at ACCEPT,
 * and adds only explicit drop rules requested by the user. It is not the
 * native DAK kernel firewall; that enforcement boundary is still pending.
 */
final class FirewallService {
    static final String TABLE = "dak_bav_guard";
    static final String OWNER_MARKER = "dak-bav-firewall-v1";
    private static final String POLICY_SCHEMA = "dak.bav.firewall-policy.v1";
    private static final int MAX_RULES = 512;
    private static final long MAX_POLICY_BYTES = 64 * 1024;
    private static final int MAX_OUTPUT_BYTES = 32 * 1024;
    private static final Duration COMMAND_TIMEOUT = Duration.ofSeconds(90);

    enum State { ACTIVE, INACTIVE, NEEDS_AUTH, UNSUPPORTED, CONFLICT, ERROR }

    record Status(State state, String detail) {}

    record Rule(String type, String value) implements Comparable<Rule> {
        Rule {
            if (type == null || value == null) throw new IllegalArgumentException("Rule fields cannot be null.");
        }

        String display() {
            return switch (type) {
                case "ip4", "ip6" -> "IP-АДРЕС  ·  " + value;
                case "tcp" -> "TCP-ПОРТ  ·  " + value;
                case "udp" -> "UDP-ПОРТ  ·  " + value;
                default -> type + "  ·  " + value;
            };
        }

        @Override public String toString() { return display(); }

        @Override public int compareTo(Rule other) {
            int byType = type.compareTo(other.type);
            return byType != 0 ? byType : value.compareTo(other.value);
        }
    }

    private record ProcessResult(int exitCode, String output) {}

    private final Path dataDirectory;
    private final Path policyFile;
    private final TreeSet<Rule> rules = new TreeSet<>();

    FirewallService() {
        dataDirectory = resolveDataDirectory();
        policyFile = dataDirectory.resolve("firewall-policy.v1");
    }

    synchronized void loadPolicy() throws IOException {
        ensurePrivateDirectory();
        rules.clear();
        if (!Files.exists(policyFile, LinkOption.NOFOLLOW_LINKS)) return;
        if (Files.isSymbolicLink(policyFile)
                || !Files.isRegularFile(policyFile, LinkOption.NOFOLLOW_LINKS)
                || Files.size(policyFile) > MAX_POLICY_BYTES) {
            throw new IOException("Файл политики firewall повреждён или имеет недопустимый тип/размер.");
        }

        Properties properties = new Properties();
        try (InputStream input = Files.newInputStream(policyFile)) {
            properties.load(input);
        }
        if (!POLICY_SCHEMA.equals(properties.getProperty("schema"))) {
            throw new IOException("Неизвестная версия локальной политики firewall.");
        }
        int count;
        try { count = Integer.parseInt(properties.getProperty("count", "-1")); }
        catch (NumberFormatException error) { throw new IOException("Некорректное число правил firewall.", error); }
        if (count < 0 || count > MAX_RULES) throw new IOException("Число правил firewall превышает лимит.");

        for (int index = 0; index < count; index++) {
            String encoded = properties.getProperty("rule." + index, "");
            String[] parts = encoded.split("\\|", 2);
            if (parts.length != 2) throw new IOException("Некорректная запись firewall rule #" + index + ".");
            Rule parsed = validateStoredRule(parts[0], parts[1]);
            if (!rules.add(parsed)) throw new IOException("В политике обнаружено повторяющееся правило.");
        }
    }

    synchronized List<Rule> rules() { return List.copyOf(rules); }

    synchronized Rule addAddress(String input) throws IOException {
        String address = normalizeAddress(input);
        Rule rule = new Rule(address.contains(":") ? "ip6" : "ip4", address);
        addRule(rule);
        return rule;
    }

    synchronized Rule addPort(String protocol, String input) throws IOException {
        String kind = protocol == null ? "" : protocol.toLowerCase(Locale.ROOT);
        if (!kind.equals("tcp") && !kind.equals("udp")) throw new IOException("Выберите TCP или UDP.");
        int port = parsePort(input);
        Rule rule = new Rule(kind, Integer.toString(port));
        addRule(rule);
        return rule;
    }

    synchronized void remove(Rule rule) throws IOException {
        if (rule == null || !rules.contains(rule)) return;
        TreeSet<Rule> next = new TreeSet<>(rules);
        next.remove(rule);
        persist(next);
        rules.clear();
        rules.addAll(next);
    }

    private void addRule(Rule rule) throws IOException {
        if (rules.contains(rule)) throw new IOException("Такое правило уже добавлено.");
        if (rules.size() >= MAX_RULES) throw new IOException("Достигнут лимит в " + MAX_RULES + " правил.");
        TreeSet<Rule> next = new TreeSet<>(rules);
        next.add(rule);
        persist(next);
        rules.clear();
        rules.addAll(next);
    }

    synchronized Status inspect(boolean requestAuthorization) {
        if (!isLinux()) return new Status(State.UNSUPPORTED, "Адаптер nftables работает только в Linux. Нативный фильтр ДАК ещё не подключён.");
        Path nft = findExecutable("nft", "/usr/sbin/nft", "/sbin/nft", "/usr/bin/nft");
        if (nft == null) return new Status(State.UNSUPPORTED, "Команда nft не найдена. Установите nftables в системном окружении.");

        try {
            ProcessResult result = requestAuthorization
                    ? runPrivileged(nft, List.of("list", "table", "inet", TABLE))
                    : runCommand(List.of(nft.toString(), "list", "table", "inet", TABLE));
            return statusFromProbe(result);
        } catch (IOException error) {
            return new Status(State.ERROR, safeMessage(error));
        }
    }

    synchronized Status apply() throws IOException {
        ensureLinuxSupport();
        if (rules.isEmpty()) throw new IOException("Список пуст. Добавьте IP-адрес или порт перед применением.");
        Path nft = requireExecutable("nft", "/usr/sbin/nft", "/sbin/nft", "/usr/bin/nft");
        ProcessResult probe = runPrivileged(nft, List.of("list", "table", "inet", TABLE));
        boolean exists = probe.exitCode() == 0;
        if (exists && !isOwnedTable(probe.output())) {
            throw new IOException("Таблица inet " + TABLE + " уже существует и не принадлежит BAV. Она не будет изменена.");
        }
        if (!exists && !isMissingTable(probe.output())) {
            throw new IOException("Не удалось безопасно проверить таблицу firewall: " + safeOutput(probe.output()));
        }

        String script = renderNftScript(rules, exists);
        Path rulesFile = writePrivateRulesFile(script);
        try {
            ProcessResult applied = runPrivileged(nft, List.of("-f", rulesFile.toString()));
            if (applied.exitCode() != 0) {
                throw new IOException("nftables отклонил набор правил: " + safeOutput(applied.output()));
            }
        } finally {
            Files.deleteIfExists(rulesFile);
        }
        return new Status(State.ACTIVE, "Таблица inet " + TABLE + " применена. Правил: " + rules.size() + ". Политика цепочек остаётся ACCEPT.");
    }

    synchronized Status disable() throws IOException {
        ensureLinuxSupport();
        Path nft = requireExecutable("nft", "/usr/sbin/nft", "/sbin/nft", "/usr/bin/nft");
        ProcessResult probe = runPrivileged(nft, List.of("list", "table", "inet", TABLE));
        if (probe.exitCode() != 0) {
            if (isMissingTable(probe.output())) return new Status(State.INACTIVE, "Таблица BAV уже отсутствует. Другие правила не затронуты.");
            throw new IOException("Не удалось безопасно проверить таблицу firewall: " + safeOutput(probe.output()));
        }
        if (!isOwnedTable(probe.output())) {
            throw new IOException("Таблица inet " + TABLE + " не содержит маркер владельца BAV. Удаление запрещено.");
        }
        ProcessResult removed = runPrivileged(nft, List.of("delete", "table", "inet", TABLE));
        if (removed.exitCode() != 0) throw new IOException("Не удалось удалить таблицу BAV: " + safeOutput(removed.output()));
        return new Status(State.INACTIVE, "Удалена только таблица inet " + TABLE + ". Остальные таблицы и правила не изменены.");
    }

    static String normalizeAddress(String input) throws IOException {
        if (input == null) throw new IOException("Введите IP-адрес.");
        String value = input.trim();
        if (value.isEmpty() || value.length() > 64) throw new IOException("Введите корректный IPv4- или IPv6-адрес.");

        try {
            InetAddress address;
            if (value.matches("[0-9.]+")) {
                String[] octets = value.split("\\.", -1);
                if (octets.length != 4) throw new IOException("IPv4 должен содержать четыре октета.");
                StringBuilder canonical = new StringBuilder();
                for (int index = 0; index < octets.length; index++) {
                    String octet = octets[index];
                    if (octet.isEmpty() || (octet.length() > 1 && octet.charAt(0) == '0'))
                        throw new IOException("IPv4-октеты должны быть записаны без ведущих нулей.");
                    int number;
                    try { number = Integer.parseInt(octet); }
                    catch (NumberFormatException error) { throw new IOException("Некорректный IPv4-октет.", error); }
                    if (number < 0 || number > 255) throw new IOException("IPv4-октет должен быть в диапазоне 0–255.");
                    if (index > 0) canonical.append('.');
                    canonical.append(number);
                }
                String normalized = canonical.toString();
                int firstOctet = Integer.parseInt(octets[0]);
                if (normalized.equals("0.0.0.0") || normalized.equals("255.255.255.255")
                        || firstOctet == 127 || (firstOctet >= 224 && firstOctet <= 239)
                        || normalized.startsWith("169.254.")) {
                    throw new IOException("Этот специальный IPv4-адрес нельзя блокировать через BAV.");
                }
                return normalized;
            }

            if (!value.contains(":") || !value.matches("[0-9a-fA-F:]+"))
                throw new IOException("Разрешены только числовые IP-адреса, без DNS-имён и зональных суффиксов.");
            address = InetAddress.getByName(value);
            if (!(address instanceof Inet6Address)
                    || address.isAnyLocalAddress() || address.isLoopbackAddress()
                    || address.isMulticastAddress() || address.isLinkLocalAddress()) {
                throw new IOException("Этот IPv6-адрес нельзя блокировать через BAV.");
            }
            return address.getHostAddress();
        } catch (IOException error) {
            throw error;
        } catch (Exception error) {
            throw new IOException("Некорректный IP-адрес.", error);
        }
    }

    static int parsePort(String input) throws IOException {
        if (input == null || !input.matches("[0-9]{1,5}")) throw new IOException("Порт должен быть числом от 1 до 65535.");
        try {
            int port = Integer.parseInt(input);
            if (port < 1 || port > 65535) throw new IOException("Порт должен быть в диапазоне 1–65535.");
            return port;
        } catch (NumberFormatException error) {
            throw new IOException("Некорректный номер порта.", error);
        }
    }

    static String renderNftScript(Set<Rule> inputRules, boolean replaceExisting) {
        TreeSet<Rule> sorted = new TreeSet<>(inputRules);
        List<String> ipv4 = valuesFor(sorted, "ip4");
        List<String> ipv6 = valuesFor(sorted, "ip6");
        List<String> tcp = valuesFor(sorted, "tcp");
        List<String> udp = valuesFor(sorted, "udp");

        StringBuilder script = new StringBuilder(2048);
        if (replaceExisting) script.append("delete table inet ").append(TABLE).append('\n');
        script.append("table inet ").append(TABLE).append(" {\n")
                .append("    comment \"").append(OWNER_MARKER).append("\"\n")
                .append("    set blocked_v4 { type ipv4_addr; }\n")
                .append("    set blocked_v6 { type ipv6_addr; }\n")
                .append("    set blocked_tcp_ports { type inet_service; }\n")
                .append("    set blocked_udp_ports { type inet_service; }\n")
                .append("    chain input {\n")
                .append("        type filter hook input priority filter; policy accept;\n")
                .append("        ip saddr @blocked_v4 counter drop comment \"BAV inbound IPv4 block\"\n")
                .append("        ip6 saddr @blocked_v6 counter drop comment \"BAV inbound IPv6 block\"\n")
                .append("        tcp dport @blocked_tcp_ports counter drop comment \"BAV inbound TCP port block\"\n")
                .append("        udp dport @blocked_udp_ports counter drop comment \"BAV inbound UDP port block\"\n")
                .append("    }\n")
                .append("    chain output {\n")
                .append("        type filter hook output priority filter; policy accept;\n")
                .append("        ip daddr @blocked_v4 counter drop comment \"BAV outbound IPv4 block\"\n")
                .append("        ip6 daddr @blocked_v6 counter drop comment \"BAV outbound IPv6 block\"\n")
                .append("        tcp dport @blocked_tcp_ports counter drop comment \"BAV outbound TCP port block\"\n")
                .append("        udp dport @blocked_udp_ports counter drop comment \"BAV outbound UDP port block\"\n")
                .append("    }\n")
                .append("}\n");
        appendElements(script, "blocked_v4", ipv4);
        appendElements(script, "blocked_v6", ipv6);
        appendElements(script, "blocked_tcp_ports", tcp);
        appendElements(script, "blocked_udp_ports", udp);
        return script.toString();
    }

    private static List<String> valuesFor(Set<Rule> rules, String kind) {
        List<String> values = new ArrayList<>();
        for (Rule rule : rules) if (kind.equals(rule.type())) values.add(rule.value());
        return values;
    }

    private static void appendElements(StringBuilder script, String set, List<String> values) {
        if (values.isEmpty()) return;
        script.append("add element inet ").append(TABLE).append(' ').append(set).append(" { ")
                .append(String.join(", ", values)).append(" }\n");
    }

    private static Rule validateStoredRule(String type, String value) throws IOException {
        return switch (type) {
            case "ip4", "ip6" -> {
                String normalized = normalizeAddress(value);
                if ((type.equals("ip4") && normalized.contains(":")) || (type.equals("ip6") && !normalized.contains(":")))
                    throw new IOException("Тип IP-правила не совпадает с адресом.");
                yield new Rule(type, normalized);
            }
            case "tcp", "udp" -> new Rule(type, Integer.toString(parsePort(value)));
            default -> throw new IOException("Неизвестный тип firewall-правила.");
        };
    }

    private void persist(Set<Rule> next) throws IOException {
        ensurePrivateDirectory();
        Properties properties = new Properties();
        properties.setProperty("schema", POLICY_SCHEMA);
        properties.setProperty("count", Integer.toString(next.size()));
        int index = 0;
        for (Rule rule : next) properties.setProperty("rule." + index++, rule.type() + "|" + rule.value());

        Path temporary = Files.createTempFile(dataDirectory, "firewall-policy-", ".tmp");
        try {
            setPrivatePermissions(temporary, false);
            try (var output = Files.newOutputStream(temporary)) {
                properties.store(output, "DAK BAV firewall policy; local-only user-selected rules");
            }
            try {
                Files.move(temporary, policyFile, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
            } catch (IOException noAtomicMove) {
                Files.move(temporary, policyFile, StandardCopyOption.REPLACE_EXISTING);
            }
            setPrivatePermissions(policyFile, false);
        } finally {
            Files.deleteIfExists(temporary);
        }
    }

    private Path writePrivateRulesFile(String script) throws IOException {
        ensurePrivateDirectory();
        Path file = Files.createTempFile(dataDirectory, "dak-bav-nft-", ".rules");
        try {
            setPrivatePermissions(file, false);
            Files.writeString(file, script, StandardCharsets.UTF_8);
            return file;
        } catch (IOException error) {
            Files.deleteIfExists(file);
            throw error;
        }
    }

    private void ensurePrivateDirectory() throws IOException {
        if (Files.exists(dataDirectory, LinkOption.NOFOLLOW_LINKS) && Files.isSymbolicLink(dataDirectory))
            throw new IOException("Каталог данных BAV не может быть символической ссылкой.");
        Files.createDirectories(dataDirectory);
        if (!Files.isDirectory(dataDirectory, LinkOption.NOFOLLOW_LINKS) || Files.isSymbolicLink(dataDirectory))
            throw new IOException("Каталог данных BAV должен быть обычной директорией.");
        setPrivatePermissions(dataDirectory, true);
    }

    private static void setPrivatePermissions(Path path, boolean directory) {
        try {
            Set<PosixFilePermission> permissions = directory
                    ? Set.of(PosixFilePermission.OWNER_READ, PosixFilePermission.OWNER_WRITE, PosixFilePermission.OWNER_EXECUTE)
                    : Set.of(PosixFilePermission.OWNER_READ, PosixFilePermission.OWNER_WRITE);
            Files.setPosixFilePermissions(path, permissions);
        } catch (UnsupportedOperationException | IOException ignored) {
            // Non-POSIX hosts still retain normal per-user application-data permissions.
        }
    }

    private static Path resolveDataDirectory() {
        String override = System.getProperty("dak.bav.data");
        if (override == null || override.isBlank()) override = System.getenv("BAV_DATA_DIR");
        if (override != null && !override.isBlank()) return Path.of(override).toAbsolutePath().normalize();
        String os = System.getProperty("os.name", "").toLowerCase(Locale.ROOT);
        if (os.contains("win")) {
            String local = System.getenv("LOCALAPPDATA");
            if (local != null && !local.isBlank()) return Path.of(local, "DAK", "BAV");
        }
        String xdg = System.getenv("XDG_DATA_HOME");
        if (xdg != null && !xdg.isBlank()) return Path.of(xdg, "dak", "bav");
        return Path.of(System.getProperty("user.home", "."), ".local", "share", "dak", "bav");
    }

    private static boolean isLinux() {
        return System.getProperty("os.name", "").toLowerCase(Locale.ROOT).contains("linux");
    }

    private static void ensureLinuxSupport() throws IOException {
        if (!isLinux()) throw new IOException("Адаптер nftables доступен только в Linux. Нативный фильтр ДАК ещё не подключён.");
    }

    private static Path requireExecutable(String name, String... candidates) throws IOException {
        Path executable = findExecutable(name, candidates);
        if (executable == null) throw new IOException("Не найдена команда " + name + ".");
        return executable;
    }

    private static Path findExecutable(String name, String... candidates) {
        for (String candidate : candidates) {
            Path path = Path.of(candidate);
            if (Files.isRegularFile(path) && Files.isExecutable(path)) return path;
        }
        String pathValue = System.getenv("PATH");
        if (pathValue != null) {
            for (String directory : pathValue.split(java.io.File.pathSeparator)) {
                if (directory.isBlank()) continue;
                Path path = Path.of(directory).resolve(name);
                if (Files.isRegularFile(path) && Files.isExecutable(path)) return path;
            }
        }
        return null;
    }

    private static ProcessResult runPrivileged(Path executable, List<String> arguments) throws IOException {
        List<String> command = new ArrayList<>();
        if ("root".equals(System.getProperty("user.name", ""))) {
            command.add(executable.toString());
        } else {
            Path pkexec = findExecutable("pkexec", "/usr/bin/pkexec", "/bin/pkexec");
            if (pkexec == null) throw new IOException("pkexec не найден. Изменение firewall требует явного повышения привилегий.");
            command.add(pkexec.toString());
            command.add(executable.toString());
        }
        command.addAll(arguments);
        return runCommand(command);
    }

    private static ProcessResult runCommand(List<String> command) throws IOException {
        Process process;
        try {
            process = new ProcessBuilder(command).redirectErrorStream(true).start();
        } catch (IOException error) {
            throw new IOException("Не удалось запустить системную команду: " + command.get(0), error);
        }
        CompletableFuture<byte[]> output = CompletableFuture.supplyAsync(() -> readBounded(process.getInputStream()));
        try {
            if (!process.waitFor(COMMAND_TIMEOUT.toSeconds(), TimeUnit.SECONDS)) {
                process.descendants().forEach(ProcessHandle::destroyForcibly);
                process.destroyForcibly();
                throw new IOException("Команда firewall превысила лимит времени.");
            }
            byte[] bytes = output.get(3, TimeUnit.SECONDS);
            return new ProcessResult(process.exitValue(), new String(bytes, StandardCharsets.UTF_8));
        } catch (InterruptedException error) {
            Thread.currentThread().interrupt();
            process.destroyForcibly();
            throw new IOException("Операция firewall прервана.", error);
        } catch (TimeoutException error) {
            process.destroyForcibly();
            throw new IOException("Не удалось получить ответ от команды firewall.", error);
        } catch (java.util.concurrent.ExecutionException error) {
            process.destroyForcibly();
            throw new IOException("Не удалось прочитать ответ команды firewall.", error.getCause());
        }
    }

    private static byte[] readBounded(InputStream input) {
        try (input; ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[4096];
            int read;
            int retained = 0;
            while ((read = input.read(buffer)) != -1) {
                int keep = Math.min(read, Math.max(0, MAX_OUTPUT_BYTES - retained));
                if (keep > 0) output.write(buffer, 0, keep);
                retained += keep;
            }
            return output.toByteArray();
        } catch (IOException error) {
            return ("Output read failed: " + error.getMessage()).getBytes(StandardCharsets.UTF_8);
        }
    }

    private static Status statusFromProbe(ProcessResult result) {
        if (result.exitCode() == 0) {
            if (isOwnedTable(result.output())) return new Status(State.ACTIVE, "Таблица BAV активна. Правила применяются ядром Linux nftables.");
            return new Status(State.CONFLICT, "Таблица с именем " + TABLE + " существует, но не содержит маркер владельца BAV. Управление отключено.");
        }
        if (isMissingTable(result.output())) return new Status(State.INACTIVE, "Таблица BAV не установлена. Системные правила не затронуты.");
        String output = result.output().toLowerCase(Locale.ROOT);
        if (output.contains("operation not permitted") || output.contains("permission denied")
                || output.contains("not authorized") || output.contains("authentication")) {
            return new Status(State.NEEDS_AUTH, "Для чтения состояния нужны права CAP_NET_ADMIN. Используйте явную проверку с авторизацией.");
        }
        return new Status(State.ERROR, safeOutput(result.output()));
    }

    private static boolean isOwnedTable(String output) {
        return output != null && output.contains(OWNER_MARKER);
    }

    private static boolean isMissingTable(String output) {
        if (output == null) return false;
        String value = output.toLowerCase(Locale.ROOT);
        return value.contains("no such file or directory") || value.contains("does not exist")
                || value.contains("object not found");
    }

    private static String safeMessage(Exception error) {
        String message = error.getMessage();
        return message == null || message.isBlank() ? "Не удалось выполнить операцию firewall." : message;
    }

    private static String safeOutput(String output) {
        if (output == null || output.isBlank()) return "Системная команда вернула ошибку без описания.";
        String cleaned = output.strip().replace('\n', ' ');
        return cleaned.length() > 300 ? cleaned.substring(0, 300) + "…" : cleaned;
    }
}
