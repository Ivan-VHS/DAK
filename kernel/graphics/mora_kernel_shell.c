#include "mora_kernel_shell.h"

#include <stddef.h>
#include <stdint.h>

#define COLOR_CANVAS       UINT32_C(0xfff2eee6)
#define COLOR_PAPER        UINT32_C(0xfffaf7f1)
#define COLOR_LINEN        UINT32_C(0xffe8dfd2)
#define COLOR_SAND         UINT32_C(0xffd8c8b5)
#define COLOR_ESPRESSO     UINT32_C(0xff2d211b)
#define COLOR_COCOA        UINT32_C(0xff5c4539)
#define COLOR_TAUPE        UINT32_C(0xff9a806d)
#define COLOR_CLAY         UINT32_C(0xffa65e4c)
#define COLOR_BURGUNDY     UINT32_C(0xff713d3b)
#define COLOR_CHAMPAGNE    UINT32_C(0xffd2b17b)
#define COLOR_INK          UINT32_C(0xff382b24)
#define COLOR_MUTED        UINT32_C(0xff806d60)
#define COLOR_WHITE        UINT32_C(0xffffffff)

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
    case (uint8_t)' ': return 0u;
    case (uint8_t)'-': return row == 3u ? 14u : 0u;
    case (uint8_t)'_': return row == 6u ? 31u : 0u;
    case (uint8_t)':': return (row == 2u || row == 5u) ? 4u : 0u;
    case (uint8_t)'.': return row == 6u ? 4u : 0u;
    case (uint8_t)'/': return (uint8_t)(1u << (row > 4u ? 4u : 4u - row));
    case (uint8_t)'!': return (row < 5u || row == 6u) ? 4u : 0u;
    case (uint8_t)'?':
        return row == 0u ? 14u : row == 1u ? 17u : row == 2u ? 1u :
               row == 3u ? 2u : row == 4u ? 4u : row == 6u ? 4u : 0u;
    case (uint8_t)'+': return row == 3u ? 31u :
        (row == 1u || row == 5u) ? 4u : 0u;
    case (uint8_t)'|': return 4u;
    case (uint8_t)'[': return (row == 0u || row == 6u) ? 14u : 8u;
    case (uint8_t)']': return (row == 0u || row == 6u) ? 14u : 2u;
    default: return 0u;
    }
}

static void fill_rect(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    uint32_t stride,
    uint32_t x,
    uint32_t y,
    uint32_t rect_width,
    uint32_t rect_height,
    uint32_t color
)
{
    uint32_t right;
    uint32_t bottom;
    uint32_t row;

    if (x >= width || y >= height || rect_width == 0u || rect_height == 0u) {
        return;
    }
    right = rect_width > width - x ? width : x + rect_width;
    bottom = rect_height > height - y ? height : y + rect_height;

    for (row = y; row < bottom; ++row) {
        uint32_t column;
        uint32_t *destination = pixels + (size_t)row * (size_t)stride + x;
        for (column = x; column < right; ++column) {
            destination[column - x] = color;
        }
    }
}

static void draw_text(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    uint32_t stride,
    uint32_t x,
    uint32_t y,
    uint32_t clip_right,
    const char *text,
    uint32_t scale,
    uint32_t color
)
{
    if (text == NULL || scale == 0u || clip_right > width) return;

    while (*text != '\0' && x < clip_right) {
        uint8_t row;
        for (row = 0u; row < 7u; ++row) {
            const uint8_t bits = glyph_row((uint8_t)*text, row);
            uint8_t column;
            for (column = 0u; column < 5u; ++column) {
                if ((bits & (uint8_t)(1u << (4u - column))) != 0u) {
                    const uint32_t px = x + (uint32_t)column * scale;
                    const uint32_t py = y + (uint32_t)row * scale;
                    fill_rect(pixels, clip_right, height, stride,
                              px, py, scale, scale, color);
                }
            }
        }
        if (clip_right - x < 6u * scale) break;
        x += 6u * scale;
        ++text;
    }
}

static void draw_card(
    uint32_t *pixels, uint32_t width, uint32_t height, uint32_t stride,
    uint32_t x, uint32_t y, uint32_t card_width, uint32_t card_height,
    uint32_t surface, uint32_t accent
)
{
    fill_rect(pixels, width, height, stride, x, y,
              card_width, card_height, surface);
    fill_rect(pixels, width, height, stride, x, y, card_width, 3u, accent);
    if (card_height > 1u) {
        fill_rect(pixels, width, height, stride, x, y + card_height - 1u,
                  card_width, 1u, COLOR_SAND);
    }
}

static void draw_nav_item(
    uint32_t *pixels, uint32_t width, uint32_t height, uint32_t stride,
    uint32_t x, uint32_t y, const char *glyph, const char *label,
    int selected
)
{
    const uint32_t surface = selected ? COLOR_ESPRESSO : COLOR_PAPER;
    const uint32_t ink = selected ? COLOR_CHAMPAGNE : COLOR_COCOA;
    fill_rect(pixels, width, height, stride, x, y, 48u, 42u, surface);
    fill_rect(pixels, width, height, stride, x, y, 3u, 42u,
              selected ? COLOR_CLAY : COLOR_SAND);
    draw_text(pixels, width, height, stride, x + 19u, y + 6u,
              x + 43u, glyph, 2u, ink);
    draw_text(pixels, width, height, stride, x + 4u, y + 29u,
              x + 46u, label, 1u, selected ? COLOR_WHITE : COLOR_MUTED);
}

static void draw_dock_item(
    uint32_t *pixels, uint32_t width, uint32_t height, uint32_t stride,
    uint32_t x, uint32_t y, const char *glyph, const char *label
)
{
    fill_rect(pixels, width, height, stride, x, y, 42u, 40u, COLOR_COCOA);
    fill_rect(pixels, width, height, stride, x + 1u, y + 1u,
              40u, 2u, COLOR_CHAMPAGNE);
    draw_text(pixels, width, height, stride, x + 16u, y + 7u,
              x + 38u, glyph, 2u, COLOR_PAPER);
    draw_text(pixels, width, height, stride, x - 3u, y + 44u,
              x + 48u, label, 1u, COLOR_INK);
}

static void draw_mora_scene(
    uint32_t *pixels, uint32_t width, uint32_t height, uint32_t stride
)
{
    const uint32_t orbit_visible = width >= 1000u ? 1u : 0u;
    const uint32_t left = 108u;
    const uint32_t right = orbit_visible != 0u ? width - 244u : width - 20u;
    const uint32_t main_width = right - left;
    const uint32_t dock_y = height - 82u;
    const uint32_t hero_y = 78u;
    const uint32_t hero_height = height >= 620u ? 194u : 164u;
    const uint32_t cards_y = hero_y + hero_height + 14u;
    const uint32_t cards_height = dock_y > cards_y + 12u ?
        dock_y - cards_y - 12u : 88u;
    const uint32_t gap = 12u;
    const uint32_t card_width = (main_width - gap) / 2u;

    fill_rect(pixels, width, height, stride, 0u, 0u, width, height, COLOR_CANVAS);

    /* Persistent top bar. */
    fill_rect(pixels, width, height, stride, 0u, 0u, width, 58u, COLOR_ESPRESSO);
    fill_rect(pixels, width, height, stride, 0u, 56u, width, 2u, COLOR_CHAMPAGNE);
    fill_rect(pixels, width, height, stride, 18u, 14u, 30u, 30u, COLOR_CLAY);
    fill_rect(pixels, width, height, stride, 24u, 20u, 18u, 18u, COLOR_CHAMPAGNE);
    draw_text(pixels, width, height, stride, 58u, 17u, 190u,
              "MORA", 3u, COLOR_PAPER);
    draw_text(pixels, width, height, stride, 202u, 24u, 470u,
              "DUCK DESKTOP", 1u, COLOR_SAND);
    draw_text(pixels, width, height, stride, width - 232u, 25u, width - 18u,
              "KERNEL SCENE / STAGE 1", 1u, COLOR_CHAMPAGNE);

    /* Left navigation rail. */
    draw_card(pixels, width, height, stride, 16u, 78u, 76u,
              height - 174u, COLOR_PAPER, COLOR_SAND);
    draw_text(pixels, width, height, stride, 28u, 87u, 80u,
              "MENU", 1u, COLOR_MUTED);
    draw_nav_item(pixels, width, height, stride, 30u, 106u,
                  "H", "HOME", 1);
    draw_nav_item(pixels, width, height, stride, 30u, 160u,
                  "A", "APPS", 0);
    draw_nav_item(pixels, width, height, stride, 30u, 214u,
                  "W", "WORK", 0);
    draw_nav_item(pixels, width, height, stride, 30u, 268u,
                  "S", "SYS", 0);
    fill_rect(pixels, width, height, stride, 30u, height - 112u,
              48u, 1u, COLOR_SAND);
    draw_text(pixels, width, height, stride, 33u, height - 100u,
              76u, "D A K", 1u, COLOR_MUTED);

    /* Main workspace hero. */
    draw_card(pixels, width, height, stride, left, hero_y,
              main_width, hero_height, COLOR_COCOA, COLOR_CHAMPAGNE);
    fill_rect(pixels, width, height, stride,
              left + main_width - 78u, hero_y + 20u, 44u, 44u,
              COLOR_ESPRESSO);
    fill_rect(pixels, width, height, stride,
              left + main_width - 68u, hero_y + 30u, 24u, 24u,
              COLOR_CHAMPAGNE);
    draw_text(pixels, width, height, stride, left + 24u, hero_y + 24u,
              right - 18u, "WELCOME TO", 1u, COLOR_SAND);
    draw_text(pixels, width, height, stride, left + 22u, hero_y + 45u,
              right - 18u, "MORA", 4u, COLOR_PAPER);
    draw_text(pixels, width, height, stride, left + 26u, hero_y + 104u,
              right - 18u, "A CALM SPACE FOR YOUR WORK", 1u, COLOR_CHAMPAGNE);
    draw_text(pixels, width, height, stride, left + 26u, hero_y + 128u,
              right - 18u, "NATIVE KERNEL FRAMEBUFFER RENDERER", 1u, COLOR_PAPER);
    fill_rect(pixels, width, height, stride, left + 26u, hero_y + hero_height - 22u,
              56u, 3u, COLOR_CLAY);
    fill_rect(pixels, width, height, stride, left + 88u, hero_y + hero_height - 22u,
              24u, 3u, COLOR_CHAMPAGNE);

    /* Workspaces: visual destinations, not active processes. */
    draw_card(pixels, width, height, stride, left, cards_y,
              card_width, cards_height, COLOR_PAPER, COLOR_CLAY);
    draw_text(pixels, width, height, stride, left + 16u, cards_y + 16u,
              left + card_width - 8u, "WORKSPACES", 1u, COLOR_MUTED);
    draw_text(pixels, width, height, stride, left + 16u, cards_y + 42u,
              left + card_width - 8u, "HOME", 2u, COLOR_ESPRESSO);
    draw_text(pixels, width, height, stride, left + card_width / 2u + 8u,
              cards_y + 42u, left + card_width - 8u, "STUDIO", 2u, COLOR_COCOA);
    draw_text(pixels, width, height, stride, left + 16u, cards_y + 78u,
              left + card_width - 8u, "PLAY", 2u, COLOR_COCOA);
    draw_text(pixels, width, height, stride, left + card_width / 2u + 8u,
              cards_y + 78u, left + card_width - 8u, "SYSTEM", 2u, COLOR_COCOA);
    draw_text(pixels, width, height, stride, left + 16u, cards_y + cards_height - 24u,
              left + card_width - 8u, "LAYOUT PREVIEW ONLY", 1u, COLOR_MUTED);

    /* Status is literal: no synthetic hardware telemetry. */
    {
        const uint32_t status_x = left + card_width + gap;
        draw_card(pixels, width, height, stride, status_x, cards_y,
                  card_width, cards_height, COLOR_LINEN, COLOR_CHAMPAGNE);
        draw_text(pixels, width, height, stride, status_x + 16u, cards_y + 16u,
                  right - 8u, "KERNEL STATUS", 1u, COLOR_MUTED);
        draw_text(pixels, width, height, stride, status_x + 16u, cards_y + 42u,
                  right - 8u, "STAGE 1 READY", 2u, COLOR_ESPRESSO);
        draw_text(pixels, width, height, stride, status_x + 16u, cards_y + 76u,
                  right - 8u, "INPUT PENDING", 1u, COLOR_BURGUNDY);
        draw_text(pixels, width, height, stride, status_x + 16u, cards_y + 96u,
                  right - 8u, "USER SESSION PENDING", 1u, COLOR_MUTED);
        draw_text(pixels, width, height, stride, status_x + 16u, cards_y + cards_height - 24u,
                  right - 8u, "APPS NOT STARTED", 1u, COLOR_MUTED);
    }

    /* Orbit appears only where it has room. */
    if (orbit_visible != 0u) {
        const uint32_t orbit_x = width - 228u;
        const uint32_t orbit_width = 210u;
        draw_card(pixels, width, height, stride, orbit_x, 78u,
                  orbit_width, height - 174u, COLOR_PAPER, COLOR_CLAY);
        draw_text(pixels, width, height, stride, orbit_x + 14u, 94u,
                  width - 22u, "ORBIT", 2u, COLOR_ESPRESSO);

        draw_card(pixels, width, height, stride, orbit_x + 12u, 132u,
                  orbit_width - 24u, 66u, COLOR_LINEN, COLOR_CHAMPAGNE);
        draw_text(pixels, width, height, stride, orbit_x + 24u, 144u,
                  width - 22u, "CONTEXT", 1u, COLOR_MUTED);
        draw_text(pixels, width, height, stride, orbit_x + 24u, 165u,
                  width - 22u, "HOME WORKSPACE", 1u, COLOR_ESPRESSO);

        draw_card(pixels, width, height, stride, orbit_x + 12u, 210u,
                  orbit_width - 24u, 66u, COLOR_LINEN, COLOR_CLAY);
        draw_text(pixels, width, height, stride, orbit_x + 24u, 222u,
                  width - 22u, "FOCUS", 1u, COLOR_MUTED);
        draw_text(pixels, width, height, stride, orbit_x + 24u, 243u,
                  width - 22u, "SESSION NOT STARTED", 1u, COLOR_ESPRESSO);

        draw_card(pixels, width, height, stride, orbit_x + 12u, 288u,
                  orbit_width - 24u, 82u, COLOR_LINEN, COLOR_BURGUNDY);
        draw_text(pixels, width, height, stride, orbit_x + 24u, 300u,
                  width - 22u, "SYSTEM", 1u, COLOR_MUTED);
        draw_text(pixels, width, height, stride, orbit_x + 24u, 322u,
                  width - 22u, "INPUT UNAVAILABLE", 1u, COLOR_BURGUNDY);
        draw_text(pixels, width, height, stride, orbit_x + 24u, 343u,
                  width - 22u, "USER MODE PENDING", 1u, COLOR_MUTED);
        draw_text(pixels, width, height, stride, orbit_x + 14u, height - 108u,
                  width - 18u, "NO LIVE TELEMETRY", 1u, COLOR_MUTED);
    }

    /* The dock is a shell affordance; this renderer does not launch apps. */
    fill_rect(pixels, width, height, stride, 108u, dock_y,
              width - 126u, 64u, COLOR_ESPRESSO);
    fill_rect(pixels, width, height, stride, 108u, dock_y,
              width - 126u, 2u, COLOR_CHAMPAGNE);
    draw_dock_item(pixels, width, height, stride, 124u, dock_y + 7u, "H", "HOME");
    draw_dock_item(pixels, width, height, stride, 184u, dock_y + 7u, "A", "APPS");
    draw_dock_item(pixels, width, height, stride, 244u, dock_y + 7u, "F", "FILES");
    draw_dock_item(pixels, width, height, stride, 304u, dock_y + 7u, "S", "SYSTEM");
    if (width >= 900u) {
        draw_text(pixels, width, height, stride, width - 170u, dock_y + 24u,
                  width - 22u, "MORA / KERNEL PREVIEW", 1u, COLOR_CHAMPAGNE);
    }
}

dak_mora_kernel_render_status dak_mora_kernel_shell_render(
    uint32_t *pixels,
    uint64_t pixel_capacity,
    uint32_t width,
    uint32_t height,
    uint32_t stride_pixels
)
{
    uint64_t required_pixels;
    uint64_t required_bytes;

    if (pixels == NULL) return DAK_MORA_KERNEL_RENDER_INVALID_ARGUMENT;
    if (width < DAK_MORA_KERNEL_MIN_WIDTH ||
        width > DAK_MORA_KERNEL_MAX_WIDTH ||
        height < DAK_MORA_KERNEL_MIN_HEIGHT ||
        height > DAK_MORA_KERNEL_MAX_HEIGHT ||
        stride_pixels < width) {
        return DAK_MORA_KERNEL_RENDER_INVALID_DIMENSIONS;
    }

    required_pixels = (uint64_t)(height - 1u) * (uint64_t)stride_pixels +
                      (uint64_t)width;
    if (required_pixels > pixel_capacity) {
        return DAK_MORA_KERNEL_RENDER_BUFFER_TOO_SMALL;
    }
    if (required_pixels > (uint64_t)(SIZE_MAX / sizeof(uint32_t))) {
        return DAK_MORA_KERNEL_RENDER_ADDRESS_OVERFLOW;
    }
    required_bytes = required_pixels * sizeof(uint32_t);
    if (required_bytes > (uint64_t)(UINTPTR_MAX - (uintptr_t)pixels)) {
        return DAK_MORA_KERNEL_RENDER_ADDRESS_OVERFLOW;
    }

    draw_mora_scene(pixels, width, height, stride_pixels);
    return DAK_MORA_KERNEL_RENDER_OK;
}

const char *dak_mora_kernel_render_status_name(
    dak_mora_kernel_render_status status
)
{
    switch (status) {
    case DAK_MORA_KERNEL_RENDER_OK: return "ok";
    case DAK_MORA_KERNEL_RENDER_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_MORA_KERNEL_RENDER_INVALID_DIMENSIONS: return "invalid-dimensions";
    case DAK_MORA_KERNEL_RENDER_BUFFER_TOO_SMALL: return "buffer-too-small";
    case DAK_MORA_KERNEL_RENDER_ADDRESS_OVERFLOW: return "address-overflow";
    }
    return "unknown-status";
}
