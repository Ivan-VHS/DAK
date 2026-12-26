#ifndef DUCK_FONT_ENGINE_H
#define DUCK_FONT_ENGINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_FONT_FALLBACK_CODEPOINT UINT32_C(0xfffd)

typedef struct duck_font_glyph {
    uint32_t codepoint;
    uint16_t atlas_x;
    uint16_t atlas_y;
    uint16_t width;
    uint16_t height;
    int16_t bearing_x;
    int16_t bearing_y;
    uint16_t advance_x;
} duck_font_glyph;

typedef struct duck_font_face {
    const uint8_t *atlas_alpha;
    uint32_t atlas_width;
    uint32_t atlas_height;
    const duck_font_glyph *glyphs;
    size_t glyph_count;
    uint16_t line_height;
    uint16_t ascent;
} duck_font_face;

typedef struct duck_font_surface {
    uint32_t *pixels;
    uint32_t width;
    uint32_t height;
    size_t stride_pixels;
} duck_font_surface;

typedef enum duck_font_status {
    DUCK_FONT_OK = 0,
    DUCK_FONT_INVALID_ARGUMENT = -1,
    DUCK_FONT_INVALID_FACE = -2,
    DUCK_FONT_INVALID_UTF8 = -3,
    DUCK_FONT_OVERFLOW = -4
} duck_font_status;

/* Glyphs must be sorted by ascending Unicode scalar value. Atlas is alpha8. */
duck_font_status duck_font_face_validate(const duck_font_face *face);
duck_font_status duck_font_measure_utf8(
    const duck_font_face *face,
    const char *text,
    size_t text_bytes,
    size_t *out_width,
    size_t *out_height
);

/* Draw at x/top_y; the face owns no memory and uses caller-supplied pixels. */
duck_font_status duck_font_draw_utf8(
    const duck_font_face *face,
    duck_font_surface *surface,
    int32_t x,
    int32_t top_y,
    const char *text,
    size_t text_bytes,
    uint32_t argb
);

const char *duck_font_status_name(duck_font_status status);

#ifdef __cplusplus
}
#endif

#endif
