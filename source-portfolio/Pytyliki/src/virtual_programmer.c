#include "virtual_programmer.h"

#include <string.h>

static pl_vprog_report make_report(const pl_vprog_device *device,
                                   pl_vprog_status status,
                                   size_t offset, size_t length) {
    pl_vprog_report report;
    report.status = status;
    report.offset = offset;
    report.length = length;
    report.mismatch_count = 0u;
    report.first_mismatch_offset = SIZE_MAX;
    report.revision = device ? device->revision : 0u;
    return report;
}

static int range_is_valid(size_t capacity, size_t offset, size_t length) {
    return length != 0u && offset <= capacity && length <= capacity - offset;
}

static int intersects(size_t left_offset, size_t left_length,
                      size_t right_offset, size_t right_length) {
    return left_offset < right_offset + right_length &&
           right_offset < left_offset + left_length;
}

static int touches_protected(const pl_vprog_device *device,
                             size_t offset, size_t length) {
    size_t i;
    for (i = 0u; i < device->protected_count; ++i) {
        const pl_vprog_region *region = &device->protected_regions[i];
        if (intersects(offset, length, region->offset, region->length)) return 1;
    }
    return 0;
}

pl_vprog_status pl_vprog_init(pl_vprog_device *device, uint8_t *memory,
                              size_t capacity, size_t page_size,
                              size_t sector_size) {
    if (!device || !memory || capacity == 0u || page_size == 0u || sector_size == 0u)
        return PL_VPROG_INVALID_ARGUMENT;
    if (sector_size % page_size != 0u || capacity % sector_size != 0u)
        return PL_VPROG_INVALID_GEOMETRY;

    memset(device, 0, sizeof(*device));
    memset(memory, 0xFF, capacity);
    device->memory = memory;
    device->capacity = capacity;
    device->page_size = page_size;
    device->sector_size = sector_size;
    return PL_VPROG_OK;
}

pl_vprog_status pl_vprog_protect(pl_vprog_device *device, size_t offset,
                                 size_t length) {
    size_t i;
    if (!device || !device->memory) return PL_VPROG_INVALID_ARGUMENT;
    if (!range_is_valid(device->capacity, offset, length)) return PL_VPROG_OUT_OF_RANGE;
    if (device->protected_count >= PL_VPROG_MAX_PROTECTED_REGIONS) return PL_VPROG_CAPACITY;

    for (i = 0u; i < device->protected_count; ++i) {
        const pl_vprog_region *region = &device->protected_regions[i];
        if (intersects(offset, length, region->offset, region->length))
            return PL_VPROG_INVALID_ARGUMENT;
    }

    device->protected_regions[device->protected_count].offset = offset;
    device->protected_regions[device->protected_count].length = length;
    ++device->protected_count;
    ++device->revision;
    return PL_VPROG_OK;
}

pl_vprog_report pl_vprog_erase(pl_vprog_device *device, size_t offset,
                               size_t length) {
    size_t i;
    int changed = 0;
    if (!device || !device->memory)
        return make_report(device, PL_VPROG_INVALID_ARGUMENT, offset, length);
    if (!range_is_valid(device->capacity, offset, length))
        return make_report(device, PL_VPROG_OUT_OF_RANGE, offset, length);
    if (offset % device->sector_size != 0u || length % device->sector_size != 0u)
        return make_report(device, PL_VPROG_MISALIGNED, offset, length);
    if (touches_protected(device, offset, length))
        return make_report(device, PL_VPROG_PROTECTED, offset, length);

    for (i = offset; i < offset + length; ++i) {
        if (device->memory[i] != 0xFFu) {
            changed = 1;
            break;
        }
    }
    memset(device->memory + offset, 0xFF, length);
    if (changed) ++device->revision;
    return make_report(device, PL_VPROG_OK, offset, length);
}

pl_vprog_report pl_vprog_write(pl_vprog_device *device, size_t offset,
                               const uint8_t *data, size_t length) {
    size_t i;
    int changed = 0;
    if (!device || !device->memory || !data)
        return make_report(device, PL_VPROG_INVALID_ARGUMENT, offset, length);
    if (!range_is_valid(device->capacity, offset, length))
        return make_report(device, PL_VPROG_OUT_OF_RANGE, offset, length);
    if (length > device->page_size - (offset % device->page_size))
        return make_report(device, PL_VPROG_PAGE_BOUNDARY, offset, length);
    if (touches_protected(device, offset, length))
        return make_report(device, PL_VPROG_PROTECTED, offset, length);

    /* Validate the whole page operation before changing a single byte. */
    for (i = 0u; i < length; ++i) {
        const uint8_t current = device->memory[offset + i];
        if ((uint8_t)(current & data[i]) != data[i])
            return make_report(device, PL_VPROG_NEEDS_ERASE, offset + i, 1u);
        if (current != data[i]) changed = 1;
    }

    memmove(device->memory + offset, data, length);
    if (changed) ++device->revision;
    return make_report(device, PL_VPROG_OK, offset, length);
}

pl_vprog_status pl_vprog_read(const pl_vprog_device *device, size_t offset,
                              uint8_t *output, size_t length) {
    if (!device || !device->memory || !output) return PL_VPROG_INVALID_ARGUMENT;
    if (!range_is_valid(device->capacity, offset, length)) return PL_VPROG_OUT_OF_RANGE;
    memcpy(output, device->memory + offset, length);
    return PL_VPROG_OK;
}

pl_vprog_report pl_vprog_verify(const pl_vprog_device *device, size_t offset,
                                const uint8_t *expected, size_t length) {
    pl_vprog_report report;
    size_t i;
    if (!device || !device->memory || !expected)
        return make_report(device, PL_VPROG_INVALID_ARGUMENT, offset, length);
    if (!range_is_valid(device->capacity, offset, length))
        return make_report(device, PL_VPROG_OUT_OF_RANGE, offset, length);

    report = make_report(device, PL_VPROG_OK, offset, length);
    for (i = 0u; i < length; ++i) {
        if (device->memory[offset + i] != expected[i]) {
            if (report.mismatch_count == 0u) report.first_mismatch_offset = offset + i;
            ++report.mismatch_count;
        }
    }
    if (report.mismatch_count != 0u) report.status = PL_VPROG_VERIFY_MISMATCH;
    return report;
}

pl_vprog_report pl_vprog_diff(const uint8_t *left, const uint8_t *right,
                              size_t length) {
    pl_vprog_report report;
    size_t i;
    report.status = (!left || !right || length == 0u)
        ? PL_VPROG_INVALID_ARGUMENT : PL_VPROG_OK;
    report.offset = 0u;
    report.length = length;
    report.mismatch_count = 0u;
    report.first_mismatch_offset = SIZE_MAX;
    report.revision = 0u;
    if (report.status != PL_VPROG_OK) return report;

    for (i = 0u; i < length; ++i) {
        if (left[i] != right[i]) {
            if (report.mismatch_count == 0u) report.first_mismatch_offset = i;
            ++report.mismatch_count;
        }
    }
    if (report.mismatch_count != 0u) report.status = PL_VPROG_VERIFY_MISMATCH;
    return report;
}

const char *pl_vprog_status_string(pl_vprog_status status) {
    switch (status) {
    case PL_VPROG_OK: return "ok";
    case PL_VPROG_INVALID_ARGUMENT: return "invalid argument";
    case PL_VPROG_OUT_OF_RANGE: return "range is outside virtual flash";
    case PL_VPROG_INVALID_GEOMETRY: return "invalid flash geometry";
    case PL_VPROG_MISALIGNED: return "erase range is not sector-aligned";
    case PL_VPROG_PAGE_BOUNDARY: return "write crosses a page boundary";
    case PL_VPROG_PROTECTED: return "range intersects a protected region";
    case PL_VPROG_NEEDS_ERASE: return "flash bits must be erased before returning to one";
    case PL_VPROG_CAPACITY: return "protected-region table is full";
    case PL_VPROG_VERIFY_MISMATCH: return "read-back verification mismatch";
    }
    return "unknown virtual programmer status";
}
