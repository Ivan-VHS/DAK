#include "pytyliki_platform.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static ReaperPlatformStatus mock_dispatch(
    void *userdata, const ReaperPlatformRequest *request,
    ReaperPlatformResponse *response) {
    uint32_t *calls = (uint32_t *)userdata;
    ++*calls;
    if (request->operation == REAPER_PLATFORM_OP_DEVICE_ENUMERATE) {
        static const char inventory[] = "cpu0";
        assert(response->output_capacity >= sizeof inventory - 1u);
        memcpy(response->output, inventory, sizeof inventory - 1u);
        response->output_size = (uint32_t)(sizeof inventory - 1u);
        return REAPER_PLATFORM_OK;
    }
    if (request->operation == REAPER_PLATFORM_OP_CLOCK_MONOTONIC) {
        response->value = UINT64_C(777);
        return REAPER_PLATFORM_OK;
    }
    return REAPER_PLATFORM_UNSUPPORTED_OPERATION;
}

int main(void) {
    ReaperPlatformContext platform;
    PytylikiReaperSnapshot snapshot;
    uint32_t calls = 0u;
    char inventory[8] = {0};
    assert(reaper_platform_init(&platform,
        REAPER_PLATFORM_CAP_DEVICE_DISCOVERY | REAPER_PLATFORM_CAP_CLOCK,
        1024u, 4u, mock_dispatch, &calls) == REAPER_PLATFORM_OK);
    assert(pytyliki_reaper_collect_snapshot(&platform, inventory, sizeof inventory,
        &snapshot) == REAPER_PLATFORM_OK);
    assert(calls == 2u);
    assert(snapshot.inventory_size == 4u);
    assert(snapshot.monotonic_time_ns == UINT64_C(777));
    assert(memcmp(inventory, "cpu0", 4u) == 0);
    return 0;
}
