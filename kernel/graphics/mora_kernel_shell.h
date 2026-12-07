#ifndef DAK_MORA_KERNEL_SHELL_H
#define DAK_MORA_KERNEL_SHELL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MORA_KERNEL_MAX_WIDTH 1280u
#define DAK_MORA_KERNEL_MAX_HEIGHT 720u
#define DAK_MORA_KERNEL_MAX_STRIDE_PIXELS 2048u
#define DAK_MORA_KERNEL_MIN_WIDTH 640u
#define DAK_MORA_KERNEL_MIN_HEIGHT 480u

typedef enum dak_mora_kernel_render_status {
    DAK_MORA_KERNEL_RENDER_OK = 0,
    DAK_MORA_KERNEL_RENDER_INVALID_ARGUMENT = 1,
    DAK_MORA_KERNEL_RENDER_INVALID_DIMENSIONS = 2,
    DAK_MORA_KERNEL_RENDER_BUFFER_TOO_SMALL = 3,
    DAK_MORA_KERNEL_RENDER_ADDRESS_OVERFLOW = 4
} dak_mora_kernel_render_status;

/*
 * Draw the first kernel-owned MORA desktop scene into caller-owned ARGB8888
 * memory. The routine is freestanding: no heap, host GUI, browser, or libc.
 * The scene is a boot presentation only; it does not claim input, process,
 * window, application-launch, or user-session services.
 *
 * pixel_capacity is measured in uint32_t pixels. stride_pixels may exceed
 * width; padding pixels are never written. Invalid requests do not modify
 * the destination buffer.
 */
dak_mora_kernel_render_status dak_mora_kernel_shell_render(
    uint32_t *pixels,
    uint64_t pixel_capacity,
    uint32_t width,
    uint32_t height,
    uint32_t stride_pixels
);

const char *dak_mora_kernel_render_status_name(
    dak_mora_kernel_render_status status
);

#ifdef __cplusplus
}
#endif

#endif
