#include "dak/reaper/platform_adapter.h"

#include <string.h>

static int translate_operation(
    const ReaperPlatformRequest *request,
    DakSystemOperation *operation,
    uint64_t *additional_capabilities
) {
    if (request == NULL || operation == NULL || additional_capabilities == NULL)
        return 0;

    *operation = DAK_SYSTEM_OP_INVALID;
    *additional_capabilities = UINT64_C(0);

    switch (request->operation) {
    case REAPER_PLATFORM_OP_CLOCK_MONOTONIC:
        *operation = DAK_SYSTEM_CLOCK_MONOTONIC_NS;
        return 1;
    case REAPER_PLATFORM_OP_RTC_READ:
        *operation = DAK_SYSTEM_CLOCK_REALTIME_NS;
        return 1;
    case REAPER_PLATFORM_OP_FILE_OPEN_READ:
        *operation = DAK_SYSTEM_FS_OPEN;
        *additional_capabilities = DAK_SYSTEM_CAP_FS_READ;
        return 1;
    case REAPER_PLATFORM_OP_FILE_OPEN_WRITE:
        *operation = DAK_SYSTEM_FS_OPEN;
        *additional_capabilities = DAK_SYSTEM_CAP_FS_WRITE;
        return 1;
    case REAPER_PLATFORM_OP_FILE_READ:
        *operation = DAK_SYSTEM_FS_READ;
        return 1;
    case REAPER_PLATFORM_OP_FILE_WRITE:
        *operation = DAK_SYSTEM_FS_WRITE;
        return 1;
    case REAPER_PLATFORM_OP_FILE_STAT:
        *operation = DAK_SYSTEM_FS_STAT;
        return 1;
    case REAPER_PLATFORM_OP_FILE_RENAME_ATOMIC:
        *operation = DAK_SYSTEM_FS_ATOMIC_REPLACE;
        return 1;
    case REAPER_PLATFORM_OP_PROCESS_SPAWN:
        *operation = DAK_SYSTEM_PROCESS_SPAWN;
        return 1;
    case REAPER_PLATFORM_OP_PROCESS_WAIT:
        *operation = DAK_SYSTEM_PROCESS_WAIT;
        return 1;
    case REAPER_PLATFORM_OP_SOCKET_OPEN:
        *operation = DAK_SYSTEM_NET_SOCKET_OPEN;
        return 1;
    case REAPER_PLATFORM_OP_SOCKET_SEND:
        *operation = DAK_SYSTEM_NET_SEND;
        return 1;
    case REAPER_PLATFORM_OP_SOCKET_RECEIVE:
        *operation = DAK_SYSTEM_NET_RECEIVE;
        return 1;
    case REAPER_PLATFORM_OP_DISPLAY_QUERY:
        *operation = DAK_SYSTEM_DESKTOP_OUTPUT_ENUMERATE;
        return 1;
    case REAPER_PLATFORM_OP_GUI_WINDOW_CREATE:
        *operation = DAK_SYSTEM_DESKTOP_WINDOW_CREATE;
        return 1;
    case REAPER_PLATFORM_OP_GPU_BUFFER_CREATE:
        *operation = DAK_SYSTEM_GPU_RESOURCE_CREATE;
        return 1;
    case REAPER_PLATFORM_OP_GPU_SUBMIT:
        *operation = DAK_SYSTEM_GPU_COMMAND_SUBMIT;
        return 1;
    case REAPER_PLATFORM_OP_AUDIO_STREAM_OPEN:
        *operation = DAK_SYSTEM_AUDIO_STREAM_OPEN;
        return 1;
    case REAPER_PLATFORM_OP_AUDIO_SUBMIT:
        *operation = DAK_SYSTEM_AUDIO_STREAM_SUBMIT;
        return 1;
    case REAPER_PLATFORM_OP_HANDLE_CLOSE:
        switch (request->arg0) {
        case REAPER_PLATFORM_HANDLE_FILE:
            *operation = DAK_SYSTEM_FS_CLOSE;
            return 1;
        case REAPER_PLATFORM_HANDLE_SOCKET:
            *operation = DAK_SYSTEM_NET_SHUTDOWN;
            return 1;
        case REAPER_PLATFORM_HANDLE_WINDOW:
            *operation = DAK_SYSTEM_DESKTOP_WINDOW_DESTROY;
            return 1;
        case REAPER_PLATFORM_HANDLE_GPU_BUFFER:
            *operation = DAK_SYSTEM_GPU_RESOURCE_DESTROY;
            return 1;
        case REAPER_PLATFORM_HANDLE_AUDIO_STREAM:
            *operation = DAK_SYSTEM_AUDIO_STREAM_CLOSE;
            return 1;
        default:
            return 0;
        }
    default:
        return 0;
    }
}

static ReaperPlatformStatus translate_status(DakSystemStatus status) {
    switch (status) {
    case DAK_SYSTEM_OK:
        return REAPER_PLATFORM_OK;
    case DAK_SYSTEM_INVALID_ARGUMENT:
        return REAPER_PLATFORM_INVALID_ARGUMENT;
    case DAK_SYSTEM_UNSUPPORTED_ABI:
        return REAPER_PLATFORM_ABI_MISMATCH;
    case DAK_SYSTEM_UNKNOWN_OPERATION:
    case DAK_SYSTEM_DOMAIN_MISMATCH:
        return REAPER_PLATFORM_UNSUPPORTED_OPERATION;
    case DAK_SYSTEM_ACCESS_DENIED:
        return REAPER_PLATFORM_PERMISSION_DENIED;
    case DAK_SYSTEM_IO_LIMIT:
        return REAPER_PLATFORM_LIMIT_EXCEEDED;
    case DAK_SYSTEM_ADAPTER_UNAVAILABLE:
        return REAPER_PLATFORM_HOST_UNAVAILABLE;
    case DAK_SYSTEM_HOST_FAILURE:
    case DAK_SYSTEM_HOST_CONTRACT_VIOLATION:
        return REAPER_PLATFORM_HOST_FAILURE;
    }
    return REAPER_PLATFORM_HOST_FAILURE;
}

DakSystemStatus dak_reaper_platform_adapter_v1_init(
    DakReaperPlatformAdapterV1 *adapter,
    const DakSystemHost *system_host,
    DakSystemError *error
) {
    DakSystemStatus status;

    if (adapter == NULL || system_host == NULL)
        return DAK_SYSTEM_INVALID_ARGUMENT;

    status = dak_system_host_validate(system_host, error);
    if (status != DAK_SYSTEM_OK) return status;

    adapter->abi_version = DAK_REAPER_PLATFORM_ADAPTER_ABI_VERSION;
    adapter->struct_size = (uint32_t)sizeof(*adapter);
    adapter->system_host = system_host;
    return DAK_SYSTEM_OK;
}

ReaperPlatformStatus dak_reaper_platform_adapter_v1_dispatch(
    void *userdata,
    const ReaperPlatformRequest *request,
    ReaperPlatformResponse *response
) {
    const DakReaperPlatformAdapterV1 *adapter =
        (const DakReaperPlatformAdapterV1 *)userdata;
    DakSystemOperation operation;
    uint64_t additional_capabilities;
    ReaperPlatformResponse host_response;
    DakSystemError error;
    DakSystemStatus status;
    size_t produced = 0U;

    if (adapter == NULL || request == NULL || response == NULL)
        return REAPER_PLATFORM_INVALID_ARGUMENT;
    if (adapter->abi_version != DAK_REAPER_PLATFORM_ADAPTER_ABI_VERSION ||
        adapter->struct_size != (uint32_t)sizeof(*adapter) ||
        adapter->system_host == NULL)
        return REAPER_PLATFORM_ABI_MISMATCH;
    if (request->reserved != 0U ||
        (request->input_size != 0U && request->input == NULL) ||
        (response->output_capacity != 0U && response->output == NULL))
        return REAPER_PLATFORM_INVALID_ARGUMENT;
    if (request->input_size > DAK_SYSTEM_MAX_IO_BYTES ||
        response->output_capacity > DAK_SYSTEM_MAX_IO_BYTES)
        return REAPER_PLATFORM_LIMIT_EXCEEDED;

    if (!translate_operation(request, &operation, &additional_capabilities))
        return REAPER_PLATFORM_UNSUPPORTED_OPERATION;

    if ((adapter->system_host->granted_capabilities & additional_capabilities) !=
        additional_capabilities)
        return REAPER_PLATFORM_PERMISSION_DENIED;

    memset(&host_response, 0, sizeof(host_response));
    host_response.output = response->output;
    host_response.output_capacity = response->output_capacity;

    status = dak_system_invoke(
        adapter->system_host,
        operation,
        request,
        sizeof(*request),
        &host_response,
        sizeof(host_response),
        &produced,
        &error
    );
    if (status != DAK_SYSTEM_OK) return translate_status(status);

    if (produced != sizeof(host_response) ||
        host_response.output != response->output ||
        host_response.output_capacity != response->output_capacity ||
        host_response.output_size > host_response.output_capacity ||
        host_response.reserved != 0U ||
        host_response.handle != 0U)
        return REAPER_PLATFORM_HOST_FAILURE;

    response->value = host_response.value;
    response->handle = 0U;
    response->output_size = host_response.output_size;
    response->flags = host_response.flags;
    response->reserved = 0U;
    return REAPER_PLATFORM_OK;
}
