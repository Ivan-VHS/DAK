#include "dak/desktop/font_engine.h"

#include <stdbool.h>
#include <limits.h>
#include <string.h>

static bool codepoint_valid(uint32_t codepoint)
{
    return codepoint <= UINT32_C(0x10ffff) &&
        !(codepoint >= UINT32_C(0xd800) && codepoint <= UINT32_C(0xdfff));
}

static const dak_font_glyph_v1 *find_glyph(
    const dak_font_face_v1 *face,
    uint32_t codepoint
)
{
    uint32_t low = 0u;
    uint32_t high = face->glyph_count;
    while (low < high) {
        const uint32_t middle = low + (high - low) / 2u;
        const uint32_t candidate = face->glyphs[middle].codepoint;
        if (candidate == codepoint) return &face->glyphs[middle];
        if (candidate < codepoint) low = middle + 1u;
        else high = middle;
    }
    return NULL;
}

static dak_font_status decode_utf8(
    const uint8_t *bytes,
    size_t length,
    size_t *offset,
    uint32_t *out_codepoint
)
{
    const uint8_t first = bytes[*offset];
    uint32_t codepoint;
    size_t continuation_count;
    uint32_t minimum;

    if (first <= 0x7fu) {
        codepoint = first;
        continuation_count = 0u;
        minimum = 0u;
    } else if (first >= 0xc2u && first <= 0xdfu) {
        codepoint = (uint32_t)(first & 0x1fu);
        continuation_count = 1u;
        minimum = 0x80u;
    } else if (first >= 0xe0u && first <= 0xefu) {
        codepoint = (uint32_t)(first & 0x0fu);
        continuation_count = 2u;
        minimum = 0x800u;
    } else if (first >= 0xf0u && first <= 0xf4u) {
        codepoint = (uint32_t)(first & 0x07u);
        continuation_count = 3u;
        minimum = 0x10000u;
    } else {
        return DAK_FONT_INVALID_UTF8;
    }

    if (continuation_count > length - *offset - 1u) {
        return DAK_FONT_INVALID_UTF8;
    }
    for (size_t i = 0u; i < continuation_count; ++i) {
        const uint8_t next = bytes[*offset + 1u + i];
        if ((next & 0xc0u) != 0x80u) return DAK_FONT_INVALID_UTF8;
        codepoint = (codepoint << 6u) | (uint32_t)(next & 0x3fu);
    }
    if (codepoint < minimum || !codepoint_valid(codepoint)) {
        return DAK_FONT_INVALID_UTF8;
    }
    *offset += continuation_count + 1u;
    *out_codepoint = codepoint;
    return DAK_FONT_OK;
}

dak_font_status dak_font_face_validate(const dak_font_face_v1 *face)
{
    if (face == NULL || face->struct_size != (uint32_t)sizeof(*face) ||
        face->version != DAK_FONT_ENGINE_ABI || face->glyphs == NULL ||
        face->glyph_count == 0u || face->glyph_count > DAK_FONT_MAX_GLYPHS ||
        face->line_height == 0u || !codepoint_valid(face->replacement_codepoint)) {
        return DAK_FONT_INVALID_ARGUMENT;
    }

    for (uint32_t i = 0u; i < face->glyph_count; ++i) {
        const dak_font_glyph_v1 *glyph = &face->glyphs[i];
        if (!codepoint_valid(glyph->codepoint) || glyph->reserved != 0u ||
            glyph->width > DAK_FONT_MAX_GLYPH_EDGE ||
            glyph->height > DAK_FONT_MAX_GLYPH_EDGE ||
            (i != 0u && face->glyphs[i - 1u].codepoint >= glyph->codepoint)) {
            return DAK_FONT_INVALID_FACE;
        }
        if (glyph->width == 0u || glyph->height == 0u) {
            if (glyph->width != 0u || glyph->height != 0u ||
                glyph->stride != 0u || glyph->coverage != NULL ||
                glyph->coverage_bytes != 0u) return DAK_FONT_INVALID_FACE;
        } else {
            const size_t required = (size_t)glyph->stride * (size_t)glyph->height;
            if (glyph->stride < glyph->width ||
                glyph->stride > DAK_FONT_MAX_GLYPH_EDGE ||
                glyph->coverage == NULL || glyph->coverage_bytes < required) {
                return DAK_FONT_INVALID_FACE;
            }
        }
    }
    if (find_glyph(face, face->replacement_codepoint) == NULL) {
        return DAK_FONT_INVALID_FACE;
    }
    return DAK_FONT_OK;
}

static bool add_dirty_rect(
    dak_font_draw_result_v1 *result,
    const dak_desktop_framebuffer *framebuffer,
    int32_t x,
    int32_t y,
    uint16_t width,
    uint16_t height
)
{
    int64_t left = x;
    int64_t top = y;
    int64_t right = left + width;
    int64_t bottom = top + height;

    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > (int64_t)framebuffer->width) right = framebuffer->width;
    if (bottom > (int64_t)framebuffer->height) bottom = framebuffer->height;
    if (left >= right || top >= bottom) return true;

    if (result->dirty_bounds.width == 0 || result->dirty_bounds.height == 0) {
        result->dirty_bounds.x = (int32_t)left;
        result->dirty_bounds.y = (int32_t)top;
        result->dirty_bounds.width = (int32_t)(right - left);
        result->dirty_bounds.height = (int32_t)(bottom - top);
        return true;
    }

    {
        const int64_t old_left = result->dirty_bounds.x;
        const int64_t old_top = result->dirty_bounds.y;
        const int64_t old_right = old_left + result->dirty_bounds.width;
        const int64_t old_bottom = old_top + result->dirty_bounds.height;
        const int64_t new_left = left < old_left ? left : old_left;
        const int64_t new_top = top < old_top ? top : old_top;
        const int64_t new_right = right > old_right ? right : old_right;
        const int64_t new_bottom = bottom > old_bottom ? bottom : old_bottom;
        result->dirty_bounds.x = (int32_t)new_left;
        result->dirty_bounds.y = (int32_t)new_top;
        result->dirty_bounds.width = (int32_t)(new_right - new_left);
        result->dirty_bounds.height = (int32_t)(new_bottom - new_top);
    }
    return true;
}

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
)
{
    dak_font_draw_result_v1 result;
    size_t offset = 0u;
    int64_t pen_x = origin_x;
    int64_t baseline_y = origin_y;
    const int64_t wrap_right = (int64_t)origin_x + max_line_width;
    dak_font_status status;

    if (framebuffer == NULL || framebuffer->pixels == NULL ||
        framebuffer->width == 0u || framebuffer->height == 0u ||
        framebuffer->stride_pixels < framebuffer->width ||
        utf8 == NULL || out_result == NULL) return DAK_FONT_INVALID_ARGUMENT;
    status = dak_font_face_validate(face);
    if (status != DAK_FONT_OK) return status;
    if (utf8_bytes > DAK_FONT_MAX_TEXT_BYTES) return DAK_FONT_TEXT_TOO_LONG;

    /* Validate the complete byte stream before drawing the first glyph. */
    {
        size_t validation_offset = 0u;
        while (validation_offset < utf8_bytes) {
            uint32_t validation_codepoint;
            status = decode_utf8(utf8, utf8_bytes, &validation_offset,
                                 &validation_codepoint);
            if (status != DAK_FONT_OK) return status;
            if (validation_codepoint < 0x20u &&
                validation_codepoint != 0x09u &&
                validation_codepoint != 0x0au) return DAK_FONT_INVALID_UTF8;
            if (validation_codepoint == 0x7fu) return DAK_FONT_INVALID_UTF8;
        }
    }

    memset(&result, 0, sizeof(result));
    result.final_x = origin_x;
    result.final_y = origin_y;

    while (offset < utf8_bytes) {
        uint32_t codepoint;
        const dak_font_glyph_v1 *glyph;
        bool missing = false;
        int64_t draw_x;
        int64_t draw_y;

        status = decode_utf8(utf8, utf8_bytes, &offset, &codepoint);
        if (status != DAK_FONT_OK) return status;

        if (codepoint == 0x0au) {
            pen_x = origin_x;
            if (baseline_y > INT32_MAX - (int64_t)face->line_height) {
                return DAK_FONT_OVERFLOW;
            }
            baseline_y += face->line_height;
            continue;
        }
        if (codepoint == 0x09u) {
            const dak_font_glyph_v1 *space = find_glyph(face, 0x20u);
            const uint64_t tab_advance = (uint64_t)(space != NULL
                ? space->advance_x : face->line_height / 2u) * 4u;
            if (tab_advance > (uint64_t)INT32_MAX ||
                pen_x > INT32_MAX - (int64_t)tab_advance) return DAK_FONT_OVERFLOW;
            pen_x += (int64_t)tab_advance;
            continue;
        }
        if (codepoint < 0x20u || codepoint == 0x7fu) return DAK_FONT_INVALID_UTF8;

        glyph = find_glyph(face, codepoint);
        if (glyph == NULL) {
            glyph = find_glyph(face, face->replacement_codepoint);
            missing = true;
        }
        if (glyph == NULL) return DAK_FONT_GLYPH_NOT_FOUND;

        if (max_line_width != 0u && pen_x != origin_x &&
            pen_x + glyph->advance_x > wrap_right) {
            pen_x = origin_x;
            if (baseline_y > INT32_MAX - (int64_t)face->line_height) {
                return DAK_FONT_OVERFLOW;
            }
            baseline_y += face->line_height;
        }

        draw_x = pen_x + glyph->bearing_x;
        draw_y = baseline_y - glyph->bearing_y;
        if (draw_x < INT32_MIN || draw_x > INT32_MAX ||
            draw_y < INT32_MIN || draw_y > INT32_MAX) return DAK_FONT_OVERFLOW;

        if (glyph->width != 0u && glyph->height != 0u) {
            if (dak_font_blit_glyph(framebuffer, (int32_t)draw_x, (int32_t)draw_y,
                    glyph->width, glyph->height, glyph->stride, glyph->coverage,
                    text_color) != DAK_DESKTOP_OK) {
                return DAK_FONT_RENDER_ERROR;
            }
            (void)add_dirty_rect(&result, framebuffer, (int32_t)draw_x,
                                 (int32_t)draw_y, glyph->width, glyph->height);
        }
        if (pen_x > INT32_MAX - (int64_t)glyph->advance_x) return DAK_FONT_OVERFLOW;
        pen_x += glyph->advance_x;
        ++result.glyphs_drawn;
        if (missing) ++result.missing_glyphs;
    }

    result.final_x = (int32_t)pen_x;
    result.final_y = (int32_t)baseline_y;
    *out_result = result;
    return DAK_FONT_OK;
}

const char *dak_font_status_name(dak_font_status status)
{
    switch (status) {
        case DAK_FONT_OK: return "ok";
        case DAK_FONT_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_FONT_INVALID_FACE: return "invalid-face";
        case DAK_FONT_INVALID_UTF8: return "invalid-utf8";
        case DAK_FONT_GLYPH_NOT_FOUND: return "glyph-not-found";
        case DAK_FONT_TEXT_TOO_LONG: return "text-too-long";
        case DAK_FONT_OVERFLOW: return "overflow";
        case DAK_FONT_RENDER_ERROR: return "render-error";
        default: return "unknown";
    }
}
