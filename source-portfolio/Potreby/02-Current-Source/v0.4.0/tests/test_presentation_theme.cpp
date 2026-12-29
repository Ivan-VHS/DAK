#include "presentation_theme.hpp"

int main()
{
    using namespace potreby::ui;

    if (panelShadowOffset < 0 || panelShadowOffset > 8) return 1;
    if (minimumControlTarget < 44) return 2;
    if (spacingUnit != 4) return 3;

    if (signalYellow.r != 255 || signalYellow.g != 214 || signalYellow.b != 0) return 4;
    if (panelSurface.r != 14 || panelSurface.g != 14 || panelSurface.b != 14) return 5;
    if (panelSurfaceRaised.r != 36 || panelSurfaceRaised.g != 36 || panelSurfaceRaised.b != 36) return 6;
    if (textPrimary.r != 255 || textPrimary.g != 255 || textPrimary.b != 255) return 7;
    if (textSecondary.r < 220 || textSecondary.g < 220 || textSecondary.b < 220) return 8;
    if (panelOutlineActive.r != signalYellow.r || panelOutlineActive.g != signalYellow.g
        || panelOutlineActive.b != signalYellow.b) return 9;

    return 0;
}
