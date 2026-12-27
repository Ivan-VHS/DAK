#include "audio_workstation_dialog.hpp"

#include "audio_suite.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMetaObject>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace {
QString fromUtf8(std::string_view value) {
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

std::filesystem::path pathFromQString(const QString& value) {
#ifdef _WIN32
    return std::filesystem::path(value.toStdWString());
#else
    const QByteArray bytes = value.toUtf8();
    return std::filesystem::u8path(
        std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())));
#endif
}

QString engineKey(ventu::AudioWorkstationEngine engine) {
    switch (engine) {
    case ventu::AudioWorkstationEngine::Quantum: return "quantum";
    case ventu::AudioWorkstationEngine::AudioSuite: return "suite";
    case ventu::AudioWorkstationEngine::LiveHumanizer: return "humanizer";
    }
    return {};
}

bool validPresetParameters(const ventu::AudioWorkstationModuleDescriptor& module,
                           const QJsonArray& array,
                           std::array<double, 5>& values) {
    if (array.size() != 5) return false;
    for (qsizetype i = 0; i < 5; ++i) {
        if (!array[i].isDouble()) return false;
        const double value = array[i].toDouble();
        if (!std::isfinite(value)
            || value < module.minimums[static_cast<std::size_t>(i)]
            || value > module.maximums[static_cast<std::size_t>(i)]) return false;
        values[static_cast<std::size_t>(i)] = value;
    }
    return true;
}
}

AudioWorkstationDialog::AudioWorkstationDialog(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("unifiedAudioWorkstation"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(10, 8, 10, 8);
    root->setSpacing(6);

    auto* heading = new QLabel("ЕДИНЫЙ ПЛАГИН-ЦЕНТР");
    heading->setObjectName("dialogHeading");
    auto* subtitle = new QLabel(
        "332 ПРОЦЕССОРА  ·  QUANTUM 133  ·  AUDIO SUITE 66  ·  HUMANIZER 133  ·  OFFLINE");
    subtitle->setObjectName("dialogSubtitle");
    root->addWidget(heading);
    root->addWidget(subtitle);

    auto* columns = new QHBoxLayout();
    columns->setSpacing(8);
    auto* browser = new QVBoxLayout();
    browser->setSpacing(6);
    search_ = new QLineEdit(this);
    search_->setPlaceholderText("Поиск по названию, ID или описанию…");
    engineFilter_ = new QComboBox(this);
    engineFilter_->addItem("Все движки · 332", "all");
    engineFilter_->addItem("Quantum Audio · 133", "quantum");
    engineFilter_->addItem("Audio Suite · 66", "suite");
    engineFilter_->addItem("Live Humanizer · 133", "humanizer");
    library_ = new QListWidget(this);
    library_->setMinimumWidth(205);
    library_->setAlternatingRowColors(true);
    library_->setUniformItemSizes(true);
    browser->addWidget(search_);
    browser->addWidget(engineFilter_);
    browser->addWidget(library_, 1);

    auto* centre = new QVBoxLayout();
    centre->setSpacing(6);
    description_ = new QLabel("Выбери процессор из объединённого каталога.");
    description_->setWordWrap(true);
    description_->setMinimumHeight(64);
    description_->setMaximumHeight(104);
    description_->setObjectName("dialogNote");
    centre->addWidget(description_);

    auto* form = new QFormLayout();
    const std::array<QString, 5> initialLabels{
        "Amount", "Tone / Wet", "Rate", "Mix / Tone", "Width / P5"
    };
    for (std::size_t i = 0; i < controls_.size(); ++i) {
        controlLabels_[i] = new QLabel(initialLabels[i], this);
        controls_[i] = new QDoubleSpinBox(this);
        controls_[i]->setRange(0.0, 1.0);
        controls_[i]->setDecimals(3);
        controls_[i]->setSingleStep(0.01);
        controls_[i]->setKeyboardTracking(false);
        controls_[i]->setMinimumWidth(92);
        controls_[i]->setMaximumWidth(180);
        form->addRow(controlLabels_[i], controls_[i]);
        connect(controls_[i], qOverload<double>(&QDoubleSpinBox::valueChanged),
                this, [this](double) { updateSelectedParameters(); });
    }
    auto* formWidget = new QWidget(this);
    formWidget->setLayout(form);
    centre->addWidget(formWidget);

    auto* stagesTitle = new QLabel("ФИНИШНАЯ ОБРАБОТКА");
    stagesTitle->setObjectName("dialogSectionTitle");
    centre->addWidget(stagesTitle);
    stochastic_ = new QCheckBox("Stochastic", this);
    living_ = new QCheckBox("Living Enhance", this);
    mastering_ = new QCheckBox("Mastering", this);
    stochastic_->setToolTip("Детерминированный вариант маршрута из каталога Audio Suite.");
    living_->setToolTip("Oversampling, transient shaping, de-harsh и ceiling.");
    mastering_->setToolTip("DC removal и linked true-peak lookahead limiter.");
    auto* stages = new QHBoxLayout();
    stages->setSpacing(10);
    stages->addWidget(stochastic_);
    stages->addWidget(living_);
    stages->addWidget(mastering_);
    stages->addStretch(1);
    centre->addLayout(stages);
    auto* stageNote = new QLabel("ОФЛАЙН · ИСХОДНИК НЕ МЕНЯЕТСЯ");
    stageNote->setObjectName("dialogNote");
    stageNote->setWordWrap(false);
    centre->addWidget(stageNote);
    centre->addStretch(1);

    auto* rackColumn = new QVBoxLayout();
    rackColumn->setSpacing(6);
    auto* rackTitle = new QLabel("ЦЕПОЧКА");
    rackTitle->setObjectName("dialogSectionTitle");
    rackList_ = new QListWidget(this);
    rackList_->setMinimumWidth(190);
    rackList_->setUniformItemSizes(true);
    rackColumn->addWidget(rackTitle);
    rackColumn->addWidget(rackList_, 1);

    columns->addLayout(browser, 3);
    columns->addLayout(centre, 4);
    columns->addLayout(rackColumn, 3);
    root->addLayout(columns, 1);

    auto* actions = new QHBoxLayout();
    importButton_ = new QPushButton("Открыть WAV…", this);
    auto* savePresetButton = new QPushButton("Сохранить цепочку…", this);
    auto* loadPresetButton = new QPushButton("Загрузить цепочку…", this);
    addButton_ = new QPushButton("Добавить →", this);
    removeButton_ = new QPushButton("Убрать", this);
    renderButton_ = new QPushButton("ОБРАБОТАТЬ → WAV", this);
    renderButton_->setObjectName("primaryButton");
    actions->addWidget(importButton_);
    actions->addWidget(savePresetButton);
    actions->addWidget(loadPresetButton);
    actions->addWidget(addButton_);
    actions->addWidget(removeButton_);
    actions->addStretch(1);
    actions->addWidget(renderButton_);
    root->addLayout(actions);

    sourceLabel_ = new QLabel("Источник: WAV не выбран · PCM16 / PCM24 / Float32");
    sourceLabel_->setWordWrap(false);
    sourceLabel_->setMaximumHeight(22);
    status_ = new QLabel("Один каталог · три DSP-движка · до 512 эффектов в цепочке.");
    status_->setWordWrap(false);
    status_->setMaximumHeight(24);
    root->addWidget(sourceLabel_);
    root->addWidget(status_);

    connect(search_, &QLineEdit::textChanged, this, [this](const QString&) { filterCatalog(); });
    connect(engineFilter_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int) { filterCatalog(); });
    connect(library_, &QListWidget::currentRowChanged,
            this, [this](int) { showSelectedModule(); });
    connect(rackList_, &QListWidget::currentRowChanged,
            this, [this](int row) { if (row >= 0) loadSelectedParameters(); });
    connect(importButton_, &QPushButton::clicked, this, [this] { importAudio(); });
    connect(savePresetButton, &QPushButton::clicked, this, [this] { savePreset(); });
    connect(loadPresetButton, &QPushButton::clicked, this, [this] { loadPreset(); });
    connect(addButton_, &QPushButton::clicked, this, [this] { addSelectedModule(); });
    connect(removeButton_, &QPushButton::clicked, this, [this] { removeSelectedModule(); });
    connect(renderButton_, &QPushButton::clicked, this, [this] { renderExport(); });

    filterCatalog();
    refreshRack();
}

AudioWorkstationDialog::~AudioWorkstationDialog() {
    if (worker_.joinable()) worker_.join();
}

void AudioWorkstationDialog::filterCatalog() {
    const QString query = search_->text().trimmed().toLower();
    const QString engine = engineFilter_->currentData().toString();
    const auto& catalog = ventu::audioWorkstationCatalog();
    const QSignalBlocker blocker(library_);
    library_->clear();
    for (const auto& module : catalog) {
        if (engine != "all" && engine != engineKey(module.engine)) continue;
        const QString searchable = fromUtf8(module.name + " " + module.key + " "
                                              + module.category + " " + module.description)
                                       .toLower();
        if (!query.isEmpty() && !searchable.contains(query)) continue;
        auto* item = new QListWidgetItem(
            QString("%1  ·  %2").arg(fromUtf8(module.name), fromUtf8(module.engineName)),
            library_);
        item->setData(Qt::UserRole, fromUtf8(module.key));
        item->setToolTip(QString("%1\n%2\n%3")
            .arg(fromUtf8(module.key), fromUtf8(module.category), fromUtf8(module.description)));
    }
    if (library_->count() > 0) library_->setCurrentRow(0);
    showSelectedModule();
}

void AudioWorkstationDialog::showSelectedModule() {
    const auto* item = library_ ? library_->currentItem() : nullptr;
    if (!item) return;
    const auto* module = ventu::findAudioWorkstationModule(
        item->data(Qt::UserRole).toString().toStdString());
    if (!module) return;
    description_->setText(QString("%1  ·  %2\n%3\n\nID: %4")
        .arg(fromUtf8(module->name), fromUtf8(module->engineName),
             fromUtf8(module->description), fromUtf8(module->key)));
    setControls(*module, module->defaults);
}

void AudioWorkstationDialog::setControls(
    const ventu::AudioWorkstationModuleDescriptor& module,
    const std::array<double, 5>& parameters) {
    loadingControls_ = true;
    for (std::size_t i = 0; i < controls_.size(); ++i) {
        const bool active = i < module.parameterCount;
        controlLabels_[i]->setText(active
            ? fromUtf8(module.parameterLabels[i])
            : QString("—"));
        controls_[i]->setEnabled(active);
        controls_[i]->setRange(module.minimums[i], module.maximums[i]);
        controls_[i]->setDecimals(module.engine == ventu::AudioWorkstationEngine::LiveHumanizer && i == 4u
                                  ? 2 : (module.engine == ventu::AudioWorkstationEngine::LiveHumanizer ? 0 : 3));
        controls_[i]->setSingleStep(module.engine == ventu::AudioWorkstationEngine::LiveHumanizer
                                    ? 1.0 : 0.01);
        controls_[i]->setValue(parameters[i]);
    }
    loadingControls_ = false;
}

std::array<double, 5> AudioWorkstationDialog::parametersFromControls() const {
    std::array<double, 5> result{};
    for (std::size_t i = 0; i < controls_.size(); ++i)
        result[i] = controls_[i]->value();
    return result;
}

void AudioWorkstationDialog::refreshRack() {
    const int selected = rackList_->currentRow();
    const QSignalBlocker blocker(rackList_);
    rackList_->clear();
    for (std::size_t i = 0; i < rack_.size(); ++i) {
        const auto& step = rack_[i];
        const auto* module = ventu::findAudioWorkstationModule(
            engineKey(step.engine).toStdString() + ":" + step.moduleId);
        const QString name = module ? fromUtf8(module->name) : QString::fromStdString(step.moduleId);
        const QString engine = module ? fromUtf8(module->engineName) : engineKey(step.engine);
        rackList_->addItem(QString("%1. %2  ·  %3").arg(static_cast<qulonglong>(i + 1u)).arg(name, engine));
    }
    if (!rack_.empty()) {
        rackList_->setCurrentRow(std::clamp(selected, 0, static_cast<int>(rack_.size()) - 1));
    }
    removeButton_->setEnabled(!rack_.empty());
    renderButton_->setEnabled(!source_.samples.empty());
}

void AudioWorkstationDialog::loadSelectedParameters() {
    const int row = rackList_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rack_.size()) return;
    const auto& step = rack_[static_cast<std::size_t>(row)];
    const auto* module = ventu::findAudioWorkstationModule(
        engineKey(step.engine).toStdString() + ":" + step.moduleId);
    if (!module) return;
    description_->setText(QString("%1  ·  %2\n%3\n\nID: %4")
        .arg(fromUtf8(module->name), fromUtf8(module->engineName),
             fromUtf8(module->description), fromUtf8(module->key)));
    setControls(*module, step.parameters);
}

void AudioWorkstationDialog::updateSelectedParameters() {
    if (loadingControls_) return;
    const int row = rackList_ ? rackList_->currentRow() : -1;
    if (row < 0 || static_cast<std::size_t>(row) >= rack_.size()) return;
    rack_[static_cast<std::size_t>(row)].parameters = parametersFromControls();
}

void AudioWorkstationDialog::importAudio() {
    const QString file = QFileDialog::getOpenFileName(
        this, "Открыть аудио", {}, "WAV audio (*.wav);;All files (*.*)");
    if (file.isEmpty()) return;
    ventu::AudioSuiteBuffer loaded;
    std::string error;
    if (!ventu::loadWav(pathFromQString(file), loaded, error)) {
        QMessageBox::warning(this, "Не удалось открыть WAV", QString::fromStdString(error));
        return;
    }

    source_ = {};
    source_.sampleRate = loaded.sampleRate;
    source_.channels = 2;
    source_.samples.resize(loaded.frames() * 2u);
    for (std::size_t frame = 0; frame < loaded.frames(); ++frame) {
        source_.samples[frame * 2u] = loaded.left[frame];
        source_.samples[frame * 2u + 1u] = loaded.right[frame];
    }
    sourceLabel_->setText(QString("WAV: %1  ·  %2 Hz  ·  %3 кадров")
        .arg(QFileInfo(file).fileName())
        .arg(source_.sampleRate)
        .arg(static_cast<qulonglong>(source_.frames())));
    sourceLabel_->setToolTip(file);
    status_->setText("Аудио загружено. Собери цепочку из любого из трёх DSP-движков.");
    refreshRack();
}

void AudioWorkstationDialog::addSelectedModule() {
    const auto* item = library_->currentItem();
    if (!item) return;
    const auto key = item->data(Qt::UserRole).toString().toStdString();
    const auto* descriptor = ventu::findAudioWorkstationModule(key);
    if (!descriptor) return;
    if (rack_.size() >= 512u) {
        QMessageBox::warning(this, "Лимит цепочки", "Цепочка ограничена 512 процессорами.");
        return;
    }
    rack_.push_back(ventu::makeAudioWorkstationStep(key));
    refreshRack();
    rackList_->setCurrentRow(static_cast<int>(rack_.size()) - 1);
    loadSelectedParameters();
}

void AudioWorkstationDialog::removeSelectedModule() {
    const int row = rackList_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rack_.size()) return;
    rack_.erase(rack_.begin() + row);
    refreshRack();
}

void AudioWorkstationDialog::savePreset() {
    const QString file = QFileDialog::getSaveFileName(
        this, "Сохранить цепочку", "ventu-audio-workstation.vaw.json",
        "Ventu audio workstation preset (*.vaw.json);;JSON (*.json)");
    if (file.isEmpty()) return;

    QJsonArray chain;
    for (const auto& step : rack_) {
        QJsonArray parameters;
        for (double value : step.parameters) parameters.append(value);
        QJsonObject item;
        item["engine"] = engineKey(step.engine);
        item["module_id"] = QString::fromStdString(step.moduleId);
        item["parameters"] = parameters;
        chain.append(item);
    }
    QJsonObject stages;
    stages["stochastic_router"] = stochastic_->isChecked();
    stages["living_enhancer"] = living_->isChecked();
    stages["mastering"] = mastering_->isChecked();

    QJsonObject root;
    root["schema"] = "ventusample.audio-workstation-preset.v1";
    root["name"] = QFileInfo(file).completeBaseName();
    root["chain"] = chain;
    root["stages"] = stages;

    QFile output(file);
    if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Ошибка сохранения", output.errorString());
        return;
    }
    output.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    output.close();
    status_->setText(QString("Цепочка сохранена: %1").arg(QFileInfo(file).fileName()));
}

void AudioWorkstationDialog::loadPreset() {
    const QString file = QFileDialog::getOpenFileName(
        this, "Загрузить цепочку", {},
        "Ventu audio workstation preset (*.vaw.json *.json);;JSON (*.json)");
    if (file.isEmpty()) return;

    QFile input(file);
    if (!input.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка чтения", input.errorString());
        return;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(input.readAll(), &parseError);
    input.close();
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        QMessageBox::warning(this, "Некорректный preset", parseError.errorString());
        return;
    }
    const auto root = document.object();
    if (root.value("schema").toString() != "ventusample.audio-workstation-preset.v1"
        || !root.value("chain").isArray() || !root.value("stages").isObject()) {
        QMessageBox::warning(this, "Некорректный preset", "Неизвестная схема или структура цепочки.");
        return;
    }
    const auto sourceChain = root.value("chain").toArray();
    if (sourceChain.size() > 512) {
        QMessageBox::warning(this, "Некорректный preset", "Цепочка превышает лимит 512 модулей.");
        return;
    }

    std::vector<ventu::AudioWorkstationStep> candidate;
    candidate.reserve(static_cast<std::size_t>(sourceChain.size()));
    for (const auto& value : sourceChain) {
        if (!value.isObject()) {
            QMessageBox::warning(this, "Некорректный preset", "Неверная запись модуля.");
            return;
        }
        const auto item = value.toObject();
        const QString engine = item.value("engine").toString();
        const QString moduleId = item.value("module_id").toString();
        const QString key = engine + ":" + moduleId;
        const auto* descriptor = ventu::findAudioWorkstationModule(key.toStdString());
        if (!descriptor || !item.value("parameters").isArray()) {
            QMessageBox::warning(this, "Некорректный preset",
                                 QString("Неизвестный модуль: %1").arg(key));
            return;
        }
        std::array<double, 5> parameters{};
        if (!validPresetParameters(*descriptor, item.value("parameters").toArray(), parameters)) {
            QMessageBox::warning(this, "Некорректный preset",
                                 QString("Недопустимые параметры модуля: %1").arg(key));
            return;
        }
        auto step = ventu::makeAudioWorkstationStep(key.toStdString());
        step.parameters = parameters;
        candidate.push_back(std::move(step));
    }

    const auto stages = root.value("stages").toObject();
    rack_ = std::move(candidate);
    stochastic_->setChecked(stages.value("stochastic_router").toBool(false));
    living_->setChecked(stages.value("living_enhancer").toBool(false));
    mastering_->setChecked(stages.value("mastering").toBool(false));
    refreshRack();
    if (!rack_.empty()) loadSelectedParameters();
    status_->setText(QString("Цепочка загружена: %1").arg(QFileInfo(file).fileName()));
}

void AudioWorkstationDialog::setBusy(bool busy) {
    importButton_->setEnabled(!busy);
    addButton_->setEnabled(!busy);
    removeButton_->setEnabled(!busy && !rack_.empty());
    renderButton_->setEnabled(!busy && !source_.samples.empty());
    search_->setEnabled(!busy);
    engineFilter_->setEnabled(!busy);
    library_->setEnabled(!busy);
    rackList_->setEnabled(!busy);
    stochastic_->setEnabled(!busy);
    living_->setEnabled(!busy);
    mastering_->setEnabled(!busy);
    if (busy) {
        for (auto* control : controls_) control->setEnabled(false);
    } else {
        std::size_t activeCount = 0u;
        const int row = rackList_ ? rackList_->currentRow() : -1;
        if (row >= 0 && static_cast<std::size_t>(row) < rack_.size()) {
            const auto& step = rack_[static_cast<std::size_t>(row)];
            const auto key = engineKey(step.engine).toStdString() + ":" + step.moduleId;
            if (const auto* module = ventu::findAudioWorkstationModule(key))
                activeCount = module->parameterCount;
        } else if (library_ && library_->currentItem()) {
            if (const auto* module = ventu::findAudioWorkstationModule(
                    library_->currentItem()->data(Qt::UserRole).toString().toStdString()))
                activeCount = module->parameterCount;
        }
        for (std::size_t i = 0; i < controls_.size(); ++i)
            controls_[i]->setEnabled(i < activeCount);
    }
}

void AudioWorkstationDialog::renderExport() {
    if (source_.samples.empty()) {
        QMessageBox::information(this, "Источник не загружен", "Сначала открой WAV-файл.");
        return;
    }
    const QString output = QFileDialog::getSaveFileName(
        this, "Экспортировать обработанный WAV", "ventu-processed.wav",
        "WAV PCM16 (*.wav)");
    if (output.isEmpty()) return;
    if (worker_.joinable()) worker_.join();

    auto audio = source_;
    auto chain = rack_;
    ventu::AudioWorkstationOptions options;
    options.enableStochasticRouter = stochastic_->isChecked();
    options.stochastic.mode = ventu::MutationMode::MicroVariation;
    options.stochastic.seed = 0x5A17C0DEu;
    options.stochastic.minPlugins = 2u;
    options.stochastic.maxPlugins = 4u;
    options.enableLivingEnhancer = living_->isChecked();
    options.living.enabled = options.enableLivingEnhancer;
    options.enableMastering = mastering_->isChecked();
    options.mastering.enabled = options.enableMastering;
    const auto path = pathFromQString(output);
    setBusy(true);
    status_->setText("Offline render: единая цепочка выполняется в рабочем потоке.");

    worker_ = std::thread([this, audio = std::move(audio), chain = std::move(chain),
                           options, path, output]() mutable {
        const auto report = ventu::processAudioWorkstationChain(chain, audio, options);
        std::string error = report.message;
        bool saved = report.success;
        if (saved) {
            auto stereo = ventu::AudioSuiteBuffer{};
            stereo.sampleRate = audio.sampleRate;
            stereo.left.resize(audio.frames());
            stereo.right.resize(audio.frames());
            for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
                stereo.left[frame] = audio.samples[frame * 2u];
                stereo.right[frame] = audio.samples[frame * 2u + 1u];
            }
            saved = ventu::savePcm16Wav(path, stereo, error);
        }
        QString details = saved
            ? QString("Готово: %1 · стадий: %2 · модулей: %3")
                .arg(QFileInfo(output).fileName())
                .arg(report.completedSteps)
                .arg(static_cast<qulonglong>(report.processedModules.size()))
            : QString::fromStdString(error);
        if (saved) {
            details += QString("\\nPeak %1 dBFS · RMS %2 dBFS · clipped %3")
                .arg(report.diagnostics.peak > 0.0
                    ? 20.0 * std::log10(report.diagnostics.peak) : -120.0, 0, 'f', 1)
                .arg(report.diagnostics.rms > 0.0
                    ? 20.0 * std::log10(report.diagnostics.rms) : -120.0, 0, 'f', 1)
                .arg(static_cast<qulonglong>(report.diagnostics.clippedSamples));
            if (report.loudness.integratedLufs)
                details += QString(" · %1 LUFS").arg(*report.loudness.integratedLufs, 0, 'f', 1);
            details += report.stereoPhase.phaseRisk
                ? " · phase risk" : " · phase check clear";
        }
        QMetaObject::invokeMethod(this, [this, saved, details] {
            setBusy(false);
            status_->setText(saved ? details : "Ошибка: " + details);
            if (saved) QMessageBox::information(this, "Ventu Audio Foundry", details);
            else QMessageBox::warning(this, "Ventu Audio Foundry", details);
        }, Qt::QueuedConnection);
    });
}
