#pragma once

#include "audio_workstation.hpp"

#include <QWidget>
#include <array>
#include <filesystem>
#include <thread>
#include <vector>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

class AudioWorkstationDialog final : public QWidget {
public:
    explicit AudioWorkstationDialog(QWidget* parent = nullptr);
    ~AudioWorkstationDialog() override;

private:
    void filterCatalog();
    void showSelectedModule();
    void refreshRack();
    void loadSelectedParameters();
    void updateSelectedParameters();
    void importAudio();
    void addSelectedModule();
    void removeSelectedModule();
    void savePreset();
    void loadPreset();
    void renderExport();
    void setBusy(bool busy);

    void setControls(const ventu::AudioWorkstationModuleDescriptor& module,
                     const std::array<double, 5>& parameters);
    std::array<double, 5> parametersFromControls() const;

    QLineEdit* search_{};
    QComboBox* engineFilter_{};
    QListWidget* library_{};
    QListWidget* rackList_{};
    QLabel* description_{};
    QLabel* sourceLabel_{};
    QLabel* status_{};
    std::array<QDoubleSpinBox*, 5> controls_{};
    std::array<QLabel*, 5> controlLabels_{};
    QCheckBox* stochastic_{};
    QCheckBox* living_{};
    QCheckBox* mastering_{};
    QPushButton* importButton_{};
    QPushButton* addButton_{};
    QPushButton* removeButton_{};
    QPushButton* renderButton_{};
    std::vector<ventu::AudioWorkstationStep> rack_;
    ventu::AudioBuffer source_;
    std::thread worker_;
    bool loadingControls_{false};
};

