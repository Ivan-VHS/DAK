#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dak/aur/update.h"

#define HARNESS_WIDTH 640
#define HARNESS_HEIGHT 360
#define HARNESS_CLASS L"DakAurRecoveryHarness"
#define COLOR_BLACK UINT32_C(0xff0d0d0d)
#define COLOR_WHITE UINT32_C(0xffffffff)
#define COLOR_YELLOW UINT32_C(0xffffd600)

typedef struct HarnessStorage {
    bool signature_ok;
    bool write_ok;
    bool slot_ok;
    bool persist_ok;
    bool arm_ok;
    bool restore_ok;
    bool durable_record_valid;
    dak_aur_slot armed_slot;
    dak_aur_slot good_slot;
    unsigned int persist_calls;
    dak_aur_journal_record_v1 durable_record;
} HarnessStorage;

typedef struct HarnessState {
    dak_aur_manifest manifest;
    dak_aur_policy policy;
    dak_aur_ops ops;
    dak_aur_record record;
    HarnessStorage storage;
    uint32_t *pixels;
    size_t pixel_bytes;
    dak_aur_status last_status;
    wchar_t status[160];
    uint64_t transaction_id;
} HarnessState;

static HarnessState g_state;

static bool verify_manifest(const dak_aur_manifest *manifest, void *context)
{
    const HarnessStorage *storage = (const HarnessStorage *)context;
    return manifest != NULL && storage != NULL && storage->signature_ok;
}

static bool write_inactive_slot(
    dak_aur_slot slot,
    const dak_aur_manifest *manifest,
    void *context
)
{
    HarnessStorage *storage = (HarnessStorage *)context;
    return storage != NULL && manifest != NULL && storage->write_ok &&
        (slot == DAK_AUR_SLOT_A || slot == DAK_AUR_SLOT_B);
}

static bool verify_inactive_slot(
    dak_aur_slot slot,
    const dak_aur_manifest *manifest,
    void *context
)
{
    HarnessStorage *storage = (HarnessStorage *)context;
    return storage != NULL && manifest != NULL && storage->slot_ok &&
        (slot == DAK_AUR_SLOT_A || slot == DAK_AUR_SLOT_B);
}

static bool persist_journal_v1(
    const dak_aur_journal_record_v1 *journal,
    void *context
)
{
    HarnessStorage *storage = (HarnessStorage *)context;
    dak_aur_record decoded;

    if (storage == NULL || journal == NULL) {
        return false;
    }
    ++storage->persist_calls;
    if (!storage->persist_ok ||
        dak_aur_journal_record_validate_v1(journal, &decoded) != DAK_AUR_OK) {
        return false;
    }

    storage->durable_record = *journal;
    storage->durable_record_valid = true;
    return true;
}

static bool arm_boot_slot(dak_aur_slot candidate, void *context)
{
    HarnessStorage *storage = (HarnessStorage *)context;
    if (storage == NULL || !storage->arm_ok) {
        return false;
    }
    storage->armed_slot = candidate;
    return true;
}

static bool restore_boot_slot(dak_aur_slot previous, void *context)
{
    HarnessStorage *storage = (HarnessStorage *)context;
    if (storage == NULL || !storage->restore_ok) {
        return false;
    }
    storage->armed_slot = previous;
    return true;
}

static bool mark_slot_good(dak_aur_slot slot, void *context)
{
    HarnessStorage *storage = (HarnessStorage *)context;
    if (storage == NULL || slot != storage->armed_slot) {
        return false;
    }
    storage->good_slot = slot;
    return true;
}

static const wchar_t *phase_name(dak_aur_phase phase)
{
    switch (phase) {
        case DAK_AUR_PHASE_IDLE: return L"IDLE";
        case DAK_AUR_PHASE_PREPARED: return L"PREPARED";
        case DAK_AUR_PHASE_BOOT_PENDING: return L"BOOT_PENDING";
        case DAK_AUR_PHASE_CONFIRMED: return L"CONFIRMED";
        case DAK_AUR_PHASE_ROLLBACK_PENDING: return L"ROLLBACK_PENDING";
        case DAK_AUR_PHASE_ROLLED_BACK: return L"ROLLED_BACK";
        case DAK_AUR_PHASE_ABORTED: return L"ABORTED";
        default: return L"UNKNOWN";
    }
}

static void update_status(HarnessState *state, const wchar_t *action)
{
    (void)swprintf(
        state->status,
        160u,
        L"%ls | phase=%ls | release=%llu | attempts=%u/%u | persists=%u",
        action,
        phase_name(state->record.phase),
        (unsigned long long)state->record.release_sequence,
        state->record.boot_attempts,
        state->record.attempt_limit,
        state->storage.persist_calls
    );
}

static void fill_rect(
    uint32_t *pixels,
    int32_t left,
    int32_t top,
    int32_t width,
    int32_t height,
    uint32_t color
)
{
    int32_t x0 = left < 0 ? 0 : left;
    int32_t y0 = top < 0 ? 0 : top;
    int32_t x1 = left + width;
    int32_t y1 = top + height;

    if (x1 > HARNESS_WIDTH) x1 = HARNESS_WIDTH;
    if (y1 > HARNESS_HEIGHT) y1 = HARNESS_HEIGHT;
    if (width <= 0 || height <= 0 || x0 >= x1 || y0 >= y1) return;

    for (int32_t y = y0; y < y1; ++y) {
        uint32_t *row = pixels + (size_t)y * (size_t)HARNESS_WIDTH;
        for (int32_t x = x0; x < x1; ++x) {
            row[x] = color;
        }
    }
}

static void frame_2px(
    uint32_t *pixels,
    int32_t x,
    int32_t y,
    int32_t width,
    int32_t height,
    uint32_t fill,
    uint32_t border
)
{
    if (width <= 0 || height <= 0) return;
    fill_rect(pixels, x, y, width, height, border);
    fill_rect(pixels, x + 2, y + 2, width - 4, height - 4, fill);
}

static void render_frame(HarnessState *state)
{
    const uint32_t active_color =
        state->policy.active_slot == DAK_AUR_SLOT_A ? COLOR_YELLOW : COLOR_WHITE;
    const uint32_t candidate_color =
        state->record.phase == DAK_AUR_PHASE_BOOT_PENDING ||
        state->record.phase == DAK_AUR_PHASE_CONFIRMED
            ? COLOR_YELLOW : COLOR_BLACK;

    if (state->pixels == NULL) return;

    for (size_t index = 0u;
         index < (size_t)HARNESS_WIDTH * (size_t)HARNESS_HEIGHT;
         ++index) {
        state->pixels[index] = COLOR_BLACK;
    }

    frame_2px(state->pixels, 24, 24, HARNESS_WIDTH - 48, HARNESS_HEIGHT - 48,
        COLOR_BLACK, COLOR_YELLOW);
    frame_2px(state->pixels, 48, 56, HARNESS_WIDTH - 96, 84,
        COLOR_WHITE, COLOR_BLACK);

    frame_2px(state->pixels, 64, 176, 210, 54, active_color, COLOR_YELLOW);
    frame_2px(state->pixels, 366, 176, 210, 54, candidate_color, COLOR_YELLOW);
    frame_2px(state->pixels, 48, 252, HARNESS_WIDTH - 96, 40,
        COLOR_WHITE, COLOR_YELLOW);
}

static void paint_window(HWND hwnd, const HarnessState *state)
{
    PAINTSTRUCT paint;
    HDC hdc = BeginPaint(hwnd, &paint);
    BITMAPINFO bitmap_info;

    if (state->pixels == NULL) {
        EndPaint(hwnd, &paint);
        return;
    }

    ZeroMemory(&bitmap_info, sizeof(bitmap_info));
    bitmap_info.bmiHeader.biSize = (DWORD)sizeof(BITMAPINFOHEADER);
    bitmap_info.bmiHeader.biWidth = HARNESS_WIDTH;
    bitmap_info.bmiHeader.biHeight = -HARNESS_HEIGHT;
    bitmap_info.bmiHeader.biPlanes = 1;
    bitmap_info.bmiHeader.biBitCount = 32;
    bitmap_info.bmiHeader.biCompression = BI_RGB;
    bitmap_info.bmiHeader.biSizeImage = (DWORD)state->pixel_bytes;

    (void)StretchDIBits(
        hdc, 0, 0, HARNESS_WIDTH, HARNESS_HEIGHT,
        0, 0, HARNESS_WIDTH, HARNESS_HEIGHT,
        state->pixels, &bitmap_info, DIB_RGB_COLORS, SRCCOPY
    );

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0x0d, 0x0d, 0x0d));
    (void)TextOutW(hdc, 64, 72,
        L"DAK AUR UPDATE / RECOVERY  [Space: stage | C: confirm | R: rollback]",
        lstrlenW(L"DAK AUR UPDATE / RECOVERY  [Space: stage | C: confirm | R: rollback]"));
    (void)TextOutW(hdc, 64, 100, state->status, lstrlenW(state->status));
    (void)TextOutW(hdc, 84, 195, L"ACTIVE SLOT",
        lstrlenW(L"ACTIVE SLOT"));
    (void)TextOutW(hdc, 386, 195, L"CANDIDATE SLOT",
        lstrlenW(L"CANDIDATE SLOT"));
    (void)TextOutW(hdc, 64, 264,
        L"CRC32C journal: durable mock adapter | signature: simulated test provider",
        lstrlenW(L"CRC32C journal: durable mock adapter | signature: simulated test provider"));

    EndPaint(hwnd, &paint);
}

static void stage_update(HWND hwnd)
{
    if (g_state.record.phase == DAK_AUR_PHASE_PREPARED ||
        g_state.record.phase == DAK_AUR_PHASE_BOOT_PENDING ||
        g_state.record.phase == DAK_AUR_PHASE_ROLLBACK_PENDING) {
        g_state.last_status = DAK_AUR_INVALID_STATE;
    } else {
        if (g_state.transaction_id != UINT64_MAX) {
            ++g_state.transaction_id;
        }
        g_state.last_status = dak_aur_stage_and_arm(
            &g_state.manifest,
            &g_state.policy,
            &g_state.ops,
            g_state.transaction_id,
            &g_state.record
        );
    }

    update_status(&g_state, g_state.last_status == DAK_AUR_OK
        ? L"STAGED" : L"STAGE REJECTED");
    render_frame(&g_state);
    InvalidateRect(hwnd, NULL, FALSE);
}

static void confirm_candidate(HWND hwnd)
{
    if (g_state.record.phase != DAK_AUR_PHASE_BOOT_PENDING) {
        g_state.last_status = DAK_AUR_INVALID_STATE;
    } else {
        const dak_aur_slot candidate = g_state.record.candidate_slot;
        g_state.last_status = dak_aur_confirm_boot(
            &g_state.ops, &g_state.record, candidate);
        if (g_state.last_status == DAK_AUR_OK) {
            g_state.policy.active_slot = candidate;
            g_state.policy.installed_version = g_state.manifest.version;
            g_state.policy.installed_sequence = g_state.manifest.sequence;
            if (g_state.manifest.version.part[2] != UINT32_MAX &&
                g_state.manifest.sequence != UINT64_MAX) {
                ++g_state.manifest.version.part[2];
                ++g_state.manifest.sequence;
            }
        }
    }

    update_status(&g_state, g_state.last_status == DAK_AUR_OK
        ? L"BOOT CONFIRMED" : L"CONFIRM REJECTED");
    render_frame(&g_state);
    InvalidateRect(hwnd, NULL, FALSE);
}

static void simulate_failed_boots(HWND hwnd)
{
    if (g_state.record.phase != DAK_AUR_PHASE_BOOT_PENDING) {
        g_state.last_status = DAK_AUR_INVALID_STATE;
    } else {
        g_state.last_status = DAK_AUR_OK;
        for (uint32_t attempt = 0u;
             attempt < g_state.record.attempt_limit &&
             g_state.record.phase == DAK_AUR_PHASE_BOOT_PENDING;
             ++attempt) {
            g_state.last_status = dak_aur_report_boot_failure(
                &g_state.ops,
                &g_state.record,
                g_state.record.candidate_slot
            );
            if (g_state.last_status != DAK_AUR_OK) break;
        }
    }

    update_status(&g_state, g_state.record.phase == DAK_AUR_PHASE_ROLLED_BACK
        ? L"ROLLBACK COMPLETE" : L"ROLLBACK NOT COMPLETED");
    render_frame(&g_state);
    InvalidateRect(hwnd, NULL, FALSE);
}

static LRESULT CALLBACK window_proc(
    HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_KEYDOWN:
            if (((uintptr_t)lparam & ((uintptr_t)1u << 30u)) != 0u) {
                return 0;
            }
            if (wparam == VK_ESCAPE) {
                DestroyWindow(hwnd);
                return 0;
            }
            if (wparam == VK_SPACE) {
                stage_update(hwnd);
                return 0;
            }
            if (wparam == (WPARAM)'C') {
                confirm_candidate(hwnd);
                return 0;
            }
            if (wparam == (WPARAM)'R') {
                simulate_failed_boots(hwnd);
                return 0;
            }
            break;
        case WM_PAINT:
            paint_window(hwnd, &g_state);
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

static void initialize_state(HarnessState *state)
{
    ZeroMemory(state, sizeof(*state));

    state->storage.signature_ok = true;
    state->storage.write_ok = true;
    state->storage.slot_ok = true;
    state->storage.persist_ok = true;
    state->storage.arm_ok = true;
    state->storage.restore_ok = true;
    state->storage.armed_slot = DAK_AUR_SLOT_A;
    state->storage.good_slot = DAK_AUR_SLOT_A;

    (void)memcpy(state->manifest.package_id, "dak.system.image",
        sizeof("dak.system.image"));
    (void)memcpy(state->manifest.architecture, "x86_64", sizeof("x86_64"));
    (void)memcpy(state->manifest.signer, "qa-test-provider",
        sizeof("qa-test-provider"));
    state->manifest.version.part[0] = 1u;
    state->manifest.version.part[1] = 1u;
    state->manifest.version.part[2] = 0u;
    state->manifest.sequence = 2u;
    state->manifest.payload_size = 1024u;
    (void)memset(state->manifest.sha256, 'a', DAK_AUR_DIGEST_HEX_LENGTH);
    state->manifest.sha256[DAK_AUR_DIGEST_HEX_LENGTH] = '\0';
    state->manifest.format_version = 1u;
    state->manifest.security_epoch = 1u;

    state->policy.architecture = "x86_64";
    state->policy.installed_version.part[0] = 1u;
    state->policy.installed_version.part[1] = 0u;
    state->policy.installed_version.part[2] = 0u;
    state->policy.installed_sequence = 1u;
    state->policy.minimum_security_epoch = 1u;
    state->policy.maximum_payload_size = 1024u * 1024u;
    state->policy.available_inactive_bytes = 1024u * 1024u;
    state->policy.active_slot = DAK_AUR_SLOT_A;

    state->ops.verify_manifest = verify_manifest;
    state->ops.write_inactive_slot = write_inactive_slot;
    state->ops.verify_inactive_slot = verify_inactive_slot;
    state->ops.persist_record = NULL;
    state->ops.arm_boot_slot = arm_boot_slot;
    state->ops.restore_boot_slot = restore_boot_slot;
    state->ops.mark_slot_good = mark_slot_good;
    state->ops.context = &state->storage;
    state->ops.persist_journal_v1 = persist_journal_v1;

    state->transaction_id = 100u;
    state->last_status = DAK_AUR_OK;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous,
                   LPSTR command_line, int show_command)
{
    WNDCLASSW window_class;
    RECT window_rect = {0, 0, HARNESS_WIDTH, HARNESS_HEIGHT};
    HWND hwnd;
    MSG message;
    int message_result;
    int exit_code = 0;

    (void)previous;
    (void)command_line;
    initialize_state(&g_state);

    g_state.pixel_bytes =
        (size_t)HARNESS_WIDTH * (size_t)HARNESS_HEIGHT * sizeof(uint32_t);
    g_state.pixels = (uint32_t *)calloc(1u, g_state.pixel_bytes);
    if (g_state.pixels == NULL) return 1;

    update_status(&g_state, L"READY");
    render_frame(&g_state);

    ZeroMemory(&window_class, sizeof(window_class));
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.lpszClassName = HARNESS_CLASS;
    if (RegisterClassW(&window_class) == 0u) {
        free(g_state.pixels);
        return 2;
    }

    AdjustWindowRect(&window_rect,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    hwnd = CreateWindowExW(
        0u, HARNESS_CLASS, L"DAK AUR — Update / Recovery QA",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        window_rect.right - window_rect.left,
        window_rect.bottom - window_rect.top,
        NULL, NULL, instance, NULL
    );
    if (hwnd == NULL) {
        (void)UnregisterClassW(HARNESS_CLASS, instance);
        free(g_state.pixels);
        return 3;
    }

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);
    while ((message_result = GetMessageW(&message, NULL, 0u, 0u)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (message_result < 0) exit_code = 4;

    (void)UnregisterClassW(HARNESS_CLASS, instance);
    free(g_state.pixels);
    g_state.pixels = NULL;
    return exit_code;
}
