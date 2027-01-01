#include <dak/shell_session.h>
#include <assert.h>
#include <string.h>

static dak_shell_session_request_v1 make_request(uint32_t shell, uint32_t form)
{
    dak_shell_session_request_v1 value;
    memset(&value, 0, sizeof(value));
    value.struct_size = (uint32_t)sizeof(value);
    value.abi_version = DAK_SHELL_SESSION_ABI_VERSION;
    value.shell_id = shell;
    value.form_factor = form;
    value.viewport_width_px = 1920u;
    value.viewport_height_px = 1080u;
    value.density_dpi = 120u;
    value.session_epoch = 7u;
    value.required_capabilities = DAK_SHELL_CAP_DISPLAY | DAK_SHELL_CAP_INPUT
        | DAK_SHELL_CAP_SESSION | DAK_SHELL_CAP_COMPOSITOR;
    if (shell == (uint32_t)DAK_SHELL_MORA_DESKTOP)
        value.required_capabilities |= DAK_SHELL_CAP_WINDOW_MANAGER;
    else
        value.required_capabilities |= DAK_SHELL_CAP_TOUCH | DAK_SHELL_CAP_ACCESSIBILITY;
    value.granted_capabilities = value.required_capabilities;
    return value;
}

static void test_shell_target_separation(void)
{
    const uint32_t mobile_forms[] = {
        DAK_SHELL_FORM_PHONE, DAK_SHELL_FORM_TABLET,
        DAK_SHELL_FORM_FOLDABLE, DAK_SHELL_FORM_RUGGED_HANDHELD
    };
    size_t index;
    dak_shell_session_request_v1 mora =
        make_request(DAK_SHELL_MORA_DESKTOP, DAK_SHELL_FORM_DESKTOP);
    assert(dak_shell_session_validate(&mora) == DAK_SHELL_SESSION_OK);
    mora.form_factor = DAK_SHELL_FORM_PHONE;
    assert(dak_shell_session_validate(&mora) == DAK_SHELL_SESSION_UNSUPPORTED_TARGET);
    for (index = 0u; index < sizeof(mobile_forms) / sizeof(mobile_forms[0]); ++index) {
        dak_shell_session_request_v1 anthem =
            make_request(DAK_SHELL_ANTHEM_MOBILE, mobile_forms[index]);
        assert(dak_shell_session_validate(&anthem) == DAK_SHELL_SESSION_OK);
    }
}

static void test_fail_closed_admission(void)
{
    dak_shell_session_request_v1 request =
        make_request(DAK_SHELL_ANTHEM_MOBILE, DAK_SHELL_FORM_PHONE);
    assert(dak_shell_session_admit(&request, 7u, 1) == DAK_SHELL_SESSION_OK);
    assert(dak_shell_session_admit(&request, 7u, 0) ==
        DAK_SHELL_SESSION_UNAUTHENTICATED_CALLER);
    assert(dak_shell_session_admit(&request, 8u, 1) == DAK_SHELL_SESSION_STALE_EPOCH);
    request.granted_capabilities &= ~((uint64_t)DAK_SHELL_CAP_TOUCH);
    assert(dak_shell_session_validate(&request) == DAK_SHELL_SESSION_MISSING_CAPABILITY);
    request.granted_capabilities |= DAK_SHELL_CAP_TOUCH;
    request.viewport_width_px = 200u;
    assert(dak_shell_session_validate(&request) == DAK_SHELL_SESSION_INVALID_VIEWPORT);
}

int main(void)
{
    test_shell_target_separation();
    test_fail_closed_admission();
    return 0;
}
