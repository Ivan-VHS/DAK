#include "ui_ux_policy.h"

#include <assert.h>
#include <math.h>

int main(void) {
    /* Exercise generic contrast math independently of any product palette. */
    assert(pl_ui_contrast_ratio_rgb(255,255,255,0,0,0) >= 21.0);
    assert(pl_ui_contrast_ratio_rgb(128,128,128,255,255,255) < 4.5);
    assert(pl_ui_text_contrast_meets(255,255,255,0,0,0,0));
    assert(pl_ui_text_contrast_meets(0,0,0,255,255,255,0));
    assert(pl_ui_text_contrast_meets(128,128,128,255,255,255,1));
    assert(!pl_ui_text_contrast_meets(128,128,128,255,255,255,0));
    assert(pl_ui_preferred_target_px() == 44u);
    assert(pl_ui_clamp_font_size(14) == 14);
    assert(pl_ui_clamp_font_size(5) == 10);
    assert(pl_ui_clamp_font_size(50) == 20);
    assert(isfinite(pl_ui_contrast_ratio_rgb(0,0,0,0,0,0)));
    return 0;
}
