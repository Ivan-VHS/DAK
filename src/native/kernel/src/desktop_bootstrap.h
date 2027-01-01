#ifndef DAK_DESKTOP_BOOTSTRAP_H
#define DAK_DESKTOP_BOOTSTRAP_H

#include <stdint.h>

typedef struct DakDesktopFramebuffer {
    volatile uint32_t *pixels;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_bytes;
    uint8_t red_mask_size;
    uint8_t red_mask_shift;
    uint8_t green_mask_size;
    uint8_t green_mask_shift;
    uint8_t blue_mask_size;
    uint8_t blue_mask_shift;
} DakDesktopFramebuffer;

/* Initializes the allocation-free kernel desktop state without exposing its ABI. */
int dak_desktop_bootstrap_init(uint32_t width, uint32_t height);

/* Renders a kernel-resident Mora shell over the validated Limine framebuffer. */
int dak_desktop_bootstrap_render(const DakDesktopFramebuffer *framebuffer);

#endif
