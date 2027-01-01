#include "mora_theme_contract.h"
#include "mora_visual_profile.h"

#include <assert.h>
#include <math.h>
#include <stddef.h>

static const dak_mora_theme_palette warm_light = {
    .surface = UINT32_C(0xFBF8F1),
    .text = UINT32_C(0x2D211B),
    .secondary = UINT32_C(0x5C4539),
    .muted = UINT32_C(0x6E5A4E),
    .brand = UINT32_C(0x612D22),
    .on_brand = UINT32_C(0xFFFFFF),
    .danger = UINT32_C(0x96382F),
    .on_danger = UINT32_C(0xFFFFFF),
    .success = UINT32_C(0x376247),
    .warning = UINT32_C(0x815C2E),
    .error = UINT32_C(0x96382F),
    .info = UINT32_C(0x355E70),
    .focus = UINT32_C(0x612D22),
    .minimum_target_px = 44U
};

static const dak_mora_theme_palette warm_dark = {
    .surface = UINT32_C(0x3B2C24),
    .text = UINT32_C(0xF5EFE6),
    .secondary = UINT32_C(0xE1DAC8),
    .muted = UINT32_C(0xBFA690),
    .brand = UINT32_C(0xD09A85),
    .on_brand = UINT32_C(0x2D211B),
    .danger = UINT32_C(0xD98176),
    .on_danger = UINT32_C(0x2D211B),
    .success = UINT32_C(0x95B69A),
    .warning = UINT32_C(0xE2B67A),
    .error = UINT32_C(0xD98176),
    .info = UINT32_C(0xA6BFCA),
    .focus = UINT32_C(0xE1DAC8),
    .minimum_target_px = 44U
};

int main(void)
{
    const dak_mora_theme_palette *mora_dark = dak_mora_theme_2027_dark_palette();
    const dak_mora_theme_palette *mora_light = dak_mora_theme_2027_light_palette();
    dak_mora_theme_palette invalid = warm_light;
    uint16_t target_extent = 0U;

    assert(mora_dark != NULL);
    assert(mora_light != NULL);
    assert(dak_mora_theme_validate_palette(mora_dark) == DAK_MORA_THEME_ISSUE_NONE);
    assert(dak_mora_theme_validate_palette(mora_light) == DAK_MORA_THEME_ISSUE_NONE);
    assert(mora_dark->brand == UINT32_C(0xE3B72F));
    assert(mora_light->brand == UINT32_C(0xB78B13));
    assert(mora_dark->surface == dak_mora_visual_profile_2027_dark()->surface);
    assert(mora_dark->text == dak_mora_visual_profile_2027_dark()->text);
    assert(mora_dark->brand == dak_mora_visual_profile_2027_dark()->accent);
    assert(mora_dark->on_brand == dak_mora_visual_profile_2027_dark()->on_accent);
    assert(mora_dark->success == dak_mora_visual_profile_2027_dark()->success);
    assert(mora_dark->warning == dak_mora_visual_profile_2027_dark()->warning);
    assert(mora_dark->danger == dak_mora_visual_profile_2027_dark()->danger);
    assert(mora_dark->info == dak_mora_visual_profile_2027_dark()->info);
    assert(mora_light->surface == dak_mora_visual_profile_2027_light()->surface);
    assert(mora_light->text == dak_mora_visual_profile_2027_light()->text);
    assert(mora_light->brand == dak_mora_visual_profile_2027_light()->accent);
    assert(mora_light->on_brand == dak_mora_visual_profile_2027_light()->on_accent);
    assert(mora_light->success == dak_mora_visual_profile_2027_light()->success);
    assert(mora_light->warning == dak_mora_visual_profile_2027_light()->warning);
    assert(mora_light->danger == dak_mora_visual_profile_2027_light()->danger);
    assert(mora_light->info == dak_mora_visual_profile_2027_light()->info);
    assert(dak_mora_visual_profile_validate(dak_mora_visual_profile_2027_dark()) == 0U);
    assert(dak_mora_visual_profile_validate(dak_mora_visual_profile_2027_light()) == 0U);
    assert(mora_dark->minimum_target_px == 44U);
    assert(mora_light->minimum_target_px == 44U);

    assert(mora_dark != NULL);
    assert(mora_light != NULL);
    assert(dak_mora_theme_validate_palette(mora_dark) == DAK_MORA_THEME_ISSUE_NONE);
    assert(dak_mora_theme_validate_palette(mora_light) == DAK_MORA_THEME_ISSUE_NONE);
    assert(mora_dark->brand == UINT32_C(0xCCA000));
    assert(mora_light->brand == UINT32_C(0xCCA000));
    assert(mora_dark->minimum_target_px == 44U);
    assert(mora_light->minimum_target_px == 44U);

    assert(fabs(dak_mora_theme_contrast_ratio(
        UINT32_C(0x000000), UINT32_C(0xFFFFFF)) - 21.0) < 0.001);
    assert(dak_mora_theme_contrast_ratio(
        UINT32_C(0xFF000000), UINT32_C(0xFFFFFF)) == 0.0);

    assert(dak_mora_theme_validate_palette(&warm_light) == DAK_MORA_THEME_ISSUE_NONE);
    assert(dak_mora_theme_resolve_target_extent(&warm_light, 32U, 1000U, &target_extent));
    assert(target_extent == 44U);
    assert(dak_mora_theme_resolve_target_extent(&warm_light, 32U, 2000U, &target_extent));
    assert(target_extent == 32U);
    assert(dak_mora_theme_resolve_target_extent(&warm_light, 32U, 500U, &target_extent));
    assert(target_extent == 88U);
    target_extent = 7U;
    assert(!dak_mora_theme_resolve_target_extent(&warm_light, 32U, 0U, &target_extent));
    assert(target_extent == 7U);
    assert(!dak_mora_theme_resolve_target_extent(&warm_light, 0U, 1000U, &target_extent));
    assert(target_extent == 7U);
    assert(!dak_mora_theme_resolve_target_extent(NULL, 32U, 1000U, &target_extent));
    assert(target_extent == 7U);
    assert(dak_mora_theme_validate_palette(&warm_dark) == DAK_MORA_THEME_ISSUE_NONE);
    assert(dak_mora_theme_validate_palette(NULL) == DAK_MORA_THEME_ISSUE_NULL_PALETTE);

    invalid.muted = UINT32_C(0xB0AAA4);
    assert((dak_mora_theme_validate_palette(&invalid)
        & DAK_MORA_THEME_ISSUE_MUTED_CONTRAST) != 0U);

    invalid = warm_light;
    invalid.minimum_target_px = 32U;
    assert((dak_mora_theme_validate_palette(&invalid)
        & DAK_MORA_THEME_ISSUE_TARGET_SIZE) != 0U);

    invalid = warm_light;
    invalid.info = invalid.success;
    assert((dak_mora_theme_validate_palette(&invalid)
        & DAK_MORA_THEME_ISSUE_STATUS_COLLISION) != 0U);

    invalid = warm_dark;
    invalid.focus = UINT32_C(0x3B2C24);
    assert((dak_mora_theme_validate_palette(&invalid)
        & DAK_MORA_THEME_ISSUE_FOCUS_CONTRAST) != 0U);


    assert(dak_mora_theme_validate_control("Save", 44.0, 44.0, 1, 1)
        == DAK_MORA_CONTROL_ISSUE_NONE);
    assert((dak_mora_theme_validate_control("", 44.0, 44.0, 1, 1)
        & DAK_MORA_CONTROL_ISSUE_ACCESSIBLE_NAME) != 0U);
    assert((dak_mora_theme_validate_control("Open", 32.0, 44.0, 1, 1)
        & DAK_MORA_CONTROL_ISSUE_TARGET_SIZE) != 0U);
    assert((dak_mora_theme_validate_control("Open", 44.0, 44.0, 1, 0)
        & DAK_MORA_CONTROL_ISSUE_VISIBLE_FOCUS) != 0U);
    assert(dak_mora_theme_validate_control(NULL, 20.0, 20.0, 0, 0)
        == DAK_MORA_CONTROL_ISSUE_NONE);
    assert((dak_mora_theme_validate_control(NULL, 20.0, 20.0, 0, 1)
        & DAK_MORA_CONTROL_ISSUE_INVALID_ARGUMENT) != 0U);
    assert((dak_mora_theme_validate_control("Bad", NAN, 44.0, 1, 1)
        & DAK_MORA_CONTROL_ISSUE_INVALID_ARGUMENT) != 0U);
    assert((dak_mora_theme_validate_control("Bad", 44.0, 44.0, 2, 1)
        & DAK_MORA_CONTROL_ISSUE_INVALID_ARGUMENT) != 0U);

    return 0;
}
