#include "desktop_bootstrap.h"

#include "desktop_core.h"

static DakDesktopCore desktop_core;

int duck_desktop_bootstrap_init(uint32_t width, uint32_t height)
{
    const DakDesktopBounds bounds = {0, 0, width, height};

    if (width < 320U || width > 16384U ||
        height < 200U || height > 16384U) {
        return 0;
    }

    return dak_desktop_core_init(
        &desktop_core, 1U, 1U, 4U, &bounds
    ) == DAK_DESKTOP_OK;
}
