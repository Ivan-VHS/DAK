#include "shell_backend.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <system_error>
#include <thread>
#include <unordered_set>

#if defined(_WIN32)
#  define NOMINMAX
#  include <windows.h>
#  include <tlhelp32.h>
#  include <psapi.h>
#  include <shellapi.h>
#else
#  include <dirent.h>
#  include <fcntl.h>
#  include <spawn.h>
#  include <sys/stat.h>
#  include <sys/statvfs.h>
#  include <sys/types.h>
#  include <sys/wait.h>
#  include <unistd.h>
extern char **environ;
#endif

namespace dak::shell {
namespace fs = std::filesystem;
namespace {

constexpr std::uint64_t kMaxSnapshotBytes = 4ULL * 1024ULL * 1024ULL * 1024ULL;
constexpr std::size_t kMaxSnapshotFiles = 100000;
constexpr std::size_t kMaxSearchVisits = 20000;
constexpr std::size_t kMaxTextFileBytes = 256 * 1024;
constexpr std::size_t kMaxClipboardBytes = 1024 * 1024;

std::uint64_t unixMilliseconds()
{
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}

std::string lower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

std::string trim(std::string value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string encodeField(const std::string& value)
{
    static constexpr char hex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(value.size());
    for (unsigned char c : value) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back('%');
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 0x0F]);
        }
    }
    return out;
}

int hexValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

std::string decodeField(const std::string& value)
{
    std::string out;
    out.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            const int hi = hexValue(value[i + 1]);
            const int lo = hexValue(value[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out.push_back(static_cast<char>((hi << 4) | lo));
                i += 2;
                continue;
            }
        }
        out.push_back(value[i]);
    }
    return out;
}

std::vector<std::string> split(const std::string& value, char separator)
{
    std::vector<std::string> rows;
    std::size_t start = 0;
    while (start <= value.size()) {
        const auto end = value.find(separator, start);
        rows.push_back(value.substr(start, end == std::string::npos ? end : end - start));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return rows;
}

bool isWithin(const fs::path& child, const fs::path& parent)
{
    std::error_code error;
    const fs::path canonicalChild = fs::weakly_canonical(child, error);
    if (error) return false;
    const fs::path canonicalParent = fs::weakly_canonical(parent, error);
    if (error) return false;
    auto c = canonicalChild.begin();
    auto p = canonicalParent.begin();
    for (; p != canonicalParent.end(); ++p, ++c) {
        if (c == canonicalChild.end() || *c != *p) return false;
    }
    return true;
}

bool regularNonSymlink(const fs::path& path)
{
    std::error_code error;
    const auto status = fs::symlink_status(path, error);
    return !error && !fs::is_symlink(status) && fs::is_regular_file(status);
}

bool directoryNonSymlink(const fs::path& path)
{
    std::error_code error;
    const auto status = fs::symlink_status(path, error);
    return !error && !fs::is_symlink(status) && fs::is_directory(status);
}

bool safeIdentifier(const std::string& id)
{
    if (id.empty() || id.size() > 96) return false;
    return std::all_of(id.begin(), id.end(), [](unsigned char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

std::string snapshotId()
{
    std::ostringstream out;
    out << "s" << std::hex << unixMilliseconds();
    return out.str();
}

std::string readSmallFile(const fs::path& path, std::size_t maximum)
{
    std::error_code error;
    const auto size = fs::file_size(path, error);
    if (error || size > maximum) return {};
    std::ifstream input(path, std::ios::binary);
    if (!input) return {};
    std::string content(static_cast<std::size_t>(size), '\0');
    if (size && !input.read(content.data(), static_cast<std::streamsize>(size))) return {};
    return content;
}

bool writeAtomic(const fs::path& path, const std::string& content)
{
    std::error_code error;
    fs::create_directories(path.parent_path(), error);
    if (error) return false;

    const std::string nonce = snapshotId();
    const fs::path temporary = path.string() + ".tmp-" + nonce;
    const fs::path backup = path.string() + ".bak-" + nonce;
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) return false;
        output.write(content.data(), static_cast<std::streamsize>(content.size()));
        output.flush();
        if (!output) {
            output.close();
            fs::remove(temporary, error);
            return false;
        }
    }

    // POSIX rename atomically replaces an existing file. Windows generally
    // requires moving the old file aside first; restore it if commit fails.
    fs::rename(temporary, path, error);
    if (!error) return true;

    error.clear();
    const bool hadPrevious = fs::exists(path, error) && !error;
    if (error) {
        fs::remove(temporary, error);
        return false;
    }
    if (hadPrevious) {
        fs::rename(path, backup, error);
        if (error) {
            fs::remove(temporary, error);
            return false;
        }
    }

    fs::rename(temporary, path, error);
    if (error) {
        if (hadPrevious) {
            std::error_code rollbackError;
            fs::rename(backup, path, rollbackError);
        }
        std::error_code cleanupError;
        fs::remove(temporary, cleanupError);
        return false;
    }
    if (hadPrevious) {
        std::error_code cleanupError;
        fs::remove(backup, cleanupError);
    }
    return true;
}

std::map<std::string, std::string> readKeyValues(const fs::path& path)
{
    std::map<std::string, std::string> values;
    std::ifstream input(path, std::ios::binary);
    std::string line;
    while (std::getline(input, line)) {
        const auto splitAt = line.find('=');
        if (splitAt == std::string::npos) continue;
        values[line.substr(0, splitAt)] = decodeField(line.substr(splitAt + 1));
    }
    return values;
}

std::string keyValuesText(const std::map<std::string, std::string>& values)
{
    std::ostringstream out;
    for (const auto& item : values) out << item.first << '=' << encodeField(item.second) << '\n';
    return out.str();
}

std::uint16_t readU16(const std::vector<unsigned char>& data, std::size_t offset, bool& ok)
{
    if (offset + 2 > data.size()) { ok = false; return 0; }
    return static_cast<std::uint16_t>(data[offset] | (static_cast<std::uint16_t>(data[offset + 1]) << 8));
}

std::uint32_t readU32(const std::vector<unsigned char>& data, std::size_t offset, bool& ok)
{
    if (offset + 4 > data.size()) { ok = false; return 0; }
    return static_cast<std::uint32_t>(data[offset]) |
           (static_cast<std::uint32_t>(data[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(data[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(data[offset + 3]) << 24);
}

std::string readCString(const std::vector<unsigned char>& data, std::size_t offset, std::size_t maximum)
{
    if (offset >= data.size()) return {};
    std::string result;
    for (std::size_t i = offset; i < data.size() && i < offset + maximum; ++i) {
        if (data[i] == 0) break;
        const unsigned char c = data[i];
        if (c < 32 || c > 126) return {};
        result.push_back(static_cast<char>(c));
    }
    return result;
}

bool copyTreeBounded(const fs::path& source, const fs::path& destination,
                     std::uint64_t& files, std::uint64_t& bytes,
                     const fs::path& excluded = {})
{
    if (!directoryNonSymlink(source)) return false;
    std::error_code error;
    fs::create_directories(destination, error);
    if (error) return false;

    fs::directory_iterator iterator(source, fs::directory_options::skip_permission_denied, error);
    if (error) return false;
    for (const auto& entry : iterator) {
        const fs::path from = entry.path();
        if (!excluded.empty() && isWithin(from, excluded)) continue;
        const auto status = entry.symlink_status(error);
        if (error) { error.clear(); continue; }
        if (fs::is_symlink(status)) continue;
        const fs::path to = destination / from.filename();
        if (fs::is_directory(status)) {
            if (!copyTreeBounded(from, to, files, bytes, excluded)) return false;
        } else if (fs::is_regular_file(status)) {
            const auto size = entry.file_size(error);
            if (error) { error.clear(); continue; }
            if (files >= kMaxSnapshotFiles || size > kMaxSnapshotBytes - bytes) return false;
            fs::create_directories(to.parent_path(), error);
            if (error) return false;
            fs::copy_file(from, to, fs::copy_options::none, error);
            if (error) return false;
            ++files;
            bytes += size;
        }
    }
    return true;
}

bool removeTreeNoFollow(const fs::path& path)
{
    std::error_code error;
    const auto status = fs::symlink_status(path, error);
    if (error) return !fs::exists(path);
    if (fs::is_symlink(status) || !fs::is_directory(status)) return fs::remove(path, error) && !error;
    for (const auto& entry : fs::directory_iterator(path, fs::directory_options::skip_permission_denied, error)) {
        if (error) return false;
        if (!removeTreeNoFollow(entry.path())) return false;
    }
    return fs::remove(path, error) && !error;
}

std::string extensionType(const fs::path& path)
{
    std::string extension = lower(path.extension().string());
    return extension.empty() ? "FILE" : extension.substr(1);
}

bool isTextLike(const fs::path& path)
{
    static const std::unordered_set<std::string> extensions{
        ".txt", ".md", ".rpr", ".c", ".h", ".cpp", ".hpp", ".json", ".xml",
        ".yaml", ".yml", ".toml", ".ini", ".cfg", ".log", ".csv", ".html", ".css",
        ".js", ".ts", ".py", ".rs", ".sh", ".bat", ".ps1"
    };
    return extensions.count(lower(path.extension().string())) != 0;
}

bool containsInsensitive(const std::string& haystack, const std::string& needle)
{
    return lower(haystack).find(lower(needle)) != std::string::npos;
}

bool validPreference(const std::string& key, const std::string& value)
{
    static const std::unordered_set<std::string> keys{
        "ui.focus_mode", "ui.comfort_mode", "ui.theme", "game.mode_enabled",
        "game.vrr_enabled", "game.adaptive_triggers", "game.left_deadzone",
        "game.right_deadzone", "privacy.clipboard_capture", "privacy.agent_offline",
        "privacy.confirm_file_deletion", "notifications.quiet_mode", "audio.sample_rate",
        "audio.buffer_size", "workspace.last_profile"
    };
    if (!keys.count(key) || value.size() > 128) return false;
    if (value == "true" || value == "false") return true;
    if (key == "ui.theme") return value == "dark" || value == "light";
    if (key == "audio.sample_rate") return value == "44100" || value == "48000" || value == "88200" || value == "96000";
    if (key == "audio.buffer_size") return value == "64" || value == "128" || value == "256" || value == "512" || value == "1024";
    if (key == "game.left_deadzone" || key == "game.right_deadzone") {
        try { const int n = std::stoi(value); return n >= 0 && n <= 50; } catch (...) { return false; }
    }
    return !value.empty();
}

std::vector<std::string> validMacroActions()
{
    return {
        "open:abriganza", "open:poi", "open:ventusample-workbench", "open:reaper-workbench",
        "open:mora-ai", "open:desktop", "open:updates", "open:exedotexe", "open:unify",
        "open:terminal", "open:clipboard-vault", "open:notifications", "open:spatial-tiler",
        "open:quick-macros", "open:ai-copilot",
        "preference:ui.focus_mode=true", "preference:notifications.quiet_mode=true",
        "preference:privacy.agent_offline=true"
    };
}

bool parseDouble(const std::string& value, double& output)
{
    try {
        std::size_t used = 0;
        output = std::stod(value, &used);
        return used == value.size() && std::isfinite(output);
    } catch (...) {
        return false;
    }
}

} // namespace

Backend::Backend(fs::path storage_root)
{
    if (!storage_root.empty()) {
        storage_root_ = std::move(storage_root);
    } else {
#if defined(_WIN32)
        const char* local = std::getenv("LOCALAPPDATA");
        storage_root_ = local ? fs::path(local) / "DAK" / "shell-state" : fs::temp_directory_path() / "DAK" / "shell-state";
#else
        const char* state = std::getenv("XDG_STATE_HOME");
        const char* home = std::getenv("HOME");
        if (state && *state) storage_root_ = fs::path(state) / "dak";
        else if (home && *home) storage_root_ = fs::path(home) / ".local" / "state" / "dak";
        else storage_root_ = fs::temp_directory_path() / "dak" / "shell-state";
#endif
    }
}

const fs::path& Backend::storageRoot() const noexcept { return storage_root_; }

SystemSnapshot Backend::systemSnapshot() const
{
    SystemSnapshot result;
#if defined(_WIN32)
    result.operating_system = "Windows";
#  if defined(_M_X64) || defined(__x86_64__)
    result.architecture = "x86_64";
#  elif defined(_M_ARM64)
    result.architecture = "arm64";
#  else
    result.architecture = "unknown";
#  endif
    result.logical_processors = std::thread::hardware_concurrency();
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory)) {
        result.total_memory_bytes = memory.ullTotalPhys;
        result.available_memory_bytes = memory.ullAvailPhys;
    }
    ULARGE_INTEGER available{}, total{}, free{};
    if (GetDiskFreeSpaceExW(L"C:\\", &available, &total, &free)) {
        result.disk_total_bytes = total.QuadPart;
        result.disk_free_bytes = free.QuadPart;
    }
#else
    result.operating_system = "Linux/Unix host";
#  if defined(__x86_64__)
    result.architecture = "x86_64";
#  elif defined(__aarch64__)
    result.architecture = "arm64";
#  else
    result.architecture = "native";
#  endif
    result.logical_processors = std::thread::hardware_concurrency();
    std::ifstream mem("/proc/meminfo");
    std::string key, unit;
    std::uint64_t value = 0;
    while (mem >> key >> value >> unit) {
        if (key == "MemTotal:") result.total_memory_bytes = value * 1024ULL;
        else if (key == "MemAvailable:") result.available_memory_bytes = value * 1024ULL;
    }
    struct statvfs disk{};
    if (statvfs("/", &disk) == 0) {
        result.disk_total_bytes = static_cast<std::uint64_t>(disk.f_blocks) * disk.f_frsize;
        result.disk_free_bytes = static_cast<std::uint64_t>(disk.f_bavail) * disk.f_frsize;
    }
#endif
    return result;
}

std::vector<ProcessInfo> Backend::listProcesses(std::size_t limit) const
{
    std::vector<ProcessInfo> result;
    if (limit == 0) return result;
    limit = std::min(limit, kMaxResults);
#if defined(_WIN32)
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return result;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            ProcessInfo row;
            row.pid = entry.th32ProcessID;
            std::wstring name(entry.szExeFile);
            row.name.assign(name.begin(), name.end());
            HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, row.pid);
            if (process) {
                PROCESS_MEMORY_COUNTERS memory{};
                if (GetProcessMemoryInfo(process, &memory, sizeof(memory)))
                    row.resident_memory_bytes = static_cast<std::uint64_t>(memory.WorkingSetSize);
                CloseHandle(process);
            }
            result.push_back(std::move(row));
        } while (Process32NextW(snapshot, &entry) && result.size() < limit);
    }
    CloseHandle(snapshot);
#else
    std::error_code error;
    for (const auto& entry : fs::directory_iterator("/proc", fs::directory_options::skip_permission_denied, error)) {
        if (error) break;
        const std::string id = entry.path().filename().string();
        if (id.empty() || !std::all_of(id.begin(), id.end(), [](unsigned char c) { return std::isdigit(c); })) continue;
        ProcessInfo row;
        try { row.pid = static_cast<std::uint32_t>(std::stoul(id)); } catch (...) { continue; }
        std::ifstream comm(entry.path() / "comm");
        std::getline(comm, row.name);
        std::ifstream status(entry.path() / "status");
        std::string line;
        while (std::getline(status, line)) {
            if (line.rfind("VmRSS:", 0) == 0) {
                std::istringstream parser(line.substr(6));
                std::uint64_t kib = 0;
                parser >> kib;
                row.resident_memory_bytes = kib * 1024ULL;
                break;
            }
        }
        if (!row.name.empty()) result.push_back(std::move(row));
        if (result.size() >= limit) break;
    }
#endif
    std::sort(result.begin(), result.end(), [](const ProcessInfo& a, const ProcessInfo& b) {
        return a.resident_memory_bytes > b.resident_memory_bytes;
    });
    if (result.size() > limit) result.resize(limit);
    return result;
}

std::vector<FileEntry> Backend::listFiles(const fs::path& directory, std::size_t limit) const
{
    std::vector<FileEntry> result;
    if (!directoryNonSymlink(directory) || limit == 0) return result;
    limit = std::min(limit, kMaxResults);
    std::error_code error;
    fs::directory_iterator iterator(directory, fs::directory_options::skip_permission_denied, error);
    if (error) return result;
    for (const auto& entry : iterator) {
        const auto status = entry.symlink_status(error);
        if (error) { error.clear(); continue; }
        if (fs::is_symlink(status)) continue;
        FileEntry row;
        row.path = entry.path();
        row.name = entry.path().filename().string();
        row.directory = fs::is_directory(status);
        row.type = row.directory ? "folder" : extensionType(entry.path());
        if (fs::is_regular_file(status)) {
            row.size_bytes = entry.file_size(error);
            if (error) { row.size_bytes = 0; error.clear(); }
        }
        result.push_back(std::move(row));
        if (result.size() >= limit) break;
    }
    std::sort(result.begin(), result.end(), [](const FileEntry& a, const FileEntry& b) {
        if (a.directory != b.directory) return a.directory > b.directory;
        return lower(a.name) < lower(b.name);
    });
    return result;
}

std::vector<FileSearchResult> Backend::searchFiles(const fs::path& root, const std::string& query,
                                                   bool search_contents, std::size_t limit) const
{
    std::vector<FileSearchResult> results;
    const std::string needle = trim(query);
    if (!directoryNonSymlink(root) || needle.empty() || needle.size() > 256 || limit == 0) return results;
    limit = std::min(limit, kMaxResults);
    std::error_code error;
    std::size_t visited = 0;
    fs::recursive_directory_iterator iterator(root, fs::directory_options::skip_permission_denied, error), end;
    for (; !error && iterator != end && visited < kMaxSearchVisits && results.size() < limit; iterator.increment(error)) {
        ++visited;
        const auto status = iterator->symlink_status(error);
        if (error) { error.clear(); continue; }
        if (fs::is_symlink(status)) { iterator.disable_recursion_pending(); continue; }
        if (!fs::is_regular_file(status)) continue;
        const fs::path path = iterator->path();
        const std::string name = path.filename().string();
        std::error_code sizeError;
        const auto size = iterator->file_size(sizeError);
        if (sizeError) continue;
        const bool nameMatch = containsInsensitive(name, needle);
        bool contentMatch = false;
        if (!nameMatch && search_contents && size <= kMaxTextFileBytes && isTextLike(path)) {
            const std::string content = readSmallFile(path, kMaxTextFileBytes);
            contentMatch = !content.empty() && containsInsensitive(content, needle);
        }
        if (nameMatch || contentMatch) {
            results.push_back({path, name, size, contentMatch});
        }
    }
    return results;
}

PeInfo Backend::inspectPortableExecutable(const fs::path& file) const
{
    PeInfo result;
    if (!regularNonSymlink(file)) { result.error = "Выбранный путь не является обычным файлом."; return result; }
    std::error_code sizeError;
    const auto fileSize = fs::file_size(file, sizeError);
    if (sizeError || fileSize < 64 || fileSize > 2ULL * 1024ULL * 1024ULL * 1024ULL) {
        result.error = "Размер файла не подходит для безопасного PE-анализа."; return result;
    }
    const std::size_t readSize = static_cast<std::size_t>(std::min<std::uint64_t>(fileSize, 16ULL * 1024ULL * 1024ULL));
    std::vector<unsigned char> data(readSize);
    std::ifstream input(file, std::ios::binary);
    if (!input || !input.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()))) {
        result.error = "Не удалось прочитать заголовки файла."; return result;
    }
    bool ok = true;
    if (data[0] != 'M' || data[1] != 'Z') { result.error = "Отсутствует сигнатура DOS MZ."; return result; }
    const std::uint32_t peOffset = readU32(data, 0x3C, ok);
    if (!ok || peOffset > data.size() || peOffset + 24 > data.size() ||
        data[peOffset] != 'P' || data[peOffset + 1] != 'E' || data[peOffset + 2] != 0 || data[peOffset + 3] != 0) {
        result.error = "Некорректная сигнатура PE/COFF."; return result;
    }
    const std::size_t coff = peOffset + 4;
    result.machine = readU16(data, coff, ok);
    result.sections = readU16(data, coff + 2, ok);
    const std::uint16_t optionalSize = readU16(data, coff + 16, ok);
    const std::size_t optional = coff + 20;
    if (!ok || optionalSize < 70 || optional + optionalSize > data.size() || result.sections > 96) {
        result.error = "Повреждённая таблица PE/COFF."; return result;
    }
    const std::uint16_t magic = readU16(data, optional, ok);
    result.format = magic == 0x20B ? "PE32+" : magic == 0x10B ? "PE32" : "Unknown optional header";
    if (magic != 0x20B && magic != 0x10B) { result.error = "Неизвестный формат optional header."; return result; }
    result.subsystem = readU16(data, optional + 68, ok);
    switch (result.machine) {
        case 0x8664: result.architecture = "x86-64"; break;
        case 0x014c: result.architecture = "x86"; break;
        case 0xAA64: result.architecture = "ARM64"; break;
        case 0x01c4: result.architecture = "ARMv7"; break;
        default: result.architecture = "Unknown"; break;
    }
    switch (result.subsystem) {
        case 2: result.subsystem_name = "Windows GUI"; break;
        case 3: result.subsystem_name = "Windows Console"; break;
        case 1: result.subsystem_name = "Native"; break;
        case 10: result.subsystem_name = "EFI Application"; break;
        default: result.subsystem_name = "Other"; break;
    }

    const std::size_t directoryBase = optional + (magic == 0x20B ? 112 : 96);
    const std::size_t importDirectory = directoryBase + 8;
    const std::uint32_t importRva = readU32(data, importDirectory, ok);
    const std::uint32_t importSize = readU32(data, importDirectory + 4, ok);
    struct Section { std::uint32_t virtualSize, virtualAddress, rawSize, rawAddress; };
    std::vector<Section> sections;
    const std::size_t sectionTable = optional + optionalSize;
    for (std::size_t i = 0; i < result.sections; ++i) {
        const std::size_t at = sectionTable + i * 40;
        if (at + 40 > data.size()) break;
        sections.push_back({readU32(data, at + 8, ok), readU32(data, at + 12, ok),
                            readU32(data, at + 16, ok), readU32(data, at + 20, ok)});
    }
    auto rvaToOffset = [&sections, &data](std::uint32_t rva) -> std::size_t {
        for (const auto& section : sections) {
            const std::uint64_t span = std::max(section.virtualSize, section.rawSize);
            if (rva >= section.virtualAddress && static_cast<std::uint64_t>(rva - section.virtualAddress) < span) {
                const std::uint64_t offset = static_cast<std::uint64_t>(section.rawAddress) + (rva - section.virtualAddress);
                return offset < data.size() ? static_cast<std::size_t>(offset) : data.size();
            }
        }
        return rva < data.size() ? rva : data.size();
    };
    if (ok && importRva && importSize) {
        std::size_t descriptor = rvaToOffset(importRva);
        for (std::size_t i = 0; descriptor + 20 <= data.size() && i < 128; ++i, descriptor += 20) {
            bool descriptorOk = true;
            const std::uint32_t originalFirstThunk = readU32(data, descriptor, descriptorOk);
            const std::uint32_t timeDateStamp = readU32(data, descriptor + 4, descriptorOk);
            const std::uint32_t forwarderChain = readU32(data, descriptor + 8, descriptorOk);
            const std::uint32_t nameRva = readU32(data, descriptor + 12, descriptorOk);
            const std::uint32_t firstThunk = readU32(data, descriptor + 16, descriptorOk);
            if (!descriptorOk || !(originalFirstThunk || timeDateStamp || forwarderChain || nameRva || firstThunk)) break;
            const std::string dll = readCString(data, rvaToOffset(nameRva), 260);
            if (!dll.empty()) result.imported_dlls.push_back(dll);
        }
    }
    result.valid = true;
    return result;
}

OperationResult Backend::launchExecutable(const fs::path& file, bool operator_confirmed) const
{
    if (!operator_confirmed) return {false, "Запуск требует явного подтверждения пользователя.", {}};
    if (!regularNonSymlink(file)) return {false, "Запуск разрешён только для обычного файла без символических ссылок.", {}};
    std::error_code error;
    const fs::path canonical = fs::canonical(file, error);
    if (error) return {false, "Не удалось разрешить путь исполняемого файла.", {}};
#if defined(_WIN32)
    if (lower(canonical.extension().string()) != ".exe") return {false, "На Windows разрешён только выбранный EXE-файл.", {}};
    std::wstring path = canonical.wstring();
    std::wstring command = L"\"" + path + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    std::vector<wchar_t> mutableCommand(command.begin(), command.end());
    mutableCommand.push_back(L'\0');
    if (!CreateProcessW(path.c_str(), mutableCommand.data(), nullptr, nullptr, FALSE,
                        CREATE_NEW_PROCESS_GROUP, nullptr, canonical.parent_path().c_str(),
                        &startup, &process)) {
        return {false, "Хостовая ОС не смогла создать процесс.", {}};
    }
    const std::string pid = std::to_string(process.dwProcessId);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return {true, "Процесс запущен без shell-интерпретации.", pid};
#else
    if (::access(canonical.c_str(), X_OK) != 0) return {false, "Файл не имеет права на исполнение.", {}};
    pid_t pid = 0;
    std::string program = canonical.string();
    char* const arguments[] = {program.data(), nullptr};
    const int status = posix_spawn(&pid, program.c_str(), nullptr, nullptr, arguments, environ);
    if (status != 0) return {false, "posix_spawn не смог создать процесс.", std::to_string(status)};
    return {true, "Процесс запущен без shell-интерпретации.", std::to_string(pid)};
#endif
}

OperationResult Backend::createSnapshot(const fs::path& source_directory, const std::string& label) const
{
    if (!directoryNonSymlink(source_directory)) return {false, "Источник должен быть обычным каталогом без symlink.", {}};
    std::error_code error;
    const fs::path source = fs::canonical(source_directory, error);
    if (error || source == storage_root_ || isWithin(storage_root_, source))
        return {false, "Нельзя создавать снимок каталога хранилища DAK или его родителя.", {}};
    const fs::path root = storage_root_ / "snapshots";
    fs::create_directories(root, error);
    if (error || !directoryNonSymlink(root)) return {false, "Не удалось подготовить хранилище снимков.", {}};

    SnapshotInfo info;
    info.id = snapshotId();
    info.label = trim(label).substr(0, 96);
    info.source_path = source;
    info.created_unix_ms = unixMilliseconds();
    info.snapshot_path = root / info.id;
    const fs::path staging = root / (".staging-" + info.id);
    fs::create_directories(staging, error);
    if (error) return {false, "Не удалось создать staging-каталог снимка.", {}};
    const fs::path payload = staging / "payload";
    if (!copyTreeBounded(source, payload, info.files, info.bytes, storage_root_)) {
        removeTreeNoFollow(staging);
        return {false, "Копирование остановлено: превышен лимит, источник изменился или чтение запрещено.", {}};
    }
    std::map<std::string, std::string> metadata{
        {"schema", "dak.snapshot.v1"}, {"id", info.id}, {"label", info.label},
        {"source", source.string()}, {"created_ms", std::to_string(info.created_unix_ms)},
        {"files", std::to_string(info.files)}, {"bytes", std::to_string(info.bytes)}
    };
    if (!writeAtomic(staging / "snapshot.meta", keyValuesText(metadata))) {
        removeTreeNoFollow(staging);
        return {false, "Не удалось записать метаданные снимка.", {}};
    }
    fs::rename(staging, info.snapshot_path, error);
    if (error) {
        removeTreeNoFollow(staging);
        return {false, "Не удалось зафиксировать снимок атомарным переименованием.", {}};
    }
    return {true, "Снимок создан; исходные данные не изменялись.", info.id};
}

std::vector<SnapshotInfo> Backend::listSnapshots() const
{
    std::vector<SnapshotInfo> result;
    const fs::path root = storage_root_ / "snapshots";
    if (!directoryNonSymlink(root)) return result;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(root, fs::directory_options::skip_permission_denied, error)) {
        if (error) break;
        if (!directoryNonSymlink(entry.path())) continue;
        const auto values = readKeyValues(entry.path() / "snapshot.meta");
        if (values.find("schema") == values.end() || values.at("schema") != "dak.snapshot.v1") continue;
        SnapshotInfo info;
        info.id = values.count("id") ? values.at("id") : std::string{};
        if (!safeIdentifier(info.id) || info.id != entry.path().filename().string()) continue;
        info.label = values.count("label") ? values.at("label") : std::string{};
        info.source_path = values.count("source") ? fs::path(values.at("source")) : fs::path{};
        info.snapshot_path = entry.path();
        try { info.created_unix_ms = std::stoull(values.at("created_ms")); } catch (...) {}
        try { info.files = std::stoull(values.at("files")); } catch (...) {}
        try { info.bytes = std::stoull(values.at("bytes")); } catch (...) {}
        if (directoryNonSymlink(info.snapshot_path / "payload")) result.push_back(std::move(info));
    }
    std::sort(result.begin(), result.end(), [](const SnapshotInfo& a, const SnapshotInfo& b) {
        return a.created_unix_ms > b.created_unix_ms;
    });
    return result;
}

OperationResult Backend::restoreSnapshot(const std::string& snapshot_id, bool operator_confirmed) const
{
    if (!operator_confirmed) return {false, "Восстановление требует явного подтверждения пользователя.", {}};
    if (!safeIdentifier(snapshot_id)) return {false, "Некорректный идентификатор снимка.", {}};
    const fs::path folder = storage_root_ / "snapshots" / snapshot_id;
    const auto values = readKeyValues(folder / "snapshot.meta");
    if (values.find("schema") == values.end() || values.at("schema") != "dak.snapshot.v1" ||
        values.find("id") == values.end() || values.at("id") != snapshot_id) {
        return {false, "Снимок не найден или его метаданные недействительны.", {}};
    }
    const fs::path target = values.count("source") ? fs::path(values.at("source")) : fs::path{};
    const fs::path payload = folder / "payload";
    if (target.empty() || !directoryNonSymlink(payload)) return {false, "Источник или содержимое снимка недоступны.", {}};
    if (target == storage_root_ || isWithin(storage_root_, target)) return {false, "Восстановление в каталог состояния DAK запрещено.", {}};
    std::error_code error;
    const fs::path parent = target.parent_path();
    if (parent.empty() || !directoryNonSymlink(parent)) return {false, "Родитель целевого каталога должен существовать и быть обычным каталогом.", {}};
    if (fs::exists(target, error) && !directoryNonSymlink(target)) return {false, "Целевой путь не является обычным каталогом.", {}};

    const std::string suffix = snapshotId();
    const fs::path staging = parent / (target.filename().string() + ".dak-restore-" + suffix);
    const fs::path rollback = parent / (target.filename().string() + ".dak-rollback-" + suffix);
    std::uint64_t copiedFiles = 0, copiedBytes = 0;
    if (!copyTreeBounded(payload, staging, copiedFiles, copiedBytes)) {
        removeTreeNoFollow(staging);
        return {false, "Не удалось подготовить данные восстановления; исходная папка не менялась.", {}};
    }
    const bool hadTarget = fs::exists(target, error) && !error;
    if (hadTarget) {
        fs::rename(target, rollback, error);
        if (error) {
            removeTreeNoFollow(staging);
            return {false, "Не удалось создать точку отката; восстановление отменено.", {}};
        }
    }
    fs::rename(staging, target, error);
    if (error) {
        if (hadTarget) {
            std::error_code rollbackError;
            fs::rename(rollback, target, rollbackError);
        }
        removeTreeNoFollow(staging);
        return {false, "Фиксация восстановления не удалась; выполнен возврат к исходным данным, если это было возможно.", {}};
    }
    return {true, hadTarget ? "Снимок восстановлен; предыдущая версия сохранена рядом в .dak-rollback-*" : "Снимок восстановлен в новый каталог.", snapshot_id};
}

OperationResult Backend::postNotification(const std::string& title, const std::string& body) const
{
    const std::string cleanTitle = trim(title);
    if (cleanTitle.empty() || cleanTitle.size() > 160 || body.size() > 4096)
        return {false, "Заголовок или сообщение уведомления превышает допустимый размер.", {}};
    auto rows = listNotifications();
    Notification item;
    item.id = "n" + std::to_string(unixMilliseconds());
    item.created_unix_ms = unixMilliseconds();
    item.title = cleanTitle;
    item.body = body;
    rows.insert(rows.begin(), item);
    if (rows.size() > kMaxNotifications) rows.resize(kMaxNotifications);
    std::ostringstream out;
    for (const auto& row : rows) {
        out << row.id << '\t' << row.created_unix_ms << '\t' << (row.read ? 1 : 0) << '\t'
            << encodeField(row.title) << '\t' << encodeField(row.body) << '\n';
    }
    if (!writeAtomic(storage_root_ / "notifications.v1.log", out.str()))
        return {false, "Не удалось сохранить локальную ленту уведомлений.", {}};
    return {true, "Уведомление сохранено локально.", item.id};
}

std::vector<Notification> Backend::listNotifications() const
{
    std::vector<Notification> result;
    std::ifstream input(storage_root_ / "notifications.v1.log", std::ios::binary);
    std::string line;
    while (std::getline(input, line) && result.size() < kMaxNotifications) {
        const auto fields = split(line, '\t');
        if (fields.size() != 5) continue;
        Notification row;
        row.id = fields[0];
        try { row.created_unix_ms = std::stoull(fields[1]); } catch (...) { continue; }
        row.read = fields[2] == "1";
        row.title = decodeField(fields[3]);
        row.body = decodeField(fields[4]);
        result.push_back(std::move(row));
    }
    return result;
}

OperationResult Backend::markNotificationRead(const std::string& notification_id, bool read) const
{
    auto rows = listNotifications();
    bool found = false;
    for (auto& row : rows) {
        if (row.id == notification_id) { row.read = read; found = true; break; }
    }
    if (!found) return {false, "Уведомление не найдено.", {}};
    std::ostringstream out;
    for (const auto& row : rows) out << row.id << '\t' << row.created_unix_ms << '\t'
        << (row.read ? 1 : 0) << '\t' << encodeField(row.title) << '\t' << encodeField(row.body) << '\n';
    return writeAtomic(storage_root_ / "notifications.v1.log", out.str())
        ? OperationResult{true, "Состояние уведомления обновлено.", notification_id}
        : OperationResult{false, "Не удалось обновить уведомление.", {}};
}

bool Backend::setPreference(const std::string& key, const std::string& value) const
{
    if (!validPreference(key, value)) return false;
    auto values = readKeyValues(storage_root_ / "preferences.v1.store");
    values[key] = value;
    return writeAtomic(storage_root_ / "preferences.v1.store", keyValuesText(values));
}

std::string Backend::preference(const std::string& key, const std::string& fallback) const
{
    if (!validPreference(key, fallback) && fallback.size() > 128) return {};
    const auto values = readKeyValues(storage_root_ / "preferences.v1.store");
    const auto found = values.find(key);
    if (found == values.end()) return fallback;
    return found->second;
}

OperationResult Backend::saveClipboardText(const std::string& text) const
{
    if (text.empty() || text.size() > kMaxClipboardBytes)
        return {false, "Буфер пуст или превышает лимит 1 МиБ.", {}};
    if (preference("privacy.clipboard_capture", "false") != "true")
        return {false, "Хранилище буфера выключено. Сначала включите его в настройках приватности.", {}};
    auto rows = listClipboardEntries();
    ClipboardEntry item{"c" + std::to_string(unixMilliseconds()), unixMilliseconds(), text};
    rows.insert(rows.begin(), item);
    if (rows.size() > kMaxClipboardEntries) rows.resize(kMaxClipboardEntries);
    std::ostringstream out;
    for (const auto& row : rows) out << row.id << '\t' << row.created_unix_ms << '\t' << encodeField(row.text) << '\n';
    return writeAtomic(storage_root_ / "clipboard.v1.vault", out.str())
        ? OperationResult{true, "Текст сохранён в локальное хранилище буфера.", item.id}
        : OperationResult{false, "Не удалось сохранить буфер.", {}};
}

std::vector<ClipboardEntry> Backend::listClipboardEntries() const
{
    std::vector<ClipboardEntry> result;
    std::ifstream input(storage_root_ / "clipboard.v1.vault", std::ios::binary);
    std::string line;
    while (std::getline(input, line) && result.size() < kMaxClipboardEntries) {
        const auto fields = split(line, '\t');
        if (fields.size() != 3) continue;
        ClipboardEntry row;
        row.id = fields[0];
        try { row.created_unix_ms = std::stoull(fields[1]); } catch (...) { continue; }
        row.text = decodeField(fields[2]);
        result.push_back(std::move(row));
    }
    return result;
}

OperationResult Backend::clearClipboardVault() const
{
    return writeAtomic(storage_root_ / "clipboard.v1.vault", {})
        ? OperationResult{true, "Локальный буфер очищен.", {}}
        : OperationResult{false, "Не удалось очистить локальный буфер.", {}};
}

OperationResult Backend::saveMacro(const std::string& name, const std::vector<std::string>& actions) const
{
    const std::string cleanName = trim(name);
    if (cleanName.empty() || cleanName.size() > 80 || actions.empty() || actions.size() > 16)
        return {false, "Макрос должен иметь имя и от 1 до 16 действий.", {}};
    const auto allowed = validMacroActions();
    for (const auto& action : actions) {
        if (std::find(allowed.begin(), allowed.end(), action) == allowed.end())
            return {false, "Макрос содержит действие вне безопасного списка.", {}};
    }
    auto macros = listMacros();
    const std::string id = "m" + std::to_string(unixMilliseconds());
    macros.erase(std::remove_if(macros.begin(), macros.end(), [&](const MacroProfile& row) {
        return lower(row.name) == lower(cleanName);
    }), macros.end());
    macros.insert(macros.begin(), MacroProfile{id, cleanName, actions});
    if (macros.size() > 64) macros.resize(64);
    std::ostringstream out;
    for (const auto& macro : macros) {
        out << macro.id << '\t' << encodeField(macro.name) << '\t';
        for (std::size_t i = 0; i < macro.actions.size(); ++i) {
            if (i) out << ',';
            out << encodeField(macro.actions[i]);
        }
        out << '\n';
    }
    return writeAtomic(storage_root_ / "macros.v1.store", out.str())
        ? OperationResult{true, "Макрос сохранён; допустимы только операции из списка DAK.", id}
        : OperationResult{false, "Не удалось сохранить макрос.", {}};
}

std::vector<MacroProfile> Backend::listMacros() const
{
    std::vector<MacroProfile> result;
    std::ifstream input(storage_root_ / "macros.v1.store", std::ios::binary);
    std::string line;
    const auto allowed = validMacroActions();
    while (std::getline(input, line) && result.size() < 64) {
        const auto fields = split(line, '\t');
        if (fields.size() != 3 || !safeIdentifier(fields[0])) continue;
        MacroProfile macro;
        macro.id = fields[0];
        macro.name = decodeField(fields[1]);
        for (const auto& action : split(fields[2], ',')) {
            const std::string decoded = decodeField(action);
            if (std::find(allowed.begin(), allowed.end(), decoded) != allowed.end()) macro.actions.push_back(decoded);
        }
        if (!macro.name.empty() && !macro.actions.empty()) result.push_back(std::move(macro));
    }
    return result;
}

std::vector<std::string> Backend::macroActions(const std::string& macro_id) const
{
    for (const auto& macro : listMacros()) if (macro.id == macro_id) return macro.actions;
    return {};
}

FrameTelemetry Backend::readFrameTelemetryCsv(const fs::path& file) const
{
    FrameTelemetry result;
    if (!regularNonSymlink(file)) { result.error = "Выбранный CSV не является обычным файлом."; return result; }
    std::error_code error;
    const auto size = fs::file_size(file, error);
    if (error || size > 16 * 1024 * 1024) { result.error = "CSV превышает лимит 16 МиБ."; return result; }
    std::ifstream input(file);
    if (!input) { result.error = "Не удалось открыть CSV."; return result; }
    std::string header;
    if (!std::getline(input, header)) { result.error = "CSV пуст."; return result; }
    auto columns = split(header, ',');
    auto indexOf = [&](const std::string& key) {
        for (std::size_t i = 0; i < columns.size(); ++i) if (lower(trim(columns[i])) == key) return static_cast<int>(i);
        return -1;
    };
    const int fpsIndex = indexOf("fps");
    const int frameIndex = indexOf("frame_time_ms");
    const int gpuIndex = indexOf("gpu_percent");
    const int cpuIndex = indexOf("cpu_percent");
    if (fpsIndex < 0 && frameIndex < 0) { result.error = "Нужен столбец fps или frame_time_ms."; return result; }
    std::vector<double> fpsValues;
    std::string line;
    while (std::getline(input, line) && fpsValues.size() < 10000) {
        const auto fields = split(line, ',');
        double fps = 0.0, frame = 0.0, gpu = 0.0, cpu = 0.0;
        bool hasFps = fpsIndex >= 0 && static_cast<std::size_t>(fpsIndex) < fields.size() && parseDouble(trim(fields[fpsIndex]), fps) && fps > 0 && fps < 1000;
        bool hasFrame = frameIndex >= 0 && static_cast<std::size_t>(frameIndex) < fields.size() && parseDouble(trim(fields[frameIndex]), frame) && frame > 0 && frame < 1000;
        if (!hasFps && hasFrame) fps = 1000.0 / frame;
        if (!hasFps && !hasFrame) continue;
        fpsValues.push_back(fps);
        result.latest_fps = fps;
        result.latest_frame_time_ms = hasFrame ? frame : 1000.0 / fps;
        if (gpuIndex >= 0 && static_cast<std::size_t>(gpuIndex) < fields.size() && parseDouble(trim(fields[gpuIndex]), gpu) && gpu >= 0 && gpu <= 100) result.gpu_percent = gpu;
        if (cpuIndex >= 0 && static_cast<std::size_t>(cpuIndex) < fields.size() && parseDouble(trim(fields[cpuIndex]), cpu) && cpu >= 0 && cpu <= 100) result.cpu_percent = cpu;
    }
    if (fpsValues.empty()) { result.error = "В CSV нет корректных строк телеметрии."; return result; }
    double total = 0.0;
    for (double value : fpsValues) total += value;
    result.samples = fpsValues.size();
    result.average_fps = total / static_cast<double>(fpsValues.size());
    result.valid = true;
    return result;
}

std::string Backend::runSafeCommand(const std::string& command) const
{
    const std::string normalized = lower(trim(command));
    if (normalized == "help") return "Доступные команды: help, status, processes, snapshots, notifications, files <папка>, find <папка> <текст>. Произвольные команды ОС не поддерживаются.";
    if (normalized == "status") {
        const auto info = systemSnapshot();
        std::ostringstream out;
        out << "DAK host status\nOS: " << info.operating_system << "\nАрхитектура: " << info.architecture
            << "\nЛогические процессоры: " << info.logical_processors
            << "\nОЗУ: " << (info.total_memory_bytes / (1024ULL * 1024ULL)) << " МиБ всего, "
            << (info.available_memory_bytes / (1024ULL * 1024ULL)) << " МиБ доступно\nДиск: "
            << (info.disk_free_bytes / (1024ULL * 1024ULL * 1024ULL)) << " ГиБ свободно";
        return out.str();
    }
    if (normalized == "processes") {
        const auto rows = listProcesses(16);
        std::ostringstream out;
        out << "PID\tПРОЦЕСС\tОЗУ\n";
        for (const auto& row : rows) out << row.pid << '\t' << row.name << '\t'
            << (row.resident_memory_bytes / (1024ULL * 1024ULL)) << " МиБ\n";
        return out.str();
    }
    if (normalized == "snapshots") {
        const auto rows = listSnapshots();
        std::ostringstream out;
        out << "Снимков: " << rows.size() << '\n';
        for (const auto& row : rows) out << row.id << "\t" << row.label << "\t" << row.files << " файлов\n";
        return out.str();
    }
    if (normalized == "notifications") {
        const auto rows = listNotifications();
        const auto unread = std::count_if(rows.begin(), rows.end(), [](const Notification& row) { return !row.read; });
        return "Локальных уведомлений: " + std::to_string(rows.size()) + ", непрочитано: " + std::to_string(unread);
    }
    if (normalized.rfind("files ", 0) == 0) {
        const fs::path path = trim(command.substr(6));
        const auto rows = listFiles(path, 80);
        std::ostringstream out;
        for (const auto& row : rows) out << (row.directory ? "[DIR] " : "      ") << row.name
            << (row.directory ? "" : "\t" + std::to_string(row.size_bytes)) << '\n';
        return out.str().empty() ? "Папка пуста, недоступна или путь невалиден." : out.str();
    }
    if (normalized.rfind("find ", 0) == 0) {
        const std::string rest = trim(command.substr(5));
        const auto position = rest.find(' ');
        if (position == std::string::npos) return "Формат: find <папка> <текст>";
        const auto rows = searchFiles(rest.substr(0, position), trim(rest.substr(position + 1)), false, 80);
        std::ostringstream out;
        for (const auto& row : rows) out << row.path.string() << '\n';
        return out.str().empty() ? "Совпадений не найдено." : out.str();
    }
    return "Команда не разрешена. Введите help; оболочка не передаёт строку системному shell.";
}

} // namespace dak::shell