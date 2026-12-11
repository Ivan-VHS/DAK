#ifndef DAK_ANTHEM_VISUAL_H
#define DAK_ANTHEM_VISUAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ANTHEM_VISUAL_ABI_VERSION 1u
#define DAK_ANTHEM_VISUAL_MIN_TOUCH_TARGET_DP 44u
#define DAK_ANTHEM_VISUAL_MIN_TEXT_CONTRAST_MILLI 4500u
#define DAK_ANTHEM_VISUAL_MAX_CONTRAST_MILLI 21000u

#define DAK_ANTHEM_BLACKLINE_DARK_CHASSIS_RGB UINT32_C(0x08090A)
#define DAK_ANTHEM_BLACKLINE_DARK_SCREEN_RGB UINT32_C(0x101112)
#define DAK_ANTHEM_BLACKLINE_DARK_PANEL_RGB UINT32_C(0x191A1B)
#define DAK_ANTHEM_BLACKLINE_DARK_PANEL_RAISED_RGB UINT32_C(0x242527)
#define DAK_ANTHEM_BLACKLINE_DARK_BORDER_RGB UINT32_C(0x414245)
#define DAK_ANTHEM_BLACKLINE_DARK_TEXT_RGB UINT32_C(0xF0ECE4)
#define DAK_ANTHEM_BLACKLINE_DARK_SECONDARY_RGB UINT32_C(0xC9C5BC)
#define DAK_ANTHEM_BLACKLINE_DARK_MUTED_RGB UINT32_C(0x999791)
#define DAK_ANTHEM_BLACKLINE_DARK_RED_RGB UINT32_C(0xE12C28)
#define DAK_ANTHEM_BLACKLINE_DARK_OLIVE_RGB UINT32_C(0xA0A672)
#define DAK_ANTHEM_BLACKLINE_DARK_AMBER_RGB UINT32_C(0xD2A34C)
#define DAK_ANTHEM_BLACKLINE_DARK_STEEL_RGB UINT32_C(0xA5A7A6)

#define DAK_ANTHEM_BLACKLINE_LIGHT_CHASSIS_RGB UINT32_C(0xC9C6BE)
#define DAK_ANTHEM_BLACKLINE_LIGHT_SCREEN_RGB UINT32_C(0xF0EEE8)
#define DAK_ANTHEM_BLACKLINE_LIGHT_PANEL_RGB UINT32_C(0xFBFAF6)
#define DAK_ANTHEM_BLACKLINE_LIGHT_PANEL_RAISED_RGB UINT32_C(0xE7E4DC)
#define DAK_ANTHEM_BLACKLINE_LIGHT_BORDER_RGB UINT32_C(0xC7C3B9)
#define DAK_ANTHEM_BLACKLINE_LIGHT_TEXT_RGB UINT32_C(0x202124)
#define DAK_ANTHEM_BLACKLINE_LIGHT_SECONDARY_RGB UINT32_C(0x3F4142)
#define DAK_ANTHEM_BLACKLINE_LIGHT_MUTED_RGB UINT32_C(0x666660)
#define DAK_ANTHEM_BLACKLINE_LIGHT_RED_RGB UINT32_C(0xC92521)
#define DAK_ANTHEM_BLACKLINE_LIGHT_OLIVE_RGB UINT32_C(0x626B3F)
#define DAK_ANTHEM_BLACKLINE_LIGHT_AMBER_RGB UINT32_C(0x875E1D)
#define DAK_ANTHEM_BLACKLINE_LIGHT_STEEL_RGB UINT32_C(0x62676A)

typedef enum dak_anthem_visual_theme {
    DAK_ANTHEM_VISUAL_THEME_BLACKLINE_DARK = 1,
    DAK_ANTHEM_VISUAL_THEME_BLACKLINE_LIGHT = 2
} dak_anthem_visual_theme;

typedef enum dak_anthem_visual_result {
    DAK_ANTHEM_VISUAL_OK = 0,
    DAK_ANTHEM_VISUAL_INVALID_ARGUMENT = 1,
    DAK_ANTHEM_VISUAL_ABI_MISMATCH = 2,
    DAK_ANTHEM_VISUAL_UNSUPPORTED_THEME = 3,
    DAK_ANTHEM_VISUAL_TARGET_TOO_SMALL = 4,
    DAK_ANTHEM_VISUAL_CONTRAST_FAILURE = 5,
    DAK_ANTHEM_VISUAL_OUT_OF_RANGE = 6
} dak_anthem_visual_result;

/*
 * Versioned semantic palette for native DAK ANTHEM surfaces.
 * RGB fields are packed as 0xRRGGBB. The struct owns no pointers and does
 * not alter the continuum-state ABI.
 */
typedef struct dak_anthem_visual_palette_v1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t theme_id;
    uint32_t minimum_touch_target_dp;
    uint32_t minimum_text_contrast_milli;
    uint32_t chassis_rgb;
    uint32_t screen_rgb;
    uint32_t panel_rgb;
    uint32_t panel_raised_rgb;
    uint32_t border_rgb;
    uint32_t text_rgb;
    uint32_t secondary_rgb;
    uint32_t muted_rgb;
    uint32_t red_rgb;
    uint32_t olive_rgb;
    uint32_t amber_rgb;
    uint32_t steel_rgb;
    uint32_t reserved[3];
} dak_anthem_visual_palette_v1;

/* Copy a built-in BLACKLINE palette into caller-owned storage. */
dak_anthem_visual_result dak_anthem_visual_get_palette(
    uint32_t theme_id,
    dak_anthem_visual_palette_v1 *out_palette);

/* Return the WCAG relative-luminance contrast ratio in thousandths. */
dak_anthem_visual_result dak_anthem_visual_contrast_milli(
    uint32_t foreground_rgb,
    uint32_t background_rgb,
    uint32_t *out_ratio_milli);

/*
 * Validate ABI, semantic RGB ranges, >=44dp touch targets, and text contrast
 * on screen/panel surfaces. The palette may request a stricter threshold.
 */
dak_anthem_visual_result dak_anthem_visual_validate_palette(
    const dak_anthem_visual_palette_v1 *palette);

#ifdef __cplusplus
}
#endif

#endif
