#ifndef PYTYLIKI_WORKSPACE_LAYOUT_H
#define PYTYLIKI_WORKSPACE_LAYOUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pl_workspace_layout {
    uint32_t navigation_width;
    uint32_t workspace_width;
    uint32_t inspector_width;
    unsigned navigation_visible;
    unsigned inspector_visible;
} pl_workspace_layout;

/* Calculate safe initial panel widths for the three-zone native shell.
 * Returns 0 on success, -1 for a null output or an unusably narrow viewport.
 */
int pl_workspace_layout_compute(uint32_t viewport_width,
                                pl_workspace_layout *layout);

#ifdef __cplusplus
}
#endif

#endif
