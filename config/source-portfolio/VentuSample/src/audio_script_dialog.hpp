#pragma once

#include <QDialog>
#include <thread>

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

class AudioScriptDialog final : public QDialog {
public:
    explicit AudioScriptDialog(QWidget* parent = nullptr);
    ~AudioScriptDialog() override;

private:
    void openScript();
    void saveScript();
    void chooseInput();
    void chooseOutput();
    void compileScript();
    void executeScript();
    void setBusy(bool busy);

    QPlainTextEdit* editor_{};
    QLineEdit* inputPath_{};
    QLineEdit* outputPath_{};
    QLabel* status_{};
    QPushButton* openButton_{};
    QPushButton* saveButton_{};
    QPushButton* compileButton_{};
    QPushButton* executeButton_{};
    QPushButton* inputButton_{};
    QPushButton* outputButton_{};
    std::thread worker_;
};
