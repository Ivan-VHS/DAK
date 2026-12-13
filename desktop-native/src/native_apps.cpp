#include <QAbstractItemView>
#include "native_apps.hpp"
#include "native_hardware_panels.hpp"
#include "file_workbench.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonObject>
#include <QSaveFile>
#include <QRegularExpression>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QInputDialog>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimer>
#include <QTreeView>
#include <QVBoxLayout>

namespace {
QString appDataDirectory()
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(path);
    return path;
}

QDialog *makeDialog(const QString &title, QWidget *parent)
{
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(title);
    dialog->resize(680, 460);
    return dialog;
}
}

void NativeApps::open(const QString &action, const QString &appId, const QString &appName, QWidget *parent)
{
    if (action == QStringLiteral("gaming-center")) {
        showGamingCenter(parent);
    } else if (action == QStringLiteral("virtual-machine-center")) {
        showVirtualMachineCenter(parent);
    } else if (action == QStringLiteral("system-overview") || action == QStringLiteral("security-status")
        || action == QStringLiteral("release-status") || action == QStringLiteral("performance-status")
        || action == QStringLiteral("app-catalog")) {
        showSystemOverview(parent);
    } else if (action == QStringLiteral("settings")) {
        showSettings(parent);
    } else if (action == QStringLiteral("file-manager")) {
        showFileManager(parent);
    } else if (action == QStringLiteral("executable-inspector")) {
        showExecutableInspector(parent);
    } else if (action == QStringLiteral("archive-inspector")) {
        showFileInspector(parent, false);
    } else if (action == QStringLiteral("file-verifier")) {
        showFileInspector(parent, true);
    } else if (action == QStringLiteral("notes")) {
        showNotes(appId, appName, parent);
    } else if (action == QStringLiteral("local-collection")) {
        showLocalCollection(appId, appName, parent);
    } else if (action == QStringLiteral("calculator")) {
        showCalculator(parent);
    } else if (action == QStringLiteral("clock")) {
        auto *dialog = makeDialog(QStringLiteral("DuckOS Clock"), parent);
        auto *layout = new QVBoxLayout(dialog);
        auto *time = new QLabel(dialog);
        time->setAlignment(Qt::AlignCenter);
        time->setStyleSheet(QStringLiteral("font-size:210px;font-weight:700;color:#ffd400;"));
        layout->addWidget(time);
        auto *timer = new QTimer(dialog);
        QObject::connect(timer, &QTimer::timeout, dialog, [time] {
            time->setText(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss\ndd MMMM yyyy")));
        });
        timer->start(1000);
        time->setText(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss\ndd MMMM yyyy")));
        dialog->show();
    } else if (action == QStringLiteral("rhythm-profile")) {
        showRhythmProfile(parent);
    } else if (action == QStringLiteral("hardware-monitor")
        || action == QStringLiteral("driver-manager")
        || action == QStringLiteral("gamepad-hardware")
        || action == QStringLiteral("audio-routing")
        || action == QStringLiteral("ai-inference")) {
        auto *dialog = makeDialog(appName, parent);
        dialog->resize(980, 680);
        auto *layout = new QVBoxLayout(dialog);
        QWidget *panel = createNativeHardwarePanel(action, dialog);
        if (panel == nullptr) {
            dialog->deleteLater();
            QMessageBox::warning(parent, appName,
                QStringLiteral("The native hardware panel could not be created."));
            return;
        }
        layout->addWidget(panel);
        dialog->show();
    } else {
        QMessageBox::information(parent, appName,
            QStringLiteral("%1 is present in the historical application catalogue, but its native application service has not been ported yet.\n\nThe native shell does not open a browser or pretend a prototype is a finished application.").arg(appName));
    }
}


void NativeApps::showLocalCollection(const QString &appId, const QString &title, QWidget *parent)
{
    static const QRegularExpression safeId(QStringLiteral("^[a-z0-9-]{1,64}$"));
    if (!safeId.match(appId).hasMatch()) {
        QMessageBox::warning(parent, QStringLiteral("DuckOS"), QStringLiteral("Invalid local application identifier."));
        return;
    }

    auto *dialog = makeDialog(title, parent);
    auto *layout = new QVBoxLayout(dialog);
    auto *list = new QListWidget(dialog);
    list->setSelectionMode(QAbstractItemView::SingleSelection);

    const QString fileName = QDir(appDataDirectory()).filePath(appId + QStringLiteral(".json"));
    QFile input(fileName);
    if (input.open(QIODevice::ReadOnly)) {
        if (input.size() > 1024 * 1024) {
            QMessageBox::warning(dialog, QStringLiteral("DuckOS"), QStringLiteral("Local collection is larger than the 1 MiB safety limit."));
        } else {
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(input.readAll(), &parseError);
            if (parseError.error == QJsonParseError::NoError && document.isArray()) {
                const QJsonArray entries = document.array();
                const qsizetype count = qMin<qsizetype>(entries.size(), 500);
                for (qsizetype index = 0; index < count; ++index) {
                    const QJsonValue entry = entries.at(index);
                    if (entry.isString() && entry.toString().size() <= 2000)
                        list->addItem(entry.toString());
                }
            } else {
                QMessageBox::warning(dialog, QStringLiteral("DuckOS"), QStringLiteral("Local data is invalid JSON and was not loaded."));
            }
        }
    }

    auto *editor = new QLineEdit(dialog);
    editor->setMaxLength(2000);
    editor->setPlaceholderText(QStringLiteral("Новая запись…"));
    auto *add = new QPushButton(QStringLiteral("Добавить"), dialog);
    auto *remove = new QPushButton(QStringLiteral("Удалить выбранное"), dialog);
    auto *save = new QPushButton(QStringLiteral("Сохранить"), dialog);

    const auto persist = [list, fileName, dialog] {
        if (list->count() > 500) {
            QMessageBox::warning(dialog, QStringLiteral("DuckOS"), QStringLiteral("Collection is limited to 500 entries."));
            return;
        }
        QJsonArray entries;
        for (int index = 0; index < list->count(); ++index)
            entries.append(list->item(index)->text());
        QSaveFile output(fileName);
        if (!output.open(QIODevice::WriteOnly)) {
            QMessageBox::warning(dialog, QStringLiteral("DuckOS"), output.errorString());
            return;
        }
        const QByteArray payload = QJsonDocument(entries).toJson(QJsonDocument::Compact);
        if (output.write(payload) != payload.size() || !output.commit()) {
            QMessageBox::warning(dialog, QStringLiteral("DuckOS"), output.errorString());
            return;
        }
        QMessageBox::information(dialog, QStringLiteral("DuckOS"), QStringLiteral("Сохранено локально."));
    };

    const auto addEntry = [editor, list, dialog] {
        const QString value = editor->text().trimmed();
        if (value.isEmpty()) return;
        if (list->count() >= 500) {
            QMessageBox::warning(dialog, QStringLiteral("DuckOS"), QStringLiteral("Collection is limited to 500 entries."));
            return;
        }
        list->addItem(value);
        editor->clear();
        list->setCurrentRow(list->count() - 1);
    };

    QObject::connect(add, &QPushButton::clicked, dialog, addEntry);
    QObject::connect(editor, &QLineEdit::returnPressed, dialog, addEntry);
    QObject::connect(remove, &QPushButton::clicked, dialog, [list] {
        delete list->takeItem(list->currentRow());
    });
    QObject::connect(save, &QPushButton::clicked, dialog, persist);

    auto *row = new QHBoxLayout;
    row->addWidget(editor, 1);
    row->addWidget(add);
    layout->addWidget(list, 1);
    layout->addLayout(row);
    layout->addWidget(remove);
    layout->addWidget(save);
    dialog->show();
}

void NativeApps::showNotes(const QString &appId, const QString &title, QWidget *parent)
{
    auto *dialog = makeDialog(title, parent);
    auto *layout = new QVBoxLayout(dialog);
    auto *editor = new QPlainTextEdit(dialog);
    editor->setPlaceholderText(QStringLiteral("Записи хранятся локально в профиле пользователя."));
    const QString fileName = QDir(appDataDirectory()).filePath(appId + QStringLiteral(".txt"));
    QFile file(fileName);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) editor->setPlainText(QString::fromUtf8(file.readAll()));
    layout->addWidget(editor);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Close, dialog);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, [editor, fileName, dialog] {
        QFile output(fileName);
        if (!output.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            QMessageBox::warning(dialog, QStringLiteral("DuckOS"), output.errorString());
            return;
        }
        output.write(editor->toPlainText().toUtf8());
        QMessageBox::information(dialog, QStringLiteral("DuckOS"), QStringLiteral("Сохранено локально."));
    });
    layout->addWidget(buttons);
    dialog->show();
}

void NativeApps::showSettings(QWidget *parent)
{
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
    auto *dialog = makeDialog(QStringLiteral("SetupUP · Native settings"), parent);
    auto *layout = new QVBoxLayout(dialog);
    auto *form = new QFormLayout;
    auto *accent = new QComboBox(dialog);
    accent->addItem(QStringLiteral("Imperial Gold"), QStringLiteral("#ffd400"));
    accent->addItem(QStringLiteral("Soft Gold"), QStringLiteral("#e7bd26"));
    accent->addItem(QStringLiteral("White"), QStringLiteral("#f3f3f3"));
    const int current = accent->findData(settings.value(QStringLiteral("appearance/accent"), QStringLiteral("#ffd400")));
    accent->setCurrentIndex(qMax(0, current));
    auto *reducedMotion = new QCheckBox(QStringLiteral("Уменьшить анимацию"), dialog);
    reducedMotion->setChecked(settings.value(QStringLiteral("appearance/reduced-motion"), false).toBool());
    form->addRow(QStringLiteral("Акцент оболочки"), accent);
    form->addRow(QStringLiteral("Доступность"), reducedMotion);
    layout->addLayout(form);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Close, dialog);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, [accent, reducedMotion, dialog] {
        QSettings output(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
        output.setValue(QStringLiteral("appearance/accent"), accent->currentData().toString());
        output.setValue(QStringLiteral("appearance/reduced-motion"), reducedMotion->isChecked());
        QMessageBox::information(dialog, QStringLiteral("SetupUP"), QStringLiteral("Настройки сохранены в профиле этого пользователя. Перезапусти оболочку, чтобы обновить акцент."));
    });
    layout->addWidget(buttons);
    dialog->show();
}

void NativeApps::showFileManager(QWidget *parent)
{
    DakFileWorkbench::show(parent);
}


void NativeApps::showExecutableInspector(QWidget *parent)
{
    const QString path = QFileDialog::getOpenFileName(parent,
        QStringLiteral("Выбрать PE или ELF для безопасной инспекции"), QDir::homePath());
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(parent, QStringLiteral("EXEdotEXE"), file.errorString());
        return;
    }
    if (file.size() < 20) {
        QMessageBox::information(parent, QStringLiteral("EXEdotEXE"), QStringLiteral("Файл слишком мал для PE/ELF заголовка."));
        return;
    }

    QByteArray header = file.read(64);
    QString format = QStringLiteral("Unknown");
    QString architecture = QStringLiteral("Unknown");
    QString bitness = QStringLiteral("Unknown");
    QString detail = QStringLiteral("No supported PE/ELF signature was found.");

    const auto byteAt = [](const QByteArray &bytes, qsizetype index) -> quint8 {
        return static_cast<quint8>(static_cast<unsigned char>(bytes.at(index)));
    };
    const auto little16 = [&byteAt](const QByteArray &bytes, qsizetype index) -> quint16 {
        return static_cast<quint16>(byteAt(bytes, index))
            | static_cast<quint16>(static_cast<quint16>(byteAt(bytes, index + 1)) << 8U);
    };

    if (header.size() >= 64 && header.startsWith("MZ")) {
        const quint32 peOffset = static_cast<quint32>(byteAt(header, 0x3c))
            | (static_cast<quint32>(byteAt(header, 0x3d)) << 8U)
            | (static_cast<quint32>(byteAt(header, 0x3e)) << 16U)
            | (static_cast<quint32>(byteAt(header, 0x3f)) << 24U);
        if (peOffset <= static_cast<quint64>(file.size()) - 6U
            && file.seek(static_cast<qint64>(peOffset))) {
            const QByteArray pe = file.read(6);
            if (pe.size() == 6 && pe.at(0) == 'P' && pe.at(1) == 'E' && pe.at(2) == 0 && pe.at(3) == 0) {
                format = QStringLiteral("PE");
                const quint16 machine = little16(pe, 4);
                switch (machine) {
                case 0x014c: architecture = QStringLiteral("x86"); bitness = QStringLiteral("32-bit"); break;
                case 0x8664: architecture = QStringLiteral("x86-64"); bitness = QStringLiteral("64-bit"); break;
                case 0xaa64: architecture = QStringLiteral("ARM64"); bitness = QStringLiteral("64-bit"); break;
                default: architecture = QStringLiteral("Unknown machine 0x%1").arg(machine, 4, 16, QLatin1Char('0')); break;
                }
                detail = QStringLiteral("PE/COFF machine header parsed. Imports, relocations, ABI and runtime support are not executed or inferred.");
            }
        }
    } else if (header.size() >= 20
        && static_cast<unsigned char>(header.at(0)) == 0x7f
        && header.mid(1, 3) == "ELF") {
        format = QStringLiteral("ELF");
        const quint8 elfClass = byteAt(header, 4);
        const quint8 data = byteAt(header, 5);
        bitness = elfClass == 1 ? QStringLiteral("32-bit") : elfClass == 2 ? QStringLiteral("64-bit") : QStringLiteral("Unknown");
        const quint16 machine = data == 1
            ? little16(header, 18)
            : data == 2
                ? static_cast<quint16>((static_cast<quint16>(byteAt(header, 18)) << 8U) | byteAt(header, 19))
                : 0;
        switch (machine) {
        case 3: architecture = QStringLiteral("x86"); break;
        case 62: architecture = QStringLiteral("x86-64"); break;
        case 40: architecture = QStringLiteral("ARM"); break;
        case 183: architecture = QStringLiteral("ARM64"); break;
        case 243: architecture = QStringLiteral("RISC-V"); break;
        default: architecture = QStringLiteral("Unknown machine %1").arg(machine); break;
        }
        detail = QStringLiteral("ELF identification and machine header parsed. No program headers are mapped and no code is executed.");
    }

    const QString message = QStringLiteral(
        "Файл: %1\\nРазмер: %2 байт\\nФормат: %3\\nРазрядность: %4\\nАрхитектура: %5\\n\\n%6\\n\\nФайл не запускался.")
        .arg(QFileInfo(path).fileName()).arg(file.size()).arg(format).arg(bitness).arg(architecture).arg(detail);
    QMessageBox::information(parent, QStringLiteral("EXEdotEXE · Read-only inspector"), message);
}

void NativeApps::showFileInspector(QWidget *parent, bool hashFile)
{
    const QString path = QFileDialog::getOpenFileName(parent,
        hashFile ? QStringLiteral("Выбрать файл для SHA-256") : QStringLiteral("Инспекция метаданных"),
        QDir::homePath());
    if (path.isEmpty()) return;
    const QFileInfo info(path);
    QString message = QStringLiteral("Файл: %1\nРазмер: %2 байт\nТип: %3\nИзменён: %4\nПуть: %5")
        .arg(info.fileName()).arg(info.size()).arg(info.suffix().isEmpty() ? QStringLiteral("unknown") : info.suffix())
        .arg(info.lastModified().toString(Qt::ISODate)).arg(info.absoluteFilePath());
    if (hashFile) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(parent, QStringLiteral("DuckOS"), file.errorString());
            return;
        }
        QCryptographicHash hash(QCryptographicHash::Sha256);
        while (!file.atEnd()) {
            const QByteArray chunk = file.read(1024 * 1024);
            if (chunk.isEmpty() && file.error() != QFileDevice::NoError) {
                QMessageBox::warning(parent, QStringLiteral("DuckOS"), file.errorString());
                return;
            }
            hash.addData(chunk);
        }
        message += QStringLiteral("\nSHA-256: %1").arg(QString::fromLatin1(hash.result().toHex()));
    }
    QMessageBox::information(parent, hashFile ? QStringLiteral("Proof · SHA-256") : QStringLiteral("Abriganza · File info"), message);
}

void NativeApps::showCalculator(QWidget *parent)
{
    auto *dialog = makeDialog(QStringLiteral("DuckOS Calculator"), parent);
    auto *layout = new QVBoxLayout(dialog);
    auto *form = new QFormLayout;
    auto *left = new QDoubleSpinBox(dialog);
    auto *right = new QDoubleSpinBox(dialog);
    left->setRange(-1.0e12, 1.0e12);
    right->setRange(-1.0e12, 1.0e12);
    left->setDecimals(6);
    right->setDecimals(6);
    auto *operation = new QComboBox(dialog);
    operation->addItems({QStringLiteral("+"), QStringLiteral("−"), QStringLiteral("×"), QStringLiteral("÷")});
    auto *result = new QLabel(QStringLiteral("0"), dialog);
    result->setStyleSheet(QStringLiteral("font-size:130px;font-weight:700;color:#ffd400;"));
    form->addRow(QStringLiteral("Первое число"), left);
    form->addRow(QStringLiteral("Действие"), operation);
    form->addRow(QStringLiteral("Второе число"), right);
    layout->addLayout(form);
    layout->addWidget(result);
    const auto calculate = [left, right, operation, result] {
        const double a = left->value();
        const double b = right->value();
        const int op = operation->currentIndex();
        if (op == 3 && qFuzzyIsNull(b)) {
            result->setText(QStringLiteral("Деление на ноль"));
            return;
        }
        double value = 0.0;
        if (op == 0) value = a + b;
        else if (op == 1) value = a - b;
        else if (op == 2) value = a * b;
        else value = a / b;
        result->setText(QString::number(value, 'g', 12));
    };
    QObject::connect(left, &QDoubleSpinBox::valueChanged, dialog, calculate);
    QObject::connect(right, &QDoubleSpinBox::valueChanged, dialog, calculate);
    QObject::connect(operation, qOverload<int>(&QComboBox::currentIndexChanged), dialog, calculate);
    dialog->show();
}

void NativeApps::showSystemOverview(QWidget *parent)
{
    auto *dialog = makeDialog(QStringLiteral("Sestem · DuckOS status"), parent);
    auto *layout = new QVBoxLayout(dialog);
    auto *text = new QLabel(dialog);
    text->setWordWrap(true);
    text->setText(QStringLiteral(
        "<b>DuckOS Native Desktop</b><br>"
        "Mora is running as a native Qt Widgets application. No browser engine or WebView is loaded.<br><br>"
        "<b>Host:</b> %1<br><b>Architecture:</b> %2<br><b>Qt:</b> %3<br>"
        "<b>Kernel:</b> Stage 1 boot foundation; current kernel halts after the DUCKOS_BOOT_OK marker.<br>"
        "<b>Process model:</b> host QProcess launcher with explicit per-app targets; not a DuckOS kernel process manager.")
        .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(), QString::fromLatin1(qVersion())));
    layout->addWidget(text);
    dialog->show();
}

void NativeApps::showRhythmProfile(QWidget *parent)
{
    auto *dialog = makeDialog(QStringLiteral("Concrete Thump · Rhythm profile"), parent);
    auto *layout = new QVBoxLayout(dialog);
    auto *form = new QFormLayout;
    auto *bpm = new QDoubleSpinBox(dialog);
    bpm->setRange(40.0, 240.0);
    bpm->setValue(93.0);
    bpm->setSuffix(QStringLiteral(" BPM"));
    auto *swing = new QDoubleSpinBox(dialog);
    swing->setRange(50.0, 75.0);
    swing->setValue(58.0);
    swing->setSuffix(QStringLiteral(" %"));
    form->addRow(QStringLiteral("Темп"), bpm);
    form->addRow(QStringLiteral("Swing"), swing);
    layout->addLayout(form);
    auto *save = new QPushButton(QStringLiteral("Сохранить профиль"), dialog);
    QObject::connect(save, &QPushButton::clicked, dialog, [bpm, swing, dialog] {
        QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
        settings.setValue(QStringLiteral("rhythm/bpm"), bpm->value());
        settings.setValue(QStringLiteral("rhythm/swing"), swing->value());
        QMessageBox::information(dialog, QStringLiteral("Concrete Thump"), QStringLiteral("Профиль сохранён локально. Audio engine ещё не подключён."));
    });
    layout->addWidget(save);
    dialog->show();
}


void NativeApps::showGamingCenter(QWidget *parent)
{
    QSettings stored(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Native Desktop"));
    auto *dialog = makeDialog(QStringLiteral("Mora Boost · DAK Gaming Center"), parent);
    dialog->resize(760, 620);
    auto *layout = new QVBoxLayout(dialog);
    auto *intro = new QLabel(
        QStringLiteral("Игровые профили DAK — локальные предпочтения пользователя. "
                       "Сейчас они сохраняются в профиле MORA и не меняют настройки ядра или оборудования."),
        dialog);
    intro->setWordWrap(true);
    intro->setStyleSheet(QStringLiteral("color:#b7b7b7; padding:8px;"));
    layout->addWidget(intro);

    auto *form = new QFormLayout;
    auto *mode = new QComboBox(dialog);
    mode->addItem(QStringLiteral("Balanced"), QStringLiteral("balanced"));
    mode->addItem(QStringLiteral("Performance"), QStringLiteral("performance"));
    mode->addItem(QStringLiteral("Quiet"), QStringLiteral("quiet"));
    mode->addItem(QStringLiteral("Handheld"), QStringLiteral("handheld"));
    const QString savedMode = stored.value(QStringLiteral("gaming/mode"), QStringLiteral("balanced")).toString();
    const int modeIndex = mode->findData(savedMode);
    mode->setCurrentIndex(modeIndex >= 0 ? modeIndex : 0);

    auto *fpsCap = new QSpinBox(dialog);
    fpsCap->setRange(0, 1000);
    fpsCap->setSpecialValueText(QStringLiteral("Без ограничения"));
    fpsCap->setSuffix(QStringLiteral(" FPS"));
    fpsCap->setValue(stored.value(QStringLiteral("gaming/fps-cap"), 120).toInt());

    auto *refresh = new QSpinBox(dialog);
    refresh->setRange(30, 1000);
    refresh->setSuffix(QStringLiteral(" Hz"));
    refresh->setValue(stored.value(QStringLiteral("gaming/display-refresh"), 144).toInt());

    auto *renderScale = new QSpinBox(dialog);
    renderScale->setRange(50, 200);
    renderScale->setSuffix(QStringLiteral(" %"));
    renderScale->setValue(stored.value(QStringLiteral("gaming/render-scale-percent"), 100).toInt());

    auto *backgroundBudget = new QSpinBox(dialog);
    backgroundBudget->setRange(0, 100);
    backgroundBudget->setSuffix(QStringLiteral(" %"));
    backgroundBudget->setValue(stored.value(QStringLiteral("gaming/background-budget-percent"), 25).toInt());

    auto *overlay = new QCheckBox(QStringLiteral("Разрешить игровой overlay (предпочтение)"), dialog);
    overlay->setChecked(stored.value(QStringLiteral("gaming/overlay-enabled"), false).toBool());
    auto *telemetry = new QCheckBox(QStringLiteral("Разрешить локальную игровую телеметрию"), dialog);
    telemetry->setChecked(stored.value(QStringLiteral("gaming/telemetry-opt-in"), false).toBool());
    auto *restore = new QCheckBox(QStringLiteral("Восстанавливать профильные настройки после игровой сессии"), dialog);
    restore->setChecked(stored.value(QStringLiteral("gaming/restore-on-exit"), true).toBool());

    form->addRow(QStringLiteral("Режим"), mode);
    form->addRow(QStringLiteral("Ограничение кадров"), fpsCap);
    form->addRow(QStringLiteral("Целевая частота дисплея"), refresh);
    form->addRow(QStringLiteral("Масштаб рендеринга"), renderScale);
    form->addRow(QStringLiteral("Бюджет фоновых задач"), backgroundBudget);
    form->addRow(QString(), overlay);
    form->addRow(QString(), telemetry);
    form->addRow(QString(), restore);
    layout->addLayout(form);

    auto *boundary = new QLabel(
        QStringLiteral("Пока не подключены DAK-native провайдеры, эти поля не управляют "
                       "FPS limiter, scheduler, GPU selection, драйверами, TDP, частотами, "
                       "напряжением, вентиляторами, VRR/HDR, аудиоустройствами или другими процессами. "
                       "Телеметрия выключена по умолчанию; неизвестные значения не подменяются нулём."),
        dialog);
    boundary->setWordWrap(true);
    boundary->setStyleSheet(QStringLiteral("color:#e0bd62; padding:8px; border:1px solid #49402a;"));
    layout->addWidget(boundary);

    auto *save = new QPushButton(QStringLiteral("Сохранить локальный профиль"), dialog);
    QObject::connect(save, &QPushButton::clicked, dialog,
        [mode, fpsCap, refresh, renderScale, backgroundBudget, overlay, telemetry, restore, dialog] {
            if (fpsCap->value() > 0 && fpsCap->value() > refresh->value()) {
                QMessageBox::warning(dialog, QStringLiteral("DAK Gaming Center"),
                    QStringLiteral("Ограничение FPS не может превышать выбранную частоту дисплея."));
                return;
            }
            QSettings output(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Native Desktop"));
            output.setValue(QStringLiteral("gaming/mode"), mode->currentData().toString());
            output.setValue(QStringLiteral("gaming/fps-cap"), fpsCap->value());
            output.setValue(QStringLiteral("gaming/display-refresh"), refresh->value());
            output.setValue(QStringLiteral("gaming/render-scale-percent"), renderScale->value());
            output.setValue(QStringLiteral("gaming/background-budget-percent"), backgroundBudget->value());
            output.setValue(QStringLiteral("gaming/overlay-enabled"), overlay->isChecked());
            output.setValue(QStringLiteral("gaming/telemetry-opt-in"), telemetry->isChecked());
            output.setValue(QStringLiteral("gaming/restore-on-exit"), restore->isChecked());
            output.sync();
            if (output.status() != QSettings::NoError) {
                QMessageBox::warning(dialog, QStringLiteral("DAK Gaming Center"),
                    QStringLiteral("Не удалось сохранить настройки в локальном профиле пользователя."));
                return;
            }
            QMessageBox::information(dialog, QStringLiteral("DAK Gaming Center"),
                QStringLiteral("Предпочтения сохранены локально. Аппаратные и системные параметры не изменялись."));
        });
    layout->addWidget(save);
    dialog->show();
}


void NativeApps::showVirtualMachineCenter(QWidget *parent)
{
    const QString executable = QStandardPaths::findExecutable(QStringLiteral("dak-vm"));
    if (executable.isEmpty()) {
        QMessageBox::warning(parent, QStringLiteral("DAK Virtual Machine Center"),
            QStringLiteral("Не найден dak-vm. Установи пакет DAK host tools и добавь его Scripts/Scripts directory в PATH.\\n\\n"
                           "Для настольных гостевых ОС нужен отдельно установленный QEMU. "
                           "Для Android — Android Studio SDK Emulator и уже созданный AVD."));
        return;
    }

    auto *dialog = makeDialog(QStringLiteral("DAK Virtual Machine Center"), parent);
    dialog->resize(1040, 760);
    auto *layout = new QVBoxLayout(dialog);

    auto *intro = new QLabel(
        QStringLiteral("Полноценные гостевые ОС запускаются внешним QEMU system emulator. "
                       "Android запускается через Android Emulator AVD. Это host-side сервисы; "
                       "они не исполняются внутри экспериментального ядра DAK."),
        dialog);
    intro->setWordWrap(true);
    intro->setStyleSheet(QStringLiteral("color:#b7b7b7; padding:8px;"));
    layout->addWidget(intro);

    auto *tools = new QHBoxLayout;
    auto *refresh = new QPushButton(QStringLiteral("Обновить список ВМ"), dialog);
    auto *create = new QPushButton(QStringLiteral("Создать ВМ"), dialog);
    auto *install = new QPushButton(QStringLiteral("Установить ОС из ISO"), dialog);
    auto *start = new QPushButton(QStringLiteral("Запустить ВМ"), dialog);
    auto *mark = new QPushButton(QStringLiteral("Отметить ОС установленной"), dialog);
    auto *stop = new QPushButton(QStringLiteral("Остановить ВМ"), dialog);
    tools->addWidget(refresh);
    tools->addWidget(create);
    tools->addWidget(install);
    tools->addWidget(start);
    tools->addWidget(mark);
    tools->addWidget(stop);
    layout->addLayout(tools);

    auto *options = new QHBoxLayout;
    auto *network = new QCheckBox(QStringLiteral("Разрешить гостю user-mode NAT"), dialog);
    auto *persistent = new QCheckBox(QStringLiteral("Сохранять изменения диска (без snapshot)"), dialog);
    options->addWidget(network);
    options->addWidget(persistent);
    options->addStretch();
    layout->addLayout(options);

    auto *vmList = new QListWidget(dialog);
    vmList->setSelectionMode(QAbstractItemView::SingleSelection);
    vmList->setMinimumHeight(150);
    layout->addWidget(vmList, 1);

    auto *androidRow = new QHBoxLayout;
    auto *avdList = new QComboBox(dialog);
    avdList->setMinimumWidth(260);
    auto *refreshAvds = new QPushButton(QStringLiteral("Найти Android AVD"), dialog);
    auto *launchAvd = new QPushButton(QStringLiteral("Запустить Android"), dialog);
    auto *stopAvd = new QPushButton(QStringLiteral("Остановить Android AVD"), dialog);
    androidRow->addWidget(new QLabel(QStringLiteral("Мобильная ОС"), dialog));
    androidRow->addWidget(avdList, 1);
    androidRow->addWidget(refreshAvds);
    androidRow->addWidget(launchAvd);
    androidRow->addWidget(stopAvd);
    layout->addLayout(androidRow);

    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setPlaceholderText(QStringLiteral("Статус QEMU, гостевых систем и Android Emulator…"));
    output->setMaximumBlockCount(2000);
    layout->addWidget(output, 2);

    const auto invoke = [executable, output, dialog](const QStringList &arguments) -> QJsonObject {
        QProcess process;
        process.setProgram(executable);
        process.setArguments(arguments);
        process.setProcessChannelMode(QProcess::SeparateChannels);
        process.start();
        if (!process.waitForStarted(3000)) {
            output->appendPlainText(QStringLiteral("Не удалось запустить dak-vm: %1").arg(process.errorString()));
            return {};
        }
        const int waitLimit = arguments.contains(QStringLiteral("android-start")) ? 660000 : 30000;
        if (!process.waitForFinished(waitLimit)) {
            process.kill();
            process.waitForFinished();
            output->appendPlainText(QStringLiteral("Превышено время ожидания команды dak-vm."));
            return {};
        }
        const QByteArray standardOut = process.readAllStandardOutput();
        const QByteArray standardError = process.readAllStandardError();
        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
            output->appendPlainText(QString::fromUtf8(standardError));
            if (standardError.isEmpty()) output->appendPlainText(QString::fromUtf8(standardOut));
            return {};
        }
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(standardOut, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            output->appendPlainText(QStringLiteral("dak-vm вернул некорректный JSON: %1").arg(parseError.errorString()));
            output->appendPlainText(QString::fromUtf8(standardOut));
            return {};
        }
        output->appendPlainText(QString::fromUtf8(QJsonDocument(document.object()).toJson(QJsonDocument::Indented)));
        Q_UNUSED(dialog);
        return document.object();
    };

    const auto selectedVm = [vmList]() -> QString {
        QListWidgetItem *item = vmList->currentItem();
        return item ? item->data(Qt::UserRole).toString() : QString();
    };

    const auto addRunOptions = [network, persistent](QStringList arguments, bool forcePersistent = false) {
        if (network->isChecked()) arguments.push_back(QStringLiteral("--network"));
        if (persistent->isChecked() || forcePersistent) arguments.push_back(QStringLiteral("--persistent"));
        return arguments;
    };

    const auto reloadVms = [invoke, vmList] {
        vmList->clear();
        const QJsonObject response = invoke({QStringLiteral("list")});
        const QJsonArray machines = response.value(QStringLiteral("machines")).toArray();
        for (const QJsonValue &value : machines) {
            const QJsonObject machine = value.toObject();
            const QString name = machine.value(QStringLiteral("name")).toString();
            const QString state = machine.value(QStringLiteral("state")).toString(
                machine.value(QStringLiteral("running")).toBool() ? QStringLiteral("running") : QStringLiteral("stopped"));
            const QString label = QStringLiteral("%1  ·  %2  ·  %3  ·  %4 MiB  ·  %5 CPU")
                .arg(name,
                     machine.value(QStringLiteral("guest_os")).toString(),
                     state,
                     QString::number(machine.value(QStringLiteral("memory_mb")).toInt()),
                     QString::number(machine.value(QStringLiteral("cpus")).toInt()));
            auto *item = new QListWidgetItem(label, vmList);
            item->setData(Qt::UserRole, name);
        }
        if (vmList->count() > 0) vmList->setCurrentRow(0);
    };

    QObject::connect(refresh, &QPushButton::clicked, dialog, reloadVms);

    QObject::connect(create, &QPushButton::clicked, dialog, [dialog, invoke, reloadVms] {
        bool accepted = false;
        const QString name = QInputDialog::getText(dialog, QStringLiteral("Создать виртуальную машину"),
            QStringLiteral("Имя (латиница, a-z, цифры и дефис):"), QLineEdit::Normal, QString(), &accepted).trimmed();
        if (!accepted || name.isEmpty()) return;
        const QStringList guestChoices{QStringLiteral("linux"), QStringLiteral("windows"),
                                        QStringLiteral("bsd"), QStringLiteral("android"), QStringLiteral("other")};
        const QString guest = QInputDialog::getItem(dialog, QStringLiteral("Guest OS"),
            QStringLiteral("Тип гостевой ОС:"), guestChoices, 0, false, &accepted);
        if (!accepted) return;
        const QStringList architectureChoices{QStringLiteral("x86_64"), QStringLiteral("aarch64")};
        const QString architecture = QInputDialog::getItem(dialog, QStringLiteral("Архитектура"),
            QStringLiteral("Архитектура гостя:"), architectureChoices, 0, false, &accepted);
        if (!accepted) return;
        const QJsonObject result = invoke({QStringLiteral("create"), name,
            QStringLiteral("--guest-os"), guest,
            QStringLiteral("--architecture"), architecture});
        if (result.value(QStringLiteral("created")).toBool()) reloadVms();
    });

    QObject::connect(install, &QPushButton::clicked, dialog, [dialog, invoke, selectedVm, addRunOptions, reloadVms] {
        const QString name = selectedVm();
        if (name.isEmpty()) {
            QMessageBox::information(dialog, QStringLiteral("DAK VM"), QStringLiteral("Сначала выбери виртуальную машину."));
            return;
        }
        const QString iso = QFileDialog::getOpenFileName(dialog,
            QStringLiteral("Выбрать ISO-образ гостевой ОС"), QDir::homePath(),
            QStringLiteral("ISO images (*.iso);;All files (*.*)"));
        if (iso.isEmpty()) return;
        QStringList arguments{QStringLiteral("start"), name, QStringLiteral("--iso"), iso};
        const QJsonObject result = invoke(addRunOptions(arguments, true));
        if (result.value(QStringLiteral("started")).toBool())
            QMessageBox::information(dialog, QStringLiteral("DAK VM"),
                QStringLiteral("Установка запущена в постоянном режиме диска, чтобы установленные файлы сохранились. После завершения установки выключи виртуальную машину и нажми «Отметить ОС установленной»."));
        reloadVms();
    });

    QObject::connect(start, &QPushButton::clicked, dialog, [dialog, invoke, selectedVm, addRunOptions] {
        const QString name = selectedVm();
        if (name.isEmpty()) {
            QMessageBox::information(dialog, QStringLiteral("DAK VM"), QStringLiteral("Сначала выбери виртуальную машину."));
            return;
        }
        const QJsonObject result = invoke(addRunOptions({QStringLiteral("start"), name}));
        if (result.value(QStringLiteral("started")).toBool())
            QMessageBox::information(dialog, QStringLiteral("DAK VM"), QStringLiteral("Виртуальная машина запущена отдельным процессом QEMU."));
    });

    QObject::connect(mark, &QPushButton::clicked, dialog, [dialog, invoke, selectedVm, reloadVms] {
        const QString name = selectedVm();
        if (name.isEmpty()) return;
        const auto answer = QMessageBox::question(dialog, QStringLiteral("Подтвердить установку"),
            QStringLiteral("Ты завершил установку ОС в этой виртуальной машине?"));
        if (answer != QMessageBox::Yes) return;
        invoke({QStringLiteral("mark-installed"), name});
        reloadVms();
    });

    QObject::connect(stop, &QPushButton::clicked, dialog, [dialog, invoke, selectedVm, reloadVms] {
        const QString name = selectedVm();
        if (name.isEmpty()) return;
        const QJsonObject result = invoke({QStringLiteral("stop"), name});
        if (result.value(QStringLiteral("stopped")).toBool())
            QMessageBox::information(dialog, QStringLiteral("DAK VM"), QStringLiteral("Процесс QEMU остановлен."));
        reloadVms();
    });

    QObject::connect(refreshAvds, &QPushButton::clicked, dialog, [invoke, avdList] {
        avdList->clear();
        const QJsonObject response = invoke({QStringLiteral("android-list")});
        const QJsonArray avds = response.value(QStringLiteral("avds")).toArray();
        for (const QJsonValue &value : avds) avdList->addItem(value.toString());
    });

    QObject::connect(launchAvd, &QPushButton::clicked, dialog, [dialog, invoke, avdList] {
        const QString avd = avdList->currentText();
        if (avd.isEmpty()) {
            QMessageBox::information(dialog, QStringLiteral("Android Emulator"), QStringLiteral("Сначала найди существующие AVD."));
            return;
        }
        const QJsonObject result = invoke({QStringLiteral("android-start"), QStringLiteral("--avd"), avd});
        if (result.value(QStringLiteral("started")).toBool())
            QMessageBox::information(dialog, QStringLiteral("Android Emulator"), QStringLiteral("Android AVD запущен."));
    });

    QObject::connect(stopAvd, &QPushButton::clicked, dialog, [dialog, invoke] {
        bool accepted = false;
        const QString serial = QInputDialog::getText(dialog, QStringLiteral("Остановить Android Emulator"),
            QStringLiteral("ADB serial (например, emulator-5554):"), QLineEdit::Normal, QStringLiteral("emulator-5554"), &accepted).trimmed();
        if (!accepted || serial.isEmpty()) return;
        const QJsonObject result = invoke({QStringLiteral("android-stop"), QStringLiteral("--serial"), serial});
        if (result.value(QStringLiteral("stopped")).toBool())
            QMessageBox::information(dialog, QStringLiteral("Android Emulator"), QStringLiteral("Android Emulator остановлен."));
    });

    reloadVms();
    invoke({QStringLiteral("doctor")});
    dialog->show();
}
