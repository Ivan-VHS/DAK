#include "dak/image_layout/layout.h"

#include <stddef.h>

static int is_power_of_two_u64(uint64_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int sector_size_is_supported(uint32_t sector_size) {
    return sector_size == 512u || sector_size == 1024u ||
           sector_size == 2048u || sector_size == 4096u;
}

DakImageLayoutStatus dak_image_layout_align_up(
    uint64_t value,
    uint64_t alignment,
    uint64_t limit,
    uint64_t *aligned_out
) {
    if (aligned_out == NULL) {
        return DAK_IMAGE_LAYOUT_INVALID_ARGUMENT;
    }
    if (!is_power_of_two_u64(alignment)) {
        return DAK_IMAGE_LAYOUT_INVALID_ALIGNMENT;
    }
    if (value > limit) {
        return DAK_IMAGE_LAYOUT_LIMIT_EXCEEDED;
    }

    const uint64_t remainder = value % alignment;
    const uint64_t delta = remainder == 0u ? 0u : alignment - remainder;
    if (value > UINT64_MAX - delta) {
        return DAK_IMAGE_LAYOUT_OVERFLOW;
    }

    const uint64_t aligned = value + delta;
    if (aligned > limit) {
        return DAK_IMAGE_LAYOUT_LIMIT_EXCEEDED;
    }

    *aligned_out = aligned;
    return DAK_IMAGE_LAYOUT_OK;
}

DakImageLayoutStatus dak_image_layout_range(
    uint64_t cursor,
    uint64_t requested_bytes,
    uint32_t sector_size,
    uint64_t alignment_bytes,
    uint64_t image_limit,
    uint64_t *start_out,
    uint64_t *end_out
) {
    if (start_out == NULL || end_out == NULL || start_out == end_out ||
        requested_bytes == 0u) {
        return DAK_IMAGE_LAYOUT_INVALID_ARGUMENT;
    }
    if (!sector_size_is_supported(sector_size)) {
        return DAK_IMAGE_LAYOUT_INVALID_SECTOR_SIZE;
    }
    if (!is_power_of_two_u64(alignment_bytes) ||
        alignment_bytes % (uint64_t)sector_size != 0u) {
        return DAK_IMAGE_LAYOUT_INVALID_ALIGNMENT;
    }

    uint64_t start = 0u;
    uint64_t rounded_size = 0u;
    DakImageLayoutStatus status = dak_image_layout_align_up(
        cursor, alignment_bytes, image_limit, &start
    );
    if (status != DAK_IMAGE_LAYOUT_OK) {
        return status;
    }

    status = dak_image_layout_align_up(
        requested_bytes, (uint64_t)sector_size, image_limit, &rounded_size
    );
    if (status != DAK_IMAGE_LAYOUT_OK) {
        return status;
    }
    if (start > UINT64_MAX - rounded_size) {
        return DAK_IMAGE_LAYOUT_OVERFLOW;
    }

    const uint64_t end = start + rounded_size;
    if (end > image_limit) {
        return DAK_IMAGE_LAYOUT_LIMIT_EXCEEDED;
    }

    *start_out = start;
    *end_out = end;
    return DAK_IMAGE_LAYOUT_OK;
}
