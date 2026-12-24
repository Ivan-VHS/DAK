#include "dak/reaper/dabi64_desktop.h"
#include "dak/reaper/system.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static int host_success(void *context, ReaperSystemOperation operation,
                        const void *input, size_t input_size,
                        void *output, size_t output_capacity,
                        size_t *output_size)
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

static ReaperDabi64DesktopRequestV1 make_request(ReaperSystemOperation operation)
{
    ReaperDabi64DesktopRequestV1 request = {0};
    request.struct_size = (uint32_t)sizeof(request);
    request.abi_version = REAPER_DABI64_DESKTOP_ABI_VERSION;
    request.operation = (uint16_t)operation;
    request.request_id = 1U;
    request.sequence = 1U;
    return request;
}

static void test_operation_catalogue(void)
{
    static const ReaperSystemOperation operations[] = {
        REAPER_SYSTEM_GPU_TELEMETRY_QUERY,
        REAPER_SYSTEM_GAMEPAD_ENUMERATE,
        REAPER_SYSTEM_GAMEPAD_VIBRATE,
        REAPER_SYSTEM_DRIVER_ENUMERATE,
        REAPER_SYSTEM_DRIVER_SET_STATE,
        REAPER_SYSTEM_AUDIO_ENDPOINT_ENUMERATE,
        REAPER_SYSTEM_AUDIO_STREAM_ROUTE,
        REAPER_SYSTEM_AI_MODEL_INSPECT,
        REAPER_SYSTEM_AI_INFERENCE
    };
    size_t index;
    for (index = 0U; index < sizeof(operations) / sizeof(operations[0]); ++index) {
        const ReaperSystemOperationInfo *info = reaper_system_operation_find(operations[index]);
        ReaperDabi64DesktopRequestV1 request = make_request(operations[index]);
        assert(info != NULL);
        assert(info->required_capabilities != 0U);
        assert(reaper_dabi64_desktop_request_validate(&request, sizeof(request)) ==
               REAPER_DABI64_DESKTOP_STATUS_OK);
    }
}

static void test_least_authority(void)
{
    ReaperSystemHost host = {0};
    ReaperSystemError error = {0};
    size_t output_size = 0U;
    host.abi_version = REAPER_SYSTEM_ABI_VERSION;
    host.struct_size = (uint32_t)sizeof(host);
    host.dispatch = host_success;
    host.granted_capabilities = REAPER_SYSTEM_CAP_DESKTOP_DRIVER_INSPECT |
        REAPER_SYSTEM_CAP_DESKTOP_DRIVER_ADMIN |
        REAPER_SYSTEM_CAP_DESKTOP_INPUT |
        REAPER_SYSTEM_CAP_DESKTOP_GAMEPAD_RUMBLE |
        REAPER_SYSTEM_CAP_DESKTOP_AUDIO_OUTPUT |
        REAPER_SYSTEM_CAP_DESKTOP_GPU |
        REAPER_SYSTEM_CAP_DESKTOP_AI_INFERENCE;

    assert(reaper_system_operation_find(REAPER_SYSTEM_DRIVER_ENUMERATE)->required_capabilities ==
           REAPER_SYSTEM_CAP_DESKTOP_DRIVER_INSPECT);
    assert(reaper_system_operation_find(REAPER_SYSTEM_DRIVER_SET_STATE)->required_capabilities ==
           REAPER_SYSTEM_CAP_DESKTOP_DRIVER_ADMIN);
    assert(reaper_system_operation_find(REAPER_SYSTEM_GAMEPAD_VIBRATE)->required_capabilities ==
           REAPER_SYSTEM_CAP_DESKTOP_GAMEPAD_RUMBLE);
    assert(reaper_system_operation_find(REAPER_SYSTEM_AUDIO_STREAM_ROUTE)->required_capabilities ==
           REAPER_SYSTEM_CAP_DESKTOP_AUDIO_OUTPUT);
    assert(reaper_system_operation_find(REAPER_SYSTEM_AI_INFERENCE)->required_capabilities ==
           REAPER_SYSTEM_CAP_DESKTOP_AI_INFERENCE);

    assert(reaper_system_invoke(&host, REAPER_SYSTEM_DRIVER_SET_STATE,
        NULL, 0U, NULL, 0U, &output_size, &error) == REAPER_SYSTEM_OK);
    host.granted_capabilities &= ~REAPER_SYSTEM_CAP_DESKTOP_DRIVER_ADMIN;
    assert(reaper_system_invoke(&host, REAPER_SYSTEM_DRIVER_SET_STATE,
        NULL, 0U, NULL, 0U, &output_size, &error) == REAPER_SYSTEM_ACCESS_DENIED);
    assert(reaper_system_invoke(&host, REAPER_SYSTEM_DRIVER_ENUMERATE,
        NULL, 0U, NULL, 0U, &output_size, &error) == REAPER_SYSTEM_OK);
}

int main(void)
{
    test_operation_catalogue();
    test_least_authority();
    puts("DABI64 host hardware operation contracts passed");
    return 0;
}