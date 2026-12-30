#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winreg.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "core.h"
#include "processor.h"
#include "metric_geometry.h"
#include "metric_registry.h"
#include "embedded.h"
#include "ui_ux_policy.h"
#include "mora_theme.h"

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

#define ID_PROFILE 1001
#define ID_SUITE 1002
#define ID_REVIEW 1003
#define ID_CLEAR 1012
#define ID_SAVE_REPORT 1013
#define ID_METRIC_LAB 1014
#define ID_EMBEDDED 1015
#define ID_THEME 1016
#define ID_MOTION 1017
#define ID_QUICK_BENCH 1020
#define ID_COPY_LOG 1021
#define ID_SAVE_LOG 1022
#define ID_ZOOM_IN 1023
#define ID_ZOOM_OUT 1024
#define ID_ZOOM_RESET 1025
#define ID_PROCESS_CONTEXT 1026
#define ID_ABOUT 1027
#define ID_EXPORT_CSV 1028
#define ID_MOTION_REDUCE 1301
#define ID_MOTION_ECO 1302
#define ID_MOTION_SYNC 1303
#define ID_MOTION_SAVE 1304
#define ID_MOTION_EXPRESSIVE 1306
#define ID_MOTION_CANCEL 1305
#define ID_MOTION_MODE 1306
#define ID_HOTKEY_SCAN 1401
#define ID_HOTKEY_SUITE 1402
#define ID_HOTKEY_SAVE 1403
#define ID_HOTKEY_CLEAR 1404
#define ID_HOTKEY_MOTION 1405
#define ID_HOTKEY_ZOOM_IN 1406
#define ID_HOTKEY_ZOOM_OUT 1407
#define ID_HOTKEY_ZOOM_RESET 1408

static HWND g_log;
static HWND g_main;
static HFONT g_font;
static HFONT g_log_font;
static int g_log_font_size = 14;
static HFONT g_brand_font;
static HBRUSH g_page_brush, g_input_brush, g_log_brush;
static int g_dark_mode = 1;
static int g_reduce_motion = 0;
static int g_eco_visuals = 0;
static int g_motion_mode = 0; /* 0 Normal, 1 Expressive, 2 Reduced Motion */
static HWND g_motion_dialog = NULL;
static HWND g_motion_mode_combo = NULL;
static HWND g_motion_eco_check = NULL;
static HWND g_motion_expressive_check = NULL;

static COLORREF page_color(void) { return g_dark_mode ? MORA_IMPERIAL_TONIC : MORA_LIGHT_PAGE; }
static COLORREF header_color(void) { return g_dark_mode ? MORA_IMPERIAL_HEADER : MORA_LIGHT_HEADER; }
static COLORREF contrast_safe_text(COLORREF proposed, COLORREF background) {
    if (pl_ui_text_contrast_meets(
        GetRValue(proposed), GetGValue(proposed), GetBValue(proposed),
        GetRValue(background), GetGValue(background), GetBValue(background), 0))
        return proposed;
    const COLORREF black = RGB(0,0,0);
    const COLORREF white = RGB(255,255,255);
    const double black_ratio = pl_ui_contrast_ratio_rgb(
        0,0,0,GetRValue(background),GetGValue(background),GetBValue(background));
    const double white_ratio = pl_ui_contrast_ratio_rgb(
        255,255,255,GetRValue(background),GetGValue(background),GetBValue(background));
    return black_ratio >= white_ratio ? black : white;
}
static COLORREF text_color(void) {
    return contrast_safe_text(
        g_dark_mode ? MORA_IMPERIAL_TEXT : MORA_LIGHT_TEXT, page_color()
    );
}
static COLORREF input_color(void) { return g_dark_mode ? MORA_IMPERIAL_SURFACE : MORA_LIGHT_SURFACE; }
static COLORREF log_color(void) { return g_dark_mode ? MORA_IMPERIAL_LOG : MORA_LIGHT_LOG; }
static COLORREF blue_color(void) { return g_dark_mode ? MORA_IMPERIAL_DOMINANT : MORA_LIGHT_BRAND; }
static COLORREF blue_hover_color(void) { return g_dark_mode ? MORA_IMPERIAL_BRAND_HOVER : MORA_LIGHT_BRAND_HOVER; }
static COLORREF red_color(void) { return g_dark_mode ? MORA_IMPERIAL_ERROR : MORA_LIGHT_ERROR; }
static COLORREF red_hover_color(void) { return g_dark_mode ? MORA_IMPERIAL_SIGNAL : MORA_LIGHT_SIGNAL; }
static COLORREF border_color(void) { return g_dark_mode ? MORA_IMPERIAL_BORDER : MORA_LIGHT_BORDER; }
static COLORREF button_ink(int primary, int danger) {
    if (primary) return g_dark_mode ? MORA_IMPERIAL_ON_BRAND : MORA_LIGHT_ON_BRAND;
    if (danger) return g_dark_mode ? MORA_IMPERIAL_ON_SIGNAL : MORA_LIGHT_ON_SIGNAL;
    return g_dark_mode ? MORA_IMPERIAL_SECONDARY : blue_color();
}
static int primary_button(UINT id) {
    return id==ID_PROFILE || id==ID_SUITE || id==ID_REVIEW || id==ID_SAVE_REPORT;
}
static void request_dpi_awareness(void) {
    HMODULE user32=GetModuleHandleA("user32.dll");
    if (user32) {
        typedef BOOL (WINAPI *dpi_context_fn)(HANDLE);
        dpi_context_fn set_context=(dpi_context_fn)GetProcAddress(user32,"SetProcessDpiAwarenessContext");
        if (set_context) { (void)set_context((HANDLE)(LONG_PTR)-4); return; }
    }
    SetProcessDPIAware();
}

static int apply_native_backdrop(HWND window) {
    HMODULE dwmapi = LoadLibraryA("dwmapi.dll");
    if (!dwmapi) return 0;

    typedef HRESULT (WINAPI *dwm_set_window_attribute_fn)(
        HWND, DWORD, LPCVOID, DWORD
    );
    dwm_set_window_attribute_fn set_attribute =
        (dwm_set_window_attribute_fn)GetProcAddress(dwmapi, "DwmSetWindowAttribute");
    if (!set_attribute) {
        FreeLibrary(dwmapi);
        return 0;
    }

    const DWORD backdrop_type = MORA_GLASS_BACKDROP_MAIN_WINDOW;
    const HRESULT result = set_attribute(
        window, MORA_GLASS_BACKDROP_ATTRIBUTE, &backdrop_type, sizeof(backdrop_type)
    );
    FreeLibrary(dwmapi);
    return result >= 0;
}
static void apply_theme_mode(int mode) {
    g_mora_theme = mode == 2;
    g_dark_mode = mode == 1;
}
static void load_theme_settings(void) {
    HKEY key;
    DWORD value = 2, size = sizeof(value), type = REG_DWORD;
    if (RegOpenKeyExA(HKEY_CURRENT_USER,
        "Software\\Ivan-VHS\\Pytyliki\\UI", 0, KEY_QUERY_VALUE, &key) == ERROR_SUCCESS) {
        if (RegQueryValueExA(key, "ThemeMode", NULL, &type, (LPBYTE)&value, &size) == ERROR_SUCCESS
            && type == REG_DWORD && value <= 2) {
            apply_theme_mode((int)value);
        }
        RegCloseKey(key);
    }

    char theme[16] = {0};
    DWORD length = GetEnvironmentVariableA("MORA_THEME_MODE", theme, (DWORD)sizeof(theme));
    if (length == 0 || length >= sizeof(theme)) return;
    if (lstrcmpiA(theme, "mora") == 0 || lstrcmpiA(theme, "amber") == 0)
        apply_theme_mode(2);
    else if (lstrcmpiA(theme, "dark") == 0)
        apply_theme_mode(1);
    else if (lstrcmpiA(theme, "light") == 0)
        apply_theme_mode(0);
}
static void save_theme_settings(void) {
    HKEY key;
    DWORD disposition = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER,
        "Software\\Ivan-VHS\\Pytyliki\\UI", 0, NULL, 0,
        KEY_SET_VALUE, NULL, &key, &disposition) != ERROR_SUCCESS) return;
    const DWORD value = g_mora_theme ? 2u : g_dark_mode ? 1u : 0u;
    RegSetValueExA(key, "ThemeMode", 0, REG_DWORD, (const BYTE*)&value, sizeof(value));
    RegCloseKey(key);
}
static const char *theme_button_label(void) {
    return g_mora_theme ? "DARK THEME" : g_dark_mode ? "LIGHT THEME" : "MORA AMBER";
}

static void rebuild_brushes(void) {
    if (g_page_brush) DeleteObject(g_page_brush);
    if (g_input_brush) DeleteObject(g_input_brush);
    if (g_log_brush) DeleteObject(g_log_brush);
    g_page_brush = CreateSolidBrush(page_color());
    g_input_brush = CreateSolidBrush(input_color());
    g_log_brush = CreateSolidBrush(log_color());
}

static void log_format(const char *fmt, ...);
static void apply_font(HWND control);

static void load_motion_settings(void) {
    HKEY key;
    DWORD value = 0, size = sizeof(value), type = REG_DWORD;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Ivan-VHS\\Pytyliki\\UI", 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return;
    size = sizeof(value);
    if (RegQueryValueExA(key, "ReduceMotion", NULL, &type, (LPBYTE)&value, &size) == ERROR_SUCCESS && type == REG_DWORD)
        g_reduce_motion = value != 0;
    value = 0; size = sizeof(value); type = REG_DWORD;
    if (RegQueryValueExA(key, "EcoVisuals", NULL, &type, (LPBYTE)&value, &size) == ERROR_SUCCESS && type == REG_DWORD)
        g_eco_visuals = value != 0;
    value = 0; size = sizeof(value); type = REG_DWORD;
    if (RegQueryValueExA(key, "MotionMode", NULL, &type, (LPBYTE)&value, &size) == ERROR_SUCCESS && type == REG_DWORD)
        g_motion_mode = value > 2 ? 0 : (int)value;
    if (g_reduce_motion) g_motion_mode = 2;
    RegCloseKey(key);
}

static void save_motion_settings(void) {
    HKEY key;
    DWORD disposition = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\Ivan-VHS\\Pytyliki\\UI", 0, NULL, 0,
        KEY_SET_VALUE, NULL, &key, &disposition) != ERROR_SUCCESS)
        return;
    g_reduce_motion = (g_motion_mode == 2);
    DWORD reduce = g_reduce_motion ? 1u : 0u;
    DWORD eco = g_eco_visuals ? 1u : 0u;
    DWORD mode = (DWORD)g_motion_mode;
    RegSetValueExA(key, "ReduceMotion", 0, REG_DWORD, (const BYTE*)&reduce, sizeof(reduce));
    RegSetValueExA(key, "EcoVisuals", 0, REG_DWORD, (const BYTE*)&eco, sizeof(eco));
    RegSetValueExA(key, "MotionMode", 0, REG_DWORD, (const BYTE*)&mode, sizeof(mode));
    RegCloseKey(key);
}

static void close_motion_dialog(HWND dialog) {
    if (IsWindow(dialog)) DestroyWindow(dialog);
}

static LRESULT CALLBACK motion_dialog_proc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam) {
    (void)lparam;
    switch (message) {
    case WM_CREATE: {
        HWND mode_label = CreateWindowExA(0, "STATIC", "Motion intensity",
            WS_CHILD | WS_VISIBLE | SS_LEFT, 22, 18, 430, 22,
            dialog, NULL, GetModuleHandleA(NULL), NULL);
        g_motion_mode_combo = CreateWindowExA(0, "COMBOBOX", "",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            22, 42, 430, 120, dialog, (HMENU)(INT_PTR)ID_MOTION_MODE, GetModuleHandleA(NULL), NULL);
        SendMessageA(g_motion_mode_combo, CB_ADDSTRING, 0, (LPARAM)"Normal");
        SendMessageA(g_motion_mode_combo, CB_ADDSTRING, 0, (LPARAM)"Expressive");
        SendMessageA(g_motion_mode_combo, CB_ADDSTRING, 0, (LPARAM)"Reduced Motion");
        SendMessageA(g_motion_mode_combo, CB_SETCURSEL, (WPARAM)g_motion_mode, 0);
        g_motion_eco_check = CreateWindowExA(0, "BUTTON", "Eco / Low-CPU Visuals - suppress nonessential effects",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 22, 82, 430, 44,
            dialog, (HMENU)(INT_PTR)ID_MOTION_ECO, GetModuleHandleA(NULL), NULL);
        g_motion_expressive_check = CreateWindowExA(0, "BUTTON", "Expressive Motion - stronger native spring-like presentation",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 22, 94, 430, 28,
            dialog, (HMENU)(INT_PTR)ID_MOTION_EXPRESSIVE, GetModuleHandleA(NULL), NULL);
        HWND sync = CreateWindowExA(0, "BUTTON", "Sync to external clock (not connected)",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 22, 132, 430, 44,
            dialog, (HMENU)(INT_PTR)ID_MOTION_SYNC, GetModuleHandleA(NULL), NULL);
        HWND note = CreateWindowExA(0, "STATIC",
            "Normal: balanced motion. Expressive: longer window entrance. Reduced Motion: no spatial transition. External clock synchronization is not connected in this workstation.",
            WS_CHILD | WS_VISIBLE | SS_LEFT, 22, 184, 430, 46, dialog, NULL, GetModuleHandleA(NULL), NULL);
        HWND save = CreateWindowExA(0, "BUTTON", "Save", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            270, 242, 82, (int)pl_ui_preferred_target_px(), dialog, (HMENU)(INT_PTR)ID_MOTION_SAVE, GetModuleHandleA(NULL), NULL);
        HWND cancel = CreateWindowExA(0, "BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            362, 242, 82, (int)pl_ui_preferred_target_px(), dialog, (HMENU)(INT_PTR)ID_MOTION_CANCEL, GetModuleHandleA(NULL), NULL);
        apply_font(mode_label); apply_font(g_motion_mode_combo); apply_font(g_motion_eco_check);
        apply_font(sync); apply_font(note); apply_font(save); apply_font(cancel);
        SendMessageA(g_motion_eco_check, BM_SETCHECK, g_eco_visuals ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageA(g_motion_expressive_check, BM_SETCHECK, g_expressive_motion ? BST_CHECKED : BST_UNCHECKED, 0);
        EnableWindow(sync, FALSE);
        SetFocus(g_motion_mode_combo);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wparam) == ID_MOTION_SAVE) {
            LRESULT selected = SendMessageA(g_motion_mode_combo, CB_GETCURSEL, 0, 0);
            g_motion_mode = selected >= 0 && selected <= 2 ? (int)selected : 0;
            g_reduce_motion = (g_motion_mode == 2);
            g_eco_visuals = SendMessageA(g_motion_eco_check, BM_GETCHECK, 0, 0) == BST_CHECKED;
            g_expressive_motion = SendMessageA(g_motion_expressive_check, BM_GETCHECK, 0, 0) == BST_CHECKED;
            save_motion_settings();
            log_format("[UI MOTION] Mode %s | Eco Visuals %s | BPM sync unavailable without transport.\\r\\n",
                g_motion_mode == 2 ? "REDUCED" : g_motion_mode == 1 ? "EXPRESSIVE" : "NORMAL",
                g_eco_visuals ? "ON" : "OFF");
            close_motion_dialog(dialog);
            return 0;
        }
        if (LOWORD(wparam) == ID_MOTION_CANCEL) {
            close_motion_dialog(dialog);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (wparam == VK_ESCAPE) {
            close_motion_dialog(dialog);
            return 0;
        }
        break;
    case WM_CLOSE:
        close_motion_dialog(dialog);
        return 0;
    case WM_NCDESTROY:
        g_motion_dialog = NULL;
        g_motion_mode_combo = NULL;
        g_motion_eco_check = NULL;
        g_motion_expressive_check = NULL;
        EnableWindow(g_main, TRUE);
        SetForegroundWindow(g_main);
        return 0;
    }
    return DefWindowProcA(dialog, message, wparam, lparam);
}

static void show_motion_settings(void) {
    if (g_motion_dialog && IsWindow(g_motion_dialog)) {
        SetForegroundWindow(g_motion_dialog);
        return;
    }
    EnableWindow(g_main, FALSE);
    g_motion_dialog = CreateWindowExA(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, "PytylikiMotionSettings",
        "UI Motion Settings", WS_CAPTION | WS_SYSMENU | WS_POPUP,
        CW_USEDEFAULT, CW_USEDEFAULT, 490, 320, g_main, NULL, GetModuleHandleA(NULL), NULL);
    if (!g_motion_dialog) {
        EnableWindow(g_main, TRUE);
        SetForegroundWindow(g_main);
        return;
    }
    ShowWindow(g_motion_dialog, SW_SHOW);
    UpdateWindow(g_motion_dialog);
}


static void log_text(const char *text) {
    if (!g_log || !text) return;
    SendMessageA(g_log, EM_SETSEL, (WPARAM)-1, (LPARAM)-1);
    SendMessageA(g_log, EM_REPLACESEL, FALSE, (LPARAM)text);
    SendMessageA(g_log, EM_SCROLLCARET, 0, 0);
}
static void log_format(const char *fmt, ...) {
    char buffer[2048]; va_list args; va_start(args, fmt);
    _vsnprintf(buffer, sizeof(buffer)-1, fmt, args); buffer[sizeof(buffer)-1] = '\0';
    va_end(args); log_text(buffer);
}
static void apply_font(HWND control) { if (g_font) SendMessageA(control, WM_SETFONT, (WPARAM)g_font, TRUE); }
static HWND add_button(HWND parent, const char *label, int id) {
    HWND h=CreateWindowExA(0,"BUTTON",label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_PUSHBUTTON,0,0,10,10,parent,(HMENU)(INT_PTR)id,GetModuleHandleA(NULL),NULL);
    apply_font(h); return h;
}
static void show_profile(void) {
    pl_processor_snapshot p;
    if (pl_processor_scan(&p)!=0) { log_text("[CPU SCAN] Processor capability scan failed.\r\n"); return; }
    log_format("\r\n[PROCESSOR PROFILE] %s / %s\r\nVendor: %s | logical threads: %u | family/model: %u/%u\r\nPhysical memory: %llu MiB | available: %llu MiB\r\n",
         p.architecture,p.base.model,p.base.vendor,p.base.logical_cpus,p.base.family,p.base.model_id,
         (unsigned long long)p.physical_memory_mib,(unsigned long long)p.available_memory_mib);
    log_format("ISA: SSE2=%u SSE4.2=%u AVX-HW=%u OSXSAVE=%u AVX-OS=%u AVX-usable=%u AVX2-usable=%u AVX512F-usable=%u AES=%u FMA-usable=%u | virtualization=%u\r\n",
         p.sse2,p.sse42,p.avx_hw,p.osxsave,p.avx_os_state,p.avx,p.avx2,p.avx512f,p.aes,p.fma,p.virtualization);
    log_text("AVX-family usable flags include OS-managed XCR0 state validation. Capability reporting does not execute SIMD instructions or modify firmware/clock settings.\r\n");
}
static void run_suite(void) {
    pl_suite_result r;
    int rc=pl_processor_benchmark_suite(UINT64_C(12000000),8,4,&r);
    if(rc!=0) { log_format("[BENCHMARK] Suite failed (%d).\r\n",rc); return; }
    log_format("\r\n[PROCESSOR SUITE] integer %.2f ms | memory %.2f ms (%u MiB x %u passes) | matrix %.2f ms\r\nchecksum=%llu | integrity=%s\r\n",
         r.integer_ms,r.memory_ms,r.memory_mib,r.passes,r.matrix_ms,(unsigned long long)r.checksum,r.integrity_ok?"PASS":"CHECK");
    log_text("Scores are local comparative measurements, not processor certification. Close other high-load applications for more repeatable runs.\r\n");
}
static int choose_file(char *path, size_t capacity) {
    OPENFILENAMEA dialog;
    memset(&dialog, 0, sizeof(dialog));
    path[0] = '\0';
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_main;
    dialog.lpstrFile = path;
    dialog.nMaxFile = (DWORD)capacity;
    dialog.lpstrFilter =
        "C/C++/Rust source (*.c;*.h;*.cpp;*.rs)\0*.c;*.h;*.cpp;*.rs\0"
        "All files (*.*)\0*.*\0";
    dialog.nFilterIndex = 1;
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
                   OFN_FILEMUSTEXIST | OFN_EXPLORER;
    return GetOpenFileNameA(&dialog);
}
static int choose_report(char *path,size_t cap) {
    OPENFILENAMEA ofn; memset(&ofn,0,sizeof(ofn)); path[0]='\0';
    ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=g_main; ofn.lpstrFile=path; ofn.nMaxFile=(DWORD)cap;
    ofn.lpstrFilter="JSON diagnostic report (*.json)\0*.json\0All files (*.*)\0*.*\0";
    ofn.nFilterIndex=1; ofn.Flags=OFN_PATHMUSTEXIST|OFN_OVERWRITEPROMPT|OFN_EXPLORER;
    return GetSaveFileNameA(&ofn);
}
static void save_report(void) {
    char path[1024]; if(!choose_report(path,sizeof(path))) return;
    pl_cpu_info cpu; pl_benchmark bench={0}; pl_analysis analysis={0};
    if(pl_cpu_profile(&cpu)!=0 || pl_run_benchmark(UINT64_C(10000000),&bench)!=0 || pl_write_json(path,&cpu,&bench,&analysis)!=0) {
        log_format("[REPORT] Could not create report: %s\r\n",path); return;
    }
    log_format("[REPORT] Saved CPU snapshot and bounded benchmark JSON: %s\r\n",path);
}
static void set_log_font_size(int requested_size) {
    if (!g_log) return;
    if (requested_size < 9) requested_size = 9;
    if (requested_size > 24) requested_size = 24;
    if (requested_size == g_log_font_size && g_log_font) return;

    HFONT next_font = CreateFontA(
        -requested_size, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
    if (!next_font) {
        log_text("[VIEW] Could not allocate the requested log font.\r\n");
        return;
    }

    HFONT previous_font = g_log_font;
    g_log_font = next_font;
    g_log_font_size = requested_size;
    SendMessageA(g_log, WM_SETFONT, (WPARAM)g_log_font, TRUE);
    if (previous_font) DeleteObject(previous_font);
}

static void run_quick_benchmark(void) {
    pl_suite_result result;
    const int status = pl_processor_benchmark_suite(UINT64_C(3000000), 4, 2, &result);
    if (status != 0) {
        log_format("[QUICK BENCHMARK] Processor suite failed (%d).\r\n", status);
        return;
    }
    log_format(
        "\r\n[QUICK BENCHMARK] integer %.2f ms | memory %.2f ms (%u MiB x %u passes) | matrix %.2f ms\r\nchecksum=%llu | integrity=%s\r\n",
        result.integer_ms, result.memory_ms, result.memory_mib, result.passes,
        result.matrix_ms, (unsigned long long)result.checksum,
        result.integrity_ok ? "PASS" : "CHECK");
}

static void copy_session_log(void) {
    if (!g_log) return;
    const int length = GetWindowTextLengthA(g_log);
    if (length < 0 || length > 4 * 1024 * 1024) {
        log_text("[CLIPBOARD] Session log exceeds the 4 MiB copy limit.\r\n");
        return;
    }

    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (SIZE_T)length + 1u);
    if (!memory) {
        log_text("[CLIPBOARD] Could not allocate clipboard memory.\r\n");
        return;
    }
    char *buffer = (char *)GlobalLock(memory);
    if (!buffer) {
        GlobalFree(memory);
        log_text("[CLIPBOARD] Could not lock clipboard memory.\r\n");
        return;
    }
    GetWindowTextA(g_log, buffer, length + 1);
    GlobalUnlock(memory);

    if (!OpenClipboard(g_main)) {
        GlobalFree(memory);
        log_text("[CLIPBOARD] Windows clipboard is currently unavailable.\r\n");
        return;
    }
    EmptyClipboard();
    if (!SetClipboardData(CF_TEXT, memory)) {
        CloseClipboard();
        GlobalFree(memory);
        log_text("[CLIPBOARD] Windows rejected the session log.\r\n");
        return;
    }
    CloseClipboard();
    log_text("[CLIPBOARD] Session log copied as plain text.\r\n");
}

static void save_session_log(void) {
    char path[MAX_PATH] = {0};
    OPENFILENAMEA dialog;
    memset(&dialog, 0, sizeof(dialog));
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_main;
    dialog.lpstrFile = path;
    dialog.nMaxFile = (DWORD)sizeof(path);
    dialog.lpstrFilter = "Text session log (*.txt)\0*.txt\0All files (*.*)\0*.*\0";
    dialog.nFilterIndex = 1;
    dialog.lpstrDefExt = "txt";
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_EXPLORER;
    if (!GetSaveFileNameA(&dialog)) return;

    const int length = GetWindowTextLengthA(g_log);
    if (length < 0 || length > 4 * 1024 * 1024) {
        log_text("[LOG EXPORT] Session log exceeds the 4 MiB export limit.\r\n");
        return;
    }
    char *buffer = (char *)malloc((size_t)length + 1u);
    if (!buffer) {
        log_text("[LOG EXPORT] Could not allocate the session buffer.\r\n");
        return;
    }
    const int copied = GetWindowTextA(g_log, buffer, length + 1);
    FILE *output = fopen(path, "wb");
    if (!output) {
        log_format("[LOG EXPORT] Could not open output file: %s\r\n", path);
        free(buffer);
        return;
    }
    const size_t written = fwrite(buffer, 1u, (size_t)copied, output);
    const int close_status = fclose(output);
    free(buffer);
    if (written != (size_t)copied || close_status != 0) {
        log_format("[LOG EXPORT] Incomplete write: %s\r\n", path);
        return;
    }
    log_format("[LOG EXPORT] Saved session log: %s\r\n", path);
}

static void show_process_context(void) {
    char image_path[MAX_PATH] = {0};
    char working_directory[MAX_PATH] = {0};
    const DWORD image_length = GetModuleFileNameA(NULL, image_path, (DWORD)sizeof(image_path));
    const DWORD directory_length = GetCurrentDirectoryA((DWORD)sizeof(working_directory), working_directory);
    if (image_length == 0u || image_length >= sizeof(image_path) ||
        directory_length == 0u || directory_length >= sizeof(working_directory)) {
        log_text("[PROCESS CONTEXT] Windows did not return a complete process path.\r\n");
        return;
    }
    log_format(
        "\r\n[PROCESS CONTEXT] PID %lu\r\nExecutable: %s\r\nWorking directory: %s\r\n",
        (unsigned long)GetCurrentProcessId(), image_path, working_directory);
}

static void show_workstation_about(void) {
    MessageBoxA(
        g_main,
        "Pytyliki Processor Systems Workstation\n"
        "Local-first native diagnostics, bounded benchmarks and source review.\n"
        "No firmware, clock, driver or system configuration is modified.",
        "About Pytyliki",
        MB_OK | MB_ICONINFORMATION);
}

static void export_csv_profile(void) {
    char path[MAX_PATH] = {0};
    OPENFILENAMEA dialog;
    memset(&dialog, 0, sizeof(dialog));
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_main;
    dialog.lpstrFile = path;
    dialog.nMaxFile = (DWORD)sizeof(path);
    dialog.lpstrFilter = "CSV processor profile (*.csv)\0*.csv\0All files (*.*)\0*.*\0";
    dialog.nFilterIndex = 1;
    dialog.lpstrDefExt = "csv";
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_EXPLORER;
    if (!GetSaveFileNameA(&dialog)) return;

    pl_processor_snapshot profile;
    if (pl_processor_scan(&profile) != 0) {
        log_text("[CSV EXPORT] Processor scan failed; no file was written.\r\n");
        return;
    }
    FILE *output = fopen(path, "wb");
    if (!output) {
        log_format("[CSV EXPORT] Could not open output file: %s\r\n", path);
        return;
    }

    const int written = fprintf(
        output,
        "field,value\r\n"
        "architecture,\"%s\"\r\n"
        "model,\"%s\"\r\n"
        "vendor,\"%s\"\r\n"
        "logical_threads,%u\r\n"
        "physical_memory_mib,%llu\r\n"
        "available_memory_mib,%llu\r\n"
        "sse2,%u\r\n"
        "sse4_2,%u\r\n"
        "avx_usable,%u\r\n"
        "avx2_usable,%u\r\n"
        "avx512f_usable,%u\r\n",
        profile.architecture, profile.base.model, profile.base.vendor,
        profile.base.logical_cpus,
        (unsigned long long)profile.physical_memory_mib,
        (unsigned long long)profile.available_memory_mib,
        profile.sse2, profile.sse42, profile.avx, profile.avx2, profile.avx512f);
    const int close_status = fclose(output);
    if (written < 0 || close_status != 0) {
        log_format("[CSV EXPORT] Could not complete the report: %s\r\n", path);
        return;
    }
    log_format("[CSV EXPORT] Saved processor profile: %s\r\n", path);
}

static void review_source(void) {
    char path[1024]; if(!choose_file(path, sizeof(path))) return;
    pl_analysis a={0}; char details[8192]={0};
    if(pl_analyze_file(path,&a,details,sizeof(details))!=0) { log_format("[PROCESSOR CODE REVIEW] Could not read: %s\r\n",path); return; }
    log_format("\r\n[PROCESSOR CODE REVIEW] %s\r\nFiles: %u | review flags: %u | read errors: %u\r\n%s",
         path,a.files_scanned,a.findings,a.read_errors,details[0]?details:"No heuristic flags found.\r\n");
    log_text("Flags are review prompts, not vulnerability verdicts. Source files are never executed or modified.\r\n");
}
static void show_embedded_profiles(void) {
    size_t i;
    log_text("\r\n[EMBEDDED C] Native MCU profile catalogue\r\n");
    for (i = 0u; i < pl_embedded_profile_count(); ++i) {
        const pl_embedded_profile *p = pl_embedded_profile_at(i);
        if (!p) continue;
        log_format("%s | %s | %s | %llu Hz | FLASH %llu B | SRAM %llu B | stack %llu B%s\r\n",
            p->id, p->architecture, p->compiler,
            (unsigned long long)p->clock_hz,
            (unsigned long long)p->flash.size_bytes,
            (unsigned long long)p->sram.size_bytes,
            (unsigned long long)p->stack_reserve_bytes,
            p->is_reference_profile ? " | reference" : "");
    }
    log_text("Profile catalogue is advisory. Verify exact MCU memory, startup and pin mapping before flashing.\r\n");
}
static void layout(HWND w) {
    RECT r;
    GetClientRect(w, &r);
    const int width = r.right - r.left;
    const int height = r.bottom - r.top;
    const int margin = width < 900 ? 16 : 22;
    const int gap = 8;
    int y = 98;

    const int top_ids[] = {
        ID_PROFILE, ID_SUITE, ID_REVIEW, ID_METRIC_LAB,
        ID_EMBEDDED, ID_THEME, ID_MOTION
    };
    const int top_columns = width >= 1480 ? 7 : 4;
    const int top_rows = (7 + top_columns - 1) / top_columns;
    const int top_width = (width - 2 * margin - (top_columns - 1) * gap) / top_columns;
    const int top_height = 42;
    for (int i = 0; i < 7; ++i) {
        const int row = i / top_columns;
        const int column = i % top_columns;
        MoveWindow(GetDlgItem(w, top_ids[i]),
                   margin + column * (top_width + gap),
                   y + row * (top_height + gap),
                   top_width, top_height, TRUE);
    }
    y += top_rows * (top_height + gap) + 8;

    const int action_ids[] = {
        ID_QUICK_BENCH, ID_COPY_LOG, ID_SAVE_LOG,
        ID_ZOOM_IN, ID_ZOOM_OUT, ID_ZOOM_RESET,
        ID_PROCESS_CONTEXT, ID_ABOUT, ID_EXPORT_CSV
    };
    const int action_columns = 3;
    const int action_width = (width - 2 * margin - (action_columns - 1) * gap) / action_columns;
    const int action_height = 36;
    for (int i = 0; i < 9; ++i) {
        const int row = i / action_columns;
        const int column = i % action_columns;
        MoveWindow(GetDlgItem(w, action_ids[i]),
                   margin + column * (action_width + gap),
                   y + row * (action_height + gap),
                   action_width, action_height, TRUE);
    }
    y += 3 * (action_height + gap) + 4;

    const int footer_width = (width - 2 * margin - gap) / 2;
    MoveWindow(GetDlgItem(w, ID_SAVE_REPORT), margin, y, footer_width, 34, TRUE);
    MoveWindow(GetDlgItem(w, ID_CLEAR), margin + footer_width + gap, y, footer_width, 34, TRUE);
    y += 42;

    int log_height = height - y - margin;
    if (log_height < 64) log_height = 64;
    MoveWindow(g_log, margin, y, width - 2 * margin, log_height, TRUE);
}

static LRESULT CALLBACK wndproc(HWND w,UINT m,WPARAM p,LPARAM l) {
    switch(m) {
    case WM_CREATE: {
        g_main=w;
        g_font=CreateFontA(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,"Segoe UI");
        rebuild_brushes();
        add_button(w,"CPU CAPABILITY SCAN",ID_PROFILE); add_button(w,"RUN PROCESSOR SUITE",ID_SUITE); add_button(w,"REVIEW SOURCE FILE",ID_REVIEW); add_button(w,"METRIC LAB",ID_METRIC_LAB); add_button(w,"EMBEDDED C",ID_EMBEDDED); add_button(w,"LIGHT THEME",ID_THEME); add_button(w,"MOTION SETTINGS",ID_MOTION);
        add_button(w,"QUICK CPU BENCHMARK",ID_QUICK_BENCH); add_button(w,"COPY SESSION LOG",ID_COPY_LOG); add_button(w,"SAVE SESSION LOG",ID_SAVE_LOG);
        add_button(w,"ZOOM IN",ID_ZOOM_IN); add_button(w,"ZOOM OUT",ID_ZOOM_OUT); add_button(w,"RESET ZOOM",ID_ZOOM_RESET);
        add_button(w,"PROCESS CONTEXT",ID_PROCESS_CONTEXT); add_button(w,"ABOUT WORKSTATION",ID_ABOUT); add_button(w,"EXPORT CSV PROFILE",ID_EXPORT_CSV);
        add_button(w,"SAVE JSON REPORT",ID_SAVE_REPORT); add_button(w,"CLEAR LOG",ID_CLEAR);
        g_log=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","Pytyliki desktop workstation initialized.\r\nDeveloper: Ivan-VHS\r\nHardware operations are read-only and bounded. Source inspection never executes or modifies the selected file.\r\n",
            WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_HSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY|ES_NOHIDESEL,0,0,10,10,w,NULL,GetModuleHandleA(NULL),NULL);
        g_log_font=CreateFontA(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,FIXED_PITCH|FF_MODERN,"Consolas");
        if (g_log_font) SendMessageA(g_log,WM_SETFONT,(WPARAM)g_log_font,TRUE); else apply_font(g_log);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO *limits=(MINMAXINFO *)l;
        limits->ptMinTrackSize.x=720; limits->ptMinTrackSize.y=560;
        return 0;
    }
    case WM_SIZE: layout(w); return 0;
    case WM_CTLCOLORSTATIC: {
        HDC dc=(HDC)p; SetBkMode(dc,TRANSPARENT); SetTextColor(dc,text_color());
        return (LRESULT)g_page_brush;
    }
    case WM_CTLCOLOREDIT: {
        HDC dc=(HDC)p; HWND control=(HWND)l;
        if (control==g_log) {
            SetTextColor(dc,g_dark_mode ? MORA_IMPERIAL_MEDIANT : MORA_LIGHT_SECONDARY);
            SetBkColor(dc,log_color()); return (LRESULT)g_log_brush;
        }
        SetTextColor(dc,text_color()); SetBkColor(dc,input_color());
        return (LRESULT)g_input_brush;
    }
    case WM_DPICHANGED: {
        RECT *suggested=(RECT*)l;
        SetWindowPos(w,NULL,suggested->left,suggested->top,suggested->right-suggested->left,
            suggested->bottom-suggested->top,SWP_NOZORDER|SWP_NOACTIVATE);
        layout(w); InvalidateRect(w,NULL,TRUE); return 0;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *item=(DRAWITEMSTRUCT*)l;
        if(item && item->CtlType==ODT_BUTTON) {
            UINT id=(UINT)item->CtlID;
            int selected=(item->itemState & ODS_SELECTED)!=0;
            int hot=(item->itemState & ODS_HOTLIGHT)!=0;
            int danger=(id==ID_CLEAR), primary=primary_button(id);
            COLORREF fill=danger?((selected||hot)?red_hover_color():red_color()):
                primary?((selected||hot)?blue_hover_color():blue_color()):
                (selected||hot?(g_dark_mode?MORA_IMPERIAL_SELECTION:MORA_LIGHT_SELECTION):input_color());
            COLORREF ink=button_ink(primary,danger);
            HBRUSH brush=CreateSolidBrush(fill);
            HPEN pen=CreatePen(PS_SOLID,1,danger?red_color():primary?blue_color():border_color());
            HGDIOBJ old_brush=SelectObject(item->hDC,brush), old_pen=SelectObject(item->hDC,pen);
            RECT rc=item->rcItem;
            RoundRect(item->hDC,rc.left+1,rc.top+1,rc.right-1,rc.bottom-1,16,16);
            SetBkMode(item->hDC,TRANSPARENT); SetTextColor(item->hDC,ink);
            char label[256]={0}; GetWindowTextA(item->hwndItem,label,(int)sizeof(label));
            InflateRect(&rc,-7,-3);
            DrawTextA(item->hDC,label,-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            if(item->itemState & ODS_FOCUS) { InflateRect(&rc,-3,-3); DrawFocusRect(item->hDC,&rc); }
            SelectObject(item->hDC,old_brush); SelectObject(item->hDC,old_pen);
            DeleteObject(brush); DeleteObject(pen); return TRUE;
        }
        break;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(w,&ps); RECT r; GetClientRect(w,&r);
        FillRect(dc,&r,g_page_brush);
        RECT header={0,0,r.right,82}; HBRUSH hb=CreateSolidBrush(header_color()); FillRect(dc,&header,hb); DeleteObject(hb);
        SetBkMode(dc,TRANSPARENT); SetTextColor(dc,MORA_IMPERIAL_TEXT);
        HFONT old=(HFONT)SelectObject(dc,g_font); RECT title={22,10,r.right-20,42}; DrawTextA(dc,"PYTYLIKI  /  PROCESSOR SYSTEMS WORKSTATION  /  IVAN-VHS",-1,&title,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        SetTextColor(dc,g_dark_mode ? MORA_IMPERIAL_SECONDARY : RGB(218,231,245)); RECT sub={23,43,r.right-20,70}; DrawTextA(dc,"LOCAL-FIRST / READ-ONLY / EVIDENCE-LED    CPU diagnostics | metrics | source review",-1,&sub,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        SelectObject(dc,old);
        {
            RECT accent_band = {0,82,r.right,86};
            HBRUSH accent_brush = CreateSolidBrush(blue_color());
            FillRect(dc,&accent_band,accent_brush);
            DeleteObject(accent_brush);
        }
        EndPaint(w,&ps); return 0;
    }
    case WM_COMMAND:
        switch(LOWORD(p)) {
            case ID_HOTKEY_SCAN: show_profile(); return 0;
            case ID_HOTKEY_SUITE: run_suite(); return 0;
            case ID_HOTKEY_SAVE: save_report(); return 0;
            case ID_HOTKEY_CLEAR: SetWindowTextA(g_log,"Session log cleared.\r\n"); return 0;
            case ID_HOTKEY_MOTION: show_motion_settings(); return 0;
            case ID_HOTKEY_ZOOM_IN: set_log_font_size(g_log_font_size+1); return 0;
            case ID_HOTKEY_ZOOM_OUT: set_log_font_size(g_log_font_size-1); return 0;
            case ID_HOTKEY_ZOOM_RESET: set_log_font_size(14); return 0;
            case ID_QUICK_BENCH: run_quick_benchmark(); break;
            case ID_COPY_LOG: copy_session_log(); break;
            case ID_SAVE_LOG: save_session_log(); break;
            case ID_ZOOM_IN: set_log_font_size(g_log_font_size + 1); break;
            case ID_ZOOM_OUT: set_log_font_size(g_log_font_size - 1); break;
            case ID_ZOOM_RESET: set_log_font_size(14); break;
            case ID_PROCESS_CONTEXT: show_process_context(); break;
            case ID_ABOUT: show_workstation_about(); break;
            case ID_EXPORT_CSV: export_csv_profile(); break;
            case ID_PROFILE: show_profile(); break;
            case ID_SUITE: run_suite(); break;
            case ID_REVIEW: review_source(); break;
            case ID_METRIC_LAB: show_metric_lab(); break;
            case ID_EMBEDDED: show_embedded_profiles(); break;
            case ID_MOTION: show_motion_settings(); break;
            case ID_SAVE_REPORT: save_report(); break;
            case ID_CLEAR: SetWindowTextA(g_log,"Session log cleared.\r\n"); break;
            case ID_THEME:
                g_dark_mode = !g_dark_mode;
                rebuild_brushes();
                SetWindowTextA(GetDlgItem(w,ID_THEME),g_dark_mode?"THEME: DARK":"THEME: LIGHT");
                InvalidateRect(w,NULL,TRUE);
                RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN);
                break;
        }
        return 0;
    case WM_DESTROY:
        if (g_font) DeleteObject(g_font);
        if (g_log_font) DeleteObject(g_log_font);
        if (g_page_brush) DeleteObject(g_page_brush);
        if (g_input_brush) DeleteObject(g_input_brush);
        if (g_log_brush) DeleteObject(g_log_brush);
        PostQuitMessage(0); return 0;
    }

    if (message == WM_ERASEBKGND) return 1;

    if (message == WM_PAINT) {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        RECT client;
        RECT header;
        RECT accent;
        RECT card;
        HBRUSH background = CreateSolidBrush(RGB(248, 250, 253));
        HBRUSH navy = CreateSolidBrush(RGB(20, 55, 105));
        HBRUSH blue = CreateSolidBrush(RGB(36, 105, 190));
        HBRUSH red = CreateSolidBrush(RGB(210, 40, 55));
        HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
        HBRUSH border = CreateSolidBrush(RGB(215, 225, 238));
        char *details = (char *)GetWindowLongPtrA(window, GWLP_USERDATA);

        GetClientRect(window, &client);
        FillRect(dc, &client, background);
        header.left = 0; header.top = 0; header.right = client.right; header.bottom = 92;
        FillRect(dc, &header, navy);
        accent.left = 0; accent.top = 92; accent.right = client.right; accent.bottom = 98;
        FillRect(dc, &accent, red);

        draw_text(dc, "PYTYLIKI", 28, 19, 320, 38, -31, FW_BOLD, RGB(255, 255, 255));
        draw_text(dc, "CPU LAB  |  NATIVE C11", 30, 58, 360, 24, -15, FW_NORMAL, RGB(220, 235, 255));

        card.left = 24; card.top = 120; card.right = client.right - 24; card.bottom = client.bottom - 24;
        FillRect(dc, &card, white);
        FrameRect(dc, &card, border);
        draw_text(dc, "SYSTEM PROFILE", 44, 138, 280, 26, -18, FW_BOLD, RGB(36, 105, 190));
        draw_text(dc, details != NULL ? details : "CPU profile unavailable.",
                  44, 174, client.right - 88, client.bottom - 205,
                  -16, FW_NORMAL, RGB(38, 48, 62));

        {
            RECT footer;
            footer.left = 24; footer.right = client.right - 24;
            footer.top = client.bottom - 18; footer.bottom = client.bottom - 12;
            FillRect(dc, &footer, blue);
        }
        if (background) DeleteObject(background);
        if (navy) DeleteObject(navy);
        if (blue) DeleteObject(blue);
        if (red) DeleteObject(red);
        if (white) DeleteObject(white);
        if (border) DeleteObject(border);
        EndPaint(window, &paint);
        return 0;
    }

    if (message == WM_DESTROY) {
        char *stored = (char *)GetWindowLongPtrA(window, GWLP_USERDATA);
        if (stored != NULL) GlobalFree(stored);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPSTR cmd,int show) {
    (void)prev; (void)cmd;
    SetProcessDPIAware();
    WNDCLASSA wc; memset(&wc,0,sizeof(wc)); wc.lpfnWndProc=wndproc; wc.hInstance=h;
    wc.lpszClassName="PytylikiProcessorWorkstation"; wc.hCursor=LoadCursor(NULL,IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    if(!RegisterClassA(&wc)) return 1;
    WNDCLASSA motion_wc; memset(&motion_wc,0,sizeof(motion_wc));
    motion_wc.lpfnWndProc=motion_dialog_proc; motion_wc.hInstance=h;
    motion_wc.lpszClassName="PytylikiMotionSettings"; motion_wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    motion_wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    if(!RegisterClassA(&motion_wc)) return 1;
    HWND w=CreateWindowA(wc.lpszClassName,"Pytyliki - Processor Systems Workstation",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,1180,840,NULL,NULL,h,NULL); if(!w)return 1;
    (void)apply_native_backdrop(w);
    load_motion_settings();
    BOOL animations_enabled=(g_motion_mode == 2 || g_eco_visuals) ? FALSE : TRUE;
    char reduced_motion[8]={0};
    if(GetEnvironmentVariableA("UI_REDUCED_MOTION",reduced_motion,(DWORD)sizeof(reduced_motion))>0 &&
       (reduced_motion[0]=='1' || reduced_motion[0]=='t' || reduced_motion[0]=='T' ||
        reduced_motion[0]=='y' || reduced_motion[0]=='Y')) animations_enabled=FALSE;
#ifndef SPI_GETCLIENTAREAANIMATION
#define SPI_GETCLIENTAREAANIMATION 0x1042
#endif
    if(animations_enabled &&
       SystemParametersInfoA(SPI_GETCLIENTAREAANIMATION,0,&animations_enabled,0) &&
       animations_enabled) {
        const UINT intro_ms = g_motion_mode == 1 ? 240u : 140u;
        /* Expressive maps the paddle response to one native glide; no ambient loop. */
        const DWORD intro_flags = g_motion_mode == 1
            ? (AW_SLIDE | AW_VER_NEGATIVE | AW_ACTIVATE)
            : (AW_BLEND | AW_ACTIVATE);
        if(!AnimateWindow(w,intro_ms,intro_flags)) ShowWindow(w,show);
    } else {
        ShowWindow(w,show);
    }
    ACCEL shortcuts[] = {
        { FVIRTKEY, VK_F5, ID_HOTKEY_SCAN },
        { FVIRTKEY, VK_F6, ID_HOTKEY_SUITE },
        { FVIRTKEY|FCONTROL, 'S', ID_HOTKEY_SAVE },
        { FVIRTKEY|FCONTROL, 'L', ID_HOTKEY_CLEAR },
        { FVIRTKEY|FCONTROL, 'M', ID_HOTKEY_MOTION },
        { FVIRTKEY|FCONTROL, VK_OEM_PLUS, ID_HOTKEY_ZOOM_IN },
        { FVIRTKEY|FCONTROL, VK_OEM_MINUS, ID_HOTKEY_ZOOM_OUT },
        { FVIRTKEY|FCONTROL, '0', ID_HOTKEY_ZOOM_RESET }
    };
    HACCEL accelerator = CreateAcceleratorTableA(shortcuts, (int)(sizeof(shortcuts)/sizeof(shortcuts[0])));
    UpdateWindow(w);
    MSG msg;
    while(GetMessageA(&msg,NULL,0,0)>0) {
        if (!accelerator || !TranslateAcceleratorA(w,accelerator,&msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    if (accelerator) DestroyAcceleratorTable(accelerator);
    return (int)msg.wParam;
}
