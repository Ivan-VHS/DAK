#pragma once

#include "live_humanizer.hpp"

#include <QDialog>
#include <filesystem>
#include <thread>
#include <vector>

class QLabel;
class QListWidget;
class QPushButton;
class QDoubleSpinBox;

class LiveHumanizerDialog final : public QDialog {
public:
    explicit LiveHumanizerDialog(QWidget* parent = nullptr);
    ~LiveHumanizerDialog() override;

private:
    void showModuleDetails();
    void refreshRack();
    void loadInput();
    void addSelectedModule();
    void removeSelectedModule();
    void loadSelectedParameters();
    void updateSelectedParameters();
    void exportProcessed();
    void setBusy(bool busy);

    ventu::LiveHumanizerParameters parametersFromControls() const;
    void setParameterControls(const ventu::LiveHumanizerParameters& parameters);

    QListWidget* library_{};
    QListWidget* rackList_{};
    QLabel* description_{};
    QLabel* sourceLabel_{};
    QLabel* status_{};
    QDoubleSpinBox* p1_{};
    QDoubleSpinBox* p2_{};
    QDoubleSpinBox* p3_{};
    QDoubleSpinBox* p4_{};
    QDoubleSpinBox* p5_{};
    QPushButton* importButton_{};
    QPushButton* addButton_{};
    QPushButton* removeButton_{};
    QPushButton* renderButton_{};
    std::filesystem::path sourcePath_;
    ventu::AudioSuiteBuffer sourceBuffer_;
    std::vector<ventu::LiveHumanizerChainItem> rack_;
    std::thread worker_;
};
