#include "desktop_window.hpp"

#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QWidget>

#include <dak/continuum_state.h>

#include <iostream>
#include <utility>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QApplication::setApplicationName(QStringLiteral("Mora Native Desktop Contract"));
    QApplication::setQuitOnLastWindowClosed(false);

    ApplicationCatalog catalog;
    const QString root = QString::fromUtf8(DAK_SOURCE_ROOT);
    QString error;
    if (!ApplicationCatalog::load(root, &catalog, &error)) {
        std::cerr << "catalog load failed: " << error.toStdString() << '\n';
        return 1;
    }

    dak_global_state_store *continuum = dak_global_state_create(1u);
    if (continuum == nullptr) return 2;

    DesktopWindow window(std::move(catalog), continuum);
    window.resize(1440, 900);
    window.show();
    app.processEvents();

    const auto require = [](bool condition, const char *message) {
        if (!condition) std::cerr << message << '\n';
        return condition;
    };

    bool ok = true;
    for (const char *name : {
        "topSystemBar",
        "leftAppRail",
        "workspaceCanvas",
        "rightOrbitRail",
        "dockBar"
    }) {
        ok = require(window.findChild<QWidget *>(QString::fromUtf8(name)) != nullptr,
                     "missing shell region") && ok;
    }

    auto *workspace = window.findChild<QComboBox *>(QStringLiteral("workspaceSelector"));
    ok = require(workspace != nullptr, "missing workspace selector") && ok;
    ok = require(workspace != nullptr && workspace->count() == 4,
                 "expected four local workspace profiles") && ok;

    ok = require(window.findChild<QWidget *>(QStringLiteral("desktopGlobalSearch")) != nullptr,
                 "missing global app search") && ok;
    ok = require(window.findChild<QWidget *>(QStringLiteral("applicationGridScroll")) != nullptr,
                 "missing native application grid") && ok;

    for (const char *name : {"notificationsButton", "quickSettingsButton", "startButton"}) {
        ok = require(window.findChild<QPushButton *>(QString::fromUtf8(name)) != nullptr,
                     "missing shell action") && ok;
    }

    ok = require(window.findChild<QLabel *>(QStringLiteral("continuumStatus")) != nullptr,
                 "missing host context status") && ok;

    if (workspace != nullptr) {
        workspace->setCurrentIndex(1);
        app.processEvents();
        workspace->setCurrentIndex(2);
        app.processEvents();
        workspace->setCurrentIndex(3);
        app.processEvents();
        workspace->setCurrentIndex(0);
        app.processEvents();
    }

    window.close();
    app.processEvents();
    dak_global_state_destroy(continuum);
    return ok ? 0 : 3;
}
