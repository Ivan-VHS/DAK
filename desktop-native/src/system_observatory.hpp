#pragma once

#include "host_telemetry.hpp"

#include <QWidget>

class QLabel;
class QProgressBar;

namespace dak::desktop {

class SparklineWidget;

class SystemObservatoryPanel final : public QWidget {
public:
    explicit SystemObservatoryPanel(QWidget *parent = nullptr);

private:
    void refresh();

    HostTelemetrySampler sampler_;

    QLabel *cpuValue_ = nullptr;
    QLabel *cpuDetail_ = nullptr;
    QProgressBar *cpuBar_ = nullptr;
    SparklineWidget *cpuHistory_ = nullptr;

    QLabel *memoryValue_ = nullptr;
    QLabel *memoryDetail_ = nullptr;
    QProgressBar *memoryBar_ = nullptr;
    SparklineWidget *memoryHistory_ = nullptr;

    QLabel *storageValue_ = nullptr;
    QLabel *storageDetail_ = nullptr;
    QProgressBar *storageBar_ = nullptr;
    SparklineWidget *storageHistory_ = nullptr;

    QLabel *cpuProviderState_ = nullptr;
    QLabel *memoryProviderState_ = nullptr;
    QLabel *storageProviderState_ = nullptr;
    QLabel *updatedAt_ = nullptr;
    QLabel *overallState_ = nullptr;
};

} // namespace dak::desktop
