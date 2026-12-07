#ifndef DAK_FRAMEBUFFER_CONSOLE_H
#define DAK_FRAMEBUFFER_CONSOLE_H

#include "text_console.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_framebuffer_console_status {
    DAK_FRAMEBUFFER_CONSOLE_OK = 0,
    DAK_FRAMEBUFFER_CONSOLE_INVALID_ARGUMENT = 1,
    DAK_FRAMEBUFFER_CONSOLE_INVALID_GEOMETRY = 2,
    DAK_FRAMEBUFFER_CONSOLE_BUFFER_TOO_SMALL = 3
} dak_framebuffer_console_status;

/* Render VGA-compatible 80x25 cells into a caller-owned 32-bit ARGB buffer. */
dak_framebuffer_console_status dak_framebuffer_console_render_argb32(
    const dak_text_console *console, uint32_t *pixels, size_t mapped_bytes,
    uint32_t width, uint32_t height, uint32_t pitch_bytes);

const char *dak_framebuffer_console_status_name(
    dak_framebuffer_console_status status);

#ifdef __cplusplus
}
#endif

#endif
