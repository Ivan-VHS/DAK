#include "foundry_layout_engine.hpp"
#include "native_mora_theme.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>
#include <QtQml/qqml.h>

int main(int argc, char *argv[])
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("DAK UI Foundry"));
    QGuiApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));

    qmlRegisterType<FoundryLayoutEngine>("DAK.UIFoundry.Native", 1, 0, "LayoutEngine");

    NativeMoraTheme visualProfile;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("NativeMoraTheme"), &visualProfile);
    engine.addImportPath(QStringLiteral("qrc:/qml"));
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) return 1;
    return application.exec();
}
