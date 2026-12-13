#ifndef DAK_SHELL_LAYOUT_H
#define DAK_SHELL_LAYOUT_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DAK_SHELL_NARROW = 0,
    DAK_SHELL_MEDIUM = 1,
    DAK_SHELL_WIDE = 2
} DakShellBreakpoint;

typedef struct {
    unsigned int viewport_width;
    unsigned int viewport_height;
    unsigned int title_bar_height;
    unsigned int sidebar_width;
    unsigned int inspector_width;
    unsigned int bottom_navigation_height;
    unsigned int content_width;
    unsigned int motion_duration_ms;
    DakShellBreakpoint breakpoint;
    int compact_navigation;
    int inspector_visible;
    int high_contrast;
} DakShellLayout;

/* Resolve logical layout metrics. The caller owns rendering and native input. */
int dak_shell_layout_resolve(
    unsigned int viewport_width,
    unsigned int viewport_height,
    int request_inspector,
    int reduce_motion,
    int high_contrast,
    DakShellLayout *layout
);

#ifdef __cplusplus
}
#endif

#endif
