#ifdef NDEBUG
#undef NDEBUG
#endif

#include "desktop_bootstrap.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TEST_WIDTH 640u
#define TEST_HEIGHT 480u

static uint32_t pixels[TEST_WIDTH * TEST_HEIGHT];

static void renderer_paints_the_mora_shell(void) {
    const DakDesktopFramebuffer framebuffer = {
        pixels,
        TEST_WIDTH,
        TEST_HEIGHT,
        TEST_WIDTH * 4u,
        8u, 16u,
        8u, 8u,
        8u, 0u
    };

    memset(pixels, 0, sizeof pixels);
    assert(dak_desktop_bootstrap_init(TEST_WIDTH, TEST_HEIGHT) == 1);
    assert(dak_desktop_bootstrap_render(&framebuffer) == 1);

    /* RGB 12/12/12 panel and #FFD400 Mora accent stripe. */
    assert(pixels[0] == UINT32_C(0x000c0c0c));
    assert(pixels[46u * TEST_WIDTH] == UINT32_C(0x00ffd400));
    assert(pixels[47u * TEST_WIDTH] == UINT32_C(0x00ffd400));

    /* The desktop window model contributes a separate titlebar surface. */
    assert(pixels[60u * TEST_WIDTH + 53u] == UINT32_C(0x00000000));
}

static void rejects_invalid_framebuffer_descriptors(void) {
    DakDesktopFramebuffer framebuffer = {
        pixels, TEST_WIDTH, TEST_HEIGHT, TEST_WIDTH * 4u,
        8u, 16u, 8u, 8u, 8u, 0u
    };

    framebuffer.pitch_bytes = TEST_WIDTH * 2u;
    assert(dak_desktop_bootstrap_render(&framebuffer) == 0);

    framebuffer.pitch_bytes = TEST_WIDTH * 4u;
    framebuffer.width = 319u;
    assert(dak_desktop_bootstrap_render(&framebuffer) == 0);

    framebuffer.width = TEST_WIDTH;
    framebuffer.pitch_bytes = UINT32_C(0xfffffff0);
    assert(dak_desktop_bootstrap_render(&framebuffer) == 0);

    framebuffer.pitch_bytes = TEST_WIDTH * 4u;
    framebuffer.green_mask_size = 0u;
    assert(dak_desktop_bootstrap_render(&framebuffer) == 0);
}

int main(void) {
    renderer_paints_the_mora_shell();
    rejects_invalid_framebuffer_descriptors();
    puts("Mora kernel framebuffer shell tests passed");
    return 0;
}
