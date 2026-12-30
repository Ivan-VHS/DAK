#include "workspace_layout.h"

#include <stddef.h>
#include <string.h>

#define NAVIGATION_PREFERRED 224u
#define NAVIGATION_COMPACT 188u
#define INSPECTOR_PREFERRED 256u
#define WORKSPACE_MINIMUM 520u
#define FULL_LAYOUT_MINIMUM (NAVIGATION_PREFERRED + INSPECTOR_PREFERRED + WORKSPACE_MINIMUM)
#define NAVIGATION_LAYOUT_MINIMUM (NAVIGATION_COMPACT + WORKSPACE_MINIMUM)

int pl_workspace_layout_compute(uint32_t viewport_width,
                                pl_workspace_layout *layout)
{
    if (layout == NULL || viewport_width < WORKSPACE_MINIMUM) {
        return -1;
    }

    memset(layout, 0, sizeof(*layout));
    if (viewport_width >= FULL_LAYOUT_MINIMUM) {
        layout->navigation_width = NAVIGATION_PREFERRED;
        layout->inspector_width = INSPECTOR_PREFERRED;
        layout->navigation_visible = 1u;
        layout->inspector_visible = 1u;
    } else if (viewport_width >= NAVIGATION_LAYOUT_MINIMUM) {
        layout->navigation_width = NAVIGATION_COMPACT;
        layout->navigation_visible = 1u;
    }

    layout->workspace_width = viewport_width
        - layout->navigation_width
        - layout->inspector_width;
    return layout->workspace_width >= WORKSPACE_MINIMUM ? 0 : -1;
}
