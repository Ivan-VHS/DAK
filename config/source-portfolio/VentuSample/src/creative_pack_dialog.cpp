#include "creative_pack_dialog.hpp"

#include "creative_pack.hpp"

#include <QByteArray>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMetaObject>
#include <QPushButton>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <exception>
#include <filesystem>

namespace {
std::filesystem::path pathFromQString(const QString& value) {
#ifdef _WIN32
    return std::filesystem::path(value.toStdWString());
#else
    const QByteArray bytes = value.toUtf8();
    return std::filesystem::u8path(
        std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())));
#endif
}

QString pathToQString(const std::filesystem::path& value) {
#ifdef _WIN32
    return QString::fromStdWString(value.wstring());
#else
    const auto text = value.u8string();
    return QString::fromUtf8(reinterpret_cast<const char*>(text.data()),
                             static_cast<qsizetype>(text.size()));
#endif
}

QStringList styleNames() {
    return {"Boom Bap", "East Coast", "Harlem Dip-Trap", "G-Unit", "Modern Trap",
            "Atlanta Trap", "UK Drill", "UK Grime", "Memphis", "Jazz Rap", "G-Funk",
            "Boom Trap", "Cripple Trill", "Billionaire Golden Era"};
}

QStringList scaleNames() {
    return {"Natural Minor", "Harmonic Minor", "Dorian", "Phrygian", "Major",
            "Minor Pentatonic"};
}

QStringList keyNames() {
    return {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
}
}

CreativePackDialog::CreativePackDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("VentuSample — Creative Pack Foundry");
    setMinimumSize(680, 700);
    resize(780, 800);

    auto* root = new QVBoxLayout(this);
    auto* title = new QLabel("CREATIVE PACK FOUNDRY");
    title->setStyleSheet("font-size:21px;font-weight:800;letter-spacing:1px;");
    auto* description = new QLabel(
        "Пакеты для игр, ОС и приложений: музыка, stems, MIDI, one-shots и интерфейсные / игровые SFX. "
        "Генерация локальная, с воспроизводимым seed и манифестом.");
    description->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(description);

    auto* form = new QFormLayout();
    packName_ = new QLineEdit("Ventu Creative Pack");
    packName_->setMaxLength(120);
    domain_ = new QComboBox();
    domain_->addItem("Игра / Game", static_cast<int>(ventu::CineForgeDomain::Game));
    domain_->addItem("Операционная система / OS", static_cast<int>(ventu::CineForgeDomain::OperatingSystem));
    domain_->addItem("Приложение / Application", static_cast<int>(ventu::CineForgeDomain::Application));
    mode_ = new QComboBox();
    mode_->addItem("По заданным параметрам", static_cast<int>(ventu::CreativePackMode::Parameters));
    mode_->addItem("Случайная генерация", static_cast<int>(ventu::CreativePackMode::Random));
    mode_->addItem("По аудиореференсу", static_cast<int>(ventu::CreativePackMode::Reference));

    style_ = new QComboBox();
    style_->addItems(styleNames());
    style_->setCurrentIndex(1);
    bpm_ = new QSpinBox();
    bpm_->setRange(60, 190);
    bpm_->setValue(93);
    key_ = new QComboBox();
    key_->addItems(keyNames());
    scale_ = new QComboBox();
    scale_->addItems(scaleNames());
    timbre_ = new QComboBox();
    timbre_->addItems({"Keys", "Bell", "Pluck", "Organ", "Brass", "Strings"});
    bars_ = new QSpinBox();
    bars_->setRange(1, 16);
    bars_->setValue(4);
    variations_ = new QSpinBox();
    variations_->setRange(1, 16);
    variations_->setValue(4);
    seed_ = new QSpinBox();
    seed_->setRange(0, 2147483647);
    seed_->setValue(0);
    sampleRate_ = new QComboBox();
    sampleRate_->addItems({"44100", "48000", "96000"});
    sampleRate_->setCurrentText("48000");

    form->addRow("НАЗВАНИЕ ПАКА", packName_);
    form->addRow("ЦЕЛЕВОЙ ПРОДУКТ", domain_);
    form->addRow("СПОСОБ ГЕНЕРАЦИИ", mode_);
    form->addRow("ЖАНР / СТИЛЬ", style_);
    form->addRow("ТЕМП", bpm_);
    form->addRow("ТОНАЛЬНОСТЬ", key_);
    form->addRow("ЛАД", scale_);
    form->addRow("ТЕМБР", timbre_);
    form->addRow("ДЛИНА", bars_);
    form->addRow("МУЗЫКАЛЬНЫЕ ВАРИАЦИИ", variations_);
    form->addRow("SEED (0 = случайный)", seed_);
    form->addRow("ЧАСТОТА ДИСКРЕТИЗАЦИИ", sampleRate_);
    root->addLayout(form);

    auto* referenceRow = new QHBoxLayout();
    referencePath_ = new QLineEdit();
    referencePath_->setPlaceholderText("Референс: PCM16 WAV, mono/stereo");
    auto* referenceBrowse = new QPushButton("Выбрать WAV…");
    referenceRow->addWidget(referencePath_, 1);
    referenceRow->addWidget(referenceBrowse);
    root->addLayout(referenceRow);

    auto* outputRow = new QHBoxLayout();
    outputPath_ = new QLineEdit();
    outputPath_->setPlaceholderText("Корневая папка, где будет создан новый пак");
    auto* outputBrowse = new QPushButton("Папка…");
    outputRow->addWidget(outputPath_, 1);
    outputRow->addWidget(outputBrowse);
    root->addLayout(outputRow);

    auto* assets = new QVBoxLayout();
    includeMusic_ = new QCheckBox("Музыкальные лупы и вариации");
    includeMusic_->setChecked(true);
    includeStems_ = new QCheckBox("Раздельные stems: Drums / Bass / Melody");
    includeStems_->setChecked(true);
    includeMidi_ = new QCheckBox("MIDI из тех же нотных событий");
    includeMidi_->setChecked(true);
    includeOneShots_ = new QCheckBox("Музыкальные one-shot: kick / snare / hat / clap / perc / bass / pluck");
    includeOneShots_->setChecked(true);
    includeCineForge_ = new QCheckBox("Полный доменный SFX-набор CineForge: 12 категорий × Dry/Wet/Attack/Body/Tail");
    includeCineForge_->setChecked(true);
    for (auto* check : {includeMusic_, includeStems_, includeMidi_, includeOneShots_, includeCineForge_})
        assets->addWidget(check);
    root->addWidget(new QLabel("СОСТАВ ПАКЕТА"));
    root->addLayout(assets);

    auto* note = new QLabel(
        "Референс используется для оценки темпа, тонального центра, спектрального баланса и плотности транзиентов. "
        "По нему создаётся новая композиция; исходная запись не переписывается. "
        "Текущий renderer — процедурный офлайн-генератор, а не нейросетевой text-to-audio.");
    note->setWordWrap(true);
    note->setStyleSheet("padding:10px;border:1px solid palette(mid);border-radius:6px;");
    root->addWidget(note);

    status_ = new QLabel("Готово. Существующие папки пакетов не перезаписываются.");
    status_->setWordWrap(true);
    root->addWidget(status_);

    auto* actions = new QHBoxLayout();
    generateButton_ = new QPushButton("СОЗДАТЬ ПОЛНЫЙ ПАКЕТ");
    generateButton_->setMinimumHeight(44);
    generateButton_->setStyleSheet("font-weight:800;padding:9px;");
    closeButton_ = new QPushButton("Закрыть");
    actions->addStretch();
    actions->addWidget(generateButton_);
    actions->addWidget(closeButton_);
    root->addLayout(actions);

    connect(referenceBrowse, &QPushButton::clicked, this, [this] { chooseReference(); });
    connect(outputBrowse, &QPushButton::clicked, this, [this] { chooseOutput(); });
    connect(mode_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int) { updateModeControls(); });
    connect(generateButton_, &QPushButton::clicked, this, [this] { generate(); });
    connect(closeButton_, &QPushButton::clicked, this, &QDialog::accept);
    updateModeControls();
}

CreativePackDialog::~CreativePackDialog() {
    if (worker_.joinable()) worker_.join();
}

void CreativePackDialog::chooseReference() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Выбрать аудиореференс", referencePath_->text(),
        "PCM16 WAV (*.wav *.WAV)");
    if (!path.isEmpty()) referencePath_->setText(path);
}

void CreativePackDialog::chooseOutput() {
    const QString path = QFileDialog::getExistingDirectory(
        this, "Папка экспорта", outputPath_->text());
    if (!path.isEmpty()) outputPath_->setText(path);
}

void CreativePackDialog::updateModeControls() {
    const bool referenceMode = mode_->currentData().toInt() ==
        static_cast<int>(ventu::CreativePackMode::Reference);
    referencePath_->setEnabled(referenceMode);
    style_->setEnabled(!referenceMode && mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
    bpm_->setEnabled(!referenceMode && mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
    key_->setEnabled(!referenceMode && mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
    scale_->setEnabled(!referenceMode && mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
    timbre_->setEnabled(mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
}

void CreativePackDialog::generate() {
    if (worker_.joinable()) worker_.join();
    if (outputPath_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Creative Pack Foundry", "Выбери папку для экспорта.");
        return;
    }
    const auto selectedMode = static_cast<ventu::CreativePackMode>(
        mode_->currentData().toInt());
    if (selectedMode == ventu::CreativePackMode::Reference &&
        referencePath_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Creative Pack Foundry", "Выбери PCM16 WAV-референс.");
        return;
    }

    ventu::CreativePackSettings settings;
    const QByteArray nameBytes = packName_->text().trimmed().toUtf8();
    settings.packName.assign(nameBytes.constData(), static_cast<std::size_t>(nameBytes.size()));
    settings.domain = static_cast<ventu::CineForgeDomain>(domain_->currentData().toInt());
    settings.mode = selectedMode;
    settings.music.style = static_cast<ventu::Style>(style_->currentIndex());
    settings.music.target = ventu::Target::FullLoop;
    settings.music.bpm = bpm_->value();
    settings.music.rootNote = key_->currentIndex();
    settings.music.scale = static_cast<ventu::Scale>(scale_->currentIndex());
    settings.music.timbre = static_cast<ventu::Timbre>(timbre_->currentIndex());
    settings.music.bars = bars_->value();
    settings.musicVariations = variations_->value();
    settings.music.sampleRate = sampleRate_->currentText().toInt();
    settings.music.lowPassHz = std::min(18000, static_cast<int>(settings.music.sampleRate * 0.45));
    settings.music.seed = seed_->value();
    settings.seed = static_cast<std::uint32_t>(seed_->value());
    settings.includeMusic = includeMusic_->isChecked();
    settings.includeStems = includeStems_->isChecked();
    settings.includeMidi = includeMidi_->isChecked();
    settings.includeOneShots = includeOneShots_->isChecked();
    settings.includeCineForge = includeCineForge_->isChecked();
    settings.referencePath = pathFromQString(referencePath_->text().trimmed());
    settings.outputDirectory = pathFromQString(outputPath_->text().trimmed());

    generateButton_->setEnabled(false);
    closeButton_->setEnabled(false);
    status_->setText("Офлайн-рендеринг выполняется в рабочем потоке…");

    worker_ = std::thread([this, settings] {
        ventu::CreativePackResult result;
        try {
            ventu::generateCreativePack(settings, result);
        } catch (const std::exception& exception) {
            result.error = std::string("Необработанная ошибка генерации: ") + exception.what();
        } catch (...) {
            result.error = "Неизвестная ошибка генерации пакета.";
        }
        QMetaObject::invokeMethod(this, [this, result = std::move(result)] {
            if (worker_.joinable()) worker_.join();
            generateButton_->setEnabled(true);
            closeButton_->setEnabled(true);
            if (!result.success) {
                status_->setText("Пакет не завершён: " + QString::fromStdString(result.error));
                QMessageBox::critical(this, "Creative Pack Foundry",
                                      QString::fromStdString(result.error));
                return;
            }
            status_->setText(QString("ГОТОВО · %1 файлов · seed %2 · %3")
                .arg(static_cast<qulonglong>(result.files.size()))
                .arg(result.seed)
                .arg(pathToQString(result.packDirectory)));
            QString details = QString("Пакет создан.\n\nПапка: %1\nManifest: %2")
                .arg(pathToQString(result.packDirectory),
                     pathToQString(result.manifestPath));
            if (result.referenceAnalyzed) {
                details += QString("\n\nРеференс: %1 BPM · tempo %2 · key %3 · swing %4%%")
                    .arg(result.reference.estimatedBpm)
                    .arg(result.reference.tempoConfidence, 0, 'f', 2)
                    .arg(QString::number(result.reference.rootNote))
                    .arg(result.reference.recommendedSwingPercent);
            }
            QMessageBox::information(this, "Creative Pack Foundry", details);
        }, Qt::QueuedConnection);
    });
}
