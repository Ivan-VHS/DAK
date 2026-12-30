#include "duck/font_engine.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static const uint8_t ATLAS[] = {
    255u, 0u,   0u,   255u,
    255u, 255u, 255u, 255u
};

static const duck_font_glyph GLYPHS[] = {
    { UINT32_C(0x003f), 2u, 0u, 2u, 2u, 0, 2, 3u },
    { UINT32_C(0x0041), 0u, 0u, 2u, 2u, 0, 2, 3u },
    { UINT32_C(0x0042), 0u, 0u, 0u, 0u, 0, 0, 3u },
    { DUCK_FONT_FALLBACK_CODEPOINT, 2u, 0u, 2u, 2u, 0, 2, 3u }
};

static duck_font_face make_face(void)
{
    duck_font_face face;
    face.atlas_alpha = ATLAS;
    face.atlas_width = 4u;
    face.atlas_height = 2u;
    face.glyphs = GLYPHS;
    face.glyph_count = sizeof(GLYPHS) / sizeof(GLYPHS[0]);
    face.line_height = 3u;
    face.ascent = 2u;
    return face;
}

static int test_measure(void)
{
    const duck_font_face face = make_face();
    size_t width = 0u;
    size_t height = 0u;

    CHECK(duck_font_measure_utf8(&face, "AB\nA", 4u, &width, &height) == DUCK_FONT_OK);
    CHECK(width == 6u);
    CHECK(height == 6u);
    CHECK(duck_font_measure_utf8(&face, "\xc0\xaf", 2u, &width, &height) ==
          DUCK_FONT_INVALID_UTF8);
    return 0;
}

static int test_draw_and_clipping(void)
{
    const duck_font_face face = make_face();
    uint32_t pixels[12];
    duck_font_surface surface;
    size_t index;

    for (index = 0u; index < 12u; ++index) {
        pixels[index] = UINT32_C(0xff000000);
    }
    surface.pixels = pixels;
    surface.width = 4u;
    surface.height = 3u;
    surface.stride_pixels = 4u;

    CHECK(duck_font_draw_utf8(&face, &surface, -1, 0, "A", 1u,
                              UINT32_C(0xffffffff)) == DUCK_FONT_OK);
    CHECK(pixels[0] != UINT32_C(0xff000000));
    CHECK(pixels[1] == UINT32_C(0xff000000));
    CHECK(duck_font_draw_utf8(&face, &surface, 1, 0, "A", 1u,
                              UINT32_C(0x00ffffff)) == DUCK_FONT_OK);
    CHECK(pixels[1] == UINT32_C(0xff000000));
    return 0;
}

static int test_face_validation(void)
{
    duck_font_face face = make_face();
    duck_font_glyph unsorted[] = {
        { 66u, 0u, 0u, 1u, 1u, 0, 1, 1u },
        { 65u, 0u, 0u, 1u, 1u, 0, 1, 1u }
    };

    CHECK(duck_font_face_validate(&face) == DUCK_FONT_OK);
    face.glyphs = unsorted;
    face.glyph_count = 2u;
    CHECK(duck_font_face_validate(&face) == DUCK_FONT_INVALID_FACE);
    return 0;
}

int main(void)
{
    CHECK(test_measure() == 0);
    CHECK(test_draw_and_clipping() == 0);
    CHECK(test_face_validation() == 0);
    (void)puts("Duck font engine contracts: PASS");
    return 0;
}
