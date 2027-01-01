#include "desktop_bootstrap.h"

#include "desktop_core.h"

#include <stddef.h>

static DakDesktopCore desktop_core;
static uint64_t mora_window_id;

static const DakDesktopPrincipal shell_principal = {
    UINT64_C(1),
    UINT64_C(1),
    DAK_DESKTOP_RIGHT_WINDOW_CREATE |
    DAK_DESKTOP_RIGHT_WINDOW_CONTROL_ANY |
    DAK_DESKTOP_RIGHT_WINDOW_FOCUS |
    DAK_DESKTOP_RIGHT_WORKSPACE_CONTROL |
    DAK_DESKTOP_RIGHT_OBSERVE
};

static int copy_title(char *destination, size_t capacity, const char *source) {
    size_t index;
    if (destination == NULL || source == NULL || capacity == 0u) return 0;
    for (index = 0u; index < capacity; ++index) {
        destination[index] = source[index];
        if (source[index] == '\0') return 1;
    }
    destination[capacity - 1u] = '\\0';
    return 0;
}

static const uint8_t font5x7[36][7] = {
    {14,17,17,31,17,17,17}, /* A */
    {30,17,17,30,17,17,30}, /* B */
    {14,17,16,16,16,17,14}, /* C */
    {30,17,17,17,17,17,30}, /* D */
    {31,16,16,30,16,16,31}, /* E */
    {31,16,16,30,16,16,16}, /* F */
    {14,17,16,23,17,17,15}, /* G */
    {17,17,17,31,17,17,17}, /* H */
    {14,4,4,4,4,4,14},      /* I */
    {7,2,2,2,18,18,12},     /* J */
    {17,18,20,24,20,18,17}, /* K */
    {16,16,16,16,16,16,31}, /* L */
    {17,27,21,21,17,17,17}, /* M */
    {17,25,21,19,17,17,17}, /* N */
    {14,17,17,17,17,17,14}, /* O */
    {30,17,17,30,16,16,16}, /* P */
    {14,17,17,17,21,18,13}, /* Q */
    {30,17,17,30,20,18,17}, /* R */
    {15,16,16,14,1,1,30},   /* S */
    {31,4,4,4,4,4,4},       /* T */
    {17,17,17,17,17,17,14}, /* U */
    {17,17,17,17,17,10,4},  /* V */
    {17,17,17,21,21,21,10}, /* W */
    {17,17,10,4,10,17,17},  /* X */
    {17,17,10,4,4,4,4},     /* Y */
    {31,1,2,4,8,16,31},     /* Z */
    {14,17,19,21,25,17,14}, /* 0 */
    {4,12,4,4,4,4,14},      /* 1 */
    {14,17,1,2,4,8,31},     /* 2 */
    {30,1,1,14,1,1,30},     /* 3 */
    {2,6,10,18,31,2,2},     /* 4 */
    {31,16,16,30,1,1,30},   /* 5 */
    {14,16,16,30,17,17,14}, /* 6 */
    {31,1,2,4,8,8,8},       /* 7 */
    {14,17,17,14,17,17,14}, /* 8 */
    {14,17,17,15,1,1,14}    /* 9 */
};

static uint8_t uppercase_ascii(uint8_t value) {
    if (value >= (uint8_t)'a' && value <= (uint8_t)'z') {
        return (uint8_t)(value - (uint8_t)'a' + (uint8_t)'A');
    }
    return value;
}

static int glyph_index(uint8_t value) {
    value = uppercase_ascii(value);
    if (value >= (uint8_t)'A' && value <= (uint8_t)'Z') {
        return (int)(value - (uint8_t)'A');
    }
    if (value >= (uint8_t)'0' && value <= (uint8_t)'9') {
        return 26 + (int)(value - (uint8_t)'0');
    }
    return -1;
}

static uint32_t channel_bits(
    uint8_t value,
    uint8_t mask_size,
    uint8_t mask_shift
) {
    uint32_t maximum;
    uint32_t scaled;
    if (mask_size == 0u || mask_size > 8u ||
        mask_shift >= 32u || (uint32_t)mask_size + mask_shift > 32u) {
        return 0u;
    }
    maximum = (1u << mask_size) - 1u;
    scaled = ((uint32_t)value * maximum + 127u) / 255u;
    return scaled << mask_shift;
}

static uint32_t rgb(
    const DakDesktopFramebuffer *framebuffer,
    uint8_t red,
    uint8_t green,
    uint8_t blue
) {
    return channel_bits(red, framebuffer->red_mask_size,
                        framebuffer->red_mask_shift) |
           channel_bits(green, framebuffer->green_mask_size,
                        framebuffer->green_mask_shift) |
           channel_bits(blue, framebuffer->blue_mask_size,
                        framebuffer->blue_mask_shift);
}

static void fill_rect(
    const DakDesktopFramebuffer *framebuffer,
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height,
    uint32_t color
) {
    uint32_t stride = framebuffer->pitch_bytes / 4u;
    uint32_t row;
    if (x >= framebuffer->width || y >= framebuffer->height) return;
    if (width > framebuffer->width - x) width = framebuffer->width - x;
    if (height > framebuffer->height - y) height = framebuffer->height - y;

    for (row = 0u; row < height; ++row) {
        volatile uint32_t *line = framebuffer->pixels +
            (size_t)((uint64_t)(y + row) * stride + x);
        for (uint32_t column = 0u; column < width; ++column) {
            line[column] = color;
        }
    }
}

static void draw_text(
    const DakDesktopFramebuffer *framebuffer,
    uint32_t x,
    uint32_t y,
    const char *text,
    uint32_t color,
    uint32_t scale
) {
    uint32_t cursor = x;
    if (text == NULL || scale == 0u) return;

    while (*text != '\0') {
        const uint8_t character = (uint8_t)*text++;
        const int index = glyph_index(character);
        if (character == (uint8_t)' ') {
            cursor += 4u * scale;
            continue;
        }
        if (index >= 0) {
            for (uint32_t row = 0u; row < 7u; ++row) {
                const uint8_t bits = font5x7[index][row];
                for (uint32_t column = 0u; column < 5u; ++column) {
                    if ((bits & (uint8_t)(1u << (4u - column))) != 0u) {
                        fill_rect(framebuffer,
                            cursor + column * scale,
                            y + row * scale,
                            scale, scale, color);
                    }
                }
            }
        }
        cursor += 6u * scale;
        if (cursor >= framebuffer->width) break;
    }
}

static void draw_window(
    const DakDesktopFramebuffer *framebuffer,
    const DakDesktopWindow *window,
    uint32_t white,
    uint32_t accent,
    uint32_t black,
    uint32_t panel
) {
    uint32_t x = window->x < 0 ? 0u : (uint32_t)window->x;
    uint32_t y = window->y < 0 ? 0u : (uint32_t)window->y;
    uint32_t width = window->width;
    uint32_t height = window->height;
    uint32_t title_height = 36u;
    if (x >= framebuffer->width || y >= framebuffer->height) return;
    if (width > framebuffer->width - x) width = framebuffer->width - x;
    if (height > framebuffer->height - y) height = framebuffer->height - y;
    if (width < 140u || height < 100u) return;

    fill_rect(framebuffer, x - (x != 0u ? 1u : 0u),
              y - (y != 0u ? 1u : 0u),
              width + (x != 0u ? 2u : 1u),
              height + (y != 0u ? 2u : 1u), accent);
    fill_rect(framebuffer, x, y, width, height, panel);
    fill_rect(framebuffer, x, y, width, title_height, black);
    fill_rect(framebuffer, x, y + title_height, width, 2u, accent);

    fill_rect(framebuffer, x + 16u, y + 13u, 8u, 8u, accent);
    fill_rect(framebuffer, x + 32u, y + 13u, 8u, 8u, white);
    fill_rect(framebuffer, x + 48u, y + 13u, 8u, 8u, white);
    draw_text(framebuffer, x + 72u, y + 12u,
              window->title, white, 1u);

    const uint32_t content_x = x + 28u;
    const uint32_t content_y = y + 62u;
    draw_text(framebuffer, content_x, content_y,
              "MORA WORKSPACE", accent, 2u);
    draw_text(framebuffer, content_x, content_y + 32u,
              "SYSTEM READY", white, 1u);
    fill_rect(framebuffer, content_x, content_y + 58u,
              width > 56u ? width - 56u : 1u, 1u, white);

    const uint32_t card_y = content_y + 82u;
    const uint32_t card_width = width > 90u ? (width - 76u) / 3u : 1u;
    for (uint32_t card = 0u; card < 3u; ++card) {
        const uint32_t card_x = content_x +
            card * (card_width + 10u);
        fill_rect(framebuffer, card_x, card_y,
                  card_width, 82u, black);
        fill_rect(framebuffer, card_x, card_y,
                  3u, 82u, accent);
    }
    draw_text(framebuffer, content_x + 10u, card_y + 14u,
              "KERNEL", white, 1u);
    draw_text(framebuffer, content_x + card_width + 20u,
              card_y + 14u, "REAPER", white, 1u);
    draw_text(framebuffer, content_x + 2u * (card_width + 10u) + 10u,
              card_y + 14u, "SESSION", white, 1u);
    draw_text(framebuffer, content_x, y + height - 34u,
              "MORA SHELL 01", accent, 1u);
}

int dak_desktop_bootstrap_init(uint32_t width, uint32_t height)
{
    const DakDesktopBounds bounds = {0, 0, width, height};
    DakDesktopWindowSpec spec = {0};
    DakDesktopStatus status;
    uint32_t margin_x;
    uint32_t title_y;
    uint32_t height_margin;

    if (width < 320U || width > 16384U ||
        height < 200U || height > 16384U) {
        return 0;
    }

    status = dak_desktop_core_init(
        &desktop_core, 1U, 1U, 4U, &bounds
    );
    if (status != DAK_DESKTOP_OK) return 0;

    margin_x = width / 12u;
    if (margin_x < 18u) margin_x = 18u;
    if (margin_x > 96u) margin_x = 96u;
    title_y = height / 8u;
    if (title_y < 48u) title_y = 48u;
    height_margin = title_y + 28u;

    spec.workspace = 0u;
    spec.mode = DAK_DESKTOP_WINDOW_FLOATING;
    spec.visible = 1u;
    spec.focusable = 1u;
    spec.x = (int32_t)margin_x;
    spec.y = (int32_t)title_y;
    spec.width = width - margin_x * 2u;
    spec.height = height > height_margin ?
        height - height_margin : height - 52u;
    if (!copy_title(spec.title, sizeof spec.title, "Mora Workspace")) {
        return 0;
    }

    status = dak_desktop_window_create(
        &desktop_core, &shell_principal, &spec, &mora_window_id
    );
    if (status != DAK_DESKTOP_OK) return 0;
    status = dak_desktop_window_focus(
        &desktop_core, &shell_principal, mora_window_id
    );
    return status == DAK_DESKTOP_OK;
}

int dak_desktop_bootstrap_render(
    const DakDesktopFramebuffer *framebuffer
) {
    DakDesktopWindow window;
    uint32_t black;
    uint32_t panel;
    uint32_t white;
    uint32_t accent;
    uint32_t rail_x;
    uint32_t dock_y;
    uint64_t mapped_bytes;
    DakDesktopStatus status;

    if (framebuffer == NULL || framebuffer->pixels == NULL ||
        framebuffer->width < 320u || framebuffer->width > 16384u ||
        framebuffer->height < 200u || framebuffer->height > 16384u ||
        framebuffer->pitch_bytes < framebuffer->width * 4u ||
        (framebuffer->pitch_bytes & 3u) != 0u) {
        return 0;
    }
    mapped_bytes = (uint64_t)framebuffer->pitch_bytes * framebuffer->height;
    if (mapped_bytes > UINT64_C(134217728)) {
        return 0;
    }
    if (
        framebuffer->red_mask_size == 0u ||
        framebuffer->green_mask_size == 0u ||
        framebuffer->blue_mask_size == 0u) {
        return 0;
    }

    black = rgb(framebuffer, 0u, 0u, 0u);
    panel = rgb(framebuffer, 12u, 12u, 12u);
    white = rgb(framebuffer, 245u, 245u, 245u);
    accent = rgb(framebuffer, 255u, 212u, 0u);

    fill_rect(framebuffer, 0u, 0u,
              framebuffer->width, framebuffer->height, black);
    fill_rect(framebuffer, 0u, 0u, framebuffer->width, 48u, panel);
    fill_rect(framebuffer, 0u, 46u, framebuffer->width, 2u, accent);
    draw_text(framebuffer, 24u, 15u, "MORA", accent, 2u);
    draw_text(framebuffer, 124u, 19u, "DAK REAPER KERNEL", white, 1u);
    draw_text(framebuffer, framebuffer->width > 190u ?
              framebuffer->width - 180u : 8u, 19u,
              "SESSION 01", white, 1u);

    rail_x = 18u;
    fill_rect(framebuffer, rail_x, 72u, 56u,
              framebuffer->height > 166u ?
              framebuffer->height - 166u : 32u, panel);
    fill_rect(framebuffer, rail_x + 10u, 88u, 36u, 36u, accent);
    fill_rect(framebuffer, rail_x + 10u, 144u, 36u, 36u, black);
    fill_rect(framebuffer, rail_x + 10u, 200u, 36u, 36u, black);
    draw_text(framebuffer, rail_x + 17u, 102u, "M", black, 2u);
    draw_text(framebuffer, rail_x + 10u, 260u, "01", white, 1u);

    dock_y = framebuffer->height > 70u ?
        framebuffer->height - 58u : 142u;
    fill_rect(framebuffer, framebuffer->width / 2u - 132u,
              dock_y, 264u, 42u, panel);
    fill_rect(framebuffer, framebuffer->width / 2u - 108u,
              dock_y + 9u, 24u, 24u, accent);
    fill_rect(framebuffer, framebuffer->width / 2u - 68u,
              dock_y + 9u, 24u, 24u, white);
    fill_rect(framebuffer, framebuffer->width / 2u - 28u,
              dock_y + 9u, 24u, 24u, white);
    fill_rect(framebuffer, framebuffer->width / 2u + 12u,
              dock_y + 9u, 24u, 24u, white);
    fill_rect(framebuffer, framebuffer->width / 2u + 52u,
              dock_y + 9u, 24u, 24u, white);

    status = dak_desktop_window_at(
        &desktop_core, &shell_principal, 0u, &window
    );
    if (status != DAK_DESKTOP_OK || window.id != mora_window_id) return 0;
    draw_window(framebuffer, &window, white, accent, black, panel);

    draw_text(framebuffer, 24u, framebuffer->height - 14u,
              "MORA KERNEL SHELL", accent, 1u);
    return 1;
}
