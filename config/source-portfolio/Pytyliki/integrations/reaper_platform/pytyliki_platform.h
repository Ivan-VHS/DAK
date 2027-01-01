#ifndef PYTYLIKI_REAPER_PLATFORM_H
#define PYTYLIKI_REAPER_PLATFORM_H

#include <stdint.h>
#include <reaper/platform_runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint64_t monotonic_time_ns;
    uint32_t inventory_size;
    uint32_t reserved;
} PytylikiReaperSnapshot;

/* Read-only profile adapter: no clock, voltage, firmware, driver or device writes. */
ReaperPlatformStatus pytyliki_reaper_collect_snapshot(
    ReaperPlatformContext *platform,
    void *inventory_output,
    uint32_t inventory_capacity,
    PytylikiReaperSnapshot *snapshot);

#ifdef __cplusplus
}
#endif
#endif
