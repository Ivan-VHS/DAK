#ifndef DAK_BLACKLINE_DESKTOP_PROFILES_H
#define DAK_BLACKLINE_DESKTOP_PROFILES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_BLACKLINE_PROFILE_COUNT 10U
#define DAK_BLACKLINE_MIN_TARGET_PX 44U
#define DAK_BLACKLINE_TEXT_CONTRAST_MIN 4.5
#define DAK_BLACKLINE_CONTROL_CONTRAST_MIN 3.0

typedef enum dak_blackline_layout {
    DAK_BLACKLINE_LAYOUT_HOME = 1U,
    DAK_BLACKLINE_LAYOUT_LAUNCHER = 2U,
    DAK_BLACKLINE_LAYOUT_TIMELINE = 3U,
    DAK_BLACKLINE_LAYOUT_CINEMATIC = 4U,
    DAK_BLACKLINE_LAYOUT_GRID = 5U,
    DAK_BLACKLINE_LAYOUT_MINIMAL = 6U,
    DAK_BLACKLINE_LAYOUT_STUDIO = 7U,
    DAK_BLACKLINE_LAYOUT_GAMING = 8U,
    DAK_BLACKLINE_LAYOUT_CONSOLE = 9U,
    DAK_BLACKLINE_LAYOUT_CONTROL = 10U
} dak_blackline_layout;

typedef struct dak_blackline_profile {
    const char *id;
    const char *name;
    const char *description;
    uint32_t background;
    uint32_t surface;
    uint32_t raised;
    uint32_t text;
    uint32_t secondary;
    uint32_t accent;
    uint32_t on_accent;
    uint32_t border;
    uint32_t focus;
    uint16_t minimum_target_px;
    uint8_t layout;
    uint8_t sidebar_style;
    uint8_t dock_style;
    uint8_t density;
} dak_blackline_profile;

enum dak_blackline_profile_issue {
    DAK_BLACKLINE_PROFILE_ISSUE_NONE = 0U,
    DAK_BLACKLINE_PROFILE_ISSUE_NULL = 1U << 0,
    DAK_BLACKLINE_PROFILE_ISSUE_ID = 1U << 1,
    DAK_BLACKLINE_PROFILE_ISSUE_NAME = 1U << 2,
    DAK_BLACKLINE_PROFILE_ISSUE_COLOR = 1U << 3,
    DAK_BLACKLINE_PROFILE_ISSUE_TEXT_CONTRAST = 1U << 4,
    DAK_BLACKLINE_PROFILE_ISSUE_SECONDARY_CONTRAST = 1U << 5,
    DAK_BLACKLINE_PROFILE_ISSUE_ACCENT_CONTRAST = 1U << 6,
    DAK_BLACKLINE_PROFILE_ISSUE_FOCUS_CONTRAST = 1U << 7,
    DAK_BLACKLINE_PROFILE_ISSUE_TARGET_SIZE = 1U << 8,
    DAK_BLACKLINE_PROFILE_ISSUE_LAYOUT = 1U << 9,
    DAK_BLACKLINE_PROFILE_ISSUE_DENSITY = 1U << 10
};

size_t dak_blackline_profile_count(void);
const dak_blackline_profile *dak_blackline_profile_at(size_t index);
const dak_blackline_profile *dak_blackline_profile_find(const char *id);
double dak_blackline_profile_contrast_ratio(uint32_t foreground, uint32_t background);
uint32_t dak_blackline_profile_validate(const dak_blackline_profile *profile);

#ifdef __cplusplus
}
#endif

#endif
