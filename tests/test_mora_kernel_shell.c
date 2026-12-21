#include "mora_kernel_shell.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int expect(int condition, const char *message)
{
    if (condition != 0) return 1;
    (void)fprintf(stderr, "FAIL: %s\n", message);
    return 0;
}

static int test_render_and_padding(void)
{
    const uint32_t width = 1280u;
    const uint32_t height = 720u;
    const uint32_t stride = 1296u;
    const uint64_t count = (uint64_t)stride * height;
    uint32_t *pixels = (uint32_t *)malloc((size_t)count * sizeof(uint32_t));
    int ok = 1;
    uint32_t row;

    if (pixels == NULL) return 0;
    for (uint64_t i = 0u; i < count; ++i) pixels[i] = UINT32_C(0xdeadbeef);

    ok &= expect(dak_mora_kernel_shell_render(
        pixels, count, width, height, stride) == DAK_MORA_KERNEL_RENDER_OK,
        "1280x720 scene renders");
    ok &= expect(pixels[0] == UINT32_C(0xff2d211b),
        "top system bar uses the espresso palette");
    ok &= expect(pixels[(size_t)100u * stride + 150u] == UINT32_C(0xff5c4539),
        "central hero surface is rendered");
    ok &= expect(pixels[(size_t)300u * stride + 100u] == UINT32_C(0xfff2eee6),
        "canvas remains visible outside the panels");

    for (row = 0u; row < height; ++row) {
        uint32_t column;
        for (column = width; column < stride; ++column) {
            if (pixels[(size_t)row * stride + column] != UINT32_C(0xdeadbeef)) {
                ok &= expect(0, "stride padding is never written");
                row = height;
                break;
            }
        }
    }
    free(pixels);
    return ok;
}

static int test_compact_render(void)
{
    const uint32_t width = 800u;
    const uint32_t height = 600u;
    const uint32_t stride = 800u;
    const uint64_t count = (uint64_t)stride * height;
    uint32_t *pixels = (uint32_t *)calloc((size_t)count, sizeof(uint32_t));
    int ok;

    if (pixels == NULL) return 0;
    ok = expect(dak_mora_kernel_shell_render(
        pixels, count, width, height, stride) == DAK_MORA_KERNEL_RENDER_OK,
        "800x600 compact scene renders");
    ok &= expect(pixels[0] == UINT32_C(0xff2d211b),
        "compact scene retains the system bar");
    ok &= expect(pixels[(size_t)500u * stride + 400u] != 0u,
        "compact scene draws its dock and content");
    free(pixels);
    return ok;
}

static int test_rejection_is_atomic(void)
{
    uint32_t pixels[64];
    uint32_t before[64];
    int ok = 1;
    size_t i;

    for (i = 0u; i < 64u; ++i) pixels[i] = UINT32_C(0xa5a5a5a5);
    for (i = 0u; i < 64u; ++i) before[i] = pixels[i];

    ok &= expect(dak_mora_kernel_shell_render(
        pixels, 64u, 0u, 480u, 8u) == DAK_MORA_KERNEL_RENDER_INVALID_DIMENSIONS,
        "zero width is rejected");
    ok &= expect(dak_mora_kernel_shell_render(
        pixels, 64u, 640u, 480u, 640u) == DAK_MORA_KERNEL_RENDER_BUFFER_TOO_SMALL,
        "short buffer is rejected");
    ok &= expect(dak_mora_kernel_shell_render(
        pixels, 64u, 640u, 480u, 639u) == DAK_MORA_KERNEL_RENDER_INVALID_DIMENSIONS,
        "short stride is rejected");
    ok &= expect(dak_mora_kernel_shell_render(
        pixels, 64u, 640u, 480u, DAK_MORA_KERNEL_MAX_STRIDE_PIXELS + 1u) ==
        DAK_MORA_KERNEL_RENDER_INVALID_DIMENSIONS,
        "unbounded stride is rejected");
    ok &= expect(dak_mora_kernel_shell_render(
        NULL, 64u, 640u, 480u, 640u) == DAK_MORA_KERNEL_RENDER_INVALID_ARGUMENT,
        "null destination is rejected");

    for (i = 0u; i < 64u; ++i) {
        if (pixels[i] != before[i]) {
            ok &= expect(0, "rejected render leaves destination untouched");
            break;
        }
    }
    return ok;
}

int main(void)
{
    if (!test_render_and_padding() ||
        !test_compact_render() ||
        !test_rejection_is_atomic()) {
        return EXIT_FAILURE;
    }
    (void)puts("Mora kernel shell tests passed");
    return EXIT_SUCCESS;
}
