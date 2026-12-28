#include "dak_ui_tri.h"

#include <stddef.h>
#include <stdint.h>

DakSurfaceStatus dak_surf_validate(const DakSurface *surface)
{
    size_t pixels;

    if (surface == NULL || surface->pixels == NULL) {
        return DAK_SURFACE_INVALID_ARGUMENT;
    }
    if (surface->width == 0u || surface->height == 0u ||
        surface->stride < surface->width) {
        return DAK_SURFACE_INVALID_GEOMETRY;
    }
    if ((size_t)surface->height > SIZE_MAX / (size_t)surface->stride) {
        return DAK_SURFACE_SIZE_OVERFLOW;
    }
    pixels = (size_t)surface->height * (size_t)surface->stride;
    if (pixels > SIZE_MAX / sizeof(uint32_t)) {
        return DAK_SURFACE_SIZE_OVERFLOW;
    }
    return DAK_SURFACE_OK;
}

DakSurfaceStatus dak_surf_clear(DakSurface *surface, uint32_t argb)
{
    DakSurfaceStatus status = dak_surf_validate(surface);
    if (status != DAK_SURFACE_OK) {
        return status;
    }

    for (uint32_t y = 0u; y < surface->height; ++y) {
        uint32_t *row = surface->pixels + ((size_t)y * (size_t)surface->stride);
        for (uint32_t x = 0u; x < surface->width; ++x) {
            row[x] = argb;
        }
    }
    return DAK_SURFACE_OK;
}

static void fill_rect_clipped(DakSurface *surface,
                              int64_t x, int64_t y,
                              uint64_t width, uint64_t height,
                              uint32_t argb)
{
    const int64_t right = x + (int64_t)width;
    const int64_t bottom = y + (int64_t)height;
    const int64_t left_clip = x < 0 ? 0 : x;
    const int64_t top_clip = y < 0 ? 0 : y;
    const int64_t right_clip = right > (int64_t)surface->width
        ? (int64_t)surface->width : right;
    const int64_t bottom_clip = bottom > (int64_t)surface->height
        ? (int64_t)surface->height : bottom;

    if (right_clip <= left_clip || bottom_clip <= top_clip) {
        return;
    }
    for (int64_t row_index = top_clip; row_index < bottom_clip; ++row_index) {
        uint32_t *row = surface->pixels +
            ((size_t)row_index * (size_t)surface->stride);
        for (int64_t column = left_clip; column < right_clip; ++column) {
            row[(size_t)column] = argb;
        }
    }
}

DakSurfaceStatus dak_surf_frame_2px(
    DakSurface *surface,
    int32_t x,
    int32_t y,
    uint32_t width,
    uint32_t height,
    uint32_t fill_argb,
    uint32_t border_argb
)
{
    DakSurfaceStatus status = dak_surf_validate(surface);
    const uint64_t border_x = width < 2u ? (uint64_t)width : 2u;
    const uint64_t border_y = height < 2u ? (uint64_t)height : 2u;

    if (status != DAK_SURFACE_OK) {
        return status;
    }
    if (width == 0u || height == 0u) {
        return DAK_SURFACE_INVALID_GEOMETRY;
    }

    fill_rect_clipped(surface, (int64_t)x, (int64_t)y,
                      (uint64_t)width, (uint64_t)height, fill_argb);
    fill_rect_clipped(surface, (int64_t)x, (int64_t)y,
                      (uint64_t)width, border_y, border_argb);
    if (height > 2u) {
        fill_rect_clipped(surface, (int64_t)x,
                          (int64_t)y + (int64_t)height - 2,
                          (uint64_t)width, 2u, border_argb);
    }
    fill_rect_clipped(surface, (int64_t)x, (int64_t)y,
                      border_x, (uint64_t)height, border_argb);
    if (width > 2u) {
        fill_rect_clipped(surface,
                          (int64_t)x + (int64_t)width - 2,
                          (int64_t)y, 2u, (uint64_t)height, border_argb);
    }
    return DAK_SURFACE_OK;
}
