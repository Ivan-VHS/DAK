#include "mora_layout_contract.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stddef.h>

int main(void) {
    DakMoraSplitLayout layout = {0.0, 0.0, 0};

    assert(dak_mora_split_layout(1200.0, 320.0, 240.0, 420.0,
                                 560.0, 24.0, 0, &layout));
    assert(layout.panel_width == 320.0);
    assert(layout.content_width == 856.0);
    assert(layout.panel_collapsed == 0);

    assert(dak_mora_split_layout(900.0, 420.0, 240.0, 420.0,
                                 560.0, 24.0, 0, &layout));
    assert(layout.panel_width == 316.0);
    assert(layout.content_width == 560.0);

    assert(dak_mora_split_layout(640.0, 320.0, 240.0, 420.0,
                                 560.0, 24.0, 1, &layout));
    assert(layout.panel_width == 0.0);
    assert(layout.content_width == 640.0);
    assert(layout.panel_collapsed == 1);

    layout.panel_width = 11.0;
    layout.content_width = 22.0;
    layout.panel_collapsed = 0;
    assert(!dak_mora_split_layout(700.0, 320.0, 240.0, 420.0,
                                  560.0, 24.0, 0, &layout));
    assert(layout.panel_width == 11.0);
    assert(layout.content_width == 22.0);
    assert(layout.panel_collapsed == 0);
    assert(!dak_mora_split_layout(500.0, 320.0, 240.0, 420.0,
                                  560.0, 24.0, 1, &layout));
    assert(!dak_mora_split_layout(NAN, 320.0, 240.0, 420.0,
                                  560.0, 24.0, 0, &layout));
    assert(!dak_mora_split_layout(1200.0, 320.0, 500.0, 420.0,
                                  560.0, 24.0, 0, &layout));
    assert(!dak_mora_split_layout(1200.0, 320.0, 240.0, 420.0,
                                  560.0, 24.0, 2, &layout));
    assert(!dak_mora_split_layout(1200.0, 320.0, 240.0, 420.0,
                                  560.0, 24.0, 0, NULL));

    puts("DAK Mora layout contract tests passed.");
    return 0;
}
