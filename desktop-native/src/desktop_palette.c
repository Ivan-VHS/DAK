#include "desktop_palette.h"

static const dak_desktop_palette kDefaultPalette = {
    "#E5E3DC",
    "#F5F3ED",
    "#DAD8D1",
    "#0A0A0A",
    "#444444",
    "#0A0A0A",
    "#2452FF",
    "#183FD1",
    "#FFFFFF",
    "#E52337",
    "#DCE4FF"
};

const dak_desktop_palette *dak_desktop_default_palette(void)
{
    return &kDefaultPalette;
}
