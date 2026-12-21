#ifndef DAK_MORA_THEME_CONTRACT_H
#define DAK_MORA_THEME_CONTRACT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MORA_THEME_MIN_TEXT_CONTRAST 4.5
#define DAK_MORA_THEME_MIN_CONTROL_CONTRAST 3.0
#define DAK_MORA_THEME_MIN_TARGET_PX 44U

typedef struct dak_mora_theme_palette {
    uint32_t surface;
    uint32_t text;
    uint32_t secondary;
    uint32_t muted;
    uint32_t brand;
    uint32_t on_brand;
    uint32_t danger;
    uint32_t on_danger;
    uint32_t success;
    uint32_t warning;
    uint32_t error;
    uint32_t info;
    uint32_t focus;
    uint16_t minimum_target_px;
} dak_mora_theme_palette;

enum dak_mora_theme_issue {
    DAK_MORA_THEME_ISSUE_NONE = 0U,
    DAK_MORA_THEME_ISSUE_NULL_PALETTE = 1U << 0,
    DAK_MORA_THEME_ISSUE_INVALID_COLOR = 1U << 1,
    DAK_MORA_THEME_ISSUE_TEXT_CONTRAST = 1U << 2,
    DAK_MORA_THEME_ISSUE_SECONDARY_CONTRAST = 1U << 3,
    DAK_MORA_THEME_ISSUE_MUTED_CONTRAST = 1U << 4,
    DAK_MORA_THEME_ISSUE_BRAND_CONTRAST = 1U << 5,
    DAK_MORA_THEME_ISSUE_DANGER_CONTRAST = 1U << 6,
    DAK_MORA_THEME_ISSUE_SUCCESS_CONTRAST = 1U << 7,
    DAK_MORA_THEME_ISSUE_WARNING_CONTRAST = 1U << 8,
    DAK_MORA_THEME_ISSUE_ERROR_CONTRAST = 1U << 9,
    DAK_MORA_THEME_ISSUE_INFO_CONTRAST = 1U << 10,
    DAK_MORA_THEME_ISSUE_FOCUS_CONTRAST = 1U << 11,
    DAK_MORA_THEME_ISSUE_TARGET_SIZE = 1U << 12,
    DAK_MORA_THEME_ISSUE_STATUS_COLLISION = 1U << 13
};

/* Immutable, process-lifetime Mora 2027 semantic palettes shared by native adapters. */
const dak_mora_theme_palette *dak_mora_theme_2027_dark_palette(void);
const dak_mora_theme_palette *dak_mora_theme_2027_light_palette(void);

/* Colors use 0xRRGGBB. Invalid values return zero contrast. */
double dak_mora_theme_contrast_ratio(uint32_t foreground, uint32_t background);

/* Returns a bit mask of contract violations; zero means the palette is valid. */
uint32_t dak_mora_theme_validate_palette(const dak_mora_theme_palette *palette);

/* Resolve the logical button extent needed to meet the palette's physical-pixel target. */
int dak_mora_theme_resolve_target_extent(const dak_mora_theme_palette *palette,
                                         uint16_t preferred_logical_px,
                                         uint16_t display_scale_milli,
                                         uint16_t *resolved_logical_px);

#ifdef __cplusplus
}
#endif

#endif
