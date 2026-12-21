#include "shell_layout.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    DakShellLayout layout = {0};

    assert(dak_shell_layout_resolve(720u, 900u, 1, 0, 0, &layout));
    assert(layout.breakpoint == DAK_SHELL_NARROW);
    assert(layout.compact_navigation == 1);
    assert(layout.bottom_navigation_height == 56u);
    assert(layout.sidebar_width == 0u && layout.inspector_visible == 0);
    assert(layout.content_width == 720u);
    assert(layout.motion_duration_ms == 80u);

    assert(dak_shell_layout_resolve(1024u, 768u, 1, 0, 1, &layout));
    assert(layout.breakpoint == DAK_SHELL_MEDIUM);
    assert(layout.sidebar_width == 208u && layout.inspector_width == 0u);
    assert(layout.content_width == 816u);
    assert(layout.high_contrast == 1);

    assert(dak_shell_layout_resolve(1600u, 900u, 1, 0, 0, &layout));
    assert(layout.breakpoint == DAK_SHELL_WIDE);
    assert(layout.sidebar_width == 240u && layout.inspector_width == 300u);
    assert(layout.inspector_visible == 1 && layout.content_width == 1060u);

    assert(dak_shell_layout_resolve(1600u, 900u, 0, 1, 0, &layout));
    assert(layout.inspector_visible == 0 && layout.motion_duration_ms == 0u);

    {
        const unsigned int content_width = layout.content_width;
        assert(!dak_shell_layout_resolve(319u, 900u, 0, 0, 0, &layout));
        assert(layout.content_width == content_width);
        assert(!dak_shell_layout_resolve(1600u, 900u, 2, 0, 0, &layout));
        assert(layout.content_width == content_width);
        assert(!dak_shell_layout_resolve(1600u, 900u, 0, 0, 3, &layout));
        assert(layout.content_width == content_width);
        assert(!dak_shell_layout_resolve(1600u, 900u, 0, 0, 0, 0));
    }

    puts("DAK_SHELL_LAYOUT:PASS");
    return 0;
}
