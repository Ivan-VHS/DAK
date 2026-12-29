#include "ui_ux_policy.h"

#include <assert.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
#include "../src/mora_theme.h"
#endif

int main(void) {
    assert(pl_ui_contrast_ratio_rgb(255,255,255,10,30,70) >= 7.0);
    assert(pl_ui_contrast_ratio_rgb(255,255,255,0,57,166) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(128,128,128,255,255,255) < 4.5);
    assert(pl_ui_text_contrast_meets(255,255,255,0,57,166,0));
    assert(pl_ui_text_contrast_meets(128,128,128,255,255,255,1));
    assert(!pl_ui_text_contrast_meets(128,128,128,255,255,255,0));

    /* Teal Industrial pairings: readable text and dark ink on the primary. */
    assert(pl_ui_contrast_ratio_rgb(215,217,206,19,80,91) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(4,4,4,17,157,164) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(4,4,4,215,217,206) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(19,80,91,215,217,206) >= 4.5);

    /* Diagnostic/status colors retain their existing domain semantics. */
    assert(pl_ui_contrast_ratio_rgb(255,119,119,16,16,16) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(110,218,163,16,16,16) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(255,215,0,16,16,16) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(121,184,255,16,16,16) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(45,33,27,251,248,241) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(110,90,78,251,248,241) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(255,255,255,150,56,47) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(55,98,71,251,248,241) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(129,92,46,251,248,241) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(53,94,112,251,248,241) >= 4.5);

    assert(pl_ui_preferred_target_px() == 44u);
    assert(pl_ui_clamp_font_size(14) == 14);
    assert(pl_ui_clamp_font_size(5) == 10);
    assert(pl_ui_clamp_font_size(50) == 20);
    assert(isfinite(pl_ui_contrast_ratio_rgb(0,0,0,0,0,0)));
#ifdef _WIN32
    /* Source-compatible MORA roles now resolve to the Teal Industrial set. */
    assert(MORA_IMPERIAL_TONIC == MORA_IMPERIAL_PAGE);
    assert(MORA_IMPERIAL_MEDIANT == MORA_IMPERIAL_SECONDARY);
    assert(MORA_IMPERIAL_DOMINANT == MORA_IMPERIAL_BRAND);
    assert(MORA_IMPERIAL_ON_DOMINANT == MORA_IMPERIAL_ON_BRAND);
    assert(MORA_IMPERIAL_PAGE != MORA_LIGHT_PAGE);
    assert(MORA_IMPERIAL_HEADER != MORA_LIGHT_HEADER);
    assert(MORA_IMPERIAL_SURFACE != MORA_LIGHT_SURFACE);
    assert(MORA_IMPERIAL_BRAND != MORA_LIGHT_BRAND);
    assert(MORA_IMPERIAL_ERROR != MORA_LIGHT_ERROR);
    assert(MORA_IMPERIAL_PAGE == RGB(4,4,4));
    assert(MORA_IMPERIAL_SURFACE == RGB(19,80,91));
    assert(MORA_IMPERIAL_TEXT == RGB(215,217,206));
    assert(MORA_IMPERIAL_BRAND == RGB(17,157,164));
    assert(MORA_IMPERIAL_BRAND_HOVER == RGB(12,116,137));
    assert(MORA_IMPERIAL_ON_BRAND == RGB(4,4,4));
    assert(MORA_IMPERIAL_GLASS == RGB(8,28,32));
    assert(MORA_IMPERIAL_GLASS_ELEVATED == RGB(19,80,91));
    assert(MORA_IMPERIAL_BORDER == RGB(12,116,137));
    assert(MORA_LIGHT_PAGE == RGB(215,217,206));
    assert(MORA_LIGHT_BRAND == RGB(19,80,91));
    assert(MORA_LIGHT_ON_BRAND == RGB(215,217,206));
    assert(MORA_AMBER_PAGE == MORA_IMPERIAL_PAGE);
    assert(MORA_DARK_BRAND == MORA_IMPERIAL_BRAND);
    assert(pl_ui_contrast_ratio_rgb(
        GetRValue(MORA_IMPERIAL_TEXT), GetGValue(MORA_IMPERIAL_TEXT), GetBValue(MORA_IMPERIAL_TEXT),
        GetRValue(MORA_IMPERIAL_SURFACE), GetGValue(MORA_IMPERIAL_SURFACE), GetBValue(MORA_IMPERIAL_SURFACE)
    ) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(
        GetRValue(MORA_IMPERIAL_ON_BRAND), GetGValue(MORA_IMPERIAL_ON_BRAND), GetBValue(MORA_IMPERIAL_ON_BRAND),
        GetRValue(MORA_IMPERIAL_BRAND), GetGValue(MORA_IMPERIAL_BRAND), GetBValue(MORA_IMPERIAL_BRAND)
    ) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(
        GetRValue(MORA_LIGHT_TEXT), GetGValue(MORA_LIGHT_TEXT), GetBValue(MORA_LIGHT_TEXT),
        GetRValue(MORA_LIGHT_SURFACE), GetGValue(MORA_LIGHT_SURFACE), GetBValue(MORA_LIGHT_SURFACE)
    ) >= 4.5);
    assert(pl_ui_contrast_ratio_rgb(
        GetRValue(MORA_LIGHT_ON_BRAND), GetGValue(MORA_LIGHT_ON_BRAND), GetBValue(MORA_LIGHT_ON_BRAND),
        GetRValue(MORA_LIGHT_BRAND), GetGValue(MORA_LIGHT_BRAND), GetBValue(MORA_LIGHT_BRAND)
    ) >= 4.5);
#endif
    return 0;
}
