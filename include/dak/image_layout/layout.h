#ifndef DAK_IMAGE_LAYOUT_LAYOUT_H
#define DAK_IMAGE_LAYOUT_LAYOUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_IMAGE_LAYOUT_MAX_IMAGE_BYTES UINT64_C(68719476736)

typedef enum {
    DAK_IMAGE_LAYOUT_OK = 0,
    DAK_IMAGE_LAYOUT_INVALID_ARGUMENT = 1,
    DAK_IMAGE_LAYOUT_INVALID_ALIGNMENT = 2,
    DAK_IMAGE_LAYOUT_INVALID_SECTOR_SIZE = 3,
    DAK_IMAGE_LAYOUT_OVERFLOW = 4,
    DAK_IMAGE_LAYOUT_LIMIT_EXCEEDED = 5
} DakImageLayoutStatus;

/* Checked power-of-two alignment. On failure, *aligned_out is unchanged. */
DakImageLayoutStatus dak_image_layout_align_up(
    uint64_t value,
    uint64_t alignment,
    uint64_t limit,
    uint64_t *aligned_out
);

/*
 * Calculate a sector-rounded, aligned half-open range [start_out, end_out).
 * This function never opens or writes a device or image file.
 * On failure, both output values are unchanged.
 */
DakImageLayoutStatus dak_image_layout_range(
    uint64_t cursor,
    uint64_t requested_bytes,
    uint32_t sector_size,
    uint64_t alignment_bytes,
    uint64_t image_limit,
    uint64_t *start_out,
    uint64_t *end_out
);

#ifdef __cplusplus
}
#endif

#endif
