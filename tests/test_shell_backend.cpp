#include "../mora/native/shell_backend.hpp"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

static void write(const fs::path& path, const std::string& content)
{
    fs::create_directories(path.parent_path());
    std::ofstream output(path, std::ios::binary);
    output << content;
}

int main()
{
    const fs::path root = fs::temp_directory_path() / ("dak-shell-test-" + std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    const fs::path source = root / "source";
    const fs::path state = root / "state";
    fs::create_directories(source / "nested");
    write(source / "notes.md", "Reaper desktop shell backend and system design");
    write(source / "nested" / "main.rpr", "flow main |> verify");
    dak::shell::Backend backend(state);

    const auto listed = backend.listFiles(source);
    assert(listed.size() == 2);
    const auto byName = backend.searchFiles(source, "notes", false);
    assert(byName.size() == 1 && byName.front().name == "notes.md");
    const auto byContent = backend.searchFiles(source, "desktop shell", true);
    assert(byContent.size() == 1 && byContent.front().matched_content);

    const auto status = backend.systemSnapshot();
    assert(!status.operating_system.empty());
    assert(status.logical_processors > 0);
    assert(!backend.listProcesses(8).empty());

    assert(backend.setPreference("privacy.clipboard_capture", "true"));
    assert(!backend.setPreference("system.run_arbitrary_commands", "true"));
    assert(backend.preference("privacy.clipboard_capture") == "true");
    assert(backend.setPreference("privacy.clipboard_capture", "false"));
    assert(backend.preference("privacy.clipboard_capture") == "false");
    assert(backend.setPreference("privacy.clipboard_capture", "true"));
    assert(backend.saveClipboardText("clipboard payload").succeeded);
    assert(backend.listClipboardEntries().size() == 1);
    assert(backend.clearClipboardVault().succeeded);
    assert(backend.listClipboardEntries().empty());

    const auto notification = backend.postNotification("Build complete", "The native backend tests passed.");
    assert(notification.succeeded);
    assert(backend.listNotifications().size() == 1);
    assert(backend.markNotificationRead(notification.id).succeeded);
    assert(backend.listNotifications().front().read);

    const auto macro = backend.saveMacro("Code workspace", {"open:abriganza", "open:reaper-workbench", "open:terminal"});
    assert(macro.succeeded);
    assert(backend.listMacros().size() == 1);
    assert(backend.macroActions(macro.id).size() == 3);
    assert(backend.macroActions(macro.id).back() == "open:terminal");
    assert(!backend.saveMacro("Unsafe", {"exec:rm -rf /"}).succeeded);

    const auto snapshot = backend.createSnapshot(source, "before-refactor");
    assert(snapshot.succeeded);
    write(source / "notes.md", "overwritten");
    write(source / "new.txt", "new file");
    assert(!backend.restoreSnapshot(snapshot.id, false).succeeded);
    assert(backend.restoreSnapshot(snapshot.id, true).succeeded);
    std::ifstream restored(source / "notes.md");
    std::string restoredText;
    std::getline(restored, restoredText);
    assert(restoredText == "Reaper desktop shell backend and system design");
    assert(!fs::exists(source / "new.txt"));
    bool rollbackBackupExists = false;
    for (const auto& entry : fs::directory_iterator(source.parent_path())) {
        if (entry.path().filename().string().rfind("source.dak-rollback-", 0) == 0) {
            rollbackBackupExists = true;
            break;
        }
    }
    assert(rollbackBackupExists);

    const auto unsafe = backend.runSafeCommand("help && whoami");
    assert(unsafe.find("не разрешена") != std::string::npos);
    const auto help = backend.runSafeCommand("help");
    assert(help.find("Произвольные команды ОС не поддерживаются") != std::string::npos);

    const fs::path telemetry = root / "frame-telemetry.csv";
    write(telemetry, "fps,frame_time_ms,gpu_percent,cpu_percent\n60,16.67,42,18\n58,17.24,45,21\n");
    const auto frameData = backend.readFrameTelemetryCsv(telemetry);
    assert(frameData.valid && frameData.samples == 2);
    assert(frameData.latest_fps == 58.0);
    assert(frameData.average_fps > 58.9 && frameData.average_fps < 59.1);
    assert(frameData.gpu_percent == 45.0 && frameData.cpu_percent == 21.0);

    const auto invalidPe = backend.inspectPortableExecutable(source / "notes.md");
    assert(!invalidPe.valid);
    assert(!backend.launchExecutable(source / "notes.md", true).succeeded);

    std::error_code ignored;
    fs::remove_all(root, ignored);
    std::cout << "DAK shell backend tests passed\n";
    return 0;
}