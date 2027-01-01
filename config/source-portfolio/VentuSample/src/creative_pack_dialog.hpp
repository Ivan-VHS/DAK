#pragma once

#include <QDialog>

#include <thread>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;
class QLabel;
class QSpinBox;

class CreativePackDialog final : public QDialog {
    Q_OBJECT
public:
    explicit CreativePackDialog(QWidget* parent = nullptr);
    ~CreativePackDialog() override;

private:
    void chooseReference();
    void chooseOutput();
    void updateModeControls();
    void generate();

    QLineEdit* packName_{};
    QComboBox* domain_{};
    QComboBox* mode_{};
    QComboBox* style_{};
    QComboBox* scale_{};
    QComboBox* key_{};
    QComboBox* timbre_{};
    QComboBox* sampleRate_{};
    QSpinBox* bpm_{};
    QSpinBox* bars_{};
    QSpinBox* variations_{};
    QSpinBox* seed_{};
    QLineEdit* referencePath_{};
    QLineEdit* outputPath_{};
    QCheckBox* includeMusic_{};
    QCheckBox* includeStems_{};
    QCheckBox* includeMidi_{};
    QCheckBox* includeOneShots_{};
    QCheckBox* includeCineForge_{};
    QPushButton* generateButton_{};
    QPushButton* closeButton_{};
    QLabel* status_{};
    std::thread worker_;
};
