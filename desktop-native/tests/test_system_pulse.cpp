#include "system_pulse.hpp"

#include <QApplication>
#include <QDateTime>
#include <QLabel>
#include <QWidget>
#include <QPushButton>

int main(int argc, char **argv)
{
    QApplication application(argc, argv);

    const SystemPulseSnapshot snapshot = collectSystemPulse();
    if (snapshot.platform.trimmed().isEmpty()) return 1;
    if (snapshot.processor.trimmed().isEmpty()) return 2;
    if (!QDateTime::fromString(snapshot.observedAt, Qt::ISODateWithMs).isValid()) return 10;
    if (snapshot.state != QStringLiteral("STABLE") &&
        snapshot.state != QStringLiteral("ATTENTION") &&
        snapshot.state != QStringLiteral("CRITICAL") &&
        snapshot.state != QStringLiteral("LIMITED")) {
        return 3;
    }
    if (snapshot.storageAvailable &&
        (snapshot.storageUsagePercent < 0 || snapshot.storageUsagePercent > 100 ||
         snapshot.storageTotalBytes <= 0 ||
         snapshot.storageFreeBytes > snapshot.storageTotalBytes)) {
        return 4;
    }

    QWidget *panel = createSystemPulsePanel();
    if (panel == nullptr || panel->objectName() != QStringLiteral("moraPulsePanel")) {
        delete panel;
        return 5;
    }
    if (panel->findChild<QLabel *>(QStringLiteral("moraPulseStatus")) == nullptr) {
        delete panel;
        return 6;
    }

    delete panel;

    QPushButton *indicator = createSystemPulseIndicator();
    if (indicator == nullptr ||
        indicator->objectName() != QStringLiteral("moraPulseIndicator")) {
        delete indicator;
        return 7;
    }
    const QString indicatorState = indicator->property("pulseState").toString();
    if (indicatorState != QStringLiteral("STABLE") &&
        indicatorState != QStringLiteral("ATTENTION") &&
        indicatorState != QStringLiteral("CRITICAL") &&
        indicatorState != QStringLiteral("LIMITED")) {
        delete indicator;
        return 8;
    }
    if (indicator->toolTip().isEmpty() || indicator->accessibleName().isEmpty()) {
        delete indicator;
        return 9;
    }
    delete indicator;
    return 0;
}
