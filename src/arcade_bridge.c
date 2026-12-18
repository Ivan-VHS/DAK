#include "dak/game/arcade_bridge.h"

#include <string.h>

static DakArcadeStatus validate_frame(
    uint32_t struct_size,
    uint16_t abi_major,
    uint32_t pixel_format,
    uint32_t width,
    uint32_t height,
    uint32_t stride_bytes,
    uint32_t capacity_bytes,
    const void *pixels
) {
    size_t minimum_row_bytes;
    size_t required_bytes;

    if (struct_size < (uint32_t)sizeof(DakArcadeFrameView) || pixels == NULL) {
        return DAK_ARCADE_INVALID_ARGUMENT;
    }
    if (abi_major != DAK_ARCADE_FRAME_ABI_MAJOR) {
        return DAK_ARCADE_ABI_MISMATCH;
    }
    if (pixel_format != DAK_ARCADE_PIXEL_ARGB8888) {
        return DAK_ARCADE_UNSUPPORTED_FORMAT;
    }
    if (width == 0U || height == 0U || width > DAK_ARCADE_MAX_WIDTH ||
        height > DAK_ARCADE_MAX_HEIGHT) {
        return DAK_ARCADE_DIMENSION_LIMIT;
    }

    minimum_row_bytes = (size_t)width * sizeof(uint32_t);
    if ((size_t)stride_bytes < minimum_row_bytes ||
        (stride_bytes % (uint32_t)sizeof(uint32_t)) != 0U) {
        return DAK_ARCADE_INVALID_ARGUMENT;
    }
    if ((size_t)stride_bytes > SIZE_MAX / (size_t)height) {
        return DAK_ARCADE_DIMENSION_LIMIT;
    }
    required_bytes = (size_t)stride_bytes * (size_t)height;
    if (required_bytes > (size_t)capacity_bytes ||
        required_bytes > (size_t)DAK_ARCADE_MAX_FRAME_BYTES) {
        return DAK_ARCADE_BUFFER_TOO_SMALL;
    }
    return DAK_ARCADE_OK;
}

const char *dak_arcade_status_name(DakArcadeStatus status) {
    switch (status) {
        case DAK_ARCADE_OK: return "ok";
        case DAK_ARCADE_INVALID_ARGUMENT: return "invalid frame argument";
        case DAK_ARCADE_ABI_MISMATCH: return "frame ABI mismatch";
        case DAK_ARCADE_UNSUPPORTED_FORMAT: return "unsupported pixel format";
        case DAK_ARCADE_BUFFER_TOO_SMALL: return "frame buffer is too small";
        case DAK_ARCADE_DIMENSION_LIMIT: return "frame dimensions exceed limits";
        default: return "unknown arcade status";
    }
}

DakArcadeStatus dak_arcade_frame_copy(
    const DakArcadeFrameView *source,
    DakArcadeFrameBuffer *destination
) {
    DakArcadeStatus status;
    size_t row_bytes;
    uint32_t row;

    if (source == NULL || destination == NULL) {
        return DAK_ARCADE_INVALID_ARGUMENT;
    }
    status = validate_frame(
        source->struct_size, source->abi_major, source->pixel_format,
        source->width, source->height, source->stride_bytes,
        source->capacity_bytes, source->pixels
    );
    if (status != DAK_ARCADE_OK) {
        return status;
    }
    status = validate_frame(
        destination->struct_size, destination->abi_major, destination->pixel_format,
        destination->width, destination->height, destination->stride_bytes,
        destination->capacity_bytes, destination->pixels
    );
    if (status != DAK_ARCADE_OK) {
        return status;
    }
    if (source->width != destination->width || source->height != destination->height) {
        return DAK_ARCADE_INVALID_ARGUMENT;
    }

    row_bytes = (size_t)source->width * sizeof(uint32_t);
    for (row = 0U; row < source->height; ++row) {
        const unsigned char *source_row = (const unsigned char *)source->pixels +
            (size_t)row * (size_t)source->stride_bytes;
        unsigned char *destination_row = (unsigned char *)destination->pixels +
            (size_t)row * (size_t)destination->stride_bytes;
        memmove(destination_row, source_row, row_bytes);
    }
    return DAK_ARCADE_OK;
}

DakArcadeStatus dak_arcade_frame_digest(
    const DakArcadeFrameView *frame,
    uint64_t *digest_out
) {
    DakArcadeStatus status;
    const uint32_t *row_pixels;
    uint32_t x;
    uint32_t y;
    uint64_t hash = UINT64_C(14695981039346656037);

    if (frame == NULL || digest_out == NULL) {
        return DAK_ARCADE_INVALID_ARGUMENT;
    }
    status = validate_frame(
        frame->struct_size, frame->abi_major, frame->pixel_format,
        frame->width, frame->height, frame->stride_bytes,
        frame->capacity_bytes, frame->pixels
    );
    if (status != DAK_ARCADE_OK) {
        return status;
    }

    for (y = 0U; y < frame->height; ++y) {
        row_pixels = (const uint32_t *)((const unsigned char *)frame->pixels +
            (size_t)y * (size_t)frame->stride_bytes);
        for (x = 0U; x < frame->width; ++x) {
            uint32_t pixel = row_pixels[x];
            hash = (hash ^ (uint64_t)((pixel >> 24U) & UINT32_C(0xFF))) * UINT64_C(1099511628211);
            hash = (hash ^ (uint64_t)((pixel >> 16U) & UINT32_C(0xFF))) * UINT64_C(1099511628211);
            hash = (hash ^ (uint64_t)((pixel >> 8U) & UINT32_C(0xFF))) * UINT64_C(1099511628211);
            hash = (hash ^ (uint64_t)(pixel & UINT32_C(0xFF))) * UINT64_C(1099511628211);
        }
    }

    *digest_out = hash;
    return DAK_ARCADE_OK;
}
