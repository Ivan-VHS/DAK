#pragma once

#include "generator.hpp"
#include "composition_rework.hpp"
#include "plugin_manager.hpp"
#include "preset_store.hpp"
#include "ui_motion.hpp"

#include <QMainWindow>

#include <array>
#include <atomic>
#include <optional>
#include <QSettings>
#include <QString>
#include <thread>
#include <vector>

class QAction;
class QCloseEvent;
class QUndoStack;
class QComboBox;
class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QSlider;
class QPlainTextEdit;

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    struct ViewSnapshot {
        int tabIndex{};
        QString themeId;
        ventu::ui_motion::Preferences motion;
    };

    void buildUi();
    void showControlCenter();
    void loadSettings();
    void saveSettings();
    void applyTheme();
    void showMotionSettings();
    void showCommandPalette();
    void showPlugins(const QString& selected = {});
    void adjustInterfaceFont(int delta);
    void resetInterfaceFont();
    void updateXRayHud();
    void updateBeatSync();
    ventu::Parameters parameters() const;
    void applyParameters(const ventu::Parameters& parameters);
    void applyParametersUndoable(const ventu::Parameters& parameters, const QString& label);
    void savePreset();
    void loadPreset();
    void capturePresetA();
    void capturePresetB();
    void switchPresetSlots();
    void exportMidi();
    void analyzeWavSource();
    void startGeneration();
    void startFullSongGeneration();
    void setBusy(bool busy);
    void appendLog(const QString& message);
    void addChoice(QComboBox* combo, const QStringList& labels, int selected = 0,
                   const QString& accessibleName = {});
    QSlider* addSliderRow(class QGridLayout* grid, int row, const QString& label,
                          int min, int max, int value, QLabel** valueLabel);

    QComboBox* styleBox_{};
    QComboBox* targetBox_{};
    QComboBox* keyBox_{};
    QComboBox* scaleBox_{};
    QComboBox* samplerBox_{};
    QComboBox* timbreBox_{};
    QComboBox* rateBox_{};
    QSpinBox* bpmSpin_{};
    QSpinBox* barsSpin_{};
    QSpinBox* variationsSpin_{};
    QSpinBox* seedSpin_{};
    QSpinBox* snareOffsetSpin_{};
    QDoubleSpinBox* ratioSpin_{};
    QSlider* swingSlider_{};
    QSlider* densitySlider_{};
    QSlider* gritSlider_{};
    QSlider* saturationSlider_{};
    QSlider* stereoSlider_{};
    QSlider* hpSlider_{};
    QSlider* lpSlider_{};
    QLabel* swingValue_{};
    QLabel* densityValue_{};
    QLabel* gritValue_{};
    QLabel* saturationValue_{};
    QLabel* stereoValue_{};
    QLabel* hpValue_{};
    QLabel* lpValue_{};
    QCheckBox* tripletCheck_{};
    QCheckBox* humanizeCheck_{};
    QCheckBox* dustCheck_{};
    QCheckBox* stochasticCheck_{};
    QCheckBox* tpdfDitherCheck_{};
    QCheckBox* midiExportCheck_{};
    QCheckBox* normalizePeakCheck_{};
    QDoubleSpinBox* targetPeakSpin_{};
    QSlider* stochasticIntensitySlider_{};
    QLabel* stochasticIntensityValue_{};
    QComboBox* stochasticTriggerBox_{};
    QComboBox* stochasticTopologyBox_{};
    std::array<QCheckBox*, 8> stochasticPoolChecks_{};
    QComboBox* themeBox_{};
    QLineEdit* outputPath_{};
    QLineEdit* sourceSamplePath_{};
    QLineEdit* proceduralInstrumentPath_{};
    QSlider* sourceMixSlider_{};
    QSpinBox* sourcePitchSpin_{};
    QComboBox* sourceChopGridBox_{};
    QSlider* referenceInfluenceSlider_{};
    QLabel* referenceInfluenceValue_{};
    QLabel* referenceAnalysisLabel_{};
    QPushButton* analyzeReferenceButton_{};
    QPushButton* applyReferenceButton_{};
    QLabel* sourceMixValue_{};
    QPushButton* generateButton_{};
    QPushButton* cancelButton_{};
    QPushButton* openFolderButton_{};
    QProgressBar* progress_{};
    QLabel* statusLabel_{};
    QLabel* summaryLabel_{};
    QLabel* beatIndicator_{};
    QTabWidget* tabs_{};
    int dawTabIndex_{-1};
    int workstationTabIndex_{-1};
    QLabel* inspectorStyle_{};
    QLabel* inspectorTarget_{};
    QLabel* inspectorTempo_{};
    QLabel* inspectorFormat_{};
    QLabel* inspectorOutput_{};
    ventu::ui_motion::DraperyBanner* draperyBanner_{};
    QTimer* beatTimer_{};
    ventu::ui_motion::Preferences motionPreferences_{};
    int interfaceFontSize_{14};
    QListWidget* filesList_{};
    QPlainTextEdit* log_{};
    ventu::PluginManager pluginManager_;
    std::thread worker_;
    std::atomic_bool cancelRequested_{false};
    std::optional<ventu::Parameters> presetA_;
    std::optional<ventu::Parameters> presetB_;
    std::optional<ventu::MusicReferenceProfile> referenceProfile_;
    bool presetShowsA_{true};
    QString lastOutputDirectory_;
    QUndoStack* undoStack_{};
};
