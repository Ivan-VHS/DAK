#include "mora_layout_contract.h"

#include <assert.h>
#include <stddef.h>

static dak_mora_layout_profile_v1 resolve(
    uint32_t width,
    uint32_t height,
    uint32_t scale,
    uint32_t accessibility)
{
    dak_mora_layout_profile_v1 profile = {0};
    assert(dak_mora_layout_resolve_v1(width, height, scale, accessibility, &profile)
        == DAK_MORA_LAYOUT_OK);
    return profile;
}

int main(void)
{
    dak_mora_layout_profile_v1 profile = {0};

    assert(dak_mora_layout_resolve_v1(1280U, 720U, 1000U, 1000U, NULL)
        == DAK_MORA_LAYOUT_ERROR_ARGUMENT);
    assert(dak_mora_layout_resolve_v1(319U, 720U, 1000U, 1000U, &profile)
        == DAK_MORA_LAYOUT_ERROR_BOUNDS);
    assert(dak_mora_layout_resolve_v1(1280U, 200U, 1000U, 1000U, &profile)
        == DAK_MORA_LAYOUT_ERROR_BOUNDS);
    assert(dak_mora_layout_resolve_v1(1280U, 720U, 749U, 1000U, &profile)
        == DAK_MORA_LAYOUT_ERROR_SCALE);
    assert(dak_mora_layout_resolve_v1(1280U, 720U, 1000U, 3001U, &profile)
        == DAK_MORA_LAYOUT_ERROR_SCALE);

    profile = resolve(600U, 520U, 1000U, 1000U);
    assert(profile.layout_class == DAK_MORA_LAYOUT_COMPACT);
    assert(profile.app_columns == 1U);
    assert(profile.navigation_mode == DAK_MORA_NAV_DRAWER);
    assert(profile.show_context_rail == 0U);
    assert(profile.dock_mode == DAK_MORA_DOCK_SCROLL);
    assert(profile.safe_margin_px == 16U);
    assert(profile.content_max_width_px == 568U);
    assert(profile.reduce_background_effects == 1U);

    profile = resolve(1024U, 768U, 1250U, 1000U);
    assert(profile.layout_class == DAK_MORA_LAYOUT_MEDIUM);
    assert(profile.app_columns == 2U);
    assert(profile.navigation_mode == DAK_MORA_NAV_RAIL);
    assert(profile.show_context_rail == 0U);
    assert(profile.dock_mode == DAK_MORA_DOCK_COMPACT);
    assert(profile.safe_margin_px == 24U);

    profile = resolve(1600U, 900U, 1000U, 1000U);
    assert(profile.layout_class == DAK_MORA_LAYOUT_WIDE);
    assert(profile.app_columns == 3U);
    assert(profile.show_context_rail == 1U);
    assert(profile.dock_mode == DAK_MORA_DOCK_FULL);
    assert(profile.safe_margin_px == 32U);
    assert(profile.content_max_width_px == DAK_MORA_LAYOUT_MAX_CONTENT_WIDTH_PX);

    profile = resolve(2560U, 1440U, 1000U, 1000U);
    assert(profile.layout_class == DAK_MORA_LAYOUT_ULTRAWIDE);
    assert(profile.app_columns == 4U);
    assert(profile.navigation_mode == DAK_MORA_NAV_FULL);
    assert(profile.show_context_rail == 1U);
    assert(profile.safe_margin_px == 40U);
    assert(profile.content_max_width_px == DAK_MORA_LAYOUT_MAX_CONTENT_WIDTH_PX);

    profile = resolve(2560U, 1440U, 2000U, 2000U);
    assert(profile.app_columns == 2U);
    assert(profile.reduce_background_effects == 1U);

    profile = resolve(1600U, 520U, 1000U, 1000U);
    assert(profile.show_context_rail == 0U);
    assert(profile.dock_mode == DAK_MORA_DOCK_COMPACT);
    assert(profile.reduce_background_effects == 1U);

    return 0;
}
