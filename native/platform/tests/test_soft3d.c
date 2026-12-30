#include "duck/soft3d.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static duck_soft3d_vertex vertex(int32_t x, int32_t y, uint16_t depth, uint32_t color)
{
    duck_soft3d_vertex value;
    value.x_q16 = x;
    value.y_q16 = y;
    value.depth = depth;
    value.reserved = 0u;
    value.argb = color;
    return value;
}

static int test_triangle_and_depth(void)
{
    uint32_t pixels[64];
    uint16_t depths[64];
    duck_soft3d_surface surface;
    duck_soft3d_vertex a = vertex(-65536, -65536, 100u, UINT32_C(0xffff0000));
    duck_soft3d_vertex b = vertex(65536, -65536, 100u, UINT32_C(0xff00ff00));
    duck_soft3d_vertex c = vertex(0, 65536, 100u, UINT32_C(0xff0000ff));
    duck_soft3d_vertex farther_a = vertex(-65536, -65536, 200u, UINT32_C(0xffffffff));
    duck_soft3d_vertex farther_b = vertex(65536, -65536, 200u, UINT32_C(0xffffffff));
    duck_soft3d_vertex farther_c = vertex(0, 65536, 200u, UINT32_C(0xffffffff));
    size_t index;

    surface.pixels = pixels;
    surface.depth = depths;
    surface.width = 8u;
    surface.height = 8u;
    surface.stride_pixels = 8u;
    surface.stride_depth = 8u;

    CHECK(duck_soft3d_clear(&surface, UINT32_C(0xff000000), UINT16_MAX) ==
          DUCK_SOFT3D_OK);
    CHECK(duck_soft3d_draw_triangle(&surface, &a, &b, &c) == DUCK_SOFT3D_OK);
    CHECK(pixels[3u * 8u + 3u] != UINT32_C(0xff000000));
    CHECK(depths[3u * 8u + 3u] == 100u);

    CHECK(duck_soft3d_draw_triangle(
        &surface, &farther_a, &farther_b, &farther_c) == DUCK_SOFT3D_OK);
    CHECK(depths[3u * 8u + 3u] == 100u);
    for (index = 0u; index < 64u; ++index) {
        CHECK(depths[index] == UINT16_MAX || depths[index] == 100u);
    }
    return 0;
}

static int test_invalid_inputs(void)
{
    uint32_t pixels[4] = {0u, 0u, 0u, 0u};
    uint16_t depths[4] = {0u, 0u, 0u, 0u};
    duck_soft3d_surface surface = {pixels, depths, 2u, 2u, 2u, 2u};
    duck_soft3d_vertex a = vertex(0, 0, 0u, 0u);
    duck_soft3d_vertex b = vertex(65537, 0, 0u, 0u);
    duck_soft3d_vertex c = vertex(0, 65536, 0u, 0u);

    CHECK(duck_soft3d_draw_triangle(&surface, &a, &b, &c) ==
          DUCK_SOFT3D_INVALID_VERTEX);
    surface.stride_pixels = 1u;
    CHECK(duck_soft3d_draw_triangle(&surface, &a, &a, &c) ==
          DUCK_SOFT3D_INVALID_SURFACE);
    return 0;
}

int main(void)
{
    CHECK(test_triangle_and_depth() == 0);
    CHECK(test_invalid_inputs() == 0);
    (void)puts("Duck software 3D renderer contracts: PASS");
    return 0;
}
