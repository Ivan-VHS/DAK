#include "desktop_palette.h"

static const dak_desktop_palette kDefaultPalette = {
    "#050505",
    "#101010",
    "#171717",
    "#FFFFFF",
    "#A6A6A6",
    "#343434",
    "#FFD700",
    "#FFE6A3",
    "#080808",
    "#E35D5B",
    "#2B2200"
};

const dak_desktop_palette *dak_desktop_default_palette(void)
{
    return &kDefaultPalette;
}
