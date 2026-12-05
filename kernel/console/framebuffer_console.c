#include "framebuffer_console.h"

#include <limits.h>

#define DAK_FB_CONSOLE_MIN_WIDTH 480u
#define DAK_FB_CONSOLE_MIN_HEIGHT 200u
#define DAK_FB_CONSOLE_MAX_WIDTH 8192u
#define DAK_FB_CONSOLE_MAX_HEIGHT 8192u

static const uint32_t vga_palette[16] = {
    UINT32_C(0xff000000), UINT32_C(0xff0000aa),
    UINT32_C(0xff00aa00), UINT32_C(0xff00aaaa),
    UINT32_C(0xffaa0000), UINT32_C(0xffaa00aa),
    UINT32_C(0xffaa5500), UINT32_C(0xffaaaaaa),
    UINT32_C(0xff555555), UINT32_C(0xff5555ff),
    UINT32_C(0xff55ff55), UINT32_C(0xff55ffff),
    UINT32_C(0xffff5555), UINT32_C(0xffff55ff),
    UINT32_C(0xffffff55), UINT32_C(0xffffffff)
};

static const uint8_t alphabet[26][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14}, {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31}
};

static const uint8_t digits[10][7] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}
};

static uint8_t glyph_row(uint8_t character, uint8_t row)
{
    if (row >= 7u) return 0u;
    if (character >= (uint8_t)'a' && character <= (uint8_t)'z') {
        character = (uint8_t)(character - (uint8_t)'a' + (uint8_t)'A');
    }
    if (character >= (uint8_t)'A' && character <= (uint8_t)'Z') {
        return alphabet[(size_t)(character - (uint8_t)'A')][row];
    }
    if (character >= (uint8_t)'0' && character <= (uint8_t)'9') {
        return digits[(size_t)(character - (uint8_t)'0')][row];
    }
    switch (character) {
    case (uint8_t)'_': return row == 6u ? 31u : 0u;
    case (uint8_t)'-': return row == 3u ? 14u : 0u;
    case (uint8_t)'=': return (row == 2u || row == 4u) ? 31u : 0u;
    case (uint8_t)':': return (row == 2u || row == 5u) ? 4u : 0u;
    case (uint8_t)'.': return row == 6u ? 4u : 0u;
    case (uint8_t)'/': return (uint8_t)(1u << (row > 4u ? 4u : (4u - row)));
    case (uint8_t)'!': return row < 5u ? 4u : (row == 6u ? 4u : 0u);
    case (uint8_t)'?':
        return row == 0u ? 14u : row == 1u ? 17u : row == 2u ? 1u :
               row == 3u ? 2u : row == 4u ? 4u : row == 6u ? 4u : 0u;
    case (uint8_t)'(': return (uint8_t)(row < 4u ? (8u >> row) : (1u << (row - 3u)));
    case (uint8_t)')': return (uint8_t)(row < 4u ? (1u << row) : (8u >> (row - 3u)));
    case (uint8_t)'[': return (row == 0u || row == 6u) ? 14u : 8u;
    case (uint8_t)']': return (row == 0u || row == 6u) ? 14u : 2u;
    case (uint8_t)' ': return 0u;
    default:
        return row == 0u ? 14u : row == 1u ? 17u : row == 2u ? 1u :
               row == 3u ? 2u : row == 4u ? 4u : row == 6u ? 4u : 0u;
    }
}

static void fill_rect(
    uint32_t *pixels, uint32_t width, uint32_t height, uint32_t pitch_pixels,
    uint32_t x, uint32_t y, uint32_t rect_width, uint32_t rect_height,
    uint32_t color)
{
    uint32_t bottom;
    uint32_t right;
    uint32_t row;
    if (x >= width || y >= height) return;
    bottom = rect_height > height - y ? height : y + rect_height;
    right = rect_width > width - x ? width : x + rect_width;
    for (row = y; row < bottom; ++row) {
        uint32_t column;
        uint32_t *destination = pixels + (size_t)row * (size_t)pitch_pixels + x;
        for (column = x; column < right; ++column) destination[column - x] = color;
    }
}

dak_framebuffer_console_status dak_framebuffer_console_render_argb32(
    const dak_text_console *console, uint32_t *pixels, size_t mapped_bytes,
    uint32_t width, uint32_t height, uint32_t pitch_bytes)
{
    uint32_t pitch_pixels;
    uint32_t cell_width;
    uint32_t cell_height;
    uint32_t scale;
    size_t required_bytes;
    uint32_t row;

    if (console == NULL || pixels == NULL ||
        console->initialized != UINT32_C(0x44434f4e) ||
        console->foreground > 15u || console->background > 15u) {
        return DAK_FRAMEBUFFER_CONSOLE_INVALID_ARGUMENT;
    }
    if (width < DAK_FB_CONSOLE_MIN_WIDTH || width > DAK_FB_CONSOLE_MAX_WIDTH ||
        height < DAK_FB_CONSOLE_MIN_HEIGHT || height > DAK_FB_CONSOLE_MAX_HEIGHT ||
        width > UINT32_MAX / 4u || (pitch_bytes & 3u) != 0u ||
        pitch_bytes < width * 4u || ((uintptr_t)pixels & (uintptr_t)3u) != 0u) {
        return DAK_FRAMEBUFFER_CONSOLE_INVALID_GEOMETRY;
    }
    if ((uintptr_t)pixels > UINTPTR_MAX - (uintptr_t)mapped_bytes ||
        (size_t)height > SIZE_MAX / (size_t)pitch_bytes) {
        return DAK_FRAMEBUFFER_CONSOLE_INVALID_GEOMETRY;
    }
    required_bytes = (size_t)pitch_bytes * (size_t)height;
    if (required_bytes > mapped_bytes) return DAK_FRAMEBUFFER_CONSOLE_BUFFER_TOO_SMALL;

    pitch_pixels = pitch_bytes / 4u;
    cell_width = width / DAK_TEXT_CONSOLE_COLUMNS;
    cell_height = height / DAK_TEXT_CONSOLE_ROWS;
    scale = cell_width / 6u;
    if (cell_height / 8u < scale) scale = cell_height / 8u;
    if (scale == 0u) return DAK_FRAMEBUFFER_CONSOLE_INVALID_GEOMETRY;

    /* Clear the full viewport, including dimensions not divisible by the cell grid. */
    fill_rect(pixels, width, height, pitch_pixels, 0u, 0u, width, height,
              vga_palette[console->background]);

    for (row = 0u; row < DAK_TEXT_CONSOLE_ROWS; ++row) {
        uint32_t column;
        for (column = 0u; column < DAK_TEXT_CONSOLE_COLUMNS; ++column) {
            const size_t cell_index = (size_t)row * DAK_TEXT_CONSOLE_COLUMNS + column;
            const uint16_t cell = console->cells[cell_index];
            const uint8_t character = (uint8_t)(cell & UINT16_C(0x00ff));
            const uint8_t attribute = (uint8_t)(cell >> 8u);
            const uint8_t foreground = (uint8_t)(attribute & 0x0fu);
            const uint8_t background = (uint8_t)((attribute >> 4u) & 0x0fu);
            const uint32_t origin_x = column * cell_width;
            const uint32_t origin_y = row * cell_height;
            const uint32_t glyph_width = 5u * scale;
            const uint32_t glyph_height = 7u * scale;
            const uint32_t glyph_x = origin_x + (cell_width - glyph_width) / 2u;
            const uint32_t glyph_y = origin_y + (cell_height - glyph_height) / 2u;
            uint8_t glyph_row_index;

            fill_rect(pixels, width, height, pitch_pixels,
                      origin_x, origin_y, cell_width, cell_height,
                      vga_palette[background]);
            for (glyph_row_index = 0u; glyph_row_index < 7u; ++glyph_row_index) {
                const uint8_t bits = glyph_row(character, glyph_row_index);
                uint8_t glyph_column;
                for (glyph_column = 0u; glyph_column < 5u; ++glyph_column) {
                    if ((bits & (uint8_t)(1u << (4u - glyph_column))) != 0u) {
                        fill_rect(pixels, width, height, pitch_pixels,
                            glyph_x + (uint32_t)glyph_column * scale,
                            glyph_y + (uint32_t)glyph_row_index * scale,
                            scale, scale, vga_palette[foreground]);
                    }
                }
            }
        }
    }
    return DAK_FRAMEBUFFER_CONSOLE_OK;
}

const char *dak_framebuffer_console_status_name(
    dak_framebuffer_console_status status)
{
    switch (status) {
    case DAK_FRAMEBUFFER_CONSOLE_OK: return "ok";
    case DAK_FRAMEBUFFER_CONSOLE_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_FRAMEBUFFER_CONSOLE_INVALID_GEOMETRY: return "invalid-geometry";
    case DAK_FRAMEBUFFER_CONSOLE_BUFFER_TOO_SMALL: return "buffer-too-small";
    }
    return "unknown-status";
}
