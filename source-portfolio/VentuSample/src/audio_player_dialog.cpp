#include "audio_player_dialog.hpp"

#include "native_dsp/ventu_audio.h"

#include <QAbstractItemView>
#include <QAudioDevice>
#include <QAudioOutput>
#include <QComboBox>
#include <QMediaDevices>
#include <QMediaMetaData>
#include <QPainter>
#include <QPointer>
#include <QRunnable>
#include <QThreadPool>
#include <QVariant>
#include <QDir>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>
#include <QStringConverter>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMimeData>
#include <QMouseEvent>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QShortcut>
#include <QVBoxLayout>
#include <QMetaObject>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace ventu {
namespace {

constexpr int kMaximumQueueSize = 512;
constexpr int kMaximumDirectoryEntries = 10000;
constexpr int kMaximumWaveformColumns = 1800;
constexpr qint64 kMaximumPlaylistBytes = 1024 * 1024;

const QStringList& audioNameFilters() {
    static const QStringList filters{
        QStringLiteral("*.wav"), QStringLiteral("*.wave"),
        QStringLiteral("*.aif"), QStringLiteral("*.aiff"),
        QStringLiteral("*.flac"), QStringLiteral("*.mp3"),
        QStringLiteral("*.ogg"), QStringLiteral("*.opus"),
        QStringLiteral("*.m4a"), QStringLiteral("*.aac"),
        QStringLiteral("*.wma")
    };
    return filters;
}

QString audioDialogFilter() {
    return QStringLiteral(
        "Audio files (*.wav *.wave *.aif *.aiff *.flac *.mp3 *.ogg *.opus *.m4a *.aac *.wma);;"
        "All files (*.*)");
}

QPushButton* makeButton(const QString& text, const QString& name, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName(name);
    button->setMinimumHeight(38);
    button->setFocusPolicy(Qt::StrongFocus);
    return button;
}

QFrame* makeCard(QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("playerCard"));
    card->setFrameShape(QFrame::NoFrame);
    return card;
}

} // namespace

AudioWaveformView::AudioWaveformView(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(100);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setAccessibleName(QStringLiteral("Waveform preview"));
    setAccessibleDescription(
        QStringLiteral("PCM16 WAV min/max envelope. Click or drag to seek; source audio is not changed."));
    setMouseTracking(true);
}

void AudioWaveformView::setEnvelope(std::vector<float> minimum,
                                    std::vector<float> maximum) {
    if (minimum.size() != maximum.size()) {
        clearEnvelope();
        return;
    }
    minimum_ = std::move(minimum);
    maximum_ = std::move(maximum);
    update();
}

void AudioWaveformView::clearEnvelope() {
    minimum_.clear();
    maximum_.clear();
    update();
}

void AudioWaveformView::setPlayhead(double fraction) {
    if (!std::isfinite(fraction)) fraction = 0.0;
    playhead_ = std::clamp(fraction, 0.0, 1.0);
    update();
}

void AudioWaveformView::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && width() > 24) {
        const double fraction = std::clamp(
            (event->position().x() - 12.0) / static_cast<double>(width() - 24),
            0.0, 1.0);
        emit seekRequested(fraction);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void AudioWaveformView::mouseMoveEvent(QMouseEvent* event) {
    if ((event->buttons() & Qt::LeftButton) != 0 && width() > 24) {
        const double fraction = std::clamp(
            (event->position().x() - 12.0) / static_cast<double>(width() - 24),
            0.0, 1.0);
        emit seekRequested(fraction);
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void AudioWaveformView::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor("#171113"));
    const QRectF area = QRectF(rect()).adjusted(12.0, 10.0, -12.0, -10.0);

    painter.setPen(QPen(QColor("#514044"), 1.0, Qt::DotLine));
    for (int line = 1; line < 4; ++line) {
        const qreal y = area.top() + area.height() * line / 4.0;
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
    }
    painter.setPen(QPen(QColor("#765D61"), 1.0));
    painter.drawLine(QPointF(area.left(), area.center().y()),
                     QPointF(area.right(), area.center().y()));

    if (minimum_.empty() || minimum_.size() != maximum_.size()) {
        painter.setPen(QColor("#AA9DA0"));
        painter.drawText(area, Qt::AlignCenter,
                         QStringLiteral("WAVEFORM PREVIEW  /  PCM16 WAV"));
    } else {
        painter.setPen(QPen(QColor("#E36B6C"), 1.0, Qt::SolidLine, Qt::RoundCap));
        const qreal center = area.center().y();
        const qreal amplitude = area.height() * 0.46;
        const qreal step = area.width() /
            static_cast<qreal>(std::max<std::size_t>(1u, minimum_.size()));
        for (std::size_t index = 0u; index < minimum_.size(); ++index) {
            const qreal x = area.left() + (static_cast<qreal>(index) + 0.5) * step;
            const qreal upper = center - static_cast<qreal>(maximum_[index]) * amplitude;
            const qreal lower = center - static_cast<qreal>(minimum_[index]) * amplitude;
            painter.drawLine(QPointF(x, upper), QPointF(x, lower));
        }
    }

    const qreal playheadX = area.left() + area.width() * playhead_;
    painter.setPen(QPen(QColor("#FFF4F3"), 1.5));
    painter.drawLine(QPointF(playheadX, area.top()),
                     QPointF(playheadX, area.bottom()));
}

AudioPlayerDialog::AudioPlayerDialog(QWidget* parent)
    : QDialog(parent),
      player_(new QMediaPlayer(this)),
      output_(new QAudioOutput(this)),
      mediaDevices_(new QMediaDevices(this)) {
    player_->setAudioOutput(output_);
    output_->setVolume(0.75f);
    waveformPool_ = new QThreadPool(this);
    waveformPool_->setMaxThreadCount(1);
    waveformPool_->setExpiryTimeout(0);
    setAcceptDrops(true);
    buildUi();
    refreshAudioDevices();

    connect(mediaDevices_, &QMediaDevices::audioOutputsChanged,
            this, &AudioPlayerDialog::refreshAudioDevices);
    connect(player_, &QMediaPlayer::positionChanged,
            this, &AudioPlayerDialog::updatePosition);
    connect(player_, &QMediaPlayer::durationChanged,
            this, &AudioPlayerDialog::updateDuration);
    connect(player_, &QMediaPlayer::metaDataChanged,
            this, &AudioPlayerDialog::updateMetadata);
    connect(waveform_, &AudioWaveformView::seekRequested, this, [this](double fraction) {
        if (durationMs_ <= 0) return;
        const qint64 position = static_cast<qint64>(
            static_cast<double>(durationMs_) * fraction);
        player_->setPosition(position);
    });
    connect(player_, &QMediaPlayer::playbackStateChanged,
            this, &AudioPlayerDialog::updatePlaybackState);
    connect(player_, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
                if (status == QMediaPlayer::EndOfMedia) {
                    handleTrackEnd();
                } else if (status == QMediaPlayer::LoadedMedia) {
                    updateMetadata();
                    setStatus(QStringLiteral("Готово к воспроизведению"));
                } else if (status == QMediaPlayer::BufferingMedia) {
                    setStatus(QStringLiteral("Буферизация…"));
                } else if (status == QMediaPlayer::StalledMedia) {
                    setStatus(QStringLiteral("Ожидание аудиоданных…"));
                }
            });
    connect(player_, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error error, const QString& message) {
                if (error != QMediaPlayer::NoError) {
                    setStatus(message.isEmpty()
                        ? QStringLiteral("Ошибка декодирования или аудиоустройства")
                        : message);
                }
            });

    connect(playButton_, &QPushButton::clicked,
            this, &AudioPlayerDialog::togglePlayback);
    connect(playlist_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem* item) {
                if (item) playAt(playlist_->row(item), true);
            });
    connect(seekSlider_, &QSlider::sliderPressed,
            this, [this] { seeking_ = true; });
    connect(seekSlider_, &QSlider::sliderReleased, this, [this] {
        if (durationMs_ > 0) player_->setPosition(seekSlider_->value());
        seeking_ = false;
    });
    connect(volumeSlider_, &QSlider::valueChanged, this, [this](int value) {
        output_->setVolume(static_cast<float>(value) / 100.0f);
        volumeValue_->setText(QStringLiteral("%1%").arg(value));
        if (output_->isMuted() && value > 0) {
            output_->setMuted(false);
            muteButton_->setText(QStringLiteral("SOUND ON"));
        }
    });
    connect(rateSlider_, &QSlider::valueChanged, this, [this](int value) {
        const qreal rate = static_cast<qreal>(value) / 100.0;
        player_->setPlaybackRate(rate);
        rateValue_->setText(QStringLiteral("%1×").arg(rate, 0, 'f', 2));
    });
    connect(outputDeviceBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                if (index < 0) return;
                const QAudioDevice device =
                    outputDeviceBox_->itemData(index).value<QAudioDevice>();
                output_->setDevice(device);
                setStatus(QStringLiteral("Аудиовыход: ") + outputDeviceBox_->currentText());
            });

    auto* openShortcut = new QShortcut(QKeySequence::Open, this);
    connect(openShortcut, &QShortcut::activated,
            this, &AudioPlayerDialog::openAudioFiles);
    auto* playShortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(playShortcut, &QShortcut::activated,
            this, &AudioPlayerDialog::togglePlayback);
    auto* previousShortcut = new QShortcut(QKeySequence(Qt::Key_Left), this);
    connect(previousShortcut, &QShortcut::activated, this, [this] {
        if (player_->duration() > 0) {
            player_->setPosition(std::max<qint64>(0, player_->position() - 5000));
        }
    });
    auto* nextShortcut = new QShortcut(QKeySequence(Qt::Key_Right), this);
    connect(nextShortcut, &QShortcut::activated, this, [this] {
        if (player_->duration() > 0) {
            player_->setPosition(std::min(player_->duration(), player_->position() + 5000));
        }
    });
}

AudioPlayerDialog::~AudioPlayerDialog() {
    ++waveformRequest_;
    if (waveformPool_) {
        waveformPool_->clear();
        waveformPool_->waitForDone();
    }
    player_->stop();
}

void AudioPlayerDialog::buildUi() {
    setWindowTitle(QStringLiteral("VentuSample — Audio Player"));
    setMinimumSize(900, 640);
    resize(1180, 780);

    setStyleSheet(QStringLiteral(R"(
        QDialog {
            background: #100d0e;
            color: #f4eeee;
            font-family: "Segoe UI", "Inter", sans-serif;
            font-size: 10pt;
        }
        QLabel { color: #f4eeee; }
        QLabel#eyebrow {
            color: #ed7773;
            font-size: 8pt;
            font-weight: 700;
            letter-spacing: 2px;
        }
        QLabel#trackTitle {
            color: #fff9f7;
            font-size: 19pt;
            font-weight: 700;
        }
        QLabel#mutedText { color: #aa9da0; }
        QLabel#statusText { color: #d7b8b7; font-size: 9pt; }
        QFrame#playerCard {
            background: #191416;
            border: 1px solid #39292b;
            border-radius: 14px;
        }
        QPushButton {
            background: #241c1e;
            color: #f1e8e8;
            border: 1px solid #493638;
            border-radius: 9px;
            padding: 8px 12px;
        }
        QPushButton:hover {
            background: #312326;
            border-color: #a34f50;
        }
        QPushButton:pressed { background: #4a292b; }
        QPushButton:disabled { color: #75696b; background: #191517; border-color: #2b2224; }
        QPushButton#playButton {
            background: #d95759;
            color: #fffafa;
            border: 1px solid #f07875;
            border-radius: 13px;
            min-width: 78px;
            min-height: 48px;
            font-size: 12pt;
            font-weight: 800;
        }
        QPushButton#playButton:hover { background: #eb6969; }
        QPushButton[active="true"] {
            background: #542a2d;
            border-color: #e36b6c;
            color: #fff4f3;
        }
        QListWidget {
            background: #120f10;
            color: #e9dfdf;
            border: 1px solid #36292b;
            border-radius: 10px;
            outline: none;
            padding: 6px;
        }
        QListWidget::item {
            min-height: 38px;
            padding: 8px 10px;
            border-bottom: 1px solid #282022;
            border-radius: 6px;
        }
        QListWidget::item:selected {
            background: #382326;
            color: #fff8f7;
            border: 1px solid #985254;
        }
        QSlider::groove:horizontal {
            height: 5px;
            background: #423436;
            border-radius: 2px;
        }
        QSlider::sub-page:horizontal {
            background: #df6665;
            border-radius: 2px;
        }
        QSlider::handle:horizontal {
            width: 15px;
            margin: -6px 0;
            border-radius: 7px;
            background: #fff0ed;
            border: 2px solid #df6665;
        }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(22, 20, 22, 20);
    root->setSpacing(14);

    auto* header = new QHBoxLayout();
    auto* brand = new QVBoxLayout();
    auto* eyebrow = new QLabel(QStringLiteral("VENTUSAMPLE  /  LOCAL AUDIO DECK"));
    eyebrow->setObjectName(QStringLiteral("eyebrow"));
    auto* heading = new QLabel(QStringLiteral("Audio Player"));
    heading->setFont(QFont(QStringLiteral("Segoe UI"), 21, QFont::DemiBold));
    auto* note = new QLabel(QStringLiteral("Локальное воспроизведение · очередь · точный транспорт"));
    note->setObjectName(QStringLiteral("mutedText"));
    brand->addWidget(eyebrow);
    brand->addWidget(heading);
    brand->addWidget(note);
    header->addLayout(brand);
    header->addStretch();
    auto* engine = new QLabel(QStringLiteral("QT MULTIMEDIA  •  LOCAL FILES"));
    engine->setObjectName(QStringLiteral("eyebrow"));
    header->addWidget(engine, 0, Qt::AlignVCenter);
    root->addLayout(header);

    auto* transport = makeCard(this);
    auto* transportLayout = new QVBoxLayout(transport);
    transportLayout->setContentsMargins(20, 18, 20, 16);
    transportLayout->setSpacing(12);

    auto* trackRow = new QHBoxLayout();
    auto* trackInfo = new QVBoxLayout();
    trackTitle_ = new QLabel(QStringLiteral("Ничего не выбрано"));
    trackTitle_->setObjectName(QStringLiteral("trackTitle"));
    trackSubtitle_ = new QLabel(QStringLiteral("Добавь WAV, AIFF, FLAC, MP3, OGG или другой локальный файл"));
    trackSubtitle_->setObjectName(QStringLiteral("mutedText"));
    trackSubtitle_->setWordWrap(true);
    trackInfo->addWidget(trackTitle_);
    trackInfo->addWidget(trackSubtitle_);
    trackRow->addLayout(trackInfo, 1);
    statusLabel_ = new QLabel(QStringLiteral("ОЧЕРЕДЬ ОЖИДАЕТ ФАЙЛЫ"));
    statusLabel_->setObjectName(QStringLiteral("statusText"));
    statusLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusLabel_->setWordWrap(true);
    trackRow->addWidget(statusLabel_, 0);
    transportLayout->addLayout(trackRow);

    waveform_ = new AudioWaveformView(transport);
    waveform_->setObjectName(QStringLiteral("audioWaveform"));
    transportLayout->addWidget(waveform_);

    auto* seekRow = new QHBoxLayout();
    timeLabel_ = new QLabel(QStringLiteral("00:00"));
    durationLabel_ = new QLabel(QStringLiteral("00:00"));
    timeLabel_->setObjectName(QStringLiteral("mutedText"));
    durationLabel_->setObjectName(QStringLiteral("mutedText"));
    seekSlider_ = new QSlider(Qt::Horizontal, transport);
    seekSlider_->setRange(0, 0);
    seekSlider_->setEnabled(false);
    seekSlider_->setAccessibleName(QStringLiteral("Позиция воспроизведения"));
    seekSlider_->setToolTip(QStringLiteral("Перемотка по дорожке"));
    seekRow->addWidget(timeLabel_);
    seekRow->addWidget(seekSlider_, 1);
    seekRow->addWidget(durationLabel_);
    transportLayout->addLayout(seekRow);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(8);
    auto* previousButton = makeButton(QStringLiteral("|◀"), QStringLiteral("transportButton"), transport);
    auto* stopButton = makeButton(QStringLiteral("■"), QStringLiteral("transportButton"), transport);
    playButton_ = makeButton(QStringLiteral("▶"), QStringLiteral("playButton"), transport);
    auto* nextButton = makeButton(QStringLiteral("▶|"), QStringLiteral("transportButton"), transport);
    repeatButton_ = makeButton(QStringLiteral("REPEAT · OFF"), QStringLiteral("modeButton"), transport);
    shuffleButton_ = makeButton(QStringLiteral("SHUFFLE · OFF"), QStringLiteral("modeButton"), transport);
    muteButton_ = makeButton(QStringLiteral("SOUND ON"), QStringLiteral("modeButton"), transport);
    controls->addStretch();
    controls->addWidget(previousButton);
    controls->addWidget(stopButton);
    controls->addWidget(playButton_);
    controls->addWidget(nextButton);
    controls->addWidget(repeatButton_);
    controls->addWidget(shuffleButton_);
    controls->addWidget(muteButton_);
    controls->addStretch();
    transportLayout->addLayout(controls);
    root->addWidget(transport);

    auto* lower = new QHBoxLayout();
    lower->setSpacing(14);

    auto* queueCard = makeCard(this);
    auto* queueLayout = new QVBoxLayout(queueCard);
    queueLayout->setContentsMargins(16, 14, 16, 14);
    auto* queueHeader = new QHBoxLayout();
    auto* queueTitle = new QLabel(QStringLiteral("PLAY QUEUE"));
    queueTitle->setObjectName(QStringLiteral("eyebrow"));
    queueCount_ = new QLabel(QStringLiteral("0 tracks"));
    queueCount_->setObjectName(QStringLiteral("mutedText"));
    queueHeader->addWidget(queueTitle);
    queueHeader->addStretch();
    queueHeader->addWidget(queueCount_);
    queueLayout->addLayout(queueHeader);

    playlist_ = new QListWidget(queueCard);
    playlist_->setObjectName(QStringLiteral("audioPlayerQueue"));
    playlist_->setSelectionMode(QAbstractItemView::SingleSelection);
    playlist_->setUniformItemSizes(true);
    playlist_->setAccessibleName(QStringLiteral("Очередь воспроизведения"));
    playlist_->setToolTip(QStringLiteral("Двойной щелчок запускает дорожку"));
    queueLayout->addWidget(playlist_, 1);

    auto* queueActions = new QHBoxLayout();
    auto* addButton = makeButton(QStringLiteral("＋ Добавить файлы"), QStringLiteral("queueAction"), queueCard);
    auto* folderButton = makeButton(QStringLiteral("＋ Папка"), QStringLiteral("queueAction"), queueCard);
    auto* openPlaylistButton = makeButton(QStringLiteral("M3U ↓"), QStringLiteral("queueAction"), queueCard);
    auto* savePlaylistButton = makeButton(QStringLiteral("M3U ↑"), QStringLiteral("queueAction"), queueCard);
    auto* removeButton = makeButton(QStringLiteral("Удалить"), QStringLiteral("queueAction"), queueCard);
    auto* clearButton = makeButton(QStringLiteral("Очистить"), QStringLiteral("queueAction"), queueCard);
    queueActions->addWidget(addButton);
    queueActions->addWidget(folderButton);
    queueActions->addWidget(openPlaylistButton);
    queueActions->addWidget(savePlaylistButton);
    queueActions->addStretch();
    queueActions->addWidget(removeButton);
    queueActions->addWidget(clearButton);
    queueLayout->addLayout(queueActions);
    lower->addWidget(queueCard, 7);

    auto* settingsCard = makeCard(this);
    auto* settingsLayout = new QVBoxLayout(settingsCard);
    settingsLayout->setContentsMargins(16, 14, 16, 14);
    settingsLayout->setSpacing(12);

    auto* playbackTitle = new QLabel(QStringLiteral("PLAYBACK"));
    playbackTitle->setObjectName(QStringLiteral("eyebrow"));
    settingsLayout->addWidget(playbackTitle);

    auto* volumeHeader = new QHBoxLayout();
    auto* volumeTitle = new QLabel(QStringLiteral("Громкость"));
    volumeTitle->setObjectName(QStringLiteral("mutedText"));
    volumeValue_ = new QLabel(QStringLiteral("75%"));
    volumeHeader->addWidget(volumeTitle);
    volumeHeader->addStretch();
    volumeHeader->addWidget(volumeValue_);
    settingsLayout->addLayout(volumeHeader);
    volumeSlider_ = new QSlider(Qt::Horizontal, settingsCard);
    volumeSlider_->setRange(0, 100);
    volumeSlider_->setValue(75);
    volumeSlider_->setAccessibleName(QStringLiteral("Громкость"));
    settingsLayout->addWidget(volumeSlider_);

    auto* rateHeader = new QHBoxLayout();
    auto* rateTitle = new QLabel(QStringLiteral("Скорость"));
    rateTitle->setObjectName(QStringLiteral("mutedText"));
    rateValue_ = new QLabel(QStringLiteral("1.00×"));
    rateHeader->addWidget(rateTitle);
    rateHeader->addStretch();
    rateHeader->addWidget(rateValue_);
    settingsLayout->addLayout(rateHeader);
    rateSlider_ = new QSlider(Qt::Horizontal, settingsCard);
    rateSlider_->setRange(75, 125);
    rateSlider_->setSingleStep(5);
    rateSlider_->setValue(100);
    rateSlider_->setAccessibleName(QStringLiteral("Скорость воспроизведения"));
    settingsLayout->addWidget(rateSlider_);

    auto* outputTitle = new QLabel(QStringLiteral("Аудиовыход"));
    outputTitle->setObjectName(QStringLiteral("mutedText"));
    settingsLayout->addWidget(outputTitle);
    outputDeviceBox_ = new QComboBox(settingsCard);
    outputDeviceBox_->setObjectName(QStringLiteral("audioOutputDevice"));
    outputDeviceBox_->setAccessibleName(QStringLiteral("Системный аудиовыход"));
    outputDeviceBox_->setMinimumHeight(36);
    settingsLayout->addWidget(outputDeviceBox_);

    settingsLayout->addSpacing(8);
    auto* tip = new QLabel(QStringLiteral(
        "Пробел — пауза / воспроизведение\n"
        "← / → — перемотка на 5 секунд\n"
        "Ctrl + O — добавить аудиофайлы\n\n"
        "Совместимость декодирования зависит от Qt Multimedia и системных кодеков."));
    tip->setObjectName(QStringLiteral("mutedText"));
    tip->setWordWrap(true);
    settingsLayout->addWidget(tip);
    settingsLayout->addStretch();
    lower->addWidget(settingsCard, 3);
    root->addLayout(lower, 1);

    auto* footer = new QHBoxLayout();
    auto* footerLeft = new QLabel(QStringLiteral("VENTUSAMPLE  /  PLAYER MODULE"));
    footerLeft->setObjectName(QStringLiteral("eyebrow"));
    auto* footerRight = new QLabel(QStringLiteral("Перетащи аудиофайлы сюда"));
    footerRight->setObjectName(QStringLiteral("mutedText"));
    footer->addWidget(footerLeft);
    footer->addStretch();
    footer->addWidget(footerRight);
    root->addLayout(footer);

    connect(previousButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::playPrevious);
    connect(stopButton, &QPushButton::clicked, this, [this] {
        player_->stop();
        player_->setPosition(0);
        updatePosition(0);
    });
    connect(nextButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::playNext);
    connect(repeatButton_, &QPushButton::clicked, this, [this] {
        repeatMode_ = (repeatMode_ + 1) % 3;
        const QStringList names{
            QStringLiteral("REPEAT · OFF"),
            QStringLiteral("REPEAT · ALL"),
            QStringLiteral("REPEAT · ONE")
        };
        repeatButton_->setText(names.at(repeatMode_));
        repeatButton_->setProperty("active", repeatMode_ != 0);
        repeatButton_->style()->unpolish(repeatButton_);
        repeatButton_->style()->polish(repeatButton_);
    });
    connect(shuffleButton_, &QPushButton::clicked, this, [this] {
        shuffleEnabled_ = !shuffleEnabled_;
        shufflePlayed_.clear();
        if (shuffleEnabled_ && currentIndex_ >= 0)
            shufflePlayed_.insert(currentIndex_);
        shuffleButton_->setText(shuffleEnabled_
            ? QStringLiteral("SHUFFLE · ON")
            : QStringLiteral("SHUFFLE · OFF"));
        shuffleButton_->setProperty("active", shuffleEnabled_);
        shuffleButton_->style()->unpolish(shuffleButton_);
        shuffleButton_->style()->polish(shuffleButton_);
    });
    connect(muteButton_, &QPushButton::clicked, this, [this] {
        const bool muted = !output_->isMuted();
        output_->setMuted(muted);
        muteButton_->setText(muted
            ? QStringLiteral("SOUND OFF")
            : QStringLiteral("SOUND ON"));
        muteButton_->setProperty("active", muted);
        muteButton_->style()->unpolish(muteButton_);
        muteButton_->style()->polish(muteButton_);
    });
    connect(addButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::openAudioFiles);
    connect(folderButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::addAudioFolder);
    connect(openPlaylistButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::openPlaylist);
    connect(savePlaylistButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::savePlaylist);
    connect(removeButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::removeSelectedTrack);
    connect(clearButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::clearQueue);
}

void AudioPlayerDialog::openAudioFiles() {
    const QStringList files = QFileDialog::getOpenFileNames(
        this, QStringLiteral("Добавить аудиофайлы"),
        QStandardPaths::writableLocation(QStandardPaths::MusicLocation),
        audioDialogFilter());
    addFiles(files);
}

void AudioPlayerDialog::addAudioFolder() {
    const QString directory = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Добавить папку с аудио"),
        QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
    if (directory.isEmpty()) return;

    QStringList files;
    const int remainingSlots = kMaximumQueueSize - tracks_.size();
    QDirIterator iterator(directory, QDir::Files | QDir::Readable,
                          QDirIterator::Subdirectories);
    int scannedEntries = 0;
    while (iterator.hasNext() && files.size() < remainingSlots &&
           scannedEntries < kMaximumDirectoryEntries) {
        const QString path = iterator.next();
        ++scannedEntries;
        if (isSupportedAudioFile(path)) files.push_back(path);
    }
    std::sort(files.begin(), files.end(), [](const QString& left, const QString& right) {
        return QString::compare(left, right, Qt::CaseInsensitive) < 0;
    });
    const int added = addFiles(files);
    if (scannedEntries >= kMaximumDirectoryEntries && iterator.hasNext()) {
        setStatus(QStringLiteral("Сканирование ограничено: проверено %1 записей")
            .arg(kMaximumDirectoryEntries));
    } else if (added == 0) {
        setStatus(QStringLiteral("Поддерживаемые новые файлы не найдены"));
    }
}

void AudioPlayerDialog::openAndPlayFile(const QString& path) {
    if (path.trimmed().isEmpty()) return;
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile()) {
        setStatus(QStringLiteral("Файл для прослушивания не найден"));
        return;
    }
    const QUrl url = QUrl::fromLocalFile(info.absoluteFilePath());
    addFiles({info.absoluteFilePath()});
    const int index = tracks_.indexOf(url);
    if (index >= 0) playAt(index, true);
}
void AudioPlayerDialog::addFiles(const QStringList& paths) {
    int added = 0;
    for (const QString& candidate : paths) {
        if (tracks_.size() >= kMaximumQueueSize) break;
        const QFileInfo info(candidate);
        if (!info.exists() || !info.isFile() || !isSupportedAudioFile(candidate)) continue;

        QString absolutePath = info.canonicalFilePath();
        if (absolutePath.isEmpty()) absolutePath = info.absoluteFilePath();
        const QUrl url = QUrl::fromLocalFile(absolutePath);
        const bool duplicate = std::any_of(
            tracks_.cbegin(), tracks_.cend(),
            [&url](const QUrl& existing) { return existing == url; });
        if (duplicate) continue;

        tracks_.append(url);
        auto* item = new QListWidgetItem(info.fileName(), playlist_);
        item->setData(Qt::UserRole, url);
        item->setToolTip(absolutePath);
        ++added;
    }

    updateQueueCount();
    if (currentIndex_ < 0 && !tracks_.isEmpty() && playlist_->currentRow() < 0) {
        playlist_->setCurrentRow(0);
        updateTrackDisplay();
    }
    if (added > 0) {
        setStatus(QStringLiteral("Добавлено дорожек: %1 · в очереди %2 из %3")
            .arg(added).arg(tracks_.size()).arg(kMaximumQueueSize));
    } else if (!paths.isEmpty()) {
        setStatus(tracks_.size() >= kMaximumQueueSize
            ? QStringLiteral("Очередь заполнена · максимум 512 дорожек")
            : QStringLiteral("Подходящие новые файлы не найдены"));
    }
    return added;
}

QStringList AudioPlayerDialog::queuedFiles() const {
    QStringList files;
    files.reserve(tracks_.size());
    for (const QUrl& track : tracks_) files.push_back(track.toLocalFile());
    return files;
}

bool AudioPlayerDialog::savePlaylistToFile(const QString& path, QString* error) const {
    if (path.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("Выберите путь для файла плейлиста.");
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error) *error = file.errorString();
        return false;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << "#EXTM3U\n";
    const QDir baseDirectory = QFileInfo(path).absoluteDir();
    for (const QUrl& track : tracks_) {
        const QFileInfo info(track.toLocalFile());
        if (!info.exists() || !info.isFile()) continue;
        stream << "#EXTINF:-1," << info.completeBaseName() << "\n";
        stream << baseDirectory.relativeFilePath(info.absoluteFilePath()) << "\n";
    }
    stream.flush();
    if (stream.status() != QTextStream::Ok) {
        file.cancelWriting();
        if (error) *error = QStringLiteral("Не удалось записать текст плейлиста.");
        return false;
    }
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

bool AudioPlayerDialog::loadPlaylistFromFile(const QString& path, QString* error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    if (file.size() > kMaximumPlaylistBytes) {
        if (error) *error = QStringLiteral("Размер плейлиста превышает 1 МиБ.");
        return false;
    }

    const QString contents = QString::fromUtf8(file.readAll());
    const QStringList lines = contents.split(
        QRegularExpression(QStringLiteral("[\\r\\n]+")), Qt::SkipEmptyParts);
    if (lines.size() > kMaximumQueueSize * 2 + 1) {
        if (error) *error = QStringLiteral("В плейлисте слишком много записей.");
        return false;
    }

    const QDir baseDirectory = QFileInfo(path).absoluteDir();
    QStringList files;
    files.reserve(std::min<qsizetype>(lines.size(), kMaximumQueueSize));
    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) continue;
        if (line.size() > 4096 || line.contains(QStringLiteral("://")) ||
            line.startsWith(QStringLiteral("//")) ||
            line.startsWith(QStringLiteral("\\\\"))) {
            if (error) *error = QStringLiteral("Разрешены только локальные пути в плейлисте.");
            return false;
        }
        const QString resolved = QFileInfo(line).isAbsolute()
            ? line : baseDirectory.filePath(line);
        const QFileInfo info(resolved);
        if (info.exists() && info.isFile() && isSupportedAudioFile(resolved)) {
            files.push_back(info.absoluteFilePath());
            if (files.size() >= kMaximumQueueSize) break;
        }
    }
    if (files.isEmpty()) {
        if (error) *error = QStringLiteral("В плейлисте нет поддерживаемых локальных аудиофайлов.");
        return false;
    }

    clearQueue();
    addFiles(files);
    setStatus(QStringLiteral("Плейлист загружен · %1 дорожек").arg(tracks_.size()));
    return true;
}

void AudioPlayerDialog::openPlaylist() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Открыть плейлист"),
        QStandardPaths::writableLocation(QStandardPaths::MusicLocation),
        QStringLiteral("M3U playlists (*.m3u *.m3u8)"));
    if (path.isEmpty()) return;
    QString error;
    if (!loadPlaylistFromFile(path, &error))
        QMessageBox::warning(this, QStringLiteral("Плейлист не загружен"), error);
}

void AudioPlayerDialog::savePlaylist() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Сохранить плейлист"),
        QStandardPaths::writableLocation(QStandardPaths::MusicLocation) +
            QStringLiteral("/VentuSample.m3u"),
        QStringLiteral("M3U playlist (*.m3u)"));
    if (path.isEmpty()) return;
    QString error;
    if (!savePlaylistToFile(path, &error))
        QMessageBox::warning(this, QStringLiteral("Плейлист не сохранён"), error);
    else
        setStatus(QStringLiteral("Плейлист сохранён: ") + QFileInfo(path).fileName());
}

void AudioPlayerDialog::updateMetadata() {
    if (currentIndex_ < 0 || currentIndex_ >= tracks_.size()) return;

    const QMediaMetaData metadata = player_->metaData();
    const auto textValue = [&metadata](QMediaMetaData::Key key) {
        const QVariant value = metadata.value(key);
        const QString direct = value.toString().trimmed();
        if (!direct.isEmpty()) return direct;
        return value.toStringList().join(QStringLiteral(", ")).trimmed();
    };
    const QString path = tracks_.at(currentIndex_).toLocalFile();
    const QString title = textValue(QMediaMetaData::Title);
    const QString artist = textValue(QMediaMetaData::ContributingArtist);
    const QString album = textValue(QMediaMetaData::AlbumTitle);
    const QFileInfo info(path);

    if (!title.isEmpty()) trackTitle_->setText(title);
    QStringList details;
    if (!artist.isEmpty()) details.push_back(artist);
    if (!album.isEmpty()) details.push_back(album);
    details.push_back(info.suffix().toUpper());
    trackSubtitle_->setText(details.join(QStringLiteral("  ·  ")));
}

void AudioPlayerDialog::refreshAudioDevices() {
    const QByteArray previousId = output_->device().id();
    int restoredIndex = 0;
    outputDeviceBox_->blockSignals(true);
    outputDeviceBox_->clear();
    outputDeviceBox_->addItem(QStringLiteral("Системный выход по умолчанию"),
                              QVariant::fromValue(QAudioDevice{}));
    const QList<QAudioDevice> devices = QMediaDevices::audioOutputs();
    for (const QAudioDevice& device : devices) {
        outputDeviceBox_->addItem(device.description(), QVariant::fromValue(device));
        if (!previousId.isEmpty() && device.id() == previousId)
            restoredIndex = outputDeviceBox_->count() - 1;
    }
    outputDeviceBox_->setCurrentIndex(restoredIndex);
    outputDeviceBox_->blockSignals(false);
    output_->setDevice(outputDeviceBox_->itemData(restoredIndex).value<QAudioDevice>());
}

void AudioPlayerDialog::playAt(int index, bool startPlayback) {
    if (index < 0 || index >= tracks_.size()) return;

    currentIndex_ = index;
    if (shuffleEnabled_) shufflePlayed_.insert(index);
    playlist_->setCurrentRow(index);
    const QFileInfo info(tracks_.at(index).toLocalFile());
    trackTitle_->setText(info.completeBaseName().isEmpty()
        ? info.fileName() : info.completeBaseName());
    trackSubtitle_->setText(info.absoluteFilePath());
    durationMs_ = 0;
    seekSlider_->setRange(0, 0);
    seekSlider_->setEnabled(false);
    timeLabel_->setText(QStringLiteral("00:00"));
    durationLabel_->setText(QStringLiteral("00:00"));
    player_->setSource(tracks_.at(index));
    loadWaveform(info.absoluteFilePath());
    setStatus(QStringLiteral("Загрузка дорожки…"));
    if (startPlayback) player_->play();
}

void AudioPlayerDialog::togglePlayback() {
    if (player_->playbackState() == QMediaPlayer::PlayingState) {
        player_->pause();
        return;
    }
    if (currentIndex_ < 0) {
        if (tracks_.isEmpty()) {
            openAudioFiles();
            if (tracks_.isEmpty()) return;
        }
        playAt(playlist_->currentRow() >= 0 ? playlist_->currentRow() : 0, true);
        return;
    }
    player_->play();
}

void AudioPlayerDialog::playPrevious() {
    if (player_->position() > 3000) {
        player_->setPosition(0);
        return;
    }
    if (tracks_.isEmpty()) return;
    int index = currentIndex_ - 1;
    if (index < 0) index = tracks_.size() - 1;
    playAt(index, true);
}

void AudioPlayerDialog::playNext() {
    if (tracks_.isEmpty()) return;
    int index = currentIndex_ + 1;
    if (shuffleEnabled_ && tracks_.size() > 1) {
        QList<int> candidates;
        for (int candidate = 0; candidate < tracks_.size(); ++candidate) {
            if (candidate != currentIndex_ && !shufflePlayed_.contains(candidate))
                candidates.push_back(candidate);
        }
        if (candidates.isEmpty()) {
            // Manual Next begins a new shuffle cycle; natural end handling
            // decides whether the current cycle should repeat.
            shufflePlayed_.clear();
            if (currentIndex_ >= 0) shufflePlayed_.insert(currentIndex_);
            for (int candidate = 0; candidate < tracks_.size(); ++candidate) {
                if (candidate != currentIndex_) candidates.push_back(candidate);
            }
        }
        if (!candidates.isEmpty()) {
            index = candidates.at(QRandomGenerator::global()->bounded(candidates.size()));
        }
    } else if (index >= tracks_.size()) {
        index = 0;
    }
    playAt(index, true);
}

void AudioPlayerDialog::handleTrackEnd() {
    if (repeatMode_ == 2 && currentIndex_ >= 0) {
        player_->setPosition(0);
        player_->play();
        return;
    }
    if (shuffleEnabled_) {
        if (shufflePlayed_.size() < tracks_.size()) {
            playNext();
            return;
        }
        if (repeatMode_ == 1 && !tracks_.isEmpty()) {
            shufflePlayed_.clear();
            playNext();
            return;
        }
    } else {
        if (currentIndex_ + 1 < tracks_.size()) {
            playNext();
            return;
        }
        if (repeatMode_ == 1 && !tracks_.isEmpty()) {
            playAt(0, true);
            return;
        }
    }
    player_->stop();
    player_->setPosition(0);
    updatePosition(0);
    setStatus(QStringLiteral("Очередь завершена"));
}

void AudioPlayerDialog::removeSelectedTrack() {
    const int row = playlist_->currentRow();
    if (row < 0 || row >= tracks_.size()) return;

    const bool removedCurrent = row == currentIndex_;
    if (removedCurrent) {
        player_->stop();
        player_->setSource(QUrl());
        currentIndex_ = -1;
        ++waveformRequest_;
        waveformPool_->clear();
        waveform_->clearEnvelope();
    }
    QSet<int> shiftedShuffleHistory;
    for (int playedIndex : shufflePlayed_) {
        if (playedIndex == row) continue;
        shiftedShuffleHistory.insert(playedIndex > row ? playedIndex - 1 : playedIndex);
    }
    shufflePlayed_ = std::move(shiftedShuffleHistory);
    tracks_.removeAt(row);
    delete playlist_->takeItem(row);

    if (row < currentIndex_) --currentIndex_;
    if (removedCurrent && !tracks_.isEmpty()) {
        playlist_->setCurrentRow(std::min(row, static_cast<int>(tracks_.size() - 1)));
    }
    updateQueueCount();
    updateTrackDisplay();
    setStatus(QStringLiteral("Дорожка удалена из очереди"));
}

void AudioPlayerDialog::clearQueue() {
    player_->stop();
    player_->setSource(QUrl());
    ++waveformRequest_;
    waveformPool_->clear();
    waveform_->clearEnvelope();
    waveform_->setPlayhead(0.0);
    tracks_.clear();
    playlist_->clear();
    shufflePlayed_.clear();
    currentIndex_ = -1;
    durationMs_ = 0;
    seekSlider_->setRange(0, 0);
    seekSlider_->setEnabled(false);
    timeLabel_->setText(QStringLiteral("00:00"));
    durationLabel_->setText(QStringLiteral("00:00"));
    updateQueueCount();
    updateTrackDisplay();
    setStatus(QStringLiteral("Очередь очищена"));
}

void AudioPlayerDialog::updatePosition(qint64 position) {
    if (!seeking_) {
        const qint64 bounded = std::clamp<qint64>(
            position, 0, std::numeric_limits<int>::max());
        const QSignalBlocker blocker(seekSlider_);
        seekSlider_->setValue(static_cast<int>(bounded));
    }
    timeLabel_->setText(formatTime(position));
    if (durationMs_ > 0) {
        waveform_->setPlayhead(std::clamp(
            static_cast<double>(position) / static_cast<double>(durationMs_), 0.0, 1.0));
    }
}

void AudioPlayerDialog::updateDuration(qint64 duration) {
    durationMs_ = std::max<qint64>(0, duration);
    seekSlider_->setRange(
        0, static_cast<int>(std::min<qint64>(
            durationMs_, std::numeric_limits<int>::max())));
    seekSlider_->setEnabled(durationMs_ > 0);
    durationLabel_->setText(formatTime(durationMs_));
    updatePosition(player_->position());
}

void AudioPlayerDialog::loadWaveform(const QString& path) {
    ++waveformRequest_;
    waveformPool_->clear();
    waveform_->clearEnvelope();
    waveform_->setPlayhead(0.0);

    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix != QStringLiteral("wav") && suffix != QStringLiteral("wave")) return;

    const std::uint64_t request = waveformRequest_;
    const QPointer<AudioPlayerDialog> guard(this);
    waveformPool_->start(QRunnable::create([guard, path, request] {
        ventu_audio_buffer audio{};
        const QByteArray nativePath = QFile::encodeName(path);
        std::vector<float> minimum;
        std::vector<float> maximum;

        if (ventu_audio_load_wav(nativePath.constData(), &audio) == 0) {
            const std::size_t columns = std::min<std::size_t>(
                static_cast<std::size_t>(kMaximumWaveformColumns), audio.frames);
            if (columns > 0u) {
                minimum.resize(columns);
                maximum.resize(columns);
                if (ventu_audio_build_waveform(&audio, columns,
                                               minimum.data(), maximum.data()) != 0) {
                    minimum.clear();
                    maximum.clear();
                }
            }
        }
        ventu_audio_free(&audio);

        if (!guard) return;
        QMetaObject::invokeMethod(guard.data(), [guard, request,
                                                  minimum = std::move(minimum),
                                                  maximum = std::move(maximum)]() mutable {
            if (!guard || request != guard->waveformRequest_) return;
            if (minimum.empty() || minimum.size() != maximum.size()) {
                guard->setStatus(QStringLiteral(
                    "Waveform недоступен: WAV не соответствует PCM16-границам"));
                return;
            }
            guard->waveform_->setEnvelope(std::move(minimum), std::move(maximum));
        }, Qt::QueuedConnection);
    }));
}

void AudioPlayerDialog::updatePlaybackState(QMediaPlayer::PlaybackState state) {
    const bool playing = state == QMediaPlayer::PlayingState;
    playButton_->setText(playing ? QStringLiteral("Ⅱ") : QStringLiteral("▶"));
    playButton_->setAccessibleName(playing
        ? QStringLiteral("Пауза")
        : QStringLiteral("Воспроизвести"));
    if (playing) setStatus(QStringLiteral("Воспроизведение"));
    else if (state == QMediaPlayer::PausedState) setStatus(QStringLiteral("Пауза"));
    else if (state == QMediaPlayer::StoppedState && currentIndex_ >= 0) {
        // Keep explicit error and end-of-queue messages intact.
    }
}

void AudioPlayerDialog::updateQueueCount() {
    queueCount_->setText(QStringLiteral("%1 tracks").arg(tracks_.size()));
}

void AudioPlayerDialog::updateTrackDisplay() {
    const int displayIndex = currentIndex_ >= 0
        ? currentIndex_
        : playlist_->currentRow();
    if (displayIndex >= 0 && displayIndex < tracks_.size()) {
        const QFileInfo info(tracks_.at(displayIndex).toLocalFile());
        trackTitle_->setText(info.completeBaseName());
        trackSubtitle_->setText(info.absoluteFilePath());
        return;
    }
    trackTitle_->setText(QStringLiteral("Ничего не выбрано"));
    trackSubtitle_->setText(QStringLiteral("Добавь аудиофайлы или перетащи их в окно"));
}

void AudioPlayerDialog::setStatus(const QString& message) {
    statusLabel_->setText(message);
}

QString AudioPlayerDialog::formatTime(qint64 milliseconds) {
    const qint64 seconds = std::max<qint64>(0, milliseconds / 1000);
    const qint64 hours = seconds / 3600;
    const qint64 minutes = (seconds % 3600) / 60;
    const qint64 remainder = seconds % 60;
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(remainder, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(minutes)
        .arg(remainder, 2, 10, QLatin1Char('0'));
}

void AudioPlayerDialog::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
    else event->ignore();
}

void AudioPlayerDialog::dropEvent(QDropEvent* event) {
    QStringList paths;
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) paths.append(url.toLocalFile());
    }
    addFiles(paths);
    event->acceptProposedAction();
}

} // namespace ventu
