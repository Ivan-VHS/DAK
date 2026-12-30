#ifndef PYTYLIKI_VIRTUAL_PROGRAMMER_H
#define PYTYLIKI_VIRTUAL_PROGRAMMER_H

#include <stddef.h>
#include <stdint.h>

#define PL_VPROG_MAX_PROTECTED_REGIONS 16u

typedef enum {
    PL_VPROG_OK = 0,
    PL_VPROG_INVALID_ARGUMENT,
    PL_VPROG_OUT_OF_RANGE,
    PL_VPROG_INVALID_GEOMETRY,
    PL_VPROG_MISALIGNED,
    PL_VPROG_PAGE_BOUNDARY,
    PL_VPROG_PROTECTED,
    PL_VPROG_NEEDS_ERASE,
    PL_VPROG_CAPACITY,
    PL_VPROG_VERIFY_MISMATCH
} pl_vprog_status;

typedef struct {
    size_t offset;
    size_t length;
} pl_vprog_region;

typedef struct {
    uint8_t *memory;
    size_t capacity;
    size_t page_size;
    size_t sector_size;
    pl_vprog_region protected_regions[PL_VPROG_MAX_PROTECTED_REGIONS];
    size_t protected_count;
    uint64_t revision;
} pl_vprog_device;

typedef struct {
    pl_vprog_status status;
    size_t offset;
    size_t length;
    size_t mismatch_count;
    size_t first_mismatch_offset;
    uint64_t revision;
} pl_vprog_report;

/* Initializes caller-owned storage to the erased Flash value (0xFF). */
pl_vprog_status pl_vprog_init(pl_vprog_device *device, uint8_t *memory,
                              size_t capacity, size_t page_size,
                              size_t sector_size);

/* Protected regions are half-open byte ranges [offset, offset + length). */
pl_vprog_status pl_vprog_protect(pl_vprog_device *device, size_t offset,
                                 size_t length);

/* Erase operations must cover whole sectors and never touch protected bytes. */
pl_vprog_report pl_vprog_erase(pl_vprog_device *device, size_t offset,
                               size_t length);

/* Writes cannot cross a page boundary and may only change bits from 1 to 0. */
pl_vprog_report pl_vprog_write(pl_vprog_device *device, size_t offset,
                               const uint8_t *data, size_t length);

pl_vprog_status pl_vprog_read(const pl_vprog_device *device, size_t offset,
                              uint8_t *output, size_t length);

/* Verification compares device contents with expected bytes without mutation. */
pl_vprog_report pl_vprog_verify(const pl_vprog_device *device, size_t offset,
                                const uint8_t *expected, size_t length);

/* Compares two byte ranges and reports the first mismatch and total count. */
pl_vprog_report pl_vprog_diff(const uint8_t *left, const uint8_t *right,
                              size_t length);

const char *pl_vprog_status_string(pl_vprog_status status);

#endif
