#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dak_upgrade.h"

#define HARNESS_W 640
#define HARNESS_H 360
#define HARNESS_CLASS L"DakUpgradeHarnessClass"

typedef struct HarnessState {
    DakUpgradeCtx upg;
    uint32_t *fb;
    size_t fb_bytes;
    uint64_t heartbeats;
    int last_verify_rc;
    int last_undo_rc;
    wchar_t status[160];
} HarnessState;

static HarnessState g_state;

static int heartbeat_task(void *user_data, uint64_t tick)
{
    uint64_t *heartbeats = (uint64_t *)user_data;
    (void)tick;
    if (heartbeats == NULL || *heartbeats == UINT64_MAX) {
        return -1;
    }
    ++(*heartbeats);
    return 0;
}

static void update_status_text(HarnessState *state, const wchar_t *action)
{
    (void)swprintf(state->status, 160u,
        L"%ls | epoch=%llu | head_seq=%llu | verify=%d | undo=%d | guard_rej=%llu",
        action,
        (unsigned long long)state->upg.active_epoch,
        (unsigned long long)state->upg.rollback.head_seq,
        state->last_verify_rc,
        state->last_undo_rc,
        (unsigned long long)state->upg.guard.rejected_regions);
}

static void render_frame(HarnessState *state)
{
    DakSurface surface;
    uint64_t lit_slots;

    if (state->fb == NULL) {
        return;
    }

    surface.pixels = state->fb;
    surface.width = HARNESS_W;
    surface.height = HARNESS_H;
    surface.stride = HARNESS_W;

    (void)dak_surf_clear(&surface, DAK_COL_BLACK);
    (void)dak_surf_frame_2px(&surface, 24, 24,
        HARNESS_W - 48u, HARNESS_H - 48u,
        DAK_COL_BLACK, DAK_COL_YELLOW);
    (void)dak_surf_frame_2px(&surface, 48, 56,
        HARNESS_W - 96u, 84u,
        DAK_COL_WHITE, DAK_COL_BLACK);

    lit_slots = state->upg.active_epoch == 0u
        ? 0u : ((state->upg.active_epoch - 1u) % 12u) + 1u;
    for (uint64_t index = 0u; index < 12u; ++index) {
        const int32_t x = 48 + (int32_t)(index * 45u);
        const uint32_t fill = index < lit_slots ? DAK_COL_YELLOW : DAK_COL_BLACK;
        (void)dak_surf_frame_2px(&surface, x, 176, 38u, 38u,
            fill, DAK_COL_YELLOW);
    }

    (void)dak_surf_frame_2px(&surface, 48, 244, 180u, 44u,
        state->last_verify_rc == DAK_RB_OK ? DAK_COL_YELLOW : DAK_COL_WHITE,
        DAK_COL_YELLOW);
}

static void blit_to_hwnd(HWND hwnd, const HarnessState *state)
{
    PAINTSTRUCT paint;
    HDC hdc = BeginPaint(hwnd, &paint);
    BITMAPINFO bitmap_info;

    if (state->fb == NULL) {
        EndPaint(hwnd, &paint);
        return;
    }

    ZeroMemory(&bitmap_info, sizeof(bitmap_info));
    bitmap_info.bmiHeader.biSize = (DWORD)sizeof(BITMAPINFOHEADER);
    bitmap_info.bmiHeader.biWidth = HARNESS_W;
    bitmap_info.bmiHeader.biHeight = -HARNESS_H;
    bitmap_info.bmiHeader.biPlanes = 1;
    bitmap_info.bmiHeader.biBitCount = 32;
    bitmap_info.bmiHeader.biCompression = BI_RGB;
    bitmap_info.bmiHeader.biSizeImage = (DWORD)state->fb_bytes;

    (void)StretchDIBits(hdc,
        0, 0, HARNESS_W, HARNESS_H,
        0, 0, HARNESS_W, HARNESS_H,
        state->fb, &bitmap_info, DIB_RGB_COLORS, SRCCOPY);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0x0d, 0x0d, 0x0d));
    (void)TextOutW(hdc, 64, 72,
        L"DAK UPGRADE HARNESS  [Space: +epoch | R: rollback | Esc: exit]",
        lstrlenW(L"DAK UPGRADE HARNESS  [Space: +epoch | R: rollback | Esc: exit]"));
    (void)TextOutW(hdc, 64, 100, state->status, lstrlenW(state->status));
    (void)TextOutW(hdc, 62, 258,
        state->last_verify_rc == DAK_RB_OK ? L"CRC32C: OK" : L"CRC32C: FAIL",
        state->last_verify_rc == DAK_RB_OK ? 10 : 12);

    EndPaint(hwnd, &paint);
}

static void handle_epoch_switch(HWND hwnd)
{
    int switch_rc = DAK_UPGRADE_EPOCH_EXHAUSTED;
    if (g_state.upg.active_epoch != UINT64_MAX) {
        const uint64_t next_epoch = g_state.upg.active_epoch + 1u;
        switch_rc = dak_upgrade_switch_epoch(&g_state.upg, next_epoch);
    }
    if (switch_rc == DAK_UPGRADE_OK) {
        (void)dak_sched_step(&g_state.upg.sched, 1u);
    }

    g_state.last_verify_rc = dak_rb_verify(&g_state.upg.rollback);
    update_status_text(&g_state, switch_rc == DAK_UPGRADE_OK
        ? L"SWITCH OK" : L"SWITCH REJECTED");
    render_frame(&g_state);
    InvalidateRect(hwnd, NULL, FALSE);
}

static void handle_rollback(HWND hwnd)
{
    uint64_t restored_epoch = g_state.upg.active_epoch;
    g_state.last_undo_rc = dak_rb_undo_last(
        &g_state.upg.rollback, &restored_epoch);
    if (g_state.last_undo_rc == DAK_RB_OK) {
        g_state.upg.active_epoch = restored_epoch;
    }

    g_state.last_verify_rc = dak_rb_verify(&g_state.upg.rollback);
    update_status_text(&g_state, g_state.last_undo_rc == DAK_RB_OK
        ? L"ROLLBACK OK" : L"ROLLBACK EMPTY / DENIED");
    render_frame(&g_state);
    InvalidateRect(hwnd, NULL, FALSE);
}

static LRESULT CALLBACK harness_wndproc(
    HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_ERASEBKGND:
        return 1;
    case WM_KEYDOWN:
        /* Ignore autorepeat so one physical key press creates one transition. */
        if (((uintptr_t)lparam & ((uintptr_t)1u << 30u)) != 0u) {
            return 0;
        }
        if (wparam == VK_ESCAPE) {
            DestroyWindow(hwnd);
            return 0;
        }
        if (wparam == VK_SPACE) {
            handle_epoch_switch(hwnd);
            return 0;
        }
        if (wparam == (WPARAM)'R') {
            handle_rollback(hwnd);
            return 0;
        }
        break;
    case WM_PAINT:
        blit_to_hwnd(hwnd, &g_state);
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous,
                   LPSTR command_line, int show_command)
{
    DakTask heartbeat;
    WNDCLASSW window_class;
    RECT window_rect = {0, 0, HARNESS_W, HARNESS_H};
    HWND hwnd;
    MSG message;
    int message_result;
    int exit_code = 0;

    (void)previous;
    (void)command_line;
    ZeroMemory(&g_state, sizeof(g_state));

    if (dak_upgrade_init(&g_state.upg, 1u) != DAK_UPGRADE_OK) {
        return 1;
    }

    ZeroMemory(&heartbeat, sizeof(heartbeat));
    (void)memcpy(heartbeat.name, "heartbeat", sizeof("heartbeat"));
    heartbeat.fn = heartbeat_task;
    heartbeat.user_data = &g_state.heartbeats;
    heartbeat.period_ticks = 1u;
    heartbeat.budget_us = 200u;
    heartbeat.critical = 1u;
    heartbeat.enabled = 1u;
    if (dak_sched_add(&g_state.upg.sched, heartbeat) != DAK_SCHED_OK) {
        return 2;
    }

    g_state.fb_bytes = (size_t)HARNESS_W * (size_t)HARNESS_H * sizeof(uint32_t);
    g_state.fb = (uint32_t *)calloc(1u, g_state.fb_bytes);
    if (g_state.fb == NULL) {
        return 3;
    }
    if (dak_guard_check_span(g_state.fb, g_state.fb_bytes,
            sizeof(uint32_t), g_state.fb_bytes, &g_state.upg.guard) != DAK_GUARD_OK) {
        free(g_state.fb);
        g_state.fb = NULL;
        return 4;
    }

    g_state.last_verify_rc = dak_rb_verify(&g_state.upg.rollback);
    g_state.last_undo_rc = DAK_RB_EMPTY;
    update_status_text(&g_state, L"INIT");
    render_frame(&g_state);

    ZeroMemory(&window_class, sizeof(window_class));
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = harness_wndproc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.lpszClassName = HARNESS_CLASS;
    if (RegisterClassW(&window_class) == 0u) {
        free(g_state.fb);
        return 5;
    }

    AdjustWindowRect(&window_rect,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    hwnd = CreateWindowExW(0u, HARNESS_CLASS,
        L"DAK Upgrade — Win32 Harness",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        window_rect.right - window_rect.left,
        window_rect.bottom - window_rect.top,
        NULL, NULL, instance, NULL);
    if (hwnd == NULL) {
        (void)UnregisterClassW(HARNESS_CLASS, instance);
        free(g_state.fb);
        return 6;
    }

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);
    while ((message_result = GetMessageW(&message, NULL, 0u, 0u)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (message_result < 0) {
        exit_code = 7;
    }

    (void)UnregisterClassW(HARNESS_CLASS, instance);
    free(g_state.fb);
    g_state.fb = NULL;
    return exit_code;
}
