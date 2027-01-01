#include <dak/shell_session.h>

static int valid_form_factor(uint32_t value)
{
    return value >= (uint32_t)DAK_SHELL_FORM_DESKTOP
        && value <= (uint32_t)DAK_SHELL_FORM_RUGGED_HANDHELD;
}

dak_shell_session_result dak_shell_session_validate(const dak_shell_session_request_v1 *request)
{
    uint64_t mandatory = DAK_SHELL_CAP_DISPLAY | DAK_SHELL_CAP_INPUT |
        DAK_SHELL_CAP_SESSION | DAK_SHELL_CAP_COMPOSITOR;

    if (request == 0) return DAK_SHELL_SESSION_INVALID_ARGUMENT;
    if (request->struct_size != (uint32_t)sizeof(*request)
        || request->abi_version != DAK_SHELL_SESSION_ABI_VERSION)
        return DAK_SHELL_SESSION_ABI_MISMATCH;
    if (request->shell_id != (uint32_t)DAK_SHELL_MORA_DESKTOP
        && request->shell_id != (uint32_t)DAK_SHELL_ANTHEM_MOBILE)
        return DAK_SHELL_SESSION_INVALID_SHELL;
    if (!valid_form_factor(request->form_factor))
        return DAK_SHELL_SESSION_INVALID_FORM_FACTOR;
    if (request->shell_id == (uint32_t)DAK_SHELL_MORA_DESKTOP
        && request->form_factor != (uint32_t)DAK_SHELL_FORM_DESKTOP)
        return DAK_SHELL_SESSION_UNSUPPORTED_TARGET;
    if (request->shell_id == (uint32_t)DAK_SHELL_ANTHEM_MOBILE
        && request->form_factor == (uint32_t)DAK_SHELL_FORM_DESKTOP)
        return DAK_SHELL_SESSION_UNSUPPORTED_TARGET;
    if (request->viewport_width_px < DAK_SHELL_SESSION_MIN_VIEWPORT_PX
        || request->viewport_width_px > DAK_SHELL_SESSION_MAX_VIEWPORT_PX
        || request->viewport_height_px < DAK_SHELL_SESSION_MIN_VIEWPORT_PX
        || request->viewport_height_px > DAK_SHELL_SESSION_MAX_VIEWPORT_PX)
        return DAK_SHELL_SESSION_INVALID_VIEWPORT;
    if (request->density_dpi < DAK_SHELL_SESSION_MIN_DENSITY_DPI
        || request->density_dpi > DAK_SHELL_SESSION_MAX_DENSITY_DPI)
        return DAK_SHELL_SESSION_INVALID_DENSITY;

    if (request->shell_id == (uint32_t)DAK_SHELL_MORA_DESKTOP)
        mandatory |= DAK_SHELL_CAP_WINDOW_MANAGER;
    else
        mandatory |= DAK_SHELL_CAP_TOUCH | DAK_SHELL_CAP_ACCESSIBILITY;

    if ((request->required_capabilities & mandatory) != mandatory
        || (request->granted_capabilities & request->required_capabilities)
            != request->required_capabilities)
        return DAK_SHELL_SESSION_MISSING_CAPABILITY;
    if (request->session_epoch == 0u) return DAK_SHELL_SESSION_STALE_EPOCH;
    return DAK_SHELL_SESSION_OK;
}

dak_shell_session_result dak_shell_session_admit(
    const dak_shell_session_request_v1 *request,
    uint64_t current_session_epoch,
    int caller_authenticated)
{
    dak_shell_session_result result = dak_shell_session_validate(request);
    if (result != DAK_SHELL_SESSION_OK) return result;
    if (caller_authenticated == 0) return DAK_SHELL_SESSION_UNAUTHENTICATED_CALLER;
    if (current_session_epoch == 0u || request->session_epoch != current_session_epoch)
        return DAK_SHELL_SESSION_STALE_EPOCH;
    return DAK_SHELL_SESSION_OK;
}

const char *dak_shell_session_result_name(dak_shell_session_result result)
{
    switch (result) {
    case DAK_SHELL_SESSION_OK: return "ok";
    case DAK_SHELL_SESSION_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_SHELL_SESSION_ABI_MISMATCH: return "abi-mismatch";
    case DAK_SHELL_SESSION_INVALID_SHELL: return "invalid-shell";
    case DAK_SHELL_SESSION_INVALID_FORM_FACTOR: return "invalid-form-factor";
    case DAK_SHELL_SESSION_UNSUPPORTED_TARGET: return "unsupported-target";
    case DAK_SHELL_SESSION_INVALID_VIEWPORT: return "invalid-viewport";
    case DAK_SHELL_SESSION_INVALID_DENSITY: return "invalid-density";
    case DAK_SHELL_SESSION_MISSING_CAPABILITY: return "missing-capability";
    case DAK_SHELL_SESSION_UNAUTHENTICATED_CALLER: return "unauthenticated-caller";
    case DAK_SHELL_SESSION_STALE_EPOCH: return "stale-epoch";
    default: return "unknown-result";
    }
}
