#include "native_surface_theme.hpp"

#include <QApplication>
#include <QColor>
#include <QString>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);

    const QPalette palette = dak::ui::nativeSurfacePalette();
    if (palette.color(QPalette::Window) != QColor("#080808")) return 1;
    if (palette.color(QPalette::Text) != QColor("#FFFFFF")) return 2;
    if (palette.color(QPalette::Highlight) != QColor("#FFE600")) return 3;
    if (palette.color(QPalette::HighlightedText) != QColor("#080808")) return 4;

    const QString style = dak::ui::nativeSurfaceStyleSheet();
    if (!style.contains(QStringLiteral("QPushButton#primaryButton"))) return 5;
    if (!style.contains(QStringLiteral("QPushButton:focus"))) return 6;

    dak::ui::applyNativeSurfaceTheme(application);
    if (application.palette().color(QPalette::Highlight) != QColor("#FFE600")) return 7;
    return 0;
}
