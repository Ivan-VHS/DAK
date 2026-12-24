#include "blackline_desktop_profiles.h"

#include <math.h>
#include <string.h>

#define PROFILE(ID, NAME, DESCRIPTION, BG, SURFACE, RAISED, TEXT, SECONDARY, ACCENT, ON_ACCENT, BORDER, FOCUS, LAYOUT, SIDEBAR, DOCK, DENSITY) \
    { ID, NAME, DESCRIPTION, UINT32_C(BG), UINT32_C(SURFACE), UINT32_C(RAISED), UINT32_C(TEXT), UINT32_C(SECONDARY), \
      UINT32_C(ACCENT), UINT32_C(ON_ACCENT), UINT32_C(BORDER), UINT32_C(FOCUS), 48U, LAYOUT, SIDEBAR, DOCK, DENSITY }

static const dak_blackline_profile profiles[DAK_BLACKLINE_PROFILE_COUNT] = {
    PROFILE("mora-home", "MORA HOME", "Hero dashboard, project shelf and quick-launch dock.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_HOME, 1U, 1U, 2U),
    PROFILE("nxe-noir", "NXE NOIR", "Wide top navigation and a centered modular launcher.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_LAUNCHER, 2U, 2U, 2U),
    PROFILE("vhs-signal", "VHS SIGNAL", "Tape-deck timeline with scanline-inspired information rails.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_TIMELINE, 3U, 3U, 1U),
    PROFILE("cinematic", "CINEMATIC", "Large scenic canvas, dramatic side navigation and layered panels.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_CINEMATIC, 1U, 1U, 2U),
    PROFILE("tech-grid", "TECH GRID", "Measured dashboard grid with crisp telemetry and compact controls.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_GRID, 4U, 4U, 1U),
    PROFILE("minimal-mono", "MINIMAL MONO", "Reduced chrome, oversized type and monochrome command rail.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_MINIMAL, 5U, 5U, 0U),
    PROFILE("studio", "STUDIO", "Production console with rack-like groups and warm metering accents.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_STUDIO, 6U, 6U, 1U),
    PROFILE("illidia-gaming", "ILLIDIA GAMING", "Game-library canvas with strong media cards and gamepad dock.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_GAMING, 7U, 7U, 2U),
    PROFILE("dev-console", "DEV CONSOLE", "Split code-and-terminal workstation with diagnostic side rail.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_CONSOLE, 8U, 8U, 1U),
    PROFILE("control-center", "CONTROL CENTER", "Dense quick-settings matrix with clear provider and permission states.",
        0x050505, 0x111111, 0x1B1B1B, 0xF7F7F3, 0xD0D0CB, 0xFFE600, 0x050505, 0x303030, 0xFFF26B,
        DAK_BLACKLINE_LAYOUT_CONTROL, 9U, 9U, 1U)
};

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

static double luminance(uint32_t color)
{
    return 0.2126 * linear_channel(color, 16U)
        + 0.7152 * linear_channel(color, 8U)
        + 0.0722 * linear_channel(color, 0U);
}

static int non_empty(const char *value)
{
    return value != NULL && value[0] != '\0';
}

double dak_blackline_profile_contrast_ratio(uint32_t foreground, uint32_t background)
{
    double left;
    double right;
    double lighter;
    double darker;

    if (!color_is_valid(foreground) || !color_is_valid(background)) {
        return 0.0;
    }

    left = luminance(foreground);
    right = luminance(background);
    lighter = left > right ? left : right;
    darker = left > right ? right : left;
    return (lighter + 0.05) / (darker + 0.05);
}

size_t dak_blackline_profile_count(void)
{
    return (size_t)DAK_BLACKLINE_PROFILE_COUNT;
}

const dak_blackline_profile *dak_blackline_profile_at(size_t index)
{
    if (index >= dak_blackline_profile_count()) {
        return NULL;
    }
    return &profiles[index];
}

const dak_blackline_profile *dak_blackline_profile_find(const char *id)
{
    size_t index;

    if (!non_empty(id)) {
        return NULL;
    }

    for (index = 0U; index < dak_blackline_profile_count(); ++index) {
        if (strcmp(profiles[index].id, id) == 0) {
            return &profiles[index];
        }
    }
    return NULL;
}

uint32_t dak_blackline_profile_validate(const dak_blackline_profile *profile)
{
    uint32_t issues = DAK_BLACKLINE_PROFILE_ISSUE_NONE;

    if (profile == NULL) {
        return DAK_BLACKLINE_PROFILE_ISSUE_NULL;
    }
    if (!non_empty(profile->id)) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_ID;
    }
    if (!non_empty(profile->name) || !non_empty(profile->description)) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_NAME;
    }
    if (!color_is_valid(profile->background) || !color_is_valid(profile->surface)
        || !color_is_valid(profile->raised) || !color_is_valid(profile->text)
        || !color_is_valid(profile->secondary) || !color_is_valid(profile->accent)
        || !color_is_valid(profile->on_accent) || !color_is_valid(profile->border)
        || !color_is_valid(profile->focus)) {
        return issues | DAK_BLACKLINE_PROFILE_ISSUE_COLOR;
    }
    if (dak_blackline_profile_contrast_ratio(profile->text, profile->background)
        < DAK_BLACKLINE_TEXT_CONTRAST_MIN) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_TEXT_CONTRAST;
    }
    if (dak_blackline_profile_contrast_ratio(profile->secondary, profile->surface)
        < DAK_BLACKLINE_TEXT_CONTRAST_MIN) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_SECONDARY_CONTRAST;
    }
    if (dak_blackline_profile_contrast_ratio(profile->on_accent, profile->accent)
        < DAK_BLACKLINE_TEXT_CONTRAST_MIN) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_ACCENT_CONTRAST;
    }
    if (dak_blackline_profile_contrast_ratio(profile->focus, profile->background)
        < DAK_BLACKLINE_CONTROL_CONTRAST_MIN) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_FOCUS_CONTRAST;
    }
    if (profile->minimum_target_px < DAK_BLACKLINE_MIN_TARGET_PX) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_TARGET_SIZE;
    }
    if (profile->layout < DAK_BLACKLINE_LAYOUT_HOME || profile->layout > DAK_BLACKLINE_LAYOUT_CONTROL) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_LAYOUT;
    }
    if (profile->density > 2U) {
        issues |= DAK_BLACKLINE_PROFILE_ISSUE_DENSITY;
    }
    return issues;
}
