#include "pytyliki_platform.h"

#include <string.h>

ReaperPlatformStatus pytyliki_reaper_collect_snapshot(
    ReaperPlatformContext *platform,
    void *inventory_output,
    uint32_t inventory_capacity,
    PytylikiReaperSnapshot *snapshot) {
    ReaperPlatformRequest request;
    ReaperPlatformResponse response;
    ReaperPlatformStatus status;

    if (platform == NULL || snapshot == NULL ||
        (inventory_capacity > 0u && inventory_output == NULL)) {
        return REAPER_PLATFORM_INVALID_ARGUMENT;
    }
    memset(snapshot, 0, sizeof *snapshot);
    memset(&request, 0, sizeof request);
    memset(&response, 0, sizeof response);
    request.operation = (uint32_t)REAPER_PLATFORM_OP_DEVICE_ENUMERATE;
    response.output = inventory_output;
    response.output_capacity = inventory_capacity;
    status = reaper_platform_call(platform, &request, &response);
    if (status != REAPER_PLATFORM_OK) return status;
    snapshot->inventory_size = response.output_size;

    memset(&request, 0, sizeof request);
    memset(&response, 0, sizeof response);
    request.operation = (uint32_t)REAPER_PLATFORM_OP_CLOCK_MONOTONIC;
    status = reaper_platform_call(platform, &request, &response);
    if (status != REAPER_PLATFORM_OK) {
        memset(snapshot, 0, sizeof *snapshot);
        return status;
    }
    snapshot->monotonic_time_ns = response.value;
    return REAPER_PLATFORM_OK;
}
