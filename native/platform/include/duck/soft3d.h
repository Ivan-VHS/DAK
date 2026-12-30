#ifndef DUCK_SOFT3D_H
#define DUCK_SOFT3D_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_SOFT3D_Q16_ONE 65536
#define DUCK_SOFT3D_MAX_DIMENSION 65535u

typedef struct duck_soft3d_vertex {
    int32_t x_q16;
    int32_t y_q16;
    uint16_t depth;
    uint16_t reserved;
    uint32_t argb;
} duck_soft3d_vertex;

typedef struct duck_soft3d_surface {
    uint32_t *pixels;
    uint16_t *depth;
    uint32_t width;
    uint32_t height;
    size_t stride_pixels;
    size_t stride_depth;
} duck_soft3d_surface;

typedef enum duck_soft3d_status {
    DUCK_SOFT3D_OK = 0,
    DUCK_SOFT3D_INVALID_ARGUMENT = -1,
    DUCK_SOFT3D_INVALID_SURFACE = -2,
    DUCK_SOFT3D_INVALID_VERTEX = -3
} duck_soft3d_status;

/*
 * Vertices are post-projection normalized device coordinates in Q16.16:
 * x/y in [-1, +1], depth in [0, 65535] (smaller is nearer).
 * The caller owns pixel/depth buffers; this rasterizer performs no allocation.
 */
duck_soft3d_status duck_soft3d_clear(
    duck_soft3d_surface *surface,
    uint32_t argb,
    uint16_t depth
);
duck_soft3d_status duck_soft3d_draw_triangle(
    duck_soft3d_surface *surface,
    const duck_soft3d_vertex *a,
    const duck_soft3d_vertex *b,
    const duck_soft3d_vertex *c
);

const char *duck_soft3d_status_name(duck_soft3d_status status);

#ifdef __cplusplus
}
#endif

#endif
