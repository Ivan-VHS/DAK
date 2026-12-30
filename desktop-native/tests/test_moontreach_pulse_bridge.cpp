#include "moontreach_pulse_bridge.hpp"

#include <QApplication>
#include <QDateTime>
#include <QFrame>
#include <QLabel>
#include <QWidget>

namespace {

int findState(const MoonTreachPulseSnapshot &snapshot, const QString &id)
{
    for (qsizetype index = 0; index < snapshot.components.size(); ++index) {
        if (snapshot.components.at(index).id == id) {
            if (snapshot.components.at(index).state == QStringLiteral("healthy")) return 1;
            if (snapshot.components.at(index).state == QStringLiteral("degraded")) return 2;
            if (snapshot.components.at(index).state == QStringLiteral("critical")) return 3;
            return 0;
        }
    }
    return -1;
}

} // namespace

int main(int argc, char **argv)
{
    QApplication application(argc, argv);

    SystemPulseSnapshot unavailable;
    unavailable.updatedAt = QStringLiteral("12:00:00");
    const MoonTreachPulseSnapshot unknown = projectSystemPulseToMoonTreach(unavailable);
    if (unknown.components.size() != 13) return 1;
    if (unknown.evidencedComponentCount != 0 || !unknown.risks.isEmpty() ||
        !unknown.improvements.isEmpty()) return 2;
    if (findState(unknown, QStringLiteral("storage")) != 0) return 3;
    if (findState(unknown, QStringLiteral("kernel")) != 0) return 4;

    SystemPulseSnapshot healthy;
    healthy.storageAvailable = true;
    healthy.storageUsagePercent = 72;
    healthy.storageFreeBytes = 1024;
    healthy.observedAt = QStringLiteral("2026-12-27T00:00:00Z");
    healthy.explanation = QStringLiteral("Root volume is below the warning threshold.");
    const MoonTreachPulseSnapshot stable = projectSystemPulseToMoonTreach(healthy);
    if (stable.evidencedComponentCount != 1 || findState(stable, QStringLiteral("storage")) != 1) return 5;
    if (!stable.risks.isEmpty() || !stable.improvements.isEmpty()) return 6;
    if (findState(stable, QStringLiteral("desktop")) != 0) return 7;

    healthy.storageUsagePercent = 92;
    const MoonTreachPulseSnapshot warning = projectSystemPulseToMoonTreach(healthy);
    if (findState(warning, QStringLiteral("storage")) != 2) return 8;
    if (warning.risks.size() != 1 || warning.risks.first().severity != QStringLiteral("high")) return 9;
    if (warning.improvements.size() != 1 ||
        warning.improvements.first().priority != QStringLiteral("high") ||
        warning.improvements.first().state != QStringLiteral("suggested")) return 10;
    if (!warning.risks.first().observedSignals.join(QLatin1Char(' ')).contains(QStringLiteral("92"))) return 11;

    healthy.storageUsagePercent = 97;
    const MoonTreachPulseSnapshot critical = projectSystemPulseToMoonTreach(healthy);
    if (findState(critical, QStringLiteral("storage")) != 3) return 12;
    if (critical.risks.first().severity != QStringLiteral("critical") ||
        critical.improvements.first().priority != QStringLiteral("critical")) return 13;

    QWidget *panel = createMoonTreachPulsePanel();
    if (panel == nullptr || panel->objectName() != QStringLiteral("moontreachPulsePanel")) {
        delete panel;
        return 14;
    }
    bool evidenceCountOk = false;
    const int evidenceCount = panel->property("moontreachEvidenceCount").toInt(&evidenceCountOk);
    const auto nodes = panel->findChildren<QFrame *>(QStringLiteral("moontreachPulseNode"));
    if (!evidenceCountOk || evidenceCount > 1 || nodes.size() != 13 ||
        panel->findChild<QLabel *>(QStringLiteral("moontreachPulseSummary")) == nullptr ||
        panel->findChild<QLabel *>(QStringLiteral("moontreachPulseRisk")) == nullptr ||
        panel->findChild<QLabel *>(QStringLiteral("moontreachPulseImprovement")) == nullptr) {
        delete panel;
        return 15;
    }
    delete panel;
    return 0;
}
