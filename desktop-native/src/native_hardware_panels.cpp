#include "native_hardware_panels.hpp"
#include "native_hardware.hpp"

#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QFutureWatcher>
#include <QFileDialog>
#include <QDir>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace dak::hardware;

std::string toUtf8(const QString& value)
{
    const QByteArray bytes = value.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

QString fromUtf8(const std::string& value)
{
    return QString::fromUtf8(value.data(), static_cast<int>(value.size()));
}

QWidget* headingWidget(const QString& title, const QString& description)
{
    auto* wrapper = new QWidget;
    auto* layout = new QVBoxLayout(wrapper);
    layout->setContentsMargins(0, 0, 0, 6);
    layout->setSpacing(4);
    auto* title_label = new QLabel(title);
    QFont font = title_label->font();
    font.setPointSize(20);
    font.setWeight(QFont::DemiBold);
    title_label->setFont(font);
    layout->addWidget(title_label);
    auto* detail = new QLabel(description);
    detail->setWordWrap(true);
    detail->setStyleSheet("color:#A6A6A6;");
    layout->addWidget(detail);
    return wrapper;
}

QPushButton* action(const QString& caption)
{
    auto* button = new QPushButton(caption);
    button->setMinimumHeight(44);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QTableWidget* makeTable(const QStringList& columns)
{
    auto* table = new QTableWidget;
    table->setColumnCount(columns.size());
    table->setHorizontalHeaderLabels(columns);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->setStyleSheet(QStringLiteral("QTableWidget { font-size: 13px; } QHeaderView::section { min-height: 32px; padding: 5px; font-size: 13px; font-weight: 700; }"));
    return table;
}

void setCell(QTableWidget* table, int row, int column, const QString& value)
{
    auto* item = new QTableWidgetItem(value);
    item->setToolTip(value);
    table->setItem(row, column, item);
}

QWidget* makeComputeMonitor(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headingWidget("GPU / NPU · live telemetry",
        "DXGI/PDH report adapter budgets and live engine counters. Optional NVIDIA NVML adds GPU/memory utilization, temperature, power, clocks and total VRAM when the installed driver exposes them. Unsupported sensors remain Unknown."));
    auto* summary = new QLabel("Collecting hardware counters…");
    summary->setWordWrap(true);
    summary->setStyleSheet("background:#171717;border:1px solid #343434;border-radius:10px;padding:14px;");
    layout->addWidget(summary);
    auto* adapters = makeTable({
        "GPU adapter", "DAK local allocation", "Local budget", "DAK shared allocation",
        "Shared budget", "NVML GPU", "Temperature", "Power", "Core clock",
        "Memory clock", "NVML VRAM"
    });
    layout->addWidget(adapters, 1);
    auto* nvidia = makeTable({"NVIDIA adapter (NVML)", "GPU utilization", "VRAM used / total", "Temperature", "Power", "Graphics clock"});
    layout->addWidget(nvidia, 1);
    auto* refresh = action("Обновить сейчас");
    layout->addWidget(refresh, 0, Qt::AlignLeft);
    auto* status = new QLabel("Опрос: 1 секунда · DXGI/PDH read-only · clocks, voltage and driver state are not modified");
    status->setStyleSheet("color:#A6A6A6;");
    layout->addWidget(status);
    auto update = [summary, adapters, nvidia, status]() {
        const auto sample = sample_compute_devices();
        const auto display = [](double value) {
            return value < 0.0 ? QStringLiteral("Unknown / sensor unavailable")
                               : QString::number(value, 'f', 1) + "%";
        };
        adapters->setRowCount(static_cast<int>(sample.adapters.size()));
        for (int row = 0; row < static_cast<int>(sample.adapters.size()); ++row) {
            const auto& adapter = sample.adapters[static_cast<std::size_t>(row)];
            setCell(adapters, row, 0, fromUtf8(adapter.name));
            setCell(adapters, row, 1, adapter.local_memory_available
                ? QString::number(adapter.local_process_bytes / (1024ULL * 1024ULL)) + " MiB"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 2, adapter.local_memory_available
                ? QString::number(adapter.local_budget_bytes / (1024ULL * 1024ULL)) + " MiB"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 3, adapter.shared_memory_available
                ? QString::number(adapter.shared_process_bytes / (1024ULL * 1024ULL)) + " MiB"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 4, adapter.shared_memory_available
                ? QString::number(adapter.shared_budget_bytes / (1024ULL * 1024ULL)) + " MiB"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 5, adapter.nvml_gpu_utilization_available
                ? QString::number(adapter.nvml_gpu_utilization_percent, 'f', 1) + "%"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 6, adapter.nvml_temperature_available
                ? QString::number(adapter.nvml_temperature_celsius) + " °C"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 7, adapter.nvml_power_available
                ? QString::number(adapter.nvml_power_milliwatts / 1000.0, 'f', 1) + " W"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 8, adapter.nvml_graphics_clock_available
                ? QString::number(adapter.nvml_graphics_clock_mhz) + " MHz"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 9, adapter.nvml_memory_clock_available
                ? QString::number(adapter.nvml_memory_clock_mhz) + " MHz"
                : QStringLiteral("Unknown"));
            setCell(adapters, row, 10, adapter.nvml_memory_available
                ? QString("%1 / %2 MiB")
                    .arg(adapter.nvml_memory_used_bytes / (1024ULL * 1024ULL))
                    .arg(adapter.nvml_memory_total_bytes / (1024ULL * 1024ULL))
                : QStringLiteral("Unknown"));
        }
        if (sample.adapters.empty()) {
            adapters->setRowCount(1);
            setCell(adapters, 0, 0, QStringLiteral("No DXGI hardware adapter exposed"));
            for (int column = 1; column < adapters->columnCount(); ++column)
                setCell(adapters, 0, column, QStringLiteral("Unknown"));
        }
        nvidia->setRowCount(static_cast<int>(sample.nvidia_gpus.size()));
        for (int row = 0; row < static_cast<int>(sample.nvidia_gpus.size()); ++row) {
            const auto& gpu = sample.nvidia_gpus[static_cast<std::size_t>(row)];
            setCell(nvidia, row, 0, fromUtf8(gpu.name));
            setCell(nvidia, row, 1, gpu.utilization_available
                ? QString("%1% GPU · %2% memory").arg(gpu.gpu_utilization_percent, 0, 'f', 0)
                    .arg(gpu.memory_utilization_percent, 0, 'f', 0)
                : QStringLiteral("Unknown"));
            setCell(nvidia, row, 2, gpu.memory_available
                ? QString("%1 / %2 MiB").arg(gpu.memory_used_bytes / (1024ULL * 1024ULL))
                    .arg(gpu.memory_total_bytes / (1024ULL * 1024ULL))
                : QStringLiteral("Unknown"));
            setCell(nvidia, row, 3, gpu.temperature_available
                ? QString("%1 °C").arg(gpu.temperature_celsius, 0, 'f', 0)
                : QStringLiteral("Unknown"));
            setCell(nvidia, row, 4, gpu.power_available
                ? QString("%1 W").arg(gpu.power_watts, 0, 'f', 1)
                : QStringLiteral("Unknown"));
            setCell(nvidia, row, 5, gpu.graphics_clock_available
                ? QString("%1 MHz").arg(gpu.graphics_clock_mhz)
                : QStringLiteral("Unknown"));
        }
        if (sample.nvidia_gpus.empty()) {
            nvidia->setRowCount(1);
            setCell(nvidia, 0, 0, sample.nvidia_nvml_available
                ? QStringLiteral("No NVIDIA GPU reported by NVML")
                : QStringLiteral("NVML unavailable — DXGI / PDH telemetry remains active"));
            for (int column = 1; column < nvidia->columnCount(); ++column)
                setCell(nvidia, 0, column, QStringLiteral("Unknown"));
        }
        summary->setText(QString("GPU engine peak: %1\nNPU engine peak: %2")
            .arg(display(sample.gpu_engine_percent))
            .arg(display(sample.npu_engine_percent)));
        status->setText(sample.detail.empty()
            ? QStringLiteral("%1 DXGI adapter(s) · NVML %2")
                .arg(sample.adapters.size())
                .arg(sample.nvidia_nvml_available ? QStringLiteral("available") : QStringLiteral("not installed"))
            : fromUtf8(sample.detail));
    };
    auto* timer = new QTimer(root);
    timer->setInterval(1000);
    QObject::connect(timer, &QTimer::timeout, root, update);
    QObject::connect(refresh, &QPushButton::clicked, root, update);
    timer->start();
    update();
    return root;
}

QWidget* makeDriverManager(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headingWidget("Device & driver manager",
        "Only external USB audio/camera devices and external game controllers are eligible. Internal audio, Bluetooth adapters, keyboards, mice, display, storage and system devices remain excluded. State changes require elevation and a separate confirmation; driver packages are never installed or removed."));
    auto* rows = makeTable({"Device", "Class", "Manufacturer", "Driver service", "Version", "State"});
    layout->addWidget(rows, 1);
    auto* controls = new QHBoxLayout;
    auto* refresh = action("Refresh devices");
    auto* enable = action("Enable selected");
    auto* disable = action("Disable selected");
    auto* install = action("Install / update from INF…");
    auto* rollback = action("Rollback driver");
    controls->addWidget(refresh);
    controls->addWidget(enable);
    controls->addWidget(disable);
    controls->addWidget(install);
    controls->addWidget(rollback);
    controls->addStretch(1);
    layout->addLayout(controls);
    auto* status = new QLabel("Device state is read-only until an explicit action is confirmed.");
    status->setWordWrap(true);
    status->setStyleSheet("color:#A6A6A6;");
    layout->addWidget(status);
    auto device_ids = std::make_shared<std::vector<std::string>>();
    auto populate = [rows, status, device_ids]() {
        const auto devices = list_manageable_drivers();
        *device_ids = {};
        rows->setRowCount(static_cast<int>(devices.size()));
        for (int i = 0; i < static_cast<int>(devices.size()); ++i) {
            const auto& device = devices[static_cast<std::size_t>(i)];
            device_ids->push_back(device.instance_id);
            setCell(rows, i, 0, fromUtf8(device.description));
            setCell(rows, i, 1, fromUtf8(device.device_class));
            setCell(rows, i, 2, fromUtf8(device.manufacturer));
            setCell(rows, i, 3, fromUtf8(device.driver_service));
            setCell(rows, i, 4, fromUtf8(device.driver_version));
            setCell(rows, i, 5, device.has_problem ? "Problem reported" : device.started ? "Started" : "Not started");
            rows->item(i, 0)->setData(Qt::UserRole, QString::fromUtf8(device.instance_id.c_str()));
        }
        status->setText(QString("Present safe-class devices: %1 · protected system, display, keyboard and storage classes are excluded.").arg(devices.size()));
    };
    auto change = [root, rows, status, device_ids, populate](bool enabled) {
        const int row = rows->currentRow();
        if (row < 0 || row >= static_cast<int>(device_ids->size())) {
            status->setText("Select a device first.");
            return;
        }
        const auto& id = (*device_ids)[static_cast<std::size_t>(row)];
        const QString action_name = enabled ? "enable" : "disable";
        const auto confirm = QMessageBox::warning(root, "Confirm device state change",
            QString("Request Windows to %1 this device?\n\n%2\n\nThe device may stop working until re-enabled. No driver package will be installed or removed.")
                .arg(action_name, fromUtf8(id)),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (confirm != QMessageBox::Yes) return;
        const auto result = set_driver_device_enabled(id, enabled, true);
        status->setText(fromUtf8(result.message));
        if (result.succeeded) populate();
    };
    QObject::connect(refresh, &QPushButton::clicked, root, populate);
    QObject::connect(enable, &QPushButton::clicked, root, [change]() { change(true); });
    QObject::connect(disable, &QPushButton::clicked, root, [change]() { change(false); });
    QObject::connect(install, &QPushButton::clicked, root,
        [root, rows, status, device_ids, populate]() {
            const int row = rows->currentRow();
            if (row < 0 || row >= static_cast<int>(device_ids->size())) {
                status->setText("Select a device first.");
                return;
            }
            const auto path = QFileDialog::getOpenFileName(
                root, "Choose signed Windows driver INF", QDir::homePath(),
                "Windows driver package (*.inf)");
            if (path.isEmpty()) return;
            const QString instance_id = fromUtf8(
                (*device_ids)[static_cast<std::size_t>(row)]);
            const auto answer = QMessageBox::warning(root, "Install device driver",
                QString("Stage this local INF package, let Windows validate its signature, then install its compatible driver only for the selected device?\\n\\nDevice: %1\\nINF: %2\\n\\nDAK will not force a downgrade or bypass Windows driver-signing policy. The package may remain staged if no compatible driver is found.")
                    .arg(instance_id, path),
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
            if (answer != QMessageBox::Yes) return;
            const auto inf_path = std::filesystem::u8path(toUtf8(path));
            const auto result = install_driver_package_for_device(
                toUtf8(instance_id), inf_path, true);
            if (result.succeeded) populate();
            status->setText(fromUtf8(result.message) +
                (result.reboot_required ? " · Restart Windows to complete the operation." : ""));
        });
    QObject::connect(rollback, &QPushButton::clicked, root,
        [root, rows, status, device_ids, populate]() {
            const int row = rows->currentRow();
            if (row < 0 || row >= static_cast<int>(device_ids->size())) {
                status->setText("Select a device first.");
                return;
            }
            const QString instance_id = fromUtf8(
                (*device_ids)[static_cast<std::size_t>(row)]);
            const auto answer = QMessageBox::warning(root, "Rollback device driver",
                QString("Ask Windows to restore the previous driver backup for this device?\\n\\n%1\\n\\nWindows keeps at most one rollback backup, and may require a restart.")
                    .arg(instance_id),
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
            if (answer != QMessageBox::Yes) return;
            const auto result = rollback_driver_for_device(toUtf8(instance_id), true);
            if (result.succeeded) populate();
            status->setText(fromUtf8(result.message) +
                (result.reboot_required ? " · Restart Windows to complete the rollback." : ""));
        });
    populate();
    return root;
}

QWidget* makeGamepadPanel(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headingWidget("Gamepad hardware",
        "Live XInput and DirectInput controller enumeration with button, axis and trigger state. Opt-in vibration is available for XInput devices; DirectInput devices are read-only."));
    auto* devices = makeTable({"Slot", "Device", "Provider", "Connection", "Buttons (hex)", "Triggers", "Left stick", "Right stick"});
    layout->addWidget(devices, 1);
    auto* row = new QHBoxLayout;
    auto* slot = new QComboBox;
    for (int i = 0; i < 4; ++i) slot->addItem(QString("Controller %1").arg(i + 1), i);
    auto* left = new QComboBox;
    auto* right = new QComboBox;
    for (int value : {0, 8192, 16384, 32767, 49151, 65535}) {
        left->addItem(QString("L %1").arg(value), value);
        right->addItem(QString("R %1").arg(value), value);
    }
    auto* rumble = action("Test vibration");
    row->addWidget(slot);
    row->addWidget(left);
    row->addWidget(right);
    row->addWidget(rumble);
    layout->addLayout(row);
    auto* status = new QLabel("Polling XInput state every 100 ms.");
    status->setStyleSheet("color:#A6A6A6;");
    layout->addWidget(status);
    auto update = [devices, status]() {
        const auto states = read_gamepads();
        devices->setRowCount(static_cast<int>(states.size()));
        for (int i = 0; i < static_cast<int>(states.size()); ++i) {
            const auto& state = states[static_cast<std::size_t>(i)];
            setCell(devices, i, 0, QString::number(state.index + 1));
            setCell(devices, i, 1, fromUtf8(state.name));
            setCell(devices, i, 2, fromUtf8(state.provider));
            setCell(devices, i, 3, state.connected ? "Connected" : "Not connected");
            setCell(devices, i, 4, state.connected ? QString("0x%1").arg(state.buttons, 4, 16, QLatin1Char('0')) : "—");
            setCell(devices, i, 5, state.connected ? QString("%1 / %2").arg(state.left_trigger).arg(state.right_trigger) : "—");
            setCell(devices, i, 6, state.connected ? QString("%1, %2").arg(state.left_x).arg(state.left_y) : "—");
            setCell(devices, i, 7, state.connected ? QString("%1, %2").arg(state.right_x).arg(state.right_y) : "—");
        }
        const auto connected = std::count_if(states.begin(), states.end(), [](const GamepadState& item) { return item.connected; });
        const auto xinput_count = std::count_if(states.begin(), states.end(), [](const GamepadState& item) { return item.connected && item.provider == "XInput"; });
        const auto direct_count = std::count_if(states.begin(), states.end(), [](const GamepadState& item) { return item.connected && item.provider == "DirectInput"; });
        status->setText(QString("Connected controllers: %1 · XInput: %2 · DirectInput: %3 · vibration is available for XInput only.")
            .arg(connected).arg(xinput_count).arg(direct_count));
    };
    auto* timer = new QTimer(root);
    timer->setInterval(100);
    QObject::connect(timer, &QTimer::timeout, root, update);
    timer->start();
    QObject::connect(rumble, &QPushButton::clicked, root, [root, slot, left, right, status]() {
        const auto answer = QMessageBox::question(root, "Controller vibration", "Send a short vibration command to the selected controller?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
        const unsigned index = static_cast<unsigned>(slot->currentData().toInt());
        const auto result = set_gamepad_vibration(index,
            static_cast<std::uint16_t>(left->currentData().toUInt()),
            static_cast<std::uint16_t>(right->currentData().toUInt()), true);
        status->setText(fromUtf8(result.message));
        if (result.succeeded) {
            QTimer::singleShot(350, root, [index]() { (void)set_gamepad_vibration(index, 0, 0, true); });
        }
    });
    update();
    return root;
}

QWidget* makeAudioRouting(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headingWidget("Audio endpoint routing",
        "Enumerates active Windows render endpoints and opens a session-specific WASAPI stream on the selected output. This does not change the system-wide default device."));
    auto* form = new QFormLayout;
    auto* endpoints = new QComboBox;
    auto* refresh = action("Refresh endpoints");
    auto* endpoint_row = new QHBoxLayout;
    endpoint_row->addWidget(endpoints, 1);
    endpoint_row->addWidget(refresh);
    auto* endpoint_host = new QWidget;
    endpoint_host->setLayout(endpoint_row);
    form->addRow("Output endpoint", endpoint_host);
    layout->addLayout(form);
    auto* audio_actions = new QHBoxLayout;
    auto* test = action("Route 440 Hz test tone to selected device");
    auto* wav = action("Play WAV file…");
    audio_actions->addWidget(test);
    audio_actions->addWidget(wav);
    audio_actions->addStretch(1);
    layout->addLayout(audio_actions);
    auto* detail = new QLabel("The selected route is used only by DAK-owned WASAPI streams.");
    detail->setWordWrap(true);
    detail->setStyleSheet("color:#A6A6A6;");
    layout->addWidget(detail);
    auto populate = [endpoints, detail]() {
        endpoints->clear();
        const auto items = list_audio_endpoints();
        for (const auto& item : items) {
            const QString name = fromUtf8(item.name) + (item.is_default ? " · system default" : "");
            endpoints->addItem(name, fromUtf8(item.id));
        }
        QSettings settings("Ivan-VHS", "DAK Desktop");
        const QString preferred = settings.value("hardware/audio/output_endpoint").toString();
        const int index = endpoints->findData(preferred);
        if (index >= 0) endpoints->setCurrentIndex(index);
        detail->setText(items.empty() ? "No active render endpoints were returned by Windows Core Audio."
                                      : QString("Active output endpoints: %1 · selecting one stores a DAK-local route preference.").arg(items.size()));
    };
    QObject::connect(refresh, &QPushButton::clicked, root, populate);
    QObject::connect(endpoints, qOverload<int>(&QComboBox::currentIndexChanged), root, [endpoints](int index) {
        if (index < 0) return;
        QSettings settings("Ivan-VHS", "DAK Desktop");
        settings.setValue("hardware/audio/output_endpoint", endpoints->itemData(index));
        settings.sync();
    });
    QObject::connect(test, &QPushButton::clicked, root, [root, endpoints, detail]() {
        if (endpoints->currentIndex() < 0) { detail->setText("Choose an audio endpoint first."); return; }
        const auto answer = QMessageBox::question(root, "Audio route test", "Play a short 440 Hz tone through the selected output?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
        const auto result = play_audio_test_tone(toUtf8(endpoints->currentData().toString()), true);
        detail->setText(fromUtf8(result.message));
    });
    QObject::connect(wav, &QPushButton::clicked, root, [root, endpoints, detail, wav]() {
        if (endpoints->currentIndex() < 0) {
            detail->setText("Choose an audio endpoint first.");
            return;
        }
        const auto path = QFileDialog::getOpenFileName(
            root, "Choose WAV audio", QDir::homePath(), "WAV audio (*.wav)");
        if (path.isEmpty()) return;
        const auto answer = QMessageBox::question(root, "Confirm WAV playback",
            QString("Route up to ten seconds of this WAV file through the selected DAK audio endpoint?\n\n%1").arg(path),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Yes) return;
        const auto endpoint_id = toUtf8(endpoints->currentData().toString());
        const auto wav_path = std::filesystem::u8path(toUtf8(path));
        wav->setEnabled(false);
        detail->setText("Preparing bounded WAV PCM and opening the selected WASAPI stream…");
        auto* watcher = new QFutureWatcher<OperationResult>(root);
        QObject::connect(watcher, &QFutureWatcher<OperationResult>::finished, root,
            [watcher, detail, wav]() {
                const auto result = watcher->result();
                watcher->deleteLater();
                wav->setEnabled(true);
                detail->setText(fromUtf8(result.message));
            });
        watcher->setFuture(QtConcurrent::run([endpoint_id, wav_path]() {
            return route_audio_wav_to_endpoint(endpoint_id, wav_path, true);
        }));
    });
    populate();
    return root;
}

QWidget* makeInferencePanel(QWidget* parent)
{
    auto* root = new QWidget(parent);
    auto* layout = new QVBoxLayout(root);
    layout->addWidget(headingWidget("Local ONNX inference",
        "Runs user-selected ONNX models locally on CPU, optionally via DirectML, or through a separately trusted ONNX Runtime plugin provider for GPU/NPU devices. No cloud calls are made."));
    auto* model_row = new QHBoxLayout;
    auto* model_path = new QLineEdit;
    model_path->setPlaceholderText("Path to a trusted .onnx model");
    auto* browse = action("Model…");
    auto* inspect = action("Inspect signature");
    model_row->addWidget(model_path, 1);
    model_row->addWidget(browse);
    model_row->addWidget(inspect);
    layout->addLayout(model_row);
    auto* provider_row = new QHBoxLayout;
    auto* provider = new QComboBox;
    provider->addItem("CPU · ONNX Runtime", "cpu");
    if (onnx_directml_available()) provider->addItem("GPU · DirectML", "directml");
    if (onnx_plugin_ep_available()) {
        provider->addItem("GPU · Plugin EP", "plugin-gpu");
        provider->addItem("NPU · Plugin EP", "plugin-npu");
        provider->addItem("Auto · Plugin EP", "plugin-auto");
    }
    auto* provider_library = new QLineEdit;
    provider_library->setPlaceholderText("Optional trusted provider DLL / .so");
    auto* provider_browse = action("EP library…");
    provider_row->addWidget(provider, 0);
    provider_row->addWidget(provider_library, 1);
    provider_row->addWidget(provider_browse);
    layout->addLayout(provider_row);
    auto* input_label = new QLabel("Input JSON: array of tensors with name, type, shape and values.");
    layout->addWidget(input_label);
    auto* input = new QPlainTextEdit;
    input->setPlainText("{\n  \"inputs\": [\n    {\"name\": \"input\", \"type\": \"float32\", \"shape\": [1, 4], \"values\": [0, 0, 0, 0]}\n  ]\n}");
    layout->addWidget(input, 1);
    auto* controls = new QHBoxLayout;
    auto* run = action("Run inference");
    auto* version = new QLabel(onnx_runtime_available()
        ? QString("ONNX Runtime %1 · %2")
            .arg(fromUtf8(onnx_runtime_version()), onnx_directml_available() ? QStringLiteral("CPU + DirectML") : QStringLiteral("CPU"))
        : "ONNX Runtime not linked in this build");
    controls->addWidget(run);
    controls->addWidget(version, 1);
    layout->addLayout(controls);
    auto* inference_status = new QLabel("Inference runs locally; the window remains responsive while the model executes.");
    inference_status->setWordWrap(true);
    inference_status->setStyleSheet("color:#A6A6A6;");
    layout->addWidget(inference_status);
    auto* output = new QPlainTextEdit;
    output->setReadOnly(true);
    output->setPlaceholderText("Inference result tensors will appear here.");
    output->setMaximumHeight(220);
    layout->addWidget(output);
    QObject::connect(browse, &QPushButton::clicked, root, [root, model_path]() {
        const auto path = QFileDialog::getOpenFileName(root, "Choose ONNX model", QDir::homePath(), "ONNX models (*.onnx)");
        if (!path.isEmpty()) model_path->setText(path);
    });
    QObject::connect(inspect, &QPushButton::clicked, root,
        [root, model_path, input, inference_status, inspect]() {
            const auto path = std::filesystem::u8path(toUtf8(model_path->text()));
            if (path.empty()) {
                inference_status->setText("Choose an ONNX model first.");
                return;
            }
            inspect->setEnabled(false);
            inference_status->setText("Reading ONNX input/output signatures…");
            auto* watcher = new QFutureWatcher<ModelMetadata>(root);
            QObject::connect(watcher, &QFutureWatcher<ModelMetadata>::finished, root,
                [watcher, input, inference_status, inspect]() {
                    const auto metadata = watcher->result();
                    watcher->deleteLater();
                    inspect->setEnabled(true);
                    if (!metadata.succeeded) {
                        inference_status->setText(fromUtf8(metadata.error));
                        return;
                    }
                    QJsonArray input_descriptors;
                    QStringList input_summary;
                    bool used_dynamic_dimensions = false;
                    if (metadata.inputs.empty()) {
                        inference_status->setText("The selected ONNX model has no tensor inputs.");
                        return;
                    }
                    for (const auto& tensor : metadata.inputs) {
                        if (tensor.element_type == "unsupported") {
                            inference_status->setText("The model has a non-numeric input tensor type; automatic sample generation is unavailable.");
                            return;
                        }
                        QJsonArray shape;
                        QJsonArray values;
                        std::uint64_t elements = 1u;
                        for (const auto dimension : tensor.shape) {
                            const std::int64_t resolved = dimension > 0 ? dimension : 1;
                            if (dimension <= 0) used_dynamic_dimensions = true;
                            if (static_cast<std::uint64_t>(resolved) > 1000000u ||
                                elements > 1000000u / static_cast<std::uint64_t>(resolved)) {
                                inference_status->setText(
                                    "The model has a dynamic or oversized input. Resolve its dimensions and supply input tensors manually.");
                                return;
                            }
                            elements *= static_cast<std::uint64_t>(resolved);
                            shape.append(static_cast<double>(resolved));
                        }
                        for (std::uint64_t index = 0u; index < elements; ++index)
                            values.append(0.0);
                        input_descriptors.append(QJsonObject{
                            {"name", fromUtf8(tensor.name)},
                            {"type", fromUtf8(tensor.element_type)},
                            {"shape", shape},
                            {"values", values}
                        });
                        input_summary.append(QString("%1 : %2").arg(
                            fromUtf8(tensor.name), fromUtf8(tensor.element_type)));
                    }
                    input->setPlainText(QString::fromUtf8(
                        QJsonDocument(QJsonObject{{"inputs", input_descriptors}})
                            .toJson(QJsonDocument::Indented)));
                    QStringList output_summary;
                    for (const auto& tensor : metadata.outputs) {
                        output_summary.append(QString("%1 : %2").arg(
                            fromUtf8(tensor.name), fromUtf8(tensor.element_type)));
                    }
                    inference_status->setText(
                        QString("ONNX Runtime %1 · inputs: %2 · outputs: %3%4. Generated zero-valued sample tensors; replace them with application data before inference.")
                            .arg(fromUtf8(metadata.runtime_version))
                            .arg(input_summary.join(", "))
                            .arg(output_summary.join(", "))
                            .arg(used_dynamic_dimensions
                                ? QStringLiteral(" · dynamic axes initialized to 1")
                                : QString{}));
                });
            watcher->setFuture(QtConcurrent::run([path]() {
                return inspect_onnx_model(path);
            }));
        });
    QObject::connect(provider_browse, &QPushButton::clicked, root, [root, provider_library]() {
        const auto path = QFileDialog::getOpenFileName(root, "Choose a trusted ONNX Runtime execution provider library", QDir::homePath(),
#ifdef _WIN32
            "Execution provider libraries (*.dll);;All files (*.*)"
#else
            "Execution provider libraries (*.so *.dylib);;All files (*.*)"
#endif
        );
        if (!path.isEmpty()) provider_library->setText(path);
    });
    QObject::connect(run, &QPushButton::clicked, root, [root, model_path, input, output, provider, provider_library, inference_status, run]() {
        const auto path = std::filesystem::u8path(toUtf8(model_path->text()));
        QJsonParseError error{};
        const auto document = QJsonDocument::fromJson(input->toPlainText().toUtf8(), &error);
        if (error.error != QJsonParseError::NoError || !document.isObject()) {
            output->setPlainText("Invalid JSON input: " + error.errorString());
            return;
        }
        const auto list = document.object().value("inputs").toArray();
        if (list.isEmpty() || list.size() > 32) { output->setPlainText("Input JSON must contain 1–32 tensors."); return; }
        std::vector<TensorInput> tensors;
        for (const auto& value : list) {
            if (!value.isObject()) { output->setPlainText("Each tensor input must be an object."); return; }
            const auto object = value.toObject();
            TensorInput tensor;
            tensor.name = toUtf8(object.value("name").toString());
            tensor.element_type = toUtf8(object.value("type").toString());
            const auto shape = object.value("shape").toArray();
            const auto values = object.value("values").toArray();
            if (tensor.name.empty() || values.isEmpty() || values.size() > 1000000) {
                output->setPlainText("Tensor name, shape and a bounded values array are required."); return;
            }
            for (const auto& dim : shape) {
                if (!dim.isDouble() || dim.toDouble() <= 0 || std::floor(dim.toDouble()) != dim.toDouble()) {
                    output->setPlainText("Tensor dimensions must be positive integers."); return;
                }
                tensor.shape.push_back(static_cast<std::int64_t>(dim.toDouble()));
            }
            for (const auto& number : values) {
                if (!number.isDouble() || !std::isfinite(number.toDouble())) {
                    output->setPlainText("Tensor values must be finite numbers."); return;
                }
                tensor.values.push_back(number.toDouble());
            }
            tensors.push_back(std::move(tensor));
        }
        const auto provider_name = toUtf8(provider->currentData().toString());
        const auto ep_path = std::filesystem::u8path(toUtf8(provider_library->text()));
        if (provider_name.rfind("plugin-", 0) == 0) {
            if (ep_path.empty() || !std::filesystem::is_regular_file(ep_path)) {
                output->setPlainText("Choose an existing trusted execution-provider library first.");
                return;
            }
            const auto answer = QMessageBox::warning(root, "Load native execution provider",
                "The selected provider library is native code and will be loaded into this process. Continue only with a trusted vendor package.",
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
            if (answer != QMessageBox::Yes) return;
        }
        run->setEnabled(false);
        inference_status->setText("Creating ONNX Runtime session and running inference…");
        auto* watcher = new QFutureWatcher<InferenceResult>(root);
        QObject::connect(watcher, &QFutureWatcher<InferenceResult>::finished, root,
            [watcher, output, inference_status, run]() {
                const auto result = watcher->result();
                watcher->deleteLater();
                run->setEnabled(true);
                if (!result.succeeded) {
                    output->setPlainText(fromUtf8(result.error));
                    inference_status->setText("Inference failed. The error above is from ONNX Runtime or the selected execution provider.");
                    return;
                }
                QJsonArray results;
                for (const auto& tensor : result.outputs) {
                    QJsonArray shape;
                    for (const auto dimension : tensor.shape) shape.append(static_cast<double>(dimension));
                    QJsonArray values;
                    for (const auto number : tensor.values) values.append(number);
                    results.append(QJsonObject{{"name", fromUtf8(tensor.name)}, {"type", fromUtf8(tensor.element_type)},
                        {"shape", shape}, {"values", values}});
                }
                output->setPlainText(QString::fromUtf8(QJsonDocument(QJsonObject{{"provider_preference", fromUtf8(result.provider)}, {"outputs", results}}).toJson(QJsonDocument::Indented)));
                inference_status->setText("Inference completed. Plugin GPU/NPU policies may fall back to CPU for unsupported model operators.");
            });
        watcher->setFuture(QtConcurrent::run([path, tensors = std::move(tensors), provider_name, ep_path]() {
            return run_onnx_model(path, tensors, provider_name, ep_path);
        }));
    });
    return root;
}

} // namespace

bool supportsNativeHardwarePanel(const QString& applicationId)
{
    return applicationId == "hardware-monitor" || applicationId == "driver-manager" ||
           applicationId == "gamepad-hardware" || applicationId == "audio-routing" ||
           applicationId == "ai-inference";
}

QWidget* createNativeHardwarePanel(const QString& applicationId, QWidget* parent)
{
    if (applicationId == "hardware-monitor") return makeComputeMonitor(parent);
    if (applicationId == "driver-manager") return makeDriverManager(parent);
    if (applicationId == "gamepad-hardware") return makeGamepadPanel(parent);
    if (applicationId == "audio-routing") return makeAudioRouting(parent);
    if (applicationId == "ai-inference") return makeInferencePanel(parent);
    return nullptr;
}