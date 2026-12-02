#ifndef DAK_NATIVE_SHELL_BACKEND_HPP
#define DAK_NATIVE_SHELL_BACKEND_HPP

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace dak::shell {

inline constexpr std::size_t kMaxResults = 256;
inline constexpr std::size_t kMaxNotifications = 200;
inline constexpr std::size_t kMaxClipboardEntries = 20;

struct FileEntry {
    std::filesystem::path path;
    std::string name;
    std::string type;
    std::uint64_t size_bytes = 0;
    bool directory = false;
};

struct FileSearchResult {
    std::filesystem::path path;
    std::string name;
    std::uint64_t size_bytes = 0;
    bool matched_content = false;
};

struct SystemSnapshot {
    std::string operating_system;
    std::string architecture;
    std::uint32_t logical_processors = 0;
    std::uint64_t total_memory_bytes = 0;
    std::uint64_t available_memory_bytes = 0;
    std::uint64_t disk_total_bytes = 0;
    std::uint64_t disk_free_bytes = 0;
};

struct ProcessInfo {
    std::uint32_t pid = 0;
    std::string name;
    std::uint64_t resident_memory_bytes = 0;
};

struct PeInfo {
    bool valid = false;
    std::uint16_t machine = 0;
    std::uint16_t sections = 0;
    std::uint16_t subsystem = 0;
    std::string architecture;
    std::string format;
    std::string subsystem_name;
    std::vector<std::string> imported_dlls;
    std::string error;
};

struct SnapshotInfo {
    std::string id;
    std::string label;
    std::filesystem::path source_path;
    std::filesystem::path snapshot_path;
    std::uint64_t created_unix_ms = 0;
    std::uint64_t files = 0;
    std::uint64_t bytes = 0;
};

struct Notification {
    std::string id;
    std::uint64_t created_unix_ms = 0;
    std::string title;
    std::string body;
    bool read = false;
};

struct ClipboardEntry {
    std::string id;
    std::uint64_t created_unix_ms = 0;
    std::string text;
};

struct MacroProfile {
    std::string id;
    std::string name;
    std::vector<std::string> actions;
};

struct FrameTelemetry {
    bool valid = false;
    std::size_t samples = 0;
    double latest_fps = 0.0;
    double average_fps = 0.0;
    double latest_frame_time_ms = 0.0;
    double gpu_percent = -1.0;
    double cpu_percent = -1.0;
    std::string error;
};

struct OperationResult {
    bool succeeded = false;
    std::string message;
    std::string id;
};

class Backend final {
public:
    explicit Backend(std::filesystem::path storage_root = {});

    const std::filesystem::path& storageRoot() const noexcept;
    SystemSnapshot systemSnapshot() const;
    std::vector<ProcessInfo> listProcesses(std::size_t limit = 64) const;
    std::vector<FileEntry> listFiles(const std::filesystem::path& directory,
                                     std::size_t limit = 256) const;
    std::vector<FileSearchResult> searchFiles(const std::filesystem::path& root,
                                              const std::string& query,
                                              bool search_contents = false,
                                              std::size_t limit = 100) const;

    PeInfo inspectPortableExecutable(const std::filesystem::path& file) const;
    OperationResult launchExecutable(const std::filesystem::path& file,
                                     bool operator_confirmed) const;

    OperationResult createSnapshot(const std::filesystem::path& source_directory,
                                   const std::string& label = {}) const;
    std::vector<SnapshotInfo> listSnapshots() const;
    OperationResult restoreSnapshot(const std::string& snapshot_id,
                                    bool operator_confirmed) const;

    OperationResult postNotification(const std::string& title,
                                     const std::string& body) const;
    std::vector<Notification> listNotifications() const;
    OperationResult markNotificationRead(const std::string& notification_id,
                                         bool read = true) const;

    bool setPreference(const std::string& key, const std::string& value) const;
    std::string preference(const std::string& key,
                           const std::string& fallback = {}) const;

    OperationResult saveClipboardText(const std::string& text) const;
    std::vector<ClipboardEntry> listClipboardEntries() const;
    OperationResult clearClipboardVault() const;

    OperationResult saveMacro(const std::string& name,
                              const std::vector<std::string>& actions) const;
    std::vector<MacroProfile> listMacros() const;
    std::vector<std::string> macroActions(const std::string& macro_id) const;

    FrameTelemetry readFrameTelemetryCsv(const std::filesystem::path& file) const;
    std::string runSafeCommand(const std::string& command) const;

private:
    std::filesystem::path storage_root_;
};

} // namespace dak::shell

#endif