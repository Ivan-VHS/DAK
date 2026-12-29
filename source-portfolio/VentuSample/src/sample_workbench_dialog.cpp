#include "sample_workbench_dialog.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QAbstractItemView>
#include <QMessageBox>
#include <QMetaObject>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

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

QString pathToQString(const std::filesystem::path& value) {
#ifdef _WIN32
    return QString::fromStdWString(value.wstring());
#else
    const auto utf8 = value.u8string();
    return QString::fromUtf8(
        reinterpret_cast<const char*>(utf8.data()), static_cast<qsizetype>(utf8.size()));
#endif
}

QSpinBox* makeSpin(QFormLayout* form, const QString& label, int minimum,
                   int maximum, int initial, const QString& suffix = {}) {
    auto* spin = new QSpinBox(form->parentWidget());
    spin->setRange(minimum, maximum);
    spin->setValue(initial);
    spin->setSuffix(suffix);
    form->addRow(label, spin);
    return spin;
}

QComboBox* makeCombo(QFormLayout* form, const QString& label,
                     const QStringList& labels, const QList<int>& values,
                     int selected) {
    auto* combo = new QComboBox(form->parentWidget());
    for (qsizetype i = 0; i < labels.size(); ++i) {
        combo->addItem(labels[i], values[i]);
    }
    const int index = combo->findData(selected);
    if (index >= 0) combo->setCurrentIndex(index);
    form->addRow(label, combo);
    return combo;
}

QString dbText(double value) {
    return QString::number(value, 'f', 1) + " dBFS";
}
} // namespace

SampleWorkbenchDialog::SampleWorkbenchDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("CRATE — Sample Intelligence & MPC Workbench");
    setMinimumSize(980, 720);
    resize(1120, 790);

    auto* root = new QVBoxLayout(this);
    auto* heading = new QLabel("SAMPLE INTELLIGENCE  /  MPC WORKBENCH");
    heading->setStyleSheet("font-size:19px;font-weight:800;letter-spacing:1.5px;");
    auto* subtitle = new QLabel(
        "CRATE · 64-SLICE CHOP MAP · TRANSIENT / GRID / MICRO / ASYMMETRIC · OFFLINE RENDER");
    subtitle->setWordWrap(true);
    subtitle->setStyleSheet("color:#d3ad35;font-size:10px;font-weight:700;");
    root->addWidget(heading);
    root->addWidget(subtitle);

    auto* sourceRow = new QHBoxLayout();
    sourcePathEdit_ = new QLineEdit(this);
    sourcePathEdit_->setReadOnly(true);
    sourcePathEdit_->setPlaceholderText("Выбери исходный WAV — оригинал остаётся нетронутым");
    sourcePathEdit_->setAccessibleName("Путь к исходному WAV");
    importButton_ = new QPushButton("ИМПОРТ WAV…", this);
    sourceRow->addWidget(sourcePathEdit_, 1);
    sourceRow->addWidget(importButton_);
    root->addLayout(sourceRow);

    sourceSummary_ = new QLabel(
        "Источник не загружен. Поддерживаются WAV PCM16 / PCM24 / Float32, mono/stereo.");
    sourceSummary_->setWordWrap(true);
    sourceSummary_->setStyleSheet("padding:8px;border:1px solid #555;border-radius:4px;");
    root->addWidget(sourceSummary_);

    auto* columns = new QHBoxLayout();
    auto* left = new QVBoxLayout();
    auto* chopGroup = new QGroupBox("CHOP BENCH", this);
    auto* chopForm = new QFormLayout(chopGroup);
    modeBox_ = new QComboBox(chopGroup);
    modeBox_->addItem("Transient scan", static_cast<int>(ventu::sample_workbench::ChopMode::Transient));
    modeBox_->addItem("Grid", static_cast<int>(ventu::sample_workbench::ChopMode::Grid));
    modeBox_->addItem("Micro-chops", static_cast<int>(ventu::sample_workbench::ChopMode::Micro));
    modeBox_->addItem("Asymmetric phrase", static_cast<int>(ventu::sample_workbench::ChopMode::Asymmetric));
    chopForm->addRow("Нарезка", modeBox_);
    bpmSpin_ = makeSpin(chopForm, "BPM", 60, 190, 93);
    barsSpin_ = makeSpin(chopForm, "Длина фразы", 1, 16, 1, " bars");
    gridBox_ = makeCombo(chopForm, "Сетка на такт",
        {"1/4", "1/8", "1/16", "1/32"}, {4, 8, 16, 32}, 16);
    maxSlicesSpin_ = makeSpin(chopForm, "Лимит чопов", 1, 64, 64);
    microMsSpin_ = makeSpin(chopForm, "Размер micro-chop", 30, 120, 70, " ms");
    sensitivitySlider_ = new QSlider(Qt::Horizontal, chopGroup);
    sensitivitySlider_->setRange(0, 100);
    sensitivitySlider_->setValue(55);
    auto* sensitivityRow = new QWidget(chopGroup);
    auto* sensitivityLayout = new QHBoxLayout(sensitivityRow);
    sensitivityLayout->setContentsMargins(0, 0, 0, 0);
    auto* sensitivityValue = new QLabel("55%", sensitivityRow);
    sensitivityValue->setMinimumWidth(38);
    sensitivityLayout->addWidget(sensitivitySlider_, 1);
    sensitivityLayout->addWidget(sensitivityValue);
    chopForm->addRow("Transient sensitivity", sensitivityRow);
    connect(sensitivitySlider_, &QSlider::valueChanged, sensitivityValue,
        [sensitivityValue](int value) { sensitivityValue->setText(QString::number(value) + "%"); });
    left->addWidget(chopGroup);

    auto* renderGroup = new QGroupBox("POCKET / SAMPLE PROCESSING", this);
    auto* renderForm = new QFormLayout(renderGroup);
    pitchSpin_ = makeSpin(renderForm, "Pitch + speed", -12, 12, 0, " semitones");
    swingSpin_ = makeSpin(renderForm, "Sample swing", 54, 58, 56, "%");
    attackSpin_ = makeSpin(renderForm, "Attack", 0, 40, 1, " ms");
    releaseSpin_ = makeSpin(renderForm, "Release", 0, 100, 8, " ms");
    highPassSpin_ = makeSpin(renderForm, "Sample HPF", 0, 300, 0, " Hz");
    monoBelowSpin_ = makeSpin(renderForm, "Mono below", 0, 300, 120, " Hz");
    halfSpeedSpin_ = makeSpin(renderForm, "Half-speed parallel", 0, 35, 0, "%");
    headroomCheck_ = new QCheckBox("Сохранять запас по пику sample bus", renderGroup);
    headroomCheck_->setChecked(true);
    renderForm->addRow(headroomCheck_);
    headroomSpin_ = makeSpin(renderForm, "Peak ceiling", -18, 0, -6, " dBFS");
    gateCheck_ = new QCheckBox("Включить rhythmic gate", renderGroup);
    renderForm->addRow(gateCheck_);
    gateDivisionBox_ = makeCombo(renderForm, "Gate subdivision",
        {"1/8", "1/8 triplet", "1/16", "1/16 triplet", "1/32"},
        {2, 3, 4, 6, 8}, 4);
    gateOpenSpin_ = makeSpin(renderForm, "Gate open", 20, 100, 70, "%");
    tapeStopSpin_ = makeSpin(renderForm, "Tape-stop tail", 0, 50, 0, "%");
    left->addWidget(renderGroup);
    left->addStretch();

    auto* right = new QVBoxLayout();
    auto* analysisGroup = new QGroupBox("CRATE SCOUT — SOURCE ANALYSIS", this);
    auto* analysisLayout = new QVBoxLayout(analysisGroup);
    analysisSummary_ = new QLabel("Peak / RMS / crest / first 150 ms / 20–110 Hz / 200–450 Hz / stereo phase");
    analysisSummary_->setWordWrap(true);
    analysisSummary_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    analysisLayout->addWidget(analysisSummary_);
    analyzeButton_ = new QPushButton("АНАЛИЗИРОВАТЬ ИСХОДНИК", analysisGroup);
    analysisLayout->addWidget(analyzeButton_);
    right->addWidget(analysisGroup);

    auto* mapGroup = new QGroupBox("CHOP MAP", this);
    auto* mapLayout = new QVBoxLayout(mapGroup);
    chopList_ = new QListWidget(mapGroup);
    chopList_->setAlternatingRowColors(true);
    chopList_->setDragDropMode(QAbstractItemView::InternalMove);
    chopList_->setDefaultDropAction(Qt::MoveAction);
    chopList_->setToolTip("Перетаскивай срезы мышью, чтобы менять MPC-последовательность перед рендером.");
    mapLayout->addWidget(chopList_, 1);
    chopButton_ = new QPushButton("ПОСТРОИТЬ CHOP MAP", mapGroup);
    mapLayout->addWidget(chopButton_);
    right->addWidget(mapGroup, 1);

    columns->addLayout(left, 1);
    columns->addLayout(right, 1);
    root->addLayout(columns, 1);

    auto* footer = new QHBoxLayout();
    status_ = new QLabel("Выбери WAV, затем выполни анализ и построй карту нарезки.", this);
    status_->setWordWrap(true);
    renderButton_ = new QPushButton("RENDER CHOPS → EXPORT WAV", this);
    renderButton_->setStyleSheet("font-weight:800;padding:10px;");
    renderButton_->setEnabled(false);
    footer->addWidget(status_, 1);
    footer->addWidget(renderButton_);
    root->addLayout(footer);

    connect(importButton_, &QPushButton::clicked, this, [this] { loadSource(); });
    connect(analyzeButton_, &QPushButton::clicked, this, [this] { analyzeSource(); });
    connect(chopButton_, &QPushButton::clicked, this, [this] { buildMap(); });
    connect(renderButton_, &QPushButton::clicked, this, [this] { renderAndExport(); });
    connect(headroomCheck_, &QCheckBox::toggled, headroomSpin_, &QWidget::setEnabled);
}

SampleWorkbenchDialog::~SampleWorkbenchDialog() {
    if (worker_.joinable()) worker_.join();
}

void SampleWorkbenchDialog::loadSource() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Импорт исходного WAV", sourcePathEdit_->text(),
        "WAV audio (*.wav);;All files (*.*)");
    if (path.isEmpty()) return;

    ventu::AudioSuiteBuffer loaded;
    std::string error;
    if (!ventu::loadWav(pathFromQString(path), loaded, error)) {
        QMessageBox::warning(this, "Не удалось импортировать WAV", QString::fromStdString(error));
        return;
    }

    sourcePath_ = pathFromQString(path);
    sourceBuffer_ = std::move(loaded);
    sourcePathEdit_->setText(path);
    const double duration = static_cast<double>(sourceBuffer_.frames()) /
                            static_cast<double>(sourceBuffer_.sampleRate);
    sourceSummary_->setText(QString("Источник: %1  ·  %2 Hz  ·  %3 s  ·  %4 frames  ·  mono/stereo → stereo buffer")
        .arg(QFileInfo(path).fileName())
        .arg(sourceBuffer_.sampleRate)
        .arg(duration, 0, 'f', 2)
        .arg(static_cast<qulonglong>(sourceBuffer_.frames())));
    analysisSummary_->setText("Нажми «Анализировать исходник», чтобы получить измерения и предупреждения.");
    chopList_->clear();
    chopMap_ = {};
    renderButton_->setEnabled(false);
    status_->setText("WAV импортирован. Оригинальный файл не меняется.");
}

ventu::sample_workbench::ChopOptions SampleWorkbenchDialog::chopOptions() const {
    ventu::sample_workbench::ChopOptions options;
    options.mode = static_cast<ventu::sample_workbench::ChopMode>(
        modeBox_->currentData().toInt());
    options.bpm = bpmSpin_->value();
    options.bars = barsSpin_->value();
    options.divisionsPerBar = gridBox_->currentData().toInt();
    options.maxSlices = maxSlicesSpin_->value();
    options.microSliceMs = microMsSpin_->value();
    options.sensitivity = static_cast<double>(sensitivitySlider_->value()) / 100.0;
    return options;
}

ventu::sample_workbench::RenderOptions SampleWorkbenchDialog::renderOptions() const {
    ventu::sample_workbench::RenderOptions options;
    options.bpm = bpmSpin_->value();
    options.pitchSemitones = pitchSpin_->value();
    options.groove.sampleSwingPercent = swingSpin_->value();
    options.attackMs = attackSpin_->value();
    options.releaseMs = releaseSpin_->value();
    options.highPassHz = highPassSpin_->value();
    options.monoBelowHz = monoBelowSpin_->value();
    options.halfSpeedBlendPercent = halfSpeedSpin_->value();
    options.headroomGuard = headroomCheck_->isChecked();
    options.headroomTargetDbfs = headroomSpin_->value();
    options.gateEnabled = gateCheck_->isChecked();
    options.gateSubdivisionsPerBeat = gateDivisionBox_->currentData().toInt();
    options.gateOpenPercent = gateOpenSpin_->value();
    options.tapeStopTailPercent = tapeStopSpin_->value();
    return options;
}

void SampleWorkbenchDialog::showAnalysis(
    const ventu::sample_workbench::AnalysisReport& report) {
    QString summary = QString(
        "Duration: %1 s  ·  Peak: %2  ·  RMS: %3  ·  Crest: %4 dB\n"
        "First 150 ms RMS: %5  ·  20–110 Hz: %6  ·  200–450 Hz: %7\n"
        "Stereo correlation: %8")
        .arg(report.durationSeconds, 0, 'f', 2)
        .arg(dbText(report.peakDbfs))
        .arg(dbText(report.rmsDbfs))
        .arg(report.crestDb, 0, 'f', 1)
        .arg(dbText(report.first150MsRmsDbfs))
        .arg(dbText(report.low20To110HzDbfs))
        .arg(dbText(report.mid200To450HzDbfs))
        .arg(report.stereoCorrelationValid
            ? QString::number(report.stereoCorrelation, 'f', 3)
            : QString("not measurable"));
    for (const auto& advisory : report.advisories) {
        summary += "\n• " + QString::fromStdString(advisory);
    }
    analysisSummary_->setText(summary);
}

void SampleWorkbenchDialog::analyzeSource() {
    if (worker_.joinable()) worker_.join();
    if (sourceBuffer_.left.empty()) {
        QMessageBox::information(this, "Нет исходника", "Сначала импортируй WAV.");
        return;
    }
    const auto source = sourceBuffer_;
    setBusy(true);
    status_->setText("Анализ исходника выполняется офлайн в рабочем потоке…");
    worker_ = std::thread([this, source] {
        ventu::sample_workbench::AnalysisReport report;
        std::string error;
        const bool ok = ventu::sample_workbench::analyzeSample(source, report, error);
        QMetaObject::invokeMethod(this, [this, ok, report, error] {
            setBusy(false);
            if (!ok) {
                status_->setText("Анализ не завершён.");
                QMessageBox::warning(this, "Ошибка анализа", QString::fromStdString(error));
                return;
            }
            showAnalysis(report);
            status_->setText("Анализ завершён. Метрики — диагностические подсказки, окончательный выбор за слухом.");
        }, Qt::QueuedConnection);
    });
}

void SampleWorkbenchDialog::buildMap() {
    if (worker_.joinable()) worker_.join();
    if (sourceBuffer_.left.empty()) {
        QMessageBox::information(this, "Нет исходника", "Сначала импортируй WAV.");
        return;
    }
    const auto source = sourceBuffer_;
    const auto options = chopOptions();
    setBusy(true);
    status_->setText("Поиск атак и построение карты нарезки выполняются в рабочем потоке…");
    worker_ = std::thread([this, source, options] {
        ventu::sample_workbench::ChopMap map;
        std::string error;
        const bool ok = ventu::sample_workbench::buildChopMap(source, options, map, error);
        QMetaObject::invokeMethod(this, [this, ok, map, error, options] {
            setBusy(false);
            if (!ok) {
                status_->setText("Карта нарезки не построена.");
                QMessageBox::warning(this, "Ошибка Chop Map", QString::fromStdString(error));
                return;
            }
            chopMap_ = map;
            chopList_->clear();
            for (std::size_t index = 0u; index < chopMap_.slices.size(); ++index) {
                const auto& slice = chopMap_.slices[index];
                const double start = static_cast<double>(slice.startFrame) /
                                     static_cast<double>(sourceBuffer_.sampleRate);
                const double end = static_cast<double>(slice.endFrame) /
                                   static_cast<double>(sourceBuffer_.sampleRate);
                auto* item = new QListWidgetItem(
                    QString("CHOP %1  ·  %2–%3 s  ·  %4 frames")
                        .arg(static_cast<qulonglong>(index + 1u), 2, 10, QChar('0'))
                        .arg(start, 0, 'f', 3)
                        .arg(end, 0, 'f', 3)
                        .arg(static_cast<qulonglong>(slice.endFrame - slice.startFrame)));
                item->setData(Qt::UserRole, static_cast<qulonglong>(index));
                item->setToolTip("Исходный срез " + QString::number(index + 1u) +
                                 ". Перетащи строку, чтобы изменить порядок рендера.");
                item->setFlags(item->flags() | Qt::ItemIsDragEnabled);
                chopList_->addItem(item);
            }
            renderButton_->setEnabled(!chopMap_.slices.empty());
            const QString fallback = chopMap_.usedTransientFallback
                ? " · transient fallback: один целый срез (не найдено уверенных атак)"
                : QString();
            status_->setText(QString("Chop Map: %1 slices · %2%3")
                .arg(chopMap_.slices.size())
                .arg(ventu::sample_workbench::toString(options.mode))
                .arg(fallback));
        }, Qt::QueuedConnection);
    });
}

void SampleWorkbenchDialog::renderAndExport() {
    if (worker_.joinable()) worker_.join();
    if (sourceBuffer_.left.empty() || chopMap_.slices.empty()) return;

    const QString destination = QFileDialog::getSaveFileName(
        this, "Экспортировать сэмпл-флип",
        pathToQString(sourcePath_.parent_path() /
            std::filesystem::path(sourcePath_.stem().u8string() + u8"_crate_flip.wav")),
        "WAV audio (*.wav)");
    if (destination.isEmpty()) return;

    std::vector<std::size_t> sequence;
    sequence.reserve(static_cast<std::size_t>(chopList_->count()));
    for (int row = 0; row < chopList_->count(); ++row) {
        const auto item = chopList_->item(row);
        bool ok = false;
        const qulonglong originalIndex = item->data(Qt::UserRole).toULongLong(&ok);
        if (!ok || originalIndex >= static_cast<qulonglong>(chopMap_.slices.size())) {
            QMessageBox::warning(this, "Некорректная Chop Map",
                                 "В последовательности обнаружен неизвестный индекс среза.");
            return;
        }
        sequence.push_back(static_cast<std::size_t>(originalIndex));
    }
    if (sequence.empty()) return;
    const auto source = sourceBuffer_;
    const auto map = chopMap_;
    const auto options = renderOptions();
    const auto output = pathFromQString(destination);
    setBusy(true);
    status_->setText("Рендер сэмпл-флипа и экспорт WAV выполняются в рабочем потоке…");

    worker_ = std::thread([this, source, map, sequence, options, output] {
        ventu::AudioSuiteBuffer rendered;
        std::string error;
        const bool renderOk = ventu::sample_workbench::renderChopSequence(
            source, map, sequence, options, rendered, error);
        const bool saved = renderOk && ventu::savePcm16Wav(output, rendered, error);
        QMetaObject::invokeMethod(this, [this, saved, error, output, frames = rendered.frames()] {
            setBusy(false);
            if (!saved) {
                status_->setText("Рендер не завершён.");
                QMessageBox::critical(this, "Ошибка рендера / экспорта", QString::fromStdString(error));
                return;
            }
            status_->setText(QString("Готово: %1  ·  %2 frames  ·  PCM16 WAV")
                .arg(pathToQString(output))
                .arg(static_cast<qulonglong>(frames)));
            QMessageBox::information(this, "CRATE Sample Workbench",
                "Сэмпл-флип экспортирован. Исходный WAV не изменён.");
        }, Qt::QueuedConnection);
    });
}

void SampleWorkbenchDialog::setBusy(bool busy) {
    importButton_->setEnabled(!busy);
    analyzeButton_->setEnabled(!busy);
    chopButton_->setEnabled(!busy);
    renderButton_->setEnabled(!busy && !chopMap_.slices.empty());
    sourcePathEdit_->setEnabled(!busy);
    modeBox_->setEnabled(!busy);
    bpmSpin_->setEnabled(!busy);
    barsSpin_->setEnabled(!busy);
    gridBox_->setEnabled(!busy);
    maxSlicesSpin_->setEnabled(!busy);
    microMsSpin_->setEnabled(!busy);
    sensitivitySlider_->setEnabled(!busy);
    pitchSpin_->setEnabled(!busy);
    swingSpin_->setEnabled(!busy);
    attackSpin_->setEnabled(!busy);
    releaseSpin_->setEnabled(!busy);
    highPassSpin_->setEnabled(!busy);
    monoBelowSpin_->setEnabled(!busy);
    halfSpeedSpin_->setEnabled(!busy);
    headroomCheck_->setEnabled(!busy);
    headroomSpin_->setEnabled(!busy && headroomCheck_->isChecked());
    gateCheck_->setEnabled(!busy);
    gateDivisionBox_->setEnabled(!busy);
    gateOpenSpin_->setEnabled(!busy);
    tapeStopSpin_->setEnabled(!busy);
}

