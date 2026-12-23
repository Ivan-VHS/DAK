#include "desktop_palette.h"

static const dak_desktop_palette kDefaultPalette = {
    "#050505",
    "#141414",
    "#1F1F1F",
    "#F7F7F5",
    "#A8A8A8",
    "#363636",
    "#FFE600",
    "#E8D000",
    "#090909",
    "#E47772",
    "#3A3200"
};

const dak_desktop_palette *dak_desktop_default_palette(void)
{
    return &kDefaultPalette;
}
