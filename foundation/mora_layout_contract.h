#ifndef DAK_MORA_LAYOUT_CONTRACT_H
#define DAK_MORA_LAYOUT_CONTRACT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MORA_LAYOUT_MIN_WIDTH_PX UINT32_C(320)
#define DAK_MORA_LAYOUT_MAX_DIMENSION_PX UINT32_C(16384)
#define DAK_MORA_LAYOUT_MIN_HEIGHT_PX UINT32_C(240)
#define DAK_MORA_LAYOUT_MAX_CONTENT_WIDTH_PX UINT32_C(1480)

typedef enum dak_mora_layout_result {
    DAK_MORA_LAYOUT_OK = 0U,
    DAK_MORA_LAYOUT_ERROR_ARGUMENT = 1U,
    DAK_MORA_LAYOUT_ERROR_BOUNDS = 2U,
    DAK_MORA_LAYOUT_ERROR_SCALE = 3U
} dak_mora_layout_result;

typedef enum dak_mora_layout_class {
    DAK_MORA_LAYOUT_COMPACT = 0U,
    DAK_MORA_LAYOUT_MEDIUM = 1U,
    DAK_MORA_LAYOUT_WIDE = 2U,
    DAK_MORA_LAYOUT_ULTRAWIDE = 3U
} dak_mora_layout_class;

typedef enum dak_mora_navigation_mode {
    DAK_MORA_NAV_DRAWER = 0U,
    DAK_MORA_NAV_RAIL = 1U,
    DAK_MORA_NAV_FULL = 2U
} dak_mora_navigation_mode;

typedef enum dak_mora_dock_mode {
    DAK_MORA_DOCK_SCROLL = 0U,
    DAK_MORA_DOCK_COMPACT = 1U,
    DAK_MORA_DOCK_FULL = 2U
} dak_mora_dock_mode;

typedef struct dak_mora_layout_profile_v1 {
    uint32_t struct_size;
    uint32_t layout_class;
    uint32_t app_columns;
    uint32_t navigation_mode;
    uint32_t show_context_rail;
    uint32_t dock_mode;
    uint32_t safe_margin_px;
    uint32_t gap_px;
    uint32_t content_max_width_px;
    uint32_t reduce_background_effects;
} dak_mora_layout_profile_v1;

/*
 * Resolve a deterministic desktop composition from logical viewport dimensions.
 * scale_milli is device scale (1000 = 1.0); accessibility_scale_milli is text/UI
 * enlargement (1000 = 100%). The function only computes presentation policy.
 */
dak_mora_layout_result dak_mora_layout_resolve_v1(
    uint32_t width_px,
    uint32_t height_px,
    uint32_t scale_milli,
    uint32_t accessibility_scale_milli,
    dak_mora_layout_profile_v1 *profile);

#ifdef __cplusplus
}
#endif

#endif
