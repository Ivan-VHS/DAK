#ifndef DAK_MORA_CURSOR_PACK_H
#define DAK_MORA_CURSOR_PACK_H
#include <QCursor>
class QApplication;
class QWidget;
class QString;
namespace DakCursorPack {
enum class Kind : int {
    Arrow = 0, Text, Busy, Wait, ResizeHorizontal, ResizeVertical,
    ResizeDiagonalNWSE, ResizeDiagonalNESW, Move, Grab, Precision,
    Forbidden, Link, Help, Select, Progress, Count
};
QCursor createCursor(Kind kind, int size = 32, int frame = 0);
Kind kindForWidget(const QWidget* widget);
void setCursor(QWidget* widget, Kind kind, int size, bool animated);
void applyToWidget(QWidget* root, int size, bool enabled, bool animationsEnabled);
void applyToApplication(QApplication* application, int size,
                        bool enabled, bool animationsEnabled);
bool selfTest(QString* failure = nullptr);
int supportedCursorCount();
}
#endif
