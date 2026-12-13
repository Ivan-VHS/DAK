#include "shell_layout.h"

#include <stdio.h>
#include <string.h>

static int expect_layout(int width, int height, int expected_cards)
{
    dak_shell_layout layout = {0};
    if (!dak_shell_layout_resolve(width, height, &layout)) return 0;
    if (layout.card_count != expected_cards || layout.card_width < 64 ||
        layout.panel_width < 64 || layout.panel_height < 52 ||
        layout.content_x + layout.content_width > width - layout.horizontal_margin) {
        return 0;
    }
    return 1;
}

int main(void)
{
    dak_shell_layout sentinel = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    dak_shell_layout before;
    memcpy(&before, &sentinel, sizeof(before));

    if (!expect_layout(800, 520, 2)) return 1;
    if (!expect_layout(959, 720, 2)) return 2;
    if (!expect_layout(960, 720, 3)) return 3;
    if (!expect_layout(1279, 900, 3)) return 4;
    if (!expect_layout(1280, 900, 4)) return 5;
    if (dak_shell_layout_resolve(799, 520, &sentinel)) return 6;
    if (dak_shell_layout_resolve(800, 519, &sentinel)) return 7;
    if (dak_shell_layout_resolve(16385, 900, &sentinel)) return 8;
    if (dak_shell_layout_resolve(800, 16385, &sentinel)) return 9;
    if (dak_shell_layout_resolve(800, 520, NULL)) return 10;
    if (memcmp(&before, &sentinel, sizeof(before)) != 0) return 11;

    puts("DAK native shell layout tests passed.");
    return 0;
}
