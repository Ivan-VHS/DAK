#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603

#include <windows.h>
#include <commdlg.h>
#include <richedit.h>
#include <shlobj.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <iterator>
#include <stdexcept>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "kaskad_studio/studio_core.hpp"
#include "kaskad/research_search.h"

namespace fs = std::filesystem;
using kaskad::studio::BuildSystem;
using kaskad::studio::FileEntry;
using kaskad::studio::Repository;
using kaskad::studio::SearchHit;

namespace {

constexpr wchar_t kWindowClass[] = L"KaskadNativeStudioWindow";
constexpr UINT WM_STUDIO_TASK_DONE = WM_APP + 41u;
constexpr std::size_t kMaxEditorBytes = 1024u * 1024u;
constexpr std::size_t kMaxProcessOutput = 2u * 1024u * 1024u;
constexpr DWORD kDefaultProcessTimeoutMs = 10u * 60u * 1000u;

enum ControlId {
    ID_REPOSITORIES = 1001,
    ID_FILES = 1002,
    ID_FILE_FILTER = 1003,
    ID_FILE_CATEGORY = 1004,
    ID_EDITOR = 1005,
    ID_INSPECTOR = 1006,
    ID_OUTPUT = 1007,
    ID_STATUS = 1008,
    ID_FILE_PATH = 1009,
    ID_WORKSPACE_PATH = 1010,
    ID_CHOOSE_WORKSPACE = 1011,
    ID_LINK_REPOSITORY = 1012,
    ID_REFRESH = 1013,
    ID_OPEN_FILE = 1014,
    ID_SAVE_FILE = 1015,
    ID_CONFIGURE = 1016,
    ID_BUILD = 1017,
    ID_TEST = 1018,
    ID_GIT_STATUS = 1019,
    ID_REAPER_TOOLS = 1020,
    ID_PYTYLIKI_PROFILE = 1021,
    ID_GLOBAL_SEARCH = 1022,
    ID_SEARCH_BUTTON = 1023,
    ID_K3_LEFT = 1024,
    ID_K3_RIGHT = 1025,
    ID_K3_OPERATION = 1026,
    ID_K3_RUN = 1027,
    ID_LIBRARY_LABEL = 1028,
    ID_WORKSPACE_LABEL = 1029,
    ID_INSPECTOR_LABEL = 1030,
    ID_OUTPUT_LABEL = 1031,
    ID_OUTPUT_CLEAR = 1032,
    ID_REAPER_CHECK = 1033,
    ID_REAPER_RUN = 1034,
    ID_COMMAND_MODE = 1035,
    ID_WORKSPACE_SEARCH_SHORTCUT = 1036,
    ID_K3_ENGINE = 1037
};

enum class TaskKind {
    process,
    search
};

struct ProcessResult {
    DWORD exit_code = 1u;
    bool timed_out = false;
    bool output_truncated = false;
    std::string output;
};

struct TaskResult {
    TaskKind kind = TaskKind::process;
    std::wstring label;
    std::string output;
    bool succeeded = false;
    bool timed_out = false;
};

struct CommandSpec {
    std::wstring executable;
    std::vector<std::wstring> arguments;
    fs::path working_directory;
    DWORD timeout_ms = kDefaultProcessTimeoutMs;
    std::wstring label;
};

constexpr COLORREF kPage = RGB(12, 16, 15);
constexpr COLORREF kHeader = RGB(20, 27, 24);
constexpr COLORREF kPanel = RGB(23, 31, 27);
constexpr COLORREF kRaised = RGB(31, 41, 35);
constexpr COLORREF kEditorSurface = RGB(15, 21, 18);
constexpr COLORREF kInputSurface = RGB(10, 15, 12);
constexpr COLORREF kText = RGB(233, 238, 230);
constexpr COLORREF kMuted = RGB(166, 180, 169);
constexpr COLORREF kJade = RGB(164, 205, 164);
constexpr COLORREF kGold = RGB(216, 173, 88);
constexpr COLORREF kSelected = RGB(39, 58, 46);
constexpr COLORREF kBorder = RGB(58, 76, 64);

HWND g_window = nullptr;
HWND g_repositories = nullptr;
HWND g_files = nullptr;
HWND g_file_filter = nullptr;
HWND g_file_category = nullptr;
HWND g_editor = nullptr;
HWND g_inspector = nullptr;
HWND g_output = nullptr;
HWND g_status = nullptr;
HWND g_file_path = nullptr;
HWND g_workspace_path = nullptr;
HWND g_global_search = nullptr;
HWND g_command_mode = nullptr;
HWND g_k3_left = nullptr;
HWND g_k3_right = nullptr;
HWND g_k3_operation = nullptr;
HWND g_k3_engine = nullptr;

HWND g_choose_workspace = nullptr;
HWND g_link_repository = nullptr;
HWND g_refresh = nullptr;
HWND g_open_file = nullptr;
HWND g_save_file = nullptr;
HWND g_configure = nullptr;
HWND g_build = nullptr;
HWND g_test = nullptr;
HWND g_git_status = nullptr;
HWND g_reaper_tools = nullptr;
HWND g_pytiliki_profile = nullptr;
HWND g_reaper_check = nullptr;
HWND g_reaper_run = nullptr;
HWND g_search_button = nullptr;
HWND g_k3_run = nullptr;
HWND g_output_clear = nullptr;

HWND g_library_label = nullptr;
HWND g_workspace_label = nullptr;
HWND g_inspector_label = nullptr;
HWND g_output_label = nullptr;

HMODULE g_rich_edit_module = nullptr;
HFONT g_ui_font = nullptr;
HFONT g_heading_font = nullptr;
HFONT g_mono_font = nullptr;
HBRUSH g_page_brush = nullptr;
HBRUSH g_header_brush = nullptr;
HBRUSH g_panel_brush = nullptr;
HBRUSH g_editor_brush = nullptr;
HBRUSH g_input_brush = nullptr;
HBRUSH g_selected_brush = nullptr;
HACCEL g_accelerators = nullptr;

std::array<fs::path, 8> g_repo_roots{};
std::array<bool, 8> g_repo_manual_links{};
std::array<std::vector<FileEntry>, 8> g_repo_files{};
std::size_t g_selected_repo = 0u;
fs::path g_workspace_root;
fs::path g_current_file;
bool g_editor_modified = false;
bool g_loading_editor = false;
bool g_task_running = false;
std::atomic_bool g_shutting_down{false};
bool g_com_initialized = false;
bool g_file_save_allowed = false;
int g_separator_left = 0;
int g_separator_right = 0;

std::vector<const FileEntry *> g_visible_files;

std::wstring widen_utf8(const std::string &value)
{
    if (value.empty()) return {};
    const int required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (required <= 0) return L"[text is not valid UTF-8]";
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), required) <= 0) {
        return L"[UTF-8 conversion failed]";
    }
    return result;
}

std::string narrow_utf8(const std::wstring &value)
{
    if (value.empty()) return {};
    const int required = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (required <= 0) return {};
    std::string result(static_cast<std::size_t>(required), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), required, nullptr, nullptr) <= 0) {
        return {};
    }
    return result;
}

void set_status(const std::wstring &message)
{
    if (g_status != nullptr) SetWindowTextW(g_status, message.c_str());
}

void append_output(const std::wstring &text)
{
    if (g_output == nullptr) return;
    const int current = GetWindowTextLengthW(g_output);
    SendMessageW(g_output, EM_SETSEL, static_cast<WPARAM>(current),
                 static_cast<LPARAM>(current));
    SendMessageW(g_output, EM_REPLACESEL, FALSE,
                 reinterpret_cast<LPARAM>(text.c_str()));
    SendMessageW(g_output, EM_SCROLLCARET, 0, 0);
}

void set_output(const std::wstring &text)
{
    if (g_output != nullptr) SetWindowTextW(g_output, text.c_str());
}

void set_control_utf8(HWND control, const std::string &text)
{
    if (control != nullptr) {
        const std::wstring wide = widen_utf8(text);
        SetWindowTextW(control, wide.c_str());
    }
}

std::wstring get_window_text(HWND control)
{
    if (control == nullptr) return {};
    const int length = GetWindowTextLengthW(control);
    if (length < 0) return {};
    std::wstring value(static_cast<std::size_t>(length) + 1u, L'\0');
    const int copied = GetWindowTextW(control, value.data(), length + 1);
    if (copied < 0) return {};
    value.resize(static_cast<std::size_t>(copied));
    return value;
}

bool is_within_directory(const fs::path &candidate, const fs::path &root)
{
    std::error_code error;
    const fs::path absolute_candidate = fs::weakly_canonical(candidate, error);
    if (error) return false;
    const fs::path absolute_root = fs::weakly_canonical(root, error);
    if (error) return false;
    const fs::path relative = fs::relative(absolute_candidate, absolute_root, error);
    if (error || relative.empty() || relative.is_absolute()) return false;
    for (const auto &component : relative) {
        if (component == L"..") return false;
    }
    return true;
}

bool read_utf8_file(const fs::path &path, std::string *contents, std::wstring *error_text)
{
    if (contents == nullptr || error_text == nullptr) return false;
    contents->clear();
    error_text->clear();

    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        *error_text = L"Cannot open file. Windows error: " + std::to_wstring(GetLastError());
        return false;
    }

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 ||
        static_cast<unsigned long long>(size.QuadPart) > kMaxEditorBytes) {
        *error_text = L"File is larger than the 1 MiB Studio editor limit or its size is unavailable.";
        CloseHandle(file);
        return false;
    }

    std::string buffer(static_cast<std::size_t>(size.QuadPart), '\0');
    std::size_t offset = 0u;
    while (offset < buffer.size()) {
        const DWORD requested = static_cast<DWORD>(
            std::min<std::size_t>(buffer.size() - offset, 256u * 1024u));
        DWORD received = 0u;
        if (!ReadFile(file, buffer.data() + offset, requested, &received, nullptr) ||
            received == 0u) {
            *error_text = L"File read ended before the complete source was loaded.";
            CloseHandle(file);
            return false;
        }
        offset += static_cast<std::size_t>(received);
    }
    CloseHandle(file);

    if (buffer.find('\0') != std::string::npos) {
        *error_text = L"Binary input is not supported by the source editor.";
        return false;
    }
    if (buffer.size() >= 3u &&
        static_cast<unsigned char>(buffer[0]) == 0xEFu &&
        static_cast<unsigned char>(buffer[1]) == 0xBBu &&
        static_cast<unsigned char>(buffer[2]) == 0xBFu) {
        buffer.erase(0u, 3u);
    }
    if (!buffer.empty() &&
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, buffer.data(),
            static_cast<int>(buffer.size()), nullptr, 0) <= 0) {
        *error_text = L"Source file is not valid UTF-8.";
        return false;
    }
    *contents = std::move(buffer);
    return true;
}

bool write_utf8_file_atomic(const fs::path &path, const std::string &contents,
                            std::wstring *error_text)
{
    if (contents.size() > kMaxEditorBytes || contents.find('\0') != std::string::npos ||
        (!contents.empty() && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            contents.data(), static_cast<int>(contents.size()), nullptr, 0) <= 0)) {
        *error_text = L"Save rejected: content is invalid UTF-8 or exceeds the 1 MiB limit.";
        return false;
    }

    fs::path temporary = path;
    temporary += L".studio.tmp." + std::to_wstring(GetCurrentProcessId());
    HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr,
        CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        *error_text = L"Cannot create temporary save file. Windows error: " +
                      std::to_wstring(GetLastError());
        return false;
    }

    std::size_t offset = 0u;
    bool success = true;
    while (offset < contents.size()) {
        const DWORD requested = static_cast<DWORD>(
            std::min<std::size_t>(contents.size() - offset, 256u * 1024u));
        DWORD written = 0u;
        if (!WriteFile(file, contents.data() + offset, requested, &written, nullptr) ||
            written == 0u) {
            success = false;
            break;
        }
        offset += static_cast<std::size_t>(written);
    }
    if (success && !FlushFileBuffers(file)) success = false;
    CloseHandle(file);

    if (!success || !MoveFileExW(temporary.c_str(), path.c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const DWORD failure = GetLastError();
        DeleteFileW(temporary.c_str());
        *error_text = L"Atomic save failed. Windows error: " + std::to_wstring(failure);
        return false;
    }
    return true;
}

std::wstring quote_windows_argument(const std::wstring &argument)
{
    if (!argument.empty() &&
        argument.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        return argument;
    }

    std::wstring quoted = L"\"";
    std::size_t backslashes = 0u;
    for (wchar_t character : argument) {
        if (character == L'\\') {
            ++backslashes;
            continue;
        }
        if (character == L'"') {
            quoted.append(backslashes * 2u + 1u, L'\\');
            quoted.push_back(L'"');
            backslashes = 0u;
            continue;
        }
        quoted.append(backslashes, L'\\');
        backslashes = 0u;
        quoted.push_back(character);
    }
    quoted.append(backslashes * 2u, L'\\');
    quoted.push_back(L'"');
    return quoted;
}

ProcessResult run_process(const CommandSpec &command)
{
    ProcessResult result;
    SECURITY_ATTRIBUTES security{};
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    HANDLE read_pipe = nullptr;
    HANDLE write_pipe = nullptr;
    if (!CreatePipe(&read_pipe, &write_pipe, &security, 65536u)) {
        result.output = "CreatePipe failed: " + std::to_string(GetLastError()) + "\n";
        return result;
    }
    (void)SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0u);

    HANDLE null_input = CreateFileW(L"NUL", GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (null_input == INVALID_HANDLE_VALUE) {
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        result.output = "Could not open NUL input handle.\n";
        return result;
    }

    std::wstring command_line = quote_windows_argument(command.executable);
    for (const std::wstring &argument : command.arguments) {
        command_line.push_back(L' ');
        command_line += quote_windows_argument(argument);
    }
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    startup.hStdInput = null_input;
    startup.hStdOutput = write_pipe;
    startup.hStdError = write_pipe;

    PROCESS_INFORMATION process{};
    const std::wstring working_directory = command.working_directory.empty()
        ? std::wstring() : command.working_directory.wstring();

    const BOOL created = CreateProcessW(
        nullptr, mutable_command.data(), nullptr, nullptr, TRUE,
        CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT,
        nullptr,
        working_directory.empty() ? nullptr : working_directory.c_str(),
        &startup, &process);

    CloseHandle(null_input);
    CloseHandle(write_pipe);
    if (!created) {
        const DWORD failure = GetLastError();
        CloseHandle(read_pipe);
        result.output = "CreateProcess failed (" + std::to_string(failure) +
                        ") for " + narrow_utf8(command.executable) + "\n";
        return result;
    }

    const auto started = std::chrono::steady_clock::now();
    bool process_exited = false;
    bool pipe_closed = false;
    std::array<char, 8192> buffer{};

    while (!process_exited || !pipe_closed) {
        DWORD available = 0u;
        if (!pipe_closed && PeekNamedPipe(read_pipe, nullptr, 0u, nullptr,
                                          &available, nullptr)) {
            if (available > 0u) {
                DWORD received = 0u;
                const DWORD request = std::min<DWORD>(
                    available, static_cast<DWORD>(buffer.size()));
                if (ReadFile(read_pipe, buffer.data(), request, &received, nullptr) &&
                    received > 0u) {
                    const std::size_t capacity_left =
                        result.output.size() < kMaxProcessOutput
                        ? kMaxProcessOutput - result.output.size() : 0u;
                    const std::size_t to_store = std::min<std::size_t>(
                        capacity_left, static_cast<std::size_t>(received));
                    result.output.append(buffer.data(), to_store);
                    if (to_store < static_cast<std::size_t>(received)) {
                        result.output_truncated = true;
                    }
                }
            } else if (process_exited) {
                pipe_closed = true;
            }
        } else {
            pipe_closed = true;
        }

        const DWORD wait = WaitForSingleObject(process.hProcess, 20u);
        if (wait == WAIT_OBJECT_0) {
            process_exited = true;
        } else if (wait == WAIT_FAILED) {
            result.output += "\nWaitForSingleObject failed.\n";
            TerminateProcess(process.hProcess, 1u);
            process_exited = true;
        }

        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - started).count();
        if (!process_exited && elapsed >= command.timeout_ms) {
            result.timed_out = true;
            TerminateProcess(process.hProcess, 1460u);
            WaitForSingleObject(process.hProcess, 5000u);
            process_exited = true;
        }
    }

    if (result.timed_out) {
        result.output += "\nStudio stopped this process after its time budget expired.\n";
    }
    if (result.output_truncated) {
        result.output += "\n[Output truncated at 2 MiB; the process was still drained.]\n";
    }
    if (!GetExitCodeProcess(process.hProcess, &result.exit_code)) {
        result.exit_code = 1u;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    CloseHandle(read_pipe);
    return result;
}

bool has_git_metadata(const fs::path &root)
{
    std::error_code error;
    return fs::exists(root / L".git", error) && !error;
}

std::wstring browse_for_folder(HWND owner, const wchar_t *title)
{
    BROWSEINFOW info{};
    info.hwndOwner = owner;
    info.lpszTitle = title;
    info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_VALIDATE;
    PIDLIST_ABSOLUTE selected = SHBrowseForFolderW(&info);
    if (selected == nullptr) return {};
    std::array<wchar_t, 32768> buffer{};
    const bool copied = SHGetPathFromIDListW(selected, buffer.data()) != FALSE;
    CoTaskMemFree(selected);
    return copied ? std::wstring(buffer.data()) : std::wstring();
}

void discover_workspace()
{
    g_workspace_root.clear();
    std::array<wchar_t, 32768> executable{};
    const DWORD length = GetModuleFileNameW(nullptr, executable.data(),
        static_cast<DWORD>(executable.size()));
    if (length > 0u && length < executable.size()) {
        fs::path directory = fs::path(executable.data()).parent_path();
        for (unsigned depth = 0u; depth < 10u && !directory.empty(); ++depth) {
            if (has_git_metadata(directory) &&
                directory.filename() == L"Kaskad") {
                g_workspace_root = directory.parent_path();
                break;
            }
            bool found_child = false;
            std::size_t count = 0u;
            const Repository *catalog = kaskad::studio::repository_catalog(&count);
            for (std::size_t index = 0u; index < count; ++index) {
                if (fs::is_directory(directory / widen_utf8(catalog[index].id))) {
                    found_child = true;
                    break;
                }
            }
            if (found_child) {
                g_workspace_root = directory;
                break;
            }
            const fs::path parent = directory.parent_path();
            if (parent == directory) break;
            directory = parent;
        }
    }
    if (g_workspace_root.empty()) {
        std::array<wchar_t, 32768> current{};
        const DWORD current_length = GetCurrentDirectoryW(
            static_cast<DWORD>(current.size()), current.data());
        if (current_length > 0u && current_length < current.size()) {
            const fs::path directory(current.data());
            if (has_git_metadata(directory) &&
                directory.filename() == L"Kaskad") {
                g_workspace_root = directory.parent_path();
            } else {
                g_workspace_root = directory;
            }
        }
    }
}

std::array<std::wstring, 8> repo_file_categories()
{
    return {{
        L"All source",
        L"Claims and graphs",
        L"Proofs and counterexamples",
        L"Evidence and vectors",
        L"Docs and architecture",
        L"Reaper source",
        L"Native C/C++ source",
        L"Configuration and schemas"
    }};
}

bool matches_category(const std::string &path, int category)
{
    std::string lower = path;
    std::transform(lower.begin(), lower.end(), lower.begin(),
        [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });

    const auto contains = [&lower](const char *needle) {
        return lower.find(needle) != std::string::npos;
    };
    switch (category) {
    case 1: return contains("claim") || contains("graph") || contains("registry");
    case 2: return contains("proof") || contains("theorem") || contains("counterexample");
    case 3: return contains("evidence") || contains("vector") || contains("status") ||
                   contains("snapshot") || contains("benchmark");
    case 4: return contains("docs/") || contains("readme") || contains("architecture");
    case 5: return fs::path(path).extension() == ".rpr" ||
                   fs::path(path).extension() == ".ka";
    case 6: {
        const std::string extension = fs::path(path).extension().string();
        return extension == ".c" || extension == ".h" ||
               extension == ".cpp" || extension == ".hpp";
    }
    case 7: {
        const std::string extension = fs::path(path).extension().string();
        return extension == ".json" || extension == ".yml" ||
               extension == ".yaml" || extension == ".toml";
    }
    default: return true;
    }
}

bool text_contains_folded(const std::string &text, const std::string &query)
{
    if (query.empty()) return true;
    const auto found = std::search(text.begin(), text.end(), query.begin(), query.end(),
        [](unsigned char left, unsigned char right) {
            return std::tolower(left) == std::tolower(right);
        });
    return found != text.end();
}

void refresh_repository_mapping()
{
    std::size_t count = 0u;
    const Repository *catalog = kaskad::studio::repository_catalog(&count);
    for (std::size_t index = 0u; index < count; ++index) {
        if (g_repo_manual_links[index]) {
            if (has_git_metadata(g_repo_roots[index])) continue;
            g_repo_manual_links[index] = false;
            g_repo_roots[index].clear();
        }
        const fs::path candidate = g_workspace_root / widen_utf8(catalog[index].id);
        std::error_code error;
        if (fs::is_directory(candidate, error) && !error && has_git_metadata(candidate)) {
            g_repo_roots[index] = fs::weakly_canonical(candidate, error);
        } else {
            g_repo_roots[index].clear();
        }
    }
    if (g_workspace_path != nullptr) {
        const std::wstring display = g_workspace_root.empty()
            ? L"WORKSPACE NOT SELECTED"
            : g_workspace_root.wstring();
        SetWindowTextW(g_workspace_path, display.c_str());
    }
}

std::size_t selected_repository_index()
{
    if (g_repositories == nullptr) return g_selected_repo;
    const LRESULT selection = SendMessageW(g_repositories, LB_GETCURSEL, 0, 0);
    if (selection == LB_ERR) return g_selected_repo;
    const LRESULT index = SendMessageW(g_repositories, LB_GETITEMDATA,
        static_cast<WPARAM>(selection), 0);
    if (index == LB_ERR || index < 0 || index >= 8) return g_selected_repo;
    return static_cast<std::size_t>(index);
}

void refresh_repository_list()
{
    if (g_repositories == nullptr) return;
    std::size_t count = 0u;
    const Repository *catalog = kaskad::studio::repository_catalog(&count);
    SendMessageW(g_repositories, LB_RESETCONTENT, 0, 0);
    for (std::size_t index = 0u; index < count; ++index) {
        const std::wstring name = widen_utf8(catalog[index].name);
        const std::wstring text = (g_repo_roots[index].empty() ? L"[ NOT LINKED ]  "
                                                               : L"[ LINKED ]      ") + name;
        const LRESULT item = SendMessageW(g_repositories, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(text.c_str()));
        if (item != LB_ERR && item != LB_ERRSPACE) {
            SendMessageW(g_repositories, LB_SETITEMDATA,
                static_cast<WPARAM>(item), static_cast<LPARAM>(index));
        }
    }
    if (count > 0u) {
        g_selected_repo = std::min(g_selected_repo, count - 1u);
        SendMessageW(g_repositories, LB_SETCURSEL,
            static_cast<WPARAM>(g_selected_repo), 0);
    }
}

void update_inspector()
{
    const Repository *catalog = kaskad::studio::repository_catalog(nullptr);
    const Repository &repository = catalog[g_selected_repo];
    std::wstring report;
    report += L"REPOSITORY INSPECTOR\r\n\r\n";
    report += L"Name: " + widen_utf8(repository.name) + L"\r\n";
    report += L"Remote: " + widen_utf8(repository.url) + L"\r\n";
    report += L"Build system: ";
    report += repository.build_system == BuildSystem::cmake ? L"CMake" : L"Cargo";
    report += L"\r\nLocal checkout: ";
    report += g_repo_roots[g_selected_repo].empty()
        ? L"NOT LINKED" : g_repo_roots[g_selected_repo].wstring();
    report += L"\r\n\r\nCAPABILITY NOTES\r\n";
    report += widen_utf8(repository.description);
    report += L"\r\n\r\nKASKAD RESPONSIBILITY\r\n";
    report += L"Kaskad owns canonical mathematical documents, claim records and evidence provenance.\r\n";
    report += L"Reaper owns .rpr language semantics; Pytyliki supplies independent native validators.\r\n";
    report += L"\r\nEVIDENCE STATUS\r\n";
    report += L"Mathematical proof, proof checking, finite computation and implementation maturity are separate axes.\r\n";
    report += L"An exit code or passing test is not a theorem verdict.\r\n";
    report += L"K3 tool panel: Pytyliki strict-canonical signed-int64 arithmetic only; not arbitrary precision and not proof.";
    SetWindowTextW(g_inspector, report.c_str());
}

void clear_active_document(const wchar_t *message)
{
    g_loading_editor = true;
    SetWindowTextW(g_editor, message != nullptr ? message : L"");
    g_loading_editor = false;
    g_current_file.clear();
    g_editor_modified = false;
    g_file_save_allowed = false;
    SetWindowTextW(g_file_path, L"No source selected");
    SendMessageW(g_editor, EM_SETREADONLY, FALSE, 0);
    EnableWindow(g_save_file, FALSE);
}

void refresh_file_list(bool force_reload = false)
{
    const std::size_t index = selected_repository_index();
    g_selected_repo = index;
    if (g_files == nullptr) return;
    SendMessageW(g_files, LB_RESETCONTENT, 0, 0);
    g_visible_files.clear();

    if (g_repo_roots[index].empty()) {
        SetWindowTextW(g_file_path, L"REPOSITORY NOT LINKED");
        clear_active_document(
            L"Link this repository or choose a workspace folder containing sibling checkouts.\r\n\r\n"
            L"The Studio does not clone repositories or access the network automatically.");
        SetWindowTextW(g_file_path, L"REPOSITORY NOT LINKED");
        update_inspector();
        return;
    }

    if (force_reload || g_repo_files[index].empty()) {
        g_repo_files[index] = kaskad::studio::enumerate_repository_files(g_repo_roots[index]);
    }
    const std::wstring filter = get_window_text(g_file_filter);
    const std::string filter_utf8 = narrow_utf8(filter);
    const LRESULT category = SendMessageW(g_file_category, CB_GETCURSEL, 0, 0);
    const int category_index = category == CB_ERR ? 0 : static_cast<int>(category);

    for (const FileEntry &file : g_repo_files[index]) {
        if (!matches_category(file.relative_path, category_index) ||
            !text_contains_folded(file.relative_path, filter_utf8)) continue;
        g_visible_files.push_back(&file);
        const std::wstring display = widen_utf8(file.relative_path) + L"   [" +
            std::to_wstring(file.size_bytes) + L" B]";
        const LRESULT item = SendMessageW(g_files, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(display.c_str()));
        if (item != LB_ERR && item != LB_ERRSPACE) {
            SendMessageW(g_files, LB_SETITEMDATA, static_cast<WPARAM>(item),
                static_cast<LPARAM>(g_visible_files.size() - 1u));
        }
    }
    update_inspector();
    set_status(L"Repository inventory refreshed. File discovery is bounded and skips build/output folders.");
}

bool confirm_discard_changes()
{
    if (!g_editor_modified) return true;
    const int answer = MessageBoxW(g_window,
        L"The current source has unsaved changes. Discard them?",
        L"Kaskad Studio", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
    return answer == IDYES;
}

void open_source_file(const fs::path &path, bool require_current_repo)
{
    if (!confirm_discard_changes()) return;
    if (!require_current_repo) {
        for (std::size_t index = 0u; index < g_repo_roots.size(); ++index) {
            if (!g_repo_roots[index].empty() && is_within_directory(path, g_repo_roots[index])) {
                if (g_selected_repo != index) {
                    g_selected_repo = index;
                    refresh_repository_list();
                    refresh_file_list();
                }
                break;
            }
        }
    }
    if (!kaskad::studio::is_text_source_file(path)) {
        MessageBoxW(g_window, L"This file type is not in the supported source/document list.",
                    L"Kaskad Studio", MB_OK | MB_ICONINFORMATION);
        return;
    }

    std::string source;
    std::wstring error;
    if (!read_utf8_file(path, &source, &error)) {
        MessageBoxW(g_window, error.c_str(), L"Kaskad Studio",
                    MB_OK | MB_ICONWARNING);
        return;
    }

    g_loading_editor = true;
    set_control_utf8(g_editor, source);
    g_loading_editor = false;
    g_current_file = fs::weakly_canonical(path);
    SetWindowTextW(g_file_path, g_current_file.wstring().c_str());
    const fs::path allowed_root = g_repo_roots[g_selected_repo];
    g_file_save_allowed = !allowed_root.empty() &&
        is_within_directory(g_current_file, allowed_root);
    SendMessageW(g_editor, EM_SETREADONLY, g_file_save_allowed ? FALSE : TRUE, 0);
    g_editor_modified = false;
    EnableWindow(g_save_file, g_file_save_allowed ? TRUE : FALSE);
    set_status(g_file_save_allowed
        ? L"Source loaded. Edits remain local until you press SAVE."
        : L"Source loaded read-only: the file is outside the linked repository boundary.");
}

void open_selected_source()
{
    const LRESULT selection = SendMessageW(g_files, LB_GETCURSEL, 0, 0);
    if (selection == LB_ERR) return;
    const LRESULT item_index = SendMessageW(g_files, LB_GETITEMDATA,
        static_cast<WPARAM>(selection), 0);
    if (item_index == LB_ERR || item_index < 0 ||
        static_cast<std::size_t>(item_index) >= g_visible_files.size()) return;
    open_source_file(g_visible_files[static_cast<std::size_t>(item_index)]->absolute_path, true);
}

void open_file_dialog()
{
    std::array<wchar_t, 32768> path{};
    static const wchar_t filter[] =
        L"Research and source files\0*.rpr;*.ka;*.md;*.json;*.jsonl;*.c;*.h;*.cpp;*.hpp;*.yaml;*.yml;*.toml\0"
        L"All files\0*.*\0\0";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = path.data();
    dialog.nMaxFile = static_cast<DWORD>(path.size());
    dialog.lpstrTitle = L"Open source or research document";
    dialog.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
                   OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&dialog)) {
        open_source_file(fs::path(path.data()), false);
    }
}

void save_current_source()
{
    if (g_current_file.empty() || !g_file_save_allowed ||
        !is_within_directory(g_current_file, g_repo_roots[g_selected_repo])) {
        set_status(L"Save denied: the source is not inside the selected repository.");
        return;
    }
    const int length = GetWindowTextLengthW(g_editor);
    if (length < 0 || static_cast<std::size_t>(length) > kMaxEditorBytes) {
        set_status(L"Save denied: source exceeds the editor limit.");
        return;
    }
    std::wstring wide(static_cast<std::size_t>(length) + 1u, L'\0');
    const int copied = GetWindowTextW(g_editor, wide.data(), length + 1);
    if (copied < 0) {
        set_status(L"Could not read the editor buffer.");
        return;
    }
    wide.resize(static_cast<std::size_t>(copied));
    const std::string utf8 = narrow_utf8(wide);
    std::wstring error;
    if (!write_utf8_file_atomic(g_current_file, utf8, &error)) {
        set_status(error);
        return;
    }
    g_editor_modified = false;
    set_status(L"Source saved atomically. The repository history was not modified.");
}

void choose_workspace()
{
    if (g_editor_modified && !confirm_discard_changes()) return;
    const std::wstring folder = browse_for_folder(g_window, L"Choose a workspace parent containing local repository folders");
    if (folder.empty()) return;
    const fs::path selected(folder);
    if (has_git_metadata(selected) &&
        selected.filename() != L"") {
        const Repository *repo = nullptr;
        std::size_t count = 0u;
        const Repository *catalog = kaskad::studio::repository_catalog(&count);
        for (std::size_t index = 0u; index < count; ++index) {
            if (selected.filename() == widen_utf8(catalog[index].id)) {
                repo = &catalog[index];
                g_selected_repo = index;
                break;
            }
        }
        if (repo != nullptr) g_workspace_root = selected.parent_path();
        else g_workspace_root = selected;
    } else {
        g_workspace_root = selected;
    }
    for (auto &files : g_repo_files) files.clear();
    g_repo_manual_links.fill(false);
    clear_active_document(L"");
    refresh_repository_mapping();
    refresh_repository_list();
    refresh_file_list();
    set_status(L"Workspace linked. Only local checkouts are used; no clone or network operation was performed.");
}

void link_selected_repository()
{
    if (g_editor_modified && !confirm_discard_changes()) return;
    const std::wstring folder = browse_for_folder(g_window,
        L"Choose the local checkout folder for the selected repository");
    if (folder.empty()) return;
    const fs::path selected(folder);
    if (!has_git_metadata(selected)) {
        MessageBoxW(g_window, L"The selected folder does not contain Git metadata (.git).",
                    L"Kaskad Studio", MB_OK | MB_ICONWARNING);
        return;
    }
    const Repository *catalog = kaskad::studio::repository_catalog(nullptr);
    const fs::path final_path = fs::weakly_canonical(selected);
    const std::wstring expected = widen_utf8(catalog[g_selected_repo].id);
    if (final_path.filename() != expected) {
        const int answer = MessageBoxW(g_window,
            L"The folder name differs from the repository name. Link this checkout anyway?",
            L"Kaskad Studio", MB_YESNO | MB_ICONQUESTION);
        if (answer != IDYES) return;
    }
    g_repo_roots[g_selected_repo] = final_path;
    g_repo_manual_links[g_selected_repo] = true;
    g_repo_files[g_selected_repo].clear();
    clear_active_document(L"");
    if (g_workspace_root.empty()) g_workspace_root = final_path.parent_path();
    refresh_repository_list();
    refresh_file_list();
}

void refresh_studio()
{
    if (g_editor_modified && !confirm_discard_changes()) return;
    for (auto &files : g_repo_files) files.clear();
    refresh_repository_mapping();
    refresh_repository_list();
    refresh_file_list(true);
    set_status(L"Workspace refreshed.");
}

fs::path repository_build_directory(std::size_t index, const fs::path &root)
{
    const Repository *catalog = kaskad::studio::repository_catalog(nullptr);
    const std::wstring directory =
        catalog[index].id == std::string("Kaskad") ? L"studio-workspace" : L"studio";
    return root / L"build" / directory;
}

std::vector<std::wstring> build_directory_arguments(std::size_t index, const fs::path &root)
{
    return {
        L"-S", root.wstring(),
        L"-B", repository_build_directory(index, root).wstring(),
        L"-DCMAKE_BUILD_TYPE=Release"
    };
}

std::vector<CommandSpec> configure_commands(std::size_t index)
{
    const Repository *catalog = kaskad::studio::repository_catalog(nullptr);
    const Repository &repository = catalog[index];
    const fs::path root = g_repo_roots[index];
    if (root.empty()) return {};

    if (repository.build_system == BuildSystem::cargo) {
        return {{
            L"cargo", {L"metadata", L"--format-version", L"1", L"--no-deps"},
            root, 30000u, L"Cargo workspace metadata"
        }};
    }

    std::vector<std::wstring> arguments = build_directory_arguments(index, root);
    if (repository.id == std::string("Reaper")) {
        arguments.push_back(L"-DREAPER_BUILD_TESTS=ON");
    } else if (repository.id == std::string("Pytyliki")) {
        arguments.push_back(L"-DBUILD_TESTING=OFF");
    } else if (repository.id == std::string("VentuSample")) {
        arguments.push_back(L"-DVENTU_BUILD_DESKTOP=OFF");
        arguments.push_back(L"-DVENTU_BUILD_TESTS=ON");
    }
    return {{L"cmake", std::move(arguments), root, 180000u, L"CMake configure"}};
}

std::vector<CommandSpec> build_commands(std::size_t index)
{
    const Repository *catalog = kaskad::studio::repository_catalog(nullptr);
    const fs::path root = g_repo_roots[index];
    if (root.empty()) return {};
    const fs::path build = repository_build_directory(index, root);
    if (catalog[index].build_system == BuildSystem::cargo) {
        return {{L"cargo", {L"build", L"--workspace", L"--all-targets"},
                 root, 600000u, L"Cargo workspace build"}};
    }

    if (catalog[index].id == std::string("Pytyliki")) {
        return {{L"cmake", {L"--build", build.wstring(), L"--config", L"Release",
                            L"--target", L"pytyliki-workbench-cli", L"pytyliki-k3",
                            L"--parallel", L"2"},
                 root, 900000u, L"Pytyliki native tools build"}};
    }
    if (catalog[index].id == std::string("Kaskad")) {
        const std::wstring compile_code =
            L"import compileall; "
            L"ok=compileall.compile_dir('src', quiet=1, force=True) and "
            L"compileall.compile_dir('tests', quiet=1, force=True); "
            L"raise SystemExit(0 if ok else 1)";
        return {
            {L"cmake", {L"--build", build.wstring(), L"--config", L"Release",
                        L"--parallel", L"2"},
             root, 900000u, L"Kaskad native C/C++17 build"},
            {L"python", {L"-c", compile_code},
             root, 120000u, L"Kaskad Python reference compile check"}
        };
    }
    return {{L"cmake", {L"--build", build.wstring(), L"--config", L"Release",
                        L"--parallel", L"2"},
             root, 900000u, L"Native repository build"}};
}

std::vector<CommandSpec> test_commands(std::size_t index)
{
    const Repository *catalog = kaskad::studio::repository_catalog(nullptr);
    const fs::path root = g_repo_roots[index];
    if (root.empty()) return {};
    if (catalog[index].build_system == BuildSystem::cargo) {
        return {{L"cargo", {L"test", L"--workspace"},
                 root, 900000u, L"Cargo workspace tests"}};
    }
    if (catalog[index].id == std::string("Pytyliki")) {
        const fs::path test_build = root / L"build" / L"studio-tests";
        return {
            {L"cmake", {L"-S", root.wstring(), L"-B", test_build.wstring(),
                        L"-DCMAKE_BUILD_TYPE=Release", L"-DBUILD_TESTING=ON"},
             root, 300000u, L"Configure Pytyliki K3 test profile"},
            {L"cmake", {L"--build", test_build.wstring(), L"--config", L"Release",
                        L"--target", L"pytyliki-k3-tests", L"pytyliki-k3", L"--parallel", L"2"},
             root, 900000u, L"Build Pytyliki K3 native tests"},
            {L"ctest", {L"--test-dir", test_build.wstring(), L"-C", L"Release",
                        L"-R", L"kaskad-k3", L"--output-on-failure"},
             root, 180000u, L"Pytyliki bounded K3 conformance tests"}
        };
    }
    if (catalog[index].id == std::string("Kaskad")) {
        const std::wstring test_code =
            L"import sys,unittest; sys.path.insert(0, 'src'); "
            L"suite=unittest.defaultTestLoader.discover('tests'); "
            L"result=unittest.TextTestRunner(verbosity=2).run(suite); "
            L"raise SystemExit(0 if result.wasSuccessful() else 1)";
        return {
            {L"ctest", {L"--test-dir", repository_build_directory(index, root).wstring(),
                        L"-C", L"Release", L"--output-on-failure"},
             root, 900000u, L"Kaskad native C/C++ tests"},
            {L"python", {L"-c", test_code},
             root, 900000u, L"Kaskad exact reference and research tests"}
        };
    }
    return {{L"ctest", {L"--test-dir", repository_build_directory(index, root).wstring(),
                        L"-C", L"Release", L"--output-on-failure"},
             root, 900000u, L"CTest"}};
}

fs::path find_binary(const fs::path &root, const wchar_t *name)
{
    const std::array<fs::path, 4> candidates{{
        root / L"build" / L"studio" / L"Release" / name,
        root / L"build" / L"studio" / name,
        root / L"build" / L"Release" / name,
        root / L"build" / name
    }};
    std::error_code error;
    for (const fs::path &candidate : candidates) {
        if (fs::is_regular_file(candidate, error) && !error) return candidate;
        error.clear();
    }
    return {};
}

std::vector<CommandSpec> reaper_native_commands()
{
    const fs::path root = g_repo_roots[1];
    if (root.empty()) return {};
    const fs::path binary = find_binary(root, L"reaper-c.exe");
    if (binary.empty()) return {};
    return {
        {binary.wstring(), {L"--version"}, root, 15000u, L"Reaper native version"},
        {binary.wstring(), {L"--capabilities"}, root, 30000u, L"Reaper C17 capability catalog"},
        {binary.wstring(), {L"--frameworks"}, root, 30000u, L"Reaper C17 framework catalog"}
    };
}

std::vector<CommandSpec> reaper_portfolio_commands()
{
    const fs::path root = g_repo_roots[1];
    if (root.empty() || !fs::is_regular_file(root / L"reaper" / L"cli.py")) return {};
    return {
        {L"python", {L"-m", L"reaper", L"--catalog"}, root, 30000u,
         L"Reaper token catalog"},
        {L"python", {L"-m", L"reaper", L"--products"}, root, 30000u,
         L"Reaper integrated products"},
        {L"python", {L"-m", L"reaper", L"--plugins"}, root, 30000u,
         L"Reaper plugin catalog"},
        {L"python", {L"-m", L"reaper", L"--embedded-targets"}, root, 30000u,
         L"Reaper embedded target catalog"},
        {L"python", {L"-m", L"reaper", L"--systems-languages", L"--systems-json"}, root, 30000u,
         L"Reaper systems language profiles"},
        {L"python", {L"-m", L"reaper", L"--systems-architectures", L"--architectures-json"}, root, 30000u,
         L"Reaper systems architecture profiles"},
        {L"python", {L"-m", L"reaper", L"--systems-ecosystems", L"--ecosystems-json"}, root, 30000u,
         L"Reaper systems ecosystem profiles"}
    };
}

std::vector<CommandSpec> reaper_reference_check_commands()
{
    if (g_repo_roots[1].empty() ||
        !fs::is_regular_file(g_repo_roots[1] / L"reaper" / L"cli.py") ||
        g_current_file.empty() || g_current_file.extension() != L".rpr" ||
        !is_within_directory(g_current_file, g_repo_roots[1])) return {};
    return {{
        L"python",
        {L"-m", L"reaper", g_current_file.wstring(), L"--check", L"--json",
         L"--steps", L"1000000", L"--items", L"100000",
         L"--text-length", L"1000000"},
        g_repo_roots[1], 120000u, L"Reaper reference syntax and static type check"
    }};
}

std::vector<CommandSpec> reaper_reference_run_commands()
{
    if (g_repo_roots[1].empty() || g_current_file.empty() ||
        g_current_file.extension() != L".rpr" ||
        !is_within_directory(g_current_file, g_repo_roots[1])) return {};
    return {{
        L"python",
        {L"-m", L"reaper", g_current_file.wstring(), L"--json",
         L"--steps", L"100000", L"--items", L"10000",
         L"--text-length", L"250000", L"--heap-bytes", L"16777216",
         L"--open-resources", L"16"},
        g_repo_roots[1], 120000u, L"Reaper bounded reference runtime"
    }};
}

std::vector<CommandSpec> pytyliki_profile_commands()
{
    const fs::path root = g_repo_roots[2];
    if (root.empty()) return {};
    const fs::path binary = find_binary(root, L"pytyliki-workbench-cli.exe");
    if (binary.empty()) return {};
    return {
        {binary.wstring(), {L"--profile", L"--json"}, root, 60000u,
         L"Pytyliki read-only processor profile"},
        {binary.wstring(), {L"--suite", L"--repeat", L"3", L"--json"}, root, 300000u,
         L"Pytyliki bounded CPU/memory measurement suite"}
    };
}

void launch_process_task(std::vector<CommandSpec> commands, const std::wstring &label,
                         bool allow_modified_source = false)
{
    if (g_task_running || commands.empty()) return;
    if (g_editor_modified && !allow_modified_source) {
        set_status(L"Save the active source before running an external repository command.");
        return;
    }

    g_task_running = true;
    EnableWindow(g_configure, FALSE);
    EnableWindow(g_build, FALSE);
    EnableWindow(g_test, FALSE);
    EnableWindow(g_git_status, FALSE);
    EnableWindow(g_reaper_tools, FALSE);
    EnableWindow(g_pytiliki_profile, FALSE);
    EnableWindow(g_reaper_check, FALSE);
    EnableWindow(g_reaper_run, FALSE);
    EnableWindow(g_search_button, FALSE);
    EnableWindow(g_editor, FALSE);
    EnableWindow(g_open_file, FALSE);
    EnableWindow(g_save_file, FALSE);
    EnableWindow(g_choose_workspace, FALSE);
    EnableWindow(g_link_repository, FALSE);
    EnableWindow(g_refresh, FALSE);
    EnableWindow(g_repositories, FALSE);
    EnableWindow(g_files, FALSE);
    EnableWindow(g_file_filter, FALSE);
    EnableWindow(g_file_category, FALSE);
    EnableWindow(g_global_search, FALSE);
    EnableWindow(g_command_mode, FALSE);
    EnableWindow(g_k3_left, FALSE);
    EnableWindow(g_k3_right, FALSE);
    EnableWindow(g_k3_operation, FALSE);
    EnableWindow(g_k3_engine, FALSE);
    EnableWindow(g_k3_run, FALSE);
    set_status(L"RUNNING: " + label);
    append_output(L"\r\n===== " + label + L" =====\r\n");

    const HWND target = g_window;
    try {
        std::thread([target, commands = std::move(commands), label]() mutable {
            auto *result = new TaskResult();
            result->kind = TaskKind::process;
            result->label = label;
            result->succeeded = true;
            try {
                for (const CommandSpec &command : commands) {
                    result->output += "\r\n> " + narrow_utf8(command.executable);
                    for (const auto &argument : command.arguments) {
                        result->output += " " + narrow_utf8(argument);
                    }
                    result->output += "\r\n";
                    ProcessResult process = run_process(command);
                    result->output += process.output;
                    result->timed_out = result->timed_out || process.timed_out;
                    if (process.exit_code != 0u || process.timed_out) {
                        result->succeeded = false;
                        result->output += "\r\n[exit code " +
                            std::to_string(process.exit_code) + "]\r\n";
                        break;
                    }
                }
            } catch (const std::exception &exception) {
                result->succeeded = false;
                result->output += "\r\nStudio worker exception: ";
                result->output += exception.what();
                result->output += "\r\n";
            } catch (...) {
                result->succeeded = false;
                result->output += "\r\nStudio worker failed with an unknown exception.\r\n";
            }
            if (g_shutting_down.load() || !PostMessageW(target, WM_STUDIO_TASK_DONE,
                0, reinterpret_cast<LPARAM>(result))) {
                delete result;
            }
        }).detach();
    } catch (...) {
        g_task_running = false;
        EnableWindow(g_configure, TRUE);
        EnableWindow(g_build, TRUE);
        EnableWindow(g_test, TRUE);
        EnableWindow(g_git_status, TRUE);
        EnableWindow(g_reaper_tools, TRUE);
        EnableWindow(g_pytiliki_profile, TRUE);
        EnableWindow(g_reaper_check, TRUE);
        EnableWindow(g_reaper_run, TRUE);
        EnableWindow(g_search_button, TRUE);
        EnableWindow(g_editor, TRUE);
        EnableWindow(g_open_file, TRUE);
        EnableWindow(g_save_file, g_file_save_allowed ? TRUE : FALSE);
        EnableWindow(g_choose_workspace, TRUE);
        EnableWindow(g_link_repository, TRUE);
        EnableWindow(g_refresh, TRUE);
        EnableWindow(g_repositories, TRUE);
        EnableWindow(g_files, TRUE);
        EnableWindow(g_file_filter, TRUE);
        EnableWindow(g_file_category, TRUE);
        EnableWindow(g_global_search, TRUE);
        EnableWindow(g_command_mode, TRUE);
        EnableWindow(g_k3_left, TRUE);
        EnableWindow(g_k3_right, TRUE);
        EnableWindow(g_k3_operation, TRUE);
        EnableWindow(g_k3_engine, TRUE);
        EnableWindow(g_k3_run, TRUE);
        set_status(L"Could not start the repository command worker.");
    }
}

void launch_search_task()
{
    if (g_task_running) return;
    if (g_editor_modified) {
        set_status(L"Save the active source before running a workspace-wide search.");
        return;
    }
    const std::string query = narrow_utf8(get_window_text(g_global_search));
    if (query.empty()) {
        set_status(L"Enter a query before searching.");
        return;
    }
    if (query.size() >= KASKAD_SEARCH_QUERY_CAP) {
        set_status(L"Search query exceeds the 256-byte native search API limit.");
        return;
    }
    std::vector<std::pair<std::string, fs::path>> roots;
    const Repository *catalog = kaskad::studio::repository_catalog(nullptr);
    for (std::size_t index = 0u; index < g_repo_roots.size(); ++index) {
        if (!g_repo_roots[index].empty()) {
            roots.emplace_back(catalog[index].name, g_repo_roots[index]);
        }
    }
    if (roots.empty()) {
        set_status(L"Link at least one local repository before workspace search.");
        return;
    }

    g_task_running = true;
    EnableWindow(g_search_button, FALSE);
    EnableWindow(g_editor, FALSE);
    EnableWindow(g_open_file, FALSE);
    EnableWindow(g_save_file, FALSE);
    EnableWindow(g_files, FALSE);
    EnableWindow(g_repositories, FALSE);
    EnableWindow(g_global_search, FALSE);
    EnableWindow(g_command_mode, FALSE);
    set_status(L"Searching linked checkouts (bounded to 5,000 files and 250 matches)...");
    const HWND target = g_window;
    try {
        std::thread([target, roots = std::move(roots), query]() mutable {
            auto *task = new TaskResult();
            task->kind = TaskKind::search;
            task->label = L"Cross-repository source search";
            task->succeeded = true;
            try {
                const auto results = kaskad::studio::search_repository_roots(
                    roots, query, 5000u, 250u);
                task->output = "Search results: " + std::to_string(results.size()) +
                    " stored matches. Scope: linked repositories; bounded source files only.\r\n";
                for (const SearchHit &hit : results) {
                    task->output += "\r\n[" + hit.repository + "] " + hit.path +
                        ":" + std::to_string(hit.line_number) + "\r\n" + hit.snippet + "\r\n";
                }
            } catch (const std::exception &exception) {
                task->succeeded = false;
                task->output += "Studio search exception: ";
                task->output += exception.what();
                task->output += "\r\n";
            } catch (...) {
                task->succeeded = false;
                task->output += "Studio search failed with an unknown exception.\r\n";
            }
            if (g_shutting_down.load() || !PostMessageW(target, WM_STUDIO_TASK_DONE,
                0, reinterpret_cast<LPARAM>(task))) {
                delete task;
            }
        }).detach();
    } catch (...) {
        g_task_running = false;
        EnableWindow(g_search_button, TRUE);
        EnableWindow(g_editor, TRUE);
        EnableWindow(g_open_file, TRUE);
        EnableWindow(g_save_file, g_file_save_allowed ? TRUE : FALSE);
        EnableWindow(g_files, TRUE);
        EnableWindow(g_repositories, TRUE);
        EnableWindow(g_global_search, TRUE);
        EnableWindow(g_command_mode, TRUE);
        set_status(L"Could not start search worker.");
    }
}

void run_command_deck()
{
    const LRESULT selection = SendMessageW(g_command_mode, CB_GETCURSEL, 0, 0);
    if (selection == CB_ERR) {
        set_status(L"Choose a command-deck action first.");
        return;
    }
    if (selection == 0) {
        launch_search_task();
        return;
    }

    const fs::path root = g_repo_roots[g_selected_repo];
    if (root.empty()) {
        set_status(L"Link the selected repository before running Git operations.");
        return;
    }
    const std::wstring input = get_window_text(g_global_search);
    if (g_editor_modified) {
        set_status(L"Save or discard the active source before changing repository state.");
        return;
    }

    std::vector<CommandSpec> commands;
    const std::wstring repository_name =
        widen_utf8(kaskad::studio::repository_catalog(nullptr)[g_selected_repo].name);

    switch (selection) {
    case 1: {
        if (input.empty() || input.front() == L'-' ||
            input.find(L"..") != std::wstring::npos ||
            input.find(L" ") != std::wstring::npos) {
            set_status(L"Enter a valid branch name (for example feature/k3-parser).");
            return;
        }
        const int answer = MessageBoxW(g_window,
            (L"Create and switch to branch '" + input + L"' in " +
             repository_name + L"?").c_str(),
            L"Create Git branch", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);
        if (answer != IDYES) return;
        commands = {
            {L"git", {L"-C", root.wstring(), L"check-ref-format", L"--branch", input},
             root, 30000u, L"Validate branch name"},
            {L"git", {L"-C", root.wstring(), L"switch", L"-c", input},
             root, 30000u, L"Create and switch branch"}
        };
        break;
    }
    case 2: {
        if (input.empty() || input.front() == L'-' ||
            input.find(L"..") != std::wstring::npos ||
            input.find(L" ") != std::wstring::npos) {
            set_status(L"Enter an existing branch name (for example main or feature/k3-parser).");
            return;
        }
        const int answer = MessageBoxW(g_window,
            (L"Switch " + repository_name + L" to branch '" + input +
             L"'? Git may update tracked files in the working tree.").c_str(),
            L"Switch Git branch", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (answer != IDYES) return;
        commands = {
            {L"git", {L"-C", root.wstring(), L"check-ref-format", L"--branch", input},
             root, 30000u, L"Validate existing branch name"},
            {L"git", {L"-C", root.wstring(), L"switch", input},
             root, 30000u, L"Switch existing branch"}
        };
        break;
    }
    case 3: {
        if (input.empty() || input.size() > 180u) {
            set_status(L"Enter a commit message between 1 and 180 characters.");
            return;
        }
        const int answer = MessageBoxW(g_window,
            (L"Stage ALL modified, deleted and untracked files in " +
             repository_name + L" and create a commit with this message?\r\n\r\n" +
             input).c_str(),
            L"Confirm Git commit", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (answer != IDYES) return;
        commands = {
            {L"git", {L"-C", root.wstring(), L"add", L"-A"},
             root, 60000u, L"Stage all repository changes"},
            {L"git", {L"-C", root.wstring(), L"commit", L"-m", input},
             root, 60000u, L"Create local commit"}
        };
        break;
    }
    case 4: {
        const int answer = MessageBoxW(g_window,
            (L"Fetch and prune remote-tracking references for " +
             repository_name + L"?").c_str(),
            L"Confirm Git fetch", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);
        if (answer != IDYES) return;
        commands = {{
            L"git", {L"-C", root.wstring(), L"fetch", L"--prune"},
            root, 300000u, L"Fetch and prune remote references"
        }};
        break;
    }
    case 5: {
        const int answer = MessageBoxW(g_window,
            (L"Pull the current upstream branch into " + repository_name +
             L" using --ff-only? This may update the working tree.").c_str(),
            L"Confirm fast-forward pull", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (answer != IDYES) return;
        commands = {{
            L"git", {L"-C", root.wstring(), L"pull", L"--ff-only"},
            root, 300000u, L"Fast-forward-only pull"
        }};
        break;
    }
    case 6: {
        const int answer = MessageBoxW(g_window,
            (L"Push the current branch of " + repository_name +
             L" to its configured origin/upstream? No force push will be used.").c_str(),
            L"Confirm Git push", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (answer != IDYES) return;
        commands = {{
            L"git", {L"-C", root.wstring(), L"push", L"-u", L"origin", L"HEAD"},
            root, 300000u, L"Push current branch to origin"
        }};
        break;
    }
    default:
        set_status(L"Unsupported command-deck selection.");
        return;
    }

    launch_process_task(std::move(commands),
        L"Git action · " + repository_name);
}

void run_git_status()
{
    const fs::path root = g_repo_roots[g_selected_repo];
    if (root.empty()) {
        set_status(L"Link the selected repository first.");
        return;
    }
    launch_process_task({
        {L"git", {L"-C", root.wstring(), L"status", L"--short", L"--branch"},
         root, 30000u, L"Git working tree status"},
        {L"git", {L"-C", root.wstring(), L"branch", L"--show-current"},
         root, 30000u, L"Git current branch"},
        {L"git", {L"-C", root.wstring(), L"branch", L"--list", L"--all"},
         root, 30000u, L"Git branch inventory"},
        {L"git", {L"-C", root.wstring(), L"diff", L"--stat"},
         root, 30000u, L"Git unstaged diff summary"},
        {L"git", {L"-C", root.wstring(), L"diff", L"--cached", L"--stat"},
         root, 30000u, L"Git staged diff summary"},
        {L"git", {L"-C", root.wstring(), L"log", L"-5", L"--oneline", L"--decorate"},
         root, 30000u, L"Git recent history"}
    }, L"Git repository inspection · " + widen_utf8(
        kaskad::studio::repository_catalog(nullptr)[g_selected_repo].name), true);
}

void run_reaper_tools()
{
    if (g_repo_roots[1].empty()) {
        set_status(L"Link the Reaper checkout first.");
        return;
    }
    auto commands = reaper_native_commands();
    const auto portfolio = reaper_portfolio_commands();
    commands.insert(commands.end(), portfolio.begin(), portfolio.end());
    if (commands.empty()) {
        set_status(L"Reaper tools are unavailable. Build reaper-c.exe or install the Reaper reference package in this checkout.");
        return;
    }
    if (!g_current_file.empty() && g_current_file.extension() == L".rpr") {
        if (g_editor_modified) {
            set_status(L"Save the active .rpr source before running the Reaper native lexer.");
            return;
        }
        const fs::path binary = find_binary(g_repo_roots[1], L"reaper-c.exe");
        if (!binary.empty()) {
            commands.push_back({binary.wstring(), {L"--tokens", g_current_file.wstring()},
                g_repo_roots[1], 30000u, L"Reaper C17 lexer on selected .rpr source"});
        }
    }
    launch_process_task(std::move(commands),
        L"Reaper native C17 tools (limited subset)", true);
}

void run_pytyliki_profile()
{
    const fs::path k3 = find_binary(g_repo_roots[2], L"pytyliki-k3.exe");
    auto commands = pytyliki_profile_commands();
    if (commands.empty()) {
        set_status(L"Pytyliki workbench CLI not found. Configure and build Pytyliki first.");
        return;
    }
    if (!k3.empty()) {
        commands.push_back({k3.wstring(), {L"--version"},
            g_repo_roots[2], 15000u, L"Pytyliki bounded K3 engine version"});
    }
    launch_process_task(std::move(commands),
        L"Pytyliki native tools · read-only profile", true);
}

void run_k3_operation()
{
    const std::wstring left = get_window_text(g_k3_left);
    const std::wstring right = get_window_text(g_k3_right);
    const LRESULT operation = SendMessageW(g_k3_operation, CB_GETCURSEL, 0, 0);
    const LRESULT engine = SendMessageW(g_k3_engine, CB_GETCURSEL, 0, 0);
    const std::array<std::wstring, 3> operations{{L"add", L"sub", L"mul"}};
    if (left.empty() || right.empty() || operation == CB_ERR ||
        operation < 0 || operation > 2 || engine == CB_ERR ||
        engine < 0 || engine > 1) {
        set_status(L"Enter two canonical K3 words and choose an operation and engine.");
        return;
    }

    if (engine == 0) {
        const fs::path root = g_repo_roots[0];
        if (root.empty()) {
            set_status(L"Link the Kaskad checkout to use its arbitrary-precision reference implementation.");
            return;
        }
        const std::wstring reference_code =
            L"import sys; sys.path.insert(0, 'src'); "
            L"from kaskad_k3 import add, subtract, multiply, parse_k3; "
            L"op,left,right=sys.argv[1:4]; "
            L"fn={'add':add,'sub':subtract,'mul':multiply}[op]; "
            L"result=fn(left,right); print(result); "
            L"print('exact_integer=' + str(parse_k3(result)))";
        launch_process_task({
            {L"python", {L"-c", reference_code,
                         operations[static_cast<std::size_t>(operation)],
                         left, right},
             root, 15000u, L"Kaskad arbitrary-precision K3 reference arithmetic"}
        }, L"Kaskad exact K3 arithmetic", true);
        return;
    }

    const fs::path root = g_repo_roots[2];
    if (root.empty()) {
        set_status(L"Link Pytyliki to use its independent bounded K3 engine.");
        return;
    }
    const fs::path binary = find_binary(root, L"pytyliki-k3.exe");
    if (binary.empty()) {
        set_status(L"pytyliki-k3.exe not found. Configure and build Pytyliki first.");
        return;
    }
    launch_process_task({
        {binary.wstring(), {operations[static_cast<std::size_t>(operation)],
                            left, right},
         root, 15000u, L"Pytyliki signed-int64 K3 arithmetic"}
    }, L"Pytyliki bounded K3 cross-check", true);
}

void update_save_state()
{
    if (g_loading_editor) return;
    if (!g_editor_modified) g_editor_modified = true;
    EnableWindow(g_save_file,
        (!g_task_running && g_file_save_allowed && !g_current_file.empty()) ? TRUE : FALSE);
    set_status(L"Modified source. Press SAVE to write the local file; nothing is saved automatically.");
}

void create_controls(HWND window)
{
    auto child = [window](DWORD ex_style, const wchar_t *class_name,
        const wchar_t *text, DWORD style, int id) {
        return CreateWindowExW(ex_style, class_name, text, style,
            0, 0, 10, 10, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr), nullptr);
    };

    g_repositories = child(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        ID_REPOSITORIES);
    g_files = child(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        ID_FILES);
    g_file_filter = child(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, ID_FILE_FILTER);
    g_file_category = child(0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        ID_FILE_CATEGORY);
    g_editor = child(WS_EX_CLIENTEDGE, L"RICHEDIT50W", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | ES_NOHIDESEL,
        ID_EDITOR);
    if (g_editor == nullptr) {
        g_editor = child(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
            ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | ES_NOHIDESEL,
            ID_EDITOR);
    }
    g_inspector = child(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE |
        ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL, ID_INSPECTOR);
    g_output = child(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE |
        ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL, ID_OUTPUT);
    g_status = child(0, L"STATIC", L"Initializing native Studio...",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, ID_STATUS);
    g_file_path = child(0, L"STATIC", L"No source selected",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, ID_FILE_PATH);
    g_workspace_path = child(0, L"STATIC", L"Workspace not selected",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, ID_WORKSPACE_PATH);
    g_global_search = child(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, ID_GLOBAL_SEARCH);
    g_command_mode = child(0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        ID_COMMAND_MODE);
    g_k3_left = child(WS_EX_CLIENTEDGE, L"EDIT", L"1k1",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, ID_K3_LEFT);
    g_k3_right = child(WS_EX_CLIENTEDGE, L"EDIT", L"1",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, ID_K3_RIGHT);
    g_k3_operation = child(0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, ID_K3_OPERATION);
    g_k3_engine = child(0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, ID_K3_ENGINE);

    const DWORD button_style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW;
    g_choose_workspace = child(0, L"BUTTON", L"WORKSPACE...",
        button_style, ID_CHOOSE_WORKSPACE);
    g_link_repository = child(0, L"BUTTON", L"LINK REPO",
        button_style, ID_LINK_REPOSITORY);
    g_refresh = child(0, L"BUTTON", L"REFRESH",
        button_style, ID_REFRESH);
    g_open_file = child(0, L"BUTTON", L"OPEN FILE",
        button_style, ID_OPEN_FILE);
    g_save_file = child(0, L"BUTTON", L"SAVE",
        button_style, ID_SAVE_FILE);
    g_configure = child(0, L"BUTTON", L"CONFIGURE",
        button_style, ID_CONFIGURE);
    g_build = child(0, L"BUTTON", L"BUILD",
        button_style, ID_BUILD);
    g_test = child(0, L"BUTTON", L"TEST",
        button_style, ID_TEST);
    g_git_status = child(0, L"BUTTON", L"GIT STATUS",
        button_style, ID_GIT_STATUS);
    g_reaper_tools = child(0, L"BUTTON", L"REAPER TOOLS",
        button_style, ID_REAPER_TOOLS);
    g_pytiliki_profile = child(0, L"BUTTON", L"PYTYLIKI PROFILE + SUITE",
        button_style, ID_PYTYLIKI_PROFILE);
    g_reaper_check = child(0, L"BUTTON", L"REAPER CHECK",
        button_style, ID_REAPER_CHECK);
    g_reaper_run = child(0, L"BUTTON", L"REAPER RUN",
        button_style, ID_REAPER_RUN);
    g_search_button = child(0, L"BUTTON", L"RUN ACTION",
        button_style, ID_SEARCH_BUTTON);
    g_k3_run = child(0, L"BUTTON", L"CALCULATE",
        button_style, ID_K3_RUN);
    g_output_clear = child(0, L"BUTTON", L"CLEAR OUTPUT",
        button_style, ID_OUTPUT_CLEAR);

    g_library_label = child(0, L"STATIC", L"REPOSITORIES / SOURCE EXPLORER",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, ID_LIBRARY_LABEL);
    g_workspace_label = child(0, L"STATIC", L"WORKSPACE / LOCAL CHECKOUTS",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, ID_WORKSPACE_LABEL);
    g_inspector_label = child(0, L"STATIC", L"INSPECTOR / REPOSITORY + TOOLCHAIN",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, ID_INSPECTOR_LABEL);
    g_output_label = child(0, L"STATIC", L"COMMAND OUTPUT / BUILD / GIT / TEST / SEARCH",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, ID_OUTPUT_LABEL);

    const std::array<HWND, 26> required{{
        g_repositories, g_files, g_file_filter, g_file_category, g_editor,
        g_inspector, g_output, g_status, g_file_path, g_workspace_path,
        g_global_search, g_command_mode, g_k3_left, g_k3_right, g_k3_operation, g_k3_engine,
        g_choose_workspace, g_link_repository, g_refresh, g_open_file,
        g_save_file, g_configure, g_build, g_test, g_git_status, g_reaper_tools
    }};
    if (std::find(required.begin(), required.end(), nullptr) != required.end() ||
        g_pytiliki_profile == nullptr || g_reaper_check == nullptr ||
        g_reaper_run == nullptr || g_search_button == nullptr ||
        g_k3_run == nullptr || g_output_clear == nullptr ||
        g_library_label == nullptr || g_workspace_label == nullptr ||
        g_inspector_label == nullptr || g_output_label == nullptr) {
        throw std::runtime_error("One or more native controls could not be created.");
    }

    SendMessageW(g_editor, EM_SETLIMITTEXT, static_cast<WPARAM>(kMaxEditorBytes), 0);
    SendMessageW(g_output, EM_SETLIMITTEXT, static_cast<WPARAM>(kMaxProcessOutput), 0);
    SendMessageW(g_inspector, EM_SETLIMITTEXT, 32768, 0);

    for (const auto &category : repo_file_categories()) {
        SendMessageW(g_file_category, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(category.c_str()));
    }
    SendMessageW(g_file_category, CB_SETCURSEL, 0, 0);
    SendMessageW(g_command_mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Search workspace"));
    SendMessageW(g_command_mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"New branch"));
    SendMessageW(g_command_mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Switch branch"));
    SendMessageW(g_command_mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Commit all"));
    SendMessageW(g_command_mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Fetch remotes"));
    SendMessageW(g_command_mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Pull --ff-only"));
    SendMessageW(g_command_mode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Push upstream"));
    SendMessageW(g_command_mode, CB_SETCURSEL, 0, 0);
    SendMessageW(g_k3_operation, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"add"));
    SendMessageW(g_k3_operation, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"sub"));
    SendMessageW(g_k3_operation, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"mul"));
    SendMessageW(g_k3_operation, CB_SETCURSEL, 0, 0);
    SendMessageW(g_k3_engine, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Kaskad exact reference"));
    SendMessageW(g_k3_engine, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Pytyliki bounded int64"));
    SendMessageW(g_k3_engine, CB_SETCURSEL, 0, 0);
    SendMessageW(g_k3_left, EM_SETLIMITTEXT, 256, 0);
    SendMessageW(g_k3_right, EM_SETLIMITTEXT, 256, 0);
    EnableWindow(g_save_file, FALSE);
    SendMessageW(g_repositories, LB_SETITEMHEIGHT, 0, 28);
    SendMessageW(g_files, LB_SETITEMHEIGHT, 0, 24);

    const auto apply_font = [](HWND control, HFONT font) {
        if (control != nullptr) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    };
    for (HWND control : required) apply_font(control, g_ui_font);
    for (HWND control : std::array<HWND, 5>{{
        g_choose_workspace, g_link_repository, g_refresh, g_open_file, g_save_file
    }}) apply_font(control, g_ui_font);
    for (HWND control : std::array<HWND, 15>{{
        g_configure, g_build, g_test, g_git_status, g_reaper_tools,
        g_pytiliki_profile, g_reaper_check, g_reaper_run,
        g_search_button, g_k3_run, g_output_clear, g_status, g_workspace_path,
        g_command_mode, g_k3_engine
    }}) apply_font(control, g_ui_font);
    for (HWND control : std::array<HWND, 4>{{
        g_library_label, g_workspace_label, g_inspector_label, g_output_label
    }}) apply_font(control, g_heading_font);
    apply_font(g_editor, g_mono_font);
    apply_font(g_output, g_mono_font);
    apply_font(g_file_path, g_mono_font);
    apply_font(g_file_filter, g_ui_font);

    if (g_editor != nullptr) {
        SendMessageW(g_editor, EM_SETBKGNDCOLOR, 0, kEditorSurface);
    }
}

void layout_controls(HWND window)
{
    RECT client{};
    GetClientRect(window, &client);
    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    if (width < 900 || height < 620) return;

    const int margin = 14;
    const int top = 78;
    const int bottom = height - 40;
    const int left_width = 272;
    const int inspector_width = 302;
    const int gap = 12;
    const int center_left = margin + left_width + gap;
    const int inspector_left = width - margin - inspector_width;
    const int center_right = inspector_left - gap;
    const int center_width = center_right - center_left;
    const int output_height = 170;
    const int toolbar_height = 34;
    const int content_top = top + 114;
    const int content_bottom = bottom - output_height - 16;
    const int middle_height = content_bottom - content_top;

    MoveWindow(g_workspace_label, margin, 14, 350, 24, TRUE);
    const int workspace_path_x = margin + 350;
    const int workspace_path_width = std::max(100, width - margin - 286 - workspace_path_x - 10);
    MoveWindow(g_workspace_path, workspace_path_x, 14, workspace_path_width, 24, TRUE);
    MoveWindow(g_choose_workspace, width - margin - 286, 10, 116, toolbar_height, TRUE);
    MoveWindow(g_link_repository, width - margin - 164, 10, 88, toolbar_height, TRUE);
    MoveWindow(g_refresh, width - margin - 70, 10, 70, toolbar_height, TRUE);

    int x = margin;
    const int gap_button = 6;
    const std::array<std::pair<HWND, int>, 6> toolbar{{
        {g_configure, 98}, {g_build, 72}, {g_test, 68}, {g_git_status, 94},
        {g_reaper_tools, 112}, {g_pytiliki_profile, 130}
    }};
    for (const auto &item : toolbar) {
        MoveWindow(item.first, x, top, item.second, toolbar_height, TRUE);
        x += item.second + gap_button;
    }
    const int mode_width = 142;
    const int search_width = std::max(90, width - margin - 132 - mode_width - 2 * gap_button - x);
    MoveWindow(g_command_mode, x, top, mode_width, toolbar_height + scale_for_dpi(window, 180), TRUE);
    MoveWindow(g_global_search, x + mode_width + gap_button, top,
               search_width, toolbar_height, TRUE);
    MoveWindow(g_search_button, x + mode_width + gap_button + search_width + gap_button,
               top, 132, toolbar_height, TRUE);

    MoveWindow(g_library_label, margin, top + 44, left_width, 22, TRUE);
    MoveWindow(g_repositories, margin, top + 70, left_width, 166, TRUE);
    MoveWindow(g_file_filter, margin, top + 244, left_width, toolbar_height, TRUE);
    MoveWindow(g_file_category, margin, top + 286, left_width, toolbar_height, TRUE);
    MoveWindow(g_files, margin, top + 326, left_width, content_bottom - (top + 326), TRUE);

    MoveWindow(g_file_path, center_left, top + 44, center_width, 24, TRUE);
    MoveWindow(g_workspace_label, margin, 14, 350, 24, TRUE);
    MoveWindow(g_open_file, center_left, top + 72, 100, toolbar_height, TRUE);
    MoveWindow(g_save_file, center_left + 106, top + 72, 76, toolbar_height, TRUE);
    MoveWindow(g_editor, center_left, content_top, center_width, middle_height, TRUE);

    MoveWindow(g_inspector_label, inspector_left, top + 44, inspector_width, 22, TRUE);
    MoveWindow(g_inspector, inspector_left, content_top, inspector_width, middle_height - 210, TRUE);
    MoveWindow(g_k3_engine, inspector_left, content_bottom - 194, 270, 30, TRUE);
    MoveWindow(g_k3_left, inspector_left, content_bottom - 134, 92, 30, TRUE);
    MoveWindow(g_k3_right, inspector_left + 100, content_bottom - 134, 92, 30, TRUE);
    MoveWindow(g_k3_operation, inspector_left, content_bottom - 96, 112, 32, TRUE);
    MoveWindow(g_k3_run, inspector_left + 122, content_bottom - 96, 112, 32, TRUE);
    MoveWindow(g_reaper_check, inspector_left, content_bottom - 54, 132, 30, TRUE);
    MoveWindow(g_reaper_run, inspector_left + 138, content_bottom - 54, 132, 30, TRUE);

    MoveWindow(g_output_label, margin, content_bottom + 8, width - 2 * margin - 124, 20, TRUE);
    MoveWindow(g_output_clear, width - margin - 118, content_bottom + 2, 118, 28, TRUE);
    MoveWindow(g_output, margin, content_bottom + 30, width - 2 * margin,
               bottom - (content_bottom + 30), TRUE);
    MoveWindow(g_status, margin, height - 32, width - 2 * margin, 24, TRUE);

    g_separator_left = margin + left_width + gap / 2;
    g_separator_right = inspector_left - gap / 2;
    InvalidateRect(window, nullptr, FALSE);
}

void draw_button(const DRAWITEMSTRUCT *item)
{
    if (item == nullptr || item->CtlType != ODT_BUTTON) return;
    const bool disabled = (item->itemState & ODS_DISABLED) != 0u;
    const bool primary = item->CtlID == ID_BUILD || item->CtlID == ID_K3_RUN || item->CtlID == ID_REAPER_RUN;
    HBRUSH brush = CreateSolidBrush(disabled ? kPanel : (primary ? kSelected : kRaised));
    FillRect(item->hDC, &item->rcItem, brush);
    DeleteObject(brush);
    FrameRect(item->hDC, &item->rcItem, g_panel_brush);
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, disabled ? kMuted : (primary ? kJade : kText));
    wchar_t text[128]{};
    GetWindowTextW(item->hwndItem, text, static_cast<int>(std::size(text)));
    RECT rect = item->rcItem;
    DrawTextW(item->hDC, text, -1, &rect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if ((item->itemState & ODS_FOCUS) != 0u) {
        InflateRect(&rect, -4, -4);
        DrawFocusRect(item->hDC, &rect);
    }
}

void choose_repository(std::size_t index)
{
    if (index >= g_repo_roots.size()) return;
    if (g_editor_modified && !confirm_discard_changes()) return;
    clear_active_document(L"");
    g_selected_repo = index;
    refresh_file_list();
    const Repository *repository = kaskad::studio::repository_catalog(nullptr) + index;
    set_status(L"Selected " + widen_utf8(repository->name) +
        L". Native actions run only through the selected repository's declared toolchain.");
}

void finish_task(TaskResult *result)
{
    if (result == nullptr) return;
    g_task_running = false;
    EnableWindow(g_configure, TRUE);
    EnableWindow(g_build, TRUE);
    EnableWindow(g_test, TRUE);
    EnableWindow(g_git_status, TRUE);
    EnableWindow(g_reaper_tools, TRUE);
    EnableWindow(g_pytiliki_profile, TRUE);
    EnableWindow(g_reaper_check, TRUE);
    EnableWindow(g_reaper_run, TRUE);
    EnableWindow(g_search_button, TRUE);
    EnableWindow(g_editor, TRUE);
    EnableWindow(g_open_file, TRUE);
    EnableWindow(g_save_file, g_file_save_allowed ? TRUE : FALSE);
    EnableWindow(g_files, TRUE);
    EnableWindow(g_repositories, TRUE);
    EnableWindow(g_global_search, TRUE);
    EnableWindow(g_command_mode, TRUE);
    EnableWindow(g_choose_workspace, TRUE);
    EnableWindow(g_link_repository, TRUE);
    EnableWindow(g_refresh, TRUE);
    EnableWindow(g_repositories, TRUE);
    EnableWindow(g_files, TRUE);
    EnableWindow(g_file_filter, TRUE);
    EnableWindow(g_file_category, TRUE);
    EnableWindow(g_global_search, TRUE);
    EnableWindow(g_command_mode, TRUE);
    EnableWindow(g_k3_left, TRUE);
    EnableWindow(g_k3_right, TRUE);
    EnableWindow(g_k3_operation, TRUE);
        EnableWindow(g_k3_engine, TRUE);
    EnableWindow(g_k3_run, TRUE);

    append_output(widen_utf8(result->output));
    if (result->kind == TaskKind::search) {
        set_status(result->succeeded
            ? L"Search completed. Results are navigation evidence, not mathematical proof."
            : L"Workspace search failed; inspect command output.");
    } else if (result->timed_out) {
        set_status(result->label + L" timed out.");
    } else {
        set_status(result->label + (result->succeeded
            ? L" completed successfully." : L" failed; inspect command output."));
    }
    delete result;
}

LRESULT CALLBACK window_proc(HWND window, UINT message,
                             WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE:
        g_window = window;
        try {
            create_controls(window);
        } catch (...) {
            return -1;
        }
        discover_workspace();
        refresh_repository_mapping();
        refresh_repository_list();
        refresh_file_list();
        set_status(L"Native Kaskad Studio ready. Link local Reaper and Pytyliki checkouts for tool integration.");
        return 0;

    case WM_SIZE:
        layout_controls(window);
        return 0;

    case WM_GETMINMAXINFO: {
        auto *limits = reinterpret_cast<MINMAXINFO *>(lparam);
        limits->ptMinTrackSize.x = 1080;
        limits->ptMinTrackSize.y = 700;
        return 0;
    }

    case WM_DPICHANGED: {
        const auto *suggested = reinterpret_cast<const RECT *>(lparam);
        if (suggested != nullptr) {
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                suggested->right - suggested->left,
                suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case ID_REPOSITORIES:
            if (HIWORD(wparam) == LBN_SELCHANGE) {
                choose_repository(selected_repository_index());
            }
            return 0;

        case ID_FILES:
            if (HIWORD(wparam) == LBN_DBLCLK) open_selected_source();
            return 0;

        case ID_FILE_FILTER:
            if (HIWORD(wparam) == EN_CHANGE) refresh_file_list();
            return 0;

        case ID_FILE_CATEGORY:
            if (HIWORD(wparam) == CBN_SELCHANGE) refresh_file_list();
            return 0;

        case ID_EDITOR:
            if (HIWORD(wparam) == EN_CHANGE && !g_loading_editor) update_save_state();
            return 0;

        case ID_CHOOSE_WORKSPACE:
            if (HIWORD(wparam) == BN_CLICKED) choose_workspace();
            return 0;

        case ID_LINK_REPOSITORY:
            if (HIWORD(wparam) == BN_CLICKED) link_selected_repository();
            return 0;

        case ID_REFRESH:
            if (HIWORD(wparam) == BN_CLICKED) refresh_studio();
            return 0;

        case ID_OPEN_FILE:
            if (HIWORD(wparam) == BN_CLICKED) open_file_dialog();
            return 0;

        case ID_SAVE_FILE:
            if (HIWORD(wparam) == BN_CLICKED) save_current_source();
            return 0;

        case ID_CONFIGURE:
            if (HIWORD(wparam) == BN_CLICKED) {
                const auto commands = configure_commands(g_selected_repo);
                if (commands.empty()) set_status(L"Link the selected repository first.");
                else launch_process_task(commands, L"Configure · " +
                    widen_utf8(kaskad::studio::repository_catalog(nullptr)[g_selected_repo].name));
            }
            return 0;

        case ID_BUILD:
            if (HIWORD(wparam) == BN_CLICKED) {
                const auto commands = build_commands(g_selected_repo);
                if (commands.empty()) set_status(L"Link the selected repository first.");
                else launch_process_task(commands, L"Build · " +
                    widen_utf8(kaskad::studio::repository_catalog(nullptr)[g_selected_repo].name));
            }
            return 0;

        case ID_TEST:
            if (HIWORD(wparam) == BN_CLICKED) {
                const auto commands = test_commands(g_selected_repo);
                if (commands.empty()) set_status(L"Link the selected repository first.");
                else launch_process_task(commands, L"Tests · " +
                    widen_utf8(kaskad::studio::repository_catalog(nullptr)[g_selected_repo].name));
            }
            return 0;

        case ID_GIT_STATUS:
            if (HIWORD(wparam) == BN_CLICKED) run_git_status();
            return 0;

        case ID_REAPER_TOOLS:
            if (HIWORD(wparam) == BN_CLICKED) run_reaper_tools();
            return 0;

        case ID_REAPER_CHECK:
            if (HIWORD(wparam) == BN_CLICKED) {
                if (g_editor_modified) {
                    set_status(L"Save the .rpr source before static analysis.");
                } else {
                    const auto commands = reaper_reference_check_commands();
                    if (commands.empty()) {
                        set_status(L"Select a saved .rpr file inside the linked Reaper checkout.");
                    } else {
                        launch_process_task(commands, L"Reaper full reference static check");
                    }
                }
            }
            return 0;

        case ID_REAPER_RUN:
            if (HIWORD(wparam) == BN_CLICKED) {
                if (g_editor_modified) {
                    set_status(L"Save the .rpr source before execution.");
                } else {
                    const auto commands = reaper_reference_run_commands();
                    if (commands.empty()) {
                        set_status(L"Select a saved .rpr file inside the linked Reaper checkout.");
                    } else {
                        const int answer = MessageBoxW(window,
                            L"This runs the selected .rpr source in Reaper's reference runtime. "
                            L"The source may perform file or other allowed runtime effects. "
                            L"Execution is bounded by step, item, text, heap and open-resource limits.\r\n\r\nRun it now?",
                            L"Confirm Reaper source execution",
                            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
                        if (answer == IDYES) {
                            launch_process_task(commands, L"Reaper bounded reference execution");
                        }
                    }
                }
            }
            return 0;

        case ID_PYTYLIKI_PROFILE:
            if (HIWORD(wparam) == BN_CLICKED) run_pytyliki_profile();
            return 0;

        case ID_SEARCH_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) run_command_deck();
            return 0;

        case ID_WORKSPACE_SEARCH_SHORTCUT:
            SendMessageW(g_command_mode, CB_SETCURSEL, 0, 0);
            launch_search_task();
            return 0;

        case ID_K3_RUN:
            if (HIWORD(wparam) == BN_CLICKED) run_k3_operation();
            return 0;

        case ID_OUTPUT_CLEAR:
            if (HIWORD(wparam) == BN_CLICKED) set_output(L"");
            return 0;
        }
        break;

    case WM_STUDIO_TASK_DONE:
        finish_task(reinterpret_cast<TaskResult *>(lparam));
        return 0;

    case WM_DRAWITEM: {
        const auto *item = reinterpret_cast<const DRAWITEMSTRUCT *>(lparam);
        if (item != nullptr && item->CtlType == ODT_BUTTON) {
            draw_button(item);
            return TRUE;
        }
        break;
    }

    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wparam);
        HWND control = reinterpret_cast<HWND>(lparam);
        SetTextColor(dc, kText);
        if (control == g_editor || control == g_output) {
            SetBkColor(dc, kEditorSurface);
            return reinterpret_cast<LRESULT>(g_editor_brush);
        }
        if (control == g_file_filter || control == g_global_search ||
            control == g_k3_left || control == g_k3_right) {
            SetBkColor(dc, kInputSurface);
            return reinterpret_cast<LRESULT>(g_input_brush);
        }
        SetBkColor(dc, kPanel);
        return reinterpret_cast<LRESULT>(g_panel_brush);
    }

    case WM_CTLCOLORSTATIC: {
        HDC dc = reinterpret_cast<HDC>(wparam);
        HWND control = reinterpret_cast<HWND>(lparam);
        SetBkMode(dc, OPAQUE);
        if (control == g_status || control == g_file_path || control == g_workspace_path) {
            SetTextColor(dc, kMuted);
            SetBkColor(dc, kPage);
            return reinterpret_cast<LRESULT>(g_page_brush);
        }
        if (control == g_library_label || control == g_workspace_label ||
            control == g_inspector_label || control == g_output_label) {
            SetTextColor(dc, kJade);
            SetBkColor(dc, kPage);
            return reinterpret_cast<LRESULT>(g_page_brush);
        }
        SetTextColor(dc, kText);
        SetBkColor(dc, kPanel);
        return reinterpret_cast<LRESULT>(g_panel_brush);
    }

    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);
        RECT client{};
        RECT header{};
        RECT separator{};
        GetClientRect(window, &client);
        FillRect(dc, &client, g_page_brush);
        header = client;
        header.bottom = 58;
        FillRect(dc, &header, g_header_brush);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, kGold);
        HFONT previous = static_cast<HFONT>(SelectObject(dc, g_heading_font));
        TextOutW(dc, 18, 16, L"KASKAD", 6);
        SelectObject(dc, g_ui_font);
        SetTextColor(dc, kMuted);
        static constexpr wchar_t subtitle[] =
            L"STUDIO  /  NATIVE C++17  /  RESEARCH + REPOSITORY WORKSPACE";
        TextOutW(dc, 124, 20, subtitle,
            static_cast<int>(std::size(subtitle) - 1u));
        MoveToEx(dc, 14, 57, nullptr);
        LineTo(dc, client.right - 14, 57);
        if (g_separator_left > 0) {
            separator = {g_separator_left, 122, g_separator_left + 1,
                         client.bottom - 214};
            FillRect(dc, &separator, g_panel_brush);
        }
        if (g_separator_right > 0) {
            separator = {g_separator_right, 122, g_separator_right + 1,
                         client.bottom - 214};
            FillRect(dc, &separator, g_panel_brush);
        }
        SelectObject(dc, previous);
        EndPaint(window, &paint);
        return 0;
    }

    case WM_CLOSE:
        if (g_task_running) {
            MessageBoxW(window,
                L"A repository command or workspace search is still running. Wait for its result before closing Studio.",
                L"Kaskad Studio", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        DestroyWindow(window);
        return 0;

    case WM_DESTROY:
        g_shutting_down.store(true);
        if (g_com_initialized) {
            CoUninitialize();
            g_com_initialized = false;
        }
        if (g_accelerators != nullptr) {
            DestroyAcceleratorTable(g_accelerators);
            g_accelerators = nullptr;
        }
        if (g_rich_edit_module != nullptr) {
            FreeLibrary(g_rich_edit_module);
            g_rich_edit_module = nullptr;
        }
        for (HBRUSH brush : std::array<HBRUSH, 6>{{
            g_page_brush, g_header_brush, g_panel_brush, g_editor_brush,
            g_input_brush, g_selected_brush
        }}) {
            if (brush != nullptr) DeleteObject(brush);
        }
        for (HFONT font : std::array<HFONT, 3>{{
            g_ui_font, g_heading_font, g_mono_font
        }}) {
            if (font != nullptr) DeleteObject(font);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

void set_process_dpi_awareness()
{
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    using SetDpiContext = BOOL (WINAPI *)(HANDLE);
    auto set_context = user32 != nullptr
        ? reinterpret_cast<SetDpiContext>(
            GetProcAddress(user32, "SetProcessDpiAwarenessContext"))
        : nullptr;
    if (set_context == nullptr ||
        !set_context(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)))) {
        (void)SetProcessDPIAware();
    }
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command)
{
    const HRESULT com_status = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    g_com_initialized = SUCCEEDED(com_status);
    set_process_dpi_awareness();
    if (!kaskad::studio::repository_catalog_valid()) {
        MessageBoxW(nullptr, L"The Kaskad Studio repository catalog is invalid.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    g_page_brush = CreateSolidBrush(kPage);
    g_header_brush = CreateSolidBrush(kHeader);
    g_panel_brush = CreateSolidBrush(kPanel);
    g_editor_brush = CreateSolidBrush(kEditorSurface);
    g_input_brush = CreateSolidBrush(kInputSurface);
    g_selected_brush = CreateSolidBrush(kSelected);

    g_ui_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_heading_font = CreateFontW(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_mono_font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    g_rich_edit_module = LoadLibraryW(L"Msftedit.dll");

    if (g_page_brush == nullptr || g_header_brush == nullptr ||
        g_panel_brush == nullptr || g_editor_brush == nullptr ||
        g_input_brush == nullptr || g_selected_brush == nullptr ||
        g_ui_font == nullptr || g_heading_font == nullptr || g_mono_font == nullptr) {
        MessageBoxW(nullptr, L"Native UI resources could not be initialized.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    WNDCLASSW window_class{};
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hbrBackground = g_page_brush;
    window_class.lpszClassName = kWindowClass;
    if (RegisterClassW(&window_class) == 0u) {
        MessageBoxW(nullptr, L"Could not register the Studio window class.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    g_window = CreateWindowExW(0u, kWindowClass,
        L"Kaskad Studio | Native Research & Repository Workbench",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1580, 1060,
        nullptr, nullptr, instance, nullptr);
    if (g_window == nullptr) {
        MessageBoxW(nullptr, L"Could not create the Studio window.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    const std::array<ACCEL, 5> shortcuts{{
        {FVIRTKEY | FCONTROL, 'O', ID_OPEN_FILE},
        {FVIRTKEY | FCONTROL, 'S', ID_SAVE_FILE},
        {FVIRTKEY | FCONTROL | FSHIFT, 'F', ID_WORKSPACE_SEARCH_SHORTCUT},
        {FVIRTKEY, VK_F7, ID_BUILD},
        {FVIRTKEY | FCONTROL, VK_F7, ID_TEST}
    }};
    g_accelerators = CreateAcceleratorTableW(
        const_cast<LPACCEL>(shortcuts.data()), static_cast<int>(shortcuts.size()));

    ShowWindow(g_window, show_command);
    UpdateWindow(g_window);

    MSG message{};
    int result = 0;
    while ((result = static_cast<int>(GetMessageW(&message, nullptr, 0u, 0u))) > 0) {
        if (g_accelerators == nullptr ||
            !TranslateAcceleratorW(g_window, g_accelerators, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }

    if (g_accelerators != nullptr) DestroyAcceleratorTable(g_accelerators);
    return result == -1 ? 2 : static_cast<int>(message.wParam);
}
