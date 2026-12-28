#include "dak_guard.h"

#include <stdint.h>

static void increment_saturated(uint64_t *value, uint64_t amount)
{
    if (UINT64_MAX - *value < amount) {
        *value = UINT64_MAX;
    } else {
        *value += amount;
    }
}

static DakGuardStatus reject(DakGuardStats *stats, DakGuardStatus status,
                             size_t span_bytes)
{
    increment_saturated(&stats->rejected_regions, 1u);
    increment_saturated(&stats->rejected_bytes, (uint64_t)span_bytes);
    return status;
}

DakGuardStatus dak_guard_check_span(
    const void *pointer,
    size_t span_bytes,
    size_t required_alignment,
    size_t available_bytes,
    DakGuardStats *stats
)
{
    uintptr_t address;

    if (stats == NULL) {
        return DAK_GUARD_INVALID_ARGUMENT;
    }
    increment_saturated(&stats->checked_regions, 1u);

    if (pointer == NULL || span_bytes == 0u || available_bytes == 0u ||
        required_alignment == 0u ||
        (required_alignment & (required_alignment - 1u)) != 0u) {
        return reject(stats, DAK_GUARD_INVALID_ARGUMENT, span_bytes);
    }
    if (span_bytes > available_bytes) {
        return reject(stats, DAK_GUARD_OUT_OF_BOUNDS, span_bytes);
    }

    address = (uintptr_t)pointer;
    if ((address & (uintptr_t)(required_alignment - 1u)) != 0u) {
        return reject(stats, DAK_GUARD_BAD_ALIGNMENT, span_bytes);
    }
    if (span_bytes - 1u > (size_t)(UINTPTR_MAX - address)) {
        return reject(stats, DAK_GUARD_RANGE_OVERFLOW, span_bytes);
    }

    increment_saturated(&stats->accepted_regions, 1u);
    return DAK_GUARD_OK;
}
