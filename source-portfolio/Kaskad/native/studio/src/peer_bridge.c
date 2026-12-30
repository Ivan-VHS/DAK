#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>

#include "kaskad/peer_bridge.h"
#include "kaskad/studio_catalog.h"

#include <stdio.h>
#include <string.h>

static void set_error(wchar_t *destination, size_t capacity,
                      const wchar_t *message)
{
    if (destination != NULL && capacity != 0u) {
        (void)wcsncpy(destination, message != NULL ? message : L"",
                      capacity - 1u);
        destination[capacity - 1u] = L'\0';
    }
}

static void set_win32_error(wchar_t *destination, size_t capacity,
                            const wchar_t *operation, DWORD error_code)
{
    wchar_t detail[256];
    DWORD written = FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, error_code, 0u, detail,
        (DWORD)(sizeof(detail) / sizeof(detail[0])), NULL);
    if (written == 0u) {
        (void)swprintf(detail, sizeof(detail) / sizeof(detail[0]),
                       L"Windows error %lu", (unsigned long)error_code);
    }
    if (destination != NULL && capacity != 0u) {
        (void)swprintf(destination, capacity, L"%ls: %ls", operation, detail);
        destination[capacity - 1u] = L'\0';
    }
}

static int append_char(wchar_t *buffer, size_t capacity,
                       size_t *used, wchar_t value)
{
    if (buffer == NULL || used == NULL || *used + 1u >= capacity) return 0;
    buffer[(*used)++] = value;
    buffer[*used] = L'\0';
    return 1;
}

static int append_repeat(wchar_t *buffer, size_t capacity,
                         size_t *used, wchar_t value, size_t count)
{
    while (count != 0u) {
        if (!append_char(buffer, capacity, used, value)) return 0;
        --count;
    }
    return 1;
}

/* Windows CRT quoting rules; command text is never passed through a shell. */
static int append_quoted_argument(wchar_t *buffer, size_t capacity,
                                  size_t *used, const wchar_t *argument)
{
    size_t slashes = 0u;
    const wchar_t *cursor;

    if (argument == NULL) argument = L"";
    if (!append_char(buffer, capacity, used, L'"')) return 0;
    for (cursor = argument; *cursor != L'\0'; ++cursor) {
        if (*cursor == L'\\') {
            ++slashes;
            continue;
        }
        if (*cursor == L'"') {
            if (!append_repeat(buffer, capacity, used, L'\\',
                               slashes * 2u + 1u) ||
                !append_char(buffer, capacity, used, L'"')) {
                return 0;
            }
            slashes = 0u;
            continue;
        }
        if (!append_repeat(buffer, capacity, used, L'\\', slashes) ||
            !append_char(buffer, capacity, used, *cursor)) {
            return 0;
        }
        slashes = 0u;
    }
    if (!append_repeat(buffer, capacity, used, L'\\', slashes * 2u)) return 0;
    return append_char(buffer, capacity, used, L'"');
}

static int build_command_line(const wchar_t *executable,
                              const wchar_t *const arguments[8],
                              size_t argument_count,
                              wchar_t *command_line,
                              size_t command_capacity)
{
    size_t used = 0u;
    size_t index;
    command_line[0] = L'\0';
    if (!append_quoted_argument(command_line, command_capacity, &used,
                                executable)) {
        return 0;
    }
    for (index = 0u; index < argument_count; ++index) {
        if (!append_char(command_line, command_capacity, &used, L' ') ||
            !append_quoted_argument(command_line, command_capacity, &used,
                                    arguments[index])) {
            return 0;
        }
    }
    return 1;
}

int ks_peer_path_is_executable(const wchar_t *path)
{
    DWORD attributes;
    size_t length;
    if (path == NULL) return 0;
    length = wcslen(path);
    if (length == 0u || length >= KS_PEER_EXECUTABLE_CAP) return 0;
    attributes = GetFileAttributesW(path);
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0u &&
           (attributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0u;
}

static int make_settings_path(wchar_t *path, size_t capacity)
{
    wchar_t appdata[KS_PEER_EXECUTABLE_CAP];
    wchar_t vendor_dir[KS_PEER_EXECUTABLE_CAP * 2u];
    int written;

    if (SHGetFolderPathW(NULL, CSIDL_APPDATA | CSIDL_FLAG_CREATE,
                         NULL, SHGFP_TYPE_CURRENT, appdata) != S_OK) {
        return 0;
    }
    written = swprintf(vendor_dir,
                       sizeof(vendor_dir) / sizeof(vendor_dir[0]),
                       L"%ls\\Ivan-VHS", appdata);
    if (written <= 0 ||
        (size_t)written >= sizeof(vendor_dir) / sizeof(vendor_dir[0])) {
        return 0;
    }
    if (!CreateDirectoryW(vendor_dir, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) {
        return 0;
    }

    written = swprintf(path, capacity, L"%ls\\KaskadStudio", vendor_dir);
    if (written <= 0 || (size_t)written >= capacity) return 0;
    if (!CreateDirectoryW(path, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) {
        return 0;
    }
    written = swprintf(path, capacity,
                       L"%ls\\KaskadStudio\\peers.ini", vendor_dir);
    return written > 0 && (size_t)written < capacity;
}

int ks_peer_settings_load(ks_peer_settings *settings)
{
    if (settings == NULL) return 0;
    ZeroMemory(settings, sizeof(*settings));
    if (!make_settings_path(settings->settings_path,
            sizeof(settings->settings_path) / sizeof(settings->settings_path[0]))) {
        settings->settings_path[0] = L'\0';
        return 0;
    }
    (void)GetPrivateProfileStringW(L"Peers", L"ReaperCli", L"",
        settings->reaper_cli,
        (DWORD)(sizeof(settings->reaper_cli) / sizeof(settings->reaper_cli[0])),
        settings->settings_path);
    (void)GetPrivateProfileStringW(L"Peers", L"PytylikiWorkbenchCli", L"",
        settings->pytyliki_workbench_cli,
        (DWORD)(sizeof(settings->pytyliki_workbench_cli) /
                sizeof(settings->pytyliki_workbench_cli[0])),
        settings->settings_path);
    (void)GetPrivateProfileStringW(L"Peers", L"PytylikiK3Cli", L"",
        settings->pytyliki_k3_cli,
        (DWORD)(sizeof(settings->pytyliki_k3_cli) /
                sizeof(settings->pytyliki_k3_cli[0])),
        settings->settings_path);
    (void)GetPrivateProfileStringW(L"Peers", L"GitCli", L"",
        settings->git_cli,
        (DWORD)(sizeof(settings->git_cli) / sizeof(settings->git_cli[0])),
        settings->settings_path);
    (void)GetPrivateProfileStringW(L"Peers", L"CMakeCli", L"",
        settings->cmake_cli,
        (DWORD)(sizeof(settings->cmake_cli) / sizeof(settings->cmake_cli[0])),
        settings->settings_path);
    (void)GetPrivateProfileStringW(L"Peers", L"CTestCli", L"",
        settings->ctest_cli,
        (DWORD)(sizeof(settings->ctest_cli) / sizeof(settings->ctest_cli[0])),
        settings->settings_path);
    return 1;
}

int ks_peer_settings_save(const ks_peer_settings *settings)
{
    if (settings == NULL || settings->settings_path[0] == L'\0') return 0;
    if (!WritePrivateProfileStringW(L"Peers", L"ReaperCli",
            settings->reaper_cli, settings->settings_path)) return 0;
    if (!WritePrivateProfileStringW(L"Peers", L"PytylikiWorkbenchCli",
            settings->pytyliki_workbench_cli, settings->settings_path)) return 0;
    if (!WritePrivateProfileStringW(L"Peers", L"PytylikiK3Cli",
            settings->pytyliki_k3_cli, settings->settings_path)) return 0;
    if (!WritePrivateProfileStringW(L"Peers", L"GitCli",
            settings->git_cli, settings->settings_path)) return 0;
    if (!WritePrivateProfileStringW(L"Peers", L"CMakeCli",
            settings->cmake_cli, settings->settings_path)) return 0;
    if (!WritePrivateProfileStringW(L"Peers", L"CTestCli",
            settings->ctest_cli, settings->settings_path)) return 0;
    return 1;
}

static int git_relative_path_valid(const wchar_t *path)
{
    const wchar_t *cursor;
    size_t length;
    if (path == NULL) return 0;
    length = wcslen(path);
    if (length == 0u || length >= KS_GIT_ARGUMENT_CAP ||
        path[0] == L'-' || path[0] == L'/' || path[0] == L'\\' ||
        (length >= 2u && path[1] == L':')) return 0;
    cursor = path;
    while (*cursor != L'\0') {
        const wchar_t *segment = cursor;
        while (*cursor != L'\0' && *cursor != L'/' && *cursor != L'\\') {
            if (*cursor < 32 || *cursor == L':') return 0;
            ++cursor;
        }
        if ((size_t)(cursor - segment) == 2u &&
            segment[0] == L'.' && segment[1] == L'.') return 0;
        if (*cursor != L'\0') ++cursor;
    }
    return 1;
}

static int git_branch_name_valid(const wchar_t *name)
{
    const wchar_t *cursor;
    size_t length;
    if (name == NULL) return 0;
    length = wcslen(name);
    if (length == 0u || length > 120u ||
        name[0] == L'-' || name[0] == L'.' || name[0] == L'/' ||
        name[length - 1u] == L'.' || name[length - 1u] == L'/') return 0;
    if (wcsstr(name, L"..") != NULL || wcsstr(name, L"//") != NULL ||
        wcsstr(name, L"@{") != NULL) return 0;
    for (cursor = name; *cursor != L'\0'; ++cursor) {
        const wchar_t ch = *cursor;
        if (!((ch >= L'a' && ch <= L'z') ||
              (ch >= L'A' && ch <= L'Z') ||
              (ch >= L'0' && ch <= L'9') ||
              ch == L'_' || ch == L'-' || ch == L'.' || ch == L'/')) return 0;
    }
    {
        const wchar_t *segment = name;
        for (cursor = name; ; ++cursor) {
            if (*cursor == L'/' || *cursor == L'\0') {
                const size_t segment_length = (size_t)(cursor - segment);
                if (segment_length == 0u || segment[0] == L'.' ||
                    (segment_length >= 5u &&
                     _wcsnicmp(cursor - 5, L".lock", 5) == 0)) return 0;
                if (*cursor == L'\0') break;
                segment = cursor + 1;
            }
        }
    }
    return 1;
}

static int git_commit_message_valid(const wchar_t *message)
{
    const wchar_t *cursor;
    size_t length;
    if (message == NULL) return 0;
    length = wcslen(message);
    if (length == 0u || length > 240u) return 0;
    for (cursor = message; *cursor != L'\0'; ++cursor) {
        if (*cursor == L'\r' || *cursor == L'\n' || *cursor < 32) return 0;
    }
    return 1;
}

static int select_command(const ks_peer_settings *settings,
                          ks_peer_operation operation,
                          const wchar_t *argument_one,
                          const wchar_t *argument_two,
                          const wchar_t **executable,
                          const wchar_t *arguments[8],
                          wchar_t generated_arguments[2][KS_PEER_EXECUTABLE_CAP * 3u],
                          size_t *argument_count,
                          DWORD *timeout_ms)
{
    size_t count = 0u;
    int git_operation = operation >= KS_PEER_GIT_STATUS &&
                        operation <= KS_PEER_GIT_PUSH;

    if (settings == NULL || executable == NULL || arguments == NULL ||
        argument_count == NULL || timeout_ms == NULL) return 0;
    *executable = NULL;
    *argument_count = 0u;
    *timeout_ms = 10000u;

    if (operation == KS_PEER_CMAKE_CONFIGURE_NATIVE ||
        operation == KS_PEER_CMAKE_BUILD_STUDIO ||
        operation == KS_PEER_CMAKE_BUILD_ALL_NATIVE ||
        operation == KS_PEER_CTEST_STUDIO ||
        operation == KS_PEER_CTEST_ALL_NATIVE) {
        wchar_t *build_directory;
        wchar_t *studio_test_directory;
        int build_written;
        if (generated_arguments == NULL) return 0;
        build_directory = generated_arguments[0];
        studio_test_directory = generated_arguments[1];
        build_directory[0] = L'\\0';
        studio_test_directory[0] = L'\\0';
        if (settings->repository_root[0] == L'\0') return 0;
        build_written = swprintf(build_directory,
            (KS_PEER_EXECUTABLE_CAP * 3u),
            L"%ls\\build\\native", settings->repository_root);
        if (build_written <= 0 ||
            (size_t)build_written >= (KS_PEER_EXECUTABLE_CAP * 3u)) {
            return 0;
        }
        if (operation == KS_PEER_CMAKE_CONFIGURE_NATIVE) {
            *executable = settings->cmake_cli;
            arguments[count++] = L"-S";
            arguments[count++] = settings->repository_root;
            arguments[count++] = L"-B";
            arguments[count++] = build_directory;
            arguments[count++] = L"-A";
            arguments[count++] = L"x64";
            *timeout_ms = 60000u;
        } else if (operation == KS_PEER_CMAKE_BUILD_STUDIO ||
                   operation == KS_PEER_CMAKE_BUILD_ALL_NATIVE) {
            *executable = settings->cmake_cli;
            arguments[count++] = L"--build";
            arguments[count++] = build_directory;
            arguments[count++] = L"--config";
            arguments[count++] = L"Release";
            if (operation == KS_PEER_CMAKE_BUILD_STUDIO) {
                arguments[count++] = L"--target";
                arguments[count++] = L"kaskad_studio";
            }
            arguments[count++] = L"--parallel";
            arguments[count++] = L"2";
            *timeout_ms = 240000u;
        } else {
            const int test_written = swprintf(studio_test_directory,
                (KS_PEER_EXECUTABLE_CAP * 3u),
                L"%ls\\native\\studio", build_directory);
            if (test_written <= 0 ||
                (size_t)test_written >= (KS_PEER_EXECUTABLE_CAP * 3u)) {
                return 0;
            }
            *executable = settings->ctest_cli;
            arguments[count++] = L"--test-dir";
            arguments[count++] = operation == KS_PEER_CTEST_ALL_NATIVE
                ? build_directory : studio_test_directory;
            arguments[count++] = L"-C";
            arguments[count++] = L"Release";
            arguments[count++] = L"--output-on-failure";
            *timeout_ms = 120000u;
        }
        *argument_count = count;
        (void)argument_one;
        (void)argument_two;
        return 1;
    }

    if (git_operation) {
        if (settings->repository_root[0] == L'\0') return 0;
        *executable = settings->git_cli;
        arguments[count++] = L"--no-pager";
        arguments[count++] = L"-C";
        arguments[count++] = settings->repository_root;
        switch (operation) {
        case KS_PEER_GIT_STATUS:
            arguments[count++] = L"status";
            arguments[count++] = L"--short";
            arguments[count++] = L"--branch";
            *timeout_ms = 20000u;
            break;
        case KS_PEER_GIT_DIFF:
            arguments[count++] = L"diff";
            arguments[count++] = L"--no-ext-diff";
            arguments[count++] = L"--no-color";
            *timeout_ms = 30000u;
            break;
        case KS_PEER_GIT_STAGED_DIFF:
            arguments[count++] = L"diff";
            arguments[count++] = L"--cached";
            arguments[count++] = L"--no-ext-diff";
            arguments[count++] = L"--no-color";
            *timeout_ms = 30000u;
            break;
        case KS_PEER_GIT_LOG:
            arguments[count++] = L"log";
            arguments[count++] = L"-20";
            arguments[count++] = L"--oneline";
            arguments[count++] = L"--decorate";
            *timeout_ms = 20000u;
            break;
        case KS_PEER_GIT_BRANCHES:
            arguments[count++] = L"branch";
            arguments[count++] = L"--all";
            arguments[count++] = L"--verbose";
            *timeout_ms = 20000u;
            break;
        case KS_PEER_GIT_STAGE:
        case KS_PEER_GIT_UNSTAGE:
            if (!git_relative_path_valid(argument_one)) return 0;
            if (operation == KS_PEER_GIT_STAGE) {
                arguments[count++] = L"add";
            } else {
                arguments[count++] = L"restore";
                arguments[count++] = L"--staged";
            }
            arguments[count++] = L"--";
            arguments[count++] = argument_one;
            *timeout_ms = 30000u;
            break;
        case KS_PEER_GIT_COMMIT:
            if (!git_commit_message_valid(argument_one)) return 0;
            arguments[count++] = L"commit";
            arguments[count++] = L"-m";
            arguments[count++] = argument_one;
            *timeout_ms = 60000u;
            break;
        case KS_PEER_GIT_BRANCH_CREATE:
        case KS_PEER_GIT_BRANCH_SWITCH:
            if (!git_branch_name_valid(argument_one)) return 0;
            arguments[count++] = L"switch";
            if (operation == KS_PEER_GIT_BRANCH_CREATE) {
                arguments[count++] = L"-c";
            }
            arguments[count++] = argument_one;
            *timeout_ms = 30000u;
            break;
        case KS_PEER_GIT_FETCH:
            arguments[count++] = L"fetch";
            arguments[count++] = L"--prune";
            *timeout_ms = 120000u;
            break;
        case KS_PEER_GIT_PULL:
            arguments[count++] = L"pull";
            arguments[count++] = L"--ff-only";
            *timeout_ms = 120000u;
            break;
        case KS_PEER_GIT_PUSH:
            arguments[count++] = L"push";
            *timeout_ms = 120000u;
            break;
        default:
            return 0;
        }
        *argument_count = count;
        (void)argument_two;
        return 1;
    }

    switch (operation) {
    case KS_PEER_REAPER_VERSION:
        *executable = settings->reaper_cli;
        arguments[count++] = L"--version";
        break;
    case KS_PEER_REAPER_CAPABILITIES:
        *executable = settings->reaper_cli;
        arguments[count++] = L"--capabilities";
        *timeout_ms = 20000u;
        break;
    case KS_PEER_REAPER_TOKENS:
    case KS_PEER_REAPER_EVAL_I64:
        if (argument_one == NULL || argument_one[0] == L'\0') return 0;
        *executable = settings->reaper_cli;
        arguments[count++] = operation == KS_PEER_REAPER_TOKENS
            ? L"--tokens" : L"--eval-i64";
        arguments[count++] = argument_one;
        *timeout_ms = 30000u;
        break;
    case KS_PEER_PYTYLIKI_PROFILE:
        *executable = settings->pytyliki_workbench_cli;
        arguments[count++] = L"--profile";
        arguments[count++] = L"--json";
        *timeout_ms = 20000u;
        break;
    case KS_PEER_PYTYLIKI_SUITE:
        *executable = settings->pytyliki_workbench_cli;
        arguments[count++] = L"--suite";
        arguments[count++] = L"--repeat";
        arguments[count++] = L"3";
        arguments[count++] = L"--json";
        *timeout_ms = 60000u;
        break;
    case KS_PEER_K3_PARSE:
    case KS_PEER_K3_FORMAT:
        if (argument_one == NULL || argument_one[0] == L'\0') return 0;
        *executable = settings->pytyliki_k3_cli;
        arguments[count++] = operation == KS_PEER_K3_PARSE
            ? L"parse" : L"format";
        arguments[count++] = argument_one;
        break;
    case KS_PEER_K3_ADD:
    case KS_PEER_K3_SUBTRACT:
    case KS_PEER_K3_MULTIPLY:
        if (argument_one == NULL || argument_two == NULL ||
            argument_one[0] == L'\0' || argument_two[0] == L'\0') return 0;
        *executable = settings->pytyliki_k3_cli;
        if (operation == KS_PEER_K3_ADD) arguments[count++] = L"add";
        else if (operation == KS_PEER_K3_SUBTRACT) arguments[count++] = L"sub";
        else arguments[count++] = L"mul";
        arguments[count++] = argument_one;
        arguments[count++] = argument_two;
        break;
    default:
        return 0;
    }
    *argument_count = count;
    return 1;
}

int ks_peer_execute(const ks_peer_settings *settings,
                    ks_peer_operation operation,
                    const wchar_t *argument_one,
                    const wchar_t *argument_two,
                    char *output,
                    size_t output_capacity,
                    int *exit_code,
                    wchar_t *error_text,
                    size_t error_capacity)
{
    const wchar_t *executable = NULL;
    const wchar_t *arguments[8] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    wchar_t generated_arguments[2][KS_PEER_EXECUTABLE_CAP * 3u];
    size_t argument_count = 0u;
    DWORD timeout_ms = 0u;
    wchar_t command_line[8192];
    wchar_t temp_directory[KS_PEER_EXECUTABLE_CAP];
    wchar_t temp_path[KS_PEER_EXECUTABLE_CAP];
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    SECURITY_ATTRIBUTES security;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION job_limits;
    HANDLE job_handle = NULL;
    HANDLE output_file = INVALID_HANDLE_VALUE;
    HANDLE input_file = INVALID_HANDLE_VALUE;
    DWORD wait_result;
    DWORD process_code = 0u;
    int success = 0;

    if (output != NULL && output_capacity != 0u) output[0] = '\0';
    if (exit_code != NULL) *exit_code = -1;
    if (error_text != NULL && error_capacity != 0u) error_text[0] = L'\0';

    if (output == NULL || output_capacity < 2u || exit_code == NULL ||
        !select_command(settings, operation, argument_one, argument_two,
                        &executable, arguments, generated_arguments,
                        &argument_count, &timeout_ms)) {
        set_error(error_text, error_capacity,
                  L"Peer action is invalid or lacks the required arguments.");
        return 0;
    }
    if (!ks_peer_path_is_executable(executable)) {
        set_error(error_text, error_capacity,
                  L"Peer executable is not configured or is no longer available.");
        return 0;
    }
    if (!build_command_line(executable, arguments, argument_count,
                            command_line,
                            sizeof(command_line) / sizeof(command_line[0]))) {
        set_error(error_text, error_capacity,
                  L"Peer command line exceeds its fixed capacity.");
        return 0;
    }

    if (GetTempPathW((DWORD)(sizeof(temp_directory) / sizeof(temp_directory[0])),
                     temp_directory) == 0u ||
        GetTempFileNameW(temp_directory, L"KST", 0u, temp_path) == 0u) {
        set_win32_error(error_text, error_capacity, L"Create peer output file",
                        GetLastError());
        return 0;
    }

    ZeroMemory(&security, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;
    output_file = CreateFileW(temp_path, GENERIC_WRITE | GENERIC_READ,
        FILE_SHARE_READ, &security, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (output_file == INVALID_HANDLE_VALUE) {
        set_win32_error(error_text, error_capacity, L"Open peer output file",
                        GetLastError());
        (void)DeleteFileW(temp_path);
        return 0;
    }
    input_file = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ,
        &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (input_file == INVALID_HANDLE_VALUE) {
        set_win32_error(error_text, error_capacity, L"Open null input",
                        GetLastError());
        CloseHandle(output_file);
        (void)DeleteFileW(temp_path);
        return 0;
    }

    ZeroMemory(&startup, sizeof(startup));
    ZeroMemory(&process, sizeof(process));
    ZeroMemory(&job_limits, sizeof(job_limits));
    job_limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    job_handle = CreateJobObjectW(NULL, NULL);
    if (job_handle == NULL ||
        !SetInformationJobObject(job_handle, JobObjectExtendedLimitInformation,
            &job_limits, sizeof(job_limits))) {
        set_win32_error(error_text, error_capacity, L"Create peer process job",
                        GetLastError());
        if (job_handle != NULL) CloseHandle(job_handle);
        CloseHandle(input_file);
        CloseHandle(output_file);
        (void)DeleteFileW(temp_path);
        return 0;
    }

    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = input_file;
    startup.hStdOutput = output_file;
    startup.hStdError = output_file;

    if (!CreateProcessW(executable, command_line, NULL, NULL, TRUE,
                        CREATE_NO_WINDOW | CREATE_SUSPENDED,
                        NULL, settings->repository_root[0] != L'\\0'
                            ? settings->repository_root : NULL,
                        &startup, &process)) {
        set_win32_error(error_text, error_capacity, L"Start peer executable",
                        GetLastError());
        CloseHandle(input_file);
        CloseHandle(output_file);
        CloseHandle(job_handle);
        (void)DeleteFileW(temp_path);
        return 0;
    }
    CloseHandle(input_file);
    input_file = INVALID_HANDLE_VALUE;

    if (!AssignProcessToJobObject(job_handle, process.hProcess) ||
        ResumeThread(process.hThread) == (DWORD)-1) {
        set_win32_error(error_text, error_capacity, L"Attach peer process to bounded job",
                        GetLastError());
        (void)TerminateProcess(process.hProcess, 125u);
        (void)TerminateJobObject(job_handle, 125u);
        (void)WaitForSingleObject(process.hProcess, 5000u);
        CloseHandle(output_file);
        output_file = INVALID_HANDLE_VALUE;
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        CloseHandle(job_handle);
        (void)DeleteFileW(temp_path);
        return 0;
    }

    wait_result = WaitForSingleObject(process.hProcess, timeout_ms);
    if (wait_result == WAIT_TIMEOUT) {
        (void)TerminateJobObject(job_handle, 124u);
        (void)WaitForSingleObject(process.hProcess, 5000u);
        set_error(error_text, error_capacity,
                  L"Peer action exceeded its time limit and was terminated.");
        goto cleanup;
    }
    if (wait_result != WAIT_OBJECT_0 ||
        !GetExitCodeProcess(process.hProcess, &process_code)) {
        set_win32_error(error_text, error_capacity, L"Wait for peer executable",
                        GetLastError());
        goto cleanup;
    }

    (void)FlushFileBuffers(output_file);
    CloseHandle(output_file);
    output_file = INVALID_HANDLE_VALUE;

    {
        HANDLE read_file = CreateFileW(temp_path, GENERIC_READ,
            FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        LARGE_INTEGER size;
        size_t total = 0u;
        if (read_file == INVALID_HANDLE_VALUE || !GetFileSizeEx(read_file, &size) ||
            size.QuadPart < 0 ||
            (unsigned long long)size.QuadPart >= (unsigned long long)output_capacity) {
            if (read_file != INVALID_HANDLE_VALUE) CloseHandle(read_file);
            set_error(error_text, error_capacity,
                      L"Peer output is unavailable or exceeds the output limit.");
            goto cleanup;
        }
        while (total < (size_t)size.QuadPart) {
            DWORD received = 0u;
            const size_t remaining = (size_t)size.QuadPart - total;
            const DWORD request = remaining > 65536u ? 65536u : (DWORD)remaining;
            if (!ReadFile(read_file, output + total, request, &received, NULL) ||
                received == 0u) {
                CloseHandle(read_file);
                set_error(error_text, error_capacity, L"Could not read peer output.");
                goto cleanup;
            }
            total += (size_t)received;
        }
        CloseHandle(read_file);
        output[total] = '\0';
    }

    *exit_code = (int)process_code;
    success = 1;

cleanup:
    if (input_file != INVALID_HANDLE_VALUE) CloseHandle(input_file);
    if (output_file != INVALID_HANDLE_VALUE) CloseHandle(output_file);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    if (job_handle != NULL) CloseHandle(job_handle);
    (void)DeleteFileW(temp_path);
    return success;
}
