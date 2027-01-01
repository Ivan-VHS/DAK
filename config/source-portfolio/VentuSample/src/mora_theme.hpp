#pragma once

#include <cstddef>

namespace mora::ui {

enum class Theme {
    Amber, // Legacy alias for MORA Dark.
    Light,
    Dark,
    Imperial, // Legacy alias for MORA Dark.
    Veles, // Legacy alias for MORA Dark.
    LobsterNoir,
    Mosscore,
};

inline constexpr Theme defaultTheme = Theme::Dark;
inline constexpr char defaultThemeId[] = "dark";

struct Palette {
    const char* page;
    const char* surface;
    const char* ink;
    const char* secondary;
    const char* muted;
    const char* border;
    const char* accent;
    const char* accentHover;
    const char* onAccent;
    const char* signal;
    const char* onSignal;
    const char* selection;
    const char* focus;
    const char* secondaryAccent;
    const char* onSecondaryAccent;
};

inline constexpr int nativeBackdropAttribute = 38;
inline constexpr int nativeBackdropMainWindow = 2;
inline constexpr int spacingBasePx = 4;
inline constexpr int minimumTargetPx = 44;
inline constexpr int focusRingWidthPx = 2;
inline constexpr int feedbackMotionMinMs = 90;
inline constexpr int feedbackMotionMaxMs = 140;
inline constexpr int panelMotionMaxMs = 240;
inline constexpr int contextMotionMaxMs = 260;
inline constexpr int ecoMotionMaxMs = 80;

inline constexpr int spacingAt(std::size_t index) noexcept {
    constexpr int scale[] = {4, 8, 12, 16, 24, 32, 48};
    return scale[index < (sizeof(scale) / sizeof(scale[0]))
        ? index : (sizeof(scale) / sizeof(scale[0])) - 1];
}

inline constexpr Palette palette(Theme theme) noexcept {
    if (theme == Theme::Mosscore) {
        // Quiet organic variant: muted olive, chalk and mineral sage.
        return {
            "#F3F4EC", "#FBFCF8", "#20251F", "#4E584C", "#6C756D",
            "#D8DED1", "#8F9B63", "#A8B18A", "#171B14",
            "#698E83", "#101A17", "#E3E9D9", "#536044",
            "#6F8D77", "#FFFFFF"
        };
    }
    if (theme == Theme::LobsterNoir) {
        // Press-burgundy variant with restrained amber and muted mineral teal.
        return {
            "#1D1218", "#2B1B25", "#F4E8DC", "#E0CFC0", "#BFAE9F",
            "#59404E", "#D3A15E", "#E3B978", "#1D1218",
            "#779C95", "#101A18", "#44303D", "#E3B978",
            "#A96D82", "#1D1218"
        };
    }
    if (theme == Theme::Light) {
        return {
            "#F6F5F2", "#FFFFFF", "#080808", "#303030", "#555555",
            "#D0CFCA", "#D6A900", "#F0C900", "#080808",
            "#D6B85D", "#080808", "#F4E28A", "#080808",
            "#E4E3DE", "#080808"
        };
    }
    // Dark, Amber, Imperial and Veles use the single MORA Noir base palette.
    return {
        "#050505", "#141414", "#FFFFFF", "#E4E4E4", "#B8B8B8",
        "#3A3A3A", "#FFD600", "#FFE66E", "#080808",
        "#E3C36A", "#080808", "#514400", "#FFD600",
        "#2E2E2E", "#FFFFFF"
    };
}

inline constexpr Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
