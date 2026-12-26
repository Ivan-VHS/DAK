#include "desktop_palette.h"

/* Native DAK desktop palette — synchronized with mora/theme.json and
 * design-system/product-palette.v2.json. Presentation only; no kernel policy. */
static const dak_desktop_palette kDefaultPalette = {
    "#080A0C", /* window_background */
    "#11161A", /* panel_background */
    "#1B2226", /* raised_background */
    "#F4F6F3", /* foreground */
    "#D8DFDA", /* secondary_foreground */
    "#A2ABA4", /* muted_foreground */
    "#414B4D", /* border */
    "#FFD84D", /* accent */
    "#FFE78A", /* accent_hover */
    "#080A0C", /* accent_foreground */
    "#C86D60", /* danger */
    "#3D3518"  /* selection */
};

const dak_desktop_palette *dak_desktop_default_palette(void)
{
    return &kDefaultPalette;
}
