#include "one_knob_dialog.hpp"

#include "audio_loudness.hpp"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDial>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace ventu {
namespace {
std::filesystem::path nativePath(const QString& path) {
    const QByteArray bytes = path.toUtf8();
    const auto* begin = reinterpret_cast<const char8_t*>(bytes.constData());
    return std::filesystem::path(std::u8string(begin, begin + bytes.size()));
}
QString lufsText(const LoudnessAnalysis& value) {
    return value.valid && value.integratedLufs
        ? QString("%1 LUFS").arg(*value.integratedLufs, 0, 'f', 1)
        : QStringLiteral("—");
}
}

class WaveformView final : public QWidget {
public:
    explicit WaveformView(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(110);
        setAccessibleName(QStringLiteral("Waveform preview"));
    }
    void setAudio(const AudioBuffer* audio, const QString& title) {
        audio_ = audio;
        title_ = title;
        update();
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#151113"));
        p.setPen(QColor("#57474A"));
        const QRect area = rect().adjusted(12, 24, -12, -12);
        p.drawLine(area.left(), area.center().y(), area.right(), area.center().y());
        p.setPen(QColor("#F2C14E"));
        p.drawText(12, 17, title_);
        if (!audio_ || audio_->samples.empty() || audio_->channels < 1) {
            p.setPen(QColor("#B8AAAD"));
            p.drawText(area, Qt::AlignCenter, QStringLiteral("Добавьте WAV-стемы"));
            return;
        }
        const auto channels = static_cast<std::size_t>(audio_->channels);
        const auto frames = audio_->frames();
        const int width = std::max(1, area.width());
        const auto stride = std::max<std::size_t>(1, (frames + static_cast<std::size_t>(width) - 1) /
                                                       static_cast<std::size_t>(width));
        const double middle = area.center().y();
        const double amplitude = area.height() * 0.44;
        for (int x = 0; x < width; ++x) {
            const auto first = static_cast<std::size_t>(x) * stride;
            if (first >= frames) break;
            double lo = 1.0, hi = -1.0;
            for (auto frame = first; frame < std::min(frames, first + stride); ++frame) {
                double sample = 0.0;
                for (std::size_t ch = 0; ch < channels; ++ch)
                    sample += audio_->samples[frame * channels + ch];
                sample /= static_cast<double>(channels);
                lo = std::min(lo, sample);
                hi = std::max(hi, sample);
            }
            const double px = static_cast<double>(area.left() + x);
            p.drawLine(QPointF(px, middle - hi * amplitude), QPointF(px, middle - lo * amplitude));
        }
    }
private:
    const AudioBuffer* audio_{};
    QString title_{QStringLiteral("MIX BUS")};
};

OneKnobDialog::OneKnobDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("VentuSample · ONE Post / Mix / Master"));
    resize(1060, 760);
    auto* root = new QVBoxLayout(this);
    auto* title = new QLabel(QStringLiteral("ONE  /  POST · MIX · MASTER"));
    title->setStyleSheet("font-size:22px;font-weight:700;letter-spacing:2px;color:#F2C14E;");
    root->addWidget(title);

    auto* actions = new QHBoxLayout;
    auto* add = new QPushButton(QStringLiteral("ADD WAV STEMS"));
    removeStemButton_ = new QPushButton(QStringLiteral("REMOVE SELECTED"));
    compareButton_ = new QPushButton(QStringLiteral("A / B"));
    compareButton_->setEnabled(false);
    actions->addWidget(add);
    actions->addWidget(removeStemButton_);
    actions->addWidget(compareButton_);
    actions->addStretch();
    root->addLayout(actions);

    stemTable_ = new QTableWidget(0, 6);
    stemTable_->setHorizontalHeaderLabels({QStringLiteral("STEM"), QStringLiteral("GAIN"),
        QStringLiteral("PAN"), QStringLiteral("START"), QStringLiteral("MUTE"), QStringLiteral("SOLO")});
    stemTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    stemTable_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    stemTable_->verticalHeader()->hide();
    stemTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int i = 1; i < 6; ++i)
        stemTable_->horizontalHeader()->setSectionResizeMode(i, QHeaderView::ResizeToContents);
    stemTable_->setMinimumHeight(150);
    root->addWidget(stemTable_);

    waveformView_ = new WaveformView;
    root->addWidget(waveformView_, 1);

    auto* controls = new QHBoxLayout;
    auto* knobColumn = new QVBoxLayout;
    knobColumn->addWidget(new QLabel(QStringLiteral("ONE INTENSITY")), 0, Qt::AlignHCenter);
    amountDial_ = new QDial;
    amountDial_->setRange(0, 100);
    amountDial_->setValue(55);
    amountDial_->setNotchesVisible(true);
    amountDial_->setFixedSize(150, 150);
    amountDial_->setAccessibleName(QStringLiteral("ONE intensity"));
    amountValue_ = new QLabel(QStringLiteral("55"));
    amountValue_->setAlignment(Qt::AlignHCenter);
    knobColumn->addWidget(amountDial_, 0, Qt::AlignHCenter);
    knobColumn->addWidget(amountValue_);
    controls->addLayout(knobColumn, 1);

    auto* settings = new QVBoxLayout;
    profileBox_ = new QComboBox;
    profileBox_->addItem("Mix Glue", static_cast<int>(OneKnobProfile::MixGlue));
    profileBox_->addItem("Drum Punch", static_cast<int>(OneKnobProfile::DrumPunch));
    profileBox_->addItem("Bass Control", static_cast<int>(OneKnobProfile::BassControl));
    profileBox_->addItem("Vocal Presence", static_cast<int>(OneKnobProfile::VocalPresence));
    profileBox_->addItem("Sample Polish", static_cast<int>(OneKnobProfile::SamplePolish));
    profileBox_->addItem("Master Finish", static_cast<int>(OneKnobProfile::MasterFinish));
    targetLufsSpin_ = new QDoubleSpinBox;
    targetLufsSpin_->setRange(-24.0, -8.0);
    targetLufsSpin_->setSingleStep(0.5);
    targetLufsSpin_->setValue(-14.0);
    targetLufsSpin_->setSuffix(" LUFS");
    ceilingSpin_ = new QDoubleSpinBox;
    ceilingSpin_->setRange(-6.0, -0.1);
    ceilingSpin_->setSingleStep(0.1);
    ceilingSpin_->setValue(-1.0);
    ceilingSpin_->setSuffix(" dBTP");
    settings->addWidget(new QLabel(QStringLiteral("PROFILE")));
    settings->addWidget(profileBox_);
    settings->addWidget(new QLabel(QStringLiteral("INTEGRATED LOUDNESS TARGET")));
    settings->addWidget(targetLufsSpin_);
    settings->addWidget(new QLabel(QStringLiteral("TRUE-PEAK CEILING")));
    settings->addWidget(ceilingSpin_);
    controls->addLayout(settings, 2);
    root->addLayout(controls);

    auto* metrics = new QHBoxLayout;
    inputLufsLabel_ = new QLabel(QStringLiteral("IN —"));
    outputLufsLabel_ = new QLabel(QStringLiteral("OUT —"));
    truePeakLabel_ = new QLabel(QStringLiteral("TP —"));
    gainReductionLabel_ = new QLabel(QStringLiteral("GR —"));
    for (auto* label : {inputLufsLabel_, outputLufsLabel_, truePeakLabel_, gainReductionLabel_}) {
        label->setStyleSheet("color:#F2C14E;font-weight:600;padding:8px;background:#211A1C;");
        metrics->addWidget(label);
    }
    root->addLayout(metrics);
    stemSummaryLabel_ = new QLabel(QStringLiteral("Offline WAV stem mixer · up to 64 stems"));
    statusLabel_ = new QLabel(QStringLiteral("0 = bypass · 100 = full selected profile"));
    root->addWidget(stemSummaryLabel_);
    root->addWidget(statusLabel_);

    auto* bottom = new QHBoxLayout;
    processButton_ = new QPushButton(QStringLiteral("PROCESS ONE"));
    exportButton_ = new QPushButton(QStringLiteral("EXPORT MASTER WAV"));
    exportButton_->setEnabled(false);
    bottom->addStretch();
    bottom->addWidget(processButton_);
    bottom->addWidget(exportButton_);
    root->addLayout(bottom);

    connect(add, &QPushButton::clicked, this, [this] { loadSource(); });
    connect(removeStemButton_, &QPushButton::clicked, this, [this] { removeSelectedStems(); });
    connect(compareButton_, &QPushButton::clicked, this, [this] { toggleWaveform(); });
    connect(processButton_, &QPushButton::clicked, this, [this] { processSource(); });
    connect(exportButton_, &QPushButton::clicked, this, [this] { exportProcessed(); });
    connect(amountDial_, &QDial::valueChanged, this, [this](int v) {
        amountValue_->setText(QString::number(v));
        invalidateProcessed();
    });
    connect(profileBox_, &QComboBox::currentIndexChanged, this, [this](int) { invalidateProcessed(); });
    connect(targetLufsSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double) { invalidateProcessed(); });
    connect(ceilingSpin_, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double) { invalidateProcessed(); });
}

void OneKnobDialog::loadSource() {
    const QStringList paths = QFileDialog::getOpenFileNames(this, QStringLiteral("Add WAV stems"), {},
                                                             QStringLiteral("WAV audio (*.wav *.wave)"));
    if (paths.isEmpty()) return;
    int added = 0;
    for (const auto& path : paths) {
        std::string error;
        AudioBuffer audio = loadWave(nativePath(path), error);
        if (audio.samples.empty()) {
            QMessageBox::warning(this, QStringLiteral("ONE"), QString::fromStdString(error));
            continue;
        }
        OneKnobStem stem;
        stem.name = QFileInfo(path).fileName().toUtf8().toStdString();
        stem.audio = std::move(audio);
        stems_.push_back(std::move(stem));
        ++added;
        if (stems_.size() >= 64) break;
    }
    if (added) {
        invalidateProcessed();
        sourcePath_ = paths.front();
        rebuildStemTable();
        if (syncStemControls()) setStatus(QStringLiteral("Loaded %1 WAV stems").arg(added));
    }
}

void OneKnobDialog::removeSelectedStems() {
    std::vector<int> rows;
    for (const auto& index : stemTable_->selectionModel()->selectedRows()) rows.push_back(index.row());
    if (rows.empty()) return;
    invalidateProcessed();
    std::sort(rows.rbegin(), rows.rend());
    for (int row : rows) if (row >= 0 && static_cast<std::size_t>(row) < stems_.size())
        stems_.erase(stems_.begin() + row);
    rebuildStemTable();
    hasSource_ = !stems_.empty();
    if (hasSource_) syncStemControls();
    else {
        source_ = {};
        hasProcessed_ = false;
        exportButton_->setEnabled(false);
        compareButton_->setEnabled(false);
        waveformView_->setAudio(nullptr, QStringLiteral("MIX BUS"));
        refreshMetrics();
    }
}

void OneKnobDialog::rebuildStemTable() {
    stemTable_->setRowCount(static_cast<int>(stems_.size()));
    for (std::size_t i = 0; i < stems_.size(); ++i) {
        const int row = static_cast<int>(i);
        const auto& stem = stems_[i];
        stemTable_->setItem(row, 0, new QTableWidgetItem(QString::fromUtf8(stem.name.c_str())));
        auto* gain = new QDoubleSpinBox(stemTable_);
        gain->setRange(-60, 12); gain->setDecimals(1); gain->setSuffix(" dB"); gain->setValue(stem.gainDb);
        auto* pan = new QDoubleSpinBox(stemTable_);
        pan->setRange(-1, 1); pan->setDecimals(2); pan->setSingleStep(0.05); pan->setValue(stem.pan);
        auto* start = new QDoubleSpinBox(stemTable_);
        start->setRange(0, 600000); start->setDecimals(1); start->setSuffix(" ms");
        start->setValue(stem.audio.sampleRate > 0
            ? 1000.0 * static_cast<double>(stem.startFrame) / stem.audio.sampleRate : 0.0);
        auto* mute = new QCheckBox(stemTable_); mute->setChecked(stem.mute);
        auto* solo = new QCheckBox(stemTable_); solo->setChecked(stem.solo);
        stemTable_->setCellWidget(row, 1, gain);
        stemTable_->setCellWidget(row, 2, pan);
        stemTable_->setCellWidget(row, 3, start);
        stemTable_->setCellWidget(row, 4, mute);
        stemTable_->setCellWidget(row, 5, solo);
        const auto changed = [this](double) { invalidateProcessed(); };
        connect(gain, qOverload<double>(&QDoubleSpinBox::valueChanged), this, changed);
        connect(pan, qOverload<double>(&QDoubleSpinBox::valueChanged), this, changed);
        connect(start, qOverload<double>(&QDoubleSpinBox::valueChanged), this, changed);
        connect(mute, &QCheckBox::toggled, this, [this](bool) { invalidateProcessed(); });
        connect(solo, &QCheckBox::toggled, this, [this](bool) { invalidateProcessed(); });
    }
    removeStemButton_->setEnabled(!stems_.empty());
}

bool OneKnobDialog::syncStemControls() {
    for (int row = 0; row < stemTable_->rowCount(); ++row) {
        auto& stem = stems_[static_cast<std::size_t>(row)];
        auto* gain = qobject_cast<QDoubleSpinBox*>(stemTable_->cellWidget(row, 1));
        auto* pan = qobject_cast<QDoubleSpinBox*>(stemTable_->cellWidget(row, 2));
        auto* start = qobject_cast<QDoubleSpinBox*>(stemTable_->cellWidget(row, 3));
        auto* mute = qobject_cast<QCheckBox*>(stemTable_->cellWidget(row, 4));
        auto* solo = qobject_cast<QCheckBox*>(stemTable_->cellWidget(row, 5));
        if (!gain || !pan || !start || !mute || !solo) return false;
        stem.gainDb = gain->value();
        stem.pan = pan->value();
        stem.startFrame = static_cast<std::size_t>(std::llround(start->value() * 0.001 * stem.audio.sampleRate));
        stem.mute = mute->isChecked();
        stem.solo = solo->isChecked();
    }
    OneKnobMixReport mix;
    AudioBuffer candidate;
    mix = mixOneKnobStems(stems_, candidate);
    if (!mix.valid) {
        setStatus(QStringLiteral("Stem mix validation failed — check sample rates and track controls"), true);
        return false;
    }
    source_ = std::move(candidate);
    hasSource_ = true;
    stemSummaryLabel_->setText(QStringLiteral("%1 stems · %2 active · %3 muted")
        .arg(static_cast<qulonglong>(stems_.size()))
        .arg(static_cast<qulonglong>(mix.activeStemCount))
        .arg(static_cast<qulonglong>(mix.mutedStemCount)));
    waveformView_->setAudio(&source_, QStringLiteral("A · MIX BUS"));
    refreshMetrics();
    return true;
}

void OneKnobDialog::processSource() {
    if (stems_.empty() || !syncStemControls()) return;
    OneKnobOptions options;
    options.amount = amountDial_->value();
    options.profile = static_cast<OneKnobProfile>(profileBox_->currentData().toInt());
    options.targetLufs = targetLufsSpin_->value();
    options.truePeakCeilingDbtp = ceilingSpin_->value();
    OneKnobMixReport mix;
    lastReport_ = processOneKnobMix(stems_, processed_, options, &mix);
    if (!lastReport_.valid) {
        hasProcessed_ = false;
        exportButton_->setEnabled(false);
        setStatus(QString::fromStdString(lastReport_.message), true);
        QMessageBox::warning(this, QStringLiteral("ONE"), QString::fromStdString(lastReport_.message));
        return;
    }
    hasProcessed_ = true;
    showOriginal_ = false;
    compareButton_->setEnabled(true);
    compareButton_->setText(QStringLiteral("A / B · SHOW MIX"));
    waveformView_->setAudio(&processed_, QStringLiteral("B · ONE MASTER"));
    exportButton_->setEnabled(true);
    setStatus(QStringLiteral("%1 · %2 active stems · ONE %3%")
        .arg(QString::fromStdString(lastReport_.profileName))
        .arg(static_cast<qulonglong>(lastReport_.activeStemCount))
        .arg(options.amount));
    refreshMetrics();
}

void OneKnobDialog::exportProcessed() {
    if (!hasProcessed_) return;
    const QString name = QFileInfo(sourcePath_).completeBaseName() + QStringLiteral("_ONE_MASTER.wav");
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Export master"), name,
                                                       QStringLiteral("WAV audio (*.wav)"));
    if (path.isEmpty()) return;
    std::string error;
    if (!writeWave(nativePath(path), processed_, error)) {
        QMessageBox::warning(this, QStringLiteral("ONE"), QString::fromStdString(error));
        return;
    }
    setStatus(QStringLiteral("Exported %1").arg(QFileInfo(path).fileName()));
}

void OneKnobDialog::toggleWaveform() {
    if (!hasSource_ || !hasProcessed_) return;
    showOriginal_ = !showOriginal_;
    waveformView_->setAudio(showOriginal_ ? &source_ : &processed_,
                            showOriginal_ ? QStringLiteral("A · MIX BUS") : QStringLiteral("B · ONE MASTER"));
    compareButton_->setText(showOriginal_ ? QStringLiteral("A / B · SHOW MASTER")
                                          : QStringLiteral("A / B · SHOW MIX"));
}

void OneKnobDialog::refreshMetrics() {
    if (!hasSource_) {
        inputLufsLabel_->setText(QStringLiteral("IN —"));
        outputLufsLabel_->setText(QStringLiteral("OUT —"));
        truePeakLabel_->setText(QStringLiteral("TP —"));
        gainReductionLabel_->setText(QStringLiteral("GR —"));
        return;
    }
    inputLufsLabel_->setText(QStringLiteral("IN %1").arg(lufsText(analyzeIntegratedLoudness(source_))));
    if (!hasProcessed_) {
        outputLufsLabel_->setText(QStringLiteral("OUT —"));
        truePeakLabel_->setText(QStringLiteral("TP —"));
        gainReductionLabel_->setText(QStringLiteral("GR —"));
        return;
    }
    outputLufsLabel_->setText(QStringLiteral("OUT %1").arg(
        lastReport_.outputLufsAvailable ? QString::number(lastReport_.outputLufs, 'f', 1) + " LUFS" : "—"));
    truePeakLabel_->setText(QStringLiteral("TP %1 dBTP").arg(lastReport_.outputTruePeakDbtp, 0, 'f', 2));
    gainReductionLabel_->setText(QStringLiteral("GR %1 dB").arg(
        lastReport_.compressorGainReductionDb + lastReport_.limiterGainReductionDb, 0, 'f', 1));
}

void OneKnobDialog::invalidateProcessed() {
    if (!hasProcessed_) return;
    hasProcessed_ = false;
    exportButton_->setEnabled(false);
    compareButton_->setEnabled(false);
    refreshMetrics();
    setStatus(QStringLiteral("Settings changed — render ONE again."));
}

void OneKnobDialog::setStatus(const QString& text, bool warning) {
    statusLabel_->setText(text);
    statusLabel_->setStyleSheet(warning ? "color:#E8A06A;" : "color:#D8CCCE;");
}
} // namespace ventu