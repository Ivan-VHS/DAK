#include "daw_studio_widget.hpp"
#include "daw_render.hpp"
#include "generator.hpp"
#include "utka_master_suite.hpp"
#ifdef VENTU_BUILD_VST3_HOST
#include "vst3/vst3_host.hpp"
#endif
#include <QAudioDevice>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMediaDevices>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QSignalBlocker>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <memory>
#include <utility>

namespace ventu::daw {
namespace {
constexpr std::size_t kBlockFrames = 1024u;
std::filesystem::path pathFromQString(const QString& value) {
    const QByteArray utf8 = value.toUtf8();
    const auto* first = reinterpret_cast<const char8_t*>(utf8.constData());
    return std::filesystem::path(std::u8string(first, first + utf8.size()));
}
QString kindName(TrackKind kind) {
    if (kind == TrackKind::Audio) return QStringLiteral("AUDIO");
    if (kind == TrackKind::Bus) return QStringLiteral("BUS");
    return QStringLiteral("MIDI");
}
} // namespace

DawStudioWidget::DawStudioWidget(QWidget* parent)
    : QWidget(parent), audioDevice_(engine_), mediaDevices_(new QMediaDevices(this)) {
    project_.name = "Ventu Session";
    project_.sampleRate = 48000u;
    project_.tempo = 93.0;
    project_.numerator = 4u;
    project_.denominator = 4u;
    buildUi();
    refreshAudioDevices();
    connect(mediaDevices_, &QMediaDevices::audioOutputsChanged, this, [this] { refreshAudioDevices(); });
    connect(mediaDevices_, &QMediaDevices::audioInputsChanged, this, [this] { refreshAudioDevices(); });
    transportTimer_ = new QTimer(this);
    transportTimer_->setInterval(80);
    connect(transportTimer_, &QTimer::timeout, this, [this] {
        updateTransportDisplay();
        if (!recording_ && engine_.isPlaying() && engine_.positionFrames() >= projectLengthFrames())
            stopTransport();
    });
    createTrack();
    rebuildEngine();
}
DawStudioWidget::~DawStudioWidget() {
    transportTimer_->stop();
    audioDevice_.stopAll();
    engine_.stop();
    engine_.release();
}

void DawStudioWidget::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(9);
    auto* title = new QLabel(QStringLiteral("VENTU STUDIO  /  MULTITRACK DAW"));
    title->setObjectName(QStringLiteral("brandSubtitle"));
    root->addWidget(title);

    auto* devices = new QHBoxLayout();
    outputDeviceBox_ = new QComboBox(this);
    inputDeviceBox_ = new QComboBox(this);
    outputDeviceBox_->setMinimumWidth(220);
    inputDeviceBox_->setMinimumWidth(220);
    devices->addWidget(new QLabel(QStringLiteral("OUTPUT")));
    devices->addWidget(outputDeviceBox_, 1);
    devices->addWidget(new QLabel(QStringLiteral("INPUT")));
    devices->addWidget(inputDeviceBox_, 1);
    auto* refresh = new QPushButton(QStringLiteral("Refresh"));
    devices->addWidget(refresh);
    root->addLayout(devices);
    connect(refresh, &QPushButton::clicked, this, [this] { refreshAudioDevices(); });

    auto* controls = new QHBoxLayout();
    auto* addTrack = new QPushButton(QStringLiteral("+ Audio track"));
    auto* addBus = new QPushButton(QStringLiteral("+ Bus"));
    auto* import = new QPushButton(QStringLiteral("Import WAV"));
    playButton_ = new QPushButton(QStringLiteral("PLAY"));
    auto* stop = new QPushButton(QStringLiteral("STOP"));
    recordButton_ = new QPushButton(QStringLiteral("● RECORD"));
    auto* print = new QPushButton(QStringLiteral("MASTER / PRINT"));
    auto* vstInsert = new QPushButton(QStringLiteral("VST3 INSERT"));
    auto* vstParams = new QPushButton(QStringLiteral("VST3 PARAMETERS"));
    playButton_->setObjectName(QStringLiteral("primaryButton"));
    recordButton_->setObjectName(QStringLiteral("dangerButton"));
    controls->addWidget(addTrack);
    controls->addWidget(addBus);
    controls->addWidget(import);
    controls->addStretch();
    controls->addWidget(playButton_);
    controls->addWidget(stop);
    controls->addWidget(recordButton_);
    controls->addWidget(print);
    controls->addWidget(vstInsert);
    controls->addWidget(vstParams);
    root->addLayout(controls);
    connect(addTrack, &QPushButton::clicked, this, [this] { createTrack(); });
    connect(addBus, &QPushButton::clicked, this, [this] { createBus(); });
    connect(import, &QPushButton::clicked, this, [this] { importAudio(); });
    connect(playButton_, &QPushButton::clicked, this, [this] { startPlayback(); });
    connect(stop, &QPushButton::clicked, this, [this] { stopTransport(); });
    connect(recordButton_, &QPushButton::clicked, this, [this] { toggleRecording(); });
    connect(print, &QPushButton::clicked, this, [this] { exportMaster(); });
    connect(vstInsert, &QPushButton::clicked, this, [this] { insertVst3(); });
    connect(vstParams, &QPushButton::clicked, this, [this] { editVst3Parameters(); });

    auto* utkaRack = new QHBoxLayout();
    utkaGenreBox_ = new QComboBox(this);
    for (const auto genre : utka::genres())
        utkaGenreBox_->addItem(QString::fromUtf8(genre.data(), static_cast<qsizetype>(genre.size())));
    utkaGenreBox_->setCurrentIndex(4);
    utkaGenreBox_->setMinimumWidth(190);
    utkaGenreBox_->setToolTip(QStringLiteral("Genre starting point applied to newly inserted UTKA effects."));
    utkaTargetBox_ = new QComboBox(this);
    utkaTargetBox_->addItems({QStringLiteral("Selected track"), QStringLiteral("Master bus")});
    utkaTargetBox_->setToolTip(QStringLiteral("Choose the channel or master insert rack."));
    utkaInsertButton_ = new QPushButton(QStringLiteral("ADD UTKA FX"), this);
    utkaParametersButton_ = new QPushButton(QStringLiteral("UTKA PARAMETERS"), this);
    utkaApplyGenreButton_ = new QPushButton(QStringLiteral("APPLY GENRE"), this);
    utkaRack->addWidget(new QLabel(QStringLiteral("UTKA MASTER SUITE 5")));
    utkaRack->addWidget(new QLabel(QStringLiteral("GENRE")));
    utkaRack->addWidget(utkaGenreBox_, 1);
    utkaRack->addWidget(new QLabel(QStringLiteral("TARGET")));
    utkaRack->addWidget(utkaTargetBox_);
    utkaRack->addWidget(utkaInsertButton_);
    utkaRack->addWidget(utkaParametersButton_);
    utkaRack->addWidget(utkaApplyGenreButton_);
    root->addLayout(utkaRack);
    connect(utkaInsertButton_, &QPushButton::clicked, this, [this] { insertUtkaEffect(); });
    connect(utkaParametersButton_, &QPushButton::clicked, this, [this] { editUtkaParameters(); });
    connect(utkaApplyGenreButton_, &QPushButton::clicked, this, [this] { applyUtkaGenrePreset(); });

    arrangement_ = new QTreeWidget(this);
    arrangement_->setColumnCount(5);
    arrangement_->setHeaderLabels({QStringLiteral("TRACK / CLIP / TAKE"),
        QStringLiteral("POSITION"), QStringLiteral("LENGTH"),
        QStringLiteral("SOURCE"), QStringLiteral("STATUS")});
    arrangement_->setAlternatingRowColors(true);
    arrangement_->setMinimumHeight(260);
    root->addWidget(arrangement_, 1);
    connect(arrangement_, &QTreeWidget::currentItemChanged, this,
        [this](QTreeWidgetItem*, QTreeWidgetItem*) { updateSelection(); });

    auto* compTools = new QHBoxLayout();
    compTools->addWidget(new QLabel(QStringLiteral("TAKE COMP · CLIP-RELATIVE [IN, OUT)")));
    compInBox_ = new QSpinBox(this);
    compInBox_->setRange(0, static_cast<int>(kMaxAudioFrames));
    compInBox_->setPrefix(QStringLiteral("IN "));
    compOutBox_ = new QSpinBox(this);
    compOutBox_->setRange(0, static_cast<int>(kMaxAudioFrames));
    compOutBox_->setPrefix(QStringLiteral("OUT "));
    compApplyButton_ = new QPushButton(QStringLiteral("COMP RANGE"), this);
    compClearButton_ = new QPushButton(QStringLiteral("CLEAR COMP"), this);
    compStatusLabel_ = new QLabel(QStringLiteral("Select a clip and a take to create a comp region."), this);
    compTools->addWidget(compInBox_);
    compTools->addWidget(compOutBox_);
    compTools->addWidget(compApplyButton_);
    compTools->addWidget(compClearButton_);
    compTools->addWidget(compStatusLabel_, 1);
    root->addLayout(compTools);
    connect(compApplyButton_, &QPushButton::clicked, this, [this] { applyCompRegion(); });
    connect(compClearButton_, &QPushButton::clicked, this, [this] { clearComping(); });

    auto* mixer = new QHBoxLayout();
    auto* gainBox = new QVBoxLayout();
    gainBox->addWidget(new QLabel(QStringLiteral("TRACK GAIN")));
    trackGainSlider_ = new QSlider(Qt::Horizontal);
    trackGainSlider_->setRange(-9600, 2400);
    trackGainSlider_->setTracking(false);
    gainBox->addWidget(trackGainSlider_);
    mixer->addLayout(gainBox, 2);

    auto* panBox = new QVBoxLayout();
    panBox->addWidget(new QLabel(QStringLiteral("PAN")));
    trackPanSlider_ = new QSlider(Qt::Horizontal);
    trackPanSlider_->setRange(-100, 100);
    trackPanSlider_->setTracking(false);
    panBox->addWidget(trackPanSlider_);
    mixer->addLayout(panBox, 2);

    auto* stateBox = new QVBoxLayout();
    muteCheck_ = new QCheckBox(QStringLiteral("MUTE"));
    soloCheck_ = new QCheckBox(QStringLiteral("SOLO"));
    armCheck_ = new QCheckBox(QStringLiteral("REC ARM"));
    stateBox->addWidget(muteCheck_);
    stateBox->addWidget(soloCheck_);
    stateBox->addWidget(armCheck_);
    mixer->addLayout(stateBox);

    auto* routeBox = new QVBoxLayout();
    routeBox->addWidget(new QLabel(QStringLiteral("OUTPUT BUS")));
    outputBusBox_ = new QComboBox(this);
    routeBox->addWidget(outputBusBox_);
    mixer->addLayout(routeBox, 1);

    auto* masterBox = new QVBoxLayout();
    masterBox->addWidget(new QLabel(QStringLiteral("MASTER GAIN")));
    masterGainSlider_ = new QSlider(Qt::Horizontal);
    masterGainSlider_->setRange(-600, 120);
    masterGainSlider_->setValue(0);
    masterBox->addWidget(masterGainSlider_);
    mixer->addLayout(masterBox, 2);
    root->addLayout(mixer);

    auto* status = new QHBoxLayout();
    transportLabel_ = new QLabel(QStringLiteral("STOPPED  ·  00:00.000"));
    meterLabel_ = new QLabel(QStringLiteral("MASTER  ·  PEAK −∞ dBFS  ·  RMS −∞ dBFS"));
    status->addWidget(transportLabel_, 1);
    status->addWidget(meterLabel_, 2);
    root->addLayout(status);

    connect(trackGainSlider_, &QSlider::sliderReleased, this, [this] { applyTrackControls(); });
    connect(trackPanSlider_, &QSlider::sliderReleased, this, [this] { applyTrackControls(); });
    connect(muteCheck_, &QCheckBox::toggled, this, [this](bool) { applyTrackControls(); });
    connect(soloCheck_, &QCheckBox::toggled, this, [this](bool) { applyTrackControls(); });
    connect(armCheck_, &QCheckBox::toggled, this, [this](bool) { applyTrackControls(); });
    connect(outputBusBox_, &QComboBox::currentIndexChanged, this, [this](int) { applyTrackControls(); });
    connect(masterGainSlider_, &QSlider::valueChanged, this, [this](int value) {
        (void)engine_.setMasterGainDb(static_cast<float>(value) / 10.0f);
    });
}

void DawStudioWidget::refreshAudioDevices() {
    const auto oldOutput = outputDeviceBox_->currentData().toByteArray();
    const auto oldInput = inputDeviceBox_->currentData().toByteArray();
    outputDeviceBox_->clear();
    inputDeviceBox_->clear();
    for (const auto& device : QMediaDevices::audioOutputs())
        outputDeviceBox_->addItem(device.description(), device.id());
    for (const auto& device : QMediaDevices::audioInputs())
        inputDeviceBox_->addItem(device.description(), device.id());
    int outIndex = outputDeviceBox_->findData(oldOutput);
    if (outIndex < 0) outIndex = outputDeviceBox_->findData(QMediaDevices::defaultAudioOutput().id());
    if (outIndex >= 0) outputDeviceBox_->setCurrentIndex(outIndex);
    int inIndex = inputDeviceBox_->findData(oldInput);
    if (inIndex < 0) inIndex = inputDeviceBox_->findData(QMediaDevices::defaultAudioInput().id());
    if (inIndex >= 0) inputDeviceBox_->setCurrentIndex(inIndex);
    playButton_->setEnabled(outputDeviceBox_->count() > 0);
    recordButton_->setEnabled(inputDeviceBox_->count() > 0);
}

QAudioDevice DawStudioWidget::selectedOutputDevice() const {
    const auto id = outputDeviceBox_->currentData().toByteArray();
    for (const auto& device : QMediaDevices::audioOutputs()) if (device.id() == id) return device;
    return {};
}
QAudioDevice DawStudioWidget::selectedInputDevice() const {
    const auto id = inputDeviceBox_->currentData().toByteArray();
    for (const auto& device : QMediaDevices::audioInputs()) if (device.id() == id) return device;
    return {};
}
std::string DawStudioWidget::nextId(const char* prefix) {
    return std::string(prefix) + "-" + std::to_string(nextObjectId_++);
}
void DawStudioWidget::createTrack() {
    Track track;
    track.id = nextTrackId_++;
    track.name = "Audio " + std::to_string(track.id);
    if (!addTrack(project_, std::move(track))) return;
    selectedTrackId_ = project_.tracks.back().id;
    selectedClipId_.clear();
    rebuildEngine();
    refreshArrangement();
}
void DawStudioWidget::createBus() {
    Track track;
    track.id = nextTrackId_++;
    track.name = "Bus " + std::to_string(track.id);
    track.kind = TrackKind::Bus;
    if (!addTrack(project_, std::move(track))) return;
    selectedTrackId_ = project_.tracks.back().id;
    selectedClipId_.clear();
    rebuildEngine();
    refreshArrangement();
}
Track* DawStudioWidget::selectedTrack() noexcept {
    for (auto& track : project_.tracks) if (track.id == selectedTrackId_) return &track;
    return nullptr;
}
void DawStudioWidget::importAudio() {
    const auto file = QFileDialog::getOpenFileName(this, QStringLiteral("Import PCM16 WAV"),
        QString(), QStringLiteral("Wave audio (*.wav *.wave)"));
    if (file.isEmpty()) return;
    std::string error;
    auto audio = ventu::loadWave(pathFromQString(file), error);
    if (!error.empty() || audio.samples.empty()) {
        QMessageBox::warning(this, QStringLiteral("WAV import failed"),
            QString::fromStdString(error.empty() ? "No audio frames were found." : error));
        return;
    }
    const auto rate = static_cast<unsigned>(audio.sampleRate);
    const bool hasClips = std::any_of(project_.tracks.begin(), project_.tracks.end(),
        [](const Track& track) { return !track.clips.empty(); });
    if (hasClips && rate != project_.sampleRate) {
        QMessageBox::information(this, QStringLiteral("Sample-rate mismatch"),
            QStringLiteral("Session: %1 Hz; source: %2 Hz. DAW v1 currently requires matching "
                           "sample rates; high-quality offline conversion is not yet implemented.")
                .arg(project_.sampleRate).arg(rate));
        return;
    }
    if (!hasClips) project_.sampleRate = rate;
    auto* track = selectedTrack();
    if (!track || track->kind != TrackKind::Audio) {
        createTrack();
        track = selectedTrack();
    }
    if (!track) return;

    auto asset = std::make_shared<AudioAsset>();
    asset->id = file.toStdString();
    asset->sampleRate = rate;
    asset->channels = static_cast<unsigned>(audio.channels);
    asset->samples = std::move(audio.samples);
    const auto frames = asset->frameCount();
    if (frames == 0u || frames > kMaxAudioFrames) {
        QMessageBox::warning(this, QStringLiteral("WAV import failed"),
            QStringLiteral("The source exceeds the clip frame limit."));
        return;
    }
    Take take;
    take.id = nextId("take");
    take.name = QFileInfo(file).fileName().toStdString();
    take.source = std::move(asset);
    take.lengthFrames = frames;
    bool addedTake = false;
    if (!selectedClipId_.empty()) {
        std::string takeError;
        addedTake = addTake(project_, track->id, selectedClipId_, take, true, &takeError);
    }
    if (!addedTake) {
        Clip clip;
        clip.id = nextId("clip");
        clip.positionFrames = cursorFrame_;
        clip.lengthFrames = frames;
        clip.takes.push_back(std::move(take));
        track->clips.push_back(std::move(clip));
        selectedClipId_ = track->clips.back().id;
    }
    rebuildEngine();
    refreshArrangement();
}

void DawStudioWidget::refreshArrangement() {
    rebuilding_ = true;
    arrangement_->clear();
    QTreeWidgetItem* select = nullptr;
    for (const auto& track : project_.tracks) {
        auto* trackItem = new QTreeWidgetItem(arrangement_);
        trackItem->setText(0, QStringLiteral("%1  ·  %2")
            .arg(QString::fromStdString(track.name), kindName(track.kind)));
        trackItem->setText(4, track.muted ? QStringLiteral("MUTED")
            : QStringLiteral("READY · %1 FX").arg(track.inserts.size()));
        trackItem->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(track.id));
        trackItem->setData(0, Qt::UserRole + 1, QStringLiteral("track"));
        if (track.id == selectedTrackId_ && selectedClipId_.empty()) select = trackItem;
        for (const auto& clip : track.clips) {
            auto* clipItem = new QTreeWidgetItem(trackItem);
            clipItem->setText(0, QString::fromStdString(clip.id));
            clipItem->setText(1, frameTime(clip.positionFrames));
            clipItem->setText(2, frameTime(clip.lengthFrames));
            clipItem->setText(3, QStringLiteral("%1 take(s)").arg(clip.takes.size()));
            clipItem->setText(4, QStringLiteral("ACTIVE %1 · COMP %2")
                .arg(clip.activeTake + 1u).arg(clip.compRegions.size()));
            clipItem->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(track.id));
            clipItem->setData(0, Qt::UserRole + 1, QStringLiteral("clip"));
            clipItem->setData(0, Qt::UserRole + 2, QString::fromStdString(clip.id));
            if (track.id == selectedTrackId_ && clip.id == selectedClipId_) {
                select = clipItem;
                selectedTakeIndex_ = clip.activeTake;
            }
            for (std::size_t i = 0; i < clip.takes.size(); ++i) {
                const auto& take = clip.takes[i];
                auto* takeItem = new QTreeWidgetItem(clipItem);
                takeItem->setText(0, QStringLiteral("%1%2")
                    .arg(i == clip.activeTake ? QStringLiteral("● ") : QString())
                    .arg(QString::fromStdString(take.name)));
                takeItem->setText(2, frameTime(take.lengthFrames));
                takeItem->setText(3, QString::fromStdString(take.id));
                const auto compCount = static_cast<std::size_t>(std::count_if(
                    clip.compRegions.begin(), clip.compRegions.end(),
                    [i](const CompRegion& region) { return region.takeIndex == i; }));
                takeItem->setText(4, i == clip.activeTake
                    ? QStringLiteral("ACTIVE · COMP %1").arg(compCount)
                    : QStringLiteral("ALTERNATE · COMP %1").arg(compCount));
                takeItem->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(track.id));
                takeItem->setData(0, Qt::UserRole + 1, QStringLiteral("take"));
                takeItem->setData(0, Qt::UserRole + 2, QString::fromStdString(clip.id));
                takeItem->setData(0, Qt::UserRole + 3, static_cast<int>(i));
            }
        }
        trackItem->setExpanded(true);
    }
    if (select) arrangement_->setCurrentItem(select);
    rebuilding_ = false;
    refreshMixer();
}
void DawStudioWidget::refreshMixer() {
    auto* track = selectedTrack();
    const bool enabled = track && !engine_.isPlaying() && !recording_;
    const bool audioTrack = track && track->kind == TrackKind::Audio;
    trackGainSlider_->setEnabled(enabled);
    trackPanSlider_->setEnabled(enabled && audioTrack);
    muteCheck_->setEnabled(enabled);
    soloCheck_->setEnabled(enabled);
    armCheck_->setEnabled(enabled && audioTrack);
    outputBusBox_->setEnabled(enabled && audioTrack);

    Clip* selectedClip = nullptr;
    if (audioTrack && !selectedClipId_.empty()) {
        const auto found = std::find_if(track->clips.begin(), track->clips.end(),
            [this](const Clip& clip) { return clip.id == selectedClipId_; });
        if (found != track->clips.end()) selectedClip = &*found;
    }
    const bool canComp = enabled && selectedClip && !selectedClip->takes.empty();
    compInBox_->setEnabled(canComp);
    compOutBox_->setEnabled(canComp);
    compApplyButton_->setEnabled(canComp);
    compClearButton_->setEnabled(canComp && !selectedClip->compRegions.empty());

    if (!selectedClip) {
        compStatusLabel_->setText(QStringLiteral("Select an audio clip and a take row."));
        if (!track) {
            trackGainSlider_->setValue(0);
            trackPanSlider_->setValue(0);
            muteCheck_->setChecked(false);
            soloCheck_->setChecked(false);
            armCheck_->setChecked(false);
            outputBusBox_->clear();
        }
    } else {
        const QSignalBlocker inBlocker(compInBox_), outBlocker(compOutBox_);
        compInBox_->setRange(0, static_cast<int>(selectedClip->lengthFrames));
        compOutBox_->setRange(0, static_cast<int>(selectedClip->lengthFrames));
        compInBox_->setValue(std::min(compInBox_->value(),
            static_cast<int>(selectedClip->lengthFrames)));
        if (compOutBox_->value() <= 0 ||
            compOutBox_->value() > static_cast<int>(selectedClip->lengthFrames))
            compOutBox_->setValue(static_cast<int>(selectedClip->lengthFrames));
        const auto takeIndex = std::min(selectedTakeIndex_, selectedClip->takes.size() - 1u);
        compStatusLabel_->setText(QStringLiteral("Take %1 · %2 comp region(s) · %3 frames")
            .arg(takeIndex + 1u).arg(selectedClip->compRegions.size())
            .arg(selectedClip->lengthFrames));
    }

    if (!track) return;
    const QSignalBlocker a(trackGainSlider_), b(trackPanSlider_), c(muteCheck_), d(soloCheck_), e(armCheck_), f(outputBusBox_);
    trackGainSlider_->setValue(static_cast<int>(std::lrint(track->gainDb * 100.0f)));
    trackPanSlider_->setValue(static_cast<int>(std::lrint(track->pan * 100.0f)));
    muteCheck_->setChecked(track->muted);
    soloCheck_->setChecked(track->solo);
    armCheck_->setChecked(track->armed);
    outputBusBox_->clear();
    outputBusBox_->addItem(QStringLiteral("MASTER"), QVariant::fromValue<qulonglong>(0u));
    for (const auto& bus : project_.tracks)
        if (bus.kind == TrackKind::Bus && bus.id != track->id)
            outputBusBox_->addItem(QString::fromStdString(bus.name),
                                   QVariant::fromValue<qulonglong>(bus.id));
    const int route = outputBusBox_->findData(QVariant::fromValue<qulonglong>(track->outputBusId));
    outputBusBox_->setCurrentIndex(route >= 0 ? route : 0);
}
void DawStudioWidget::updateSelection() {
    if (rebuilding_) return;
    auto* item = arrangement_->currentItem();
    if (!item) return;
    const auto kind = item->data(0, Qt::UserRole + 1).toString();
    selectedTrackId_ = static_cast<TrackId>(item->data(0, Qt::UserRole).toULongLong());
    if (kind == QStringLiteral("track")) {
        selectedClipId_.clear();
        selectedTakeIndex_ = 0u;
    } else {
        selectedClipId_ = item->data(0, Qt::UserRole + 2).toString().toStdString();
        auto* track = selectedTrack();
        if (track) {
            const auto clip = std::find_if(track->clips.begin(), track->clips.end(),
                [this](const Clip& value) { return value.id == selectedClipId_; });
            if (clip != track->clips.end()) selectedTakeIndex_ = clip->activeTake;
        }
    }
    if (kind == QStringLiteral("take")) {
        const auto index = item->data(0, Qt::UserRole + 3).toULongLong();
        selectedTakeIndex_ = static_cast<std::size_t>(index);
        auto* track = selectedTrack();
        if (track) {
            auto clip = std::find_if(track->clips.begin(), track->clips.end(),
                [this](const Clip& value) { return value.id == selectedClipId_; });
            if (clip != track->clips.end() && index < clip->takes.size()
                && clip->activeTake != static_cast<std::size_t>(index)) {
                clip->activeTake = static_cast<std::size_t>(index);
                rebuildEngine();
                refreshArrangement();
                return;
            }
        }
    }
    refreshMixer();
}
void DawStudioWidget::applyTrackControls() {
    if (rebuilding_ || engine_.isPlaying() || recording_) return;
    auto* track = selectedTrack();
    if (!track) return;
    track->gainDb = static_cast<float>(trackGainSlider_->value()) / 100.0f;
    track->pan = static_cast<float>(trackPanSlider_->value()) / 100.0f;
    track->muted = muteCheck_->isChecked();
    track->solo = soloCheck_->isChecked();
    track->armed = armCheck_->isChecked();
    track->outputBusId = static_cast<TrackId>(outputBusBox_->currentData().toULongLong());
    rebuildEngine();
    refreshArrangement();
}
void DawStudioWidget::applyCompRegion() {
    if (engine_.isPlaying() || recording_) return;
    auto* track = selectedTrack();
    if (!track || track->kind != TrackKind::Audio || selectedClipId_.empty()) return;
    const auto clip = std::find_if(track->clips.begin(), track->clips.end(),
        [this](const Clip& value) { return value.id == selectedClipId_; });
    if (clip == track->clips.end()) return;

    const auto startFrame = static_cast<std::size_t>(compInBox_->value());
    const auto endFrame = static_cast<std::size_t>(compOutBox_->value());
    std::string error;
    if (!setCompRegion(project_, track->id, clip->id, startFrame, endFrame,
                       selectedTakeIndex_, &error)) {
        QMessageBox::warning(this, QStringLiteral("Comp region rejected"),
            QString::fromStdString(error));
        return;
    }
    rebuildEngine();
    refreshArrangement();
    refreshMixer();
}

void DawStudioWidget::clearComping() {
    if (engine_.isPlaying() || recording_) return;
    auto* track = selectedTrack();
    if (!track || track->kind != TrackKind::Audio || selectedClipId_.empty()) return;
    std::string error;
    if (!clearCompRegions(project_, track->id, selectedClipId_, &error)) {
        QMessageBox::warning(this, QStringLiteral("Comp reset failed"),
            QString::fromStdString(error));
        return;
    }
    rebuildEngine();
    refreshArrangement();
    refreshMixer();
}

void DawStudioWidget::rebuildEngine() {
    if (recording_) return;
    audioDevice_.stopAll();
    engine_.stop();
    engine_.release();
    std::string error;
    if (!engine_.prepare(project_, kBlockFrames, &error)) {
        transportLabel_->setText(QStringLiteral("ENGINE ERROR  ·  %1").arg(QString::fromStdString(error)));
        return;
    }
    (void)engine_.seek(cursorFrame_);
    (void)engine_.setMasterGainDb(static_cast<float>(masterGainSlider_->value()) / 10.0f);
    refreshMixer();
    updateTransportDisplay();
}
bool DawStudioWidget::prepareEngine() {
    if (!engine_.isPrepared()) rebuildEngine();
    return engine_.isPrepared();
}
void DawStudioWidget::startPlayback() {
    if (engine_.isPlaying() || !prepareEngine()) return;
    const auto device = selectedOutputDevice();
    if (device.isNull()) {
        QMessageBox::warning(this, QStringLiteral("No audio output"),
                             QStringLiteral("Select an audio output device first."));
        return;
    }
    std::string error;
    if (!audioDevice_.startOutput(device, project_.sampleRate, error)) {
        QMessageBox::warning(this, QStringLiteral("Audio output failed"), QString::fromStdString(error));
        return;
    }
    if (!engine_.seek(cursorFrame_) || !engine_.start()) {
        audioDevice_.stopOutput();
        QMessageBox::warning(this, QStringLiteral("Transport failed"),
                             QStringLiteral("Could not start the DAW transport."));
        return;
    }
    playButton_->setEnabled(false);
    refreshMixer();
    transportTimer_->start();
    updateTransportDisplay();
}
void DawStudioWidget::stopTransport() {
    if (recording_) { finishRecording(); return; }
    transportTimer_->stop();
    audioDevice_.stopAll();
    engine_.stop();
    if (engine_.isPrepared()) cursorFrame_ = engine_.positionFrames();
    playButton_->setEnabled(outputDeviceBox_->count() > 0);
    recordButton_->setEnabled(inputDeviceBox_->count() > 0);
    refreshMixer();
    updateTransportDisplay();
}
void DawStudioWidget::toggleRecording() {
    if (recording_) { finishRecording(); return; }
    auto* track = selectedTrack();
    if (!track || track->kind != TrackKind::Audio || !track->armed) {
        QMessageBox::information(this, QStringLiteral("Record arm required"),
            QStringLiteral("Select an audio track and enable REC ARM before recording."));
        return;
    }
    if (!prepareEngine()) return;
    const auto input = selectedInputDevice();
    const auto output = selectedOutputDevice();
    if (input.isNull() || output.isNull()) {
        QMessageBox::warning(this, QStringLiteral("Audio device unavailable"),
            QStringLiteral("Select both input and output devices."));
        return;
    }
    if (!engine_.isPlaying() && !selectedClipId_.empty()) {
        const auto clip = std::find_if(track->clips.begin(), track->clips.end(),
            [this](const Clip& value) { return value.id == selectedClipId_; });
        if (clip != track->clips.end()) cursorFrame_ = clip->positionFrames;
    }
    if (engine_.isPlaying()) {
        recordStartFrame_ = engine_.positionFrames();
    } else {
        if (!engine_.seek(cursorFrame_)) return;
        recordStartFrame_ = cursorFrame_;
    }
    std::string error;
    if (!engine_.beginRecording(track->id, kMaxAudioFrames, &error)) {
        QMessageBox::warning(this, QStringLiteral("Record setup failed"), QString::fromStdString(error));
        return;
    }
    if (!audioDevice_.outputActive() && !audioDevice_.startOutput(output, project_.sampleRate, error)) {
        engine_.cancelRecording();
        QMessageBox::warning(this, QStringLiteral("Audio output failed"), QString::fromStdString(error));
        return;
    }
    if (!engine_.isPlaying() && !engine_.start()) {
        engine_.cancelRecording();
        audioDevice_.stopAll();
        QMessageBox::warning(this, QStringLiteral("Transport failed"), QStringLiteral("Could not start transport."));
        return;
    }
    if (!audioDevice_.startInput(input, project_.sampleRate, error)) {
        engine_.cancelRecording();
        engine_.stop();
        audioDevice_.stopAll();
        QMessageBox::warning(this, QStringLiteral("Audio input failed"), QString::fromStdString(error));
        return;
    }
    recording_ = true;
    arrangement_->setEnabled(false);
    recordButton_->setText(QStringLiteral("■ STOP RECORDING"));
    playButton_->setEnabled(false);
    refreshMixer();
    transportTimer_->start();
    updateTransportDisplay();
}
void DawStudioWidget::finishRecording() {
    if (!recording_) return;
    audioDevice_.stopInput(); // stop and join the device writer before copying the capture buffer
    engine_.stop();
    transportTimer_->stop();
    const bool overflow = engine_.recordingOverflowed();
    std::string error;
    auto captured = engine_.finishRecording(nextId("take"), "Recorded take", &error);
    recording_ = false;
    arrangement_->setEnabled(true);
    recordButton_->setText(QStringLiteral("● RECORD"));
    audioDevice_.stopOutput();
    if (!captured) {
        engine_.cancelRecording();
        QMessageBox::warning(this, QStringLiteral("Recording failed"), QString::fromStdString(error));
    } else if (auto* track = selectedTrack(); track && track->id == captured->trackId) {
        const auto length = captured->take.lengthFrames;
        auto clip = track->clips.end();
        if (!selectedClipId_.empty())
            clip = std::find_if(track->clips.begin(), track->clips.end(),
                [this](const Clip& value) { return value.id == selectedClipId_; });
        bool added = false;
        if (clip != track->clips.end() && length >= clip->lengthFrames)
            added = addTake(project_, track->id, clip->id, captured->take, true);
        if (!added) {
            Clip newClip;
            newClip.id = nextId("clip");
            newClip.positionFrames = recordStartFrame_;
            newClip.lengthFrames = length;
            newClip.takes.push_back(std::move(captured->take));
            track->clips.push_back(std::move(newClip));
            selectedClipId_ = track->clips.back().id;
        }
        cursorFrame_ = recordStartFrame_ + static_cast<std::uint64_t>(length);
    }
    engine_.release();
    rebuildEngine();
    refreshArrangement();
    refreshMixer();
    if (overflow) QMessageBox::warning(this, QStringLiteral("Recording buffer full"),
        QStringLiteral("The preallocated v1 capture limit was reached; the captured part was retained."));
    updateTransportDisplay();
}
void DawStudioWidget::exportMaster() {
    if (projectLengthFrames() == 0u) {
        QMessageBox::information(this, QStringLiteral("Nothing to print"),
                                 QStringLiteral("Import or record audio clips first."));
        return;
    }
    const auto file = QFileDialog::getSaveFileName(this, QStringLiteral("Print mastered WAV"),
        QStringLiteral("Ventu-master.wav"), QStringLiteral("Wave audio (*.wav)"));
    if (file.isEmpty()) return;
    stopTransport();
    OfflineRenderOptions options;
    options.blockFrames = kBlockFrames;
    options.mastering.enabled = true;
    options.mastering.ceilingDbtp = -1.0;
    options.mastering.lookaheadMs = 3.0;
    options.mastering.releaseMs = 80.0;
    options.mastering.oversampling = 4u;
    std::string error;
    MasteringReport report;
    if (!renderOfflineToWave(project_, pathFromQString(file), options, error, {}, nullptr, &report)) {
        QMessageBox::critical(this, QStringLiteral("Master print failed"), QString::fromStdString(error));
        return;
    }
    QMessageBox::information(this, QStringLiteral("Master print complete"),
        QStringLiteral("PCM16 WAV created.\nTrue peak: %1 dBTP\nMax gain reduction: %2 dB")
            .arg(report.outputTruePeakDbtp, 0, 'f', 2).arg(report.maxGainReductionDb, 0, 'f', 2));
}
void DawStudioWidget::insertVst3() {
#ifndef VENTU_BUILD_VST3_HOST
    QMessageBox::information(this, QStringLiteral("Optional VST3 host"),
        QStringLiteral("Configure with -DVENTU_BUILD_VST3_HOST=ON and "
                       "-DVENTU_VST3_SDK_ROOT=<Steinberg SDK path> to enable native VST3 effects."));
#else
    if (engine_.isPlaying() || recording_) stopTransport();
    auto* track = selectedTrack();
    if (!track || track->kind != TrackKind::Audio) {
        QMessageBox::information(this, QStringLiteral("Select an audio track"),
                                 QStringLiteral("Choose an audio track before inserting an effect."));
        return;
    }
    if (QMessageBox::warning(this, QStringLiteral("Load native VST3 code"),
        QStringLiteral("VST3 modules execute native code inside Ventu. Load only plug-ins you trust."),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) return;

    std::string scanError;
    const auto modules = Vst3AudioInsert::scanInstalled(scanError);
    if (modules.empty()) {
        QMessageBox::information(this, QStringLiteral("No VST3 effects"),
            QString::fromStdString(scanError.empty() ? "No VST3 audio effects were found." : scanError));
        return;
    }
    QStringList labels;
    for (const auto& module : modules)
        labels.push_back(QString::fromStdString(module.name + " — " + module.vendor
                                               + " (" + module.version + ")"));
    bool accepted = false;
    const auto label = QInputDialog::getItem(this, QStringLiteral("VST3 browser"),
        QStringLiteral("Installed audio effects"), labels, 0, false, &accepted);
    if (!accepted) return;
    const int index = labels.indexOf(label);
    if (index < 0) return;
    std::string error;
    auto effect = Vst3AudioInsert::load(std::filesystem::path(modules[static_cast<std::size_t>(index)].modulePath),
        modules[static_cast<std::size_t>(index)].classId, error);
    if (!effect) {
        QMessageBox::warning(this, QStringLiteral("VST3 load failed"), QString::fromStdString(error));
        return;
    }
    track->inserts.push_back(std::move(effect));
    rebuildEngine();
    refreshArrangement();
#endif
}
void DawStudioWidget::editVst3Parameters() {
#ifndef VENTU_BUILD_VST3_HOST
    QMessageBox::information(this, QStringLiteral("Optional VST3 host"),
        QStringLiteral("Enable VENTU_BUILD_VST3_HOST and supply the official Steinberg SDK."));
#else
    if (engine_.isPlaying() || recording_) stopTransport();
    auto* track = selectedTrack();
    if (!track) return;
    std::vector<std::shared_ptr<Vst3AudioInsert>> plugins;
    for (const auto& insert : track->inserts)
        if (auto plugin = std::dynamic_pointer_cast<Vst3AudioInsert>(insert))
            plugins.push_back(std::move(plugin));
    if (plugins.empty()) {
        QMessageBox::information(this, QStringLiteral("No VST3 insert"),
                                 QStringLiteral("Insert a VST3 effect on this track first."));
        return;
    }
    QStringList names;
    for (const auto& plugin : plugins) names.push_back(QString::fromStdString(plugin->descriptor().name));
    bool accepted = false;
    const auto name = QInputDialog::getItem(this, QStringLiteral("VST3 parameters"),
        QStringLiteral("Select effect"), names, 0, false, &accepted);
    if (!accepted) return;
    const int index = names.indexOf(name);
    if (index < 0) return;
    const auto plugin = plugins[static_cast<std::size_t>(index)];
    QDialog dialog(this);
    dialog.setWindowTitle(name);
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout();
    for (const auto& parameter : plugin->parameters()) {
        if (parameter.readOnly) continue;
        auto* control = new QDoubleSpinBox(&dialog);
        control->setRange(0.0, 1.0);
        control->setDecimals(4);
        control->setValue(parameter.currentValue);
        control->setSingleStep(parameter.stepCount > 0 ? 1.0 / parameter.stepCount : 0.01);
        form->addRow(QString::fromStdString(parameter.title), control);
        connect(control, &QDoubleSpinBox::valueChanged, &dialog,
            [plugin, id = parameter.id](double value) {
                (void)plugin->setParameterNormalized(id, value, 0);
            });
    }
    layout->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
#endif
}

void DawStudioWidget::insertUtkaEffect() {
    if (engine_.isPlaying() || recording_) stopTransport();

    const bool masterTarget = utkaTargetBox_->currentIndex() == 1;
    Track* track = masterTarget ? nullptr : selectedTrack();
    if (!masterTarget && (!track || track->kind != TrackKind::Audio)) {
        QMessageBox::information(this, QStringLiteral("Select an audio track"),
            QStringLiteral("Choose an audio track or set TARGET to Master bus."));
        return;
    }

    QStringList labels;
    for (const auto& effect : utka::effects())
        labels.push_back(QStringLiteral("%1 — %2")
            .arg(QString::fromUtf8(effect.name.data(), static_cast<qsizetype>(effect.name.size())),
                 QString::fromUtf8(effect.description.data(), static_cast<qsizetype>(effect.description.size()))));
    bool accepted = false;
    const QString selected = QInputDialog::getItem(this, QStringLiteral("UTKA Master Suite 5"),
        QStringLiteral("Choose a processor"), labels, 0, false, &accepted);
    if (!accepted) return;
    const int index = labels.indexOf(selected);
    if (index < 0 || static_cast<std::size_t>(index) >= utka::effects().size()) return;

    const auto genre = static_cast<std::size_t>(std::max(0, utkaGenreBox_->currentIndex()));
    auto processor = utka::makeProcessor(utka::effects()[static_cast<std::size_t>(index)].effect, genre);
    auto& chain = masterTarget ? project_.masterInserts : track->inserts;
    chain.push_back(processor);
    rebuildEngine();
    if (!engine_.isPrepared()) {
        chain.pop_back();
        rebuildEngine();
        QMessageBox::warning(this, QStringLiteral("UTKA insert failed"),
            QStringLiteral("The selected processor could not be prepared by the Ventu audio engine."));
        return;
    }
    refreshArrangement();
    updateTransportDisplay();
}

void DawStudioWidget::editUtkaParameters() {
    if (engine_.isPlaying() || recording_) stopTransport();

    const bool masterTarget = utkaTargetBox_->currentIndex() == 1;
    Track* track = masterTarget ? nullptr : selectedTrack();
    if (!masterTarget && track == nullptr) return;
    auto& chain = masterTarget ? project_.masterInserts : track->inserts;

    std::vector<std::shared_ptr<utka::Processor>> processors;
    for (const auto& insert : chain)
        if (auto processor = std::dynamic_pointer_cast<utka::Processor>(insert))
            processors.push_back(std::move(processor));
    if (processors.empty()) {
        QMessageBox::information(this, QStringLiteral("No UTKA insert"),
            QStringLiteral("Add a UTKA processor to this target first."));
        return;
    }

    QStringList names;
    for (const auto& processor : processors) {
        const auto title = processor->name();
        const auto genre = utka::genres()[processor->genreIndex()];
        names.push_back(QStringLiteral("%1 · %2")
            .arg(QString::fromUtf8(title.data(), static_cast<qsizetype>(title.size())),
                 QString::fromUtf8(genre.data(), static_cast<qsizetype>(genre.size()))));
    }
    bool accepted = false;
    const QString selected = QInputDialog::getItem(this, QStringLiteral("UTKA parameters"),
        QStringLiteral("Processor"), names, 0, false, &accepted);
    if (!accepted) return;
    const int selectedIndex = names.indexOf(selected);
    if (selectedIndex < 0) return;
    const auto processor = processors[static_cast<std::size_t>(selectedIndex)];
    const auto effect = processor->effect();
    const auto& specs = utka::parameters(effect);

    QDialog dialog(this);
    const auto title = processor->name();
    dialog.setWindowTitle(QStringLiteral("UTKA · %1").arg(
        QString::fromUtf8(title.data(), static_cast<qsizetype>(title.size()))));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout();
    std::vector<std::pair<std::size_t, QDoubleSpinBox*>> controls;
    controls.reserve(specs.size());
    for (std::size_t i = 0; i < specs.size(); ++i) {
        const auto& spec = specs[i];
        auto* control = new QDoubleSpinBox(&dialog);
        control->setRange(spec.minimum, spec.maximum);
        control->setDecimals(3);
        control->setSingleStep(std::max(0.01, (spec.maximum - spec.minimum) / 100.0));
        control->setValue(processor->parameter(i));
        if (!spec.unit.empty())
            control->setSuffix(QStringLiteral(" %1").arg(
                QString::fromUtf8(spec.unit.data(), static_cast<qsizetype>(spec.unit.size()))));
        form->addRow(QString::fromUtf8(spec.name.data(), static_cast<qsizetype>(spec.name.size())), control);
        controls.emplace_back(i, control);
    }
    layout->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) return;

    for (const auto& [parameterIndex, control] : controls)
        (void)processor->setParameter(parameterIndex, control->value());
    rebuildEngine();
    refreshArrangement();
    updateTransportDisplay();
}

void DawStudioWidget::applyUtkaGenrePreset() {
    if (engine_.isPlaying() || recording_) stopTransport();

    const bool masterTarget = utkaTargetBox_->currentIndex() == 1;
    Track* track = masterTarget ? nullptr : selectedTrack();
    if (!masterTarget && track == nullptr) return;
    auto& chain = masterTarget ? project_.masterInserts : track->inserts;
    std::vector<std::shared_ptr<utka::Processor>> processors;
    for (const auto& insert : chain)
        if (auto processor = std::dynamic_pointer_cast<utka::Processor>(insert))
            processors.push_back(std::move(processor));
    if (processors.empty()) {
        QMessageBox::information(this, QStringLiteral("No UTKA insert"),
            QStringLiteral("Add a UTKA processor to this target first."));
        return;
    }
    QStringList names;
    for (const auto& processor : processors) {
        const auto name = processor->name();
        names.push_back(QString::fromUtf8(name.data(), static_cast<qsizetype>(name.size())));
    }
    bool accepted = false;
    const QString selected = QInputDialog::getItem(this, QStringLiteral("Apply genre"),
        QStringLiteral("Processor"), names, 0, false, &accepted);
    if (!accepted) return;
    const int index = names.indexOf(selected);
    if (index < 0) return;
    const auto genre = static_cast<std::size_t>(std::max(0, utkaGenreBox_->currentIndex()));
    (void)processors[static_cast<std::size_t>(index)]->setGenre(genre);
    rebuildEngine();
    refreshArrangement();
    updateTransportDisplay();
}

std::uint64_t DawStudioWidget::projectLengthFrames() const noexcept {
    std::uint64_t end = 0u;
    for (const auto& track : project_.tracks)
        for (const auto& clip : track.clips)
            end = std::max(end, clip.positionFrames + static_cast<std::uint64_t>(clip.lengthFrames));
    return end;
}
QString DawStudioWidget::frameTime(std::uint64_t frame) const {
    const auto rate = std::max(1u, project_.sampleRate);
    const auto ms = frame * 1000u / rate;
    return QStringLiteral("%1:%2.%3").arg(ms / 60000u, 2, 10, QLatin1Char('0'))
        .arg((ms / 1000u) % 60u, 2, 10, QLatin1Char('0'))
        .arg(ms % 1000u, 3, 10, QLatin1Char('0'));
}
void DawStudioWidget::updateTransportDisplay() {
    if (engine_.isPrepared()) cursorFrame_ = engine_.positionFrames();
    const auto meter = engine_.masterMeter();
    const auto db = [](float value) {
        return value <= 0.0000001f ? QStringLiteral("−∞")
            : QString::number(20.0 * std::log10(value), 'f', 1);
    };
    transportLabel_->setText(QStringLiteral("%1  ·  %2  ·  %3 Hz / %4 BPM")
        .arg(recording_ ? QStringLiteral("RECORDING")
            : engine_.isPlaying() ? QStringLiteral("PLAYING") : QStringLiteral("STOPPED"))
        .arg(frameTime(cursorFrame_)).arg(project_.sampleRate).arg(project_.tempo, 0, 'f', 1));
    meterLabel_->setText(QStringLiteral("MASTER  ·  PEAK %1 dBFS  ·  RMS %2 dBFS")
        .arg(db(meter.peak), db(meter.rms)));
}
} // namespace ventu::daw
