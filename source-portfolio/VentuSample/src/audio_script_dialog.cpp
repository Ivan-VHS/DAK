#include "audio_script_dialog.hpp"

#include "audio_script.hpp"
#include "generator.hpp"

#include <QByteArray>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMetaObject>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStringList>
#include <QSaveFile>
#include <QVBoxLayout>

#include <exception>
#include <filesystem>
#include <string>
#include <utility>

namespace {
std::filesystem::path pathFromQString(const QString& value) {
#ifdef _WIN32
    return std::filesystem::path(value.toStdWString());
#else
    const QByteArray bytes = value.toUtf8();
    return std::filesystem::u8path(bytes.constData());
#endif
}

const QString kStarterScript = QStringLiteral(
    "audio \"Ventu offline chain\" {\n"
    "    chain {\n"
    "        plugin \"strange-quark\" {\n"
    "            amount = 0.62;\n"
    "            tone = 0.78;\n"
    "            rate = 0.24;\n"
    "            mix = 0.71;\n"
    "        }\n"
    "        plugin \"coherence-meter\" {\n"
    "        }\n"
    "    }\n"
    "}\n");
}

AudioScriptDialog::AudioScriptDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("Ventu Audio Script · Offline Workbench"));
    resize(1080, 760);
    setMinimumSize(820, 580);

    auto* root = new QVBoxLayout(this);
    auto* heading = new QLabel(QStringLiteral("VENTU AUDIO SCRIPT  /  .VAS"), this);
    heading->setStyleSheet(QStringLiteral("font-size:19px;font-weight:800;letter-spacing:1px;"));
    auto* subtitle = new QLabel(
        QStringLiteral("Bounded source → compile diagnostics → transactional offline DSP → WAV render"),
        this);
    subtitle->setWordWrap(true);
    subtitle->setStyleSheet(QStringLiteral("color:#6b91c7;"));
    root->addWidget(heading);
    root->addWidget(subtitle);

    auto* scriptActions = new QHBoxLayout();
    openButton_ = new QPushButton(QStringLiteral("Открыть .vas…"), this);
    saveButton_ = new QPushButton(QStringLiteral("Сохранить .vas…"), this);
    compileButton_ = new QPushButton(QStringLiteral("Проверить сценарий"), this);
    scriptActions->addWidget(openButton_);
    scriptActions->addWidget(saveButton_);
    scriptActions->addStretch();
    scriptActions->addWidget(compileButton_);
    root->addLayout(scriptActions);

    editor_ = new QPlainTextEdit(this);
    editor_->setPlainText(kStarterScript);
    editor_->setLineWrapMode(QPlainTextEdit::NoWrap);
    editor_->setTabStopDistance(4.0 * fontMetrics().horizontalAdvance(QLatin1Char(' ')));
    editor_->setAccessibleName(QStringLiteral("Ventu Audio Script source editor"));
    editor_->setPlaceholderText(QStringLiteral("Введите ограниченный .vas сценарий…"));
    root->addWidget(editor_, 1);

    auto* inputRow = new QHBoxLayout();
    inputPath_ = new QLineEdit(this);
    inputPath_->setPlaceholderText(QStringLiteral("Входной PCM WAV для офлайн-обработки"));
    inputPath_->setAccessibleName(QStringLiteral("Входной WAV"));
    inputButton_ = new QPushButton(QStringLiteral("Выбрать WAV…"), this);
    inputRow->addWidget(inputPath_, 1);
    inputRow->addWidget(inputButton_);
    root->addLayout(inputRow);

    auto* outputRow = new QHBoxLayout();
    outputPath_ = new QLineEdit(this);
    outputPath_->setPlaceholderText(QStringLiteral("Куда записать обработанный WAV"));
    outputPath_->setAccessibleName(QStringLiteral("Выходной WAV"));
    outputButton_ = new QPushButton(QStringLiteral("Путь экспорта…"), this);
    executeButton_ = new QPushButton(QStringLiteral("ВЫПОЛНИТЬ И ЭКСПОРТИРОВАТЬ"), this);
    executeButton_->setStyleSheet(QStringLiteral("font-weight:800;background:#174ea6;color:white;padding:9px;"));
    outputRow->addWidget(outputPath_, 1);
    outputRow->addWidget(outputButton_);
    outputRow->addWidget(executeButton_);
    root->addLayout(outputRow);

    status_ = new QLabel(
        QStringLiteral("Готово. Сценарии ограничены 64 KiB исходника, 4096 токенами и 133 DSP-шагами. "
                       "Обработка выполняется офлайн; исходный файл не перезаписывается."),
        this);
    status_->setWordWrap(true);
    status_->setMinimumHeight(42);
    root->addWidget(status_);

    connect(openButton_, &QPushButton::clicked, this, [this] { openScript(); });
    connect(saveButton_, &QPushButton::clicked, this, [this] { saveScript(); });
    connect(inputButton_, &QPushButton::clicked, this, [this] { chooseInput(); });
    connect(outputButton_, &QPushButton::clicked, this, [this] { chooseOutput(); });
    connect(compileButton_, &QPushButton::clicked, this, [this] { compileScript(); });
    connect(executeButton_, &QPushButton::clicked, this, [this] { executeScript(); });
}

AudioScriptDialog::~AudioScriptDialog() {
    if (worker_.joinable()) worker_.join();
}

void AudioScriptDialog::openScript() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Открыть Ventu Audio Script"),
        {}, QStringLiteral("Ventu Audio Script (*.vas);;Все файлы (*.*)"));
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, windowTitle(), file.errorString());
        return;
    }
    if (file.size() > static_cast<qint64>(ventu::kAudioScriptMaxSourceBytes)) {
        QMessageBox::warning(this, windowTitle(),
            QStringLiteral("Исходник превышает установленный лимит 64 KiB."));
        return;
    }
    const QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        QMessageBox::warning(this, windowTitle(), file.errorString());
        return;
    }
    editor_->setPlainText(QString::fromUtf8(bytes));
    status_->setText(QStringLiteral("Открыт сценарий: %1").arg(path));
}

void AudioScriptDialog::saveScript() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Сохранить Ventu Audio Script"),
        {}, QStringLiteral("Ventu Audio Script (*.vas);;Все файлы (*.*)"));
    if (path.isEmpty()) return;

    QString destination = path;
    if (!destination.endsWith(QStringLiteral(".vas"), Qt::CaseInsensitive)) {
        destination += QStringLiteral(".vas");
    }
    QSaveFile file(destination);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, windowTitle(), file.errorString());
        return;
    }
    const QByteArray bytes = editor_->toPlainText().toUtf8();
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        QMessageBox::warning(this, windowTitle(),
            file.errorString().isEmpty()
                ? QStringLiteral("Не удалось атомарно сохранить сценарий.")
                : file.errorString());
        return;
    }
    status_->setText(QStringLiteral("Сценарий сохранён: %1").arg(destination));
}

void AudioScriptDialog::chooseInput() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Выбрать WAV-источник"), {},
        QStringLiteral("WAV audio (*.wav);;Все файлы (*.*)"));
    if (!path.isEmpty()) inputPath_->setText(path);
}

void AudioScriptDialog::chooseOutput() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Экспорт обработанного WAV"), {},
        QStringLiteral("WAV audio (*.wav)"));
    if (path.isEmpty()) return;
    outputPath_->setText(path.endsWith(QStringLiteral(".wav"), Qt::CaseInsensitive)
        ? path : path + QStringLiteral(".wav"));
}

void AudioScriptDialog::compileScript() {
    const QByteArray utf8 = editor_->toPlainText().toUtf8();
    const std::string source(utf8.constData(), static_cast<std::size_t>(utf8.size()));
    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    if (!ventu::compileAudioScript(source, program, diagnostic)) {
        status_->setText(QStringLiteral("ОШИБКА %1 · строка %2, колонка %3 · %4")
            .arg(QString::fromStdString(diagnostic.code))
            .arg(static_cast<qulonglong>(diagnostic.line))
            .arg(static_cast<qulonglong>(diagnostic.column))
            .arg(QString::fromStdString(diagnostic.message)));
        return;
    }

    QStringList steps;
    for (const auto& step : program.chain) {
        steps.push_back(QString::fromStdString(step.pluginId));
    }
    status_->setText(QStringLiteral("VAS COMPILE PASS · %1 · %2 шагов: %3")
        .arg(QString::fromStdString(program.name))
        .arg(static_cast<qulonglong>(program.chain.size()))
        .arg(steps.join(QStringLiteral(" → "))));
}

void AudioScriptDialog::executeScript() {
    const QString input = inputPath_->text().trimmed();
    const QString output = outputPath_->text().trimmed();
    if (input.isEmpty() || output.isEmpty()) {
        status_->setText(QStringLiteral("Укажите входной WAV и отдельный путь выходного WAV."));
        return;
    }
    if (input.compare(output, Qt::CaseInsensitive) == 0) {
        status_->setText(QStringLiteral("Входной и выходной пути должны различаться: исходник защищён от перезаписи."));
        return;
    }

    if (worker_.joinable()) worker_.join();
    const QByteArray utf8 = editor_->toPlainText().toUtf8();
    const std::string source(utf8.constData(), static_cast<std::size_t>(utf8.size()));
    const auto inputPath = pathFromQString(input);
    const auto outputPath = pathFromQString(output);
    setBusy(true);
    status_->setText(QStringLiteral("Выполняется ограниченная офлайн-обработка…"));

    try {
        worker_ = std::thread([this, source, inputPath, outputPath, output] {
            bool success = false;
            QString result;
            try {
                ventu::AudioScriptProgram program;
                ventu::AudioScriptDiagnostic diagnostic;
                if (!ventu::compileAudioScript(source, program, diagnostic)) {
                    result = QStringLiteral("ОШИБКА %1 · строка %2, колонка %3 · %4")
                        .arg(QString::fromStdString(diagnostic.code))
                        .arg(static_cast<qulonglong>(diagnostic.line))
                        .arg(static_cast<qulonglong>(diagnostic.column))
                        .arg(QString::fromStdString(diagnostic.message));
                } else {
                    std::string error;
                    auto audio = ventu::loadWave(inputPath, error);
                    if (!error.empty() || audio.samples.empty()) {
                        const std::string loadError = error.empty()
                            ? std::string("empty audio buffer") : error;
                        result = QStringLiteral("Не удалось загрузить WAV: %1")
                            .arg(QString::fromStdString(loadError));
                    } else {
                        const auto report = ventu::executeAudioScript(program, audio);
                        if (!report.success) {
                            result = QStringLiteral("DSP chain отклонён: %1")
                                .arg(QString::fromStdString(report.message));
                        } else if (!ventu::writeWave(outputPath, audio, error)) {
                            result = QStringLiteral("Не удалось записать WAV: %1")
                                .arg(QString::fromStdString(error));
                        } else {
                            const auto stats = ventu::measure(audio);
                            result = QStringLiteral(
                                "RENDER PASS · %1 · шагов: %2 · %3 Hz · %4 канал(а) · peak %5 · RMS %6\n%7")
                                .arg(QString::fromStdString(program.name))
                                .arg(static_cast<qulonglong>(report.completedSteps))
                                .arg(audio.sampleRate)
                                .arg(audio.channels)
                                .arg(stats.peak, 0, 'f', 5)
                                .arg(stats.rms, 0, 'f', 5)
                                .arg(output);
                            success = true;
                        }
                    }
                }
            } catch (const std::exception& error) {
                result = QStringLiteral("Исключение офлайн-рендера: %1")
                    .arg(QString::fromUtf8(error.what()));
            }

            QMetaObject::invokeMethod(this, [this, success, result = std::move(result)] {
                status_->setText(result);
                status_->setStyleSheet(success
                    ? QStringLiteral("color:#167a44;font-weight:700;")
                    : QStringLiteral("color:#b3261e;font-weight:700;"));
                setBusy(false);
            }, Qt::QueuedConnection);
        });
    } catch (const std::exception& error) {
        setBusy(false);
        status_->setText(QStringLiteral("Не удалось запустить рабочий поток: %1")
            .arg(QString::fromUtf8(error.what())));
    }
}

void AudioScriptDialog::setBusy(bool busy) {
    editor_->setEnabled(!busy);
    openButton_->setEnabled(!busy);
    saveButton_->setEnabled(!busy);
    compileButton_->setEnabled(!busy);
    executeButton_->setEnabled(!busy);
    inputPath_->setEnabled(!busy);
    outputPath_->setEnabled(!busy);
    inputButton_->setEnabled(!busy);
    outputButton_->setEnabled(!busy);
}
