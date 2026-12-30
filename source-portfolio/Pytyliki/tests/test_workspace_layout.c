#include "workspace_layout.h"

#include <assert.h>
#include <stdint.h>

int main(void)
{
    pl_workspace_layout layout;

    assert(pl_workspace_layout_compute(1440u, &layout) == 0);
    assert(layout.navigation_visible == 1u);
    assert(layout.inspector_visible == 1u);
    assert(layout.navigation_width == 224u);
    assert(layout.inspector_width == 256u);
    assert(layout.workspace_width == 960u);

    assert(pl_workspace_layout_compute(1000u, &layout) == 0);
    assert(layout.navigation_visible == 1u);
    assert(layout.inspector_visible == 1u);
    assert(layout.workspace_width == 520u);

    assert(pl_workspace_layout_compute(900u, &layout) == 0);
    assert(layout.navigation_visible == 1u);
    assert(layout.inspector_visible == 0u);
    assert(layout.navigation_width == 188u);
    assert(layout.workspace_width == 712u);

    assert(pl_workspace_layout_compute(708u, &layout) == 0);
    assert(layout.navigation_visible == 1u);
    assert(layout.inspector_visible == 0u);
    assert(layout.workspace_width == 520u);

    assert(pl_workspace_layout_compute(640u, &layout) == 0);
    assert(layout.navigation_visible == 0u);
    assert(layout.inspector_visible == 0u);
    assert(layout.workspace_width == 640u);

    assert(pl_workspace_layout_compute(519u, &layout) == -1);
    assert(pl_workspace_layout_compute(1440u, NULL) == -1);
    return 0;
}
