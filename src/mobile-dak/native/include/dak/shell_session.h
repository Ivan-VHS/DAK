#ifndef DAK_SHELL_SESSION_H
#define DAK_SHELL_SESSION_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_SHELL_SESSION_ABI_VERSION 1u
#define DAK_SHELL_SESSION_MIN_VIEWPORT_PX 320u
#define DAK_SHELL_SESSION_MAX_VIEWPORT_PX 16384u
#define DAK_SHELL_SESSION_MIN_DENSITY_DPI 80u
#define DAK_SHELL_SESSION_MAX_DENSITY_DPI 640u

typedef enum dak_shell_id {
    DAK_SHELL_MORA_DESKTOP = 1,
    DAK_SHELL_ANTHEM_MOBILE = 2
} dak_shell_id;
typedef enum dak_shell_form_factor {
    DAK_SHELL_FORM_DESKTOP = 1,
    DAK_SHELL_FORM_PHONE = 2,
    DAK_SHELL_FORM_TABLET = 3,
    DAK_SHELL_FORM_FOLDABLE = 4,
    DAK_SHELL_FORM_RUGGED_HANDHELD = 5
} dak_shell_form_factor;
enum {
    DAK_SHELL_CAP_DISPLAY = UINT64_C(1) << 0,
    DAK_SHELL_CAP_INPUT = UINT64_C(1) << 1,
    DAK_SHELL_CAP_SESSION = UINT64_C(1) << 2,
    DAK_SHELL_CAP_COMPOSITOR = UINT64_C(1) << 3,
    DAK_SHELL_CAP_WINDOW_MANAGER = UINT64_C(1) << 4,
    DAK_SHELL_CAP_TOUCH = UINT64_C(1) << 5,
    DAK_SHELL_CAP_ACCESSIBILITY = UINT64_C(1) << 6
};
typedef enum dak_shell_session_result {
    DAK_SHELL_SESSION_OK = 0,
    DAK_SHELL_SESSION_INVALID_ARGUMENT = 1,
    DAK_SHELL_SESSION_ABI_MISMATCH = 2,
    DAK_SHELL_SESSION_INVALID_SHELL = 3,
    DAK_SHELL_SESSION_INVALID_FORM_FACTOR = 4,
    DAK_SHELL_SESSION_UNSUPPORTED_TARGET = 5,
    DAK_SHELL_SESSION_INVALID_VIEWPORT = 6,
    DAK_SHELL_SESSION_INVALID_DENSITY = 7,
    DAK_SHELL_SESSION_MISSING_CAPABILITY = 8,
    DAK_SHELL_SESSION_UNAUTHENTICATED_CALLER = 9,
    DAK_SHELL_SESSION_STALE_EPOCH = 10
} dak_shell_session_result;

/* Fixed-width ABI. Required capabilities are requests, never implicit grants. */
typedef struct dak_shell_session_request_v1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t shell_id;
    uint32_t form_factor;
    uint32_t viewport_width_px;
    uint32_t viewport_height_px;
    uint32_t density_dpi;
    uint32_t reserved;
    uint64_t session_epoch;
    uint64_t required_capabilities;
    uint64_t granted_capabilities;
} dak_shell_session_request_v1;

/* Pure validation: no session creation, rendering, device access or privilege grant. */
dak_shell_session_result dak_shell_session_validate(const dak_shell_session_request_v1 *request);
/* Caller authentication and epoch evidence must come from a kernel-owned service. */
dak_shell_session_result dak_shell_session_admit(
    const dak_shell_session_request_v1 *request,
    uint64_t current_session_epoch,
    int caller_authenticated);
const char *dak_shell_session_result_name(dak_shell_session_result result);
#ifdef __cplusplus
}
#endif
#endif
