#ifndef DAK_MORA_VISUAL_PROFILE_H
#define DAK_MORA_VISUAL_PROFILE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MORA_VISUAL_PROFILE_ABI 1u
#define DAK_MORA_VISUAL_PROFILE_ID_2027 UINT32_C(0x4D323037)
#define DAK_MORA_VISUAL_PROFILE_SPACING_COUNT 7u

typedef enum DakMoraThemeMode {
    DAK_MORA_THEME_MODE_DARK = 1,
    DAK_MORA_THEME_MODE_LIGHT = 2
} DakMoraThemeMode;

/*
 * Freestanding C11 visual contract shared by the DAK boot surface,
 * native compositor clients and native applications. Colors are 0xRRGGBB.
 * This structure describes appearance; it grants no display or device rights.
 */
typedef struct DakMoraVisualProfile {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t profile_id;
    uint32_t mode;

    uint32_t canvas;
    uint32_t page;
    uint32_t surface;
    uint32_t elevated;
    uint32_t raised;

    uint32_t text;
    uint32_t secondary;
    uint32_t muted;
    uint32_t border;

    uint32_t accent;
    uint32_t on_accent;
    uint32_t accent_strong;
    uint32_t accent_hover;
    uint32_t selection;
    uint32_t focus;

    uint32_t success;
    uint32_t warning;
    uint32_t danger;
    uint32_t info;

    uint16_t spacing_px[DAK_MORA_VISUAL_PROFILE_SPACING_COUNT];
    uint16_t minimum_target_px;
    uint16_t top_bar_height_px;
    uint16_t dock_height_px;
    uint16_t sidebar_width_px;
    uint16_t widget_rail_width_px;
    uint16_t panel_radius_px;
    uint16_t window_radius_px;
    uint16_t control_radius_px;

    uint16_t motion_fast_ms;
    uint16_t motion_standard_ms;
    uint16_t motion_spatial_ms;
    uint16_t reduced_motion_ms;

    uint8_t max_elevation_levels;
    uint8_t glass_layers;
    uint8_t top_highlight_percent;
    uint8_t shadow_opacity_percent;
} DakMoraVisualProfile;

/* Immutable, process-lifetime snapshots; no allocation or runtime dependency. */
const DakMoraVisualProfile *dak_mora_visual_profile_2027_dark(void);
const DakMoraVisualProfile *dak_mora_visual_profile_2027_light(void);
const DakMoraVisualProfile *dak_mora_visual_profile_default(void);

/* Zero means valid; nonzero is a bitmask of malformed ABI, tokens or geometry. */
uint32_t dak_mora_visual_profile_validate(const DakMoraVisualProfile *profile);

/* Integer-only RGB interpolation. Values above 100 or invalid RGB input return zero. */
uint32_t dak_mora_visual_blend(uint32_t from, uint32_t to, uint8_t weight_percent);

#ifdef __cplusplus
}
#endif

#endif
