#include "rcc_desktop_service.hpp"
#include "linux_hardware_inventory.hpp"

#include "native_hardware.hpp"

#include <QCryptographicHash>
#include <QDateTime>
#include <QGuiApplication>
#include <QNetworkInterface>
#include <QScreen>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace {

bool copy_ascii(char *destination, std::size_t capacity, const QString &value)
{
    if (destination == nullptr || capacity == 0u) return false;
    const QByteArray bytes = value.toLatin1();
    if (bytes.isEmpty() || static_cast<std::size_t>(bytes.size()) >= capacity) return false;
    for (const unsigned char byte : bytes) {
        if (byte < 0x20u || byte > 0x7eu) return false;
    }
    std::memcpy(destination, bytes.constData(), static_cast<std::size_t>(bytes.size()));
    destination[bytes.size()] = '\0';
    return true;
}

QString stable_core_id(const QString &raw)
{
    const QByteArray bytes = raw.toUtf8();
    bool ascii = !bytes.isEmpty();
    for (const unsigned char byte : bytes) {
        if (byte < 0x20u || byte > 0x7eu) {
            ascii = false;
            break;
        }
    }
    if (ascii && bytes.size() < static_cast<qsizetype>(DUCK_RCC_DEVICE_ID_CAP)) {
        return QString::fromLatin1(bytes);
    }
    const QByteArray digest = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
    return QStringLiteral("host.device.%1").arg(QString::fromLatin1(digest.left(40)));
}

QString class_label(duck_rcc_device_class value)
{
    switch (value) {
    case DUCK_RCC_CLASS_AUDIO: return QStringLiteral("Audio");
    case DUCK_RCC_CLASS_INPUT: return QStringLiteral("Input");
    case DUCK_RCC_CLASS_DISPLAY: return QStringLiteral("Display");
    case DUCK_RCC_CLASS_COMPUTE: return QStringLiteral("Compute");
    case DUCK_RCC_CLASS_NETWORK: return QStringLiteral("Network");
    case DUCK_RCC_CLASS_STORAGE: return QStringLiteral("Storage");
    case DUCK_RCC_CLASS_POWER: return QStringLiteral("Power");
    case DUCK_RCC_CLASS_SENSOR: return QStringLiteral("Sensor");
    case DUCK_RCC_CLASS_USB: return QStringLiteral("USB");
    case DUCK_RCC_CLASS_PCI: return QStringLiteral("PCI");
    case DUCK_RCC_CLASS_PLATFORM: return QStringLiteral("Platform");
    case DUCK_RCC_CLASS_APPLICATION_SERVICE: return QStringLiteral("Service");
    case DUCK_RCC_CLASS_UNKNOWN:
        return QStringLiteral("Unknown");
    }
    return QStringLiteral("Unknown");
}

QString provider_title(const QString &name, int count)
{
    return QStringLiteral("%1 · %2").arg(name).arg(count);
}

} // namespace

RccDesktopService::RccDesktopService()
{
    monotonicClock_.start();
    initialized_ = duck_rcc_runtime_init(&runtime_) == DUCK_RCC_OK;
    snapshot_.ready = initialized_;
    snapshot_.status = initialized_
        ? QStringLiteral("Native RCC task manager ready")
        : QStringLiteral("Native RCC task manager could not initialize");
}

bool RccDesktopService::ready() const
{
    return initialized_;
}

const RccInventorySnapshot &RccDesktopService::snapshot() const
{
    return snapshot_;
}

std::uint64_t RccDesktopService::generationFor(
    const QString &coreId,
    const QSet<QString> &presentNow)
{
    std::uint64_t &generation = generations_[coreId];
    if (!previousPresent_.contains(coreId) || generation == 0u) {
        if (generation == std::numeric_limits<std::uint64_t>::max()) return 0u;
        ++generation;
    }
    (void)presentNow;
    return generation;
}

void RccDesktopService::appendDevice(
    QVector<duck_rcc_device> &records,
    QSet<QString> &presentNow,
    const QString &sourceId,
    const QString &name,
    const QString &provider,
    duck_rcc_device_class deviceClass,
    duck_rcc_device_state state,
    const QStringList &operations,
    const QString &coreIdOverride)
{
    if (records.size() >= static_cast<qsizetype>(DUCK_RCC_MAX_DEVICES) ||
        sourceId.isEmpty() || operations.isEmpty()) return;

    const QString coreId = coreIdOverride.isEmpty() ? stable_core_id(sourceId) : coreIdOverride;
    if (presentNow.contains(coreId)) return;

    duck_rcc_device record{};
    QString descriptorName = name.trimmed();
    const QByteArray encodedName = descriptorName.toLatin1();
    if (descriptorName.isEmpty() ||
        encodedName.isEmpty() ||
        encodedName.size() >= static_cast<qsizetype>(DUCK_RCC_NAME_CAP) ||
        QString::fromLatin1(encodedName) != descriptorName) {
        descriptorName = class_label(deviceClass).replace(QLatin1Char(' '), QLatin1Char('_'));
    }
    if (!copy_ascii(record.instance_id, sizeof(record.instance_id), coreId) ||
        !copy_ascii(record.display_name, sizeof(record.display_name), descriptorName) ||
        !copy_ascii(record.provider_id, sizeof(record.provider_id), provider)) return;

    const std::uint64_t generation = generationFor(coreId, presentNow);
    if (generation == 0u || operations.size() > static_cast<qsizetype>(DUCK_RCC_MAX_DEVICE_OPERATIONS)) return;

    record.device_class = deviceClass;
    record.state = state;
    record.generation = generation;
    record.revision = inventoryRevision_ + 1u;
    record.operation_count = static_cast<std::uint8_t>(operations.size());
    QStringList acceptedOperations;
    for (int index = 0; index < operations.size(); ++index) {
        if (!copy_ascii(record.operations[index], sizeof(record.operations[index]), operations.at(index))) {
            return;
        }
        acceptedOperations.push_back(operations.at(index));
    }

    records.push_back(record);
    presentNow.insert(coreId);
    RccDeviceView view;
    view.id = coreId;
    view.sourceId = sourceId;
    view.name = name;
    view.deviceClass = class_label(deviceClass);
    view.provider = provider;
    view.operations = acceptedOperations;
    view.generation = generation;
    view.bound = state == DUCK_RCC_DEVICE_BOUND;
    snapshot_.devices.push_back(std::move(view));
}

const RccInventorySnapshot &RccDesktopService::refresh()
{
    snapshot_ = {};
    snapshot_.ready = initialized_;
    if (!initialized_) {
        snapshot_.status = QStringLiteral("Native RCC task manager unavailable");
        return snapshot_;
    }

    QVector<duck_rcc_device> records;
    QSet<QString> presentNow;
    QStringList providers;

    const auto audioEndpoints = dak::hardware::list_audio_endpoints();
    for (const dak::hardware::AudioEndpoint &endpoint : audioEndpoints) {
        appendDevice(records, presentNow,
            QStringLiteral("audio:%1").arg(QString::fromStdString(endpoint.id)),
            QString::fromStdString(endpoint.name),
            QStringLiteral("host.audio.endpoint"),
            DUCK_RCC_CLASS_AUDIO,
            endpoint.active ? DUCK_RCC_DEVICE_BOUND : DUCK_RCC_DEVICE_OFFLINE,
            {QStringLiteral("audio.endpoint.inspect"),
             QStringLiteral("audio.endpoint.pcm_output")},
            stable_core_id(QStringLiteral("audio:%1").arg(QString::fromStdString(endpoint.id))));
    }
    providers.push_back(provider_title(QStringLiteral("Audio output endpoints"), audioEndpoints.size()));

    const auto gamepads = dak::hardware::read_gamepads();
    int connectedGamepads = 0;
    for (const dak::hardware::GamepadState &gamepad : gamepads) {
        if (!gamepad.connected) continue;
        ++connectedGamepads;
        QStringList operations{QStringLiteral("input.gamepad.read")};
        if (gamepad.supports_vibration) operations.push_back(QStringLiteral("input.gamepad.vibrate"));
        const QString id = QStringLiteral("gamepad:%1:%2")
            .arg(QString::fromStdString(gamepad.provider))
            .arg(gamepad.index);
        appendDevice(records, presentNow, id,
            QString::fromStdString(gamepad.name),
            QStringLiteral("host.gamepad.%1").arg(QString::fromStdString(gamepad.provider).toLower()),
            DUCK_RCC_CLASS_INPUT, DUCK_RCC_DEVICE_BOUND, operations);
    }
    providers.push_back(provider_title(QStringLiteral("Connected gamepads"), connectedGamepads));

    const dak::hardware::ComputeSample compute = dak::hardware::sample_compute_devices();
    int gpuDevices = 0;
    for (std::size_t index = 0; index < compute.adapters.size(); ++index) {
        const dak::hardware::ComputeAdapterSample &adapter = compute.adapters[index];
        QStringList operations{QStringLiteral("compute.adapter.inspect")};
        if (adapter.local_memory_available || adapter.shared_memory_available ||
            compute.gpu_counter_available) {
            operations.push_back(QStringLiteral("compute.gpu.telemetry"));
        }
        appendDevice(records, presentNow,
            QStringLiteral("gpu:dxgi:%1:%2").arg(static_cast<qulonglong>(index))
                .arg(QString::fromStdString(adapter.name)),
            QString::fromStdString(adapter.name),
            QStringLiteral("host.compute.dxgi"),
            DUCK_RCC_CLASS_COMPUTE, DUCK_RCC_DEVICE_BOUND, operations);
        ++gpuDevices;
    }
    int nvidiaDevices = 0;
    for (std::size_t index = 0; index < compute.nvidia_gpus.size(); ++index) {
        const dak::hardware::NvidiaGpuSample &gpu = compute.nvidia_gpus[index];
        QStringList operations{QStringLiteral("compute.adapter.inspect")};
        if (gpu.utilization_available || gpu.memory_available || gpu.temperature_available ||
            gpu.power_available || gpu.graphics_clock_available) {
            operations.push_back(QStringLiteral("compute.gpu.telemetry"));
        }
        appendDevice(records, presentNow,
            QStringLiteral("gpu:nvml:%1:%2").arg(static_cast<qulonglong>(index))
                .arg(QString::fromStdString(gpu.name)),
            QString::fromStdString(gpu.name),
            QStringLiteral("host.compute.nvml"),
            DUCK_RCC_CLASS_COMPUTE, DUCK_RCC_DEVICE_BOUND, operations);
        ++nvidiaDevices;
    }
    providers.push_back(provider_title(QStringLiteral("GPU adapters"), gpuDevices + nvidiaDevices));
    if (!compute.detail.empty()) {
        providers.push_back(QString::fromStdString(compute.detail));
    }

    const auto drivers = dak::hardware::list_manageable_drivers();
    int driverDevices = 0;
    for (const dak::hardware::DriverDevice &driver : drivers) {
        QStringList operations{QStringLiteral("device.driver.inspect")};
        if (driver.state_change_allowed) {
            operations.push_back(QStringLiteral("device.driver.state_change"));
        }
        const QString sourceId = QStringLiteral("driver:%1").arg(QString::fromStdString(driver.instance_id));
        appendDevice(records, presentNow, sourceId,
            QString::fromStdString(driver.description),
            QStringLiteral("host.driver.setupapi"),
            DUCK_RCC_CLASS_PCI,
            driver.started ? DUCK_RCC_DEVICE_BOUND : DUCK_RCC_DEVICE_DEGRADED,
            operations);
        ++driverDevices;
    }
    providers.push_back(provider_title(QStringLiteral("Manageable driver devices"), driverDevices));

    const QList<QNetworkInterface> networkInterfaces = QNetworkInterface::allInterfaces();
    int networkDevices = 0;
    for (const QNetworkInterface &interface : networkInterfaces) {
        if (!interface.isValid() || interface.flags().testFlag(QNetworkInterface::IsLoopBack)) continue;
        const QString id = QStringLiteral("network:%1").arg(interface.name());
        QStringList operations{QStringLiteral("network.interface.inspect")};
        if (!interface.addressEntries().isEmpty()) {
            operations.push_back(QStringLiteral("network.interface.addresses.read"));
        }
        appendDevice(records, presentNow, id, interface.humanReadableName(),
            QStringLiteral("host.qt.network"),
            DUCK_RCC_CLASS_NETWORK,
            interface.flags().testFlag(QNetworkInterface::IsUp)
                ? DUCK_RCC_DEVICE_BOUND : DUCK_RCC_DEVICE_DEGRADED,
            operations);
        ++networkDevices;
    }
    providers.push_back(provider_title(QStringLiteral("Network interfaces"), networkDevices));

    const QList<QStorageInfo> storageVolumes = QStorageInfo::mountedVolumes();
    int storageDevices = 0;
    for (const QStorageInfo &volume : storageVolumes) {
        if (!volume.isValid() || !volume.isReady()) continue;
        QString id = QString::fromUtf8(volume.device());
        if (id.isEmpty()) id = volume.rootPath();
        id = QStringLiteral("storage:%1").arg(id);
        appendDevice(records, presentNow, id, volume.displayName(),
            QStringLiteral("host.qt.storage"),
            DUCK_RCC_CLASS_STORAGE, DUCK_RCC_DEVICE_BOUND,
            {QStringLiteral("storage.volume.inspect"),
             QStringLiteral("storage.volume.capacity.read")});
        ++storageDevices;
    }
    providers.push_back(provider_title(QStringLiteral("Mounted storage volumes"), storageDevices));

    const QList<QScreen *> screens = QGuiApplication::screens();
    int displayDevices = 0;
    for (int index = 0; index < screens.size(); ++index) {
        QScreen *screen = screens.at(index);
        if (screen == nullptr) continue;
        const QString id = QStringLiteral("display:%1:%2")
            .arg(index).arg(screen->name());
        appendDevice(records, presentNow, id, screen->name(),
            QStringLiteral("host.qt.display"),
            DUCK_RCC_CLASS_DISPLAY, DUCK_RCC_DEVICE_BOUND,
            {QStringLiteral("display.screen.inspect"),
             QStringLiteral("display.screen.mode.read")});
        ++displayDevices;
    }
    providers.push_back(provider_title(QStringLiteral("Display outputs"), displayDevices));

    appendDevice(records, presentNow, QStringLiteral("platform:host-cpu"),
        QSysInfo::currentCpuArchitecture(),
        QStringLiteral("host.platform.cpu"),
        DUCK_RCC_CLASS_PLATFORM, DUCK_RCC_DEVICE_BOUND,
        {QStringLiteral("compute.cpu.inspect")});
    providers.push_back(QStringLiteral("CPU/architecture · %1 · %2 logical workers")
        .arg(QSysInfo::currentCpuArchitecture())
        .arg(QThread::idealThreadCount()));

#ifdef Q_OS_LINUX
    const QVector<LinuxHostDevice> linuxDevices = enumerate_linux_hardware_devices();
    for (const LinuxHostDevice &device : linuxDevices) {
        appendDevice(records, presentNow,
            device.instanceId, device.name, device.provider,
            device.deviceClass,
            device.bound ? DUCK_RCC_DEVICE_BOUND : DUCK_RCC_DEVICE_DEGRADED,
            device.operations, device.instanceId);
    }
    providers.push_back(provider_title(QStringLiteral("Linux sysfs PCI/USB/input/DRM/audio/Bluetooth/storage/power/sensors"),
                                       linuxDevices.size()));
#endif

    std::sort(records.begin(), records.end(), [](const duck_rcc_device &left,
                                                  const duck_rcc_device &right) {
        return std::strcmp(left.instance_id, right.instance_id) < 0;
    });

    std::uint64_t newRevision = inventoryRevision_;
    const duck_rcc_status status = duck_rcc_inventory_replace(
        &runtime_, records.constData(), static_cast<std::size_t>(records.size()),
        inventoryRevision_, &newRevision);
    if (status != DUCK_RCC_OK) {
        snapshot_.status = QStringLiteral("RCC inventory update failed: %1")
            .arg(QString::fromLatin1(duck_rcc_status_name(status)));
        snapshot_.providerStatus = providers;
        snapshot_.revision = inventoryRevision_;
        return snapshot_;
    }

    inventoryRevision_ = newRevision;
    previousPresent_ = presentNow;
    snapshot_.providerStatus = providers;
    snapshot_.revision = inventoryRevision_;
    snapshot_.advertisedOperationCount = 0;
    for (const RccDeviceView &device : snapshot_.devices) {
        snapshot_.advertisedOperationCount += device.operations.size();
    }
    snapshot_.status = QStringLiteral("Inventory revision %1 · %2 devices · %3 operations")
        .arg(static_cast<qulonglong>(inventoryRevision_))
        .arg(snapshot_.devices.size())
        .arg(snapshot_.advertisedOperationCount);
    return snapshot_;
}

RccRequestResult RccDesktopService::requestAdvancedHeadphoneSettings(const QString &endpointId)
{
    RccRequestResult result;
    if (!initialized_) {
        result.message = QStringLiteral("Native RCC runtime is unavailable.");
        return result;
    }

    const QString coreId = stable_core_id(QStringLiteral("audio:%1").arg(endpointId));
    duck_rcc_device device{};
    const QByteArray coreIdBytes = coreId.toLatin1();
    const duck_rcc_status lookup = duck_rcc_inventory_device_get(
        &runtime_, coreIdBytes.constData(), &device);
    if (lookup != DUCK_RCC_OK || device.device_class != DUCK_RCC_CLASS_AUDIO ||
        device.state != DUCK_RCC_DEVICE_BOUND) {
        result.message = QStringLiteral("The selected audio endpoint is no longer present. Refresh the inventory.");
        return result;
    }

    duck_rcc_request request{};
    ++requestCounter_;
    const QString requestId = QStringLiteral("mora-rcc-audio-%1")
        .arg(static_cast<qulonglong>(requestCounter_));
    if (!copy_ascii(request.request_id, sizeof(request.request_id), requestId) ||
        !copy_ascii(request.feature_id, sizeof(request.feature_id),
                    QStringLiteral("settings.audio.headphones.advanced")) ||
        !copy_ascii(request.target_device_id, sizeof(request.target_device_id), coreId) ||
        !copy_ascii(request.contract_version, sizeof(request.contract_version),
                    QStringLiteral("DABI64/v1"))) {
        result.message = QStringLiteral("The RCC request could not be encoded safely.");
        return result;
    }
    request.target_device_generation = device.generation;
    request.target_layer = DUCK_RCC_LAYER_USERLAND;
    request.budget.max_memory_bytes = 8u * 1024u * 1024u;
    request.budget.max_cpu_ms = 1500u;
    request.budget.deadline_ms = 15000u;
    request.budget.max_output_bytes = 8u * 1024u * 1024u;
    request.required_capability_count = 2u;
    (void)copy_ascii(request.required_capabilities[0],
                     sizeof(request.required_capabilities[0]),
                     QStringLiteral("audio.endpoint.inspect"));
    (void)copy_ascii(request.required_capabilities[1],
                     sizeof(request.required_capabilities[1]),
                     QStringLiteral("audio.endpoint.configure"));

    const qint64 elapsed = monotonicClock_.elapsed();
    if (elapsed < 0) {
        result.message = QStringLiteral("The monotonic RCC clock is unavailable.");
        return result;
    }
    const std::uint64_t now = static_cast<std::uint64_t>(elapsed);
    duck_rcc_status status = duck_rcc_submit(
        &runtime_, &request, now, &result.taskId, &result.taskGeneration);
    if (status != DUCK_RCC_OK && status != DUCK_RCC_EXISTING_REQUEST) {
        result.message = QStringLiteral("RCC rejected the request: %1")
            .arg(QString::fromLatin1(duck_rcc_status_name(status)));
        return result;
    }
    result.accepted = true;

    status = duck_rcc_transition(&runtime_, result.taskId, result.taskGeneration,
        DUCK_RCC_TASK_REQUESTED, DUCK_RCC_TASK_RESOLVING, now + 1u, DUCK_RCC_OK);
    if (status != DUCK_RCC_OK && status != DUCK_RCC_CONFLICT) {
        result.message = QStringLiteral("RCC accepted the request but could not start resolution: %1")
            .arg(QString::fromLatin1(duck_rcc_status_name(status)));
        return result;
    }

    if (duck_rcc_inventory_supports(&runtime_, coreIdBytes.constData(), device.generation,
                                    "audio.endpoint.inspect") == 0) {
        status = DUCK_RCC_DEVICE_UNAVAILABLE;
    } else if (duck_rcc_inventory_supports(&runtime_, coreIdBytes.constData(), device.generation,
                                           "audio.endpoint.configure") == 0) {
        status = DUCK_RCC_OPERATION_UNAVAILABLE;
    } else {
        /* Device support is necessary but not sufficient: this UI adapter has no
         * live capability-broker grant or trusted activation receipt yet. */
        status = DUCK_RCC_MODULE_NOT_VERIFIED;
    }

    if (status != DUCK_RCC_OK) {
        (void)duck_rcc_transition(&runtime_, result.taskId, result.taskGeneration,
            DUCK_RCC_TASK_RESOLVING, DUCK_RCC_TASK_BLOCKED, now + 2u, status);
        result.taskState = QStringLiteral("blocked");
        if (status == DUCK_RCC_DEVICE_UNAVAILABLE) {
            result.message = QStringLiteral("The audio endpoint changed or is no longer bound.");
        } else if (status == DUCK_RCC_OPERATION_UNAVAILABLE) {
            result.message = QStringLiteral("The endpoint advertises PCM output but no advanced audio-configuration operation. RCC recorded the request and refused to invent an equalizer, spatial-audio or ANC control.");
        } else {
            result.message = QStringLiteral("The device reports the requested operation, but this Mora build has no live Capability Broker grant and trusted module-activation receipt for it. The request was recorded; no code was generated or activated.");
        }
        /* The audit record is durable for this RCC runtime session; free the
         * terminal task slot so repeated UI attempts cannot exhaust the queue. */
        (void)duck_rcc_task_forget(&runtime_, result.taskId, result.taskGeneration);
        return result;
    }
    return result;
}
