#include "mora_pulse.hpp"

#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>
#include <QStyle>
#include <QStringList>

#include <algorithm>

namespace {

QString toneName(MoraPulseTone tone)
{
    switch (tone) {
    case MoraPulseTone::Healthy:
        return QStringLiteral("healthy");
    case MoraPulseTone::Warning:
        return QStringLiteral("warning");
    case MoraPulseTone::Critical:
        return QStringLiteral("critical");
    case MoraPulseTone::Neutral:
    default:
        return QStringLiteral("neutral");
    }
}

QString humanBytes(quint64 bytes)
{
    static const QStringList units = {
        QStringLiteral("B"), QStringLiteral("KiB"), QStringLiteral("MiB"),
        QStringLiteral("GiB"), QStringLiteral("TiB")
    };

    double amount = static_cast<double>(bytes);
    qsizetype unit = 0;
    while (amount >= 1024.0 && unit + 1 < units.size()) {
        amount /= 1024.0;
        ++unit;
    }

    const int precision = unit > 0 && amount < 10.0 ? 1 : 0;
    return QStringLiteral("%1 %2")
        .arg(QString::number(amount, 'f', precision), units.at(unit));
}

QString availableOrUnknown(const QString &value)
{
    return value.trimmed().isEmpty() ? QStringLiteral("unavailable") : value.trimmed();
}

} // namespace

MoraPulseSnapshot makeMoraPulseSnapshot(
    qint64 totalBytes,
    qint64 availableBytes,
    const QString &hostOs,
    const QString &hostKernel,
    const QString &architecture,
    int logicalCpuThreads)
{
    MoraPulseSnapshot snapshot;
    const bool storageAvailable = totalBytes > 0 && availableBytes >= 0;

    if (storageAvailable) {
        const quint64 total = static_cast<quint64>(totalBytes);
        const quint64 reportedFree = static_cast<quint64>(availableBytes);
        const quint64 free = std::min(reportedFree, total);
        const long double freeRatio =
            (static_cast<long double>(free) * 100.0L) / static_cast<long double>(total);

        snapshot.rootTotalBytes = total;
        snapshot.rootFreeBytes = free;
        snapshot.rootFreePercent = static_cast<int>(freeRatio);
        snapshot.storageLabel = QStringLiteral("HOST FS · %1% FREE")
            .arg(snapshot.rootFreePercent);

        if (snapshot.rootFreePercent <= 5) {
            snapshot.tone = MoraPulseTone::Critical;
        } else if (snapshot.rootFreePercent <= 15) {
            snapshot.tone = MoraPulseTone::Warning;
        } else {
            snapshot.tone = MoraPulseTone::Healthy;
        }
    }

    QStringList details;
    details << QStringLiteral("MORA PULSE — read-only host diagnostics");
    details << QStringLiteral("Session: HOST PREVIEW (this is not a kernel-launched DAK session)");
    details << QStringLiteral("Host OS: %1").arg(availableOrUnknown(hostOs));
    details << QStringLiteral("Host kernel: %1").arg(availableOrUnknown(hostKernel));
    details << QStringLiteral("Architecture: %1").arg(availableOrUnknown(architecture));
    details << QStringLiteral("Logical CPU threads: %1")
        .arg(logicalCpuThreads > 0 ? QString::number(logicalCpuThreads) : QStringLiteral("unavailable"));

    if (storageAvailable) {
        details << QStringLiteral("Host root filesystem: %1 free of %2 (%3% free)")
            .arg(humanBytes(snapshot.rootFreeBytes),
                 humanBytes(snapshot.rootTotalBytes),
                 QString::number(snapshot.rootFreePercent));
    } else {
        details << QStringLiteral("Host root filesystem: unavailable");
    }

    details << QStringLiteral("Native kernel telemetry provider: NOT ATTACHED");
    details << QStringLiteral("Native service bus provider: NOT ATTACHED");
    details << QStringLiteral("No kernel, process, device or service state is inferred from host metrics.");
    snapshot.details = details.join(QLatin1Char('\n'));
    return snapshot;
}

MoraPulseSnapshot readMoraPulseHostSnapshot()
{
    const QStorageInfo root = QStorageInfo::root();
    const bool rootReady = root.isValid() && root.isReady();
    const qint64 totalBytes = rootReady ? root.bytesTotal() : 0;
    const qint64 availableBytes = rootReady ? root.bytesAvailable() : -1;

    return makeMoraPulseSnapshot(
        totalBytes,
        availableBytes,
        QSysInfo::prettyProductName(),
        QSysInfo::kernelVersion(),
        QSysInfo::currentCpuArchitecture(),
        QThread::idealThreadCount());
}

MoraPulseButton::MoraPulseButton(QWidget *parent)
    : QPushButton(parent)
{
    setObjectName(QStringLiteral("moraPulseButton"));
    setMinimumWidth(210);
    setMaximumWidth(330);
    setMinimumHeight(40);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(QStringLiteral("Mora Pulse — system status"));
    setAccessibleDescription(QStringLiteral(
        "Shows read-only host session and filesystem status. Activate to open the System page."));
    setStyleSheet(QStringLiteral(R"QSS(
        QPushButton#moraPulseButton {
            background: #111315;
            color: #F5F5F5;
            border: 1px solid #34373D;
            border-radius: 10px;
            padding: 7px 11px;
            text-align: left;
            font-size: 10px;
            font-weight: 700;
        }
        QPushButton#moraPulseButton[pulseTone="healthy"] {
            border-color: #315A40;
        }
        QPushButton#moraPulseButton[pulseTone="warning"] {
            border-color: #806500;
        }
        QPushButton#moraPulseButton[pulseTone="critical"] {
            border-color: #8B3C36;
        }
        QPushButton#moraPulseButton:hover {
            border-color: #FFD700;
        }
        QPushButton#moraPulseButton:focus {
            border: 2px solid #FFD700;
        }
        QPushButton#moraPulseButton:pressed {
            background: #202226;
        }
    )QSS"));
    refreshFromHost();
}

void MoraPulseButton::setSnapshot(const MoraPulseSnapshot &snapshot)
{
    QString label = QStringLiteral("●  MORA PULSE  ·  HOST");
    if (snapshot.rootFreePercent >= 0) {
        label += QStringLiteral("  ·  ROOT %1% FREE").arg(snapshot.rootFreePercent);
    }

    setText(label);
    setToolTip(snapshot.details + QStringLiteral("\n\nClick to open the SYSTEM page."));
    setAccessibleDescription(snapshot.details);
    setProperty("pulseTone", toneName(snapshot.tone));

    if (style() != nullptr) {
        style()->unpolish(this);
        style()->polish(this);
    }
    update();
}

void MoraPulseButton::refreshFromHost()
{
    setSnapshot(readMoraPulseHostSnapshot());
}
