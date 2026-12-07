#include "framebuffer_console.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <string.h>

#define TEST_WIDTH 481u
#define TEST_HEIGHT 201u
#define TEST_PITCH_PIXELS 512u

static void test_render_vga_cells_to_argb32(void)
{
    dak_text_console console = {0};
    uint32_t pixels[TEST_PITCH_PIXELS * TEST_HEIGHT];
    memset(pixels, 0x5a, sizeof(pixels));
    assert(dak_text_console_init(&console, DAK_TEXT_LIGHT_GREEN, DAK_TEXT_BLACK) == DAK_TEXT_CONSOLE_OK);
    assert(dak_text_console_write(&console, "A1", 2u) == DAK_TEXT_CONSOLE_OK);
    assert(dak_framebuffer_console_render_argb32(
        &console, pixels, sizeof(pixels), TEST_WIDTH, TEST_HEIGHT,
        TEST_PITCH_PIXELS * 4u) == DAK_FRAMEBUFFER_CONSOLE_OK);
    assert(pixels[0u] == UINT32_C(0xff000000));
    assert(pixels[1u] == UINT32_C(0xff55ff55));
    assert(pixels[TEST_WIDTH - 1u] == UINT32_C(0xff000000));
    assert(pixels[(size_t)(TEST_HEIGHT - 1u) * TEST_PITCH_PIXELS] == UINT32_C(0xff000000));
    assert(pixels[TEST_PITCH_PIXELS - 1u] == UINT32_C(0x5a5a5a5a));
    assert(pixels[(size_t)TEST_PITCH_PIXELS * TEST_HEIGHT - 1u] == UINT32_C(0x5a5a5a5a));
}

static void test_rejects_invalid_inputs_before_writing(void)
{
    dak_text_console console = {0};
    uint32_t pixels[TEST_WIDTH * TEST_HEIGHT];
    const uint32_t sentinel = UINT32_C(0x12345678);
    size_t index;
    assert(dak_text_console_init(&console, 7u, 0u) == DAK_TEXT_CONSOLE_OK);
    for (index = 0u; index < sizeof(pixels) / sizeof(pixels[0]); ++index) pixels[index] = sentinel;
    assert(dak_framebuffer_console_render_argb32(
        NULL, pixels, sizeof(pixels), TEST_WIDTH, TEST_HEIGHT, TEST_WIDTH * 4u) ==
        DAK_FRAMEBUFFER_CONSOLE_INVALID_ARGUMENT);
    assert(dak_framebuffer_console_render_argb32(
        &console, NULL, sizeof(pixels), TEST_WIDTH, TEST_HEIGHT, TEST_WIDTH * 4u) ==
        DAK_FRAMEBUFFER_CONSOLE_INVALID_ARGUMENT);
    assert(dak_framebuffer_console_render_argb32(
        &console, pixels, sizeof(pixels), TEST_WIDTH - 2u, TEST_HEIGHT, TEST_WIDTH * 4u) ==
        DAK_FRAMEBUFFER_CONSOLE_INVALID_GEOMETRY);
    assert(dak_framebuffer_console_render_argb32(
        &console, pixels, sizeof(pixels), TEST_WIDTH, TEST_HEIGHT, TEST_WIDTH * 4u - 1u) ==
        DAK_FRAMEBUFFER_CONSOLE_INVALID_GEOMETRY);
    assert(dak_framebuffer_console_render_argb32(
        &console, pixels, sizeof(pixels) - 1u, TEST_WIDTH, TEST_HEIGHT, TEST_WIDTH * 4u) ==
        DAK_FRAMEBUFFER_CONSOLE_BUFFER_TOO_SMALL);
    assert(pixels[0u] == sentinel);
}

static void test_uninitialized_console_is_rejected(void)
{
    dak_text_console console = {0};
    uint32_t pixels[TEST_WIDTH * TEST_HEIGHT];
    memset(pixels, 0, sizeof(pixels));
    assert(dak_framebuffer_console_render_argb32(
        &console, pixels, sizeof(pixels), TEST_WIDTH, TEST_HEIGHT, TEST_WIDTH * 4u) ==
        DAK_FRAMEBUFFER_CONSOLE_INVALID_ARGUMENT);
}

int main(void)
{
    test_render_vga_cells_to_argb32();
    test_rejects_invalid_inputs_before_writing();
    test_uninitialized_console_is_rejected();
    return 0;
}
