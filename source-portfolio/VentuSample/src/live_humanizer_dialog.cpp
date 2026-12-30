#include "live_humanizer_dialog.hpp"

#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QMetaObject>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <utility>

namespace {
std::filesystem::path pathFromQString(const QString& value) {
#ifdef _WIN32
    return std::filesystem::path(value.toStdWString());
#else
    const QByteArray bytes = value.toUtf8();
    return std::filesystem::u8path(
        std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())));
#endif
}
}

LiveHumanizerDialog::LiveHumanizerDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Ventu Live Humanizer — 133 modules");
    setMinimumSize(1120, 720);
    resize(1280, 820);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(10);

    auto* heading = new QLabel("VENTU LIVE HUMANIZER  /  133");
    heading->setObjectName("dialogHeading");
    auto* subtitle = new QLabel(
        "7 СЕМЕЙСТВ DSP  ·  ИСХОДНЫЕ ПАРАМЕТРЫ  ·  ДЕТЕРМИНИРОВАННЫЙ OFFLINE-РЕНДЕР");
    subtitle->setObjectName("dialogSubtitle");
    root->addWidget(heading);
    root->addWidget(subtitle);

    auto* columns = new QHBoxLayout();
    library_ = new QListWidget(this);
    library_->setMinimumWidth(300);
    library_->setAlternatingRowColors(true);

    auto* center = new QVBoxLayout();
    description_ = new QLabel("Выбери модуль, чтобы увидеть описание из исходного реестра.");
    description_->setWordWrap(true);
    description_->setMinimumHeight(100);
    description_->setObjectName("dialogNote");
    center->addWidget(description_);

    auto* controls = new QFormLayout();
    const auto makeControl = [this, controls](const QString& name,
                                               QDoubleSpinBox*& control,
                                               double minimum, double maximum,
                                               int decimals) {
        control = new QDoubleSpinBox(this);
        control->setRange(minimum, maximum);
        control->setDecimals(decimals);
        control->setSingleStep(decimals == 0 ? 1.0 : 0.05);
        control->setKeyboardTracking(false);
        QObject::connect(control,
                         qOverload<double>(&QDoubleSpinBox::valueChanged),
                         this, [this](double) { updateSelectedParameters(); });
        controls->addRow(name, control);
    };
    makeControl("P1 · compatibility slot", p1_, 0.0, 100.0, 0);
    makeControl("P2 · compatibility slot", p2_, 0.0, 100.0, 0);
    makeControl("P3 · compatibility slot", p3_, 0.0, 100.0, 0);
    makeControl("P4 · compatibility slot", p4_, 0.0, 100.0, 0);
    makeControl("P5 · signed slot", p5_, -1.0, 1.0, 2);
    auto* controlBox = new QWidget(this);
    controlBox->setLayout(controls);
    center->addWidget(controlBox);
    auto* note = new QLabel(
        "В документе исходные пять параметров не имеют названий. "
        "Здесь они сохранены как P1–P5; адаптер использует явно описанное "
        "в проекте макро-сопоставление.");
    note->setWordWrap(true);
    note->setObjectName("dialogNote");
    center->addWidget(note);
    center->addStretch(1);

    auto* rackColumn = new QVBoxLayout();
    auto* rackTitle = new QLabel("ЦЕПОЧКА ОБРАБОТКИ");
    rackTitle->setObjectName("dialogSectionTitle");
    rackList_ = new QListWidget(this);
    rackList_->setMinimumWidth(270);
    rackColumn->addWidget(rackTitle);
    rackColumn->addWidget(rackList_, 1);

    columns->addWidget(library_, 3);
    columns->addLayout(center, 4);
    columns->addLayout(rackColumn, 3);
    root->addLayout(columns, 1);

    auto* actions = new QHBoxLayout();
    importButton_ = new QPushButton("Загрузить WAV…", this);
    addButton_ = new QPushButton("Добавить модуль →", this);
    removeButton_ = new QPushButton("Удалить из цепочки", this);
    renderButton_ = new QPushButton("ОБРАБОТАТЬ И ЭКСПОРТИРОВАТЬ", this);
    renderButton_->setObjectName("primaryButton");
    actions->addWidget(importButton_);
    actions->addWidget(addButton_);
    actions->addWidget(removeButton_);
    actions->addStretch(1);
    actions->addWidget(renderButton_);
    root->addLayout(actions);

    sourceLabel_ = new QLabel("Источник: WAV не загружен. Поддерживаются PCM16, PCM24 и Float32.");
    sourceLabel_->setWordWrap(true);
    status_ = new QLabel(
        "Reaper проверяет каталог и контракт; нативный DSP VentuSample выполняет offline-обработку.");
    status_->setWordWrap(true);
    root->addWidget(sourceLabel_);
    root->addWidget(status_);

    for (const auto& module : ventu::liveHumanizerCatalog()) {
        const QString label = QString("%1  ·  %2")
            .arg(module.index, 3, 10, QChar('0'))
            .arg(QString::fromUtf8(module.name.data(),
                                   static_cast<qsizetype>(module.name.size())));
        auto* item = new QListWidgetItem(label, library_);
        item->setData(Qt::UserRole, QString::fromUtf8(
            module.id.data(), static_cast<qsizetype>(module.id.size())));
        item->setToolTip(QString::fromUtf8(module.descriptionRu.data(),
                                           static_cast<qsizetype>(module.descriptionRu.size())));
    }
    library_->setCurrentRow(0);

    connect(library_, &QListWidget::currentRowChanged,
            this, [this](int) { showModuleDetails(); });
    connect(rackList_, &QListWidget::currentRowChanged,
            this, [this](int row) { if (row >= 0) loadSelectedParameters(); });
    connect(importButton_, &QPushButton::clicked, this, [this] { loadInput(); });
    connect(addButton_, &QPushButton::clicked, this, [this] { addSelectedModule(); });
    connect(removeButton_, &QPushButton::clicked, this, [this] { removeSelectedModule(); });
    connect(renderButton_, &QPushButton::clicked, this, [this] { exportProcessed(); });

    showModuleDetails();
    refreshRack();
}

LiveHumanizerDialog::~LiveHumanizerDialog() {
    if (worker_.joinable()) worker_.join();
}

void LiveHumanizerDialog::showModuleDetails() {
    const auto* item = library_ ? library_->currentItem() : nullptr;
    if (!item) return;
    const auto id = item->data(Qt::UserRole).toString().toStdString();
    const auto* module = ventu::findLiveHumanizer(id);
    if (!module) return;
    const auto name = QString::fromUtf8(module->name.data(),
                                        static_cast<qsizetype>(module->name.size()));
    const auto desc = QString::fromUtf8(module->descriptionRu.data(),
                                        static_cast<qsizetype>(module->descriptionRu.size()));
    const auto family = QString::fromUtf8(
        ventu::liveHumanizerFamilyName(module->family).data(),
        static_cast<qsizetype>(ventu::liveHumanizerFamilyName(module->family).size()));
    description_->setText(QString("%1  ·  %2\n%3\n\nID: %4")
        .arg(name, family, desc, QString::fromStdString(std::string(module->id))));
}

ventu::LiveHumanizerParameters LiveHumanizerDialog::parametersFromControls() const {
    return {static_cast<float>(p1_->value()), static_cast<float>(p2_->value()),
            static_cast<float>(p3_->value()), static_cast<float>(p4_->value()),
            static_cast<float>(p5_->value())};
}

void LiveHumanizerDialog::setParameterControls(
    const ventu::LiveHumanizerParameters& parameters) {
    p1_->setValue(parameters.p1);
    p2_->setValue(parameters.p2);
    p3_->setValue(parameters.p3);
    p4_->setValue(parameters.p4);
    p5_->setValue(parameters.p5);
}

void LiveHumanizerDialog::refreshRack() {
    const int selected = rackList_->currentRow();
    rackList_->clear();
    for (std::size_t i = 0; i < rack_.size(); ++i) {
        const auto* module = ventu::findLiveHumanizer(rack_[i].moduleId);
        const QString name = module
            ? QString::fromUtf8(module->name.data(), static_cast<qsizetype>(module->name.size()))
            : QString::fromStdString(rack_[i].moduleId);
        rackList_->addItem(QString("%1. %2").arg(i + 1).arg(name));
    }
    if (!rack_.empty()) {
        rackList_->setCurrentRow(std::clamp(selected, 0, static_cast<int>(rack_.size()) - 1));
        loadSelectedParameters();
    }
    removeButton_->setEnabled(!rack_.empty());
    renderButton_->setEnabled(!rack_.empty() && !sourceBuffer_.left.empty());
}

void LiveHumanizerDialog::loadSelectedParameters() {
    const int row = rackList_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rack_.size()) return;
    setParameterControls(rack_[static_cast<std::size_t>(row)].parameters);
}

void LiveHumanizerDialog::updateSelectedParameters() {
    if (!rackList_) return;
    const int row = rackList_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rack_.size()) return;
    rack_[static_cast<std::size_t>(row)].parameters = parametersFromControls();
}

void LiveHumanizerDialog::loadInput() {
    const QString file = QFileDialog::getOpenFileName(
        this, "Загрузить исходный WAV", {},
        "WAV audio (*.wav);;All files (*.*)");
    if (file.isEmpty()) return;

    ventu::AudioSuiteBuffer loaded;
    std::string error;
    if (!ventu::loadWav(pathFromQString(file), loaded, error)) {
        QMessageBox::warning(this, "Не удалось открыть WAV", QString::fromStdString(error));
        return;
    }
    sourcePath_ = pathFromQString(file);
    sourceBuffer_ = std::move(loaded);
    const double seconds = static_cast<double>(sourceBuffer_.frames())
        / static_cast<double>(sourceBuffer_.sampleRate);
    sourceLabel_->setText(QString("Источник: %1  ·  %2 Hz  ·  stereo float  ·  %3 с  ·  %4 кадров")
        .arg(QFileInfo(file).fileName())
        .arg(sourceBuffer_.sampleRate)
        .arg(seconds, 0, 'f', 2)
        .arg(static_cast<qulonglong>(sourceBuffer_.frames())));
    status_->setText("Источник загружен. Добавь модули, настрой P1–P5 и экспортируй результат.");
    refreshRack();
}

void LiveHumanizerDialog::addSelectedModule() {
    const auto* item = library_->currentItem();
    if (!item) return;
    const auto id = item->data(Qt::UserRole).toString().toStdString();
    const auto* module = ventu::findLiveHumanizer(id);
    if (!module) return;
    rack_.push_back({std::string(module->id), module->defaults});
    refreshRack();
    rackList_->setCurrentRow(static_cast<int>(rack_.size()) - 1);
    loadSelectedParameters();
}

void LiveHumanizerDialog::removeSelectedModule() {
    const int row = rackList_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rack_.size()) return;
    rack_.erase(rack_.begin() + row);
    refreshRack();
}

void LiveHumanizerDialog::setBusy(bool busy) {
    importButton_->setEnabled(!busy);
    addButton_->setEnabled(!busy);
    removeButton_->setEnabled(!busy && !rack_.empty());
    renderButton_->setEnabled(!busy && !rack_.empty() && !sourceBuffer_.left.empty());
    library_->setEnabled(!busy);
    rackList_->setEnabled(!busy);
    p1_->setEnabled(!busy); p2_->setEnabled(!busy); p3_->setEnabled(!busy);
    p4_->setEnabled(!busy); p5_->setEnabled(!busy);
}

void LiveHumanizerDialog::exportProcessed() {
    if (sourceBuffer_.left.empty() || rack_.empty()) return;
    const QString output = QFileDialog::getSaveFileName(
        this, "Экспорт обработанного WAV", "ventu-live-humanizer.wav",
        "WAV PCM16 (*.wav)");
    if (output.isEmpty()) return;

    if (worker_.joinable()) worker_.join();
    auto audio = sourceBuffer_;
    auto chain = rack_;
    const auto path = pathFromQString(output);
    setBusy(true);
    status_->setText("Рендер выполняется в offline worker. Исходный файл не изменяется.");

    worker_ = std::thread([this, audio = std::move(audio), chain = std::move(chain),
                           path, output]() mutable {
        std::string error;
        const bool processed = ventu::processLiveHumanizerChain(audio, chain, error);
        const bool saved = processed && ventu::savePcm16Wav(path, audio, error);
        const QString details = saved
            ? QString("Готово: %1").arg(QFileInfo(output).fileName())
            : QString::fromStdString(error);
        QMetaObject::invokeMethod(this, [this, saved, details] {
            setBusy(false);
            status_->setText(saved ? details : "Ошибка: " + details);
            if (saved) QMessageBox::information(this, "Live Humanizer", details);
            else QMessageBox::warning(this, "Live Humanizer", details);
        }, Qt::QueuedConnection);
    });
}
