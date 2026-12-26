#include "system_pulse.hpp"

#include <QApplication>
#include <QLabel>
#include <QWidget>

int main(int argc, char **argv)
{
    QApplication application(argc, argv);

    const SystemPulseSnapshot snapshot = collectSystemPulse();
    if (snapshot.platform.trimmed().isEmpty()) return 1;
    if (snapshot.processor.trimmed().isEmpty()) return 2;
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
    return 0;
}
