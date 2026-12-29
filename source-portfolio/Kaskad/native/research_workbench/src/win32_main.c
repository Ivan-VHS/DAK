#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603
#include <windows.h>
#include <commdlg.h>
#include <richedit.h>

#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "ivh/function_access.h"
#include "kaskad/workbench_catalog.h"

enum {
    ID_SOURCE_LIST = 1001,
    ID_DOCUMENT = 1002,
    ID_RESULTS = 1003,
    ID_INSPECTOR = 1004,
    ID_PATH_LABEL = 1005,
    ID_SEARCH = 1006,
    ID_OPEN = 1007,
    ID_FIND = 1008,
    ID_CLEAR = 1009,
    ID_STATUS = 1010,
    ID_LIBRARY_LABEL = 1011,
    ID_WORKBENCH_LABEL = 1012,
    ID_INSPECTOR_LABEL = 1013,
    ID_RESULTS_LABEL = 1014,
    ID_SAVE_DRAFT = 1015
};

#define KW_WINDOW_CLASS L"KaskadNativeResearchWorkbench"
#define KW_MAX_FILE_BYTES (4u * 1024u * 1024u)
#define KW_PATH_WIDE_CAP 32768u
#define KW_PATH_UTF8_CAP 512u
#define KW_SEARCH_QUERY_CAP 257u
#define KW_SEARCH_OUTPUT_CAP 16384u
#define KW_CATALOG_OUTPUT_CAP 32768u

static const COLORREF KW_COLOR_BACKGROUND = RGB(5, 5, 5);
static const COLORREF COLOR_HEADER = RGB(20, 20, 20);
static const COLORREF COLOR_PANEL = RGB(31, 31, 31);
static const COLORREF COLOR_WORK = RGB(10, 10, 10);
static const COLORREF COLOR_INPUT = RGB(20, 20, 20);
static const COLORREF COLOR_TEXT = RGB(255, 255, 255);
static const COLORREF COLOR_MUTED = RGB(166, 166, 166);
static const COLORREF COLOR_ACCENT = RGB(255, 230, 0);
static const COLORREF COLOR_GOLD = RGB(255, 230, 0);
static const COLORREF COLOR_SELECTED = RGB(51, 42, 0);
static const COLORREF COLOR_BUTTON = RGB(31, 31, 31);

static HWND g_window;
static HWND g_source_list;
static HWND g_document;
static HWND g_results;
static HWND g_inspector;
static HWND g_path_label;
static HWND g_search;
static HWND g_open_button;
static HWND g_find_button;
static HWND g_clear_button;
static HWND g_save_button;
static HWND g_status;
static HWND g_library_label;
static HWND g_workbench_label;
static HWND g_inspector_label;
static HWND g_results_label;

static HBRUSH g_background_brush;
static HBRUSH g_header_brush;
static HBRUSH g_panel_brush;
static HBRUSH g_work_brush;
static HBRUSH g_input_brush;
static HBRUSH g_selected_brush;
static HBRUSH g_button_brush;
static HFONT g_ui_font;
static HFONT g_heading_font;
static HFONT g_mono_font;
static HMODULE g_rich_edit_module;
static HACCEL g_accelerators;

static wchar_t g_repository_root[KW_PATH_WIDE_CAP];
static wchar_t g_current_path[KW_PATH_WIDE_CAP];
static wchar_t g_original_source_path[KW_PATH_WIDE_CAP];
static char g_current_path_utf8[KW_PATH_UTF8_CAP];
static int g_document_is_file;
static int g_document_dirty;
static int g_path_is_searchable;
static int g_layout_left_edge;
static int g_layout_right_edge;

static int utf8_to_wide(const char *source, wchar_t *destination, int capacity)
{
    if (source == NULL || destination == NULL || capacity <= 0) {
        return 0;
    }
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source, -1,
                               destination, capacity);
}

static int wide_to_utf8(const wchar_t *source, char *destination, int capacity)
{
    if (source == NULL || destination == NULL || capacity <= 0) {
        return 0;
    }
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, source, -1,
                               destination, capacity, NULL, NULL);
}

static void copy_wide_text(wchar_t *target, const wchar_t *source, size_t max_count)
{
    size_t index = 0u;

    if (target == NULL || max_count == 0u) {
        return;
    }
    if (source == NULL) {
        target[0] = L'\0';
        return;
    }
    while (index < max_count && source[index] != L'\0') {
        target[index] = source[index];
        ++index;
    }
    target[index] = L'\0';
}

static int append_text(char *destination, size_t capacity, size_t *used,
                       const char *format, ...)
{
    int written;
    va_list arguments;

    if (destination == NULL || used == NULL || format == NULL ||
        *used >= capacity) {
        return 0;
    }
    va_start(arguments, format);
    written = vsnprintf(destination + *used, capacity - *used,
                        format, arguments);
    va_end(arguments);
    if (written < 0 || (size_t)written >= capacity - *used) {
        destination[capacity - 1u] = '\0';
        *used = capacity - 1u;
        return 0;
    }
    *used += (size_t)written;
    return 1;
}

static void set_status(const wchar_t *message)
{
    if (g_status != NULL) {
        SetWindowTextW(g_status, message != NULL ? message : L"");
    }
}

static void set_control_utf8(HWND control, const char *source)
{
    wchar_t *wide_text;
    int required;

    if (control == NULL || source == NULL) {
        return;
    }
    required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                   source, -1, NULL, 0);
    if (required <= 0) {
        SetWindowTextW(control, L"The source could not be decoded as UTF-8.");
        return;
    }
    wide_text = (wchar_t *)malloc((size_t)required * sizeof(*wide_text));
    if (wide_text == NULL) {
        SetWindowTextW(control, L"Not enough memory to display this source.");
        return;
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                            source, -1, wide_text, required) > 0) {
        SetWindowTextW(control, wide_text);
    } else {
        SetWindowTextW(control, L"The source could not be decoded as UTF-8.");
    }
    free(wide_text);
}

static int directory_has_repository(const wchar_t *directory)
{
    wchar_t candidate[KW_PATH_WIDE_CAP];
    const int count = swprintf(candidate, KW_PATH_WIDE_CAP,
                               L"%ls\\docs\\INDEX.md", directory);
    DWORD attributes;

    if (count <= 0 || (size_t)count >= KW_PATH_WIDE_CAP) {
        return 0;
    }
    attributes = GetFileAttributesW(candidate);
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0u;
}

static int move_to_parent(wchar_t *directory)
{
    size_t length;
    wchar_t *separator;

    if (directory == NULL) {
        return 0;
    }
    length = wcslen(directory);
    while (length > 3u &&
           (directory[length - 1u] == L'\\' || directory[length - 1u] == L'/')) {
        directory[--length] = L'\0';
    }
    separator = wcsrchr(directory, L'\\');
    if (separator == NULL) {
        separator = wcsrchr(directory, L'/');
    }
    if (separator == NULL || separator == directory) {
        return 0;
    }
    if (separator == directory + 2 && directory[1] == L':') {
        separator[1] = L'\0';
    } else {
        *separator = L'\0';
    }
    return 1;
}

static void discover_repository_root(void)
{
    wchar_t executable[KW_PATH_WIDE_CAP];
    DWORD length;
    wchar_t *separator;
    unsigned int depth;

    g_repository_root[0] = L'\0';
    length = GetModuleFileNameW(NULL, executable,
                                (DWORD)(sizeof(executable) / sizeof(executable[0])));
    if (length == 0u ||
        (size_t)length >= sizeof(executable) / sizeof(executable[0])) {
        length = GetCurrentDirectoryW((DWORD)(sizeof(executable) / sizeof(executable[0])),
                                     executable);
        if (length == 0u ||
            (size_t)length >= sizeof(executable) / sizeof(executable[0])) {
            return;
        }
    }

    separator = wcsrchr(executable, L'\\');
    if (separator != NULL) {
        *separator = L'\0';
    }
    for (depth = 0u; depth < 12u; ++depth) {
        if (directory_has_repository(executable)) {
            (void)copy_wide_text(g_repository_root, executable,
                          (sizeof(g_repository_root) / sizeof(g_repository_root[0])) - 1u);
            g_repository_root[(sizeof(g_repository_root) / sizeof(g_repository_root[0])) - 1u] = L'\0';
            return;
        }
        if (!move_to_parent(executable)) {
            break;
        }
    }

    length = GetCurrentDirectoryW((DWORD)(sizeof(executable) / sizeof(executable[0])),
                                  executable);
    if (length != 0u &&
        (size_t)length < sizeof(executable) / sizeof(executable[0])) {
        for (depth = 0u; depth < 12u; ++depth) {
            if (directory_has_repository(executable)) {
                (void)copy_wide_text(g_repository_root, executable,
                              (sizeof(g_repository_root) / sizeof(g_repository_root[0])) - 1u);
                g_repository_root[(sizeof(g_repository_root) / sizeof(g_repository_root[0])) - 1u] = L'\0';
                return;
            }
            if (!move_to_parent(executable)) {
                break;
            }
        }
    }
}

static int make_repository_path(const char *relative_path,
                                wchar_t *destination, size_t capacity)
{
    int written;

    if (relative_path == NULL || destination == NULL || capacity == 0u ||
        g_repository_root[0] == L'\0') {
        return 0;
    }
    written = swprintf(destination, capacity, L"%ls\\%hs",
                       g_repository_root, relative_path);
    return written > 0 && (size_t)written < capacity;
}

static void update_path_state(const wchar_t *path)
{
    if (path == NULL) {
        g_current_path[0] = L'\0';
        g_current_path_utf8[0] = '\0';
        g_path_is_searchable = 0;
        return;
    }
    (void)copy_wide_text(g_current_path, path,
                  (sizeof(g_current_path) / sizeof(g_current_path[0])) - 1u);
    g_current_path[(sizeof(g_current_path) / sizeof(g_current_path[0])) - 1u] = L'\0';
    g_path_is_searchable = wide_to_utf8(g_current_path, g_current_path_utf8,
                                        (int)sizeof(g_current_path_utf8)) > 0;
    if (!g_path_is_searchable) {
        g_current_path_utf8[0] = '\0';
    }
}

static int is_valid_utf8(const char *text, size_t byte_count)
{
    if (text == NULL || byte_count > (size_t)INT_MAX) {
        return 0;
    }
    if (byte_count == 0u) {
        return 1;
    }
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text,
                               (int)byte_count, NULL, 0) > 0;
}

static void clear_active_document(const wchar_t *message)
{
    g_document_is_file = 0;
    g_document_dirty = 0;
    g_original_source_path[0] = L'\0';
    update_path_state(NULL);
    SetWindowTextW(g_document, message != NULL ? message : L"");
    SetWindowTextW(g_path_label, L"NO SOURCE LOADED");
    SetWindowTextW(g_results, L"Open a canonical source or a local research file.");
    EnableWindow(g_find_button, FALSE);
}

static int read_utf8_file(const wchar_t *path, char **content,
                          size_t *content_bytes, wchar_t *error,
                          size_t error_capacity)
{
    HANDLE file;
    LARGE_INTEGER file_size;
    char *buffer;
    size_t total_read = 0u;

    if (path == NULL || content == NULL || content_bytes == NULL ||
        error == NULL || error_capacity == 0u) {
        return 0;
    }
    *content = NULL;
    *content_bytes = 0u;
    error[0] = L'\0';

    file = CreateFileW(path, GENERIC_READ,
                       FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        (void)swprintf(error, error_capacity,
                       L"Could not open source (Windows error %lu).", GetLastError());
        return 0;
    }
    if (!GetFileSizeEx(file, &file_size) || file_size.QuadPart < 0 ||
        (unsigned long long)file_size.QuadPart > (unsigned long long)KW_MAX_FILE_BYTES) {
        (void)swprintf(error, error_capacity,
                       L"Source exceeds the 4 MiB text limit or its size is unavailable.");
        CloseHandle(file);
        return 0;
    }

    buffer = (char *)malloc((size_t)file_size.QuadPart + 1u);
    if (buffer == NULL) {
        (void)swprintf(error, error_capacity, L"Not enough memory to read the selected source.");
        CloseHandle(file);
        return 0;
    }
    while (total_read < (size_t)file_size.QuadPart) {
        const size_t remaining = (size_t)file_size.QuadPart - total_read;
        const DWORD requested = remaining > 1024u * 1024u
            ? 1024u * 1024u : (DWORD)remaining;
        DWORD received = 0u;
        if (!ReadFile(file, buffer + total_read, requested, &received, NULL) ||
            received == 0u) {
            (void)swprintf(error, error_capacity,
                           L"Read failed before the complete source was loaded (Windows error %lu).",
                           GetLastError());
            free(buffer);
            CloseHandle(file);
            return 0;
        }
        total_read += (size_t)received;
    }
    CloseHandle(file);

    if (memchr(buffer, '\0', total_read) != NULL) {
        (void)swprintf(error, error_capacity,
                       L"Binary input is not supported by the research text viewer.");
        free(buffer);
        return 0;
    }
    if (total_read >= 3u &&
        (unsigned char)buffer[0] == 0xEFu &&
        (unsigned char)buffer[1] == 0xBBu &&
        (unsigned char)buffer[2] == 0xBFu) {
        memmove(buffer, buffer + 3u, total_read - 3u);
        total_read -= 3u;
    }
    if (!is_valid_utf8(buffer, total_read)) {
        (void)swprintf(error, error_capacity,
                       L"Source is not valid UTF-8 and cannot be displayed safely.");
        free(buffer);
        return 0;
    }
    buffer[total_read] = '\0';

    *content = buffer;
    *content_bytes = total_read;
    return 1;
}

static void update_inspector_for_file(const kw_source *source,
                                      const wchar_t *path,
                                      size_t bytes)
{
    char report[8192];
    char utf8_path[KW_PATH_UTF8_CAP];
    size_t used = 0u;
    size_t count;
    const fa_item *items = fa_registry_items(&count);
    size_t connected = 0u;
    size_t index;

    utf8_path[0] = '\0';
    if (path != NULL) {
        (void)wide_to_utf8(path, utf8_path, (int)sizeof(utf8_path));
    }
    for (index = 0u; index < count; ++index) {
        if (fa_registry_action_available(items[index].id)) {
            ++connected;
        }
    }
    report[0] = '\0';
    (void)append_text(report, sizeof(report), &used,
        "SOURCE INSPECTOR\n\nTitle: %s\nArea: %s\nPath: %s\nSize: %zu bytes\n",
        source != NULL ? source->title : "External source",
        source != NULL ? source->area : "Local file",
        utf8_path[0] != '\0' ? utf8_path : "Path exceeds search-path limit");
    (void)append_text(report, sizeof(report), &used,
        "\nWORKSPACE MODE\nEditable working copy\nCanonical source is never overwritten by Save Draft\nUTF-8 decoding: strict\nMaximum source size: 4 MiB\n");
    (void)append_text(report, sizeof(report), &used,
        "\nNATIVE ACTIONS\nC registry entries: %zu\nConnected C actions: %zu\n",
        count, connected);
    (void)append_text(report, sizeof(report), &used,
        "\nRESEARCH BOUNDARY\n%s\n\nThe viewer does not modify canonical research files, infer proof status, or promote computation to proof.",
        source != NULL ? source->boundary :
        "The selected file is external to the curated source list; its contents are shown without classification.");
    set_control_utf8(g_inspector, report);
    (void)bytes;
}

static void show_function_catalog(void)
{
    char report[KW_CATALOG_OUTPUT_CAP];
    size_t used = 0u;
    size_t count;
    size_t index;
    const fa_item *items = fa_registry_items(&count);
    size_t connected = 0u;

    report[0] = '\0';
    (void)append_text(report, sizeof(report), &used,
        "KASKAD NATIVE FUNCTION CATALOG\n"
        "================================\n\n"
        "This view reflects the current C11 registry. An entry is runnable only when a native C handler is connected.\n\n");
    for (index = 0u; index < count; ++index) {
        const int available = fa_registry_action_available(items[index].id);
        if (available) {
            ++connected;
        }
        (void)append_text(report, sizeof(report), &used,
            "%s\n  ID: %s\n  Area: %s\n  Maturity: %s\n  Route: %s\n  C action: %s\n  Entry: %s\n  Boundary: %s\n\n",
            items[index].name, items[index].id, items[index].area,
            fa_status_name(items[index].status), fa_route_name(items[index].route),
            available ? "CONNECTED" : "NOT CONNECTED",
            items[index].entry_point, items[index].boundary);
    }
    (void)append_text(report, sizeof(report), &used,
        "SUMMARY\n=======\nEntries: %zu\nConnected C actions: %zu\n\n"
        "Only the connected document-search action is currently executable from this workbench. Planned mathematical operations and proof services remain informational.",
        count, connected);

    SetWindowTextW(g_document, L"");
    set_control_utf8(g_document, report);
    SetWindowTextW(g_path_label, L"NATIVE REGISTRY  /  read-only capability inventory");
    SetWindowTextW(g_results, L"Select a source from the Library, or open a local research file.");
    SetWindowTextW(g_inspector,
        L"NATIVE FUNCTION INSPECTOR\r\n\r\n"
        L"Data source: fa_registry_items()\r\n"
        L"Action dispatch: fa_registry_execute()\r\n"
        L"Execution is enabled only for IDs accepted by fa_registry_action_available().\r\n\r\n"
        L"Current connected action: document-search\r\n"
        L"Scope: one explicitly selected local file\r\n"
        L"Network access: none\r\n"
        L"Proof engine: not implemented in this C target\r\n\r\n"
        L"A software action result is not a mathematical proof.");

    g_document_is_file = 0;
    g_document_dirty = 0;
    g_original_source_path[0] = L'\0';
    SendMessageW(g_document, EM_SETMODIFY, FALSE, 0);
    update_path_state(NULL);
    SetWindowTextW(g_search, L"");
    EnableWindow(g_find_button, FALSE);
    set_status(L"Native C11 registry loaded. No unconnected entry is presented as executable.");
}

static void open_source_file(const wchar_t *path, const kw_source *source)
{
    char *content = NULL;
    size_t content_bytes = 0u;
    wchar_t error[512];

    if (!read_utf8_file(path, &content, &content_bytes,
                        error, sizeof(error) / sizeof(error[0]))) {
        clear_active_document(error);
        SetWindowTextW(g_results, error);
        set_status(error);
        return;
    }
    set_control_utf8(g_document, content);
    free(content);

    update_path_state(path);
    (void)wcsncpy(g_original_source_path, path,
                  (sizeof(g_original_source_path) / sizeof(g_original_source_path[0])) - 1u);
    g_original_source_path[(sizeof(g_original_source_path) / sizeof(g_original_source_path[0])) - 1u] = L'\0';
    g_document_dirty = 0;
    SendMessageW(g_document, EM_SETMODIFY, FALSE, 0);
    SetWindowTextW(g_search, L"");
    g_document_is_file = 1;
    SetWindowTextW(g_path_label, path);
    update_inspector_for_file(source, path, content_bytes);
    SetWindowTextW(g_results,
        L"Ready. Enter a query and use SEARCH · C11 to scan this file only.");
    EnableWindow(g_find_button, g_path_is_searchable && GetWindowTextLengthW(g_search) > 0 ? TRUE : FALSE);

    if (!g_path_is_searchable) {
        set_status(L"Source opened. Search is disabled because its UTF-8 path exceeds the native API bound.");
    } else {
        set_status(L"Editable working copy opened. The original is unchanged; use SAVE DRAFT to save your work.");
    }
}

static void open_catalog_source(void)
{
    show_function_catalog();
}

static void open_catalog_item(const kw_source *source)
{
    wchar_t path[KW_PATH_WIDE_CAP];

    if (source == NULL) {
        return;
    }
    if (source->kind == KW_SOURCE_FUNCTION_CATALOG) {
        open_catalog_source();
        return;
    }
    if (!make_repository_path(source->path, path,
                              sizeof(path) / sizeof(path[0]))) {
        g_document_is_file = 0;
        g_document_dirty = 0;
        g_original_source_path[0] = L'\0';
        SendMessageW(g_document, EM_SETMODIFY, FALSE, 0);
        update_path_state(NULL);
        SetWindowTextW(g_search, L"");
        SetWindowTextW(g_document,
            L"Repository root was not detected. Use OPEN SOURCE to select a research file.\r\n\r\n"
            L"Quick links resolve when the executable is located inside the Kaskad checkout, or when the current directory is the repository root.");
        SetWindowTextW(g_path_label, L"REPOSITORY ROOT NOT DETECTED");
        SetWindowTextW(g_inspector,
            L"The quick-link catalog is available, but a repository root could not be located.\r\n\r\nOpen a source file manually. No files have been changed.");
        EnableWindow(g_find_button, FALSE);
        set_status(L"Open a local source file or run the application from the Kaskad checkout.");
        return;
    }
    open_source_file(path, source);
}

static void open_external_source(void)
{
    OPENFILENAMEW dialog;
    wchar_t path[KW_PATH_WIDE_CAP];
    static const wchar_t filter[] =
        L"Research and source files\0*.md;*.markdown;*.json;*.rpr;*.txt;*.c;*.h;*.py;*.yml;*.yaml\0"
        L"All files\0*.*\0\0";

    ZeroMemory(&dialog, sizeof(dialog));
    ZeroMemory(path, sizeof(path));
    if (g_current_path[0] != L'\0') {
        (void)copy_wide_text(path, g_current_path,
                      (sizeof(path) / sizeof(path[0])) - 1u);
    }
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = (DWORD)(sizeof(path) / sizeof(path[0]));
    dialog.lpstrTitle = L"Open Kaskad research source as an editable working copy";
    dialog.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
                   OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&dialog)) {
        open_source_file(path, NULL);
        SendMessageW(g_source_list, LB_SETCURSEL, (WPARAM)-1, 0);
    }
}

static int normalize_full_path(const wchar_t *source, wchar_t *destination,
                               size_t capacity)
{
    DWORD length;
    if (source == NULL || destination == NULL || capacity == 0u ||
        capacity > (size_t)MAXDWORD) {
        return 0;
    }
    length = GetFullPathNameW(source, (DWORD)capacity, destination, NULL);
    return length > 0u && (size_t)length < capacity;
}

static int path_matches(const wchar_t *left, const wchar_t *right)
{
    wchar_t normalized_left[KW_PATH_WIDE_CAP];
    wchar_t normalized_right[KW_PATH_WIDE_CAP];
    if (left == NULL || right == NULL || left[0] == L'\0' || right[0] == L'\0') {
        return 0;
    }
    if (!normalize_full_path(left, normalized_left,
                             sizeof(normalized_left) / sizeof(normalized_left[0])) ||
        !normalize_full_path(right, normalized_right,
                             sizeof(normalized_right) / sizeof(normalized_right[0]))) {
        return _wcsicmp(left, right) == 0;
    }
    return _wcsicmp(normalized_left, normalized_right) == 0;
}

static void save_draft_file(void)
{
    OPENFILENAMEW dialog;
    wchar_t destination[KW_PATH_WIDE_CAP];
    wchar_t temporary_path[KW_PATH_WIDE_CAP];
    wchar_t directory[KW_PATH_WIDE_CAP];
    wchar_t *last_separator;
    wchar_t error_text[512];
    wchar_t *wide_content = NULL;
    char *utf8_content = NULL;
    int character_count;
    int required_bytes;
    size_t byte_count;
    size_t total_written = 0u;
    HANDLE output = INVALID_HANDLE_VALUE;
    int success = 0;

    if (g_document == NULL) {
        set_status(L"The editable workspace is not available.");
        return;
    }
    character_count = GetWindowTextLengthW(g_document);
    if (character_count < 0 || (unsigned int)character_count > KW_MAX_FILE_BYTES) {
        set_status(L"Draft exceeds the 4 MiB text limit.");
        return;
    }
    wide_content = (wchar_t *)malloc(((size_t)character_count + 1u) * sizeof(*wide_content));
    if (wide_content == NULL) {
        set_status(L"Not enough memory to prepare the draft.");
        return;
    }
    if (GetWindowTextW(g_document, wide_content, character_count + 1) <= 0 &&
        character_count != 0) {
        set_status(L"Could not read the edited workspace text.");
        free(wide_content);
        return;
    }
    required_bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        wide_content, -1, NULL, 0, NULL, NULL);
    if (required_bytes <= 0) {
        set_status(L"Draft contains text that cannot be encoded as UTF-8.");
        free(wide_content);
        return;
    }
    byte_count = (size_t)required_bytes - 1u;
    if (byte_count > KW_MAX_FILE_BYTES) {
        set_status(L"Draft exceeds the 4 MiB UTF-8 output limit.");
        free(wide_content);
        return;
    }
    utf8_content = (char *)malloc((size_t)required_bytes);
    if (utf8_content == NULL ||
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
            wide_content, -1, utf8_content, required_bytes, NULL, NULL) <= 0) {
        set_status(L"Could not encode the draft as UTF-8.");
        free(utf8_content);
        free(wide_content);
        return;
    }
    free(wide_content);
    wide_content = NULL;

    ZeroMemory(&dialog, sizeof(dialog));
    ZeroMemory(destination, sizeof(destination));
    (void)wcscpy(destination, L"Kaskad-research-draft.md");
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.lpstrFilter = L"Markdown drafts\0*.md\0Text drafts\0*.txt\0All files\0*.*\0\0";
    dialog.lpstrFile = destination;
    dialog.nMaxFile = (DWORD)(sizeof(destination) / sizeof(destination[0]));
    dialog.lpstrDefExt = L"md";
    dialog.lpstrTitle = L"Save Kaskad research draft (canonical sources are protected)";
    dialog.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST |
                   OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    if (!GetSaveFileNameW(&dialog)) {
        const DWORD dialog_error = CommDlgExtendedError();
        set_status(dialog_error == 0u ? L"Draft save cancelled." :
                   L"The Save Draft dialog could not be opened.");
        free(utf8_content);
        return;
    }
    if (path_matches(destination, g_original_source_path)) {
        MessageBoxW(g_window,
            L"The opened source is protected. Save the editable copy to a separate draft file.",
            L"Kaskad source protection", MB_ICONWARNING | MB_OK);
        set_status(L"Save blocked: canonical/input source files are never overwritten by Save Draft.");
        free(utf8_content);
        return;
    }

    (void)wcsncpy(directory, destination,
                  (sizeof(directory) / sizeof(directory[0])) - 1u);
    directory[(sizeof(directory) / sizeof(directory[0])) - 1u] = L'\\0';
    last_separator = wcsrchr(directory, L'\\');
    if (last_separator == NULL) {
        last_separator = wcsrchr(directory, L'/');
    }
    if (last_separator == NULL) {
        set_status(L"Draft path must include a parent directory.");
        free(utf8_content);
        return;
    }
    if (last_separator == directory + 2 && directory[1] == L':') {
        last_separator[1] = L'\\0';
    } else {
        *last_separator = L'\\0';
    }
    if (GetTempFileNameW(directory, L"KDR", 0u, temporary_path) == 0u) {
        (void)swprintf(error_text, sizeof(error_text) / sizeof(error_text[0]),
            L"Could not create a temporary draft file (Windows error %lu).", GetLastError());
        set_status(error_text);
        free(utf8_content);
        return;
    }
    output = CreateFileW(temporary_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                         FILE_ATTRIBUTE_NORMAL, NULL);
    if (output == INVALID_HANDLE_VALUE) {
        (void)swprintf(error_text, sizeof(error_text) / sizeof(error_text[0]),
            L"Could not open the temporary draft file (Windows error %lu).", GetLastError());
        set_status(error_text);
        (void)DeleteFileW(temporary_path);
        free(utf8_content);
        return;
    }
    while (total_written < byte_count) {
        const size_t remaining = byte_count - total_written;
        const DWORD request_bytes = remaining > (size_t)MAXDWORD
            ? MAXDWORD : (DWORD)remaining;
        DWORD written = 0u;
        if (!WriteFile(output, utf8_content + total_written,
                       request_bytes, &written, NULL) || written == 0u) {
            (void)swprintf(error_text, sizeof(error_text) / sizeof(error_text[0]),
                L"Draft write failed (Windows error %lu).", GetLastError());
            set_status(error_text);
            goto save_cleanup;
        }
        total_written += (size_t)written;
    }
    if (!FlushFileBuffers(output)) {
        (void)swprintf(error_text, sizeof(error_text) / sizeof(error_text[0]),
            L"Draft flush failed (Windows error %lu).", GetLastError());
        set_status(error_text);
        goto save_cleanup;
    }
    CloseHandle(output);
    output = INVALID_HANDLE_VALUE;
    if (!MoveFileExW(temporary_path, destination,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        (void)swprintf(error_text, sizeof(error_text) / sizeof(error_text[0]),
            L"Atomic draft publication failed (Windows error %lu).", GetLastError());
        set_status(error_text);
        goto save_cleanup;
    }
    success = 1;

save_cleanup:
    if (output != INVALID_HANDLE_VALUE) {
        CloseHandle(output);
    }
    free(utf8_content);
    if (!success) {
        (void)DeleteFileW(temporary_path);
        return;
    }

    update_path_state(destination);
    g_document_is_file = 1;
    g_document_dirty = 0;
    SendMessageW(g_document, EM_SETMODIFY, FALSE, 0);
    SetWindowTextW(g_path_label, destination);
    update_inspector_for_file(NULL, destination, byte_count);
    SetWindowTextW(g_results, L"Draft saved. Search now targets the saved draft; the opened source remains unchanged.");
    EnableWindow(g_find_button, g_path_is_searchable && GetWindowTextLengthW(g_search) > 0 ? TRUE : FALSE);
    set_status(L"Research draft saved successfully. Original source remains unchanged.");
}

static void search_current_source(void)
{
    wchar_t query_wide[KW_SEARCH_QUERY_CAP];
    char query[KW_SEARCH_QUERY_CAP];
    char request[KW_PATH_UTF8_CAP + KW_SEARCH_QUERY_CAP + 2u];
    char output[KW_SEARCH_OUTPUT_CAP];
    fa_action_result result;
    int converted;
    int written;

    if (g_document_dirty) {
        set_status(L"Save your draft before searching the edited text.");
        return;
    }
    if (!g_document_is_file || !g_path_is_searchable ||
        !fa_registry_action_available("document-search")) {
        set_status(L"No connected native search action is available for the current view.");
        return;
    }
    ZeroMemory(query_wide, sizeof(query_wide));
    GetWindowTextW(g_search, query_wide,
                   (int)(sizeof(query_wide) / sizeof(query_wide[0])));
    converted = wide_to_utf8(query_wide, query, (int)sizeof(query));
    if (converted <= 0) {
        SetWindowTextW(g_results,
            L"Query exceeds the native UTF-8 byte limit (256 bytes) or contains invalid text.");
        set_status(L"Search query rejected by the 256-byte native API bound.");
        return;
    }
    if (converted == 1) {
        SetWindowTextW(g_results, L"Enter a non-empty search query.");
        set_status(L"Search requires a non-empty query.");
        return;
    }
    written = snprintf(request, sizeof(request), "%s\n%s",
                       g_current_path_utf8, query);
    if (written < 0 || (size_t)written >= sizeof(request)) {
        SetWindowTextW(g_results, L"Search request exceeded its bounded input size.");
        set_status(L"Search request rejected by the UI input bound.");
        return;
    }

    result = fa_registry_execute("document-search", request,
                                 output, sizeof(output));
    set_control_utf8(g_results, output);
    if (result == FA_ACTION_OK) {
        set_status(L"Native C11 document-search completed for the selected file.");
    } else {
        wchar_t status[256];
        (void)swprintf(status, sizeof(status) / sizeof(status[0]),
                       L"Native document-search: %hs.", fa_action_result_name(result));
        set_status(status);
    }
}

static HWND create_child(const wchar_t *class_name, const wchar_t *text,
                         DWORD style, DWORD extended_style, int control_id)
{
    return CreateWindowExW(extended_style, class_name, text, style,
                           0, 0, 10, 10, g_window,
                           (HMENU)(INT_PTR)control_id,
                           GetModuleHandleW(NULL), NULL);
}

static void apply_font(HWND control, HFONT font)
{
    if (control != NULL && font != NULL) {
        SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
    }
}

static void populate_sources(void)
{
    size_t count;
    size_t index;
    const kw_source *sources = kw_catalog_sources(&count);

    SendMessageW(g_source_list, LB_RESETCONTENT, 0, 0);
    for (index = 0u; index < count; ++index) {
        wchar_t title[256];
        LRESULT row;
        if (!utf8_to_wide(sources[index].title, title,
                          (int)(sizeof(title) / sizeof(title[0])))) {
            continue;
        }
        row = SendMessageW(g_source_list, LB_ADDSTRING, 0, (LPARAM)title);
        if (row != LB_ERR && row != LB_ERRSPACE) {
            SendMessageW(g_source_list, LB_SETITEMDATA,
                         (WPARAM)row, (LPARAM)index);
        }
    }
    SendMessageW(g_source_list, LB_SETCURSEL, (WPARAM)-1, 0);
}

static UINT get_window_dpi(HWND window)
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
            const int device_dpi = GetDeviceCaps(dc, LOGPIXELSX);
            if (device_dpi > 0) dpi = (UINT)device_dpi;
            ReleaseDC(window, dc);
        }
    }
    return dpi != 0u ? dpi : 96u;
}

static int scale_for_dpi(HWND window, int value)
{
    return MulDiv(value, (int)get_window_dpi(window), 96);
}

static void refresh_fonts_for_dpi(HWND window)
{
    HFONT new_ui;
    HFONT new_heading;
    HFONT new_mono;
    HFONT old_ui = g_ui_font;
    HFONT old_heading = g_heading_font;
    HFONT old_mono = g_mono_font;

    new_ui = CreateFontW(-scale_for_dpi(window, 15), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                         CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                         DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    new_heading = CreateFontW(-scale_for_dpi(window, 13), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                              CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    new_mono = CreateFontW(-scale_for_dpi(window, 14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           FIXED_PITCH | FF_MODERN, L"Consolas");

    if (new_ui != NULL) {
        g_ui_font = new_ui;
        apply_font(g_source_list, g_ui_font);
        apply_font(g_inspector, g_ui_font);
        apply_font(g_search, g_ui_font);
        apply_font(g_open_button, g_ui_font);
        apply_font(g_find_button, g_ui_font);
        apply_font(g_clear_button, g_ui_font);
        apply_font(g_save_button, g_ui_font);
        apply_font(g_status, g_ui_font);
        if (old_ui != NULL) DeleteObject(old_ui);
    }
    if (new_heading != NULL) {
        g_heading_font = new_heading;
        apply_font(g_library_label, g_heading_font);
        apply_font(g_workbench_label, g_heading_font);
        apply_font(g_inspector_label, g_heading_font);
        apply_font(g_results_label, g_heading_font);
        if (old_heading != NULL) DeleteObject(old_heading);
    }
    if (new_mono != NULL) {
        g_mono_font = new_mono;
        apply_font(g_document, g_mono_font);
        apply_font(g_results, g_mono_font);
        apply_font(g_path_label, g_mono_font);
        if (old_mono != NULL) DeleteObject(old_mono);
    }
}

static void layout_controls(HWND window)
{
    RECT client;
    const int margin = scale_for_dpi(window, 16);
    const int gap = scale_for_dpi(window, 12);
    const int top = scale_for_dpi(window, 68);
    const int footer = scale_for_dpi(window, 38);
    const int library_width = scale_for_dpi(window, 248);
    const int inspector_width = scale_for_dpi(window, 308);
    const int label_height = scale_for_dpi(window, 22);
    const int control_height = scale_for_dpi(window, 44);
    int width;
    int height;
    int library_right;
    int center_left;
    int center_right;
    int center_width;
    int inspector_left;
    int show_inspector;
    int toolbar_y;
    int document_y;
    int results_y;
    int bottom;
    int open_width;
    int find_width;
    int clear_width;
    int save_width;
    int search_width;

    if (window == NULL) {
        return;
    }
    GetClientRect(window, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    if (width <= margin * 2 || height <= top + footer + control_height * 3) {
        return;
    }

    library_right = margin + library_width;
    center_left = library_right + gap;
    inspector_left = width - margin - inspector_width;
    show_inspector = width >= scale_for_dpi(window, 1160) &&
        inspector_left - gap - center_left >= scale_for_dpi(window, 440);
    center_right = show_inspector ? inspector_left - gap : width - margin;
    center_width = center_right - center_left;
    if (center_width < scale_for_dpi(window, 420)) {
        show_inspector = 0;
        center_right = width - margin;
        center_width = center_right - center_left;
    }
    if (center_width < scale_for_dpi(window, 320)) {
        return;
    }

    toolbar_y = top + label_height + scale_for_dpi(window, 8);
    document_y = toolbar_y + control_height + scale_for_dpi(window, 10);
    results_y = height - footer - scale_for_dpi(window, 168);
    bottom = height - footer - margin;
    if (results_y < document_y + scale_for_dpi(window, 150)) {
        results_y = document_y + scale_for_dpi(window, 150);
    }
    if (results_y > bottom - scale_for_dpi(window, 100)) {
        results_y = bottom - scale_for_dpi(window, 100);
    }

    MoveWindow(g_library_label, margin, top, library_width, label_height, TRUE);
    MoveWindow(g_source_list, margin, top + label_height + scale_for_dpi(window, 6),
               library_width, bottom - (top + label_height + scale_for_dpi(window, 6)), TRUE);

    MoveWindow(g_workbench_label, center_left, top, center_width, label_height, TRUE);
    MoveWindow(g_path_label, center_left, top + label_height + scale_for_dpi(window, 2),
               center_width, scale_for_dpi(window, 20), TRUE);

    open_width = scale_for_dpi(window, 84);
    save_width = scale_for_dpi(window, 92);
    find_width = scale_for_dpi(window, 92);
    clear_width = scale_for_dpi(window, 60);
    search_width = center_width - open_width - save_width - find_width - clear_width - gap * 4;
    if (search_width < scale_for_dpi(window, 72)) {
        open_width = scale_for_dpi(window, 76);
        save_width = scale_for_dpi(window, 84);
        find_width = scale_for_dpi(window, 84);
        clear_width = scale_for_dpi(window, 54);
        search_width = center_width - open_width - save_width - find_width - clear_width - gap * 4;
    }
    if (search_width < scale_for_dpi(window, 56)) {
        search_width = scale_for_dpi(window, 56);
    }
    MoveWindow(g_search, center_left, toolbar_y, search_width, control_height, TRUE);
    MoveWindow(g_open_button, center_left + search_width + gap, toolbar_y,
               open_width, control_height, TRUE);
    MoveWindow(g_save_button, center_left + search_width + gap + open_width + gap,
               toolbar_y, save_width, control_height, TRUE);
    MoveWindow(g_find_button, center_left + search_width + gap + open_width + gap + save_width + gap,
               toolbar_y, find_width, control_height, TRUE);
    MoveWindow(g_clear_button,
               center_left + search_width + gap + open_width + gap + save_width + gap + find_width + gap,
               toolbar_y, clear_width, control_height, TRUE);

    MoveWindow(g_document, center_left, document_y, center_width,
               results_y - document_y - scale_for_dpi(window, 30), TRUE);
    MoveWindow(g_results_label, center_left, results_y,
               center_width, label_height, TRUE);
    MoveWindow(g_results, center_left, results_y + label_height + scale_for_dpi(window, 4),
               center_width, bottom - (results_y + label_height + scale_for_dpi(window, 4)), TRUE);

    if (show_inspector) {
        MoveWindow(g_inspector_label, inspector_left, top,
                   inspector_width, label_height, TRUE);
        MoveWindow(g_inspector, inspector_left,
                   top + label_height + scale_for_dpi(window, 6),
                   inspector_width, bottom - (top + label_height + scale_for_dpi(window, 6)), TRUE);
        ShowWindow(g_inspector_label, SW_SHOWNA);
        ShowWindow(g_inspector, SW_SHOWNA);
    } else {
        ShowWindow(g_inspector_label, SW_HIDE);
        ShowWindow(g_inspector, SW_HIDE);
    }

    MoveWindow(g_status, margin, height - footer + scale_for_dpi(window, 4),
               width - margin * 2, scale_for_dpi(window, 26), TRUE);
    g_layout_left_edge = library_right + gap / 2;
    g_layout_right_edge = show_inspector ? inspector_left - gap / 2 : 0;
    InvalidateRect(window, NULL, FALSE);
}

static void draw_button(const DRAWITEMSTRUCT *item)
{
    HBRUSH brush;
    RECT rectangle;
    COLORREF text_color;
    wchar_t label[128];
    UINT state = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;

    if (item == NULL || item->CtlType != ODT_BUTTON) {
        return;
    }
    rectangle = item->rcItem;
    if ((item->itemState & ODS_DISABLED) != 0u) {
        brush = g_panel_brush;
        text_color = COLOR_MUTED;
    } else if (item->CtlID == ID_FIND) {
        brush = g_selected_brush;
        text_color = COLOR_ACCENT;
    } else {
        brush = g_button_brush;
        text_color = COLOR_TEXT;
    }
    FillRect(item->hDC, &rectangle, brush);
    FrameRect(item->hDC, &rectangle, g_panel_brush);
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, text_color);
    GetWindowTextW(item->hwndItem, label,
                   (int)(sizeof(label) / sizeof(label[0])));
    DrawTextW(item->hDC, label, -1, &rectangle, state);
    if ((item->itemState & ODS_FOCUS) != 0u) {
        InflateRect(&rectangle, -scale_for_dpi(g_window, 4),
                    -scale_for_dpi(g_window, 4));
        DrawFocusRect(item->hDC, &rectangle);
    }
}

static void draw_source_row(const DRAWITEMSTRUCT *item)
{
    wchar_t title[256] = { 0 };
    RECT text_rectangle;
    HBRUSH brush;
    COLORREF color;

    if (item == NULL || item->CtlType != ODT_LISTBOX) {
        return;
    }
    if (item->itemID == (UINT)-1) {
        return;
    }
    (void)SendMessageW(g_source_list, LB_GETTEXT,
                       (WPARAM)item->itemID, (LPARAM)title);
    if ((item->itemState & ODS_SELECTED) != 0u) {
        brush = g_selected_brush;
        color = COLOR_ACCENT;
    } else {
        brush = g_panel_brush;
        color = COLOR_TEXT;
    }
    FillRect(item->hDC, &item->rcItem, brush);
    text_rectangle = item->rcItem;
    text_rectangle.left += scale_for_dpi(g_window, 12);
    text_rectangle.right -= scale_for_dpi(g_window, 8);
    SetBkMode(item->hDC, TRANSPARENT);
    SetTextColor(item->hDC, color);
    DrawTextW(item->hDC, title, -1, &text_rectangle,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if ((item->itemState & ODS_FOCUS) != 0u) {
        DrawFocusRect(item->hDC, &item->rcItem);
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE: {
        g_window = window;
        DWORD document_style = WS_CHILD | WS_VISIBLE | WS_VSCROLL |
            ES_MULTILINE | ES_AUTOVSCROLL | ES_NOHIDESEL;
        const wchar_t *document_class = L"RICHEDIT50W";

        g_source_list = create_child(L"LISTBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
            LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED |
            LBS_HASSTRINGS, WS_EX_CLIENTEDGE, ID_SOURCE_LIST);
        g_document = create_child(document_class, L"",
            document_style, WS_EX_CLIENTEDGE, ID_DOCUMENT);
        if (g_document == NULL) {
            g_document = create_child(L"EDIT", L"",
                document_style, WS_EX_CLIENTEDGE, ID_DOCUMENT);
        }
        g_results = create_child(L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE |
            ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL,
            WS_EX_CLIENTEDGE, ID_RESULTS);
        g_inspector = create_child(L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE |
            ES_AUTOVSCROLL | ES_READONLY | ES_NOHIDESEL,
            WS_EX_CLIENTEDGE, ID_INSPECTOR);
        g_path_label = create_child(L"STATIC", L"No source selected",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
            0, ID_PATH_LABEL);
        g_search = create_child(L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            WS_EX_CLIENTEDGE, ID_SEARCH);
        g_open_button = create_child(L"BUTTON", L"OPEN SOURCE",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, ID_OPEN);
        g_find_button = create_child(L"BUTTON", L"SEARCH · C11",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, ID_FIND);
        g_clear_button = create_child(L"BUTTON", L"CLEAR",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, ID_CLEAR);
        g_save_button = create_child(L"BUTTON", L"SAVE DRAFT",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, ID_SAVE_DRAFT);
        g_status = create_child(L"STATIC", L"Starting Kaskad Workbench…",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
            0, ID_STATUS);
        g_library_label = create_child(L"STATIC", L"LIBRARY  /  CANONICAL SOURCES",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
            0, ID_LIBRARY_LABEL);
        g_workbench_label = create_child(L"STATIC", L"WORKBENCH  /  EDITABLE COPY",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
            0, ID_WORKBENCH_LABEL);
        g_inspector_label = create_child(L"STATIC", L"INSPECTOR  /  PROVENANCE & BOUNDARY",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
            0, ID_INSPECTOR_LABEL);
        g_results_label = create_child(L"STATIC", L"SEARCH OUTPUT  /  NATIVE C11",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
            0, ID_RESULTS_LABEL);

        if (g_source_list == NULL || g_document == NULL || g_results == NULL ||
            g_inspector == NULL || g_path_label == NULL || g_search == NULL ||
            g_open_button == NULL || g_save_button == NULL || g_find_button == NULL || g_clear_button == NULL ||
            g_status == NULL || g_library_label == NULL || g_workbench_label == NULL ||
            g_inspector_label == NULL || g_results_label == NULL) {
            return -1;
        }

        SendMessageW(g_source_list, LB_SETITEMHEIGHT, 0, (LPARAM)scale_for_dpi(window, 42));
        SendMessageW(g_document, EM_SETLIMITTEXT, KW_MAX_FILE_BYTES, 0);
        SendMessageW(g_document, EM_SETMODIFY, FALSE, 0);
        SendMessageW(g_results, EM_SETLIMITTEXT, KW_SEARCH_OUTPUT_CAP, 0);
        SendMessageW(g_inspector, EM_SETLIMITTEXT, 8192, 0);
        SendMessageW(g_search, EM_SETLIMITTEXT, 256, 0);
        EnableWindow(g_find_button, FALSE);

        apply_font(g_source_list, g_ui_font);
        apply_font(g_document, g_mono_font);
        apply_font(g_results, g_mono_font);
        apply_font(g_inspector, g_ui_font);
        apply_font(g_path_label, g_mono_font);
        apply_font(g_search, g_ui_font);
        apply_font(g_open_button, g_ui_font);
        apply_font(g_find_button, g_ui_font);
        apply_font(g_clear_button, g_ui_font);
        apply_font(g_save_button, g_ui_font);
        apply_font(g_status, g_ui_font);
        apply_font(g_library_label, g_heading_font);
        apply_font(g_workbench_label, g_heading_font);
        apply_font(g_inspector_label, g_heading_font);
        apply_font(g_results_label, g_heading_font);

        if (g_document != NULL) {
            SendMessageW(g_document, EM_SETBKGNDCOLOR, 0, COLOR_WORK);
        }
        refresh_fonts_for_dpi(window);
        populate_sources();
        layout_controls(window);
        SendMessageW(g_source_list, LB_SETCURSEL, 0, 0);
        open_catalog_item(kw_catalog_sources(NULL));
        SetFocus(g_search);
        return 0;
    }
    case WM_SIZE:
    case WM_DPICHANGED:
        if (message == WM_DPICHANGED) {
            const RECT *suggested = (const RECT *)lparam;
            if (suggested != NULL) {
                SetWindowPos(window, NULL, suggested->left, suggested->top,
                    suggested->right - suggested->left,
                    suggested->bottom - suggested->top,
                    SWP_NOZORDER | SWP_NOACTIVATE);
            }
            refresh_fonts_for_dpi(window);
        }
        if (g_source_list != NULL && g_document != NULL && g_results != NULL) {
            layout_controls(window);
        }
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *limits = (MINMAXINFO *)lparam;
        limits->ptMinTrackSize.x = scale_for_dpi(window, 860);
        limits->ptMinTrackSize.y = scale_for_dpi(window, 660);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wparam) == ID_SOURCE_LIST &&
            HIWORD(wparam) == LBN_SELCHANGE) {
            const LRESULT selected = SendMessageW(g_source_list, LB_GETCURSEL, 0, 0);
            const LRESULT source_index = selected == LB_ERR
                ? LB_ERR : SendMessageW(g_source_list, LB_GETITEMDATA,
                                        (WPARAM)selected, 0);
            size_t count;
            const kw_source *sources = kw_catalog_sources(&count);
            if (source_index != LB_ERR && source_index >= 0 &&
                (size_t)source_index < count) {
                open_catalog_item(&sources[(size_t)source_index]);
            }
            return 0;
        }
        if (LOWORD(wparam) == ID_FOCUS_SEARCH && HIWORD(wparam) == 1u) {
            SetFocus(g_search);
            SendMessageW(g_search, EM_SETSEL, 0, -1);
            return 0;
        }
        if (LOWORD(wparam) == ID_OPEN &&
            (HIWORD(wparam) == BN_CLICKED || HIWORD(wparam) == 1u)) {
            open_external_source();
            return 0;
        }
        if (LOWORD(wparam) == ID_FIND &&
            (HIWORD(wparam) == BN_CLICKED || HIWORD(wparam) == 1u)) {
            search_current_source();
            return 0;
        }
        if (LOWORD(wparam) == ID_SAVE_DRAFT && HIWORD(wparam) == BN_CLICKED) {
            save_draft_file();
            return 0;
        }
        if (LOWORD(wparam) == ID_DOCUMENT && HIWORD(wparam) == EN_CHANGE) {
            g_document_dirty = SendMessageW(g_document, EM_GETMODIFY, 0, 0) != 0;
            EnableWindow(g_find_button,
                g_document_is_file && g_path_is_searchable && !g_document_dirty &&
                GetWindowTextLengthW(g_search) > 0 ? TRUE : FALSE);
            if (g_document_dirty) {
                set_status(L"Unsaved draft edits. Save Draft to write a separate user-owned file.");
            }
            return 0;
        }
        if (LOWORD(wparam) == ID_CLEAR && HIWORD(wparam) == BN_CLICKED) {
            SetWindowTextW(g_search, L"");
            SetWindowTextW(g_results,
                L"Search output cleared. The selected source remains unchanged.");
            set_status(L"Search output cleared.");
            return 0;
        }
        if (LOWORD(wparam) == ID_SEARCH && HIWORD(wparam) == EN_CHANGE) {
            const int has_query = GetWindowTextLengthW(g_search) > 0;
            EnableWindow(g_find_button,
                g_document_is_file && g_path_is_searchable && !g_document_dirty && has_query ? TRUE : FALSE);
            return 0;
        }
        break;
    case WM_DRAWITEM: {
        const DRAWITEMSTRUCT *item = (const DRAWITEMSTRUCT *)lparam;
        if (item != NULL && item->CtlType == ODT_BUTTON) {
            draw_button(item);
            return TRUE;
        }
        if (item != NULL && item->CtlID == ID_SOURCE_LIST) {
            draw_source_row(item);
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
        SetBkMode(dc, OPAQUE);
        if (control == g_status || control == g_path_label) {
            SetTextColor(dc, COLOR_MUTED);
            SetBkColor(dc, KW_COLOR_BACKGROUND);
            return (LRESULT)g_background_brush;
        }
        if (control == g_library_label || control == g_workbench_label ||
            control == g_inspector_label || control == g_results_label) {
            SetTextColor(dc, COLOR_ACCENT);
            SetBkColor(dc, KW_COLOR_BACKGROUND);
            return (LRESULT)g_background_brush;
        }
        SetTextColor(dc, COLOR_TEXT);
        SetBkColor(dc, COLOR_PANEL);
        return (LRESULT)g_panel_brush;
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wparam;
        HWND control = (HWND)lparam;
        if (control == g_document) {
            SetTextColor(dc, COLOR_TEXT);
            SetBkColor(dc, COLOR_WORK);
            return (LRESULT)g_work_brush;
        }
        if (control == g_search) {
            SetTextColor(dc, COLOR_ACCENT);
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
        HFONT previous_font;
        GetClientRect(window, &client);
        header = client;
        header.bottom = scale_for_dpi(window, 52);
        FillRect(dc, &client, g_background_brush);
        FillRect(dc, &header, g_header_brush);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, COLOR_GOLD);
        previous_font = (HFONT)SelectObject(dc, g_heading_font);
        TextOutW(dc, scale_for_dpi(window, 18), scale_for_dpi(window, 13), L"KASKAD", 6);
        SelectObject(dc, g_ui_font);
        SetTextColor(dc, COLOR_MUTED);
        {
            static const wchar_t header_text[] = L"NATIVE RESEARCH WORKBENCH  /  C11 · WIN32";
            TextOutW(dc, scale_for_dpi(window, 118), scale_for_dpi(window, 16),
                     header_text, (int)(sizeof(header_text) / sizeof(header_text[0]) - 1u));
        }
        MoveToEx(dc, scale_for_dpi(window, 16), scale_for_dpi(window, 51), NULL);
        LineTo(dc, client.right - scale_for_dpi(window, 16), scale_for_dpi(window, 51));
        if (g_layout_left_edge > 0) {
            separator.left = g_layout_left_edge;
            separator.right = g_layout_left_edge + scale_for_dpi(window, 1);
            separator.top = scale_for_dpi(window, 112);
            separator.bottom = client.bottom - scale_for_dpi(window, 46);
            FillRect(dc, &separator, g_panel_brush);
        }
        if (g_layout_right_edge > 0 && g_layout_right_edge < client.right) {
            separator.left = g_layout_right_edge;
            separator.right = g_layout_right_edge + scale_for_dpi(window, 1);
            separator.top = scale_for_dpi(window, 112);
            separator.bottom = client.bottom - scale_for_dpi(window, 46);
            FillRect(dc, &separator, g_panel_brush);
        }
        SelectObject(dc, previous_font);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY:
        // Tear down the HWND tree here, but release process-wide GDI and
        // RichEdit resources after the message loop has fully returned.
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
            !set_dpi_context((HANDLE)(LONG_PTR)-4)) { /* PER_MONITOR_AWARE_V2 */
            (void)SetProcessDPIAware();
        }
    }

    if (!kw_catalog_validate() || !fa_registry_validate()) {
        MessageBoxW(NULL,
            L"A Kaskad native registry failed validation. The workbench was not started.",
            L"Kaskad Research Workbench", MB_ICONERROR | MB_OK);
        return 2;
    }

    g_background_brush = CreateSolidBrush(KW_COLOR_BACKGROUND);
    g_header_brush = CreateSolidBrush(COLOR_HEADER);
    g_panel_brush = CreateSolidBrush(COLOR_PANEL);
    g_work_brush = CreateSolidBrush(COLOR_WORK);
    g_input_brush = CreateSolidBrush(COLOR_INPUT);
    g_selected_brush = CreateSolidBrush(COLOR_SELECTED);
    g_button_brush = CreateSolidBrush(COLOR_BUTTON);
    g_ui_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_heading_font = CreateFontW(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_mono_font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                              CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              FIXED_PITCH | FF_MODERN, L"Consolas");
    g_rich_edit_module = LoadLibraryW(L"Msftedit.dll");

    if (g_background_brush == NULL || g_header_brush == NULL ||
        g_panel_brush == NULL || g_work_brush == NULL ||
        g_input_brush == NULL || g_selected_brush == NULL ||
        g_button_brush == NULL || g_ui_font == NULL ||
        g_heading_font == NULL || g_mono_font == NULL) {
        MessageBoxW(NULL, L"The native UI resources could not be initialized.",
                    L"Kaskad Research Workbench", MB_ICONERROR | MB_OK);
        if (g_rich_edit_module != NULL) FreeLibrary(g_rich_edit_module);
        if (g_ui_font != NULL) DeleteObject(g_ui_font);
        if (g_heading_font != NULL) DeleteObject(g_heading_font);
        if (g_mono_font != NULL) DeleteObject(g_mono_font);
        if (g_background_brush != NULL) DeleteObject(g_background_brush);
        if (g_header_brush != NULL) DeleteObject(g_header_brush);
        if (g_panel_brush != NULL) DeleteObject(g_panel_brush);
        if (g_work_brush != NULL) DeleteObject(g_work_brush);
        if (g_input_brush != NULL) DeleteObject(g_input_brush);
        if (g_selected_brush != NULL) DeleteObject(g_selected_brush);
        if (g_button_brush != NULL) DeleteObject(g_button_brush);
        return 2;
    }

    discover_repository_root();
    ZeroMemory(&window_class, sizeof(window_class));
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = g_background_brush;
    window_class.lpszClassName = KW_WINDOW_CLASS;
    if (RegisterClassW(&window_class) == 0) {
        MessageBoxW(NULL, L"The native window class could not be registered.",
                    L"Kaskad Research Workbench", MB_ICONERROR | MB_OK);
        return 2;
    }

    g_window = CreateWindowExW(0, KW_WINDOW_CLASS,
        L"Kaskad | Native Research Workbench",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
        1440, 920, NULL, NULL, instance, NULL);
    if (g_window == NULL) {
        MessageBoxW(NULL, L"The native workbench window could not be created.",
                    L"Kaskad Research Workbench", MB_ICONERROR | MB_OK);
        return 2;
    }
    {
        ACCEL accelerators[4];
        accelerators[0].fVirt = FVIRTKEY;
        accelerators[0].key = VK_F5;
        accelerators[0].cmd = ID_FIND;
        accelerators[1].fVirt = FVIRTKEY | FCONTROL;
        accelerators[1].key = (WORD)'F';
        accelerators[1].cmd = ID_FOCUS_SEARCH;
        accelerators[2].fVirt = FVIRTKEY;
        accelerators[2].key = VK_ESCAPE;
        accelerators[2].cmd = ID_CLEAR;
        accelerators[3].fVirt = FVIRTKEY | FCONTROL;
        accelerators[3].key = (WORD)'O';
        accelerators[3].cmd = ID_OPEN;
        g_accelerators = CreateAcceleratorTableW(accelerators, 4);
    }
    ShowWindow(g_window, show_command);
    UpdateWindow(g_window);

    while ((message_result = (int)GetMessageW(&message, NULL, 0, 0)) > 0) {
        if (g_accelerators == NULL ||
            !TranslateAcceleratorW(g_window, g_accelerators, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    if (g_accelerators != NULL) {
        DestroyAcceleratorTable(g_accelerators);
        g_accelerators = NULL;
    }
    if (g_rich_edit_module != NULL) {
        FreeLibrary(g_rich_edit_module);
        g_rich_edit_module = NULL;
    }
    if (g_ui_font != NULL) DeleteObject(g_ui_font);
    if (g_heading_font != NULL) DeleteObject(g_heading_font);
    if (g_mono_font != NULL) DeleteObject(g_mono_font);
    if (g_background_brush != NULL) DeleteObject(g_background_brush);
    if (g_header_brush != NULL) DeleteObject(g_header_brush);
    if (g_panel_brush != NULL) DeleteObject(g_panel_brush);
    if (g_work_brush != NULL) DeleteObject(g_work_brush);
    if (g_input_brush != NULL) DeleteObject(g_input_brush);
    if (g_selected_brush != NULL) DeleteObject(g_selected_brush);
    if (g_button_brush != NULL) DeleteObject(g_button_brush);
    return message_result == -1 ? 2 : (int)message.wParam;
}
