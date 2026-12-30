#include "native_mora_theme.hpp"

#include <QCoreApplication>
#include <QColor>

#include <cstdio>

namespace {

bool require(bool condition, const char *message)
{
    if (condition) return true;
    std::fprintf(stderr, "Native MORA bridge test failed: %s\n", message);
    return false;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    Q_UNUSED(application);
    NativeMoraTheme theme;
    const DakMoraVisualProfile *profile = dak_mora_visual_profile_default();

    if (!require(profile != nullptr, "default profile exists")) return 1;
    if (!require(dak_mora_visual_profile_validate(profile) == 0U, "profile validates")) return 1;

    if (!require(theme.darkMode(), "dark profile selected by default")) return 1;
    if (!require(theme.canvas() == QColor::fromRgb(0x09, 0x0A, 0x0D), "canvas token")) return 1;
    if (!require(theme.page() == QColor::fromRgb(0x11, 0x13, 0x17), "page token")) return 1;
    if (!require(theme.surface() == QColor::fromRgb(0x19, 0x1C, 0x21), "surface token")) return 1;
    if (!require(theme.accent() == QColor::fromRgb(0xE3, 0xB7, 0x2F), "accent token")) return 1;
    if (!require(theme.onAccent() == QColor::fromRgb(0x09, 0x0A, 0x0D), "dark on-accent token")) return 1;
    if (!require(theme.accentStrong() == QColor::fromRgb(0xFF, 0xE3, 0x6C), "strong accent token")) return 1;
    if (!require(theme.success() == QColor::fromRgb(0x8C, 0xC9, 0xA6), "success semantic token")) return 1;
    if (!require(theme.warning() == QColor::fromRgb(0xE4, 0xB3, 0x6B), "warning semantic token")) return 1;
    if (!require(theme.danger() == QColor::fromRgb(0xD2, 0x7A, 0x72), "danger semantic token")) return 1;

    if (!require(theme.minimumTargetPx() == 44, "minimum interaction target")) return 1;
    if (!require(theme.panelRadiusPx() == 18, "panel radius")) return 1;
    if (!require(theme.windowRadiusPx() == 22, "window radius")) return 1;
    if (!require(theme.controlRadiusPx() == 12, "control radius")) return 1;
    if (!require(theme.spacingUnitPx() == 4, "spacing unit")) return 1;
    if (!require(theme.motionFastMs() == 120 && theme.motionStandardMs() == 170
                 && theme.motionSpatialMs() == 240, "motion durations")) return 1;
    if (!require(theme.reducedMotionMs() == 0, "reduced motion")) return 1;
    if (!require(theme.topHighlightOpacity() > 0.139 && theme.topHighlightOpacity() < 0.141,
                 "neutral highlight opacity")) return 1;
    if (!require(theme.shadowOpacity() > 0.199 && theme.shadowOpacity() < 0.201,
                 "neutral shadow opacity")) return 1;

    theme.setDarkMode(false);
    if (!require(!theme.darkMode(), "light profile can be selected")) return 1;
    if (!require(theme.canvas() == QColor::fromRgb(0xE8, 0xE6, 0xDF), "light canvas token")) return 1;
    if (!require(theme.page() == QColor::fromRgb(0xF6, 0xF4, 0xEE), "light page token")) return 1;
    if (!require(theme.accent() == QColor::fromRgb(0xB7, 0x8B, 0x13), "light accent token")) return 1;
    if (!require(theme.onAccent() == QColor::fromRgb(0x17, 0x18, 0x15), "light on-accent token")) return 1;
    if (!require(theme.success() == QColor::fromRgb(0x37, 0x62, 0x47), "light success token")) return 1;

    theme.setDarkMode(true);
    if (!require(theme.darkMode() && theme.canvas() == QColor::fromRgb(0x09, 0x0A, 0x0D),
                 "dark profile can be restored")) return 1;

    return 0;
}
