#include "dak/reaper/platform_adapter.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef struct MockSystemHost {
    uint64_t clock_ns;
    uint64_t next_handle;
    uint64_t opened_handle;
    uint32_t calls;
    uint32_t closed_handles;
} MockSystemHost;

static int mock_system_dispatch(
    void *context,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
) {
    MockSystemHost *state = (MockSystemHost *)context;
    const ReaperPlatformRequest *request =
        (const ReaperPlatformRequest *)input;
    ReaperPlatformResponse *response = (ReaperPlatformResponse *)output;

    if (state == NULL || request == NULL || response == NULL ||
        output_size == NULL || input_size != sizeof(*request) ||
        output_capacity != sizeof(*response))
        return -1;

    *output_size = 0U;
    ++state->calls;

    switch (operation) {
    case DAK_SYSTEM_CLOCK_MONOTONIC_NS:
        if (request->operation != (uint32_t)REAPER_PLATFORM_OP_CLOCK_MONOTONIC)
            return -1;
        response->value = state->clock_ns;
        break;

    case DAK_SYSTEM_FS_OPEN: {
        static const char expected_path[] = "/tmp/reaper-adapter-test";
        if (request->operation != (uint32_t)REAPER_PLATFORM_OP_FILE_OPEN_READ ||
            request->input == NULL ||
            request->input_size != (uint32_t)(sizeof(expected_path) - 1U) ||
            memcmp(request->input, expected_path, sizeof(expected_path) - 1U) != 0)
            return -1;
        state->opened_handle = ++state->next_handle;
        response->value = state->opened_handle;
        break;
    }

    case DAK_SYSTEM_FS_READ: {
        static const uint8_t bytes[] = {'o', 'k'};
        if (request->operation != (uint32_t)REAPER_PLATFORM_OP_FILE_READ ||
            request->handle != state->opened_handle ||
            response->output == NULL ||
            response->output_capacity < (uint32_t)sizeof(bytes))
            return -1;
        memcpy(response->output, bytes, sizeof(bytes));
        response->output_size = (uint32_t)sizeof(bytes);
        break;
    }

    case DAK_SYSTEM_FS_CLOSE:
        if (request->operation != (uint32_t)REAPER_PLATFORM_OP_HANDLE_CLOSE ||
            request->handle != state->opened_handle ||
            request->arg0 != (uint64_t)REAPER_PLATFORM_HANDLE_FILE)
            return -1;
        ++state->closed_handles;
        break;

    default:
        return -1;
    }

    *output_size = sizeof(*response);
    return 0;
}

static void test_reaper_platform_uses_dak_system_host(void) {
    static const char path[] = "/tmp/reaper-adapter-test";
    MockSystemHost state = { UINT64_C(123456), UINT64_C(40), 0U, 0U, 0U };
    DakSystemHost system_host = {
        DAK_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(DakSystemHost),
        DAK_SYSTEM_CAP_CLOCK | DAK_SYSTEM_CAP_FS_HANDLE | DAK_SYSTEM_CAP_FS_READ,
        &state,
        mock_system_dispatch
    };
    DakReaperPlatformAdapterV1 adapter = {0};
    DakSystemError error = { DAK_SYSTEM_OK, {0} };
    ReaperPlatformContext platform;
    ReaperPlatformRequest request;
    ReaperPlatformResponse response;
    uint64_t file_handle;
    char read_buffer[8] = {0};
    uint32_t calls_before_unsupported;

    assert(dak_reaper_platform_adapter_v1_init(
        &adapter, &system_host, &error) == DAK_SYSTEM_OK);

    assert(reaper_platform_init(
        &platform,
        REAPER_PLATFORM_CAP_CLOCK |
            REAPER_PLATFORM_CAP_FILESYSTEM_READ |
            REAPER_PLATFORM_CAP_CRYPTO,
        REAPER_PLATFORM_MAX_PAYLOAD,
        4U,
        dak_reaper_platform_adapter_v1_dispatch,
        &adapter) == REAPER_PLATFORM_OK);

    memset(&request, 0, sizeof(request));
    memset(&response, 0, sizeof(response));
    request.operation = (uint32_t)REAPER_PLATFORM_OP_CLOCK_MONOTONIC;
    assert(reaper_platform_call(&platform, &request, &response) == REAPER_PLATFORM_OK);
    assert(response.value == state.clock_ns);

    memset(&request, 0, sizeof(request));
    memset(&response, 0, sizeof(response));
    request.operation = (uint32_t)REAPER_PLATFORM_OP_FILE_OPEN_READ;
    request.input = path;
    request.input_size = (uint32_t)(sizeof(path) - 1U);
    assert(reaper_platform_call(&platform, &request, &response) == REAPER_PLATFORM_OK);
    assert(response.handle != 0U);
    file_handle = response.handle;

    memset(&request, 0, sizeof(request));
    memset(&response, 0, sizeof(response));
    request.operation = (uint32_t)REAPER_PLATFORM_OP_FILE_READ;
    request.handle = file_handle;
    response.output = read_buffer;
    response.output_capacity = (uint32_t)sizeof(read_buffer);
    assert(reaper_platform_call(&platform, &request, &response) == REAPER_PLATFORM_OK);
    assert(response.output_size == 2U);
    assert(memcmp(read_buffer, "ok", 2U) == 0);

    system_host.granted_capabilities &= ~(uint64_t)DAK_SYSTEM_CAP_FS_READ;
    memset(&request, 0, sizeof(request));
    memset(&response, 0, sizeof(response));
    request.operation = (uint32_t)REAPER_PLATFORM_OP_FILE_READ;
    request.handle = file_handle;
    response.output = read_buffer;
    response.output_capacity = (uint32_t)sizeof(read_buffer);
    assert(reaper_platform_call(&platform, &request, &response) ==
        REAPER_PLATFORM_PERMISSION_DENIED);
    system_host.granted_capabilities |= DAK_SYSTEM_CAP_FS_READ;

    calls_before_unsupported = state.calls;
    memset(&request, 0, sizeof(request));
    memset(&response, 0, sizeof(response));
    request.operation = (uint32_t)REAPER_PLATFORM_OP_CRYPTO_HASH;
    assert(reaper_platform_call(&platform, &request, &response) ==
        REAPER_PLATFORM_UNSUPPORTED_OPERATION);
    assert(state.calls == calls_before_unsupported);

    assert(reaper_platform_close(&platform, file_handle) == REAPER_PLATFORM_OK);
    assert(state.closed_handles == 1U);

    memset(&request, 0, sizeof(request));
    memset(&response, 0, sizeof(response));
    request.operation = (uint32_t)REAPER_PLATFORM_OP_FILE_READ;
    request.handle = file_handle;
    assert(reaper_platform_call(&platform, &request, &response) ==
        REAPER_PLATFORM_STALE_HANDLE);
}

int main(void) {
    test_reaper_platform_uses_dak_system_host();
    return 0;
}
