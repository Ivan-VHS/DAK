#pragma once

#include "sound_completion.hpp"

#include <QDialog>

#include <filesystem>
#include <optional>

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;

class SoundCompletionDialog final : public QDialog {
public:
    explicit SoundCompletionDialog(QWidget* parent = nullptr);

private:
    ventu::SoundCompletionProfile selectedProfile() const;
    void loadSource();
    void previewPlan();
    void applyAndExport();

    QComboBox* target_{};
    QLabel* sourceLabel_{};
    QLabel* status_{};
    QPlainTextEdit* report_{};
    QPushButton* analyzeButton_{};
    QPushButton* applyButton_{};
    std::filesystem::path sourcePath_;
    ventu::AudioBuffer sourceAudio_;
    std::optional<ventu::SoundCompletionPlan> plan_;
};
