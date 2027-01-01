#pragma once

#include <QPushButton>
#include <QString>
#include <QtGlobal>

enum class MoraPulseTone {
    Neutral,
    Healthy,
    Warning,
    Critical
};

struct MoraPulseSnapshot {
    int rootFreePercent = -1;
    quint64 rootFreeBytes = 0U;
    quint64 rootTotalBytes = 0U;
    MoraPulseTone tone = MoraPulseTone::Neutral;
    QString storageLabel = QStringLiteral("HOST FS · UNKNOWN");
    QString details;
};

MoraPulseSnapshot makeMoraPulseSnapshot(
    qint64 totalBytes,
    qint64 availableBytes,
    const QString &hostOs,
    const QString &hostKernel,
    const QString &architecture,
    int logicalCpuThreads);

MoraPulseSnapshot readMoraPulseHostSnapshot();

class MoraPulseButton final : public QPushButton {
public:
    explicit MoraPulseButton(QWidget *parent = nullptr);

    void setSnapshot(const MoraPulseSnapshot &snapshot);
    void refreshFromHost();
};
