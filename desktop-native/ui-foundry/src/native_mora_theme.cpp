#include "native_mora_theme.hpp"

#include <QtGlobal>

NativeMoraTheme::NativeMoraTheme(QObject *parent)
    : QObject(parent),
      profile_(dak_mora_visual_profile_default())
{
    if (dak_mora_visual_profile_validate(profile_) != 0U) {
        profile_ = dak_mora_visual_profile_2027_dark();
    }
}

QColor NativeMoraTheme::toColor(uint32_t rgb)
{
    return QColor::fromRgb(
        static_cast<int>((rgb >> 16U) & UINT32_C(0xFF)),
        static_cast<int>((rgb >> 8U) & UINT32_C(0xFF)),
        static_cast<int>(rgb & UINT32_C(0xFF)));
}

#define DAK_MORA_COLOR_ACCESSOR(method, field) \
    QColor NativeMoraTheme::method() const { return toColor(profile_->field); }

bool NativeMoraTheme::darkMode() const
{
    return profile_->mode == static_cast<uint32_t>(DAK_MORA_THEME_MODE_DARK);
}

void NativeMoraTheme::setDarkMode(bool dark)
{
    const DakMoraVisualProfile *next = dark
        ? dak_mora_visual_profile_2027_dark()
        : dak_mora_visual_profile_2027_light();
    if (profile_ == next) return;
    profile_ = next;
    emit themeChanged();
}

DAK_MORA_COLOR_ACCESSOR(canvas, canvas)
DAK_MORA_COLOR_ACCESSOR(page, page)
DAK_MORA_COLOR_ACCESSOR(surface, surface)
DAK_MORA_COLOR_ACCESSOR(elevated, elevated)
DAK_MORA_COLOR_ACCESSOR(raised, raised)
DAK_MORA_COLOR_ACCESSOR(text, text)
DAK_MORA_COLOR_ACCESSOR(secondary, secondary)
DAK_MORA_COLOR_ACCESSOR(muted, muted)
DAK_MORA_COLOR_ACCESSOR(border, border)
DAK_MORA_COLOR_ACCESSOR(accent, accent)
DAK_MORA_COLOR_ACCESSOR(onAccent, on_accent)
DAK_MORA_COLOR_ACCESSOR(accentStrong, accent_strong)
DAK_MORA_COLOR_ACCESSOR(accentHover, accent_hover)
DAK_MORA_COLOR_ACCESSOR(selection, selection)
DAK_MORA_COLOR_ACCESSOR(focus, focus)
DAK_MORA_COLOR_ACCESSOR(success, success)
DAK_MORA_COLOR_ACCESSOR(warning, warning)
DAK_MORA_COLOR_ACCESSOR(danger, danger)
DAK_MORA_COLOR_ACCESSOR(info, info)

#undef DAK_MORA_COLOR_ACCESSOR

int NativeMoraTheme::minimumTargetPx() const { return static_cast<int>(profile_->minimum_target_px); }
int NativeMoraTheme::topBarHeightPx() const { return static_cast<int>(profile_->top_bar_height_px); }
int NativeMoraTheme::dockHeightPx() const { return static_cast<int>(profile_->dock_height_px); }
int NativeMoraTheme::sidebarWidthPx() const { return static_cast<int>(profile_->sidebar_width_px); }
int NativeMoraTheme::widgetRailWidthPx() const { return static_cast<int>(profile_->widget_rail_width_px); }
int NativeMoraTheme::panelRadiusPx() const { return static_cast<int>(profile_->panel_radius_px); }
int NativeMoraTheme::windowRadiusPx() const { return static_cast<int>(profile_->window_radius_px); }
int NativeMoraTheme::controlRadiusPx() const { return static_cast<int>(profile_->control_radius_px); }
int NativeMoraTheme::spacingUnitPx() const { return static_cast<int>(profile_->spacing_px[0]); }

int NativeMoraTheme::motionFastMs() const { return static_cast<int>(profile_->motion_fast_ms); }
int NativeMoraTheme::motionStandardMs() const { return static_cast<int>(profile_->motion_standard_ms); }
int NativeMoraTheme::motionSpatialMs() const { return static_cast<int>(profile_->motion_spatial_ms); }
int NativeMoraTheme::reducedMotionMs() const { return static_cast<int>(profile_->reduced_motion_ms); }
qreal NativeMoraTheme::topHighlightOpacity() const
{
    return static_cast<qreal>(profile_->top_highlight_percent) / 100.0;
}
qreal NativeMoraTheme::shadowOpacity() const
{
    return static_cast<qreal>(profile_->shadow_opacity_percent) / 100.0;
}
