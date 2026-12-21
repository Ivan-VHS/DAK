#include <dak/anthem_visual.h>

#include <math.h>
#include <stddef.h>
#include <string.h>

static double srgb_channel_linear(uint32_t rgb, unsigned int shift)
{
    const uint32_t channel = (rgb >> shift) & UINT32_C(0xFF);
    const double normalized = (double)channel / 255.0;

    if (normalized <= 0.04045) {
        return normalized / 12.92;
    }
    return pow((normalized + 0.055) / 1.055, 2.4);
}

static double relative_luminance(uint32_t rgb)
{
    const double red = srgb_channel_linear(rgb, 16u);
    const double green = srgb_channel_linear(rgb, 8u);
    const double blue = srgb_channel_linear(rgb, 0u);

    return (0.2126 * red) + (0.7152 * green) + (0.0722 * blue);
}

static int valid_rgb(uint32_t rgb)
{
    return (rgb & UINT32_C(0xFF000000)) == 0u;
}

dak_anthem_visual_result dak_anthem_visual_contrast_milli(
    uint32_t foreground_rgb,
    uint32_t background_rgb,
    uint32_t *out_ratio_milli)
{
    double foreground_luminance;
    double background_luminance;
    double lighter;
    double darker;
    double scaled_ratio;

    if (out_ratio_milli == NULL) {
        return DAK_ANTHEM_VISUAL_INVALID_ARGUMENT;
    }
    if (!valid_rgb(foreground_rgb) || !valid_rgb(background_rgb)) {
        return DAK_ANTHEM_VISUAL_OUT_OF_RANGE;
    }

    foreground_luminance = relative_luminance(foreground_rgb);
    background_luminance = relative_luminance(background_rgb);
    lighter = foreground_luminance > background_luminance
        ? foreground_luminance : background_luminance;
    darker = foreground_luminance > background_luminance
        ? background_luminance : foreground_luminance;
    scaled_ratio = ((lighter + 0.05) / (darker + 0.05)) * 1000.0;

    if (scaled_ratio < 1000.0 || scaled_ratio > (double)UINT32_MAX) {
        return DAK_ANTHEM_VISUAL_OUT_OF_RANGE;
    }

    *out_ratio_milli = (uint32_t)(scaled_ratio + 0.5);
    return DAK_ANTHEM_VISUAL_OK;
}

dak_anthem_visual_result dak_anthem_visual_get_palette(
    uint32_t theme_id,
    dak_anthem_visual_palette_v1 *out_palette)
{
    dak_anthem_visual_palette_v1 palette;

    if (out_palette == NULL) {
        return DAK_ANTHEM_VISUAL_INVALID_ARGUMENT;
    }

    memset(&palette, 0, sizeof(palette));
    palette.struct_size = (uint32_t)sizeof(palette);
    palette.abi_version = DAK_ANTHEM_VISUAL_ABI_VERSION;
    palette.theme_id = theme_id;
    palette.minimum_touch_target_dp = DAK_ANTHEM_VISUAL_MIN_TOUCH_TARGET_DP;
    palette.minimum_text_contrast_milli = DAK_ANTHEM_VISUAL_MIN_TEXT_CONTRAST_MILLI;

    if (theme_id == (uint32_t)DAK_ANTHEM_VISUAL_THEME_BLACKLINE_DARK) {
        palette.chassis_rgb = DAK_ANTHEM_BLACKLINE_DARK_CHASSIS_RGB;
        palette.screen_rgb = DAK_ANTHEM_BLACKLINE_DARK_SCREEN_RGB;
        palette.panel_rgb = DAK_ANTHEM_BLACKLINE_DARK_PANEL_RGB;
        palette.panel_raised_rgb = DAK_ANTHEM_BLACKLINE_DARK_PANEL_RAISED_RGB;
        palette.border_rgb = DAK_ANTHEM_BLACKLINE_DARK_BORDER_RGB;
        palette.text_rgb = DAK_ANTHEM_BLACKLINE_DARK_TEXT_RGB;
        palette.secondary_rgb = DAK_ANTHEM_BLACKLINE_DARK_SECONDARY_RGB;
        palette.muted_rgb = DAK_ANTHEM_BLACKLINE_DARK_MUTED_RGB;
        palette.red_rgb = DAK_ANTHEM_BLACKLINE_DARK_RED_RGB;
        palette.olive_rgb = DAK_ANTHEM_BLACKLINE_DARK_OLIVE_RGB;
        palette.amber_rgb = DAK_ANTHEM_BLACKLINE_DARK_AMBER_RGB;
        palette.steel_rgb = DAK_ANTHEM_BLACKLINE_DARK_STEEL_RGB;
    } else if (theme_id == (uint32_t)DAK_ANTHEM_VISUAL_THEME_BLACKLINE_LIGHT) {
        palette.chassis_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_CHASSIS_RGB;
        palette.screen_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_SCREEN_RGB;
        palette.panel_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_PANEL_RGB;
        palette.panel_raised_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_PANEL_RAISED_RGB;
        palette.border_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_BORDER_RGB;
        palette.text_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_TEXT_RGB;
        palette.secondary_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_SECONDARY_RGB;
        palette.muted_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_MUTED_RGB;
        palette.red_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_RED_RGB;
        palette.olive_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_OLIVE_RGB;
        palette.amber_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_AMBER_RGB;
        palette.steel_rgb = DAK_ANTHEM_BLACKLINE_LIGHT_STEEL_RGB;
    } else {
        return DAK_ANTHEM_VISUAL_UNSUPPORTED_THEME;
    }

    *out_palette = palette;
    return DAK_ANTHEM_VISUAL_OK;
}

dak_anthem_visual_result dak_anthem_visual_validate_palette(
    const dak_anthem_visual_palette_v1 *palette)
{
    const uint32_t colors[] = {
        palette != NULL ? palette->chassis_rgb : 0u,
        palette != NULL ? palette->screen_rgb : 0u,
        palette != NULL ? palette->panel_rgb : 0u,
        palette != NULL ? palette->panel_raised_rgb : 0u,
        palette != NULL ? palette->border_rgb : 0u,
        palette != NULL ? palette->text_rgb : 0u,
        palette != NULL ? palette->secondary_rgb : 0u,
        palette != NULL ? palette->muted_rgb : 0u,
        palette != NULL ? palette->red_rgb : 0u,
        palette != NULL ? palette->olive_rgb : 0u,
        palette != NULL ? palette->amber_rgb : 0u,
        palette != NULL ? palette->steel_rgb : 0u
    };
    uint32_t contrast_milli;
    size_t index;

    if (palette == NULL) {
        return DAK_ANTHEM_VISUAL_INVALID_ARGUMENT;
    }
    if (palette->struct_size != (uint32_t)sizeof(*palette) ||
        palette->abi_version != DAK_ANTHEM_VISUAL_ABI_VERSION) {
        return DAK_ANTHEM_VISUAL_ABI_MISMATCH;
    }
    if (palette->theme_id != (uint32_t)DAK_ANTHEM_VISUAL_THEME_BLACKLINE_DARK &&
        palette->theme_id != (uint32_t)DAK_ANTHEM_VISUAL_THEME_BLACKLINE_LIGHT) {
        return DAK_ANTHEM_VISUAL_UNSUPPORTED_THEME;
    }
    if (palette->minimum_touch_target_dp < DAK_ANTHEM_VISUAL_MIN_TOUCH_TARGET_DP) {
        return DAK_ANTHEM_VISUAL_TARGET_TOO_SMALL;
    }
    if (palette->minimum_touch_target_dp > 512u ||
        palette->minimum_text_contrast_milli < DAK_ANTHEM_VISUAL_MIN_TEXT_CONTRAST_MILLI ||
        palette->minimum_text_contrast_milli > DAK_ANTHEM_VISUAL_MAX_CONTRAST_MILLI) {
        return DAK_ANTHEM_VISUAL_OUT_OF_RANGE;
    }
    if (palette->reserved[0] != 0u || palette->reserved[1] != 0u ||
        palette->reserved[2] != 0u) {
        return DAK_ANTHEM_VISUAL_OUT_OF_RANGE;
    }

    for (index = 0u; index < (sizeof(colors) / sizeof(colors[0])); ++index) {
        if (!valid_rgb(colors[index])) {
            return DAK_ANTHEM_VISUAL_OUT_OF_RANGE;
        }
    }

    if (dak_anthem_visual_contrast_milli(
            palette->text_rgb, palette->screen_rgb, &contrast_milli) != DAK_ANTHEM_VISUAL_OK ||
        contrast_milli < palette->minimum_text_contrast_milli) {
        return DAK_ANTHEM_VISUAL_CONTRAST_FAILURE;
    }
    if (dak_anthem_visual_contrast_milli(
            palette->text_rgb, palette->panel_rgb, &contrast_milli) != DAK_ANTHEM_VISUAL_OK ||
        contrast_milli < palette->minimum_text_contrast_milli) {
        return DAK_ANTHEM_VISUAL_CONTRAST_FAILURE;
    }
    if (dak_anthem_visual_contrast_milli(
            palette->secondary_rgb, palette->panel_rgb, &contrast_milli) != DAK_ANTHEM_VISUAL_OK ||
        contrast_milli < palette->minimum_text_contrast_milli) {
        return DAK_ANTHEM_VISUAL_CONTRAST_FAILURE;
    }
    if (dak_anthem_visual_contrast_milli(
            palette->muted_rgb, palette->screen_rgb, &contrast_milli) != DAK_ANTHEM_VISUAL_OK ||
        contrast_milli < palette->minimum_text_contrast_milli) {
        return DAK_ANTHEM_VISUAL_CONTRAST_FAILURE;
    }

    return DAK_ANTHEM_VISUAL_OK;
}
