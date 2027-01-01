#include <dak/anthem_visual.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_dark_palette_matches_lanthem_tokens(void)
{
    dak_anthem_visual_palette_v1 palette;
    uint32_t contrast_milli = 0u;

    memset(&palette, 0, sizeof(palette));
    assert(dak_anthem_visual_get_palette(
        (uint32_t)DAK_ANTHEM_VISUAL_THEME_BLACKLINE_DARK,
        &palette) == DAK_ANTHEM_VISUAL_OK);
    assert(palette.struct_size == (uint32_t)sizeof(palette));
    assert(palette.abi_version == DAK_ANTHEM_VISUAL_ABI_VERSION);
    assert(palette.minimum_touch_target_dp == 48u);
    assert(palette.minimum_text_contrast_milli == 4500u);
    assert(palette.chassis_rgb == UINT32_C(0x080808));
    assert(palette.screen_rgb == UINT32_C(0x101010));
    assert(palette.panel_rgb == UINT32_C(0x151515));
    assert(palette.text_rgb == UINT32_C(0xFFFFFF));
    assert(palette.red_rgb == DAK_ANTHEM_LANTHEM_DARK_SIGNAL_RGB);
    assert(palette.olive_rgb == DAK_ANTHEM_LANTHEM_DARK_NEUTRAL_RGB);
    assert(dak_anthem_visual_validate_palette(&palette) == DAK_ANTHEM_VISUAL_OK);
    assert(dak_anthem_visual_contrast_milli(
        palette.text_rgb, palette.screen_rgb, &contrast_milli) == DAK_ANTHEM_VISUAL_OK);
    assert(contrast_milli >= 4500u);
}

static void test_light_lanthem_palette_and_accessible_contrast(void)
{
    dak_anthem_visual_palette_v1 palette;
    uint32_t contrast_milli = 0u;

    assert(dak_anthem_visual_get_palette(
        (uint32_t)DAK_ANTHEM_VISUAL_THEME_BLACKLINE_LIGHT,
        &palette) == DAK_ANTHEM_VISUAL_OK);
    assert(palette.screen_rgb == UINT32_C(0xFFFFFF));
    assert(palette.panel_rgb == UINT32_C(0xF5F5F2));
    assert(palette.text_rgb == UINT32_C(0x101010));
    assert(palette.red_rgb == DAK_ANTHEM_LANTHEM_LIGHT_SIGNAL_RGB);
    assert(palette.olive_rgb == DAK_ANTHEM_LANTHEM_LIGHT_NEUTRAL_RGB);
    assert(dak_anthem_visual_validate_palette(&palette) == DAK_ANTHEM_VISUAL_OK);
    assert(dak_anthem_visual_contrast_milli(
        palette.muted_rgb, palette.screen_rgb, &contrast_milli) == DAK_ANTHEM_VISUAL_OK);
    assert(contrast_milli >= 4500u);
}

static void test_rejects_invalid_contracts_without_mutation(void)
{
    dak_anthem_visual_palette_v1 palette;
    dak_anthem_visual_palette_v1 original;

    assert(dak_anthem_visual_get_palette(
        (uint32_t)DAK_ANTHEM_VISUAL_THEME_BLACKLINE_DARK,
        &palette) == DAK_ANTHEM_VISUAL_OK);
    original = palette;

    palette.minimum_touch_target_dp = 47u;
    assert(dak_anthem_visual_validate_palette(&palette) == DAK_ANTHEM_VISUAL_TARGET_TOO_SMALL);
    palette = original;

    palette.text_rgb = palette.screen_rgb;
    assert(dak_anthem_visual_validate_palette(&palette) == DAK_ANTHEM_VISUAL_CONTRAST_FAILURE);
    palette = original;

    palette.red_rgb = UINT32_C(0x1E12C28);
    assert(dak_anthem_visual_validate_palette(&palette) == DAK_ANTHEM_VISUAL_OUT_OF_RANGE);
    palette = original;

    palette.abi_version += 1u;
    assert(dak_anthem_visual_validate_palette(&palette) == DAK_ANTHEM_VISUAL_ABI_MISMATCH);
    assert(original.text_rgb == UINT32_C(0xFFFFFF));
}

static void test_rejects_missing_or_unsupported_inputs(void)
{
    dak_anthem_visual_palette_v1 palette;
    uint32_t contrast_milli = 0u;

    assert(dak_anthem_visual_get_palette(
        (uint32_t)DAK_ANTHEM_VISUAL_THEME_BLACKLINE_DARK,
        NULL) == DAK_ANTHEM_VISUAL_INVALID_ARGUMENT);
    assert(dak_anthem_visual_get_palette(99u, &palette) == DAK_ANTHEM_VISUAL_UNSUPPORTED_THEME);
    assert(dak_anthem_visual_validate_palette(NULL) == DAK_ANTHEM_VISUAL_INVALID_ARGUMENT);
    assert(dak_anthem_visual_contrast_milli(
        UINT32_C(0xFFFFFF), UINT32_C(0x000000), NULL) == DAK_ANTHEM_VISUAL_INVALID_ARGUMENT);
    assert(dak_anthem_visual_contrast_milli(
        UINT32_C(0x1FFFFFF), UINT32_C(0x000000), &contrast_milli) == DAK_ANTHEM_VISUAL_OUT_OF_RANGE);
}

int main(void)
{
    test_dark_palette_matches_blackline_tokens();
    test_light_palette_and_accessible_contrast();
    test_rejects_invalid_contracts_without_mutation();
    test_rejects_missing_or_unsupported_inputs();
    (void)puts("DAK Anthem Lanthem Visual Contract v1: all tests passed");
    return 0;
}
