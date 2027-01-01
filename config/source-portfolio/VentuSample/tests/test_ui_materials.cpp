#include "mora_theme.hpp"

#include <cassert>
#include <cstring>

static_assert(mora::ui::nativeBackdropAttribute == 38);
static_assert(mora::ui::nativeBackdropMainWindow == 2);
static_assert(mora::ui::spacingBasePx == 4);
static_assert(mora::ui::minimumTargetPx == 44);
static_assert(mora::ui::focusRingWidthPx == 2);
static_assert(mora::ui::feedbackMotionMinMs == 90);
static_assert(mora::ui::feedbackMotionMaxMs == 140);
static_assert(mora::ui::panelMotionMaxMs == 240);
static_assert(mora::ui::contextMotionMaxMs == 260);
static_assert(mora::ui::ecoMotionMaxMs == 80);
static_assert(mora::ui::spacingAt(0) == 4);
static_assert(mora::ui::spacingAt(2) == 12);
static_assert(mora::ui::spacingAt(6) == 48);
static_assert(mora::ui::spacingAt(99) == 48);

int main() {
    using mora::ui::Theme;
    const auto dark = mora::ui::palette(Theme::Dark);
    const auto light = mora::ui::palette(Theme::Light);
    const auto legacyAmber = mora::ui::palette(Theme::Amber);
    const auto legacyImperial = mora::ui::palette(Theme::Imperial);
    const auto legacyVeles = mora::ui::palette(Theme::Veles);
    const auto lobster = mora::ui::palette(Theme::LobsterNoir);
    const auto moss = mora::ui::palette(Theme::Mosscore);

    assert(std::strcmp(mora::ui::defaultThemeId, "dark") == 0);
    assert(mora::ui::defaultTheme == Theme::Dark);

    assert(std::strcmp(dark.page, "#050505") == 0);
    assert(std::strcmp(dark.surface, "#141414") == 0);
    assert(std::strcmp(dark.ink, "#FFFFFF") == 0);
    assert(std::strcmp(dark.accent, "#FFD600") == 0);
    assert(std::strcmp(dark.accentHover, "#FFE66E") == 0);
    assert(std::strcmp(dark.onAccent, "#080808") == 0);
    assert(std::strcmp(dark.border, "#3A3A3A") == 0);
    assert(std::strcmp(dark.secondaryAccent, "#2E2E2E") == 0);
    assert(std::strcmp(dark.signal, "#E3C36A") == 0);

    assert(std::strcmp(light.page, "#F6F5F2") == 0);
    assert(std::strcmp(light.surface, "#FFFFFF") == 0);
    assert(std::strcmp(light.ink, "#080808") == 0);
    assert(std::strcmp(light.accent, "#D6A900") == 0);
    assert(std::strcmp(light.accentHover, "#F0C900") == 0);
    assert(std::strcmp(light.onAccent, "#080808") == 0);
    assert(std::strcmp(light.selection, "#F4E28A") == 0);

    assert(std::strcmp(legacyAmber.page, dark.page) == 0);
    assert(std::strcmp(legacyAmber.accent, dark.accent) == 0);
    assert(std::strcmp(legacyImperial.page, dark.page) == 0);
    assert(std::strcmp(legacyVeles.page, dark.page) == 0);

    assert(lobster.page != nullptr && lobster.accent != nullptr);
    assert(std::strcmp(lobster.accent, "#D3A15E") == 0);
    assert(std::strcmp(lobster.signal, "#779C95") == 0);
    assert(moss.page != nullptr && moss.accent != nullptr);
    assert(std::strcmp(moss.accent, "#8F9B63") == 0);
    assert(std::strcmp(moss.signal, "#698E83") == 0);

    const auto fromBoolDark = mora::ui::palette(true);
    const auto fromBoolLight = mora::ui::palette(false);
    assert(std::strcmp(fromBoolDark.accent, dark.accent) == 0);
    assert(std::strcmp(fromBoolLight.accent, light.accent) == 0);

    return 0;
}
