#ifndef DAK_DESKTOP_MOTION_H
#define DAK_DESKTOP_MOTION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DESKTOP_MOTION_REDUCED 0x01u
#define DAK_DESKTOP_MOTION_ECO 0x02u
#define DAK_DESKTOP_MOTION_REDUCED_MAX_MS 80u
#define DAK_DESKTOP_MOTION_STANDARD_MAX_MS 380u

/*
 * Bound presentation-only transitions. Reduced Motion and Eco always win
 * over expressive timing; callers must not use this value for work deadlines.
 */
uint32_t dak_desktop_motion_duration_ms(uint32_t requested_ms, uint32_t flags);

#ifdef __cplusplus
}
#endif

#endif
