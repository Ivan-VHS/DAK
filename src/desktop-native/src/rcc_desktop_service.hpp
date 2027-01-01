#pragma once

#include "duck/runtime_capability_completion.h"

#include <QElapsedTimer>
#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <cstdint>

struct RccDeviceView {
    QString id;
    QString sourceId;
    QString name;
    QString deviceClass;
    QString provider;
    QStringList operations;
    std::uint64_t generation = 0u;
    bool bound = false;
};

struct RccInventorySnapshot {
    QVector<RccDeviceView> devices;
    QStringList providerStatus;
    std::uint64_t revision = 0u;
    int advertisedOperationCount = 0;
    bool ready = false;
    QString status;
};

struct RccRequestResult {
    bool accepted = false;
    std::uint64_t taskId = 0u;
    std::uint64_t taskGeneration = 0u;
    QString taskState;
    QString message;
};

class RccDesktopService final {
public:
    RccDesktopService();

    bool ready() const;
    const RccInventorySnapshot &refresh();
    const RccInventorySnapshot &snapshot() const;
    RccRequestResult requestAdvancedHeadphoneSettings(const QString &endpointId);

private:
    std::uint64_t generationFor(const QString &coreId, const QSet<QString> &presentNow);
    void appendDevice(
        QVector<duck_rcc_device> &records,
        QSet<QString> &presentNow,
        const QString &sourceId,
        const QString &name,
        const QString &provider,
        duck_rcc_device_class deviceClass,
        duck_rcc_device_state state,
        const QStringList &operations,
        const QString &coreIdOverride = QString()
    );

    duck_rcc_runtime runtime_{};
    bool initialized_ = false;
    std::uint64_t inventoryRevision_ = 0u;
    std::uint64_t requestCounter_ = 0u;
    QElapsedTimer monotonicClock_;
    QHash<QString, std::uint64_t> generations_;
    QSet<QString> previousPresent_;
    RccInventorySnapshot snapshot_;
};
