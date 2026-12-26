#include "duck/font_engine.h"

#include <limits.h>

static duck_font_status decode_utf8(
    const unsigned char *text,
    size_t length,
    size_t *offset,
    uint32_t *out_codepoint
)
{
    const size_t start = *offset;
    const unsigned char first = text[start];
    uint32_t codepoint;
    size_t count;
    size_t index;

    if (first <= 0x7fu) {
        *out_codepoint = (uint32_t)first;
        *offset = start + 1u;
        return DUCK_FONT_OK;
    }
    if (first >= 0xc2u && first <= 0xdfu) {
        count = 2u;
        codepoint = (uint32_t)(first & 0x1fu);
    } else if (first >= 0xe0u && first <= 0xefu) {
        count = 3u;
        codepoint = (uint32_t)(first & 0x0fu);
    } else if (first >= 0xf0u && first <= 0xf4u) {
        count = 4u;
        codepoint = (uint32_t)(first & 0x07u);
    } else {
        return DUCK_FONT_INVALID_UTF8;
    }

    if (count > length - start) {
        return DUCK_FONT_INVALID_UTF8;
    }
    for (index = 1u; index < count; ++index) {
        const unsigned char continuation = text[start + index];
        if ((continuation & 0xc0u) != 0x80u) {
            return DUCK_FONT_INVALID_UTF8;
        }
        if (index == 1u) {
            if (first == 0xe0u && continuation < 0xa0u) {
                return DUCK_FONT_INVALID_UTF8;
            }
            if (first == 0xedu && continuation > 0x9fu) {
                return DUCK_FONT_INVALID_UTF8;
            }
            if (first == 0xf0u && continuation < 0x90u) {
                return DUCK_FONT_INVALID_UTF8;
            }
            if (first == 0xf4u && continuation > 0x8fu) {
                return DUCK_FONT_INVALID_UTF8;
            }
        }
        codepoint = (codepoint << 6u) | (uint32_t)(continuation & 0x3fu);
    }

    if (codepoint > UINT32_C(0x10ffff) ||
        (codepoint >= UINT32_C(0xd800) && codepoint <= UINT32_C(0xdfff))) {
        return DUCK_FONT_INVALID_UTF8;
    }
    *out_codepoint = codepoint;
    *offset = start + count;
    return DUCK_FONT_OK;
}

static const duck_font_glyph *find_glyph(
    const duck_font_face *face,
    uint32_t codepoint
)
{
    size_t low = 0u;
    size_t high = face->glyph_count;

    while (low < high) {
        const size_t middle = low + (high - low) / 2u;
        const uint32_t candidate = face->glyphs[middle].codepoint;
        if (candidate < codepoint) {
            low = middle + 1u;
        } else {
            high = middle;
        }
    }
    if (low < face->glyph_count &&
        face->glyphs[low].codepoint == codepoint) {
        return &face->glyphs[low];
    }
    return NULL;
}

static const duck_font_glyph *resolve_glyph(
    const duck_font_face *face,
    uint32_t codepoint
)
{
    const duck_font_glyph *glyph = find_glyph(face, codepoint);
    if (glyph == NULL) {
        glyph = find_glyph(face, DUCK_FONT_FALLBACK_CODEPOINT);
    }
    return glyph;
}

duck_font_status duck_font_face_validate(const duck_font_face *face)
{
    size_t index;

    if (face == NULL || face->atlas_alpha == NULL || face->glyphs == NULL ||
        face->glyph_count == 0u || face->atlas_width == 0u ||
        face->atlas_height == 0u || face->line_height == 0u ||
        face->ascent > face->line_height) {
        return DUCK_FONT_INVALID_ARGUMENT;
    }
    if ((size_t)face->atlas_width >
        SIZE_MAX / (size_t)face->atlas_height) {
        return DUCK_FONT_OVERFLOW;
    }

    for (index = 0u; index < face->glyph_count; ++index) {
        const duck_font_glyph *glyph = &face->glyphs[index];
        const uint32_t right = (uint32_t)glyph->atlas_x + glyph->width;
        const uint32_t bottom = (uint32_t)glyph->atlas_y + glyph->height;

        if (glyph->codepoint > UINT32_C(0x10ffff) ||
            (glyph->codepoint >= UINT32_C(0xd800) &&
             glyph->codepoint <= UINT32_C(0xdfff))) {
            return DUCK_FONT_INVALID_FACE;
        }
        if (index > 0u &&
            face->glyphs[index - 1u].codepoint >= glyph->codepoint) {
            return DUCK_FONT_INVALID_FACE;
        }
        if (glyph->width == 0u || glyph->height == 0u) {
            if (glyph->width != 0u || glyph->height != 0u) {
                return DUCK_FONT_INVALID_FACE;
            }
        } else if (right > face->atlas_width || bottom > face->atlas_height) {
            return DUCK_FONT_INVALID_FACE;
        }
        if (glyph->advance_x == 0u) {
            return DUCK_FONT_INVALID_FACE;
        }
    }
    return DUCK_FONT_OK;
}

duck_font_status duck_font_measure_utf8(
    const duck_font_face *face,
    const char *text,
    size_t text_bytes,
    size_t *out_width,
    size_t *out_height
)
{
    const unsigned char *bytes = (const unsigned char *)text;
    size_t offset = 0u;
    size_t line_width = 0u;
    size_t maximum_width = 0u;
    size_t lines = 1u;
    duck_font_status status;

    if (text == NULL || out_width == NULL || out_height == NULL) {
        return DUCK_FONT_INVALID_ARGUMENT;
    }
    status = duck_font_face_validate(face);
    if (status != DUCK_FONT_OK) {
        return status;
    }

    while (offset < text_bytes) {
        uint32_t codepoint = 0u;
        const duck_font_glyph *glyph;

        status = decode_utf8(bytes, text_bytes, &offset, &codepoint);
        if (status != DUCK_FONT_OK) {
            return status;
        }
        if (codepoint == (uint32_t)'\n') {
            if (line_width > maximum_width) {
                maximum_width = line_width;
            }
            line_width = 0u;
            if (lines == SIZE_MAX) {
                return DUCK_FONT_OVERFLOW;
            }
            ++lines;
            continue;
        }

        glyph = resolve_glyph(face, codepoint);
        if (glyph == NULL) {
            return DUCK_FONT_INVALID_FACE;
        }
        if (line_width > SIZE_MAX - glyph->advance_x) {
            return DUCK_FONT_OVERFLOW;
        }
        line_width += glyph->advance_x;
    }

    if (line_width > maximum_width) {
        maximum_width = line_width;
    }
    if (lines > SIZE_MAX / face->line_height) {
        return DUCK_FONT_OVERFLOW;
    }
    *out_width = maximum_width;
    *out_height = lines * face->line_height;
    return DUCK_FONT_OK;
}

static uint32_t blend_argb(uint32_t destination, uint32_t source, uint8_t coverage)
{
    const uint32_t source_alpha =
        (((source >> 24u) & 0xffu) * (uint32_t)coverage + 127u) / 255u;
    const uint32_t inverse_alpha = 255u - source_alpha;
    const uint32_t destination_alpha = (destination >> 24u) & 0xffu;
    const uint32_t out_alpha =
        source_alpha + (destination_alpha * inverse_alpha + 127u) / 255u;
    const uint32_t source_red = (source >> 16u) & 0xffu;
    const uint32_t source_green = (source >> 8u) & 0xffu;
    const uint32_t source_blue = source & 0xffu;
    const uint32_t destination_red = (destination >> 16u) & 0xffu;
    const uint32_t destination_green = (destination >> 8u) & 0xffu;
    const uint32_t destination_blue = destination & 0xffu;
    const uint32_t red =
        (source_red * source_alpha + destination_red * inverse_alpha + 127u) / 255u;
    const uint32_t green =
        (source_green * source_alpha + destination_green * inverse_alpha + 127u) / 255u;
    const uint32_t blue =
        (source_blue * source_alpha + destination_blue * inverse_alpha + 127u) / 255u;

    return (out_alpha << 24u) | (red << 16u) | (green << 8u) | blue;
}

duck_font_status duck_font_draw_utf8(
    const duck_font_face *face,
    duck_font_surface *surface,
    int32_t x,
    int32_t top_y,
    const char *text,
    size_t text_bytes,
    uint32_t argb
)
{
    const unsigned char *bytes = (const unsigned char *)text;
    size_t offset = 0u;
    int64_t cursor_x = x;
    int64_t line_top = top_y;
    duck_font_status status;

    if (surface == NULL || surface->pixels == NULL || text == NULL ||
        surface->width == 0u || surface->height == 0u ||
        surface->stride_pixels < surface->width ||
        surface->stride_depth > SIZE_MAX / (size_t)surface->height ||
        surface->stride_pixels > SIZE_MAX / (size_t)surface->height) {
        return DUCK_FONT_INVALID_ARGUMENT;
    }
    status = duck_font_face_validate(face);
    if (status != DUCK_FONT_OK) {
        return status;
    }

    while (offset < text_bytes) {
        uint32_t codepoint = 0u;
        const duck_font_glyph *glyph;
        size_t row;

        status = decode_utf8(bytes, text_bytes, &offset, &codepoint);
        if (status != DUCK_FONT_OK) {
            return status;
        }
        if (codepoint == (uint32_t)'\n') {
            cursor_x = x;
            line_top += face->line_height;
            if (line_top > INT32_MAX) {
                return DUCK_FONT_OVERFLOW;
            }
            continue;
        }

        glyph = resolve_glyph(face, codepoint);
        if (glyph == NULL) {
            return DUCK_FONT_INVALID_FACE;
        }

        for (row = 0u; row < glyph->height; ++row) {
            const int64_t destination_y = line_top + face->ascent -
                glyph->bearing_y + (int64_t)row;
            size_t column;

            if (destination_y < 0 || destination_y >= (int64_t)surface->height) {
                continue;
            }
            for (column = 0u; column < glyph->width; ++column) {
                const int64_t destination_x = cursor_x + glyph->bearing_x +
                    (int64_t)column;
                const size_t atlas_index =
                    ((size_t)glyph->atlas_y + row) * face->atlas_width +
                    (size_t)glyph->atlas_x + column;
                const uint8_t coverage = face->atlas_alpha[atlas_index];
                size_t pixel_index;

                if (destination_x < 0 ||
                    destination_x >= (int64_t)surface->width ||
                    coverage == 0u) {
                    continue;
                }
                pixel_index = (size_t)destination_y * surface->stride_pixels +
                    (size_t)destination_x;
                surface->pixels[pixel_index] =
                    blend_argb(surface->pixels[pixel_index], argb, coverage);
            }
        }
        cursor_x += glyph->advance_x;
        if (cursor_x > INT32_MAX) {
            return DUCK_FONT_OVERFLOW;
        }
    }

    return DUCK_FONT_OK;
}

const char *duck_font_status_name(duck_font_status status)
{
    switch (status) {
        case DUCK_FONT_OK: return "ok";
        case DUCK_FONT_INVALID_ARGUMENT: return "invalid-argument";
        case DUCK_FONT_INVALID_FACE: return "invalid-face";
        case DUCK_FONT_INVALID_UTF8: return "invalid-utf8";
        case DUCK_FONT_OVERFLOW: return "overflow";
        default: return "unknown-status";
    }
}
