#include "sound_completion_dialog.hpp"

#include <QByteArray>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <cmath>
#include <cstdint>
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
        reinterpret_cast<const char*>(utf8.data()),
        static_cast<qsizetype>(utf8.size()));
#endif
}

QString measurement(double value, int decimals = 2) {
    return std::isfinite(value) ? QString::number(value, 'f', decimals) : QStringLiteral("n/a");
}
}

SoundCompletionDialog::SoundCompletionDialog(QWidget* parent)
    : QDialog(parent) {
    setWindowTitle("Ventu — Sound Completion");
    resize(820, 650);
    setMinimumSize(700, 520);

    auto* root = new QVBoxLayout(this);
    auto* title = new QLabel("SOUND COMPLETION");
    title->setStyleSheet("font-size:22px;font-weight:850;letter-spacing:2px;");
    auto* subtitle = new QLabel(
        "Анализ сигнала → подбор DSP из локального каталога → безопасная offline-цепочка → экспорт");
    subtitle->setWordWrap(true);
    subtitle->setStyleSheet("color:#8ba7c7;font-size:11px;");
    root->addWidget(title);
    root->addWidget(subtitle);

    auto* profileRow = new QHBoxLayout();
    profileRow->addWidget(new QLabel("Целевая подача:"));
    target_ = new QComboBox(this);
    target_->addItem("Heavyweight Hip-Hop", static_cast<int>(ventu::SoundTarget::HeavyweightHipHop));
    target_->addItem("Balanced", static_cast<int>(ventu::SoundTarget::Balanced));
    target_->addItem("Warm", static_cast<int>(ventu::SoundTarget::Warm));
    target_->addItem("Wide", static_cast<int>(ventu::SoundTarget::Wide));
    profileRow->addWidget(target_, 1);
    auto* loadButton = new QPushButton("Открыть WAV…", this);
    profileRow->addWidget(loadButton);
    root->addLayout(profileRow);

    sourceLabel_ = new QLabel("Источник не выбран. Загрузи mono/stereo WAV 8–192 kHz.");
    sourceLabel_->setWordWrap(true);
    sourceLabel_->setStyleSheet("padding:8px;border:1px solid #38516e;border-radius:5px;");
    root->addWidget(sourceLabel_);

    report_ = new QPlainTextEdit(this);
    report_->setReadOnly(true);
    report_->setPlaceholderText(
        "Здесь появятся измерения, недостающие части сигнала и автоматически подобранные плагины.");
    report_->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    root->addWidget(report_, 1);

    status_ = new QLabel("Автоподбор не меняет исходный WAV. Экспорт создаёт отдельный файл.");
    status_->setWordWrap(true);
    root->addWidget(status_);

    auto* actions = new QHBoxLayout();
    analyzeButton_ = new QPushButton("АНАЛИЗ И ПОДБОР ЦЕПОЧКИ", this);
    applyButton_ = new QPushButton("ПРИМЕНИТЬ И ЭКСПОРТИРОВАТЬ…", this);
    applyButton_->setStyleSheet("font-weight:800;background:#174ea6;color:white;padding:10px;");
    actions->addWidget(analyzeButton_);
    actions->addWidget(applyButton_);
    root->addLayout(actions);

    connect(loadButton, &QPushButton::clicked, this, [this] { loadSource(); });
    connect(target_, &QComboBox::currentTextChanged, this, [this](const QString&) {
        plan_.reset();
        applyButton_->setEnabled(false);
        status_->setText("Профиль изменён. Выполни новый анализ, чтобы построить актуальный план.");
    });
    connect(analyzeButton_, &QPushButton::clicked, this, [this] { previewPlan(); });
    connect(applyButton_, &QPushButton::clicked, this, [this] { applyAndExport(); });
    analyzeButton_->setEnabled(false);
    applyButton_->setEnabled(false);
}

ventu::SoundCompletionProfile SoundCompletionDialog::selectedProfile() const {
    const auto value = target_->currentData().toInt();
    return ventu::makeSoundCompletionProfile(static_cast<ventu::SoundTarget>(value));
}

void SoundCompletionDialog::loadSource() {
    const QString selected = QFileDialog::getOpenFileName(
        this, "Выбрать исходный WAV", {}, "WAV audio (*.wav);;All files (*.*)");
    if (selected.isEmpty()) return;

    std::string error;
    auto loaded = ventu::loadWave(pathFromQString(selected), error);
    if (!error.empty() || loaded.samples.empty()) {
        QMessageBox::warning(this, "Не удалось открыть WAV",
            QString::fromStdString(error.empty() ? "WAV не содержит аудиоданных." : error));
        return;
    }

    sourcePath_ = pathFromQString(selected);
    sourceAudio_ = std::move(loaded);
    plan_.reset();
    const auto frames = sourceAudio_.frames();
    const double seconds = static_cast<double>(frames) / sourceAudio_.sampleRate;
    sourceLabel_->setText(QString("Источник: %1  ·  %2 Hz  ·  %3 ch  ·  %4 с  ·  %5 кадров")
        .arg(QFileInfo(selected).fileName())
        .arg(sourceAudio_.sampleRate)
        .arg(sourceAudio_.channels)
        .arg(seconds, 0, 'f', 2)
        .arg(static_cast<qulonglong>(frames)));
    report_->clear();
    status_->setText("WAV загружен. Следующий шаг — анализ и просмотр предложенных модулей.");
    analyzeButton_->setEnabled(true);
    applyButton_->setEnabled(false);
}

void SoundCompletionDialog::previewPlan() {
    if (sourceAudio_.samples.empty()) {
        status_->setText("Сначала выбери исходный WAV.");
        return;
    }

    const auto profile = selectedProfile();
    auto proposed = ventu::buildSoundCompletionPlan(sourceAudio_, profile);
    if (!proposed.valid) {
        plan_.reset();
        applyButton_->setEnabled(false);
        report_->setPlainText(QString("АНАЛИЗ НЕ ВЫПОЛНЕН\n%1")
            .arg(QString::fromStdString(proposed.error)));
        status_->setText("Проверь WAV и параметры профиля.");
        return;
    }

    QString text;
    text += QString("ЦЕЛЕВОЙ ПРОФИЛЬ: %1\n")
        .arg(QString::fromUtf8(ventu::soundTargetName(profile.target).data(),
                               static_cast<qsizetype>(ventu::soundTargetName(profile.target).size())));
    text += QString("Peak: %1 dBFS\nRMS: %2\nCrest: %3 dB\n")
        .arg(measurement(proposed.before.statistics.peak))
        .arg(measurement(proposed.before.statistics.rms, 4))
        .arg(measurement(proposed.before.statistics.crestDb));
    text += QString("Low/Mid: %1 dB  ·  High/Mid: %2 dB\n")
        .arg(measurement(proposed.before.bands.lowToMidDb))
        .arg(measurement(proposed.before.bands.highToMidDb));
    text += QString("Low-side/Mid ratio: %1  ·  Stereo side/mid: %2\n")
        .arg(measurement(proposed.before.bands.lowSideToMidRatio, 3))
        .arg(measurement(proposed.before.bands.stereoSideToMidRatio, 3));
    text += QString("True peak: %1 dBTP\n")
        .arg(measurement(proposed.before.truePeakDbtp));
    if (proposed.before.loudness.integratedLufs.has_value()) {
        text += QString("Integrated loudness: %1 LUFS\n")
            .arg(measurement(*proposed.before.loudness.integratedLufs));
    } else {
        text += "Integrated loudness: недоступна для этого фрагмента/гейтинга\n";
    }

    text += "\nАВТОМАТИЧЕСКАЯ ЦЕПОЧКА\n";
    if (proposed.plugins.empty() && !proposed.masteringRequired) {
        text += "Измеряемые отклонения не превысили пороги профиля. Сигнал останется без изменений.\n";
    }
    for (std::size_t index = 0u; index < proposed.plugins.size(); ++index) {
        const auto& step = proposed.plugins[index];
        const auto* descriptor = ventu::findQuantumAudioPlugin(step.pluginId);
        const QString name = descriptor
            ? QString::fromUtf8(descriptor->name.data(), static_cast<qsizetype>(descriptor->name.size()))
            : QString::fromStdString(step.pluginId);
        text += QString("%1. %2 [%3]\n   %4\n")
            .arg(static_cast<qulonglong>(index + 1u))
            .arg(name)
            .arg(QString::fromStdString(step.pluginId))
            .arg(QString::fromStdString(step.reason));
    }
    if (proposed.masteringRequired) {
        text += QString("%1. TRUE-PEAK MASTER\n   DC correction: %2  ·  ceiling: %3 dBTP  ·  gain: %4 dB\n")
            .arg(static_cast<qulonglong>(proposed.plugins.size() + 1u))
            .arg(proposed.masteringOptions.removeDc ? "yes" : "no")
            .arg(measurement(proposed.masteringOptions.ceilingDbtp))
            .arg(measurement(proposed.masteringOptions.inputGainDb));
    }

    if (!proposed.warnings.empty()) {
        text += "\nПРЕДУПРЕЖДЕНИЯ\n";
        for (const auto& warning : proposed.warnings)
            text += "• " + QString::fromStdString(warning) + "\n";
    }
    text += "\nПлан повторно проверяется перед запуском. При изменении исходного сигнала он будет отклонён.";
    report_->setPlainText(text);
    plan_ = std::move(proposed);
    applyButton_->setEnabled(true);
    status_->setText("План готов. Просмотри список обработчиков и нажми «Применить и экспортировать».");
}

void SoundCompletionDialog::applyAndExport() {
    if (!plan_.has_value() || !plan_->valid) {
        status_->setText("Сначала построй план обработки.");
        return;
    }

    QString suggested;
    if (!sourcePath_.empty()) {
        auto outputName = sourcePath_.stem();
        outputName += "_completed.wav";
        suggested = pathToQString(sourcePath_.parent_path() / outputName);
    }
    const QString output = QFileDialog::getSaveFileName(
        this, "Экспортировать обработанный WAV", suggested, "WAV audio (*.wav)");
    if (output.isEmpty()) return;

    auto candidate = sourceAudio_;
    const auto result = ventu::applySoundCompletion(*plan_, candidate);
    if (!result.success) {
        QMessageBox::warning(this, "Обработка остановлена", QString::fromStdString(result.message));
        status_->setText("Обработка не применена. Исходный WAV сохранён без изменений.");
        return;
    }

    // The shared WAV writer emits stereo PCM16. Duplicate a mono render into
    // dual-mono only in the export copy; the analysis and processed source stay mono.
    auto exportAudio = candidate;
    if (exportAudio.channels == 1) {
        std::vector<float> stereoSamples;
        stereoSamples.reserve(exportAudio.samples.size() * 2u);
        for (const float sample : exportAudio.samples) {
            stereoSamples.push_back(sample);
            stereoSamples.push_back(sample);
        }
        exportAudio.samples = std::move(stereoSamples);
        exportAudio.channels = 2;
    }

    std::string error;
    if (!ventu::writeWave(pathFromQString(output), exportAudio, error)) {
        QMessageBox::warning(this, "Ошибка экспорта", QString::fromStdString(error));
        status_->setText("Экспорт не выполнен. Исходный WAV сохранён без изменений.");
        return;
    }

    QString summary = result.changed
        ? "Обработка завершена. Создан новый WAV:"
        : "Измеряемые пробелы не найдены. Создана копия исходного WAV:";
    summary += "\n" + output + "\n\nПодключённые DSP:";
    if (result.appliedPluginIds.empty()) summary += "\n• нет";
    for (const auto& id : result.appliedPluginIds)
        summary += "\n• " + QString::fromStdString(id);
    if (result.masteringApplied) summary += "\n• true-peak-master";
    if (candidate.channels == 1)
        summary += "\n\nMono источник экспортирован как dual-mono stereo PCM16.";
    summary += QString("\n\nИтоговый true peak: %1 dBTP")
        .arg(measurement(result.after.truePeakDbtp));
    QMessageBox::information(this, "Sound Completion", summary);
    status_->setText("Экспорт завершён. Источник не перезаписывался.");
}

