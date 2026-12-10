#include "mora_layout_contract.h"

#include <stddef.h>

static uint32_t content_width(uint32_t width_px, uint32_t margin_px)
{
    const uint32_t horizontal_margins = margin_px * UINT32_C(2);
    const uint32_t available = width_px - horizontal_margins;

    return available < DAK_MORA_LAYOUT_MAX_CONTENT_WIDTH_PX
        ? available : DAK_MORA_LAYOUT_MAX_CONTENT_WIDTH_PX;
}

dak_mora_layout_result dak_mora_layout_resolve_v1(
    uint32_t width_px,
    uint32_t height_px,
    uint32_t scale_milli,
    uint32_t accessibility_scale_milli,
    dak_mora_layout_profile_v1 *profile)
{
    dak_mora_layout_profile_v1 resolved = {0};

    if (profile == NULL) {
        return DAK_MORA_LAYOUT_ERROR_ARGUMENT;
    }

    if (width_px < DAK_MORA_LAYOUT_MIN_WIDTH_PX
        || width_px > DAK_MORA_LAYOUT_MAX_DIMENSION_PX
        || height_px < DAK_MORA_LAYOUT_MIN_HEIGHT_PX
        || height_px > DAK_MORA_LAYOUT_MAX_DIMENSION_PX) {
        return DAK_MORA_LAYOUT_ERROR_BOUNDS;
    }

    if (scale_milli < UINT32_C(750) || scale_milli > UINT32_C(4000)
        || accessibility_scale_milli < UINT32_C(750)
        || accessibility_scale_milli > UINT32_C(3000)) {
        return DAK_MORA_LAYOUT_ERROR_SCALE;
    }

    if (width_px < UINT32_C(720)) {
        resolved.layout_class = DAK_MORA_LAYOUT_COMPACT;
        resolved.app_columns = UINT32_C(1);
        resolved.navigation_mode = DAK_MORA_NAV_DRAWER;
        resolved.dock_mode = DAK_MORA_DOCK_SCROLL;
        resolved.safe_margin_px = UINT32_C(16);
        resolved.gap_px = UINT32_C(12);
        resolved.reduce_background_effects = UINT32_C(1);
    } else if (width_px < UINT32_C(1280)) {
        resolved.layout_class = DAK_MORA_LAYOUT_MEDIUM;
        resolved.app_columns = UINT32_C(2);
        resolved.navigation_mode = DAK_MORA_NAV_RAIL;
        resolved.dock_mode = DAK_MORA_DOCK_COMPACT;
        resolved.safe_margin_px = UINT32_C(24);
        resolved.gap_px = UINT32_C(16);
    } else if (width_px < UINT32_C(1920)) {
        resolved.layout_class = DAK_MORA_LAYOUT_WIDE;
        resolved.app_columns = UINT32_C(3);
        resolved.navigation_mode = DAK_MORA_NAV_RAIL;
        resolved.dock_mode = DAK_MORA_DOCK_FULL;
        resolved.safe_margin_px = UINT32_C(32);
        resolved.gap_px = UINT32_C(18);
    } else {
        resolved.layout_class = DAK_MORA_LAYOUT_ULTRAWIDE;
        resolved.app_columns = UINT32_C(4);
        resolved.navigation_mode = DAK_MORA_NAV_FULL;
        resolved.dock_mode = DAK_MORA_DOCK_FULL;
        resolved.safe_margin_px = UINT32_C(40);
        resolved.gap_px = UINT32_C(20);
    }

    if (accessibility_scale_milli >= UINT32_C(1500) && resolved.app_columns > UINT32_C(1)) {
        --resolved.app_columns;
        resolved.reduce_background_effects = UINT32_C(1);
    }
    if (accessibility_scale_milli >= UINT32_C(2200) && resolved.app_columns > UINT32_C(1)) {
        --resolved.app_columns;
    }

    resolved.show_context_rail =
        (width_px >= UINT32_C(1280) && height_px >= UINT32_C(600)) ? UINT32_C(1) : UINT32_C(0);

    if (height_px < UINT32_C(600)) {
        if (resolved.layout_class != DAK_MORA_LAYOUT_COMPACT) {
            resolved.dock_mode = DAK_MORA_DOCK_COMPACT;
        }
        resolved.reduce_background_effects = UINT32_C(1);
    }

    resolved.content_max_width_px = content_width(width_px, resolved.safe_margin_px);
    resolved.struct_size = (uint32_t)sizeof(resolved);
    *profile = resolved;
    return DAK_MORA_LAYOUT_OK;
}
