#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603

#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <richedit.h>
#include <objbase.h>
#include <shlobj.h>

#include "ivh/function_access.h"
#include "kaskad/peer_bridge.h"
#include "kaskad/repository.h"
#include "kaskad/studio_catalog.h"
#include "kaskad/workbench_catalog.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define KS_APP_CLASS L"KaskadStudioNativeWindow"
#define KS_MAX_OPEN_BYTES (4u * 1024u * 1024u)
#define KS_MAX_FILES KS_REPOSITORY_FILE_CAP
#define KS_MAX_VISIBLE KS_REPOSITORY_FILE_CAP
#define KS_MAX_HITS KS_REPOSITORY_SEARCH_HITS
#define KS_OUTPUT_TEXT_CAP (96u * 1024u)
#define KS_ROOT_PATH_CAP 1024u
#define KS_CURRENT_PATH_CAP 1024u

#define WM_APP_PEER_DONE (WM_APP + 11u)
#define WM_APP_SEARCH_DONE (WM_APP + 12u)

enum {
    ID_SECTION_LIST = 1101,
    ID_FILE_LIST = 1102,
    ID_EDITOR = 1103,
    ID_OUTPUT = 1104,
    ID_INSPECTOR = 1105,
    ID_SEARCH_QUERY = 1106,
    ID_SEARCH_BUTTON = 1107,
    ID_OPEN_BUTTON = 1108,
    ID_SAVE_BUTTON = 1109,
    ID_SAVE_AS_BUTTON = 1110,
    ID_REFRESH_BUTTON = 1111,
    ID_NATIVE_CHECKS_BUTTON = 1112,
    ID_BROWSE_ROOT_BUTTON = 1113,
    ID_LINK_REAPER_BUTTON = 1114,
    ID_LINK_PYTYLIKI_BUTTON = 1115,
    ID_LINK_K3_BUTTON = 1116,
    ID_REAPER_VERSION_BUTTON = 1117,
    ID_REAPER_CAPABILITIES_BUTTON = 1118,
    ID_REAPER_TOKENS_BUTTON = 1119,
    ID_REAPER_EVAL_BUTTON = 1120,
    ID_PY_PROFILE_BUTTON = 1121,
    ID_PY_SUITE_BUTTON = 1122,
    ID_K3_LEFT = 1123,
    ID_K3_RIGHT = 1124,
    ID_K3_OPERATION = 1125,
    ID_K3_RUN_BUTTON = 1126,
    ID_HEADER = 1127,
    ID_PATH = 1128,
    ID_STATUS = 1129,
    ID_NAV_LABEL = 1130,
    ID_FILES_LABEL = 1131,
    ID_EDITOR_LABEL = 1132,
    ID_INSPECTOR_LABEL = 1133,
    ID_OUTPUT_LABEL = 1134,
    ID_PEER_LABEL = 1135,
    ID_SEARCH_LABEL = 1136,
    ID_GIT_MENU_BUTTON = 1137,
    ID_BUILD_MENU_BUTTON = 1138
};

static const COLORREF COLOR_BG = RGB(12, 16, 14);
static const COLORREF COLOR_HEADER = RGB(20, 27, 23);
static const COLORREF COLOR_PANEL = RGB(22, 29, 25);
static const COLORREF COLOR_EDITOR = RGB(14, 20, 17);
static const COLORREF COLOR_INPUT = RGB(9, 14, 11);
static const COLORREF COLOR_TEXT = RGB(231, 237, 229);
static const COLORREF COLOR_MUTED = RGB(155, 170, 159);
static const COLORREF COLOR_JADE = RGB(164, 205, 164);
static const COLORREF COLOR_GOLD = RGB(216, 173, 88);
static const COLORREF COLOR_SELECTED = RGB(35, 54, 43);
static const COLORREF COLOR_KEYWORD = RGB(219, 185, 119);
static const COLORREF COLOR_STRING = RGB(173, 207, 159);
static const COLORREF COLOR_NUMBER = RGB(192, 177, 225);
static const COLORREF COLOR_COMMENT = RGB(118, 138, 125);

typedef struct ks_peer_job {
    HWND window;
    ks_peer_settings settings;
    ks_peer_operation operation;
    wchar_t argument_one[KS_PEER_EXECUTABLE_CAP];
    wchar_t argument_two[256];
    char *output;
    int exit_code;
    int succeeded;
    wchar_t error[KS_PEER_ERROR_CAP];
} ks_peer_job;

typedef struct ks_search_job {
    HWND window;
    const ks_repository_file *files;
    size_t file_count;
    char query[KASKAD_SEARCH_QUERY_CAP];
    kaskad_search_hit *hits;
    ks_repository_search_result result;
    int succeeded;
    char error[256];
} ks_search_job;

static HWND g_window;
static HWND g_sections;
static HWND g_files;
static HWND g_editor;
static HWND g_output;
static HWND g_inspector;
static HWND g_search_query;
static HWND g_path_label;
static HWND g_status;
static HWND g_nav_label;
static HWND g_files_label;
static HWND g_editor_label;
static HWND g_inspector_label;
static HWND g_output_label;
static HWND g_peer_label;
static HWND g_search_label;
static HWND g_buttons[24];
static size_t g_button_count;

static HWND g_k3_left;
static HWND g_k3_right;
static HWND g_k3_operation;

static HBRUSH g_bg_brush;
static HBRUSH g_header_brush;
static HBRUSH g_panel_brush;
static HBRUSH g_editor_brush;
static HBRUSH g_input_brush;
static HBRUSH g_selected_brush;
static HBRUSH g_button_brush;
static HFONT g_ui_font;
static HFONT g_heading_font;
static HFONT g_mono_font;
static HMODULE g_rich_edit_module;
static HACCEL g_accelerators;

static wchar_t g_root[KS_ROOT_PATH_CAP];
static wchar_t g_current_path[KS_CURRENT_PATH_CAP];
static wchar_t g_current_relative[KS_REPOSITORY_RELATIVE_CAP];
static ks_repository_file *g_repo_files;
static size_t g_repo_file_count;
static size_t g_visible_indices[KS_MAX_VISIBLE];
static size_t g_visible_count;
static ks_repository_scan_result g_scan_result;
static ks_peer_settings g_peers;
static ks_section_id g_selected_section = KS_SECTION_HOME;
static int g_loading_document;
static int g_editor_is_rich_edit;
static int g_com_initialized;
static int g_dirty;
static int g_busy;
static int g_left_separator;
static int g_editor_right_separator;

static void update_peer_inspector(void);

static const wchar_t *const g_section_labels[KS_SECTION_COUNT] = {
    L"HOME",
    L"PROJECT",
    L"FOUNDATIONS",
    L"K3 THEORY",
    L"ALGEBRA & TOPOLOGY",
    L"CLASSICAL CROSSWALKS",
    L"PROOFS",
    L"OPEN PROBLEMS",
    L"COUNTEREXAMPLES",
    L"APPLIED MODELS",
    L"EVIDENCE",
    L"RESEARCH TRACKS",
    L"SCHEMAS",
    L"TESTS & VECTORS",
    L"NATIVE TOOLS",
    L"INTEGRATIONS",
    L"CI / WORKFLOWS",
    L"PEER REPOSITORIES"
};

static int utf8_to_wide(const char *source, wchar_t *destination, int capacity)
{
    if (source == NULL || destination == NULL || capacity <= 0) return 0;
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source, -1,
                               destination, capacity);
}

static int wide_to_utf8(const wchar_t *source, char *destination, int capacity)
{
    if (source == NULL || destination == NULL || capacity <= 0) return 0;
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, source, -1,
                               destination, capacity, NULL, NULL);
}

static void set_status(const wchar_t *message)
{
    if (g_status != NULL) {
        SetWindowTextW(g_status, message != NULL ? message : L"");
    }
}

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
        (void)swprintf(destination, capacity, L"%ls: %ls",
                       operation != NULL ? operation : L"Operation failed",
                       detail);
        destination[capacity - 1u] = L'\0';
    }
}


static void set_control_utf8(HWND control, const char *source)
{
    int required;
    wchar_t *wide_text;
    if (control == NULL || source == NULL) return;
    required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                   source, -1, NULL, 0);
    if (required <= 0) {
        SetWindowTextW(control, L"Output is not valid UTF-8.");
        return;
    }
    wide_text = (wchar_t *)malloc((size_t)required * sizeof(*wide_text));
    if (wide_text == NULL) {
        SetWindowTextW(control, L"Not enough memory to display output.");
        return;
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                            source, -1, wide_text, required) > 0) {
        SetWindowTextW(control, wide_text);
    } else {
        SetWindowTextW(control, L"Output could not be decoded as UTF-8.");
    }
    free(wide_text);
}

static void set_output_text(const wchar_t *message)
{
    if (g_output != NULL) SetWindowTextW(g_output, message != NULL ? message : L"");
}

static void set_output_utf8(const char *message)
{
    set_control_utf8(g_output, message != NULL ? message : "");
}

static int scale_for_dpi(HWND window, int value)
{
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    typedef UINT (WINAPI *get_dpi_for_window_fn)(HWND);
    get_dpi_for_window_fn get_dpi = user32 != NULL
        ? (get_dpi_for_window_fn)GetProcAddress(user32, "GetDpiForWindow")
        : NULL;
    UINT dpi = get_dpi != NULL ? get_dpi(window) : 0u;
    if (dpi == 0u) {
        HDC dc = GetDC(window);
        if (dc != NULL) {
            const int value_dpi = GetDeviceCaps(dc, LOGPIXELSX);
            if (value_dpi > 0) dpi = (UINT)value_dpi;
            ReleaseDC(window, dc);
        }
    }
    if (dpi == 0u) dpi = 96u;
    return MulDiv(value, (int)dpi, 96);
}

static int path_join(wchar_t *destination, size_t capacity,
                     const wchar_t *root, const wchar_t *relative)
{
    int written;
    if (destination == NULL || root == NULL || relative == NULL || capacity == 0u) return 0;
    written = relative[0] == L'\0'
        ? swprintf(destination, capacity, L"%ls", root)
        : swprintf(destination, capacity, L"%ls\\%ls", root, relative);
    return written > 0 && (size_t)written < capacity;
}

static int repository_marker_exists(const wchar_t *root)
{
    wchar_t marker[KS_ROOT_PATH_CAP * 2u];
    const int written = swprintf(marker,
        sizeof(marker) / sizeof(marker[0]), L"%ls\\docs\\INDEX.md", root);
    DWORD attributes;
    if (written <= 0 || (size_t)written >= sizeof(marker) / sizeof(marker[0])) return 0;
    attributes = GetFileAttributesW(marker);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0u) return 0;
    {
        wchar_t cmake[KS_ROOT_PATH_CAP * 2u];
        const int cmake_written = swprintf(cmake,
            sizeof(cmake) / sizeof(cmake[0]), L"%ls\\CMakeLists.txt", root);
        if (cmake_written <= 0 ||
            (size_t)cmake_written >= sizeof(cmake) / sizeof(cmake[0])) return 0;
        attributes = GetFileAttributesW(cmake);
    }
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0u;
}

static int parent_directory(wchar_t *path)
{
    size_t length;
    wchar_t *separator;
    if (path == NULL) return 0;
    length = wcslen(path);
    while (length > 3u &&
           (path[length - 1u] == L'\\' || path[length - 1u] == L'/')) {
        path[--length] = L'\0';
    }
    separator = wcsrchr(path, L'\\');
    if (separator == NULL) separator = wcsrchr(path, L'/');
    if (separator == NULL || separator == path) return 0;
    if (separator == path + 2 && path[1] == L':') separator[1] = L'\0';
    else *separator = L'\0';
    return 1;
}

static int discover_repository_root(wchar_t *destination, size_t capacity)
{
    wchar_t executable[KS_ROOT_PATH_CAP];
    DWORD length;
    wchar_t *separator;
    unsigned int depth;

    if (destination == NULL || capacity == 0u) return 0;
    destination[0] = L'\0';
    length = GetModuleFileNameW(NULL, executable,
        (DWORD)(sizeof(executable) / sizeof(executable[0])));
    if (length == 0u ||
        (size_t)length >= sizeof(executable) / sizeof(executable[0])) {
        length = GetCurrentDirectoryW(
            (DWORD)(sizeof(executable) / sizeof(executable[0])), executable);
        if (length == 0u ||
            (size_t)length >= sizeof(executable) / sizeof(executable[0])) return 0;
    } else {
        separator = wcsrchr(executable, L'\\');
        if (separator != NULL) *separator = L'\0';
    }

    for (depth = 0u; depth < 16u; ++depth) {
        if (repository_marker_exists(executable)) {
            (void)wcsncpy(destination, executable, capacity - 1u);
            destination[capacity - 1u] = L'\0';
            return 1;
        }
        if (!parent_directory(executable)) break;
    }
    return 0;
}

static int path_has_reparse_component(const wchar_t *path)
{
    wchar_t work[KS_ROOT_PATH_CAP * 2u];
    wchar_t *cursor;
    size_t length;
    DWORD attributes;

    if (path == NULL) return 1;
    length = wcslen(path);
    if (length == 0u || length >= sizeof(work) / sizeof(work[0])) return 1;
    (void)wcsncpy(work, path, (sizeof(work) / sizeof(work[0])) - 1u);
    work[(sizeof(work) / sizeof(work[0])) - 1u] = L'\0';

    cursor = work;
    if (cursor[1] == L':') cursor += 2;
    while (*cursor == L'\\' || *cursor == L'/') ++cursor;
    while (*cursor != L'\0') {
        while (*cursor != L'\0' && *cursor != L'\\' && *cursor != L'/') ++cursor;
        {
            const wchar_t saved = *cursor;
            *cursor = L'\0';
            attributes = GetFileAttributesW(work);
            *cursor = saved;
            if (attributes == INVALID_FILE_ATTRIBUTES ||
                (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u) return 1;
        }
        if (*cursor != L'\0') ++cursor;
    }
    return 0;
}

static int read_utf8_file(const wchar_t *path, wchar_t **wide_output,
                          size_t *wide_length, wchar_t *error,
                          size_t error_capacity)
{
    HANDLE file;
    LARGE_INTEGER size;
    char *bytes;
    size_t received_total = 0u;
    int required;

    if (wide_output == NULL || wide_length == NULL ||
        path == NULL || error == NULL || error_capacity == 0u) return 0;
    *wide_output = NULL;
    *wide_length = 0u;
    error[0] = L'\0';

    file = CreateFileW(path, GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        (void)swprintf(error, error_capacity,
            L"Could not open source (Windows error %lu).", GetLastError());
        return 0;
    }
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 ||
        (unsigned long long)size.QuadPart > (unsigned long long)KS_MAX_OPEN_BYTES) {
        set_output_text(L"");
        (void)swprintf(error, error_capacity,
            L"Source exceeds the 4 MiB editor limit or its size is unavailable.");
        CloseHandle(file);
        return 0;
    }
    bytes = (char *)malloc((size_t)size.QuadPart + 1u);
    if (bytes == NULL) {
        (void)swprintf(error, error_capacity, L"Not enough memory to read the selected file.");
        CloseHandle(file);
        return 0;
    }
    while (received_total < (size_t)size.QuadPart) {
        const size_t remaining = (size_t)size.QuadPart - received_total;
        const DWORD request = remaining > 65536u ? 65536u : (DWORD)remaining;
        DWORD received = 0u;
        if (!ReadFile(file, bytes + received_total, request, &received, NULL) ||
            received == 0u) {
            (void)swprintf(error, error_capacity, L"File read ended before the complete source was loaded.");
            free(bytes);
            CloseHandle(file);
            return 0;
        }
        received_total += (size_t)received;
    }
    CloseHandle(file);

    if (memchr(bytes, '\0', received_total) != NULL) {
        (void)swprintf(error, error_capacity, L"Binary files are not supported in the source editor.");
        free(bytes);
        return 0;
    }
    if (received_total >= 3u &&
        (unsigned char)bytes[0] == 0xEFu &&
        (unsigned char)bytes[1] == 0xBBu &&
        (unsigned char)bytes[2] == 0xBFu) {
        memmove(bytes, bytes + 3u, received_total - 3u);
        received_total -= 3u;
    }
    required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                   bytes, (int)received_total, NULL, 0);
    if (required < 0 || (required == 0 && received_total != 0u)) {
        (void)swprintf(error, error_capacity, L"Source is not valid UTF-8.");
        free(bytes);
        return 0;
    }
    {
        wchar_t *wide = (wchar_t *)malloc(((size_t)required + 1u) * sizeof(*wide));
        if (wide == NULL) {
            (void)swprintf(error, error_capacity, L"Not enough memory to decode this source.");
            free(bytes);
            return 0;
        }
        if (required != 0 &&
            MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                bytes, (int)received_total, wide, required) != required) {
            (void)swprintf(error, error_capacity, L"UTF-8 decoding failed.");
            free(wide);
            free(bytes);
            return 0;
        }
        wide[required] = L'\0';
        *wide_output = wide;
        *wide_length = (size_t)required;
    }
    free(bytes);
    return 1;
}

static int path_is_under_root(const wchar_t *path)
{
    size_t root_length;
    wchar_t full_path[KS_ROOT_PATH_CAP * 2u];
    wchar_t full_root[KS_ROOT_PATH_CAP * 2u];
    DWORD path_length;
    DWORD root_length_win;

    if (path == NULL || g_root[0] == L'\0') return 0;
    path_length = GetFullPathNameW(path,
        (DWORD)(sizeof(full_path) / sizeof(full_path[0])), full_path, NULL);
    root_length_win = GetFullPathNameW(g_root,
        (DWORD)(sizeof(full_root) / sizeof(full_root[0])), full_root, NULL);
    if (path_length == 0u ||
        (size_t)path_length >= sizeof(full_path) / sizeof(full_path[0]) ||
        root_length_win == 0u ||
        (size_t)root_length_win >= sizeof(full_root) / sizeof(full_root[0])) return 0;
    root_length = wcslen(full_root);
    while (root_length > 3u &&
           (full_root[root_length - 1u] == L'\\' ||
            full_root[root_length - 1u] == L'/')) {
        full_root[--root_length] = L'\0';
    }
    if (_wcsnicmp(full_path, full_root, root_length) != 0) return 0;
    return full_path[root_length] == L'\\' ||
           full_path[root_length] == L'/' ||
           full_path[root_length] == L'\0';
}

static int write_utf8_file_atomic(const wchar_t *path, const wchar_t *text,
                                  size_t text_length, wchar_t *error,
                                  size_t error_capacity)
{
    int bytes_required;
    char *bytes;
    wchar_t temp_path[KS_ROOT_PATH_CAP * 2u];
    wchar_t directory[KS_ROOT_PATH_CAP * 2u];
    wchar_t *separator;
    int written;
    HANDLE file;
    size_t total = 0u;
    DWORD move_flags = MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH;

    if (path == NULL || text == NULL || error == NULL || error_capacity == 0u) return 0;
    if (text_length > (size_t)INT_MAX) {
        set_error(error, error_capacity, L"Editor text exceeds the write limit.");
        return 0;
    }
    bytes_required = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        text, (int)text_length, NULL, 0, NULL, NULL);
    if (bytes_required < 0 || (bytes_required == 0 && text_length != 0u) ||
        (size_t)bytes_required > KS_MAX_OPEN_BYTES) {
        set_error(error, error_capacity, L"Editor text cannot be encoded as UTF-8.");
        return 0;
    }
    bytes = (char *)malloc((size_t)bytes_required + 1u);
    if (bytes == NULL) {
        set_error(error, error_capacity, L"Not enough memory to encode the document.");
        return 0;
    }
    if (bytes_required != 0 &&
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
            text, (int)text_length, bytes, bytes_required, NULL, NULL) != bytes_required) {
        free(bytes);
        set_error(error, error_capacity, L"UTF-8 encoding failed.");
        return 0;
    }
    bytes[bytes_required] = '\0';

    (void)wcsncpy(directory, path,
        (sizeof(directory) / sizeof(directory[0])) - 1u);
    directory[(sizeof(directory) / sizeof(directory[0])) - 1u] = L'\0';
    separator = wcsrchr(directory, L'\\');
    if (separator == NULL) separator = wcsrchr(directory, L'/');
    if (separator == NULL) {
        free(bytes);
        set_error(error, error_capacity, L"Save target must be an absolute file path.");
        return 0;
    }
    if (separator == directory + 2 && directory[1] == L':') {
        separator[1] = L'\0';
    } else {
        *separator = L'\0';
    }
    if (path_has_reparse_component(directory)) {
        free(bytes);
        set_error(error, error_capacity, L"Save target crosses a reparse point; write was refused.");
        return 0;
    }
    {
        const DWORD target_attributes = GetFileAttributesW(path);
        if (target_attributes != INVALID_FILE_ATTRIBUTES &&
            (target_attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u) {
            free(bytes);
            set_error(error, error_capacity,
                      L"Save target is a reparse point; replacement was refused.");
            return 0;
        }
    }
    if (GetTempFileNameW(directory, L"KST", 0u, temp_path) == 0u) {
        free(bytes);
        set_win32_error(error, error_capacity, L"Create atomic save file",
                        GetLastError());
        return 0;
    }

    file = CreateFileW(temp_path, GENERIC_WRITE, 0u, NULL,
        TRUNCATE_EXISTING, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        free(bytes);
        set_error(error, error_capacity, L"Could not create the atomic save file.");
        return 0;
    }
    while (total < (size_t)bytes_required) {
        const size_t remaining = (size_t)bytes_required - total;
        const DWORD request = remaining > 65536u ? 65536u : (DWORD)remaining;
        DWORD written_bytes = 0u;
        if (!WriteFile(file, bytes + total, request, &written_bytes, NULL) ||
            written_bytes == 0u) {
            CloseHandle(file);
            (void)DeleteFileW(temp_path);
            free(bytes);
            set_error(error, error_capacity, L"Could not write the complete atomic save file.");
            return 0;
        }
        total += (size_t)written_bytes;
    }
    free(bytes);
    if (!FlushFileBuffers(file)) {
        CloseHandle(file);
        (void)DeleteFileW(temp_path);
        set_error(error, error_capacity, L"Could not flush the atomic save file.");
        return 0;
    }
    CloseHandle(file);
    if (!MoveFileExW(temp_path, path, move_flags)) {
        (void)DeleteFileW(temp_path);
        set_win32_error(error, error_capacity, L"Replace destination file",
                        GetLastError());
        return 0;
    }
    return 1;
}

static int is_keyword(const wchar_t *text, size_t length)
{
    static const wchar_t *const words[] = {
        L"craft", L"make", L"vary", L"change", L"yield", L"emit",
        L"when", L"otherwise", L"loop", L"each", L"import", L"export",
        L"and", L"or", L"not", L"true", L"false"
    };
    size_t index;
    for (index = 0u; index < sizeof(words) / sizeof(words[0]); ++index) {
        if (wcslen(words[index]) == length &&
            _wcsnicmp(text, words[index], length) == 0) return 1;
    }
    return 0;
}

static void apply_selection_colour(LONG start, LONG end, COLORREF colour,
                                   DWORD effects)
{
    CHARRANGE range;
    CHARFORMAT2W format;
    if (g_editor == NULL || end <= start) return;
    range.cpMin = start;
    range.cpMax = end;
    SendMessageW(g_editor, EM_EXSETSEL, 0, (LPARAM)&range);
    ZeroMemory(&format, sizeof(format));
    format.cbSize = sizeof(format);
    format.dwMask = CFM_COLOR | (effects != 0u ? CFM_BOLD : 0u);
    format.dwEffects = effects;
    format.crTextColor = colour;
    SendMessageW(g_editor, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&format);
}

static void highlight_reaper_source(void)
{
    int length;
    wchar_t *text;
    int index = 0;
    if (g_editor == NULL || !g_editor_is_rich_edit ||
        g_current_path[0] == L'\0') return;
    {
        const wchar_t *extension = wcsrchr(g_current_path, L'.');
        if (extension == NULL || _wcsicmp(extension, L".rpr") != 0) return;
    }
    length = GetWindowTextLengthW(g_editor);
    if (length <= 0 || (size_t)length > KS_MAX_OPEN_BYTES) return;
    text = (wchar_t *)malloc(((size_t)length + 1u) * sizeof(*text));
    if (text == NULL) return;
    (void)GetWindowTextW(g_editor, text, length + 1);

    while (index < length) {
        const int start = index;
        wchar_t value = text[index];
        if (value == L'#') {
            while (index < length && text[index] != L'\n') ++index;
            apply_selection_colour(start, index, COLOR_COMMENT, 0u);
            continue;
        }
        if (value == L'"' || value == L'\'') {
            const wchar_t quote = value;
            ++index;
            while (index < length) {
                if (text[index] == L'\\' && index + 1 < length) {
                    index += 2;
                    continue;
                }
                if (text[index++] == quote) break;
            }
            apply_selection_colour(start, index, COLOR_STRING, 0u);
            continue;
        }
        if (value >= L'0' && value <= L'9') {
            while (index < length &&
                   ((text[index] >= L'0' && text[index] <= L'9') ||
                    text[index] == L'.' || text[index] == L'_')) ++index;
            apply_selection_colour(start, index, COLOR_NUMBER, 0u);
            continue;
        }
        if ((value >= L'a' && value <= L'z') ||
            (value >= L'A' && value <= L'Z') || value == L'_') {
            while (index < length &&
                ((text[index] >= L'a' && text[index] <= L'z') ||
                 (text[index] >= L'A' && text[index] <= L'Z') ||
                 (text[index] >= L'0' && text[index] <= L'9') ||
                 text[index] == L'_')) ++index;
            if (is_keyword(text + start, (size_t)(index - start))) {
                apply_selection_colour(start, index, COLOR_KEYWORD, CFE_BOLD);
            }
            continue;
        }
        ++index;
    }
    free(text);
    SendMessageW(g_editor, EM_SETSEL, 0, 0);
}

static void refresh_file_inspector(void)
{
    wchar_t report[4096];
    const wchar_t *relative = g_current_relative[0] != L'\0'
        ? g_current_relative : L"(not a repository file)";
    const int length = g_editor != NULL ? GetWindowTextLengthW(g_editor) : 0;
    const int dirty = g_editor != NULL
        ? (int)SendMessageW(g_editor, EM_GETMODIFY, 0, 0) : 0;
    const int inside_repository = g_current_path[0] != L'\0'
        ? path_is_under_root(g_current_path) : 0;
    const int written = swprintf(report, sizeof(report) / sizeof(report[0]),
        L"KASKAD STUDIO / FILE INSPECTOR\r\n\r\n"
        L"Repository:\r\n%ls\r\n\r\n"
        L"Open source:\r\n%ls\r\n"
        L"Lexically under repository root: %ls\r\n"
        L"Characters: %d\r\n"
        L"Unsaved changes: %ls\r\n"
        L"Write mode: explicit atomic UTF-8 save\r\n"
        L"Repository search: bounded C11 scanner\r\n\r\n"
        L"MATHEMATICAL BOUNDARY\r\n"
        L"Source records remain authoritative. Editor syntax colouring is lexical only.\r\n"
        L"Computational evidence is not a proof, and claim status is not inferred by the UI.",
        g_root[0] != L'\0' ? g_root : L"(repository root not selected)",
        relative, inside_repository ? L"yes" : L"no",
        length, dirty ? L"YES" : L"no");
    if (written > 0 && (size_t)written < sizeof(report) / sizeof(report[0])) {
        SetWindowTextW(g_inspector, report);
    }
}

static void update_dirty_state(void)
{
    g_dirty = g_editor != NULL &&
        SendMessageW(g_editor, EM_GETMODIFY, 0, 0) != 0;
    if (g_path_label != NULL) {
        wchar_t label[KS_CURRENT_PATH_CAP + 8u];
        (void)swprintf(label, sizeof(label) / sizeof(label[0]),
            L"%ls%ls", g_current_path[0] != L'\0' ? g_current_path : L"KASKAD STUDIO / HOME",
            g_dirty ? L"  •  MODIFIED" : L"");
        SetWindowTextW(g_path_label, label);
    }
    refresh_file_inspector();
}

static int save_current_document(void);

static int confirm_discard_changes(void)
{
    const int dirty = g_editor != NULL &&
        SendMessageW(g_editor, EM_GETMODIFY, 0, 0) != 0;
    int answer;
    if (!dirty) return 1;
    answer = MessageBoxW(g_window,
        L"This document contains unsaved changes.\r\n\r\nSave before continuing?",
        L"Kaskad Studio", MB_ICONWARNING | MB_YESNOCANCEL);
    if (answer == IDCANCEL) return 0;
    if (answer == IDYES) return save_current_document();
    return 1;
}

static int save_as_document(void)
{
    OPENFILENAMEW dialog;
    wchar_t path[KS_CURRENT_PATH_CAP];
    static const wchar_t filter[] =
        L"Research and source files\0*.md;*.rpr;*.json;*.txt;*.c;*.h;*.yml;*.yaml;*.toml\0"
        L"All files\0*.*\0\0";
    const int length = GetWindowTextLengthW(g_editor);
    wchar_t *text;
    wchar_t error[KS_PEER_ERROR_CAP];

    if (length < 0 || (size_t)length > KS_MAX_OPEN_BYTES) {
        set_status(L"Editor contents exceed the save limit.");
        return 0;
    }
    ZeroMemory(&dialog, sizeof(dialog));
    ZeroMemory(path, sizeof(path));
    if (g_current_path[0] != L'\0') {
        (void)wcsncpy(path, g_current_path,
                      sizeof(path) / sizeof(path[0]) - 1u);
    } else {
        (void)wcscpy(path, L"untitled.md");
    }
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = (DWORD)(sizeof(path) / sizeof(path[0]));
    dialog.lpstrTitle = L"Save Kaskad source";
    dialog.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT |
                   OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&dialog)) return 0;

    text = (wchar_t *)malloc(((size_t)length + 1u) * sizeof(*text));
    if (text == NULL) {
        set_status(L"Not enough memory to save this document.");
        return 0;
    }
    (void)GetWindowTextW(g_editor, text, length + 1);
    if (!write_utf8_file_atomic(path, text, (size_t)length,
                                error, sizeof(error) / sizeof(error[0]))) {
        free(text);
        SetWindowTextW(g_output, error);
        set_status(L"Save failed. Original file was not replaced.");
        return 0;
    }
    free(text);
    (void)wcsncpy(g_current_path, path,
                  sizeof(g_current_path) / sizeof(g_current_path[0]) - 1u);
    g_current_path[(sizeof(g_current_path) / sizeof(g_current_path[0])) - 1u] = L'\0';
    g_current_relative[0] = L'\0';
    SendMessageW(g_editor, EM_SETMODIFY, FALSE, 0);
    update_dirty_state();
    set_status(L"Document saved atomically as UTF-8.");
    return 1;
}

static int save_current_document(void)
{
    const int length = GetWindowTextLengthW(g_editor);
    wchar_t *text;
    wchar_t error[KS_PEER_ERROR_CAP];

    if (g_current_path[0] == L'\0') return save_as_document();
    if (length < 0 || (size_t)length > KS_MAX_OPEN_BYTES) {
        set_status(L"Editor contents exceed the save limit.");
        return 0;
    }
    text = (wchar_t *)malloc(((size_t)length + 1u) * sizeof(*text));
    if (text == NULL) {
        set_status(L"Not enough memory to save this document.");
        return 0;
    }
    (void)GetWindowTextW(g_editor, text, length + 1);
    if (!write_utf8_file_atomic(g_current_path, text, (size_t)length,
                                error, sizeof(error) / sizeof(error[0]))) {
        free(text);
        SetWindowTextW(g_output, error);
        set_status(L"Save failed. Original file was not replaced.");
        return 0;
    }
    free(text);
    SendMessageW(g_editor, EM_SETMODIFY, FALSE, 0);
    update_dirty_state();
    set_status(L"Document saved atomically as UTF-8.");
    return 1;
}

static void show_home(void)
{
    wchar_t summary[8192];
    const size_t sections = (size_t)KS_SECTION_COUNT;
    const int written = swprintf(summary, sizeof(summary) / sizeof(summary[0]),
        L"KASKAD STUDIO\r\n"
        L"Native research environment / C11 + Win32\r\n"
        L"=========================================\r\n\r\n"
        L"WORKSPACE\r\n"
        L"Root: %ls\r\n"
        L"Indexed source files: %zu\r\n"
        L"Directories skipped: %zu\r\n"
        L"Oversized files skipped: %zu\r\n"
        L"Inventory truncated: %ls\r\n\r\n"
        L"RESEARCH WORKSPACES (%zu)\r\n"
        L"Foundations · K3 theory · Algebra and topology · Classical crosswalks\r\n"
        L"Proofs · Open problems · Counterexamples · Applied models · Evidence\r\n"
        L"Research tracks · Schemas · Tests and vectors\r\n"
        L"Native tools · Integrations · CI workflows\r\n\r\n"
        L"CONNECTED PEER SERVICES\r\n"
        L"Reaper C17: %ls\r\n"
        L"Pytyliki Workbench C11: %ls\r\n"
        L"Pytyliki K3 bounded engine: %ls\r\n"
        L"Git workflow: %ls\r\n"
        L"CMake build: %ls\r\n"
        L"CTest suite: %ls\r\n\r\n"
        L"FIRST ACTIONS\r\n"
        L"1. Choose a section on the left.\r\n"
        L"2. Open a canonical source from the file inventory.\r\n"
        L"3. Edit and save explicitly; opening a file never executes it.\r\n"
        L"4. Use Corpus Search for repository-wide text navigation.\r\n"
        L"5. Attach trusted Reaper/Pytyliki executables and Git in the tool area.\r\n\r\n"
        L"TRUTH BOUNDARY\r\n"
        L"Kaskad documents and registries remain authoritative. Reaper owns .rpr\r\n"
        L"language semantics. Pytyliki supplies bounded independent native tools.\r\n"
        L"Git operates on the selected local workspace. A passing computation is not a mathematical proof.\r\n",
        g_root[0] != L'\0' ? g_root : L"(not selected)",
        g_repo_file_count,
        g_scan_result.directories_skipped,
        g_scan_result.oversized_files_skipped,
        g_scan_result.truncated ? L"yes" : L"no",
        sections,
        ks_peer_path_is_executable(g_peers.reaper_cli) ? L"linked" : L"not linked",
        ks_peer_path_is_executable(g_peers.pytyliki_workbench_cli) ? L"linked" : L"not linked",
        ks_peer_path_is_executable(g_peers.pytyliki_k3_cli) ? L"linked" : L"not linked",
        ks_peer_path_is_executable(g_peers.git_cli) ? L"linked" : L"not linked",
        ks_peer_path_is_executable(g_peers.cmake_cli) ? L"linked" : L"not linked",
        ks_peer_path_is_executable(g_peers.ctest_cli) ? L"linked" : L"not linked");
    if (written > 0 && (size_t)written < sizeof(summary) / sizeof(summary[0])) {
        SetWindowTextW(g_editor, summary);
    } else {
        SetWindowTextW(g_editor, L"Kaskad Studio / Research Home");
    }
    g_current_path[0] = L'\0';
    g_current_relative[0] = L'\0';
    SendMessageW(g_editor, EM_SETMODIFY, FALSE, 0);
    g_dirty = 0;
    SetWindowTextW(g_path_label, L"KASKAD STUDIO / RESEARCH HOME");
    SetWindowTextW(g_output, L"Native Studio services are idle. No external command has been executed.");
    refresh_file_inspector();
}

static int section_path_matches(ks_section_id section,
                                const wchar_t *relative_path)
{
    const ks_section *info = ks_studio_section_find(section);
    char prefix_utf8[KS_REPOSITORY_RELATIVE_CAP * 4u];
    wchar_t prefix[KS_REPOSITORY_RELATIVE_CAP];
    size_t index;
    size_t prefix_length;
    if (info == NULL || relative_path == NULL) return 0;
    if (section == KS_SECTION_PROJECT) return 1;
    if (section == KS_SECTION_HOME || section == KS_SECTION_PEERS) return 0;
    if (info->relative_path[0] == '\0') return 0;
    if (!utf8_to_wide(info->relative_path, prefix,
                      (int)(sizeof(prefix) / sizeof(prefix[0])))) return 0;
    prefix_length = wcslen(prefix);
    for (index = 0u; index < prefix_length; ++index) {
        if (prefix[index] == L'/') prefix[index] = L'\\';
    }
    if (_wcsnicmp(relative_path, prefix, prefix_length) != 0) return 0;
    if (relative_path[prefix_length] == L'\0' ||
        relative_path[prefix_length] == L'\\' ||
        relative_path[prefix_length] == L'/') return 1;

    /* Single-file source areas use exact path comparison. */
    if (wide_to_utf8(prefix, prefix_utf8, (int)sizeof(prefix_utf8))) {
        if (strchr(prefix_utf8, '.') != NULL &&
            _wcsicmp(relative_path, prefix) == 0) return 1;
    }
    return 0;
}

static void add_visible_file(size_t repo_index)
{
    LRESULT row;
    if (g_visible_count >= KS_MAX_VISIBLE) return;
    row = SendMessageW(g_files, LB_ADDSTRING, 0,
                       (LPARAM)g_repo_files[repo_index].relative_path);
    if (row == LB_ERR || row == LB_ERRSPACE) return;
    SendMessageW(g_files, LB_SETITEMDATA, (WPARAM)row, (LPARAM)repo_index);
    g_visible_indices[g_visible_count++] = repo_index;
}

static void refresh_file_list(void)
{
    size_t index;
    if (g_files == NULL) return;
    SendMessageW(g_files, LB_RESETCONTENT, 0, 0);
    g_visible_count = 0u;
    for (index = 0u; index < g_repo_file_count; ++index) {
        if (g_selected_section == KS_SECTION_PROJECT ||
            section_path_matches(g_selected_section,
                                 g_repo_files[index].relative_path)) {
            add_visible_file(index);
        }
    }
    if (g_files_label != NULL) {
        wchar_t label[128];
        (void)swprintf(label, sizeof(label) / sizeof(label[0]),
            L"FILES / %zu", g_visible_count);
        SetWindowTextW(g_files_label, label);
    }
}

static void update_repo_inventory(void)
{
    ks_repository_scan_result result;
    if (g_root[0] == L'\0' || g_repo_files == NULL) {
        g_repo_file_count = 0u;
        ZeroMemory(&g_scan_result, sizeof(g_scan_result));
        refresh_file_list();
        return;
    }
    if (!ks_repository_scan(g_root, g_repo_files, KS_MAX_FILES, &result)) {
        set_status(L"Repository scan failed. Check the selected workspace root.");
        return;
    }
    g_scan_result = result;
    g_repo_file_count = result.files_stored;
    refresh_file_list();
    {
        wchar_t status[256];
        (void)swprintf(status, sizeof(status) / sizeof(status[0]),
            L"Indexed %zu source files. %zu generated/dependency directories skipped.%ls",
            result.files_stored, result.directories_skipped,
            result.truncated ? L" Inventory reached the file cap." : L"");
        set_status(status);
    }
}

static int find_repository_file(const wchar_t *path, wchar_t *relative,
                                size_t relative_capacity)
{
    size_t index;
    for (index = 0u; index < g_repo_file_count; ++index) {
        if (_wcsicmp(g_repo_files[index].full_path, path) == 0) {
            if (relative != NULL && relative_capacity != 0u) {
                (void)wcsncpy(relative, g_repo_files[index].relative_path,
                              relative_capacity - 1u);
                relative[relative_capacity - 1u] = L'\0';
            }
            return 1;
        }
    }
    return 0;
}

static void load_document(const wchar_t *path)
{
    wchar_t *text = NULL;
    size_t text_length = 0u;
    wchar_t error[KS_PEER_ERROR_CAP];
    wchar_t relative[KS_REPOSITORY_RELATIVE_CAP];

    if (path == NULL || path[0] == L'\0') return;
    if (!confirm_discard_changes()) return;
    if (!read_utf8_file(path, &text, &text_length,
                        error, sizeof(error) / sizeof(error[0]))) {
        SetWindowTextW(g_output, error);
        set_status(L"Source could not be loaded.");
        return;
    }
    if (!g_editor_is_rich_edit && text_length > 60000u) {
        free(text);
        set_status(L"The fallback editor supports at most 60,000 characters. Load RichEdit to edit this larger document.");
        return;
    }
    g_loading_document = 1;
    SetWindowTextW(g_editor, text);
    g_loading_document = 0;
    free(text);

    (void)wcsncpy(g_current_path, path,
                  sizeof(g_current_path) / sizeof(g_current_path[0]) - 1u);
    g_current_path[(sizeof(g_current_path) / sizeof(g_current_path[0])) - 1u] = L'\0';
    if (find_repository_file(path, relative,
            sizeof(relative) / sizeof(relative[0]))) {
        (void)wcsncpy(g_current_relative, relative,
            sizeof(g_current_relative) / sizeof(g_current_relative[0]) - 1u);
        g_current_relative[(sizeof(g_current_relative) / sizeof(g_current_relative[0])) - 1u] = L'\0';
    } else {
        g_current_relative[0] = L'\0';
    }
    SendMessageW(g_editor, EM_SETMODIFY, FALSE, 0);
    update_dirty_state();
    highlight_reaper_source();
    set_status(L"Source opened. Opening a document does not execute it.");
    {
        wchar_t label[KS_CURRENT_PATH_CAP + 8u];
        (void)swprintf(label, sizeof(label) / sizeof(label[0]),
            L"%ls", g_current_path);
        SetWindowTextW(g_path_label, label);
    }
    (void)text_length;
}

static void open_selected_file(void)
{
    const LRESULT selected = SendMessageW(g_files, LB_GETCURSEL, 0, 0);
    const LRESULT stored = selected == LB_ERR
        ? LB_ERR : SendMessageW(g_files, LB_GETITEMDATA, (WPARAM)selected, 0);
    if (stored == LB_ERR || stored < 0 ||
        (size_t)stored >= g_repo_file_count) return;
    load_document(g_repo_files[(size_t)stored].full_path);
}

static void open_external_file(void)
{
    OPENFILENAMEW dialog;
    wchar_t path[KS_CURRENT_PATH_CAP];
    static const wchar_t filter[] =
        L"Research and source files\0*.md;*.rpr;*.json;*.txt;*.c;*.h;*.yml;*.yaml;*.toml;*.py;*.mjs\0"
        L"All files\0*.*\0\0";
    ZeroMemory(&dialog, sizeof(dialog));
    ZeroMemory(path, sizeof(path));
    if (g_current_path[0] != L'\0') {
        (void)wcsncpy(path, g_current_path,
                      sizeof(path) / sizeof(path[0]) - 1u);
    }
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = (DWORD)(sizeof(path) / sizeof(path[0]));
    dialog.lpstrTitle = L"Open a Kaskad research source";
    dialog.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
                   OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&dialog)) load_document(path);
}

static void browse_repository_root(void)
{
    BROWSEINFOW browser;
    PIDLIST_ABSOLUTE item;
    wchar_t path[KS_ROOT_PATH_CAP];
    if (!confirm_discard_changes()) return;
    ZeroMemory(&browser, sizeof(browser));
    browser.hwndOwner = g_window;
    browser.lpszTitle = L"Choose the local Kaskad repository root";
    browser.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE |
                      BIF_EDITBOX | BIF_VALIDATE;
    item = SHBrowseForFolderW(&browser);
    if (item == NULL) return;
    if (SHGetPathFromIDListW(item, path) &&
        repository_marker_exists(path)) {
        (void)wcsncpy(g_root, path, sizeof(g_root) / sizeof(g_root[0]) - 1u);
        g_root[(sizeof(g_root) / sizeof(g_root[0])) - 1u] = L'\0';
        (void)ks_peer_settings_save(&g_peers);
        if (g_peers.settings_path[0] != L'\0') {
            (void)WritePrivateProfileStringW(L"Workspace", L"RepositoryRoot",
                g_root, g_peers.settings_path);
        }
        update_repo_inventory();
        show_home();
        set_status(L"Local Kaskad workspace selected.");
    } else {
        MessageBoxW(g_window,
            L"The selected folder does not contain docs\\INDEX.md and CMakeLists.txt.",
            L"Kaskad Studio", MB_ICONWARNING | MB_OK);
    }
    CoTaskMemFree(item);
}

static void attach_peer_executable(ks_peer_operation operation)
{
    OPENFILENAMEW dialog;
    wchar_t path[KS_PEER_EXECUTABLE_CAP];
    static const wchar_t filter[] = L"Windows executables\0*.exe\0All files\0*.*\0\0";
    wchar_t *destination = NULL;
    const wchar_t *title = L"Select a trusted peer executable";

    ZeroMemory(&dialog, sizeof(dialog));
    ZeroMemory(path, sizeof(path));
    switch (operation) {
    case KS_PEER_REAPER_VERSION:
        destination = g_peers.reaper_cli;
        title = L"Attach Reaper native C17 tool (reaper-c.exe)";
        break;
    case KS_PEER_PYTYLIKI_PROFILE:
        destination = g_peers.pytyliki_workbench_cli;
        title = L"Attach Pytyliki native Workbench CLI";
        break;
    case KS_PEER_K3_PARSE:
        destination = g_peers.pytyliki_k3_cli;
        title = L"Attach Pytyliki bounded K3 CLI";
        break;
    case KS_PEER_CMAKE_CONFIGURE_NATIVE:
        destination = g_peers.cmake_cli;
        title = L"Attach CMake (cmake.exe)";
        break;
    case KS_PEER_CTEST_STUDIO:
        destination = g_peers.ctest_cli;
        title = L"Attach CTest (ctest.exe)";
        break;
    default:
        return;
    }
    if (destination != NULL && destination[0] != L'\0') {
        (void)wcsncpy(path, destination,
                      sizeof(path) / sizeof(path[0]) - 1u);
    }
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = (DWORD)(sizeof(path) / sizeof(path[0]));
    dialog.lpstrTitle = title;
    dialog.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
                   OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&dialog)) return;
    if (!ks_peer_path_is_executable(path)) {
        MessageBoxW(g_window,
            L"Selected path is not a regular executable file.",
            L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return;
    }
    (void)wcsncpy(destination, path, KS_PEER_EXECUTABLE_CAP - 1u);
    destination[KS_PEER_EXECUTABLE_CAP - 1u] = L'\0';
    if (!ks_peer_settings_save(&g_peers)) {
        set_status(L"Executable selected but peer settings could not be saved.");
    } else {
        set_status(L"Executable attached. No program has been started.");
    }
    update_peer_inspector();
}
static void attach_git_executable(void)
{
    OPENFILENAMEW dialog;
    wchar_t path[KS_PEER_EXECUTABLE_CAP];
    static const wchar_t filter[] =
        L"Git for Windows executable\0git.exe\0All files\0*.*\0\0";

    ZeroMemory(&dialog, sizeof(dialog));
    ZeroMemory(path, sizeof(path));
    if (g_peers.git_cli[0] != L'\0') {
        (void)wcsncpy(path, g_peers.git_cli,
                      sizeof(path) / sizeof(path[0]) - 1u);
    }
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = (DWORD)(sizeof(path) / sizeof(path[0]));
    dialog.lpstrTitle = L"Attach Git for Windows (git.exe)";
    dialog.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
                   OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&dialog)) return;
    if (!ks_peer_path_is_executable(path)) {
        MessageBoxW(g_window, L"Selected Git path is not a regular executable.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return;
    }
    (void)wcsncpy(g_peers.git_cli, path, KS_PEER_EXECUTABLE_CAP - 1u);
    g_peers.git_cli[KS_PEER_EXECUTABLE_CAP - 1u] = L'\0';
    if (!ks_peer_settings_save(&g_peers)) {
        set_status(L"Git selected but peer settings could not be saved.");
    } else {
        set_status(L"Git executable attached. No Git command has been run.");
    }
    update_peer_inspector();
}

static int run_local_native_checks(void)
{
    char report[8192];
    size_t used = 0u;
    size_t count = 0u;
    const fa_item *items = fa_registry_items(&count);
    size_t connected = 0u;
    size_t index;
    size_t documents_ok = 0u;
    const char *required[] = {
        "README.md",
        "docs/INDEX.md",
        "docs/VYUNENKO_THEORY.md",
        "docs/K3_CANONICAL_SYNTAX.md",
        "docs/K3_CLAIM_REGISTRY.json",
        "docs/FORMAL_EPISTEMIC_AND_PROOF_FRAMEWORK.md",
        "docs/DEVELOPMENT_STATUS.md"
    };
    if (g_root[0] == L'\0') {
        set_output_text(L"Select a local Kaskad repository before running checks.");
        return 0;
    }
    char root_utf8[KS_ROOT_PATH_CAP * 4u];
    if (!wide_to_utf8(g_root, root_utf8, (int)sizeof(root_utf8))) {
        (void)strcpy(root_utf8, "(path cannot be represented as UTF-8)");
    }
    report[0] = '\0';
#define KS_APPEND(...) do { \
    if (used < sizeof(report)) { \
        const int n = snprintf(report + used, sizeof(report) - used, __VA_ARGS__); \
        if (n > 0 && (size_t)n < sizeof(report) - used) used += (size_t)n; \
        else used = sizeof(report) - 1u; \
    } \
} while (0)

    KS_APPEND("KASKAD STUDIO / LOCAL NATIVE CHECKS\n");
    KS_APPEND("==================================\n");
    KS_APPEND("Repository: %s\n\n", root_utf8);
    if (fa_registry_validate()) KS_APPEND("[PASS] Native function registry\n");
    else KS_APPEND("[FAIL] Native function registry\n");
    if (kw_catalog_validate()) KS_APPEND("[PASS] Native source catalog\n");
    else KS_APPEND("[FAIL] Native source catalog\n");
    if (ks_studio_catalog_validate()) KS_APPEND("[PASS] Studio workspace catalog\n");
    else KS_APPEND("[FAIL] Studio workspace catalog\n");
    for (index = 0u; index < count; ++index) {
        if (fa_registry_action_available(items[index].id)) ++connected;
    }
    KS_APPEND("[INFO] Function registry entries: %zu\n", count);
    KS_APPEND("[INFO] Connected native C actions: %zu\n", connected);
    for (index = 0u; index < sizeof(required) / sizeof(required[0]); ++index) {
        wchar_t path[KS_ROOT_PATH_CAP * 2u];
        DWORD attributes;
        {
            wchar_t suffix[KS_REPOSITORY_RELATIVE_CAP];
            (void)utf8_to_wide(required[index], suffix,
                               (int)(sizeof(suffix) / sizeof(suffix[0])));
            if (!path_join(path, sizeof(path) / sizeof(path[0]), g_root, suffix)) continue;
        }
        attributes = GetFileAttributesW(path);
        if (attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0u) {
            ++documents_ok;
            KS_APPEND("[PASS] %s\n", required[index]);
        } else {
            KS_APPEND("[MISSING] %s\n", required[index]);
        }
    }
    KS_APPEND("\n[INFO] Required source records present: %zu/%zu\n",
        documents_ok, sizeof(required) / sizeof(required[0]));
    KS_APPEND("[INFO] Reaper parser/runtime and Pytyliki validators are peer services, not replaced by these structural checks.\n");
    KS_APPEND("[INFO] This check does not validate theorem truth or proof correctness.\n");
    set_output_utf8(report);
    set_status(L"Local native checks completed. Results are structural checks only.");
#undef KS_APPEND
    return documents_ok == sizeof(required) / sizeof(required[0]) &&
           fa_registry_validate() && kw_catalog_validate() &&
           ks_studio_catalog_validate();
}

static void set_busy(int busy)
{
    size_t index;
    g_busy = busy;
    for (index = 0u; index < g_button_count; ++index) {
        if (g_buttons[index] != NULL) EnableWindow(g_buttons[index], busy ? FALSE : TRUE);
    }
    if (g_sections != NULL) EnableWindow(g_sections, busy ? FALSE : TRUE);
    if (g_files != NULL) EnableWindow(g_files, busy ? FALSE : TRUE);
    if (g_editor != NULL) EnableWindow(g_editor, busy ? FALSE : TRUE);
    if (g_search_query != NULL) EnableWindow(g_search_query, busy ? FALSE : TRUE);
}

static DWORD WINAPI peer_worker(void *parameter)
{
    ks_peer_job *job = (ks_peer_job *)parameter;
    job->output = (char *)malloc(KS_PEER_OUTPUT_CAP);
    if (job->output == NULL) {
        job->succeeded = 0;
        (void)wcscpy(job->error, L"Not enough memory for peer output.");
    } else {
        job->succeeded = ks_peer_execute(&job->settings, job->operation,
            job->argument_one[0] != L'\0' ? job->argument_one : NULL,
            job->argument_two[0] != L'\0' ? job->argument_two : NULL,
            job->output, KS_PEER_OUTPUT_CAP, &job->exit_code,
            job->error, sizeof(job->error) / sizeof(job->error[0]));
    }
    if (!PostMessageW(job->window, WM_APP_PEER_DONE, 0, (LPARAM)job)) {
        free(job->output);
        free(job);
    }
    return 0u;
}

static void start_peer_job(ks_peer_operation operation,
                           const wchar_t *argument_one,
                           const wchar_t *argument_two,
                           const wchar_t *label)
{
    ks_peer_job *job;
    HANDLE thread;
    if (g_busy) return;
    job = (ks_peer_job *)calloc(1u, sizeof(*job));
    if (job == NULL) {
        set_status(L"Could not allocate a peer operation record.");
        return;
    }
    job->window = g_window;
    job->settings = g_peers;
    (void)wcsncpy(job->settings.repository_root, g_root,
        sizeof(job->settings.repository_root) /
        sizeof(job->settings.repository_root[0]) - 1u);
    job->settings.repository_root[
        sizeof(job->settings.repository_root) /
        sizeof(job->settings.repository_root[0]) - 1u] = L'\0';
    job->operation = operation;
    if (argument_one != NULL) {
        (void)wcsncpy(job->argument_one, argument_one,
                      sizeof(job->argument_one) / sizeof(job->argument_one[0]) - 1u);
    }
    if (argument_two != NULL) {
        (void)wcsncpy(job->argument_two, argument_two,
                      sizeof(job->argument_two) / sizeof(job->argument_two[0]) - 1u);
    }
    thread = CreateThread(NULL, 0u, peer_worker, job, 0u, NULL);
    if (thread == NULL) {
        free(job);
        set_status(L"Could not start the peer worker thread.");
        return;
    }
    CloseHandle(thread);
    set_busy(1);
    {
        wchar_t status[256];
        (void)swprintf(status, sizeof(status) / sizeof(status[0]),
                       L"Running %ls asynchronously...", label);
        set_status(status);
    }
}

static DWORD WINAPI search_worker(void *parameter)
{
    ks_search_job *job = (ks_search_job *)parameter;
    job->hits = (kaskad_search_hit *)calloc(KS_MAX_HITS, sizeof(*job->hits));
    if (job->hits == NULL) {
        job->succeeded = 0;
        (void)strcpy(job->error, "Not enough memory for repository search results.");
    } else {
        job->succeeded = ks_repository_search(job->files, job->file_count,
            job->query, job->hits, KS_MAX_HITS, &job->result,
            job->error, sizeof(job->error));
    }
    if (!PostMessageW(job->window, WM_APP_SEARCH_DONE, 0, (LPARAM)job)) {
        free(job->hits);
        free(job);
    }
    return 0u;
}

static void start_repository_search(void)
{
    wchar_t query_wide[KASKAD_SEARCH_QUERY_CAP];
    char query[KASKAD_SEARCH_QUERY_CAP];
    ks_search_job *job;
    HANDLE thread;
    if (g_busy || g_repo_file_count == 0u) return;
    ZeroMemory(query_wide, sizeof(query_wide));
    GetWindowTextW(g_search_query, query_wide,
        (int)(sizeof(query_wide) / sizeof(query_wide[0])));
    if (!wide_to_utf8(query_wide, query, (int)sizeof(query)) || query[0] == '\0') {
        set_status(L"Search requires a non-empty query of at most 256 UTF-8 bytes.");
        return;
    }
    job = (ks_search_job *)calloc(1u, sizeof(*job));
    if (job == NULL) {
        set_status(L"Could not allocate repository search job.");
        return;
    }
    job->window = g_window;
    job->files = g_repo_files;
    job->file_count = g_repo_file_count;
    (void)strncpy(job->query, query, sizeof(job->query) - 1u);
    thread = CreateThread(NULL, 0u, search_worker, job, 0u, NULL);
    if (thread == NULL) {
        free(job);
        set_status(L"Could not start repository search.");
        return;
    }
    CloseHandle(thread);
    set_busy(1);
    set_status(L"Searching the local repository with the native C11 search engine...");
}

static void show_search_result(ks_search_job *job)
{
    char *report;
    size_t capacity = 64u * 1024u;
    size_t used = 0u;
    size_t index;
    report = (char *)calloc(capacity, 1u);
    if (report == NULL) {
        set_status(L"Search completed, but output could not be allocated.");
        return;
    }
    if (!job->succeeded) {
        (void)snprintf(report, capacity, "REPOSITORY SEARCH FAILED\n%s", job->error);
    } else {
        (void)snprintf(report, capacity,
            "KASKAD STUDIO / REPOSITORY SEARCH\n"
            "================================\n"
            "Query: %s\n"
            "Files scanned: %zu\n"
            "Files skipped: %zu\n"
            "Matches: %zu\n"
            "Stored hits: %zu\n"
            "Truncated: %s\n\n",
            job->query, job->result.files_scanned, job->result.files_skipped,
            job->result.total_hits, job->result.stored_hits,
            job->result.truncated ? "yes" : "no");
        used = strlen(report);
        for (index = 0u; index < job->result.stored_hits && index < 48u; ++index) {
            const int written = snprintf(report + used, capacity - used,
                "%s:%llu\n  %s\n\n",
                job->hits[index].path,
                (unsigned long long)job->hits[index].line_number,
                job->hits[index].snippet);
            if (written <= 0 || (size_t)written >= capacity - used) break;
            used += (size_t)written;
        }
        if (job->result.total_hits > 48u) {
            const size_t remaining = capacity - used;
            if (remaining > 96u) {
                (void)snprintf(report + used, remaining,
                    "Additional hits omitted from the display. The file/line search is bounded.\n");
            }
        }
    }
    set_output_utf8(report);
    free(report);
    if (job->succeeded) {
        wchar_t status[256];
        (void)swprintf(status, sizeof(status) / sizeof(status[0]),
            L"Search complete: %zu matches across %zu files.",
            job->result.total_hits, job->result.files_scanned);
        set_status(status);
    } else {
        set_status(L"Repository search failed.");
    }
}

static void handle_peer_done(ks_peer_job *job)
{
    char *report;
    const size_t cap = KS_PEER_OUTPUT_CAP + 1024u;
    if (job == NULL) return;
    report = (char *)calloc(cap, 1u);
    if (report != NULL) {
        if (job->succeeded) {
            (void)snprintf(report, cap,
                "KASKAD STUDIO / PEER OPERATION\n"
                "=============================\n"
                "Process started: yes\n"
                "Exit code: %d\n"
                "Output:\n%s",
                job->exit_code, job->output != NULL ? job->output : "");
        } else {
            char error_utf8[1024] = { 0 };
            if (job->error[0] != L'\0') {
                (void)WideCharToMultiByte(CP_UTF8, 0, job->error, -1,
                    error_utf8, (int)sizeof(error_utf8), NULL, NULL);
            }
            (void)snprintf(report, cap,
                "PEER OPERATION FAILED\n%s\n"
                "No other process or source file was modified.\n",
                error_utf8);
        }
        set_output_utf8(report);
        free(report);
    }
    if (job->succeeded) {
        wchar_t status[128];
        (void)swprintf(status, sizeof(status) / sizeof(status[0]),
            L"Peer operation finished with exit code %d.", job->exit_code);
        set_status(status);
    } else {
        set_status(L"Peer operation failed. Inspect the Output panel.");
    }
    free(job->output);
    free(job);
    set_busy(0);
    refresh_file_inspector();
}

static void handle_search_done(ks_search_job *job)
{
    if (job == NULL) return;
    show_search_result(job);
    free(job->hits);
    free(job);
    set_busy(0);
}

enum {
    KS_GIT_MENU_ATTACH = 1601,
    KS_GIT_MENU_STATUS,
    KS_GIT_MENU_DIFF,
    KS_GIT_MENU_STAGED_DIFF,
    KS_GIT_MENU_LOG,
    KS_GIT_MENU_BRANCHES,
    KS_GIT_MENU_STAGE,
    KS_GIT_MENU_UNSTAGE,
    KS_GIT_MENU_COMMIT,
    KS_GIT_MENU_BRANCH_CREATE,
    KS_GIT_MENU_BRANCH_SWITCH,
    KS_GIT_MENU_FETCH,
    KS_GIT_MENU_PULL,
    KS_GIT_MENU_PUSH
};

static int get_git_text_argument(wchar_t *value, size_t capacity,
                                 const wchar_t *purpose)
{
    if (value == NULL || capacity == 0u) return 0;
    value[0] = L'\0';
    GetWindowTextW(g_search_query, value, (int)capacity);
    if (value[0] == L'\0') {
        wchar_t message[256];
        (void)swprintf(message, sizeof(message) / sizeof(message[0]),
                       L"Enter %ls in the Search / Git input field first.", purpose);
        set_status(message);
        return 0;
    }
    return 1;
}

static void run_git_menu_action(UINT command)
{
    wchar_t argument[KS_GIT_ARGUMENT_CAP];
    const wchar_t *label = L"Git";
    ks_peer_operation operation;
    int needs_argument = 0;
    int needs_current_file = 0;

    if (command == KS_GIT_MENU_ATTACH) {
        attach_git_executable();
        return;
    }
    if (!ks_peer_path_is_executable(g_peers.git_cli)) {
        set_status(L"Attach git.exe from Git for Windows before using Git operations.");
        update_peer_inspector();
        return;
    }
    if (g_root[0] == L'\0') {
        set_status(L"Select the local Kaskad repository before using Git operations.");
        return;
    }

    switch (command) {
    case KS_GIT_MENU_STATUS:
        operation = KS_PEER_GIT_STATUS; label = L"Git status"; break;
    case KS_GIT_MENU_DIFF:
        operation = KS_PEER_GIT_DIFF; label = L"Git working-tree diff"; break;
    case KS_GIT_MENU_STAGED_DIFF:
        operation = KS_PEER_GIT_STAGED_DIFF; label = L"Git staged diff"; break;
    case KS_GIT_MENU_LOG:
        operation = KS_PEER_GIT_LOG; label = L"Git recent history"; break;
    case KS_GIT_MENU_BRANCHES:
        operation = KS_PEER_GIT_BRANCHES; label = L"Git branches"; break;
    case KS_GIT_MENU_STAGE:
        operation = KS_PEER_GIT_STAGE; label = L"Git stage current file";
        needs_current_file = 1; break;
    case KS_GIT_MENU_UNSTAGE:
        operation = KS_PEER_GIT_UNSTAGE; label = L"Git unstage current file";
        needs_current_file = 1; break;
    case KS_GIT_MENU_COMMIT:
        operation = KS_PEER_GIT_COMMIT; label = L"Git commit staged changes";
        needs_argument = 1; break;
    case KS_GIT_MENU_BRANCH_CREATE:
        operation = KS_PEER_GIT_BRANCH_CREATE; label = L"Git create branch";
        needs_argument = 1; break;
    case KS_GIT_MENU_BRANCH_SWITCH:
        operation = KS_PEER_GIT_BRANCH_SWITCH; label = L"Git switch branch";
        needs_argument = 1; break;
    case KS_GIT_MENU_FETCH:
        operation = KS_PEER_GIT_FETCH; label = L"Git fetch"; break;
    case KS_GIT_MENU_PULL:
        operation = KS_PEER_GIT_PULL; label = L"Git fast-forward pull"; break;
    case KS_GIT_MENU_PUSH:
        operation = KS_PEER_GIT_PUSH; label = L"Git push"; break;
    default:
        return;
    }

    argument[0] = L'\0';
    if (needs_current_file) {
        if (g_current_relative[0] == L'\0') {
            set_status(L"Open a repository-owned file before staging or unstaging it.");
            return;
        }
        (void)wcsncpy(argument, g_current_relative,
                      sizeof(argument) / sizeof(argument[0]) - 1u);
        {
            wchar_t *separator;
            for (separator = argument; *separator != L'\0'; ++separator) {
                if (*separator == L'\\') *separator = L'/';
            }
        }
    } else if (needs_argument) {
        if (!get_git_text_argument(argument, sizeof(argument) / sizeof(argument[0]),
                command == KS_GIT_MENU_COMMIT ? L"a commit message" : L"a branch name")) {
            return;
        }
    }

    if (command == KS_GIT_MENU_COMMIT &&
        MessageBoxW(g_window,
            L"Commit the currently staged changes using the message in the Git input field?\r\n\r\n"
            L"Git hooks configured in this repository may run as part of the commit.",
            L"Kaskad Studio / Git", MB_ICONWARNING | MB_YESNO) != IDYES) return;

    if (command == KS_GIT_MENU_FETCH ||
        command == KS_GIT_MENU_PULL ||
        command == KS_GIT_MENU_PUSH) {
        const wchar_t *question =
            command == KS_GIT_MENU_FETCH
                ? L"Fetch and prune remote tracking references? This uses your configured Git remote."
                : command == KS_GIT_MENU_PULL
                    ? L"Pull with --ff-only? This may update the working tree and will refuse non-fast-forward merges."
                    : L"Push the current branch to its configured remote?";
        if (MessageBoxW(g_window, question, L"Kaskad Studio / Git",
                        MB_ICONWARNING | MB_YESNO) != IDYES) return;
    }

    start_peer_job(operation,
        argument[0] != L'\0' ? argument : NULL, NULL, label);
}

static void show_git_menu(HWND anchor)
{
    HMENU menu = CreatePopupMenu();
    POINT point;
    UINT selected;
    if (menu == NULL) {
        set_status(L"Could not create the native Git menu.");
        return;
    }
#define KS_GIT_ITEM(id, label) (void)AppendMenuW(menu, MF_STRING, id, label)
    KS_GIT_ITEM(KS_GIT_MENU_ATTACH, L"Attach git.exe…");
    (void)AppendMenuW(menu, MF_SEPARATOR, 0u, NULL);
    KS_GIT_ITEM(KS_GIT_MENU_STATUS, L"Status");
    KS_GIT_ITEM(KS_GIT_MENU_DIFF, L"Working-tree diff");
    KS_GIT_ITEM(KS_GIT_MENU_STAGED_DIFF, L"Staged diff");
    KS_GIT_ITEM(KS_GIT_MENU_LOG, L"Recent history");
    KS_GIT_ITEM(KS_GIT_MENU_BRANCHES, L"Branches");
    (void)AppendMenuW(menu, MF_SEPARATOR, 0u, NULL);
    KS_GIT_ITEM(KS_GIT_MENU_STAGE, L"Stage current file");
    KS_GIT_ITEM(KS_GIT_MENU_UNSTAGE, L"Unstage current file");
    KS_GIT_ITEM(KS_GIT_MENU_COMMIT, L"Commit staged changes");
    (void)AppendMenuW(menu, MF_SEPARATOR, 0u, NULL);
    KS_GIT_ITEM(KS_GIT_MENU_BRANCH_CREATE, L"Create branch (input field)");
    KS_GIT_ITEM(KS_GIT_MENU_BRANCH_SWITCH, L"Switch branch (input field)");
    (void)AppendMenuW(menu, MF_SEPARATOR, 0u, NULL);
    KS_GIT_ITEM(KS_GIT_MENU_FETCH, L"Fetch / prune");
    KS_GIT_ITEM(KS_GIT_MENU_PULL, L"Pull (fast-forward only)");
    KS_GIT_ITEM(KS_GIT_MENU_PUSH, L"Push");
#undef KS_GIT_ITEM
    if (!GetCursorPos(&point)) {
        RECT bounds;
        GetWindowRect(anchor, &bounds);
        point.x = bounds.left;
        point.y = bounds.bottom;
    }
    selected = TrackPopupMenu(menu,
        TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTALIGN | TPM_TOPALIGN,
        point.x, point.y, 0, g_window, NULL);
    DestroyMenu(menu);
    if (selected != 0u) run_git_menu_action(selected);
}

enum {
    KS_BUILD_MENU_ATTACH_CMAKE = 1701,
    KS_BUILD_MENU_ATTACH_CTEST,
    KS_BUILD_MENU_CONFIGURE,
    KS_BUILD_MENU_BUILD,
    KS_BUILD_MENU_BUILD_ALL,
    KS_BUILD_MENU_TEST,
    KS_BUILD_MENU_TEST_ALL
};

static void run_build_menu_action(UINT command)
{
    if (command == KS_BUILD_MENU_ATTACH_CMAKE) {
        attach_peer_executable(KS_PEER_CMAKE_CONFIGURE_NATIVE);
        return;
    }
    if (command == KS_BUILD_MENU_ATTACH_CTEST) {
        attach_peer_executable(KS_PEER_CTEST_STUDIO);
        return;
    }
    if (g_root[0] == L'\0') {
        set_status(L"Select the local Kaskad repository before building or testing.");
        return;
    }
    if (command == KS_BUILD_MENU_CONFIGURE) {
        if (!ks_peer_path_is_executable(g_peers.cmake_cli)) {
            set_status(L"Attach cmake.exe first.");
            return;
        }
        start_peer_job(KS_PEER_CMAKE_CONFIGURE_NATIVE, NULL, NULL,
                       L"CMake configure (Windows x64)");
    } else if (command == KS_BUILD_MENU_BUILD) {
        if (!ks_peer_path_is_executable(g_peers.cmake_cli)) {
            set_status(L"Attach cmake.exe first.");
            return;
        }
        start_peer_job(KS_PEER_CMAKE_BUILD_STUDIO, NULL, NULL,
                       L"Build Kaskad Studio");
    } else if (command == KS_BUILD_MENU_BUILD_ALL) {
        if (!ks_peer_path_is_executable(g_peers.cmake_cli)) {
            set_status(L"Attach cmake.exe first.");
            return;
        }
        start_peer_job(KS_PEER_CMAKE_BUILD_ALL_NATIVE, NULL, NULL,
                       L"Build all native Kaskad targets");
    } else if (command == KS_BUILD_MENU_TEST) {
        if (!ks_peer_path_is_executable(g_peers.ctest_cli)) {
            set_status(L"Attach ctest.exe first.");
            return;
        }
        start_peer_job(KS_PEER_CTEST_STUDIO, NULL, NULL,
                       L"CTest Studio suite");
    } else if (command == KS_BUILD_MENU_TEST_ALL) {
        if (!ks_peer_path_is_executable(g_peers.ctest_cli)) {
            set_status(L"Attach ctest.exe first.");
            return;
        }
        start_peer_job(KS_PEER_CTEST_ALL_NATIVE, NULL, NULL,
                       L"CTest all native repository suites");
    }
}

static void show_build_menu(HWND anchor)
{
    HMENU menu = CreatePopupMenu();
    POINT point;
    UINT selected;
    if (menu == NULL) {
        set_status(L"Could not create the native Build / Test menu.");
        return;
    }
#define KS_BUILD_ITEM(id, label) (void)AppendMenuW(menu, MF_STRING, id, label)
    KS_BUILD_ITEM(KS_BUILD_MENU_ATTACH_CMAKE, L"Attach cmake.exe…");
    KS_BUILD_ITEM(KS_BUILD_MENU_ATTACH_CTEST, L"Attach ctest.exe…");
    (void)AppendMenuW(menu, MF_SEPARATOR, 0u, NULL);
    KS_BUILD_ITEM(KS_BUILD_MENU_CONFIGURE, L"Configure native x64 build");
    KS_BUILD_ITEM(KS_BUILD_MENU_BUILD, L"Build Kaskad Studio");
    KS_BUILD_ITEM(KS_BUILD_MENU_BUILD_ALL, L"Build all native repository targets");
    (void)AppendMenuW(menu, MF_SEPARATOR, 0u, NULL);
    KS_BUILD_ITEM(KS_BUILD_MENU_TEST, L"Run Studio CTest suite");
    KS_BUILD_ITEM(KS_BUILD_MENU_TEST_ALL, L"Run all native CTest suites");
#undef KS_BUILD_ITEM
    if (!GetCursorPos(&point)) {
        RECT bounds;
        GetWindowRect(anchor, &bounds);
        point.x = bounds.left;
        point.y = bounds.bottom;
    }
    selected = TrackPopupMenu(menu,
        TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTALIGN | TPM_TOPALIGN,
        point.x, point.y, 0, g_window, NULL);
    DestroyMenu(menu);
    if (selected != 0u) run_build_menu_action(selected);
}

static void update_peer_inspector(void)
{
    wchar_t report[6144];
    (void)swprintf(report, sizeof(report) / sizeof(report[0]),
        L"PEER SERVICES / EXECUTABLE ADAPTERS\r\n\r\n"
        L"REAPER / C17 NATIVE TOOL\r\n%ls\r\n"
        L"Operations: version, capabilities, tokens, bounded scalar i64 evaluation\r\n\r\n"
        L"PYTYLIKI / C11 WORKBENCH CLI\r\n%ls\r\n"
        L"Operations: read-only processor profile, bounded measurement suite x3\r\n\r\n"
        L"PYTYLIKI / BOUNDED K3 CLI\r\n%ls\r\n"
        L"Operations: strict parse, format, add, subtract, multiply\r\n\r\n"
        L"GIT / LOCAL REPOSITORY WORKFLOW\r\n%ls\r\n"
        L"Operations: status, working/staged diff, log, branches, stage, unstage, commit, fetch, pull, push\r\n\r\n"
        L"CMAKE / BUILD TOOL\r\n%ls\r\n"
        L"CTest / TEST RUNNER\r\n%ls\r\n\r\n"
        L"SECURITY\r\n"
        L"Executables are selected explicitly. Commands are fixed allowlisted argument vectors.\r\n"
        L"No shell, PATH search, automatic download, source execution or hidden network call.\r\n\r\n"
        L"BOUNDARIES\r\n"
        L"Reaper C17 tool is not full .rpr program execution.\r\n"
        L"Pytyliki K3 CLI is signed-int64 only; it is not arbitrary precision.\r\n"
        L"Pytyliki measurements are host evidence, not mathematical proofs.\r\n"
        L"Git fetch/pull/push use the configured remote and require confirmation.\r\n"
        L"CMake configures/builds the Windows x64 native target; CTest runs the Studio C11 contract tests.",
        ks_peer_path_is_executable(g_peers.reaper_cli)
            ? g_peers.reaper_cli : L"NOT LINKED",
        ks_peer_path_is_executable(g_peers.pytyliki_workbench_cli)
            ? g_peers.pytyliki_workbench_cli : L"NOT LINKED",
        ks_peer_path_is_executable(g_peers.pytyliki_k3_cli)
            ? g_peers.pytyliki_k3_cli : L"NOT LINKED",
        ks_peer_path_is_executable(g_peers.git_cli)
            ? g_peers.git_cli : L"NOT LINKED",
        ks_peer_path_is_executable(g_peers.cmake_cli)
            ? g_peers.cmake_cli : L"NOT LINKED",
        ks_peer_path_is_executable(g_peers.ctest_cli)
            ? g_peers.ctest_cli : L"NOT LINKED");
    SetWindowTextW(g_inspector, report);
}

static void show_native_function_catalog(void)
{
    char report[32768];
    size_t count;
    size_t index;
    size_t used = 0u;
    size_t connected = 0u;
    const fa_item *items = fa_registry_items(&count);

    report[0] = '\0';
#define KS_FUNCTION_APPEND(...) do { \
    if (used < sizeof(report)) { \
        const int written = snprintf(report + used, sizeof(report) - used, __VA_ARGS__); \
        if (written > 0 && (size_t)written < sizeof(report) - used) used += (size_t)written; \
        else used = sizeof(report) - 1u; \
    } \
} while (0)
    KS_FUNCTION_APPEND("KASKAD / NATIVE FUNCTION REGISTRY\n");
    KS_FUNCTION_APPEND("=================================\n\n");
    KS_FUNCTION_APPEND("This screen reads fa_registry_items() and fa_registry_action_available().\n");
    KS_FUNCTION_APPEND("Actions are runnable only when the existing C handler is connected.\n\n");
    for (index = 0u; index < count; ++index) {
        const int available = fa_registry_action_available(items[index].id);
        if (available) ++connected;
        KS_FUNCTION_APPEND("%s\n", items[index].name);
        KS_FUNCTION_APPEND("  ID: %s\n", items[index].id);
        KS_FUNCTION_APPEND("  Area: %s\n", items[index].area);
        KS_FUNCTION_APPEND("  Maturity: %s\n", fa_status_name(items[index].status));
        KS_FUNCTION_APPEND("  Route: %s\n", fa_route_name(items[index].route));
        KS_FUNCTION_APPEND("  Native C action: %s\n",
                           available ? "CONNECTED" : "NOT CONNECTED");
        KS_FUNCTION_APPEND("  Entry: %s\n", items[index].entry_point);
        KS_FUNCTION_APPEND("  Boundary: %s\n\n", items[index].boundary);
    }
    KS_FUNCTION_APPEND("SUMMARY\n");
    KS_FUNCTION_APPEND("Entries: %zu\n", count);
    KS_FUNCTION_APPEND("Connected C actions: %zu\n\n", connected);
    KS_FUNCTION_APPEND("Only connected actions can be dispatched. Host-only and planned entries are informational.\n");
    KS_FUNCTION_APPEND("The registry is not a claim graph, proof checker or complete mathematical runtime.\n");
    set_control_utf8(g_editor, report);
#undef KS_FUNCTION_APPEND
    g_current_path[0] = L'\0';
    g_current_relative[0] = L'\0';
    SendMessageW(g_editor, EM_SETMODIFY, FALSE, 0);
    g_dirty = 0;
    SetWindowTextW(g_path_label, L"KASKAD STUDIO / NATIVE FUNCTION REGISTRY");
    SetWindowTextW(g_output,
        L"Registry loaded from native/function_access. Search and source navigation remain available.");
    SetWindowTextW(g_inspector,
        L"NATIVE FUNCTION INSPECTOR\r\n\r\n"
        L"API: fa_registry_items()\r\n"
        L"Availability: fa_registry_action_available(id)\r\n"
        L"Dispatch: fa_registry_execute(id, request, output, capacity)\r\n\r\n"
        L"Connected operation: document-search\r\n"
        L"Search core: kaskad_search_file()\r\n"
        L"Scope: one explicitly selected file through the existing C action.\r\n\r\n"
        L"Other catalogue rows are not executable until a real native C handler exists.");
    refresh_file_inspector();
}

static void select_section(ks_section_id section)
{
    const ks_section *info = ks_studio_section_find(section);
    if (info == NULL) return;
    if (g_dirty && !confirm_discard_changes()) return;
    g_selected_section = section;
    refresh_file_list();
    if (section == KS_SECTION_HOME) {
        show_home();
        return;
    }
    if (section == KS_SECTION_NATIVE) {
        show_native_function_catalog();
        return;
    }
    if (section == KS_SECTION_PEERS) {
        update_peer_inspector();
        SetWindowTextW(g_editor,
            L"KASKAD STUDIO / PEER SERVICES\r\n\r\n"
            L"Attach the native CLI executable from each trusted local checkout.\r\n"
            L"Reaper provides the bounded C17 native source tool.\r\n"
            L"Pytyliki provides a C11 processor profile, bounded measurements and strict K3 int64 operations.\r\n"
            L"CMake configures/builds the native target; CTest runs the Studio C11 tests.\r\n\r\n"
            L"Select a peer action in the Inspector area, or use the action menus to run it.\r\n"
            L"Commands run on worker threads and return captured output to this panel.");
        g_current_path[0] = L'\0';
        g_current_relative[0] = L'\0';
        SendMessageW(g_editor, EM_SETMODIFY, FALSE, 0);
        g_dirty = 0;
        SetWindowTextW(g_path_label, L"KASKAD STUDIO / PEER SERVICES");
        return;
    }
    {
        wchar_t description[512];
        (void)utf8_to_wide(info->description, description,
                           (int)(sizeof(description) / sizeof(description[0])));
        SetWindowTextW(g_inspector, description);
    }
    if (g_visible_count != 0u) {
        SendMessageW(g_files, LB_SETCURSEL, 0, 0);
        open_selected_file();
    } else {
        wchar_t note[1024];
        (void)swprintf(note, sizeof(note) / sizeof(note[0]),
            L"WORKSPACE: %ls\r\n\r\n"
            L"No source files were found for this section in the current scan.\r\n"
            L"Refresh the repository inventory or check the selected repository root.",
            g_section_labels[section]);
        SetWindowTextW(g_editor, note);
        g_current_path[0] = L'\0';
        g_current_relative[0] = L'\0';
        SendMessageW(g_editor, EM_SETMODIFY, FALSE, 0);
        g_dirty = 0;
        SetWindowTextW(g_path_label, g_section_labels[section]);
    }
}

static HWND create_control(const wchar_t *class_name,
                           const wchar_t *text,
                           DWORD style,
                           DWORD extended_style,
                           int control_id)
{
    return CreateWindowExW(extended_style, class_name, text, style,
        0, 0, 10, 10, g_window, (HMENU)(INT_PTR)control_id,
        GetModuleHandleW(NULL), NULL);
}

static void apply_font(HWND control, HFONT font)
{
    if (control != NULL && font != NULL) {
        SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
    }
}

static HWND create_toolbar_button(const wchar_t *text, int id)
{
    HWND button = create_control(L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0, id);
    if (button != NULL && g_button_count <
        sizeof(g_buttons) / sizeof(g_buttons[0])) {
        g_buttons[g_button_count++] = button;
    }
    apply_font(button, g_ui_font);
    return button;
}

static void populate_sections(void)
{
    size_t count;
    size_t index;
    const ks_section *sections = ks_studio_sections(&count);
    SendMessageW(g_sections, LB_RESETCONTENT, 0, 0);
    for (index = 0u; index < count; ++index) {
        LRESULT row = SendMessageW(g_sections, LB_ADDSTRING, 0,
                                   (LPARAM)g_section_labels[index]);
        if (row != LB_ERR && row != LB_ERRSPACE) {
            SendMessageW(g_sections, LB_SETITEMDATA, (WPARAM)row,
                         (LPARAM)sections[index].id);
        }
    }
    SendMessageW(g_sections, LB_SETCURSEL, (WPARAM)KS_SECTION_HOME, 0);
}

static void open_k3_operation(void)
{
    wchar_t left[256];
    wchar_t right[256];
    const LRESULT selected = SendMessageW(g_k3_operation, CB_GETCURSEL, 0, 0);
    ks_peer_operation operation;

    ZeroMemory(left, sizeof(left));
    ZeroMemory(right, sizeof(right));
    GetWindowTextW(g_k3_left, left, (int)(sizeof(left) / sizeof(left[0])));
    GetWindowTextW(g_k3_right, right, (int)(sizeof(right) / sizeof(right[0])));
    if (selected == 0) operation = KS_PEER_K3_PARSE;
    else if (selected == 1) operation = KS_PEER_K3_FORMAT;
    else if (selected == 2) operation = KS_PEER_K3_ADD;
    else if (selected == 3) operation = KS_PEER_K3_SUBTRACT;
    else operation = KS_PEER_K3_MULTIPLY;

    if ((operation == KS_PEER_K3_ADD ||
         operation == KS_PEER_K3_SUBTRACT ||
         operation == KS_PEER_K3_MULTIPLY) &&
        (left[0] == L'\0' || right[0] == L'\0')) {
        set_status(L"Enter two canonical K3 words for arithmetic.");
        return;
    }
    if (left[0] == L'\0') {
        set_status(L"Enter a K3 word or decimal integer.");
        return;
    }
    error[0] = L'\0';
    start_peer_job(operation, left,
        (operation == KS_PEER_K3_ADD ||
         operation == KS_PEER_K3_SUBTRACT ||
         operation == KS_PEER_K3_MULTIPLY) ? right : NULL,
        L"Pytyliki K3");
}

static void apply_reaper_tokens(void)
{
    if (g_current_path[0] == L'\0') {
        set_status(L"Open a source file before requesting Reaper token inspection.");
        return;
    }
    start_peer_job(KS_PEER_REAPER_TOKENS, g_current_path, NULL,
                   L"Reaper token inspection");
}

static void apply_reaper_eval(void)
{
    const wchar_t *extension;
    if (g_current_path[0] == L'\0') {
        set_status(L"Open a Reaper expression source file first.");
        return;
    }
    extension = wcsrchr(g_current_path, L'.');
    if (extension == NULL || _wcsicmp(extension, L".rpr") != 0) {
        set_status(L"Reaper native scalar evaluation expects a .rpr source file.");
        return;
    }
    if (MessageBoxW(g_window,
        L"The Reaper native tool evaluates only its bounded scalar i64 expression subset.\r\n"
        L"This is not a full .rpr program check or execution.\r\n\r\n"
        L"Run the native scalar evaluator on the current file?",
        L"Reaper native C17 boundary", MB_ICONINFORMATION | MB_YESNO) != IDYES) return;
    start_peer_job(KS_PEER_REAPER_EVAL_I64, g_current_path, NULL,
                   L"Reaper scalar i64 evaluation");
}

static void update_line_column_status(void)
{
    DWORD selection_start = 0u;
    DWORD selection_end = 0u;
    LONG position;
    LRESULT line;
    LRESULT line_start;
    wchar_t status[256];
    int column;

    SendMessageW(g_editor, EM_GETSEL,
                 (WPARAM)&selection_start, (LPARAM)&selection_end);
    position = (LONG)selection_start;
    line = SendMessageW(g_editor, EM_LINEFROMCHAR, (WPARAM)position, 0);
    line_start = SendMessageW(g_editor, EM_LINEINDEX, (WPARAM)line, 0);
    column = position >= line_start
        ? (int)(position - (LONG)line_start + 1L) : 1;
    (void)selection_end;
    (void)line;
    (void)swprintf(status, sizeof(status) / sizeof(status[0]),
        L"Line %ld  Column %d  |  %zu indexed files  |  %ls",
        (long)(line + 1), column, g_repo_file_count,
        g_dirty ? L"MODIFIED" : L"READY");
    set_status(status);
}

static void layout_controls(HWND window)
{
    RECT client;
    const int margin = scale_for_dpi(window, 16);
    const int gap = scale_for_dpi(window, 10);
    const int header_height = scale_for_dpi(window, 54);
    const int top_button_y = scale_for_dpi(window, 62);
    const int top_button_height = scale_for_dpi(window, 34);
    const int footer_height = scale_for_dpi(window, 28);
    int width;
    int height;
    int left_width = scale_for_dpi(window, 164);
    int files_width = scale_for_dpi(window, 270);
    int inspector_width = scale_for_dpi(window, 286);
    int nav_x = margin;
    int file_x;
    int editor_x;
    int inspector_x;
    int editor_width;
    int bottom;
    int work_y = header_height + scale_for_dpi(window, 48);
    int output_height = scale_for_dpi(window, 164);
    int document_top;
    int output_top;
    int top_x;
    int button_gap = scale_for_dpi(window, 7);
    int right_inner_width;
    int half_width;

    if (window == NULL) return;
    GetClientRect(window, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    if (width <= scale_for_dpi(window, 960) ||
        height <= scale_for_dpi(window, 560)) return;

    if (width < scale_for_dpi(window, 1440)) {
        left_width = scale_for_dpi(window, 142);
        files_width = scale_for_dpi(window, 230);
        inspector_width = 0;
    }

    file_x = nav_x + left_width + gap;
    editor_x = file_x + files_width + gap;
    inspector_x = width - margin - inspector_width;
    editor_width = (inspector_width > 0)
        ? inspector_x - gap - editor_x
        : width - margin - editor_x;

    if (inspector_width > 0 &&
        editor_width < scale_for_dpi(window, 410)) {
        inspector_width = 0;
        inspector_x = width - margin;
        editor_width = inspector_x - gap - editor_x;
    }
    if (editor_width < scale_for_dpi(window, 300)) return;

    /* The global command row stays visible at every supported width. */
    top_x = margin;
    MoveWindow(g_buttons[0], top_x, top_button_y,
               scale_for_dpi(window, 70), top_button_height, TRUE);
    top_x += scale_for_dpi(window, 70) + button_gap;
    MoveWindow(g_buttons[1], top_x, top_button_y,
               scale_for_dpi(window, 68), top_button_height, TRUE);
    top_x += scale_for_dpi(window, 68) + button_gap;
    MoveWindow(g_buttons[2], top_x, top_button_y,
               scale_for_dpi(window, 88), top_button_height, TRUE);
    top_x += scale_for_dpi(window, 88) + button_gap;
    MoveWindow(g_buttons[4], top_x, top_button_y,
               scale_for_dpi(window, 82), top_button_height, TRUE);
    top_x += scale_for_dpi(window, 82) + button_gap;
    MoveWindow(g_buttons[5], top_x, top_button_y,
               scale_for_dpi(window, 124), top_button_height, TRUE);
    top_x += scale_for_dpi(window, 124) + button_gap;
    MoveWindow(g_buttons[6], top_x, top_button_y,
               scale_for_dpi(window, 112), top_button_height, TRUE);
    top_x += scale_for_dpi(window, 112) + button_gap;
    MoveWindow(g_buttons[17], top_x, top_button_y,
               scale_for_dpi(window, 90), top_button_height, TRUE);
    top_x += scale_for_dpi(window, 90) + button_gap;
    MoveWindow(g_buttons[18], top_x, top_button_y,
               scale_for_dpi(window, 116), top_button_height, TRUE);

    bottom = height - footer_height - margin;
    MoveWindow(g_nav_label, nav_x, work_y, left_width, scale_for_dpi(window, 22), TRUE);
    MoveWindow(g_sections, nav_x, work_y + scale_for_dpi(window, 26),
        left_width, bottom - (work_y + scale_for_dpi(window, 26)), TRUE);

    MoveWindow(g_files_label, file_x, work_y, files_width, scale_for_dpi(window, 22), TRUE);
    MoveWindow(g_files, file_x, work_y + scale_for_dpi(window, 26),
        files_width, bottom - (work_y + scale_for_dpi(window, 26)), TRUE);

    MoveWindow(g_editor_label, editor_x, work_y, editor_width,
               scale_for_dpi(window, 22), TRUE);
    MoveWindow(g_path_label, editor_x, work_y + scale_for_dpi(window, 24),
               editor_width, scale_for_dpi(window, 22), TRUE);

    MoveWindow(g_search_label, editor_x, work_y + scale_for_dpi(window, 51),
               scale_for_dpi(window, 78), scale_for_dpi(window, 34), TRUE);
    MoveWindow(g_search_query, editor_x + scale_for_dpi(window, 82),
               work_y + scale_for_dpi(window, 51),
               editor_width - scale_for_dpi(window, 176),
               scale_for_dpi(window, 34), TRUE);
    MoveWindow(g_buttons[3], editor_x + editor_width - scale_for_dpi(window, 88),
               work_y + scale_for_dpi(window, 51),
               scale_for_dpi(window, 88), scale_for_dpi(window, 34), TRUE);

    document_top = work_y + scale_for_dpi(window, 94);
    output_top = bottom - output_height;
    if (output_top < document_top + scale_for_dpi(window, 160)) {
        output_top = document_top + scale_for_dpi(window, 160);
    }
    MoveWindow(g_editor, editor_x, document_top, editor_width,
               output_top - document_top - scale_for_dpi(window, 24), TRUE);
    MoveWindow(g_output_label, editor_x, output_top,
               editor_width, scale_for_dpi(window, 20), TRUE);
    MoveWindow(g_output, editor_x, output_top + scale_for_dpi(window, 24),
               editor_width, bottom - (output_top + scale_for_dpi(window, 24)), TRUE);

    if (inspector_width > 0) {
        right_inner_width = inspector_width;
        half_width = (right_inner_width - button_gap) / 2;
        MoveWindow(g_inspector_label, inspector_x, work_y,
                   inspector_width, scale_for_dpi(window, 22), TRUE);
        MoveWindow(g_inspector, inspector_x, work_y + scale_for_dpi(window, 26),
                   inspector_width, scale_for_dpi(window, 190), TRUE);
        MoveWindow(g_peer_label, inspector_x, work_y + scale_for_dpi(window, 222),
                   inspector_width, scale_for_dpi(window, 20), TRUE);

        MoveWindow(g_buttons[7], inspector_x, work_y + scale_for_dpi(window, 246),
                   (inspector_width - 2 * button_gap) / 3, top_button_height, TRUE);
        MoveWindow(g_buttons[8], inspector_x + (inspector_width - 2 * button_gap) / 3 + button_gap,
                   work_y + scale_for_dpi(window, 246),
                   (inspector_width - 2 * button_gap) / 3, top_button_height, TRUE);
        MoveWindow(g_buttons[9], inspector_x + 2 * ((inspector_width - 2 * button_gap) / 3 + button_gap),
                   work_y + scale_for_dpi(window, 246),
                   inspector_width - 2 * ((inspector_width - 2 * button_gap) / 3 + button_gap),
                   top_button_height, TRUE);

        MoveWindow(g_buttons[10], inspector_x, work_y + scale_for_dpi(window, 288),
                   half_width, top_button_height, TRUE);
        MoveWindow(g_buttons[11], inspector_x + half_width + button_gap,
                   work_y + scale_for_dpi(window, 288),
                   inspector_width - half_width - button_gap, top_button_height, TRUE);
        MoveWindow(g_buttons[12], inspector_x, work_y + scale_for_dpi(window, 328),
                   half_width, top_button_height, TRUE);
        MoveWindow(g_buttons[13], inspector_x + half_width + button_gap,
                   work_y + scale_for_dpi(window, 328),
                   inspector_width - half_width - button_gap, top_button_height, TRUE);
        MoveWindow(g_buttons[14], inspector_x, work_y + scale_for_dpi(window, 368),
                   half_width, top_button_height, TRUE);
        MoveWindow(g_buttons[15], inspector_x + half_width + button_gap,
                   work_y + scale_for_dpi(window, 368),
                   inspector_width - half_width - button_gap, top_button_height, TRUE);

        MoveWindow(g_k3_left, inspector_x, work_y + scale_for_dpi(window, 414),
                   half_width, scale_for_dpi(window, 30), TRUE);
        MoveWindow(g_k3_right, inspector_x + half_width + button_gap,
                   work_y + scale_for_dpi(window, 414),
                   inspector_width - half_width - button_gap,
                   scale_for_dpi(window, 30), TRUE);
        MoveWindow(g_k3_operation, inspector_x, work_y + scale_for_dpi(window, 450),
                   inspector_width, scale_for_dpi(window, 30), TRUE);
        MoveWindow(g_buttons[16], inspector_x, work_y + scale_for_dpi(window, 486),
                   inspector_width, top_button_height, TRUE);

        ShowWindow(g_inspector_label, SW_SHOWNA);
        ShowWindow(g_inspector, SW_SHOWNA);
        ShowWindow(g_peer_label, SW_SHOWNA);
        {
            size_t index;
            for (index = 7u; index <= 16u; ++index) {
                if (g_buttons[index] != NULL) ShowWindow(g_buttons[index], SW_SHOWNA);
            }
        }
        ShowWindow(g_k3_left, SW_SHOWNA);
        ShowWindow(g_k3_right, SW_SHOWNA);
        ShowWindow(g_k3_operation, SW_SHOWNA);
    } else {
        size_t index;
        ShowWindow(g_inspector_label, SW_HIDE);
        ShowWindow(g_inspector, SW_HIDE);
        ShowWindow(g_peer_label, SW_HIDE);
        for (index = 7u; index <= 16u; ++index) {
            if (g_buttons[index] != NULL) ShowWindow(g_buttons[index], SW_HIDE);
        }
        ShowWindow(g_k3_left, SW_HIDE);
        ShowWindow(g_k3_right, SW_HIDE);
        ShowWindow(g_k3_operation, SW_HIDE);
    }

    MoveWindow(g_status, margin, height - footer_height + 2,
               width - margin * 2, footer_height - 2, TRUE);
    g_left_separator = file_x - gap / 2;
    g_editor_right_separator = inspector_width > 0 ? inspector_x - gap / 2 : 0;
    InvalidateRect(window, NULL, FALSE);
}

static void create_controls(void)
{
    DWORD editor_style = WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
        WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL |
        ES_NOHIDESEL;
    size_t index;
    const wchar_t *operations[] = {
        L"Parse K3 word", L"Format decimal", L"Add", L"Subtract", L"Multiply"
    };

    g_sections = create_control(L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
        LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS,
        WS_EX_CLIENTEDGE, ID_SECTION_LIST);
    g_files = create_control(L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
        LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS,
        WS_EX_CLIENTEDGE, ID_FILE_LIST);
    g_editor = create_control(L"RICHEDIT50W", L"",
        editor_style, WS_EX_CLIENTEDGE, ID_EDITOR);
    if (g_editor != NULL) g_editor_is_rich_edit = 1;
    if (g_editor == NULL) {
        g_editor = create_control(L"EDIT", L"",
            editor_style, WS_EX_CLIENTEDGE, ID_EDITOR);
    }
    g_output = create_control(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE |
        ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL,
        WS_EX_CLIENTEDGE, ID_OUTPUT);
    g_inspector = create_control(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE |
        ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL,
        WS_EX_CLIENTEDGE, ID_INSPECTOR);
    g_search_query = create_control(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        WS_EX_CLIENTEDGE, ID_SEARCH_QUERY);
    g_path_label = create_control(L"STATIC", L"KASKAD STUDIO / HOME",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 0, ID_PATH);
    g_status = create_control(L"STATIC", L"Initializing Kaskad Studio…",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 0, ID_STATUS);
    g_nav_label = create_control(L"STATIC", L"WORKSPACES",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 0, ID_NAV_LABEL);
    g_files_label = create_control(L"STATIC", L"REPOSITORY FILES",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 0, ID_FILES_LABEL);
    g_editor_label = create_control(L"STATIC", L"SOURCE WORKBENCH / REAPER · MARKDOWN · JSON",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 0, ID_EDITOR_LABEL);
    g_inspector_label = create_control(L"STATIC", L"INSPECTOR / SOURCE STATUS",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 0, ID_INSPECTOR_LABEL);
    g_output_label = create_control(L"STATIC", L"OUTPUT / SEARCH / PEER RESULTS",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 0, ID_OUTPUT_LABEL);
    g_peer_label = create_control(L"STATIC", L"CONNECTED NATIVE PEERS",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 0, ID_PEER_LABEL);
    g_search_label = create_control(L"STATIC", L"SEARCH / GIT INPUT",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 0, ID_SEARCH_LABEL);

    (void)create_toolbar_button(L"OPEN", ID_OPEN_BUTTON);
    (void)create_toolbar_button(L"SAVE", ID_SAVE_BUTTON);
    (void)create_toolbar_button(L"SAVE AS", ID_SAVE_AS_BUTTON);
    (void)create_toolbar_button(L"SEARCH", ID_SEARCH_BUTTON);
    (void)create_toolbar_button(L"REFRESH", ID_REFRESH_BUTTON);
    (void)create_toolbar_button(L"NATIVE CHECKS", ID_NATIVE_CHECKS_BUTTON);
    (void)create_toolbar_button(L"CHOOSE ROOT", ID_BROWSE_ROOT_BUTTON);
    (void)create_toolbar_button(L"LINK REAPER", ID_LINK_REAPER_BUTTON);
    (void)create_toolbar_button(L"LINK PYTYLIKI", ID_LINK_PYTYLIKI_BUTTON);
    (void)create_toolbar_button(L"LINK K3", ID_LINK_K3_BUTTON);
    (void)create_toolbar_button(L"REAPER VERSION", ID_REAPER_VERSION_BUTTON);
    (void)create_toolbar_button(L"REAPER CAPABILITIES", ID_REAPER_CAPABILITIES_BUTTON);
    (void)create_toolbar_button(L"REAPER TOKENS", ID_REAPER_TOKENS_BUTTON);
    (void)create_toolbar_button(L"REAPER EVAL i64", ID_REAPER_EVAL_BUTTON);
    (void)create_toolbar_button(L"PY PROFILE", ID_PY_PROFILE_BUTTON);
    (void)create_toolbar_button(L"PY SUITE x3", ID_PY_SUITE_BUTTON);
    (void)create_toolbar_button(L"K3 RUN", ID_K3_RUN_BUTTON);
    (void)create_toolbar_button(L"GIT", ID_GIT_MENU_BUTTON);
    (void)create_toolbar_button(L"BUILD / TEST", ID_BUILD_MENU_BUTTON);

    g_k3_left = create_control(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        WS_EX_CLIENTEDGE, ID_K3_LEFT);
    g_k3_right = create_control(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        WS_EX_CLIENTEDGE, ID_K3_RIGHT);
    g_k3_operation = create_control(L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        0, ID_K3_OPERATION);

    if (g_sections == NULL || g_files == NULL || g_editor == NULL ||
        g_output == NULL || g_inspector == NULL || g_search_query == NULL ||
        g_path_label == NULL || g_status == NULL || g_nav_label == NULL ||
        g_files_label == NULL || g_editor_label == NULL ||
        g_inspector_label == NULL || g_output_label == NULL ||
        g_peer_label == NULL || g_search_label == NULL ||
        g_k3_left == NULL || g_k3_right == NULL || g_k3_operation == NULL) {
        return;
    }

    if (g_editor_is_rich_edit) {
        SendMessageW(g_editor, EM_EXLIMITTEXT, 0, KS_MAX_OPEN_BYTES);
    } else {
        SendMessageW(g_editor, EM_SETLIMITTEXT, 60000, 0);
    }
    SendMessageW(g_output, EM_SETLIMITTEXT, KS_OUTPUT_TEXT_CAP, 0);
    SendMessageW(g_inspector, EM_SETLIMITTEXT, 8192, 0);
    SendMessageW(g_search_query, EM_SETLIMITTEXT, 256, 0);
    SendMessageW(g_sections, LB_SETITEMHEIGHT, 0, 30);
    SendMessageW(g_files, LB_SETITEMHEIGHT, 0, 24);
    for (index = 0u; index < sizeof(operations) / sizeof(operations[0]); ++index) {
        (void)SendMessageW(g_k3_operation, CB_ADDSTRING, 0, (LPARAM)operations[index]);
    }
    SendMessageW(g_k3_operation, CB_SETCURSEL, 2, 0);

    apply_font(g_sections, g_ui_font);
    apply_font(g_files, g_ui_font);
    apply_font(g_editor, g_mono_font);
    apply_font(g_output, g_mono_font);
    apply_font(g_inspector, g_ui_font);
    apply_font(g_search_query, g_ui_font);
    apply_font(g_path_label, g_mono_font);
    apply_font(g_status, g_ui_font);
    apply_font(g_nav_label, g_heading_font);
    apply_font(g_files_label, g_heading_font);
    apply_font(g_editor_label, g_heading_font);
    apply_font(g_inspector_label, g_heading_font);
    apply_font(g_output_label, g_heading_font);
    apply_font(g_peer_label, g_heading_font);
    apply_font(g_search_label, g_ui_font);
    apply_font(g_k3_left, g_mono_font);
    apply_font(g_k3_right, g_mono_font);
    apply_font(g_k3_operation, g_ui_font);
    for (index = 0u; index < g_button_count; ++index) {
        apply_font(g_buttons[index], g_ui_font);
    }

    (void)SendMessageW(g_editor, EM_SETBKGNDCOLOR, 0, COLOR_EDITOR);
    if (g_editor_is_rich_edit) {
        const LRESULT event_mask = SendMessageW(g_editor, EM_GETEVENTMASK, 0, 0);
        SendMessageW(g_editor, EM_SETEVENTMASK, 0,
                     (LPARAM)(event_mask | ENM_SELCHANGE));
    }
    populate_sections();
}

static void refresh_fonts_for_dpi(HWND window)
{
    HFONT new_ui;
    HFONT new_heading;
    HFONT new_mono;
    HFONT old_ui = g_ui_font;
    HFONT old_heading = g_heading_font;
    HFONT old_mono = g_mono_font;
    HDC dc = GetDC(window);
    int dpi = dc != NULL ? GetDeviceCaps(dc, LOGPIXELSY) : 96;
    if (dc != NULL) ReleaseDC(window, dc);
    if (dpi <= 0) dpi = 96;

    new_ui = CreateFontW(-MulDiv(15, dpi, 96), 0, 0, 0, FW_NORMAL,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    new_heading = CreateFontW(-MulDiv(13, dpi, 96), 0, 0, 0, FW_SEMIBOLD,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    new_mono = CreateFontW(-MulDiv(14, dpi, 96), 0, 0, 0, FW_NORMAL,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        FIXED_PITCH | FF_MODERN, L"Consolas");

    if (new_ui != NULL) {
        g_ui_font = new_ui;
        apply_font(g_sections, g_ui_font);
        apply_font(g_files, g_ui_font);
        apply_font(g_inspector, g_ui_font);
        apply_font(g_search_query, g_ui_font);
        apply_font(g_status, g_ui_font);
        apply_font(g_k3_operation, g_ui_font);
        apply_font(g_search_label, g_ui_font);
        apply_font(g_nav_label, g_heading_font);
        apply_font(g_files_label, g_heading_font);
        apply_font(g_editor_label, g_heading_font);
        apply_font(g_inspector_label, g_heading_font);
        apply_font(g_output_label, g_heading_font);
        apply_font(g_peer_label, g_heading_font);
        {
            size_t index;
            for (index = 0u; index < g_button_count; ++index)
                apply_font(g_buttons[index], g_ui_font);
        }
        if (old_ui != NULL) DeleteObject(old_ui);
    }
    if (new_heading != NULL) {
        g_heading_font = new_heading;
        apply_font(g_nav_label, g_heading_font);
        apply_font(g_files_label, g_heading_font);
        apply_font(g_editor_label, g_heading_font);
        apply_font(g_inspector_label, g_heading_font);
        apply_font(g_output_label, g_heading_font);
        apply_font(g_peer_label, g_heading_font);
        if (old_heading != NULL) DeleteObject(old_heading);
    }
    if (new_mono != NULL) {
        g_mono_font = new_mono;
        apply_font(g_editor, g_mono_font);
        apply_font(g_output, g_mono_font);
        apply_font(g_path_label, g_mono_font);
        apply_font(g_k3_left, g_mono_font);
        apply_font(g_k3_right, g_mono_font);
        if (old_mono != NULL) DeleteObject(old_mono);
    }
}

static void draw_button(const DRAWITEMSTRUCT *item)
{
    RECT rectangle;
    COLORREF text_color;
    HBRUSH brush;
    wchar_t label[128];
    if (item == NULL || item->CtlType != ODT_BUTTON) return;
    rectangle = item->rcItem;
    if ((item->itemState & ODS_DISABLED) != 0u) {
        brush = g_panel_brush;
        text_color = COLOR_MUTED;
    } else {
        brush = item->CtlID == ID_SEARCH_BUTTON ||
                item->CtlID == ID_NATIVE_CHECKS_BUTTON ||
                item->CtlID == ID_K3_RUN_BUTTON
            ? g_selected_brush : g_button_brush;
        text_color = item->CtlID == ID_SEARCH_BUTTON ||
                     item->CtlID == ID_NATIVE_CHECKS_BUTTON ||
                     item->CtlID == ID_K3_RUN_BUTTON
            ? COLOR_JADE : COLOR_TEXT;
    }
    FillRect(item->hDC, &rectangle, brush);
    FrameRect(item->hDC, &rectangle, g_panel_brush);
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, text_color);
    GetWindowTextW(item->hwndItem, label,
                   (int)(sizeof(label) / sizeof(label[0])));
    DrawTextW(item->hDC, label, -1, &rectangle,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if ((item->itemState & ODS_FOCUS) != 0u) {
        InflateRect(&rectangle, -3, -3);
        DrawFocusRect(item->hDC, &rectangle);
    }
}

static void draw_list_row(const DRAWITEMSTRUCT *item)
{
    wchar_t text[KS_REPOSITORY_RELATIVE_CAP + 32u];
    RECT rectangle;
    HBRUSH brush;
    COLORREF color;
    if (item == NULL || item->CtlType != ODT_LISTBOX ||
        item->itemID == (UINT)-1) return;
    (void)SendMessageW(item->hwndItem, LB_GETTEXT,
                       (WPARAM)item->itemID, (LPARAM)text);
    if ((item->itemState & ODS_SELECTED) != 0u) {
        brush = g_selected_brush;
        color = COLOR_JADE;
    } else {
        brush = item->CtlID == ID_SECTION_LIST ? g_panel_brush : g_editor_brush;
        color = COLOR_TEXT;
    }
    FillRect(item->hDC, &item->rcItem, brush);
    rectangle = item->rcItem;
    rectangle.left += 10;
    rectangle.right -= 6;
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, color);
    DrawTextW(item->hDC, text, -1, &rectangle,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if ((item->itemState & ODS_FOCUS) != 0u) DrawFocusRect(item->hDC, &item->rcItem);
}

static LRESULT CALLBACK window_proc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE: {
        g_window = window;
        create_controls();
        layout_controls(window);
        if (g_root[0] != L'\0') update_repo_inventory();
        show_home();
        update_peer_inspector();
        return 0;
    }
    case WM_SIZE:
        layout_controls(window);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *limits = (MINMAXINFO *)lparam;
        limits->ptMinTrackSize.x = 1200;
        limits->ptMinTrackSize.y = 720;
        return 0;
    }
    case WM_DPICHANGED: {
        const RECT *suggested = (const RECT *)lparam;
        if (suggested != NULL) {
            SetWindowPos(window, NULL, suggested->left, suggested->top,
                suggested->right - suggested->left,
                suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE);
        }
        refresh_fonts_for_dpi(window);
        layout_controls(window);
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case ID_SECTION_LIST:
            if (HIWORD(wparam) == LBN_SELCHANGE) {
                const LRESULT selected = SendMessageW(g_sections, LB_GETCURSEL, 0, 0);
                const LRESULT id = selected == LB_ERR ? LB_ERR :
                    SendMessageW(g_sections, LB_GETITEMDATA, (WPARAM)selected, 0);
                if (id != LB_ERR && id >= 0 && id < KS_SECTION_COUNT)
                    select_section((ks_section_id)id);
            }
            return 0;
        case ID_FILE_LIST:
            if (HIWORD(wparam) == LBN_DBLCLK || HIWORD(wparam) == LBN_SELCHANGE) {
                if (HIWORD(wparam) == LBN_DBLCLK) open_selected_file();
            }
            return 0;
        case ID_OPEN_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) open_external_file();
            return 0;
        case ID_SAVE_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) (void)save_current_document();
            return 0;
        case ID_SAVE_AS_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) (void)save_as_document();
            return 0;
        case ID_SEARCH_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) start_repository_search();
            return 0;
        case ID_REFRESH_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) {
                if (!confirm_discard_changes()) return 0;
                update_repo_inventory();
                set_status(L"Repository inventory refreshed.");
            }
            return 0;
        case ID_NATIVE_CHECKS_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) (void)run_local_native_checks();
            return 0;
        case ID_BROWSE_ROOT_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) browse_repository_root();
            return 0;
        case ID_LINK_REAPER_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) attach_peer_executable(KS_PEER_REAPER_VERSION);
            return 0;
        case ID_LINK_PYTYLIKI_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) attach_peer_executable(KS_PEER_PYTYLIKI_PROFILE);
            return 0;
        case ID_LINK_K3_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) attach_peer_executable(KS_PEER_K3_PARSE);
            return 0;
        case ID_REAPER_VERSION_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED)
                start_peer_job(KS_PEER_REAPER_VERSION, NULL, NULL, L"Reaper version");
            return 0;
        case ID_REAPER_CAPABILITIES_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED)
                start_peer_job(KS_PEER_REAPER_CAPABILITIES, NULL, NULL, L"Reaper native capabilities");
            return 0;
        case ID_REAPER_TOKENS_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) apply_reaper_tokens();
            return 0;
        case ID_REAPER_EVAL_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) apply_reaper_eval();
            return 0;
        case ID_PY_PROFILE_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED)
                start_peer_job(KS_PEER_PYTYLIKI_PROFILE, NULL, NULL, L"Pytyliki host profile");
            return 0;
        case ID_PY_SUITE_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED)
                start_peer_job(KS_PEER_PYTYLIKI_SUITE, NULL, NULL, L"Pytyliki bounded measurement suite");
            return 0;
        case ID_K3_RUN_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) open_k3_operation();
            return 0;
        case ID_GIT_MENU_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) show_git_menu(g_buttons[17]);
            return 0;
        case ID_BUILD_MENU_BUTTON:
            if (HIWORD(wparam) == BN_CLICKED) show_build_menu(g_buttons[18]);
            return 0;
        case ID_SEARCH_QUERY:
            if (HIWORD(wparam) == EN_CHANGE) return 0;
            break;
        case ID_EDITOR:
            if (HIWORD(wparam) == EN_CHANGE && !g_loading_document) {
                g_dirty = 1;
                update_dirty_state();
            }
            return 0;
        default:
            break;
        }
        break;
    case WM_NOTIFY: {
        const NMHDR *header = (const NMHDR *)lparam;
        if (header != NULL && header->hwndFrom == g_editor &&
            header->code == EN_SELCHANGE) {
            update_line_column_status();
            return 0;
        }
        break;
    }
    case WM_APP_PEER_DONE: {
        ks_peer_job *job = (ks_peer_job *)lparam;
        handle_peer_done(job);
        return 0;
    }
    case WM_APP_SEARCH_DONE: {
        ks_search_job *job = (ks_search_job *)lparam;
        handle_search_done(job);
        return 0;
    }
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *item = (const DRAWITEMSTRUCT *)lparam;
        if (item != NULL && item->CtlType == ODT_BUTTON) {
            draw_button(item);
            return TRUE;
        }
        if (item != NULL && item->CtlType == ODT_LISTBOX) {
            draw_list_row(item);
            return TRUE;
        }
        break;
    }
    case WM_CTLCOLORLISTBOX: {
        HDC dc = (HDC)wparam;
        SetTextColor(dc, COLOR_TEXT);
        SetBkColor(dc, COLOR_PANEL);
        return (LRESULT)g_panel_brush;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wparam;
        HWND control = (HWND)lparam;
        SetBkMode(dc, TRANSPARENT);
        if (control == g_status || control == g_path_label) {
            SetTextColor(dc, COLOR_MUTED);
            SetBkColor(dc, COLOR_BG);
            return (LRESULT)g_bg_brush;
        }
        if (control == g_nav_label || control == g_files_label ||
            control == g_editor_label || control == g_inspector_label ||
            control == g_output_label || control == g_peer_label) {
            SetTextColor(dc, COLOR_JADE);
            SetBkColor(dc, COLOR_BG);
            return (LRESULT)g_bg_brush;
        }
        SetTextColor(dc, COLOR_TEXT);
        SetBkColor(dc, COLOR_PANEL);
        return (LRESULT)g_panel_brush;
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wparam;
        HWND control = (HWND)lparam;
        if (control == g_editor) {
            SetTextColor(dc, COLOR_TEXT);
            SetBkColor(dc, COLOR_EDITOR);
            return (LRESULT)g_editor_brush;
        }
        if (control == g_search_query || control == g_k3_left || control == g_k3_right) {
            SetTextColor(dc, COLOR_JADE);
            SetBkColor(dc, COLOR_INPUT);
            return (LRESULT)g_input_brush;
        }
        SetTextColor(dc, COLOR_TEXT);
        SetBkColor(dc, COLOR_PANEL);
        return (LRESULT)g_panel_brush;
    }
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        RECT client;
        RECT header;
        RECT separator;
        HFONT previous;
        GetClientRect(window, &client);
        header = client;
        header.bottom = 54;
        FillRect(dc, &client, g_bg_brush);
        FillRect(dc, &header, g_header_brush);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, COLOR_GOLD);
        previous = (HFONT)SelectObject(dc, g_heading_font);
        TextOutW(dc, 18, 14, L"KASKAD STUDIO", 13);
        SelectObject(dc, g_ui_font);
        SetTextColor(dc, COLOR_MUTED);
        {
            static const wchar_t subtitle[] =
                L"NATIVE RESEARCH ENVIRONMENT  /  C11 + WIN32  /  REAPER + PYTYLIKI";
            TextOutW(dc, 210, 17, subtitle,
                (int)(sizeof(subtitle) / sizeof(subtitle[0]) - 1u));
        }
        MoveToEx(dc, 16, 53, NULL);
        LineTo(dc, client.right - 16, 53);
        separator.top = 120;
        separator.bottom = client.bottom - 30;
        if (g_left_separator > 0) {
            separator.left = g_left_separator;
            separator.right = separator.left + 1;
            FillRect(dc, &separator, g_panel_brush);
        }
        if (g_editor_right_separator > 0) {
            separator.left = g_editor_right_separator;
            separator.right = separator.left + 1;
            FillRect(dc, &separator, g_panel_brush);
        }
        SelectObject(dc, previous);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_CLOSE:
        if (g_busy) {
            MessageBoxW(window,
                L"A local search or peer tool is still running. Close Studio after it returns.",
                L"Kaskad Studio", MB_ICONINFORMATION | MB_OK);
            return 0;
        }
        if (!confirm_discard_changes()) return 0;
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        if (g_accelerators != NULL) DestroyAcceleratorTable(g_accelerators);
        if (g_rich_edit_module != NULL) FreeLibrary(g_rich_edit_module);
        if (g_repo_files != NULL) free(g_repo_files);
        if (g_ui_font != NULL) DeleteObject(g_ui_font);
        if (g_heading_font != NULL) DeleteObject(g_heading_font);
        if (g_mono_font != NULL) DeleteObject(g_mono_font);
        if (g_bg_brush != NULL) DeleteObject(g_bg_brush);
        if (g_header_brush != NULL) DeleteObject(g_header_brush);
        if (g_panel_brush != NULL) DeleteObject(g_panel_brush);
        if (g_editor_brush != NULL) DeleteObject(g_editor_brush);
        if (g_input_brush != NULL) DeleteObject(g_input_brush);
        if (g_selected_brush != NULL) DeleteObject(g_selected_brush);
        if (g_button_brush != NULL) DeleteObject(g_button_brush);
        if (g_com_initialized) {
            CoUninitialize();
            g_com_initialized = 0;
        }
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous,
                   LPSTR command_line, int show_command)
{
    WNDCLASSW window_class;
    INITCOMMONCONTROLSEX controls;
    MSG message;
    int message_result;
    (void)previous;
    (void)command_line;

    {
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        typedef BOOL (WINAPI *set_dpi_context_fn)(HANDLE);
        set_dpi_context_fn set_dpi_context = user32 != NULL
            ? (set_dpi_context_fn)GetProcAddress(user32,
                "SetProcessDpiAwarenessContext")
            : NULL;
        if (set_dpi_context == NULL ||
            !set_dpi_context((HANDLE)(LONG_PTR)-4)) {
            (void)SetProcessDPIAware();
        }
    }

    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_STANDARD_CLASSES | ICC_TAB_CLASSES;
    (void)InitCommonControlsEx(&controls);

    {
        const HRESULT com_result = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        if (SUCCEEDED(com_result)) {
            g_com_initialized = 1;
        } else if (com_result != RPC_E_CHANGED_MODE) {
            MessageBoxW(NULL,
                L"Windows COM initialization failed; native shell dialogs cannot be opened.",
                L"Kaskad Studio", MB_ICONERROR | MB_OK);
            return 2;
        }
    }


    if (!ks_studio_catalog_validate() || !kw_catalog_validate() ||
        !fa_registry_validate()) {
        MessageBoxW(NULL,
            L"A Kaskad native catalog failed validation. Studio was not started.",
            L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    g_repo_files = (ks_repository_file *)calloc(
        KS_MAX_FILES, sizeof(*g_repo_files));
    if (g_repo_files == NULL) {
        MessageBoxW(NULL, L"Not enough memory to allocate the bounded repository inventory.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    g_bg_brush = CreateSolidBrush(COLOR_BG);
    g_header_brush = CreateSolidBrush(COLOR_HEADER);
    g_panel_brush = CreateSolidBrush(COLOR_PANEL);
    g_editor_brush = CreateSolidBrush(COLOR_EDITOR);
    g_input_brush = CreateSolidBrush(COLOR_INPUT);
    g_selected_brush = CreateSolidBrush(COLOR_SELECTED);
    g_button_brush = CreateSolidBrush(RGB(31, 43, 35));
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
    (void)ks_peer_settings_load(&g_peers);

    if (g_bg_brush == NULL || g_header_brush == NULL ||
        g_panel_brush == NULL || g_editor_brush == NULL ||
        g_input_brush == NULL || g_selected_brush == NULL ||
        g_button_brush == NULL || g_ui_font == NULL ||
        g_heading_font == NULL || g_mono_font == NULL) {
        MessageBoxW(NULL, L"Native Studio resources could not be initialized.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    if (g_peers.settings_path[0] != L'\0') {
        (void)GetPrivateProfileStringW(L"Workspace", L"RepositoryRoot", L"",
            g_root, (DWORD)(sizeof(g_root) / sizeof(g_root[0])),
            g_peers.settings_path);
    }
    if (g_root[0] == L'\0' &&
        !discover_repository_root(g_root, sizeof(g_root) / sizeof(g_root[0]))) {
        g_root[0] = L'\0';
    }

    ZeroMemory(&window_class, sizeof(window_class));
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = g_bg_brush;
    window_class.lpszClassName = KS_APP_CLASS;
    if (RegisterClassW(&window_class) == 0) {
        MessageBoxW(NULL, L"Could not register the Kaskad Studio window.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    g_window = CreateWindowExW(0, KS_APP_CLASS,
        L"Kaskad Studio — Native Research Environment",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1680, 1040,
        NULL, NULL, instance, NULL);
    if (g_window == NULL) {
        MessageBoxW(NULL, L"Could not create the Kaskad Studio window.",
                    L"Kaskad Studio", MB_ICONERROR | MB_OK);
        return 2;
    }

    refresh_fonts_for_dpi(g_window);
    ShowWindow(g_window, show_command);
    UpdateWindow(g_window);

    {
        ACCEL accelerators[3];
        accelerators[0].fVirt = FVIRTKEY | FCONTROL;
        accelerators[0].key = L'S';
        accelerators[0].cmd = ID_SAVE_BUTTON;
        accelerators[1].fVirt = FVIRTKEY | FCONTROL;
        accelerators[1].key = L'O';
        accelerators[1].cmd = ID_OPEN_BUTTON;
        accelerators[2].fVirt = FVIRTKEY;
        accelerators[2].key = VK_F5;
        accelerators[2].cmd = ID_REFRESH_BUTTON;
        g_accelerators = CreateAcceleratorTableW(accelerators, 3);
    }

    while ((message_result = (int)GetMessageW(&message, NULL, 0, 0)) > 0) {
        if (g_accelerators == NULL ||
            !TranslateAcceleratorW(g_window, g_accelerators, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return message_result == -1 ? 2 : (int)message.wParam;
}
