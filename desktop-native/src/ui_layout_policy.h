#ifndef DAK_UI_LAYOUT_POLICY_H
#define DAK_UI_LAYOUT_POLICY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Resolve the application-card grid in logical viewport pixels.
 * Explicit continuum values (1..6) remain authoritative; unknown values
 * fall back to a width-based layout that keeps cards comfortably readable.
 */
uint32_t dak_ui_resolve_grid_columns(uint32_t requested_columns,
                                     uint32_t viewport_width_px);

#ifdef __cplusplus
}
#endif

#endif
