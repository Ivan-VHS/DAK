#include "window_taskbar.hpp"

#include <QApplication>
#include <QDialog>
#include <QToolButton>
#include <QWidget>

#include <iostream>

namespace {
bool require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
    }
    return condition;
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QApplication::setApplicationName(QStringLiteral("Mora Window Taskbar Contract"));

    QWidget shell;
    shell.setWindowTitle(QStringLiteral("DAK Mora Shell"));
    shell.resize(1280, 800);
    shell.show();

    WindowTaskbarController taskbar(&shell, &shell);

    QDialog files(&shell);
    files.setWindowTitle(QStringLiteral("DAK Files"));
    files.resize(480, 360);
    files.show();

    QDialog settings(&shell);
    settings.setWindowTitle(QStringLiteral("System Settings"));
    settings.resize(520, 420);
    settings.show();

    app.processEvents();
    taskbar.refreshNow();

    bool ok = true;
    ok = require(taskbar.widget() != nullptr, "taskbar widget was not created") && ok;
    ok = require(taskbar.windowCount() == 2, "expected two visible child windows") && ok;
    ok = require(taskbar.widget()->findChildren<QToolButton *>(
        QStringLiteral("windowTaskButton")).size() == 2,
        "expected one switcher button per open window") && ok;

    taskbar.minimizeAll();
    app.processEvents();
    ok = require(files.isMinimized() && settings.isMinimized(),
        "minimize-all must minimize every managed window") && ok;

    taskbar.restoreAll();
    app.processEvents();
    ok = require(!files.isMinimized() && !settings.isMinimized(),
        "restore-all must restore minimized windows") && ok;

    taskbar.arrangeTiled();
    app.processEvents();
    ok = require(files.geometry().isValid() && settings.geometry().isValid(),
        "tiled arrangement must preserve valid window geometry") && ok;

    taskbar.arrangeCascade();
    app.processEvents();
    ok = require(files.geometry().isValid() && settings.geometry().isValid(),
        "cascade arrangement must preserve valid window geometry") && ok;

    files.close();
    app.processEvents();
    taskbar.refreshNow();
    ok = require(taskbar.windowCount() == 1,
        "closed windows must disappear from the taskbar") && ok;

    settings.close();
    shell.close();
    app.processEvents();
    return ok ? 0 : 1;
}
