#include "mora_theme_contract.h"

#include <math.h>
#include <stddef.h>
#include <ctype.h>


/* Versioned default palettes: matte graphite, ivory text and restrained gold. */
static const dak_mora_theme_palette mora_2027_dark = {
    .surface = UINT32_C(0x141414), .text = UINT32_C(0xFFFFFF),
    .secondary = UINT32_C(0xD4D4D4), .muted = UINT32_C(0xB5B5B5),
    .brand = UINT32_C(0xCCA000), .on_brand = UINT32_C(0x0A0A0A),
    .danger = UINT32_C(0xD27A72), .on_danger = UINT32_C(0x0A0A0A),
    .success = UINT32_C(0x7FAE87), .warning = UINT32_C(0xE0B84C),
    .error = UINT32_C(0xC46D65), .info = UINT32_C(0x8FB3CF),
    .focus = UINT32_C(0xFFFFFF), .minimum_target_px = 44U
};

static const dak_mora_theme_palette mora_2027_light = {
    .surface = UINT32_C(0xFFFFFF), .text = UINT32_C(0x141414),
    .secondary = UINT32_C(0x3B3B3A), .muted = UINT32_C(0x737373),
    .brand = UINT32_C(0xCCA000), .on_brand = UINT32_C(0x0A0A0A),
    .danger = UINT32_C(0x803F49), .on_danger = UINT32_C(0xFFFFFF),
    .success = UINT32_C(0x376247), .warning = UINT32_C(0x8A5A00),
    .error = UINT32_C(0x96382F), .info = UINT32_C(0x355E70),
    .focus = UINT32_C(0x0A0A0A), .minimum_target_px = 44U
};

const dak_mora_theme_palette *dak_mora_theme_2027_dark_palette(void)
{
    return &mora_2027_dark;
}

const dak_mora_theme_palette *dak_mora_theme_2027_light_palette(void)
{
    return &mora_2027_light;
}

static int color_is_valid(uint32_t color)
{
    return (color & UINT32_C(0xFF000000)) == 0U;
}

static double linear_channel(uint32_t color, unsigned int shift)
{
    const double channel = (double)((color >> shift) & UINT32_C(0xFF)) / 255.0;
    return channel <= 0.04045
        ? channel / 12.92
        : pow((channel + 0.055) / 1.055, 2.4);
}

static double relative_luminance(uint32_t color)
{
    return 0.2126 * linear_channel(color, 16U)
         + 0.7152 * linear_channel(color, 8U)
         + 0.0722 * linear_channel(color, 0U);
}

double dak_mora_theme_contrast_ratio(uint32_t foreground, uint32_t background)
{
    double foreground_luminance;
    double background_luminance;
    double lighter;
    double darker;

    if (!color_is_valid(foreground) || !color_is_valid(background)) {
        return 0.0;
    }

    foreground_luminance = relative_luminance(foreground);
    background_luminance = relative_luminance(background);
    lighter = foreground_luminance > background_luminance
        ? foreground_luminance : background_luminance;
    darker = foreground_luminance > background_luminance
        ? background_luminance : foreground_luminance;

    return (lighter + 0.05) / (darker + 0.05);
}

static int meets_text_contrast(uint32_t foreground, uint32_t background)
{
    return dak_mora_theme_contrast_ratio(foreground, background)
        >= DAK_MORA_THEME_MIN_TEXT_CONTRAST;
}

static int colors_equal(uint32_t left, uint32_t right)
{
    return left == right;
}

uint32_t dak_mora_theme_validate_palette(const dak_mora_theme_palette *palette)
{
    uint32_t issues = DAK_MORA_THEME_ISSUE_NONE;

    if (palette == NULL) {
        return DAK_MORA_THEME_ISSUE_NULL_PALETTE;
    }

    if (!color_is_valid(palette->surface)
        || !color_is_valid(palette->text)
        || !color_is_valid(palette->secondary)
        || !color_is_valid(palette->muted)
        || !color_is_valid(palette->brand)
        || !color_is_valid(palette->on_brand)
        || !color_is_valid(palette->danger)
        || !color_is_valid(palette->on_danger)
        || !color_is_valid(palette->success)
        || !color_is_valid(palette->warning)
        || !color_is_valid(palette->error)
        || !color_is_valid(palette->info)
        || !color_is_valid(palette->focus)) {
        issues |= DAK_MORA_THEME_ISSUE_INVALID_COLOR;
        return issues;
    }

    if (!meets_text_contrast(palette->text, palette->surface)) {
        issues |= DAK_MORA_THEME_ISSUE_TEXT_CONTRAST;
    }
    if (!meets_text_contrast(palette->secondary, palette->surface)) {
        issues |= DAK_MORA_THEME_ISSUE_SECONDARY_CONTRAST;
    }
    if (!meets_text_contrast(palette->muted, palette->surface)) {
        issues |= DAK_MORA_THEME_ISSUE_MUTED_CONTRAST;
    }
    if (!meets_text_contrast(palette->on_brand, palette->brand)) {
        issues |= DAK_MORA_THEME_ISSUE_BRAND_CONTRAST;
    }
    if (!meets_text_contrast(palette->on_danger, palette->danger)) {
        issues |= DAK_MORA_THEME_ISSUE_DANGER_CONTRAST;
    }
    if (!meets_text_contrast(palette->success, palette->surface)) {
        issues |= DAK_MORA_THEME_ISSUE_SUCCESS_CONTRAST;
    }
    if (!meets_text_contrast(palette->warning, palette->surface)) {
        issues |= DAK_MORA_THEME_ISSUE_WARNING_CONTRAST;
    }
    if (!meets_text_contrast(palette->error, palette->surface)) {
        issues |= DAK_MORA_THEME_ISSUE_ERROR_CONTRAST;
    }
    if (!meets_text_contrast(palette->info, palette->surface)) {
        issues |= DAK_MORA_THEME_ISSUE_INFO_CONTRAST;
    }
    if (dak_mora_theme_contrast_ratio(palette->focus, palette->surface)
        < DAK_MORA_THEME_MIN_CONTROL_CONTRAST) {
        issues |= DAK_MORA_THEME_ISSUE_FOCUS_CONTRAST;
    }
    if (palette->minimum_target_px < DAK_MORA_THEME_MIN_TARGET_PX) {
        issues |= DAK_MORA_THEME_ISSUE_TARGET_SIZE;
    }

    if (colors_equal(palette->success, palette->warning)
        || colors_equal(palette->success, palette->error)
        || colors_equal(palette->success, palette->info)
        || colors_equal(palette->warning, palette->error)
        || colors_equal(palette->warning, palette->info)
        || colors_equal(palette->error, palette->info)
        || colors_equal(palette->brand, palette->success)
        || colors_equal(palette->brand, palette->warning)
        || colors_equal(palette->brand, palette->error)
        || colors_equal(palette->brand, palette->info)) {
        issues |= DAK_MORA_THEME_ISSUE_STATUS_COLLISION;
    }

    return issues;
}


static int has_accessible_name(const char *text)
{
    const unsigned char *cursor = (const unsigned char *)text;

    if (cursor == NULL) {
        return 0;
    }
    while (*cursor != '\0') {
        if (isspace(*cursor) == 0) {
            return 1;
        }
        ++cursor;
    }
    return 0;
}

uint32_t dak_mora_theme_validate_control(const char *accessible_name,
                                         double width_px, double height_px,
                                         int interactive, int visible_focus)
{
    uint32_t issues = DAK_MORA_CONTROL_ISSUE_NONE;

    if ((interactive != 0 && interactive != 1)
        || (visible_focus != 0 && visible_focus != 1)) {
        issues |= DAK_MORA_CONTROL_ISSUE_INVALID_ARGUMENT;
        return issues;
    }
    if (!isfinite(width_px) || !isfinite(height_px)
        || width_px < 0.0 || height_px < 0.0
        || width_px > 16384.0 || height_px > 16384.0) {
        issues |= DAK_MORA_CONTROL_ISSUE_INVALID_ARGUMENT;
        return issues;
    }
    if (interactive == 0) {
        if (visible_focus != 0) {
            issues |= DAK_MORA_CONTROL_ISSUE_INVALID_ARGUMENT;
        }
        return issues;
    }
    if (!has_accessible_name(accessible_name)) {
        issues |= DAK_MORA_CONTROL_ISSUE_ACCESSIBLE_NAME;
    }
    if (width_px < (double)DAK_MORA_THEME_MIN_TARGET_PX
        || height_px < (double)DAK_MORA_THEME_MIN_TARGET_PX) {
        issues |= DAK_MORA_CONTROL_ISSUE_TARGET_SIZE;
    }
    if (visible_focus == 0) {
        issues |= DAK_MORA_CONTROL_ISSUE_VISIBLE_FOCUS;
    }
    return issues;
}
