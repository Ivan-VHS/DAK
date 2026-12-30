#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "vhs_language_host.h"

#define ID_LANGUAGE_LIST 1001
#define ID_DETAILS 1002
#define ID_DISCOVER 1003
#define ID_TOOLCHAIN_REPORT 1004
#define ID_STATUS 1005
#define ID_OPEN_SOURCE 1006

typedef struct {
    const char *id;
    const char *name;
    const char *extensions;
} foundry_language_row;

static const foundry_language_row LANGUAGES[] = {
    {"reaper", "Reaper", ".rpr"},
    {"pytyliki", "Pytyliki", ".ptl"},
    {"c", "C", ".c .h"},
    {"cpp20", "C++20", ".cpp .cc .cxx .hpp"},
    {"rust", "Rust", ".rs"},
    {"python", "Python", ".py"},
    {"javascript", "JavaScript", ".js .mjs .cjs"},
    {"typescript", "TypeScript", ".ts .tsx"},
    {"go", "Go", ".go"},
    {"java", "Java", ".java"},
    {"csharp", "C#", ".cs"},
    {"swift", "Swift", ".swift"},
    {"kotlin", "Kotlin", ".kt .kts"},
    {"zig", "Zig", ".zig"},
    {"lua", "Lua", ".lua"},
    {"ruby", "Ruby", ".rb"},
    {"php", "PHP", ".php"},
    {"fortran", "Fortran", ".f .f90 .f95"},
    {"julia", "Julia", ".jl"},
    {"haskell", "Haskell", ".hs"},
    {"ocaml", "OCaml", ".ml .mli"},
    {"erlang", "Erlang", ".erl .hrl"},
    {"elixir", "Elixir", ".ex .exs"},
    {"dart", "Dart", ".dart"},
    {"scala", "Scala", ".scala .sc"},
    {"bash", "Bash", ".sh .bash"},
    {"powershell", "PowerShell", ".ps1 .psm1"},
    {"sql", "SQL", ".sql"},
    {"wasm", "WebAssembly", ".wasm"}
};

static const char *TOOLCHAINS[] = {
    "clang.exe", "clang++.exe", "gcc.exe", "g++.exe", "cl.exe",
    "rustc.exe", "python.exe", "node.exe", "go.exe", "javac.exe",
    "java.exe", "dotnet.exe", "swiftc.exe", "lua.exe", "ruby.exe",
    "php.exe", "gfortran.exe", "julia.exe", "ghc.exe", "ocamlc.exe",
    "erlc.exe", "elixir.exe", "dart.exe", "scala.exe", "scalac.exe",
    "bash.exe", "pwsh.exe", "sqlite3.exe", "wasmtime.exe", "wasmer.exe",
    "zig.exe"
};

static HINSTANCE g_instance;
static HWND g_language_list;
static HWND g_details;
static HWND g_toolchain_report;
static HWND g_status;

static const struct {
    const wchar_t *extension;
    const wchar_t *language_id;
} SOURCE_EXTENSION_MAP[] = {
    {L".rpr", L"reaper"}, {L".ptl", L"pytyliki"},
    {L".c", L"c"}, {L".h", L"c"}, {L".cc", L"cpp20"}, {L".cpp", L"cpp20"},
    {L".cxx", L"cpp20"}, {L".hpp", L"cpp20"}, {L".rs", L"rust"},
    {L".py", L"python"}, {L".js", L"javascript"}, {L".mjs", L"javascript"},
    {L".cjs", L"javascript"}, {L".ts", L"typescript"}, {L".tsx", L"typescript"},
    {L".go", L"go"}, {L".java", L"java"}, {L".cs", L"csharp"},
    {L".swift", L"swift"}, {L".kt", L"kotlin"}, {L".kts", L"kotlin"},
    {L".zig", L"zig"}, {L".lua", L"lua"}, {L".rb", L"ruby"},
    {L".php", L"php"}, {L".f", L"fortran"}, {L".f90", L"fortran"},
    {L".f95", L"fortran"}, {L".jl", L"julia"}, {L".hs", L"haskell"},
    {L".ml", L"ocaml"}, {L".mli", L"ocaml"}, {L".erl", L"erlang"},
    {L".hrl", L"erlang"}, {L".ex", L"elixir"}, {L".exs", L"elixir"},
    {L".dart", L"dart"}, {L".scala", L"scala"}, {L".sc", L"scala"},
    {L".sh", L"bash"}, {L".bash", L"bash"}, {L".ps1", L"powershell"},
    {L".psm1", L"powershell"}, {L".sql", L"sql"}, {L".wasm", L"wasm"}
};

static void set_status(const wchar_t *message) {
    if (g_status != NULL) SetWindowTextW(g_status, message);
}

static int append_ui_text(wchar_t *buffer, size_t capacity,
                          size_t *length, const wchar_t *value) {
    size_t amount;
    if (buffer == NULL || length == NULL || value == NULL) return 0;
    amount = wcslen(value);
    if (*length >= capacity || amount >= capacity - *length) return 0;
    memcpy(buffer + *length, value, amount * sizeof(wchar_t));
    *length += amount;
    buffer[*length] = L'\0';
    return 1;
}

static const wchar_t *language_for_source_path(const wchar_t *path) {
    const wchar_t *extension = wcsrchr(path, L'.');
    const wchar_t *slash = wcsrchr(path, L'\\');
    const wchar_t *forward_slash = wcsrchr(path, L'/');
    size_t index;
    if (forward_slash != NULL && (slash == NULL || forward_slash > slash))
        slash = forward_slash;
    if (extension == NULL || (slash != NULL && extension < slash))
        return L"unclassified";
    for (index = 0u; index < sizeof(SOURCE_EXTENSION_MAP) / sizeof(SOURCE_EXTENSION_MAP[0]); ++index) {
        if (_wcsicmp(extension, SOURCE_EXTENSION_MAP[index].extension) == 0)
            return SOURCE_EXTENSION_MAP[index].language_id;
    }
    return L"unclassified";
}

static void inspect_source_file(HWND owner) {
    OPENFILENAMEW dialog;
    wchar_t selected_path[PL_VLF_PATH_CAP];
    static const wchar_t file_filter[] =
        L"All source and module files\0*.rpr;*.ptl;*.c;*.h;*.cpp;*.rs;*.py;*.js;*.ts;*.go;*.java;*.cs;*.swift;*.kt;*.zig;*.wasm;*.sql;*.*\0"
        L"All files\0*.*\0\0";
    HANDLE file = INVALID_HANDLE_VALUE;
    LARGE_INTEGER file_size;
    unsigned char *bytes = NULL;
    wchar_t *wide_source = NULL;
    DWORD bytes_read = 0u;
    wchar_t preview[16384];
    wchar_t header[2048];
    const wchar_t *language;
    size_t preview_length = 0u;
    int decoded_length;
    size_t display_length;
    int is_binary = 0;

    preview[0] = L'\0';
    memset(&dialog, 0, sizeof(dialog));
    memset(selected_path, 0, sizeof(selected_path));
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = file_filter;
    dialog.lpstrFile = selected_path;
    dialog.nMaxFile = (DWORD)(sizeof(selected_path) / sizeof(selected_path[0]));
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
                   OFN_HIDEREADONLY;
    if (!GetOpenFileNameW(&dialog)) return;

    language = language_for_source_path(selected_path);
    file = CreateFileW(selected_path, GENERIC_READ, FILE_SHARE_READ, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
                       NULL);
    if (file == INVALID_HANDLE_VALUE) {
        set_status(L"Source inspection failed: the selected file could not be opened read-only.");
        return;
    }
    if (!GetFileSizeEx(file, &file_size) || file_size.QuadPart < 0 ||
        file_size.QuadPart > 1048576) {
        CloseHandle(file);
        set_status(L"Source inspection rejected: file size must be between 0 and 1 MiB.");
        return;
    }
    bytes = (unsigned char *)malloc((size_t)file_size.QuadPart + 1u);
    if (bytes == NULL) {
        CloseHandle(file);
        set_status(L"Source inspection failed: memory allocation was unavailable.");
        return;
    }
    if (file_size.QuadPart != 0 &&
        (!ReadFile(file, bytes, (DWORD)file_size.QuadPart, &bytes_read, NULL) ||
         bytes_read != (DWORD)file_size.QuadPart)) {
        CloseHandle(file);
        free(bytes);
        set_status(L"Source inspection failed: incomplete read.");
        return;
    }
    CloseHandle(file);
    bytes[(size_t)file_size.QuadPart] = 0u;
    if (memchr(bytes, 0, (size_t)file_size.QuadPart) != NULL)
        is_binary = 1;

    (void)swprintf(header, sizeof(header) / sizeof(header[0]),
        L"SOURCE: %ls\r\nLANGUAGE PROFILE: %ls\r\nSIZE: %lld bytes\r\n"
        L"INTAKE STATE: INSPECTED\r\nEXECUTION: NOT STARTED\r\n\r\n",
        selected_path, language, (long long)file_size.QuadPart);
    (void)append_ui_text(preview, sizeof(preview) / sizeof(preview[0]),
                         &preview_length, header);

    if (is_binary) {
        (void)append_ui_text(preview, sizeof(preview) / sizeof(preview[0]),
                             &preview_length,
                             L"Binary payload detected. The content is preserved as data and is not loaded or executed.");
        set_status(L"Binary source inspected. Adapter validation and an explicit execution plan are still required.");
    } else if (file_size.QuadPart == 0) {
        (void)append_ui_text(preview, sizeof(preview) / sizeof(preview[0]),
                             &preview_length, L"Empty UTF-8 source file. No code was executed.");
        set_status(L"Empty source inspected. No parsing, compilation or execution was started.");
    } else {
        wide_source = (wchar_t *)calloc((size_t)file_size.QuadPart + 1u, sizeof(wchar_t));
        if (wide_source == NULL) {
            free(bytes);
            set_status(L"Source inspection failed: UTF-8 preview allocation was unavailable.");
            return;
        }
        decoded_length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            (const char *)bytes, (int)file_size.QuadPart,
            wide_source, (int)((size_t)file_size.QuadPart + 1u));
        if (decoded_length <= 0) {
            (void)append_ui_text(preview, sizeof(preview) / sizeof(preview[0]),
                                 &preview_length,
                                 L"Text preview unavailable: source is not valid UTF-8. No code was executed.");
            set_status(L"Source inspected as opaque bytes: UTF-8 validation failed.");
        } else {
            display_length = (size_t)decoded_length;
            if (display_length > 12000u) display_length = 12000u;
            if (display_length >= (sizeof(preview) / sizeof(preview[0])) - preview_length)
                display_length = (sizeof(preview) / sizeof(preview[0])) - preview_length - 1u;
            memcpy(preview + preview_length, wide_source,
                   display_length * sizeof(wchar_t));
            preview_length += display_length;
            preview[preview_length] = L'\0';
            if ((size_t)decoded_length > display_length) {
                (void)append_ui_text(preview, sizeof(preview) / sizeof(preview[0]),
                                     &preview_length, L"\r\n\r\n[Preview truncated; original file is unchanged.]");
            }
            set_status(L"Source inspected in place only. No copy, parsing, compilation or execution was started.");
        }
    }
    SetWindowTextW(g_details, preview);
    free(wide_source);
    free(bytes);
}

static void show_language(size_t index) {
    wchar_t text[2048];
    const foundry_language_row *language;
    if (index >= sizeof(LANGUAGES) / sizeof(LANGUAGES[0])) return;
    language = &LANGUAGES[index];
    (void)swprintf(text, sizeof(text) / sizeof(text[0]),
        L"LANGUAGE ID: %S\r\n"
        L"NAME: %S\r\n"
        L"EXTENSIONS: %S\r\n\r\n"
        L"REGISTRY STATE: CATALOGUED\r\n"
        L"ADAPTER STATE: NOT VERIFIED\r\n"
        L"EXECUTION: DISABLED\r\n\r\n"
        L"To enable execution, install a signed adapter, pass positive, negative "
        L"and boundary conformance cases, resolve a compatible toolchain, and "
        L"obtain an isolated host execution plan.",
        language->id, language->name, language->extensions);
    SetWindowTextW(g_details, text);
}

static void discover_toolchains(void) {
    wchar_t report[4096];
    size_t used = 0u;
    size_t i;
    report[0] = L'\0';
    for (i = 0u; i < sizeof(TOOLCHAINS) / sizeof(TOOLCHAINS[0]); ++i) {
        const char *candidate[1] = { TOOLCHAINS[i] };
        char path[PL_VLF_PATH_CAP];
        pl_vlf_status status = pl_vlf_toolchain_discover(candidate, 1u, path, sizeof(path));
        wchar_t line[1024];
        if (status == PL_VLF_OK) {
            char digest[PL_VLF_DIGEST_CAP];
            pl_vlf_status digest_status = pl_vlf_toolchain_digest(path, digest);
            if (digest_status == PL_VLF_OK) {
                (void)swprintf(line, sizeof(line) / sizeof(line[0]),
                               L"[FOUND / HASHED] %S\r\n       %S\r\n       SHA-256: %S\r\n",
                               TOOLCHAINS[i], path, digest);
            } else {
                (void)swprintf(line, sizeof(line) / sizeof(line[0]),
                               L"[FOUND / UNVERIFIED] %S\r\n       %S\r\n",
                               TOOLCHAINS[i], path);
            }
        } else {
            (void)swprintf(line, sizeof(line) / sizeof(line[0]),
                           L"[NOT FOUND] %S\r\n", TOOLCHAINS[i]);
        }
        if (!append_ui_text(report, sizeof(report) / sizeof(report[0]),
                            &used, line)) break;
    }
    SetWindowTextW(g_toolchain_report, report);
    set_status(L"Read-only discovery and SHA-256 only. No version probe, install or execution occurs.");
}

static LRESULT CALLBACK foundry_window_proc(HWND window, UINT message,
                                             WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_CREATE: {
            size_t i;
            CreateWindowW(L"STATIC", L"VHS FOUNDRY  /  LANGUAGE WORKSPACE",
                WS_CHILD | WS_VISIBLE, 24, 18, 700, 34, window, NULL, g_instance, NULL);
            CreateWindowW(L"STATIC", L"LANGUAGE REGISTRY",
                WS_CHILD | WS_VISIBLE, 24, 68, 260, 22, window, NULL, g_instance, NULL);
            g_language_list = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
                24, 94, 290, 470, window, (HMENU)(INT_PTR)ID_LANGUAGE_LIST, g_instance, NULL);
            g_details = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", NULL,
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                WS_VSCROLL,
                334, 94, 650, 260, window, (HMENU)(INT_PTR)ID_DETAILS, g_instance, NULL);
            CreateWindowW(L"STATIC", L"TOOLCHAIN DISCOVERY",
                WS_CHILD | WS_VISIBLE, 334, 370, 300, 22, window, NULL, g_instance, NULL);
            g_toolchain_report = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", NULL,
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                WS_VSCROLL,
                334, 396, 650, 168, window, (HMENU)(INT_PTR)ID_TOOLCHAIN_REPORT,
                g_instance, NULL);
            CreateWindowW(L"BUTTON", L"Discover toolchains",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                24, 580, 190, 34, window, (HMENU)(INT_PTR)ID_DISCOVER, g_instance, NULL);
            CreateWindowW(L"BUTTON", L"Open source / Inspect",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                224, 580, 190, 34, window, (HMENU)(INT_PTR)ID_OPEN_SOURCE, g_instance, NULL);
            g_status = CreateWindowW(L"STATIC",
                L"Inspect mode. Imported code is never executed during intake.",
                WS_CHILD | WS_VISIBLE,
                24, 632, 960, 24, window, (HMENU)(INT_PTR)ID_STATUS, g_instance, NULL);

            for (i = 0u; i < sizeof(LANGUAGES) / sizeof(LANGUAGES[0]); ++i) {
                wchar_t label[160];
                (void)swprintf(label, sizeof(label) / sizeof(label[0]),
                               L"%S  —  %S", LANGUAGES[i].id, LANGUAGES[i].name);
                (void)SendMessageW(g_language_list, LB_ADDSTRING, 0, (LPARAM)label);
            }
            (void)SendMessageW(g_language_list, LB_SETCURSEL, 0, 0);
            show_language(0u);
            discover_toolchains();
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wparam) == ID_DISCOVER) {
                discover_toolchains();
                return 0;
            }
            if (LOWORD(wparam) == ID_OPEN_SOURCE) {
                inspect_source_file(window);
                return 0;
            }
            if (LOWORD(wparam) == ID_LANGUAGE_LIST && HIWORD(wparam) == LBN_SELCHANGE) {
                LRESULT selected = SendMessageW(g_language_list, LB_GETCURSEL, 0, 0);
                if (selected != LB_ERR) show_language((size_t)selected);
                return 0;
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(window, message, wparam, lparam);
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show) {
    WNDCLASSW window_class;
    HWND window;
    MSG message;
    INITCOMMONCONTROLSEX controls;
    (void)previous;
    (void)command_line;
    g_instance = instance;

    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_STANDARD_CLASSES;
    (void)InitCommonControlsEx(&controls);

    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = foundry_window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = L"VhsFoundryWindow";
    if (!RegisterClassW(&window_class)) return 1;

    window = CreateWindowExW(0, window_class.lpszClassName, L"VHS Foundry",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1030, 720,
        NULL, NULL, instance, NULL);
    if (window == NULL) return 1;
    ShowWindow(window, show);
    UpdateWindow(window);

    while (GetMessageW(&message, NULL, 0u, 0u) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return (int)message.wParam;
}
