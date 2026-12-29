#pragma once

namespace potreby {

struct Color {
    int r;
    int g;
    int b;
};

namespace ui {
// UTKA UI 2027: matte black surfaces, chalk typography and one signal accent.
inline constexpr Color panelShadow{2, 2, 2};
inline constexpr Color panelSurface{14, 14, 14};
inline constexpr Color panelSurfaceRaised{36, 36, 36};
inline constexpr Color panelOutline{78, 78, 78};
inline constexpr Color panelOutlineActive{255, 214, 0};
inline constexpr Color textPrimary{255, 255, 255};
inline constexpr Color textSecondary{238, 238, 238};
inline constexpr Color signalYellow{255, 214, 0};
inline constexpr Color panelSurfaceInteractive{48, 48, 48};
inline constexpr Color textMuted{190, 190, 190};
// Reserved semantic signals; not used as decorative accents.
inline constexpr Color signalRed{217, 116, 108};
inline constexpr Color signalBlue{125, 153, 173};
inline constexpr int spacingUnit = 4;
inline constexpr int minimumControlTarget = 48;
inline constexpr int panelShadowOffset = 3;
inline constexpr int panelCornerInset = 12;
} // namespace ui

} // namespace potreby
