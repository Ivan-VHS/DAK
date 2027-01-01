#include "dak_desktop_motion.h"

uint32_t dak_desktop_motion_duration_ms(uint32_t requested_ms, uint32_t flags)
{
    const uint32_t reduced_flags =
        DAK_DESKTOP_MOTION_REDUCED | DAK_DESKTOP_MOTION_ECO;

    if ((flags & reduced_flags) != 0u) {
        return requested_ms < DAK_DESKTOP_MOTION_REDUCED_MAX_MS
            ? requested_ms
            : DAK_DESKTOP_MOTION_REDUCED_MAX_MS;
    }

    return requested_ms < DAK_DESKTOP_MOTION_STANDARD_MAX_MS
        ? requested_ms
        : DAK_DESKTOP_MOTION_STANDARD_MAX_MS;
}
