#include "shell_layout.h"

#define DAK_SHELL_MIN_WIDTH 320u
#define DAK_SHELL_MAX_WIDTH 16384u
#define DAK_SHELL_MIN_HEIGHT 240u
#define DAK_SHELL_MAX_HEIGHT 16384u

int dak_shell_layout_resolve(
    unsigned int viewport_width,
    unsigned int viewport_height,
    int request_inspector,
    int reduce_motion,
    int high_contrast,
    DakShellLayout *layout)
{
    DakShellLayout resolved;

    if (layout == 0 ||
        viewport_width < DAK_SHELL_MIN_WIDTH ||
        viewport_width > DAK_SHELL_MAX_WIDTH ||
        viewport_height < DAK_SHELL_MIN_HEIGHT ||
        viewport_height > DAK_SHELL_MAX_HEIGHT ||
        (request_inspector != 0 && request_inspector != 1) ||
        (reduce_motion != 0 && reduce_motion != 1) ||
        (high_contrast != 0 && high_contrast != 1)) {
        return 0;
    }

    resolved.viewport_width = viewport_width;
    resolved.viewport_height = viewport_height;
    resolved.title_bar_height = 56u;
    resolved.sidebar_width = 0u;
    resolved.inspector_width = 0u;
    resolved.bottom_navigation_height = 0u;
    resolved.content_width = viewport_width;
    resolved.motion_duration_ms = reduce_motion ? 0u : 120u;
    resolved.breakpoint = DAK_SHELL_NARROW;
    resolved.compact_navigation = 1;
    resolved.inspector_visible = 0;
    resolved.high_contrast = high_contrast;

    if (viewport_width <= 760u) {
        resolved.title_bar_height = 48u;
        resolved.bottom_navigation_height = 56u;
        if (!reduce_motion) resolved.motion_duration_ms = 80u;
    } else if (viewport_width <= 1280u) {
        resolved.breakpoint = DAK_SHELL_MEDIUM;
        resolved.compact_navigation = 0;
        resolved.sidebar_width = 208u;
    } else {
        resolved.breakpoint = DAK_SHELL_WIDE;
        resolved.compact_navigation = 0;
        resolved.sidebar_width = 240u;
        if (request_inspector && viewport_width >= 1440u) {
            resolved.inspector_width = 300u;
            resolved.inspector_visible = 1;
        }
    }

    if (resolved.sidebar_width + resolved.inspector_width >= viewport_width ||
        viewport_width - resolved.sidebar_width - resolved.inspector_width < 240u) {
        return 0;
    }

    resolved.content_width = viewport_width - resolved.sidebar_width - resolved.inspector_width;
    *layout = resolved;
    return 1;
}
