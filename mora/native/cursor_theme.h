#ifndef DAK_MORA_CURSOR_THEME_H
#define DAK_MORA_CURSOR_THEME_H
#include <QCursor>
#include <QString>
#include <QStringList>
#include <Qt>
namespace dak::mora {
QStringList cursorThemeNames();
bool hasCursorTheme(const QString& themeId);
QCursor cursorForShape(const QString& themeId, Qt::CursorShape shape, int size = 24);
QCursor cursorForRole(const QString& themeId, const QString& roleId, int size = 24);
void applyCursorTheme(const QString& themeId, int size = 24);
}
#endif
