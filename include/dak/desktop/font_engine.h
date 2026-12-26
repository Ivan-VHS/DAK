#ifndef DAK_DESKTOP_FONT_ENGINE_H
#define DAK_DESKTOP_FONT_ENGINE_H

#include <stddef.h>
#include <stdint.h>

#include "dak/desktop/desktop_core.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_FONT_ENGINE_ABI 1u
#define DAK_FONT_MAX_GLYPHS 4096u
#define DAK_FONT_MAX_GLYPH_EDGE 128u
#define DAK_FONT_MAX_TEXT_BYTES 4096u

typedef enum dak_font_status {
    DAK_FONT_OK = 0,
    DAK_FONT_INVALID_ARGUMENT = 1,
    DAK_FONT_INVALID_FACE = 2,
    DAK_FONT_INVALID_UTF8 = 3,
    DAK_FONT_GLYPH_NOT_FOUND = 4,
    DAK_FONT_TEXT_TOO_LONG = 5,
    DAK_FONT_OVERFLOW = 6,
    DAK_FONT_RENDER_ERROR = 7
} dak_font_status;

typedef struct dak_font_glyph_v1 {
    uint32_t codepoint;
    uint16_t width;
    uint16_t height;
    uint16_t stride;
    int16_t bearing_x;
    int16_t bearing_y;
    uint16_t advance_x;
    uint16_t reserved;
    const uint8_t *coverage;
    size_t coverage_bytes;
} dak_font_glyph_v1;

typedef struct dak_font_face_v1 {
    uint32_t struct_size;
    uint32_t version;
    const dak_font_glyph_v1 *glyphs;
    uint32_t glyph_count;
    uint32_t line_height;
    int32_t ascent;
    uint32_t replacement_codepoint;
} dak_font_face_v1;

typedef struct dak_font_draw_result_v1 {
    uint32_t glyphs_drawn;
    uint32_t missing_glyphs;
    int32_t final_x;
    int32_t final_y;
    dak_desktop_rect dirty_bounds;
} dak_font_draw_result_v1;

/* The face and every glyph coverage buffer remain caller-owned and immutable. */
dak_font_status dak_font_face_validate(const dak_font_face_v1 *face);

dak_font_status dak_font_draw_utf8(
    const dak_font_face_v1 *face,
    dak_desktop_framebuffer *framebuffer,
    const uint8_t *utf8,
    size_t utf8_bytes,
    int32_t origin_x,
    int32_t origin_y,
    uint32_t max_line_width,
    uint32_t text_color,
    dak_font_draw_result_v1 *out_result
);

const char *dak_font_status_name(dak_font_status status);

#ifdef __cplusplus
}
#endif

#endif
