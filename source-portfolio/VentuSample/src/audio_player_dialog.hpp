#pragma once

#include <QColor>
#include <QDialog>
#include <QMediaPlayer>
#include <QSet>
#include <QStringList>
#include <QUrl>
#include <QVector>

#include <cstdint>
#include <vector>

class QAudioOutput;
class QComboBox;
class QDragEnterEvent;
class QDropEvent;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QMediaDevices;
class QPaintEvent;
class QMouseEvent;
class QPushButton;
class QSlider;
class QThreadPool;

namespace ventu {

class AudioWaveformView final : public QWidget {
    Q_OBJECT
public:
    explicit AudioWaveformView(QWidget* parent = nullptr);
    void setEnvelope(std::vector<float> minimum, std::vector<float> maximum);
    void clearEnvelope();
    void setPlayhead(double fraction);

signals:
    void seekRequested(double fraction);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    std::vector<float> minimum_;
    std::vector<float> maximum_;
    double playhead_{0.0};
};

class AudioPlayerDialog final : public QDialog {
    Q_OBJECT

public:
    explicit AudioPlayerDialog(QWidget* parent = nullptr);
    ~AudioPlayerDialog() override;
    void openAndPlayFile(const QString& path);

    int addFiles(const QStringList& paths);
    QStringList queuedFiles() const;
    bool savePlaylistToFile(const QString& path, QString* error = nullptr) const;
    bool loadPlaylistFromFile(const QString& path, QString* error = nullptr);
    void removeSelectedTrack();
    void clearQueue();

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void buildUi();
    void addAudioFolder();
    void openAudioFiles();
    void openPlaylist();
    void savePlaylist();
    void playAt(int index, bool startPlayback);
    void togglePlayback();
    void playPrevious();
    void playNext();
    void handleTrackEnd();
    void updatePosition(qint64 position);
    void updateDuration(qint64 duration);
    void updatePlaybackState(QMediaPlayer::PlaybackState state);
    void updateQueueCount();
    void updateTrackDisplay();
    void updateMetadata();
    void refreshAudioDevices();
    void loadWaveform(const QString& path);
    void setStatus(const QString& message);
    static QString formatTime(qint64 milliseconds);
    static bool isSupportedAudioFile(const QString& path);

    QMediaPlayer* player_{};
    QAudioOutput* output_{};
    QMediaDevices* mediaDevices_{};
    QListWidget* playlist_{};
    AudioWaveformView* waveform_{};
    QSlider* seekSlider_{};
    QSlider* volumeSlider_{};
    QSlider* rateSlider_{};
    QComboBox* outputDeviceBox_{};
    QLabel* trackTitle_{};
    QLabel* trackSubtitle_{};
    QLabel* timeLabel_{};
    QLabel* durationLabel_{};
    QLabel* statusLabel_{};
    QLabel* queueCount_{};
    QLabel* volumeValue_{};
    QLabel* rateValue_{};
    QPushButton* playButton_{};
    QPushButton* repeatButton_{};
    QPushButton* shuffleButton_{};
    QPushButton* muteButton_{};
    QVector<QUrl> tracks_;
    QThreadPool* waveformPool_{};
    int currentIndex_{-1};
    int repeatMode_{0}; // 0 = off, 1 = repeat queue, 2 = repeat track
    qint64 durationMs_{0};
    std::uint64_t waveformRequest_{0};
    bool shuffleEnabled_{false};
    QSet<int> shufflePlayed_;
    bool seeking_{false};
};

} // namespace ventu
