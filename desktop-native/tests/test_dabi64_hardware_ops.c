#include "dak/reaper/dabi64_desktop.h"
#include "dak/reaper/system.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static int host_success(
    void *context,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
)
{
    (void)context;
    (void)operation;
    (void)input;
    (void)input_size;
    (void)output;
    (void)output_capacity;
    if (output_size == NULL) return -1;
    *output_size = 0U;
    return 0;
}

static int host_overreports(
    void *context,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
)
{
    (void)context;
    (void)operation;
    (void)input;
    (void)input_size;
    (void)output;
    if (output_size == NULL) return -1;
    *output_size = output_capacity + 1U;
    return 0;
}

static DakDabi64DesktopRequestV1 make_request(DakSystemOperation operation)
{
    DakDabi64DesktopRequestV1 request = {0};
    request.struct_size = (uint32_t)sizeof(request);
    request.abi_version = DAK_DABI64_DESKTOP_ABI_VERSION;
    request.operation = (uint16_t)operation;
    request.request_id = 1U;
    request.sequence = 1U;
    return request;
}

static void test_operation_catalogue(void)
{
    static const DakSystemOperation operations[] = {
        DAK_SYSTEM_DESKTOP_OUTPUT_ENUMERATE,
        DAK_SYSTEM_DESKTOP_SURFACE_CREATE,
        DAK_SYSTEM_DESKTOP_SURFACE_COMMIT,
        DAK_SYSTEM_DESKTOP_WINDOW_CREATE,
        DAK_SYSTEM_DESKTOP_WINDOW_CONFIGURE,
        DAK_SYSTEM_DESKTOP_WINDOW_DESTROY,
        DAK_SYSTEM_DESKTOP_WINDOW_FOCUS,
        DAK_SYSTEM_DESKTOP_INPUT_READ,
        DAK_SYSTEM_DESKTOP_SESSION_SWITCH,
        DAK_SYSTEM_DESKTOP_NOTIFICATION_POST
    };

    for (size_t index = 0U;
         index < sizeof(operations) / sizeof(operations[0]); ++index) {
        const DakSystemOperationInfo *info =
            dak_system_operation_find(operations[index]);
        const DakDabi64DesktopRequestV1 request =
            make_request(operations[index]);
        assert(info != NULL);
        assert(info->required_capabilities != 0U);
        assert(dak_dabi64_desktop_request_validate(
            &request, sizeof(request)) == DAK_DABI64_DESKTOP_STATUS_OK);
    }
}

static void test_least_authority_and_host_contract(void)
{
    DakSystemHost host = {0};
    DakSystemError error = {0};
    uint8_t output[4] = {0};
    size_t output_size = 0U;

    host.abi_version = DAK_SYSTEM_ABI_VERSION;
    host.struct_size = (uint32_t)sizeof(host);
    host.dispatch = host_success;
    host.granted_capabilities =
        DAK_SYSTEM_CAP_DESKTOP_DISPLAY_READ |
        DAK_SYSTEM_CAP_DESKTOP_WINDOW_CREATE |
        DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL |
        DAK_SYSTEM_CAP_DESKTOP_SURFACE_PRESENT |
        DAK_SYSTEM_CAP_DESKTOP_INPUT_READ |
        DAK_SYSTEM_CAP_DESKTOP_SESSION_CONTROL |
        DAK_SYSTEM_CAP_DESKTOP_NOTIFICATION_POST;

    assert(dak_system_operation_find(
        DAK_SYSTEM_DESKTOP_WINDOW_CREATE)->required_capabilities ==
        DAK_SYSTEM_CAP_DESKTOP_WINDOW_CREATE);
    assert(dak_system_operation_find(
        DAK_SYSTEM_DESKTOP_WINDOW_CONFIGURE)->required_capabilities ==
        DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL);
    assert(dak_system_operation_find(
        DAK_SYSTEM_DESKTOP_INPUT_READ)->required_capabilities ==
        DAK_SYSTEM_CAP_DESKTOP_INPUT_READ);
    assert(dak_system_operation_find(
        DAK_SYSTEM_DESKTOP_NOTIFICATION_POST)->required_capabilities ==
        DAK_SYSTEM_CAP_DESKTOP_NOTIFICATION_POST);

    assert(dak_system_invoke(&host, DAK_SYSTEM_DESKTOP_WINDOW_CREATE,
        NULL, 0U, NULL, 0U, &output_size, &error) == DAK_SYSTEM_OK);
    host.granted_capabilities &= ~DAK_SYSTEM_CAP_DESKTOP_WINDOW_CREATE;
    assert(dak_system_invoke(&host, DAK_SYSTEM_DESKTOP_WINDOW_CREATE,
        NULL, 0U, NULL, 0U, &output_size, &error) == DAK_SYSTEM_ACCESS_DENIED);

    host.granted_capabilities |= DAK_SYSTEM_CAP_DESKTOP_WINDOW_CREATE;
    host.dispatch = host_overreports;
    assert(dak_system_invoke(&host, DAK_SYSTEM_DESKTOP_WINDOW_CREATE,
        NULL, 0U, output, sizeof(output), &output_size, &error) ==
        DAK_SYSTEM_HOST_CONTRACT_VIOLATION);
    assert(output_size == 0U);
}

int main(void)
{
    test_operation_catalogue();
    test_least_authority_and_host_contract();
    puts("DABI64 desktop operation contracts passed");
    return 0;
}
