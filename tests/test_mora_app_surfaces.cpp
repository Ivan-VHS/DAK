#include "app_surfaces.h"

#include <QApplication>
#include <QDebug>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char** argv)
{
    QApplication application(argc, argv);
    const QStringList applicationIds{
        QStringLiteral("cockos"), QStringLiteral("kavun"), QStringLiteral("kabon"),
        QStringLiteral("gloverty"), QStringLiteral("po"), QStringLiteral("illidia"),
        QStringLiteral("unify")
    };

    for (const QString& id : applicationIds) {
        if (!DakAppSurfaces::supports(id)) {
            qCritical() << "Surface missing from registry:" << id;
            return 1;
        }
        QWidget host;
        QVBoxLayout layout(&host);
        DakAppSurfaces::build(id, &layout, &host, nullptr);
        const QString objectName = QStringLiteral("dak-app-surface-") + id;
        QWidget* surface = host.findChild<QWidget*>(objectName);
        if (surface == nullptr || surface->layout() == nullptr
            || surface->findChildren<QWidget*>().isEmpty()) {
            qCritical() << "Native app surface did not build a usable widget tree:" << id;
            return 2;
        }
    }

    if (DakAppSurfaces::supports(QStringLiteral("untrusted-app"))) {
        qCritical() << "Unknown app identifier was accepted.";
        return 3;
    }

    qInfo() << "DAK_MORA_SEVEN_NATIVE_APPS:PASS";
    return 0;
}
