#pragma once

#include "audio_suite.hpp"
#include "sample_workbench.hpp"

#include <QDialog>

#include <filesystem>
#include <thread>

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QLineEdit;
class QPushButton;
class QSlider;
class QSpinBox;

class SampleWorkbenchDialog final : public QDialog {
public:
    explicit SampleWorkbenchDialog(QWidget* parent = nullptr);
    ~SampleWorkbenchDialog() override;

private:
    void loadSource();
    void analyzeSource();
    void buildMap();
    void renderAndExport();
    void setBusy(bool busy);
    void showAnalysis(const ventu::sample_workbench::AnalysisReport& report);
    ventu::sample_workbench::ChopOptions chopOptions() const;
    ventu::sample_workbench::RenderOptions renderOptions() const;

    QLineEdit* sourcePathEdit_{};
    QLabel* sourceSummary_{};
    QLabel* analysisSummary_{};
    QLabel* status_{};
    QListWidget* chopList_{};
    QPushButton* importButton_{};
    QPushButton* analyzeButton_{};
    QPushButton* chopButton_{};
    QPushButton* renderButton_{};
    QComboBox* modeBox_{};
    QComboBox* gridBox_{};
    QComboBox* gateDivisionBox_{};
    QSpinBox* bpmSpin_{};
    QSpinBox* barsSpin_{};
    QSpinBox* maxSlicesSpin_{};
    QSpinBox* microMsSpin_{};
    QSpinBox* pitchSpin_{};
    QSpinBox* swingSpin_{};
    QSpinBox* highPassSpin_{};
    QSpinBox* monoBelowSpin_{};
    QSpinBox* attackSpin_{};
    QSpinBox* releaseSpin_{};
    QSpinBox* gateOpenSpin_{};
    QSpinBox* tapeStopSpin_{};
    QSpinBox* halfSpeedSpin_{};
    QSpinBox* headroomSpin_{};
    QSlider* sensitivitySlider_{};
    QCheckBox* gateCheck_{};
    QCheckBox* headroomCheck_{};

    std::filesystem::path sourcePath_;
    ventu::AudioSuiteBuffer sourceBuffer_;
    ventu::sample_workbench::ChopMap chopMap_;
    std::thread worker_;
};
