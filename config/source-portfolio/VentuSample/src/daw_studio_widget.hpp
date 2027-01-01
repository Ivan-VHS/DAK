#pragma once
#include "daw_audio_device.hpp"
#include "daw_engine.hpp"
#include <QWidget>
#include <QString>
#include <cstdint>
#include <string>
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;
class QMediaDevices;
namespace ventu::daw {
class DawStudioWidget final : public QWidget {
public:
    explicit DawStudioWidget(QWidget* parent = nullptr);
    ~DawStudioWidget() override;
private:
    void buildUi();
    void refreshAudioDevices();
    void refreshArrangement();
    void refreshMixer();
    void updateSelection();
    void updateTransportDisplay();
    void createTrack();
    void createBus();
    void importAudio();
    void startPlayback();
    void stopTransport();
    void toggleRecording();
    void finishRecording();
    void exportMaster();
    void insertVst3();
    void editVst3Parameters();
    void insertUtkaEffect();
    void editUtkaParameters();
    void applyUtkaGenrePreset();
    void applyTrackControls();
    void applyCompRegion();
    void clearComping();
    void rebuildEngine();
    [[nodiscard]] bool prepareEngine();
    [[nodiscard]] Track* selectedTrack() noexcept;
    [[nodiscard]] QAudioDevice selectedOutputDevice() const;
    [[nodiscard]] QAudioDevice selectedInputDevice() const;
    [[nodiscard]] std::uint64_t projectLengthFrames() const noexcept;
    [[nodiscard]] QString frameTime(std::uint64_t frame) const;
    [[nodiscard]] std::string nextId(const char* prefix);
    Project project_;
    AudioEngine engine_;
    DawAudioDevice audioDevice_;
    QMediaDevices* mediaDevices_{nullptr};
    QComboBox* outputDeviceBox_{nullptr};
    QComboBox* inputDeviceBox_{nullptr};
    QTreeWidget* arrangement_{nullptr};
    QSpinBox* compInBox_{nullptr};
    QSpinBox* compOutBox_{nullptr};
    QPushButton* compApplyButton_{nullptr};
    QPushButton* compClearButton_{nullptr};
    QLabel* compStatusLabel_{nullptr};
    QSlider* trackGainSlider_{nullptr};
    QSlider* trackPanSlider_{nullptr};
    QSlider* masterGainSlider_{nullptr};
    QCheckBox* muteCheck_{nullptr};
    QCheckBox* soloCheck_{nullptr};
    QCheckBox* armCheck_{nullptr};
    QComboBox* outputBusBox_{nullptr};
    QComboBox* utkaGenreBox_{nullptr};
    QComboBox* utkaTargetBox_{nullptr};
    QPushButton* utkaInsertButton_{nullptr};
    QPushButton* utkaParametersButton_{nullptr};
    QPushButton* utkaApplyGenreButton_{nullptr};
    QPushButton* playButton_{nullptr};
    QPushButton* recordButton_{nullptr};
    QLabel* transportLabel_{nullptr};
    QLabel* meterLabel_{nullptr};
    QTimer* transportTimer_{nullptr};
    TrackId selectedTrackId_{0u};
    TrackId nextTrackId_{1u};
    std::string selectedClipId_;
    std::size_t selectedTakeIndex_{0u};
    std::uint64_t cursorFrame_{0u};
    std::uint64_t recordStartFrame_{0u};
    std::uint64_t nextObjectId_{1u};
    bool recording_{false};
    bool rebuilding_{false};
};
} // namespace ventu::daw
