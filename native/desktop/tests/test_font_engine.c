#include "dak/desktop/font_engine.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static const uint8_t glyph_pixels[] = {255u};
static const dak_font_glyph_v1 valid_glyphs[] = {
    {0x20u, 0u, 0u, 0u, 0, 0, 2u, 0u, NULL, 0u},
    {0x3fu, 1u, 1u, 1u, 0, 1, 1u, 0u, glyph_pixels, sizeof(glyph_pixels)},
    {0x41u, 1u, 1u, 1u, 0, 1, 1u, 0u, glyph_pixels, sizeof(glyph_pixels)},
    {0xe9u, 1u, 1u, 1u, 0, 1, 1u, 0u, glyph_pixels, sizeof(glyph_pixels)}
};

static dak_font_face_v1 make_face(void)
{
    dak_font_face_v1 face;
    memset(&face, 0, sizeof(face));
    face.struct_size = (uint32_t)sizeof(face);
    face.version = DAK_FONT_ENGINE_ABI;
    face.glyphs = valid_glyphs;
    face.glyph_count = (uint32_t)(sizeof(valid_glyphs) / sizeof(valid_glyphs[0]));
    face.line_height = 4u;
    face.ascent = 3;
    face.replacement_codepoint = 0x3fu;
    return face;
}

static int test_face_validation_and_utf8_layout(void)
{
    dak_font_face_v1 face = make_face();
    uint32_t pixels[16u * 12u];
    dak_desktop_framebuffer framebuffer = {pixels, 16u, 12u, 16u};
    dak_font_draw_result_v1 result;
    const uint8_t text[] = {'A', 0xc3u, 0xa9u, 'Z'};

    memset(pixels, 0, sizeof(pixels));
    CHECK(dak_font_face_validate(&face) == DAK_FONT_OK);
    CHECK(dak_font_draw_utf8(&face, &framebuffer, text, sizeof(text),
          1, 3, 2u, UINT32_C(0xffffffff), &result) == DAK_FONT_OK);
    CHECK(result.glyphs_drawn == 3u);
    CHECK(result.missing_glyphs == 1u);
    CHECK(result.final_x == 2);
    CHECK(result.final_y == 7);
    CHECK(result.dirty_bounds.x == 1 && result.dirty_bounds.y == 2);
    CHECK(result.dirty_bounds.width == 2 && result.dirty_bounds.height == 5);
    CHECK(pixels[2u * 16u + 1u] == UINT32_C(0xffffffff));
    CHECK(pixels[2u * 16u + 2u] == UINT32_C(0xffffffff));
    CHECK(pixels[6u * 16u + 1u] == UINT32_C(0xffffffff));

    {
        dak_font_glyph_v1 unsorted[4];
        dak_font_face_v1 invalid = face;
        memcpy(unsorted, valid_glyphs, sizeof(unsorted));
        unsorted[2] = valid_glyphs[3];
        unsorted[3] = valid_glyphs[2];
        invalid.glyphs = unsorted;
        CHECK(dak_font_face_validate(&invalid) == DAK_FONT_INVALID_FACE);
    }
    {
        dak_font_glyph_v1 invalid_glyphs[4];
        dak_font_face_v1 invalid = face;
        memcpy(invalid_glyphs, valid_glyphs, sizeof(invalid_glyphs));
        invalid_glyphs[2].coverage_bytes = 0u;
        invalid.glyphs = invalid_glyphs;
        CHECK(dak_font_face_validate(&invalid) == DAK_FONT_INVALID_FACE);
    }
    return 1;
}

static int test_invalid_utf8_is_rejected_before_drawing(void)
{
    dak_font_face_v1 face = make_face();
    uint32_t pixels[8u * 8u];
    dak_desktop_framebuffer framebuffer = {pixels, 8u, 8u, 8u};
    dak_font_draw_result_v1 result;
    const uint8_t invalid_text[] = {'A', 0xc0u, 0xafu};

    memset(pixels, 0, sizeof(pixels));
    CHECK(dak_font_draw_utf8(&face, &framebuffer, invalid_text,
          sizeof(invalid_text), 0, 2, 0u,
          UINT32_C(0xffffffff), &result) == DAK_FONT_INVALID_UTF8);
    for (size_t i = 0u; i < sizeof(pixels) / sizeof(pixels[0]); ++i) {
        CHECK(pixels[i] == 0u);
    }

    {
        const uint8_t truncated[] = {0xe2u, 0x82u};
        CHECK(dak_font_draw_utf8(&face, &framebuffer, truncated,
              sizeof(truncated), 0, 2, 0u,
              UINT32_C(0xffffffff), &result) == DAK_FONT_INVALID_UTF8);
    }
    return 1;
}

static int test_newline_tab_and_text_limits(void)
{
    dak_font_face_v1 face = make_face();
    uint32_t pixels[16u * 12u];
    dak_desktop_framebuffer framebuffer = {pixels, 16u, 12u, 16u};
    dak_font_draw_result_v1 result;
    const uint8_t text[] = {'A', '\n', 'A', '\t', 'A'};

    memset(pixels, 0, sizeof(pixels));
    CHECK(dak_font_draw_utf8(&face, &framebuffer, text, sizeof(text),
          0, 3, 0u, UINT32_C(0xffffffff), &result) == DAK_FONT_OK);
    CHECK(result.glyphs_drawn == 3u);
    CHECK(result.final_y == 7);
    CHECK(result.final_x == 10);
    CHECK(dak_font_draw_utf8(&face, &framebuffer, text,
          DAK_FONT_MAX_TEXT_BYTES + 1u, 0, 0, 0u,
          UINT32_C(0xffffffff), &result) == DAK_FONT_TEXT_TOO_LONG);
    return 1;
}

int main(void)
{
    if (!test_face_validation_and_utf8_layout() ||
        !test_invalid_utf8_is_rejected_before_drawing() ||
        !test_newline_tab_and_text_limits()) {
        return 1;
    }
    (void)puts("Duck bitmap font engine tests passed");
    return 0;
}
