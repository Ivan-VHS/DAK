#ifndef DAK_GUARD_H
#define DAK_GUARD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum DakGuardStatus {
    DAK_GUARD_OK = 0,
    DAK_GUARD_INVALID_ARGUMENT = -1,
    DAK_GUARD_RANGE_OVERFLOW = -2,
    DAK_GUARD_OUT_OF_BOUNDS = -3,
    DAK_GUARD_BAD_ALIGNMENT = -4
} DakGuardStatus;

typedef struct DakGuardStats {
    uint64_t checked_regions;
    uint64_t accepted_regions;
    uint64_t rejected_regions;
    uint64_t rejected_bytes;
} DakGuardStats;

/* Validates a caller-owned memory span; it does not inspect page permissions. */
DakGuardStatus dak_guard_check_span(
    const void *pointer,
    size_t span_bytes,
    size_t required_alignment,
    size_t available_bytes,
    DakGuardStats *stats
);

#ifdef __cplusplus
}
#endif

#endif
