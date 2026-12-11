#include "ui_layout_policy.h"

#include <stdio.h>

static int expect_columns(uint32_t requested, uint32_t width, uint32_t expected)
{
    const uint32_t actual = dak_ui_resolve_grid_columns(requested, width);
    if (actual == expected) return 0;
    fprintf(stderr, "requested=%u width=%u expected=%u actual=%u\n",
            requested, width, expected, actual);
    return 1;
}

int main(void)
{
    int failures = 0;

    failures += expect_columns(1u, 1920u, 1u);
    failures += expect_columns(6u, 320u, 6u);
    failures += expect_columns(0u, 480u, 1u);
    failures += expect_columns(0u, 720u, 2u);
    failures += expect_columns(0u, 960u, 3u);
    failures += expect_columns(0u, 1200u, 4u);
    failures += expect_columns(0u, 1480u, 5u);
    failures += expect_columns(7u, 1920u, 6u);

    if (failures != 0) return 1;
    puts("DAK_UI_LAYOUT_POLICY:PASS");
    return 0;
}
