#include "linux_hardware_inventory.hpp"

#ifdef Q_OS_LINUX

#include <QCryptographicHash>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <string>
#include <system_error>
#include <utility>

namespace {

namespace fs = std::filesystem;
constexpr std::size_t kMaxDevices = 240u;
constexpr std::size_t kMaxEntriesPerClass = 128u;
constexpr std::size_t kMaxAttributeBytes = 256u;

bool inside_sysfs(const fs::path &path)
{
    const std::string value = path.lexically_normal().string();
    return value == "/sys" || value.rfind("/sys/", 0u) == 0u;
}

QString read_attribute(const fs::path &device_path, const char *attribute)
{
    std::error_code error;
    const fs::path candidate = device_path / attribute;
    const fs::path resolved = fs::canonical(candidate, error);
    if (error || !inside_sysfs(resolved) || !fs::is_regular_file(resolved, error) || error) {
        return {};
    }

    std::ifstream stream(resolved);
    if (!stream.good()) return {};
    std::array<char, kMaxAttributeBytes + 1u> buffer{};
    stream.getline(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    if (stream.bad() || (stream.fail() && !stream.eof())) return {};
    return QString::fromLatin1(buffer.data()).trimmed();
}

QString bounded_device_id(const QString &prefix, const QString &value)
{
    const QByteArray encoded = (prefix + QLatin1Char(':') + value).toLatin1();
    if (encoded.isEmpty()) return {};
    for (const unsigned char byte : encoded) {
        if (byte < 0x20u || byte > 0x7eu) {
            const QByteArray digest = QCryptographicHash::hash(encoded, QCryptographicHash::Sha256).toHex();
            return prefix + QStringLiteral(":id-") + QString::fromLatin1(digest.left(32));
        }
    }
    if (encoded.size() < static_cast<qsizetype>(DUCK_RCC_DEVICE_ID_CAP)) {
        return QString::fromLatin1(encoded);
    }
    const QByteArray digest = QCryptographicHash::hash(encoded, QCryptographicHash::Sha256).toHex();
    return prefix + QStringLiteral(":id-") + QString::fromLatin1(digest.left(32));
}

QString display_name(const QString &value, const QString &fallback)
{
    const QString normalized = value.trimmed();
    if (normalized.isEmpty()) return fallback;
    if (normalized.size() > static_cast<qsizetype>(DUCK_RCC_NAME_CAP - 1u)) {
        return normalized.left(static_cast<qsizetype>(DUCK_RCC_NAME_CAP - 1u));
    }
    return normalized;
}

void append_entry(
    QVector<LinuxHostDevice> &result,
    const fs::directory_entry &entry,
    const QString &prefix,
    duck_rcc_device_class device_class,
    const QString &provider,
    const QStringList &operations,
    const char *name_attribute,
    const QString &fallback
)
{
    if (result.size() >= static_cast<qsizetype>(kMaxDevices)) return;
    std::error_code error;
    const fs::path resolved = fs::canonical(entry.path(), error);
    if (error || !inside_sysfs(resolved) || !fs::is_directory(resolved, error) || error) return;

    const QString raw_id = QString::fromLatin1(entry.path().filename().string().c_str());
    const QString instance_id = bounded_device_id(prefix, raw_id);
    if (instance_id.isEmpty()) return;
    const QString name = name_attribute != nullptr
        ? read_attribute(resolved, name_attribute)
        : QString();
    LinuxHostDevice item;
    item.instanceId = instance_id;
    item.name = display_name(name, fallback + QLatin1Char(' ') + raw_id);
    item.provider = provider;
    item.deviceClass = device_class;
    item.operations = operations;
    item.bound = true;
    result.push_back(std::move(item));
}

template <typename Callback>
void enumerate_directory(const char *path, Callback callback)
{
    std::error_code error;
    const fs::path root(path);
    if (!fs::is_directory(root, error) || error) return;
    std::size_t count = 0u;
    fs::directory_iterator iterator(root, fs::directory_options::skip_permission_denied, error);
    const fs::directory_iterator end;
    while (!error && iterator != end && count < kMaxEntriesPerClass) {
        callback(*iterator);
        ++iterator;
        ++count;
    }
}

QStringList operations(std::initializer_list<const char *> values)
{
    QStringList output;
    output.reserve(static_cast<qsizetype>(values.size()));
    for (const char *value : values) output.push_back(QString::fromLatin1(value));
    return output;
}

} // namespace

QVector<LinuxHostDevice> enumerate_linux_hardware_devices()
{
    QVector<LinuxHostDevice> result;
    result.reserve(static_cast<qsizetype>(kMaxDevices));

    enumerate_directory("/sys/bus/pci/devices", [&](const fs::directory_entry &entry) {
        const QString vendor = read_attribute(entry.path(), "vendor");
        const QString device = read_attribute(entry.path(), "device");
        const QString klass = read_attribute(entry.path(), "class");
        std::error_code driver_error;
        const fs::path driver_link = fs::read_symlink(entry.path() / "driver", driver_error);
        const QString driver = driver_error
            ? QString()
            : QString::fromLatin1(driver_link.filename().string().c_str());
        const QString name = QStringLiteral("PCI %1:%2 class %3")
            .arg(vendor, device, klass);
        QStringList supported = operations({"device.pci.inspect"});
        if (!driver.isEmpty()) supported.push_back(QStringLiteral("device.pci.driver.inspect"));
        append_entry(result, entry, QStringLiteral("linux.pci"),
                     DUCK_RCC_CLASS_PCI, QStringLiteral("linux.sysfs.pci"),
                     supported, nullptr, name);
    });

    enumerate_directory("/sys/bus/usb/devices", [&](const fs::directory_entry &entry) {
        const QString vendor = read_attribute(entry.path(), "idVendor");
        const QString product = read_attribute(entry.path(), "idProduct");
        const QString friendly = read_attribute(entry.path(), "product");
        const QString label = QStringLiteral("USB %1:%2").arg(vendor, product);
        if (vendor.isEmpty() || product.isEmpty()) return;
        append_entry(result, entry, QStringLiteral("linux.usb"),
                     DUCK_RCC_CLASS_USB, QStringLiteral("linux.sysfs.usb"),
                     operations({"device.usb.inspect"}),
                     "product", friendly.isEmpty() ? label : friendly);
        if (!result.isEmpty() && result.last().instanceId ==
            bounded_device_id(QStringLiteral("linux.usb"),
                              QString::fromLatin1(entry.path().filename().string().c_str()))) {
            if (!friendly.isEmpty()) result.last().name = display_name(friendly, label);
        }
    });

    enumerate_directory("/sys/class/input", [&](const fs::directory_entry &entry) {
        const std::string filename = entry.path().filename().string();
        if (filename.rfind("event", 0u) != 0u && filename.rfind("js", 0u) != 0u) return;
        append_entry(result, entry, QStringLiteral("linux.input"),
                     DUCK_RCC_CLASS_INPUT, QStringLiteral("linux.sysfs.input"),
                     operations({"input.device.inspect"}),
                     "device/name", QStringLiteral("Input device"));
    });

    enumerate_directory("/sys/class/drm", [&](const fs::directory_entry &entry) {
        const std::string filename = entry.path().filename().string();
        if (filename.find('-') != std::string::npos ||
            filename.rfind("card", 0u) != 0u) return;
        append_entry(result, entry, QStringLiteral("linux.drm"),
                     DUCK_RCC_CLASS_DISPLAY, QStringLiteral("linux.sysfs.drm"),
                     operations({"display.adapter.inspect"}),
                     "device/uevent", QStringLiteral("DRM display adapter"));
    });

    enumerate_directory("/sys/class/sound", [&](const fs::directory_entry &entry) {
        const std::string filename = entry.path().filename().string();
        if (filename.rfind("card", 0u) != 0u) return;
        append_entry(result, entry, QStringLiteral("linux.sound"),
                     DUCK_RCC_CLASS_AUDIO, QStringLiteral("linux.sysfs.sound"),
                     operations({"audio.device.inspect"}),
                     "id", QStringLiteral("Sound card"));
    });

    enumerate_directory("/sys/class/bluetooth", [&](const fs::directory_entry &entry) {
        append_entry(result, entry, QStringLiteral("linux.bluetooth"),
                     DUCK_RCC_CLASS_INPUT, QStringLiteral("linux.sysfs.bluetooth"),
                     operations({"bluetooth.controller.inspect"}),
                     "name", QStringLiteral("Bluetooth controller"));
    });

    enumerate_directory("/sys/class/block", [&](const fs::directory_entry &entry) {
        append_entry(result, entry, QStringLiteral("linux.block"),
                     DUCK_RCC_CLASS_STORAGE, QStringLiteral("linux.sysfs.block"),
                     operations({"storage.block.inspect"}),
                     "device/model", QStringLiteral("Block device"));
    });

    enumerate_directory("/sys/class/power_supply", [&](const fs::directory_entry &entry) {
        append_entry(result, entry, QStringLiteral("linux.power"),
                     DUCK_RCC_CLASS_POWER, QStringLiteral("linux.sysfs.power"),
                     operations({"power.supply.inspect"}),
                     "type", QStringLiteral("Power supply"));
    });

    enumerate_directory("/sys/class/hwmon", [&](const fs::directory_entry &entry) {
        append_entry(result, entry, QStringLiteral("linux.hwmon"),
                     DUCK_RCC_CLASS_SENSOR, QStringLiteral("linux.sysfs.hwmon"),
                     operations({"sensor.hwmon.inspect"}),
                     "name", QStringLiteral("Hardware sensor"));
    });

    return result;
}

#else

QVector<LinuxHostDevice> enumerate_linux_hardware_devices()
{
    return {};
}

#endif
