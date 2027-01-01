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
    taskbar.setActiveWorkspace(QStringLiteral("DAK"));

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
    ok = require(taskbar.windowCount() == 2, "expected two visible DAK workspace windows") && ok;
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

    taskbar.setActiveWorkspace(QStringLiteral("DEV"));
    app.processEvents();
    ok = require(!files.isVisible() && !settings.isVisible(),
        "switching workspaces must hide windows assigned to the previous workspace") && ok;
    ok = require(taskbar.windowCount() == 0,
        "taskbar must show only windows in the active workspace") && ok;

    QDialog terminal(&shell);
    terminal.setWindowTitle(QStringLiteral("DAK Terminal"));
    terminal.resize(480, 360);
    terminal.show();
    app.processEvents();
    taskbar.refreshNow();
    ok = require(taskbar.windowCount() == 1,
        "new windows must be assigned to the active workspace") && ok;

    taskbar.setActiveWorkspace(QStringLiteral("DAK"));
    app.processEvents();
    ok = require(files.isVisible() && settings.isVisible() && !terminal.isVisible(),
        "switching back must restore prior windows and hide the DEV window") && ok;
    ok = require(taskbar.windowCount() == 2,
        "taskbar must restore the previous workspace's window buttons") && ok;

    taskbar.moveToWorkspace(&files, QStringLiteral("GAMES"));
    app.processEvents();
    ok = require(!files.isVisible() && settings.isVisible(),
        "moving a window to another workspace must hide it from the current workspace") && ok;

    taskbar.setActiveWorkspace(QStringLiteral("GAMES"));
    app.processEvents();
    ok = require(files.isVisible() && !settings.isVisible(),
        "moved window must appear in its destination workspace") && ok;

    taskbar.setActiveWorkspace(QStringLiteral("DAK"));
    app.processEvents();
    settings.close();
    app.processEvents();
    taskbar.setActiveWorkspace(QStringLiteral("DEV"));
    app.processEvents();
    terminal.close();
    app.processEvents();
    taskbar.setActiveWorkspace(QStringLiteral("GAMES"));
    app.processEvents();
    files.close();
    app.processEvents();
    taskbar.refreshNow();
    ok = require(taskbar.windowCount() == 0,
        "closed windows must disappear from the taskbar") && ok;

    taskbar.setActiveWorkspace(QStringLiteral("DAK"));
    app.processEvents();
    ok = require(taskbar.windowCount() == 0,
        "closed windows must not be resurrected when returning to their former workspace") && ok;

    shell.close();
    app.processEvents();
    return ok ? 0 : 1;
}
