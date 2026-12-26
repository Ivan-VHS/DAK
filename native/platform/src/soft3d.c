#include "duck/soft3d.h"

#include <limits.h>

typedef struct screen_vertex {
    int64_t x;
    int64_t y;
    uint16_t depth;
    uint32_t argb;
} screen_vertex;

static int surface_valid(const duck_soft3d_surface *surface)
{
    return surface != NULL && surface->pixels != NULL &&
        surface->depth != NULL && surface->width > 0u &&
        surface->height > 0u &&
        surface->width <= DUCK_SOFT3D_MAX_DIMENSION &&
        surface->height <= DUCK_SOFT3D_MAX_DIMENSION &&
        surface->stride_pixels >= surface->width &&
        surface->stride_depth >= surface->width;
}

static int vertex_valid(const duck_soft3d_vertex *vertex)
{
    return vertex != NULL && vertex->reserved == 0u &&
        vertex->x_q16 >= -DUCK_SOFT3D_Q16_ONE &&
        vertex->x_q16 <= DUCK_SOFT3D_Q16_ONE &&
        vertex->y_q16 >= -DUCK_SOFT3D_Q16_ONE &&
        vertex->y_q16 <= DUCK_SOFT3D_Q16_ONE;
}

static int64_t project_coordinate(int32_t ndc_q16, uint32_t extent)
{
    const int64_t normalized = (int64_t)ndc_q16 + DUCK_SOFT3D_Q16_ONE;
    const int64_t maximum = (int64_t)extent - 1;
    return (normalized * maximum) /
        ((int64_t)DUCK_SOFT3D_Q16_ONE * 2);
}

/* Positive for points inside an edge of a positive-area triangle. */
static int64_t edge(
    int64_t ax, int64_t ay,
    int64_t bx, int64_t by,
    int64_t px, int64_t py
)
{
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

static void swap_vertex(screen_vertex *left, screen_vertex *right)
{
    const screen_vertex temporary = *left;
    *left = *right;
    *right = temporary;
}

static uint32_t interpolate_channel(
    uint64_t wa, uint64_t wb, uint64_t wc,
    uint32_t ca, uint32_t cb, uint32_t cc,
    uint64_t area
)
{
    const uint64_t sum = wa * ca + wb * cb + wc * cc;
    return (uint32_t)(sum / area);
}

static uint32_t interpolate_argb(
    uint64_t wa, uint64_t wb, uint64_t wc,
    uint32_t a, uint32_t b, uint32_t c,
    uint64_t area
)
{
    const uint32_t alpha = interpolate_channel(
        wa, wb, wc, (a >> 24u) & 0xffu,
        (b >> 24u) & 0xffu, (c >> 24u) & 0xffu, area);
    const uint32_t red = interpolate_channel(
        wa, wb, wc, (a >> 16u) & 0xffu,
        (b >> 16u) & 0xffu, (c >> 16u) & 0xffu, area);
    const uint32_t green = interpolate_channel(
        wa, wb, wc, (a >> 8u) & 0xffu,
        (b >> 8u) & 0xffu, (c >> 8u) & 0xffu, area);
    const uint32_t blue = interpolate_channel(
        wa, wb, wc, a & 0xffu, b & 0xffu, c & 0xffu, area);

    return (alpha << 24u) | (red << 16u) | (green << 8u) | blue;
}

duck_soft3d_status duck_soft3d_clear(
    duck_soft3d_surface *surface,
    uint32_t argb,
    uint16_t depth
)
{
    uint32_t y;

    if (!surface_valid(surface)) {
        return DUCK_SOFT3D_INVALID_SURFACE;
    }
    for (y = 0u; y < surface->height; ++y) {
        uint32_t x;
        for (x = 0u; x < surface->width; ++x) {
            surface->pixels[(size_t)y * surface->stride_pixels + x] = argb;
            surface->depth[(size_t)y * surface->stride_depth + x] = depth;
        }
    }
    return DUCK_SOFT3D_OK;
}

duck_soft3d_status duck_soft3d_draw_triangle(
    duck_soft3d_surface *surface,
    const duck_soft3d_vertex *a,
    const duck_soft3d_vertex *b,
    const duck_soft3d_vertex *c
)
{
    screen_vertex v0;
    screen_vertex v1;
    screen_vertex v2;
    int64_t area;
    int64_t min_x;
    int64_t min_y;
    int64_t max_x;
    int64_t max_y;
    int64_t y;

    if (!surface_valid(surface)) {
        return DUCK_SOFT3D_INVALID_SURFACE;
    }
    if (!vertex_valid(a) || !vertex_valid(b) || !vertex_valid(c)) {
        return DUCK_SOFT3D_INVALID_VERTEX;
    }

    v0.x = project_coordinate(a->x_q16, surface->width);
    v0.y = project_coordinate(a->y_q16, surface->height);
    v0.depth = a->depth;
    v0.argb = a->argb;

    v1.x = project_coordinate(b->x_q16, surface->width);
    v1.y = project_coordinate(b->y_q16, surface->height);
    v1.depth = b->depth;
    v1.argb = b->argb;

    v2.x = project_coordinate(c->x_q16, surface->width);
    v2.y = project_coordinate(c->y_q16, surface->height);
    v2.depth = c->depth;
    v2.argb = c->argb;

    area = edge(v0.x, v0.y, v1.x, v1.y, v2.x, v2.y);
    if (area == 0) {
        return DUCK_SOFT3D_OK;
    }
    if (area < 0) {
        swap_vertex(&v1, &v2);
        area = -area;
    }

    min_x = v0.x < v1.x ? v0.x : v1.x;
    min_x = min_x < v2.x ? min_x : v2.x;
    max_x = v0.x > v1.x ? v0.x : v1.x;
    max_x = max_x > v2.x ? max_x : v2.x;
    min_y = v0.y < v1.y ? v0.y : v1.y;
    min_y = min_y < v2.y ? min_y : v2.y;
    max_y = v0.y > v1.y ? v0.y : v1.y;
    max_y = max_y > v2.y ? max_y : v2.y;

    if (max_x < 0 || max_y < 0 || min_x >= surface->width ||
        min_y >= surface->height) {
        return DUCK_SOFT3D_OK;
    }
    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= surface->width) max_x = (int64_t)surface->width - 1;
    if (max_y >= surface->height) max_y = (int64_t)surface->height - 1;

    for (y = min_y; y <= max_y; ++y) {
        int64_t x;
        for (x = min_x; x <= max_x; ++x) {
            const uint64_t w0 = (uint64_t)edge(
                v1.x, v1.y, v2.x, v2.y, x, y);
            const uint64_t w1 = (uint64_t)edge(
                v2.x, v2.y, v0.x, v0.y, x, y);
            const uint64_t w2 = (uint64_t)edge(
                v0.x, v0.y, v1.x, v1.y, x, y);
            const size_t pixel_index = (size_t)y * surface->stride_pixels +
                (size_t)x;
            const size_t depth_index = (size_t)y * surface->stride_depth +
                (size_t)x;

            if (w0 + w1 + w2 != (uint64_t)area) {
                /* This equality also rejects pixels outside the triangle. */
                if (edge(v1.x, v1.y, v2.x, v2.y, x, y) < 0 ||
                    edge(v2.x, v2.y, v0.x, v0.y, x, y) < 0 ||
                    edge(v0.x, v0.y, v1.x, v1.y, x, y) < 0) {
                    continue;
                }
            }

            if (edge(v1.x, v1.y, v2.x, v2.y, x, y) < 0 ||
                edge(v2.x, v2.y, v0.x, v0.y, x, y) < 0 ||
                edge(v0.x, v0.y, v1.x, v1.y, x, y) < 0) {
                continue;
            }

            {
                const uint64_t weighted_depth =
                    w0 * v0.depth + w1 * v1.depth + w2 * v2.depth;
                const uint16_t depth = (uint16_t)(weighted_depth / (uint64_t)area);
                if (depth < surface->depth[depth_index]) {
                    surface->depth[depth_index] = depth;
                    surface->pixels[pixel_index] = interpolate_argb(
                        w0, w1, w2, v0.argb, v1.argb, v2.argb,
                        (uint64_t)area);
                }
            }
        }
    }
    return DUCK_SOFT3D_OK;
}

const char *duck_soft3d_status_name(duck_soft3d_status status)
{
    switch (status) {
        case DUCK_SOFT3D_OK: return "ok";
        case DUCK_SOFT3D_INVALID_ARGUMENT: return "invalid-argument";
        case DUCK_SOFT3D_INVALID_SURFACE: return "invalid-surface";
        case DUCK_SOFT3D_INVALID_VERTEX: return "invalid-vertex";
        default: return "unknown-status";
    }
}
