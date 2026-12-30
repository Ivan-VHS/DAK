#include "mora_v3_panels.hpp"

#include "native_apps.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QDesktopServices>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListView>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSpinBox>
#include <QStorageInfo>
#include <QStyle>
#include <QScrollBar>
#include <QSysInfo>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QIcon>
#include <QPixmap>
#include <QFont>

#include <algorithm>
#include <array>
#include <limits>

#if defined(Q_OS_WIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

constexpr auto kOrganization = "Ivan-VHS";
constexpr auto kApplication = "DAK Native Desktop";
constexpr auto kBackupSchema = "dak.user-settings-backup.v1";

QDialog *makePanel(const QString &title, QWidget *parent, const QSize &size = QSize(900, 650))
{
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(title);
    dialog->resize(size);
    dialog->setMinimumSize(680, 480);
    dialog->setStyleSheet(QStringLiteral(
        "QDialog,QWidget { background:#080808; color:#FFFFFF; font-family:'Segoe UI'; font-size:10pt; }"
        "QLineEdit,QComboBox,QSpinBox,QDoubleSpinBox,QPlainTextEdit,QTextEdit { background:#141414; color:#FFFFFF;"
        " border:1px solid #3A3A3A; border-radius:10px; padding:8px 10px; min-height:30px; selection-background-color:#2B2200; }"
        "QLineEdit:focus,QComboBox:focus,QSpinBox:focus,QDoubleSpinBox:focus,QPlainTextEdit:focus,QTextEdit:focus { border:1px solid #FFD700; }"
        "QListWidget,QTreeWidget,QTableWidget { background:#101010; color:#FFFFFF; border:1px solid #3A3A3A;"
        " border-radius:12px; padding:7px; alternate-background-color:#171717; selection-background-color:#2B2200; }"
        "QHeaderView::section { background:#1D1D1D; color:#FFD700; border:0; border-bottom:1px solid #454545; padding:9px 10px; font-weight:700; }"
        "QPushButton { background:#191919; color:#FFFFFF; border:1px solid #444444; border-radius:10px; padding:9px 14px; min-height:38px; font-weight:650; }"
        "QPushButton:hover { border-color:#FFD700; background:#242424; }"
        "QPushButton:pressed { background:#303030; }"
        "QPushButton:disabled { color:#858585; background:#151515; border-color:#303030; }"
        "QPushButton[primary=\"true\"] { background:#FFD700; color:#080808; border:1px solid #FFD700; font-weight:800; }"
        "QPushButton[primary=\"true\"]:hover { background:#FFE45C; border-color:#FFE45C; }"
        "QLabel#panelHeading { font-size:24px; font-weight:800; color:#FFFFFF; }"
        "QLabel#panelKicker { color:#FFD700; font-size:10px; font-weight:800; letter-spacing:2px; }"
        "QLabel#muted { color:#A6A6A6; }"
        "QGroupBox { margin-top:14px; padding:12px 10px 9px; color:#E5E5E5; border:1px solid #3A3A3A; border-radius:12px; }"
        "QGroupBox::title { subcontrol-origin:margin; left:12px; padding:0 5px; color:#FFD700; }"
        "QTabWidget::pane { border:1px solid #3A3A3A; border-radius:11px; }"
        "QTabBar::tab { min-height:38px; padding:8px 14px; color:#B8B8B8; background:#141414; border:1px solid #3A3A3A; border-top-left-radius:8px; border-top-right-radius:8px; }"
        "QTabBar::tab:selected { color:#080808; background:#FFD700; border-color:#FFD700; font-weight:750; }"
        "QCheckBox,QRadioButton { color:#E5E5E5; spacing:8px; min-height:34px; }"
        "QCheckBox::indicator,QRadioButton::indicator { width:17px; height:17px; }"
        "QCheckBox::indicator:checked,QRadioButton::indicator:checked { background:#FFD700; border:1px solid #FFD700; }"
        "QProgressBar { background:#202020; border:1px solid #373737; border-radius:6px; min-height:14px; text-align:center; color:#FFFFFF; }"
        "QProgressBar::chunk { background:#FFD700; border-radius:5px; }"
        "QScrollBar:vertical { width:10px; background:#101010; margin:2px; }"
        "QScrollBar::handle:vertical { min-height:28px; background:#404040; border-radius:5px; }"
        "QScrollBar::handle:vertical:hover { background:#707070; }"
        "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical { height:0; }"
        "QToolTip { color:#FFFFFF; background:#202020; border:1px solid #FFD700; padding:6px 8px; }"));;
    return dialog;
}

void addHeading(QVBoxLayout *layout, const QString &kicker, const QString &title,
                const QString &description, QWidget *parent)
{
    auto *label = new QLabel(kicker.toUpper(), parent);
    label->setObjectName(QStringLiteral("panelKicker"));
    auto *heading = new QLabel(title, parent);
    heading->setObjectName(QStringLiteral("panelHeading"));
    heading->setWordWrap(true);
    auto *detail = new QLabel(description, parent);
    detail->setObjectName(QStringLiteral("muted"));
    detail->setWordWrap(true);
    layout->addWidget(label);
    layout->addWidget(heading);
    layout->addWidget(detail);
}

void setPrimary(QPushButton *button)
{
    button->setProperty("primary", true);
    button->style()->unpolish(button);
    button->style()->polish(button);
}

QStringList allowedBackupPrefixes()
{
    return {
        QStringLiteral("appearance/"),
        QStringLiteral("rhythm/"),
        QStringLiteral("gaming/"),
        QStringLiteral("workspace/"),
        QStringLiteral("ui/")
    };
}

bool isAllowedBackupKey(const QString &key)
{
    if (key.isEmpty() || key.size() > 128 || key.contains(QStringLiteral("..")) ||
        key.startsWith(QLatin1Char('/')) || key.contains(QLatin1Char('\\'))) {
        return false;
    }
    const QStringList prefixes = allowedBackupPrefixes();
    return std::any_of(prefixes.cbegin(), prefixes.cend(), [&key](const QString &prefix) {
        return key.startsWith(prefix);
    });
}

QJsonObject exportableSettings(QSettings &settings)
{
    QJsonObject values;
    const QStringList keys = settings.allKeys();
    for (const QString &key : keys) {
        if (!isAllowedBackupKey(key)) continue;
        const QVariant value = settings.value(key);
        const QJsonValue json = QJsonValue::fromVariant(value);
        if (json.isBool() || json.isDouble() || json.isString()) {
            if (!json.isString() || json.toString().size() <= 4096) values.insert(key, json);
        }
    }
    return values;
}

struct HostSample {
    bool cpuKnown = false;
    double cpuPercent = 0.0;
    bool memoryKnown = false;
    quint64 memoryUsed = 0;
    quint64 memoryTotal = 0;
    bool diskKnown = false;
    double diskPercent = 0.0;
    quint64 diskAvailable = 0;
    quint64 diskTotal = 0;
};

QString formatBytes(quint64 value)
{
    constexpr quint64 kib = 1024ULL;
    constexpr quint64 mib = kib * 1024ULL;
    constexpr quint64 gib = mib * 1024ULL;
    if (value >= gib) return QStringLiteral("%1 GiB").arg(static_cast<double>(value) / static_cast<double>(gib), 0, 'f', 1);
    if (value >= mib) return QStringLiteral("%1 MiB").arg(static_cast<double>(value) / static_cast<double>(mib), 0, 'f', 1);
    return QStringLiteral("%1 KiB").arg(static_cast<double>(value) / static_cast<double>(kib), 0, 'f', 0);
}

HostSample readHostSample()
{
    HostSample sample;

#if defined(Q_OS_WIN)
    MEMORYSTATUSEX memoryStatus{};
    memoryStatus.dwLength = sizeof(memoryStatus);
    if (GlobalMemoryStatusEx(&memoryStatus) != 0 && memoryStatus.ullTotalPhys > 0) {
        sample.memoryKnown = true;
        sample.memoryTotal = static_cast<quint64>(memoryStatus.ullTotalPhys);
        sample.memoryUsed = static_cast<quint64>(memoryStatus.ullTotalPhys - memoryStatus.ullAvailPhys);
    }

    FILETIME idleTime{}, kernelTime{}, userTime{};
    const auto ticks = [](const FILETIME &time) -> quint64 {
        return (static_cast<quint64>(time.dwHighDateTime) << 32U) |
            static_cast<quint64>(time.dwLowDateTime);
    };
    if (GetSystemTimes(&idleTime, &kernelTime, &userTime) != 0) {
        static quint64 previousIdle = 0;
        static quint64 previousKernel = 0;
        static quint64 previousUser = 0;
        static bool hasPrevious = false;
        const quint64 idle = ticks(idleTime);
        const quint64 kernel = ticks(kernelTime);
        const quint64 user = ticks(userTime);
        if (hasPrevious && kernel >= previousKernel && user >= previousUser && idle >= previousIdle) {
            const quint64 totalDelta = (kernel - previousKernel) + (user - previousUser);
            const quint64 idleDelta = idle - previousIdle;
            if (totalDelta > 0 && idleDelta <= totalDelta) {
                sample.cpuKnown = true;
                sample.cpuPercent = 100.0 * static_cast<double>(totalDelta - idleDelta) /
                    static_cast<double>(totalDelta);
            }
        }
        previousIdle = idle;
        previousKernel = kernel;
        previousUser = user;
        hasPrevious = true;
    }
#elif defined(Q_OS_LINUX)
    QFile cpuFile(QStringLiteral("/proc/stat"));
    if (cpuFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream stream(&cpuFile);
        const QString line = stream.readLine();
        const QStringList fields = line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        if (fields.size() >= 5 && fields.first() == QStringLiteral("cpu")) {
            quint64 total = 0;
            bool valid = true;
            for (qsizetype index = 1; index < fields.size(); ++index) {
                bool ok = false;
                const quint64 value = fields.at(index).toULongLong(&ok);
                if (!ok || std::numeric_limits<quint64>::max() - total < value) {
                    valid = false;
                    break;
                }
                total += value;
            }
            bool idleOk = false;
            const quint64 idle = fields.at(4).toULongLong(&idleOk);
            quint64 idleAll = idle;
            if (fields.size() > 5) {
                bool ioOk = false;
                const quint64 ioWait = fields.at(5).toULongLong(&ioOk);
                if (ioOk && std::numeric_limits<quint64>::max() - idleAll >= ioWait) idleAll += ioWait;
            }
            static quint64 previousTotal = 0;
            static quint64 previousIdle = 0;
            if (valid && idleOk && total >= previousTotal && idleAll >= previousIdle &&
                previousTotal > 0) {
                const quint64 totalDelta = total - previousTotal;
                const quint64 idleDelta = idleAll - previousIdle;
                if (totalDelta > 0 && idleDelta <= totalDelta) {
                    sample.cpuKnown = true;
                    sample.cpuPercent = 100.0 * static_cast<double>(totalDelta - idleDelta) /
                        static_cast<double>(totalDelta);
                }
            }
            if (valid && idleOk) {
                previousTotal = total;
                previousIdle = idleAll;
            }
        }
    }

    QFile memoryFile(QStringLiteral("/proc/meminfo"));
    if (memoryFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream stream(&memoryFile);
        quint64 totalKiB = 0;
        quint64 availableKiB = 0;
        while (!stream.atEnd()) {
            const QString line = stream.readLine();
            const QStringList fields = line.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
            if (fields.size() < 2) continue;
            bool ok = false;
            const quint64 value = fields.at(1).toULongLong(&ok);
            if (!ok) continue;
            if (fields.first() == QStringLiteral("MemTotal:")) totalKiB = value;
            if (fields.first() == QStringLiteral("MemAvailable:")) availableKiB = value;
        }
        if (totalKiB > 0 && availableKiB <= totalKiB) {
            sample.memoryKnown = true;
            sample.memoryTotal = totalKiB * 1024ULL;
            sample.memoryUsed = (totalKiB - availableKiB) * 1024ULL;
        }
    }
#endif

    QStorageInfo storage = QStorageInfo::root();
    storage.refresh();
    if (storage.isValid() && storage.isReady() && storage.bytesTotal() > 0 &&
        storage.bytesAvailable() >= 0 && storage.bytesAvailable() <= storage.bytesTotal()) {
        sample.diskKnown = true;
        sample.diskTotal = static_cast<quint64>(storage.bytesTotal());
        sample.diskAvailable = static_cast<quint64>(storage.bytesAvailable());
        sample.diskPercent = 100.0 * static_cast<double>(sample.diskTotal - sample.diskAvailable) /
            static_cast<double>(sample.diskTotal);
    }
    return sample;
}

void showAppCatalog(QWidget *parent)
{
    struct Entry {
        QString id;
        QString name;
        QString category;
        QString description;
        QString action;
    };
    const std::array<Entry, 10> entries{{
        {QStringLiteral("reaper-terminal"), QStringLiteral("Reaper Terminal"), QStringLiteral("System"),
         QStringLiteral("Встроенные команды и справка DAK."), QStringLiteral("terminal")},
        {QStringLiteral("workspaces"), QStringLiteral("Workspaces"), QStringLiteral("System"),
         QStringLiteral("Сохранённые профили рабочих контекстов."), QStringLiteral("workspaces")},
        {QStringLiteral("workspace"), QStringLiteral("Control Center"), QStringLiteral("System"),
         QStringLiteral("Быстрые переходы и параметры оболочки."), QStringLiteral("control-center")},
        {QStringLiteral("expedition"), QStringLiteral("Экспедиция"), QStringLiteral("Files"),
         QStringLiteral("Нативный проводник и файловые операции."), QStringLiteral("file-manager")},
        {QStringLiteral("system-monitor"), QStringLiteral("Mora Monitor"), QStringLiteral("System"),
         QStringLiteral("Показатели CPU, памяти и системного тома."), QStringLiteral("system-monitor")},
        {QStringLiteral("kavun"), QStringLiteral("Kavun"), QStringLiteral("Media"),
         QStringLiteral("Просмотр локально выбранных изображений."), QStringLiteral("gallery")},
        {QStringLiteral("vhs-planet"), QStringLiteral("VHS Planet Studio"), QStringLiteral("Media"),
         QStringLiteral("Каталог медиафайлов и открытие в системном плеере."), QStringLiteral("media-studio")},
        {QStringLiteral("dak-cloud"), QStringLiteral("DAK Cloud"), QStringLiteral("System"),
         QStringLiteral("Экспорт и восстановление выбранных настроек."), QStringLiteral("cloud-backup")},
        {QStringLiteral("dak-settings"), QStringLiteral("Settings"), QStringLiteral("System"),
         QStringLiteral("Масштаб, плотность и доступность оболочки."), QStringLiteral("settings-v2")},
        {QStringLiteral("hardware-monitor"), QStringLiteral("GPU / NPU Monitor"), QStringLiteral("Hardware"),
         QStringLiteral("Доступные аппаратные счётчики Windows host."), QStringLiteral("hardware-monitor")}
    }};

    auto *dialog = makePanel(QStringLiteral("DAK Store · Application catalogue"), parent);
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("DAK STORE"), QStringLiteral("Каталог приложений"),
        QStringLiteral("Встроенные модули и доступные инструменты текущей host-оболочки."), dialog);
    auto *search = new QLineEdit(dialog);
    search->setPlaceholderText(QStringLiteral("Найти приложение или категорию…"));
    layout->addWidget(search);

    auto *list = new QListWidget(dialog);
    list->setSpacing(8);
    layout->addWidget(list, 1);
    for (const Entry &entry : entries) {
        auto *item = new QListWidgetItem(list);
        item->setText(entry.name + QStringLiteral(" ") + entry.category + QStringLiteral(" ") + entry.description);
        item->setSizeHint(QSize(0, 82));
        auto *row = new QWidget(list);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(12, 8, 12, 8);
        auto *copy = new QVBoxLayout;
        auto *name = new QLabel(entry.name, row);
        name->setStyleSheet(QStringLiteral("font-size:15px;font-weight:700;"));
        auto *description = new QLabel(entry.description + QStringLiteral("  ·  ") + entry.category, row);
        description->setObjectName(QStringLiteral("muted"));
        description->setWordWrap(true);
        copy->addWidget(name);
        copy->addWidget(description);
        auto *open = new QPushButton(QStringLiteral("Открыть"), row);
        open->setMinimumWidth(104);
        setPrimary(open);
        QObject::connect(open, &QPushButton::clicked, dialog, [dialog, parent, entry] {
            dialog->hide();
            NativeApps::open(entry.action, entry.id, entry.name, parent);
            dialog->show();
        });
        rowLayout->addLayout(copy, 1);
        rowLayout->addWidget(open);
        list->setItemWidget(item, row);
    }
    QObject::connect(search, &QLineEdit::textChanged, dialog, [list](const QString &query) {
        for (int index = 0; index < list->count(); ++index) {
            QListWidgetItem *item = list->item(index);
            item->setHidden(!item->text().contains(query, Qt::CaseInsensitive));
        }
    });
    auto *boundary = new QLabel(QStringLiteral(
        "Установка внешних пакетов пока недоступна: подписанный package manager и remote repository service не подключены."),
        dialog);
    boundary->setWordWrap(true);
    boundary->setObjectName(QStringLiteral("muted"));
    layout->addWidget(boundary);
    dialog->show();
}

void showTerminal(QWidget *parent)
{
    auto *dialog = makePanel(QStringLiteral("Reaper Terminal · DAK"), parent, QSize(900, 620));
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("REAPER TERMINAL"), QStringLiteral("Командная строка DAK"),
        QStringLiteral("Безопасный встроенный режим: только ограниченные справочные команды, без запуска host shell."), dialog);

    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setMaximumBlockCount(500);
    output->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { background:#050505; color:#E8E8E8; border:1px solid #373737;"
        " border-radius:10px; padding:12px; font-family:Consolas,monospace; font-size:13px; }"));
    output->setPlainText(QStringLiteral(
        "DAK Terminal · host preview\n"
        "Reaper language runtime is not attached to this console yet.\n"
        "Type help to list supported built-in commands.\n"));
    layout->addWidget(output, 1);

    auto *commandRow = new QHBoxLayout;
    auto *prompt = new QLabel(QStringLiteral("dak$"), dialog);
    prompt->setStyleSheet(QStringLiteral("color:#FFE600;font-weight:700;"));
    auto *input = new QLineEdit(dialog);
    input->setPlaceholderText(QStringLiteral("help"));
    auto *run = new QPushButton(QStringLiteral("Выполнить"), dialog);
    setPrimary(run);
    commandRow->addWidget(prompt);
    commandRow->addWidget(input, 1);
    commandRow->addWidget(run);
    layout->addLayout(commandRow);

    const auto execute = [output, input, dialog] {
        const QString command = input->text().trimmed().toLower();
        if (command.isEmpty()) return;
        output->appendPlainText(QStringLiteral("\ndak$ ") + command);
        if (command == QStringLiteral("clear")) {
            output->clear();
        } else if (command == QStringLiteral("help")) {
            output->appendPlainText(QStringLiteral(
                "help       show this command list\n"
                "version    show DAK/Mora host build identity\n"
                "apps       list installed native panels\n"
                "status     show host/kernel boundary\n"
                "system     show host OS and CPU architecture\n"
                "storage    show the root volume summary\n"
                "date       show local date and time\n"
                "clear      clear this terminal buffer"));
        } else if (command == QStringLiteral("version")) {
            output->appendPlainText(QStringLiteral("DAK · Mora Qt host desktop · system-apps v3.0"));
        } else if (command == QStringLiteral("apps")) {
            output->appendPlainText(QStringLiteral(
                "DAK Store | Workspaces | Control Center | Expedition | Mora Monitor\n"
                "Kavun | VHS Planet Studio | DAK Cloud | Settings"));
        } else if (command == QStringLiteral("status")) {
            output->appendPlainText(QStringLiteral(
                "Mora Qt host desktop: active\n"
                "DAK kernel user session: not connected\n"
                "Terminal host command execution: disabled"));
        } else if (command == QStringLiteral("system")) {
            output->appendPlainText(QStringLiteral("%1 · %2 · kernel %3 %4 · Qt %5")
                .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(),
                     QSysInfo::kernelType(), QSysInfo::kernelVersion(), QString::fromLatin1(qVersion())));
        } else if (command == QStringLiteral("storage")) {
            QStorageInfo storage = QStorageInfo::root();
            storage.refresh();
            if (storage.isValid() && storage.isReady()) {
                output->appendPlainText(QStringLiteral("%1 · %2 free / %3 total")
                    .arg(storage.rootPath(), formatBytes(static_cast<quint64>(storage.bytesAvailable())),
                         formatBytes(static_cast<quint64>(storage.bytesTotal()))));
            } else {
                output->appendPlainText(QStringLiteral("Root storage information is unavailable."));
            }
        } else if (command == QStringLiteral("date")) {
            output->appendPlainText(QDateTime::currentDateTime().toString(Qt::ISODate));
        } else {
            output->appendPlainText(QStringLiteral("Unknown command. Type help. Arbitrary shell execution is disabled."));
        }
        input->clear();
        output->verticalScrollBar()->setValue(output->verticalScrollBar()->maximum());
    };
    QObject::connect(run, &QPushButton::clicked, dialog, execute);
    QObject::connect(input, &QLineEdit::returnPressed, dialog, execute);
    dialog->show();
    input->setFocus();
}

void showWorkspaces(QWidget *parent)
{
    const std::array<QString, 4> ids{
        QStringLiteral("work"), QStringLiteral("studio"), QStringLiteral("play"), QStringLiteral("focus")
    };
    const std::array<QString, 4> names{
        QStringLiteral("Работа"), QStringLiteral("Студия"), QStringLiteral("Игры"), QStringLiteral("Фокус")
    };
    const std::array<QString, 4> descriptions{
        QStringLiteral("Терминал, документы, файлы и инструменты разработки."),
        QStringLiteral("Галерея, медиатека и производственные инструменты."),
        QStringLiteral("Игровые библиотеки и системная диагностика."),
        QStringLiteral("Минимальный набор инструментов без лишних отвлечений.")
    };
    const std::array<QStringList, 4> applications{{
        {QStringLiteral("Reaper Terminal"), QStringLiteral("Экспедиция"), QStringLiteral("Control Center")},
        {QStringLiteral("Kavun"), QStringLiteral("VHS Planet Studio"), QStringLiteral("Cockos")},
        {QStringLiteral("Illidia"), QStringLiteral("GameCharager"), QStringLiteral("Mora Boost")},
        {QStringLiteral("Reaper Terminal"), QStringLiteral("Poi"), QStringLiteral("Control Center")}
    }};

    QSettings settings(QString::fromLatin1(kOrganization), QString::fromLatin1(kApplication));
    const QString savedId = settings.value(QStringLiteral("workspace/active"), ids[0]).toString();
    int selectedIndex = 0;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (ids[i] == savedId) selectedIndex = static_cast<int>(i);
    }

    auto *dialog = makePanel(QStringLiteral("Workspaces · Mora"), parent);
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("WORKSPACES"), QStringLiteral("Рабочие пространства"),
        QStringLiteral("Сохранённые профили задач и быстрые наборы приложений."), dialog);
    auto *combo = new QComboBox(dialog);
    for (const QString &name : names) combo->addItem(name);
    combo->setCurrentIndex(selectedIndex);
    layout->addWidget(combo);
    auto *detail = new QLabel(dialog);
    detail->setWordWrap(true);
    detail->setStyleSheet(QStringLiteral("background:#151515;border:1px solid #383838;border-radius:12px;padding:18px;"));
    layout->addWidget(detail);
    auto *appsLabel = new QLabel(dialog);
    appsLabel->setWordWrap(true);
    layout->addWidget(appsLabel);
    auto *save = new QPushButton(QStringLiteral("Сохранить активное пространство"), dialog);
    setPrimary(save);
    layout->addWidget(save, 0, Qt::AlignLeft);
    auto update = [combo, detail, appsLabel, descriptions, applications] {
        const int index = combo->currentIndex();
        detail->setText(descriptions[static_cast<std::size_t>(index)]);
        appsLabel->setText(QStringLiteral("Рекомендуемый набор: ") +
            applications[static_cast<std::size_t>(index)].join(QStringLiteral(" · ")));
    };
    QObject::connect(combo, qOverload<int>(&QComboBox::currentIndexChanged), dialog, [update] { update(); });
    QObject::connect(save, &QPushButton::clicked, dialog, [combo, dialog] {
        QSettings output(QString::fromLatin1(kOrganization), QString::fromLatin1(kApplication));
        const QStringList safeIds{QStringLiteral("work"), QStringLiteral("studio"), QStringLiteral("play"), QStringLiteral("focus")};
        const int index = combo->currentIndex();
        if (index < 0 || index >= safeIds.size()) return;
        output.setValue(QStringLiteral("workspace/active"), safeIds[index]);
        output.sync();
        if (output.status() == QSettings::NoError) {
            QMessageBox::information(dialog, QStringLiteral("Workspaces"),
                QStringLiteral("Профиль сохранён локально. Разделение виртуальных столов композитора пока не подключено."));
        } else {
            QMessageBox::warning(dialog, QStringLiteral("Workspaces"), QStringLiteral("Не удалось сохранить профиль."));
        }
    });
    update();
    auto *boundary = new QLabel(QStringLiteral(
        "Это профили рабочего контекста. Они сохраняют выбор и рекомендуемые приложения, но пока не управляют отдельными desktop sessions ядра."),
        dialog);
    boundary->setWordWrap(true);
    boundary->setObjectName(QStringLiteral("muted"));
    layout->addWidget(boundary);
    dialog->show();
}

void showSystemMonitor(QWidget *parent)
{
    auto *dialog = makePanel(QStringLiteral("Mora Monitor · DAK system"), parent, QSize(920, 640));
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("MORA MONITOR"), QStringLiteral("Монитор системы"),
        QStringLiteral("Read-only показатели host-операционной системы. Недоступные датчики отображаются как недоступные, не как нулевые."), dialog);

    const auto makeMetric = [dialog](const QString &title, QProgressBar **bar, QLabel **value) {
        auto *group = new QGroupBox(title, dialog);
        auto *box = new QVBoxLayout(group);
        *bar = new QProgressBar(group);
        (*bar)->setRange(0, 100);
        (*bar)->setValue(0);
        (*bar)->setFormat(QStringLiteral("—"));
        *value = new QLabel(QStringLiteral("Сбор первого измерения…"), group);
        (*value)->setObjectName(QStringLiteral("muted"));
        box->addWidget(*bar);
        box->addWidget(*value);
        return group;
    };

    QProgressBar *cpuBar = nullptr;
    QLabel *cpuValue = nullptr;
    QProgressBar *memoryBar = nullptr;
    QLabel *memoryValue = nullptr;
    QProgressBar *diskBar = nullptr;
    QLabel *diskValue = nullptr;
    layout->addWidget(makeMetric(QStringLiteral("CPU · загрузка"), &cpuBar, &cpuValue));
    layout->addWidget(makeMetric(QStringLiteral("RAM · занято"), &memoryBar, &memoryValue));
    layout->addWidget(makeMetric(QStringLiteral("Системный том · занято"), &diskBar, &diskValue));
    auto *host = new QLabel(dialog);
    host->setWordWrap(true);
    host->setObjectName(QStringLiteral("muted"));
    layout->addWidget(host);
    host->setText(QStringLiteral("%1 · %2 · %3 %4 · Qt %5")
        .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(),
             QSysInfo::kernelType(), QSysInfo::kernelVersion(), QString::fromLatin1(qVersion())));

    const auto refresh = [cpuBar, cpuValue, memoryBar, memoryValue, diskBar, diskValue] {
        const HostSample sample = readHostSample();
        if (sample.cpuKnown) {
            const int percent = qBound(0, qRound(sample.cpuPercent), 100);
            cpuBar->setValue(percent);
            cpuBar->setFormat(QStringLiteral("%1%").arg(percent));
            cpuValue->setText(QStringLiteral("Средняя загрузка host CPU"));
        } else {
            cpuBar->setFormat(QStringLiteral("—"));
            cpuValue->setText(QStringLiteral("Измерение недоступно или собирается первая выборка."));
        }
        if (sample.memoryKnown) {
            const int percent = qBound(0, qRound(100.0 * static_cast<double>(sample.memoryUsed) /
                static_cast<double>(sample.memoryTotal)), 100);
            memoryBar->setValue(percent);
            memoryBar->setFormat(QStringLiteral("%1%").arg(percent));
            memoryValue->setText(QStringLiteral("%1 из %2")
                .arg(formatBytes(sample.memoryUsed), formatBytes(sample.memoryTotal)));
        } else {
            memoryBar->setFormat(QStringLiteral("—"));
            memoryValue->setText(QStringLiteral("Данные физической памяти недоступны на этой платформе."));
        }
        if (sample.diskKnown) {
            const int percent = qBound(0, qRound(sample.diskPercent), 100);
            diskBar->setValue(percent);
            diskBar->setFormat(QStringLiteral("%1%").arg(percent));
            diskValue->setText(QStringLiteral("%1 свободно из %2")
                .arg(formatBytes(sample.diskAvailable), formatBytes(sample.diskTotal)));
        } else {
            diskBar->setFormat(QStringLiteral("—"));
            diskValue->setText(QStringLiteral("Информация о системном томе недоступна."));
        }
    };
    auto *timer = new QTimer(dialog);
    QObject::connect(timer, &QTimer::timeout, dialog, refresh);
    timer->start(1200);
    refresh();
    auto *gpu = new QPushButton(QStringLiteral("Открыть GPU / NPU Monitor"), dialog);
    QObject::connect(gpu, &QPushButton::clicked, dialog, [dialog] {
        dialog->hide();
        NativeApps::open(QStringLiteral("hardware-monitor"), QStringLiteral("hardware-monitor"),
                         QStringLiteral("GPU / NPU Monitor"), dialog);
        dialog->show();
    });
    layout->addWidget(gpu, 0, Qt::AlignLeft);
    dialog->show();
}

void showGallery(QWidget *parent)
{
    auto *dialog = makePanel(QStringLiteral("Kavun · Gallery"), parent, QSize(1000, 700));
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("KAVUN GALLERY"), QStringLiteral("Ваша фототека"),
        QStringLiteral("Добавляйте изображения из локальных папок. Оригиналы не перемещаются и не отправляются в сеть."), dialog);

    auto *toolbar = new QHBoxLayout;
    auto *add = new QPushButton(QStringLiteral("Добавить изображения"), dialog);
    setPrimary(add);
    auto *remove = new QPushButton(QStringLiteral("Убрать из просмотра"), dialog);
    toolbar->addWidget(add);
    toolbar->addWidget(remove);
    toolbar->addStretch();
    layout->addLayout(toolbar);

    auto *gallery = new QListWidget(dialog);
    gallery->setViewMode(QListView::IconMode);
    gallery->setResizeMode(QListView::Adjust);
    gallery->setMovement(QListView::Static);
    gallery->setWrapping(true);
    gallery->setIconSize(QSize(170, 120));
    gallery->setGridSize(QSize(220, 175));
    gallery->setSelectionMode(QAbstractItemView::ExtendedSelection);
    layout->addWidget(gallery, 1);
    auto *status = new QLabel(QStringLiteral("Выберите изображения для добавления."), dialog);
    status->setObjectName(QStringLiteral("muted"));
    layout->addWidget(status);

    QObject::connect(add, &QPushButton::clicked, dialog, [gallery, status, dialog] {
        const QStringList paths = QFileDialog::getOpenFileNames(dialog,
            QStringLiteral("Добавить изображения"), QDir::homePath(),
            QStringLiteral("Изображения (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.tif *.tiff)"));
        int added = 0;
        int skipped = 0;
        for (const QString &path : paths) {
            if (gallery->count() >= 400) {
                skipped += paths.size() - added - skipped;
                break;
            }
            const QFileInfo info(path);
            if (!info.isFile() || info.size() <= 0 || info.size() > 512LL * 1024LL * 1024LL) {
                ++skipped;
                continue;
            }
            QImageReader reader(path);
            reader.setAutoTransform(true);
            const QSize sourceSize = reader.size();
            if (sourceSize.isValid() &&
                static_cast<qint64>(sourceSize.width()) * static_cast<qint64>(sourceSize.height()) > 100000000LL) {
                ++skipped;
                continue;
            }
            if (sourceSize.isValid() && (sourceSize.width() > 700 || sourceSize.height() > 520)) {
                reader.setScaledSize(sourceSize.scaled(QSize(700, 520), Qt::KeepAspectRatio));
            }
            const QImage image = reader.read();
            if (image.isNull()) {
                ++skipped;
                continue;
            }
            const QPixmap preview = QPixmap::fromImage(image).scaled(
                QSize(170, 120), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            auto *item = new QListWidgetItem(QIcon(preview), info.fileName(), gallery);
            item->setData(Qt::UserRole, info.absoluteFilePath());
            item->setToolTip(info.absoluteFilePath());
            ++added;
        }
        status->setText(QStringLiteral("Добавлено: %1 · пропущено: %2. Двойной щелчок открывает системный просмотрщик.")
            .arg(added).arg(skipped));
    });
    QObject::connect(remove, &QPushButton::clicked, dialog, [gallery, status] {
        const auto selected = gallery->selectedItems();
        for (QListWidgetItem *item : selected) delete gallery->takeItem(gallery->row(item));
        status->setText(QStringLiteral("Выбранные элементы убраны только из этой сессии просмотра; оригиналы не затронуты."));
    });
    QObject::connect(gallery, &QListWidget::itemDoubleClicked, dialog, [](QListWidgetItem *item) {
        const QString path = item->data(Qt::UserRole).toString();
        if (!path.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });
    dialog->show();
}

void showMediaStudio(QWidget *parent)
{
    auto *dialog = makePanel(QStringLiteral("VHS Planet Studio · DAK"), parent, QSize(940, 680));
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("VHS PLANET STUDIO"), QStringLiteral("Локальная медиатека"),
        QStringLiteral("Соберите список аудио- и видеофайлов. Двойной щелчок откроет выбранный файл в системном медиаплеере."), dialog);

    auto *toolbar = new QHBoxLayout;
    auto *add = new QPushButton(QStringLiteral("Добавить медиафайлы"), dialog);
    setPrimary(add);
    auto *open = new QPushButton(QStringLiteral("Открыть выбранное"), dialog);
    toolbar->addWidget(add);
    toolbar->addWidget(open);
    toolbar->addStretch();
    layout->addLayout(toolbar);

    auto *list = new QListWidget(dialog);
    list->setAlternatingRowColors(true);
    layout->addWidget(list, 1);
    auto *status = new QLabel(QStringLiteral("Медиафайлы не выбраны."), dialog);
    status->setObjectName(QStringLiteral("muted"));
    layout->addWidget(status);

    const auto openSelected = [list, status] {
        QListWidgetItem *item = list->currentItem();
        if (!item) {
            status->setText(QStringLiteral("Сначала выберите медиафайл."));
            return;
        }
        const QString path = item->data(Qt::UserRole).toString();
        if (path.isEmpty() || !QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
            status->setText(QStringLiteral("Не удалось передать файл системному приложению."));
        } else {
            status->setText(QStringLiteral("Файл передан системному приложению: ") + QFileInfo(path).fileName());
        }
    };
    QObject::connect(add, &QPushButton::clicked, dialog, [list, status, dialog] {
        const QStringList paths = QFileDialog::getOpenFileNames(dialog,
            QStringLiteral("Добавить аудио и видео"), QDir::homePath(),
            QStringLiteral("Медиа (*.wav *.mp3 *.flac *.ogg *.opus *.m4a *.aac *.mp4 *.mkv *.webm *.mov *.avi)"));
        int added = 0;
        for (const QString &path : paths) {
            const QFileInfo info(path);
            if (!info.isFile() || info.size() < 0) continue;
            auto *item = new QListWidgetItem(
                QStringLiteral("%1    ·    %2    ·    %3")
                    .arg(info.fileName(),
                         info.suffix().isEmpty() ? QStringLiteral("unknown") : info.suffix().toUpper(),
                         formatBytes(static_cast<quint64>(info.size()))), list);
            item->setData(Qt::UserRole, info.absoluteFilePath());
            item->setToolTip(info.absoluteFilePath());
            ++added;
        }
        status->setText(QStringLiteral("%1 медиафайлов добавлено. Воспроизведение передаётся системному плееру.")
            .arg(added));
    });
    QObject::connect(open, &QPushButton::clicked, dialog, openSelected);
    QObject::connect(list, &QListWidget::itemDoubleClicked, dialog, [openSelected](QListWidgetItem *) {
        openSelected();
    });
    dialog->show();
}

void showCloudBackup(QWidget *parent)
{
    auto *dialog = makePanel(QStringLiteral("DAK Cloud · Local Backup"), parent, QSize(820, 590));
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("DAK CLOUD"), QStringLiteral("Резервные копии настроек"),
        QStringLiteral("Локальный export/import выбранных пользовательских параметров. Секреты, документы и файлы приложений не включаются."), dialog);

    auto *summary = new QLabel(QStringLiteral(
        "Профиль: настройки оболочки, игрового режима, Workspaces и ритмические предпочтения.\n"
        "Формат: versioned JSON · атомарная запись · проверка схемы перед импортом.\n"
        "Удалённая учётная запись, сервер и фоновая синхронизация пока не подключены."), dialog);
    summary->setWordWrap(true);
    summary->setStyleSheet(QStringLiteral("background:#151515;border:1px solid #373737;border-radius:12px;padding:16px;"));
    layout->addWidget(summary);

    auto *exportButton = new QPushButton(QStringLiteral("Экспортировать резервную копию…"), dialog);
    setPrimary(exportButton);
    auto *importButton = new QPushButton(QStringLiteral("Восстановить из JSON…"), dialog);
    auto *status = new QLabel(QStringLiteral("Резервная копия ещё не создана."), dialog);
    status->setWordWrap(true);
    status->setObjectName(QStringLiteral("muted"));
    layout->addWidget(exportButton, 0, Qt::AlignLeft);
    layout->addWidget(importButton, 0, Qt::AlignLeft);
    layout->addWidget(status);

    QObject::connect(exportButton, &QPushButton::clicked, dialog, [dialog, status] {
        const QString path = QFileDialog::getSaveFileName(dialog, QStringLiteral("Сохранить копию настроек"),
            QDir::home().filePath(QStringLiteral("dak-settings-backup.json")),
            QStringLiteral("DAK settings backup (*.json)"));
        if (path.isEmpty()) return;

        QSettings settings(QString::fromLatin1(kOrganization), QString::fromLatin1(kApplication));
        const QJsonObject profile{
            {QStringLiteral("id"), QStringLiteral("dak-native")},
            {QStringLiteral("settings"), exportableSettings(settings)}
        };
        const QJsonObject root{
            {QStringLiteral("schema"), QString::fromLatin1(kBackupSchema)},
            {QStringLiteral("exported_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
            {QStringLiteral("profiles"), QJsonArray{profile}}
        };
        QSaveFile output(path);
        const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
        if (!output.open(QIODevice::WriteOnly) || output.write(payload) != payload.size() || !output.commit()) {
            status->setText(QStringLiteral("Ошибка записи резервной копии: ") + output.errorString());
            return;
        }
        status->setText(QStringLiteral("Экспортировано параметров: %1 · %2")
            .arg(profile.value(QStringLiteral("settings")).toObject().size())
            .arg(QFileInfo(path).fileName()));
    });

    QObject::connect(importButton, &QPushButton::clicked, dialog, [dialog, status] {
        const QString path = QFileDialog::getOpenFileName(dialog, QStringLiteral("Выбрать резервную копию"),
            QDir::homePath(), QStringLiteral("DAK settings backup (*.json)"));
        if (path.isEmpty()) return;
        QFile input(path);
        if (!input.open(QIODevice::ReadOnly) || input.size() <= 0 || input.size() > 1024 * 1024) {
            status->setText(QStringLiteral("Файл недоступен или превышает лимит 1 МиБ."));
            return;
        }
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(input.readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            status->setText(QStringLiteral("JSON повреждён: ") + parseError.errorString());
            return;
        }

        const QJsonObject root = document.object();
        if (root.value(QStringLiteral("schema")).toString() != QString::fromLatin1(kBackupSchema) ||
            !root.value(QStringLiteral("profiles")).isArray()) {
            status->setText(QStringLiteral("Схема резервной копии не поддерживается."));
            return;
        }
        const QJsonArray profiles = root.value(QStringLiteral("profiles")).toArray();
        if (profiles.size() != 1 || !profiles.first().isObject()) {
            status->setText(QStringLiteral("Ожидается один профиль DAK Native Desktop."));
            return;
        }
        const QJsonObject profile = profiles.first().toObject();
        if (profile.value(QStringLiteral("id")).toString() != QStringLiteral("dak-native") ||
            !profile.value(QStringLiteral("settings")).isObject()) {
            status->setText(QStringLiteral("Идентификатор профиля не совпадает."));
            return;
        }
        const QJsonObject values = profile.value(QStringLiteral("settings")).toObject();
        if (values.size() > 256) {
            status->setText(QStringLiteral("В копии слишком много параметров."));
            return;
        }
        for (auto iterator = values.constBegin(); iterator != values.constEnd(); ++iterator) {
            const QJsonValue value = iterator.value();
            if (!isAllowedBackupKey(iterator.key()) ||
                !(value.isBool() || value.isDouble() || value.isString()) ||
                (value.isString() && value.toString().size() > 4096)) {
                status->setText(QStringLiteral("Копия содержит неподдерживаемый параметр: ") + iterator.key());
                return;
            }
        }
        const auto choice = QMessageBox::question(dialog, QStringLiteral("Восстановить настройки"),
            QStringLiteral("Заменить %1 выбранных параметров текущего профиля DAK?").arg(values.size()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (choice != QMessageBox::Yes) return;

        QSettings settings(QString::fromLatin1(kOrganization), QString::fromLatin1(kApplication));
        for (auto iterator = values.constBegin(); iterator != values.constEnd(); ++iterator) {
            settings.setValue(iterator.key(), iterator.value().toVariant());
        }
        settings.sync();
        if (settings.status() != QSettings::NoError) {
            status->setText(QStringLiteral("Не удалось сохранить восстановленные параметры."));
            return;
        }
        status->setText(QStringLiteral("Восстановлено параметров: %1. Перезапустите Mora для полного применения.")
            .arg(values.size()));
    });
    dialog->show();
}

void showSettings(QWidget *parent)
{
    QSettings settings(QString::fromLatin1(kOrganization), QString::fromLatin1(kApplication));
    auto *dialog = makePanel(QStringLiteral("DAK Settings · Mora"), parent, QSize(760, 560));
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("SETTINGS & CUSTOMIZATION"), QStringLiteral("Настройки и персонализация"),
        QStringLiteral("Системная палитра DAK остаётся единой: чёрный, белый и жёлтый."), dialog);

    auto *form = new QFormLayout;
    auto *scale = new QSpinBox(dialog);
    scale->setRange(80, 140);
    scale->setSingleStep(5);
    scale->setSuffix(QStringLiteral(" %"));
    scale->setValue(settings.value(QStringLiteral("ui/scale-percent"), 100).toInt());
    auto *density = new QComboBox(dialog);
    density->addItem(QStringLiteral("Комфортная"), QStringLiteral("comfortable"));
    density->addItem(QStringLiteral("Компактная"), QStringLiteral("compact"));
    const int densityIndex = density->findData(settings.value(QStringLiteral("ui/density"), QStringLiteral("comfortable")));
    density->setCurrentIndex(densityIndex >= 0 ? densityIndex : 0);
    auto *reducedMotion = new QCheckBox(QStringLiteral("Уменьшить анимацию"), dialog);
    reducedMotion->setChecked(settings.value(QStringLiteral("appearance/reduced-motion"), false).toBool());

    form->addRow(QStringLiteral("Масштаб интерфейса"), scale);
    form->addRow(QStringLiteral("Плотность"), density);
    form->addRow(QStringLiteral("Доступность"), reducedMotion);
    layout->addLayout(form);

    auto *buttons = new QHBoxLayout;
    auto *save = new QPushButton(QStringLiteral("Сохранить настройки"), dialog);
    setPrimary(save);
    auto *close = new QPushButton(QStringLiteral("Закрыть"), dialog);
    buttons->addWidget(save);
    buttons->addWidget(close);
    buttons->addStretch();
    layout->addLayout(buttons);
    QObject::connect(close, &QPushButton::clicked, dialog, &QDialog::accept);
    QObject::connect(save, &QPushButton::clicked, dialog,
        [scale, density, reducedMotion, dialog] {
            QSettings output(QString::fromLatin1(kOrganization), QString::fromLatin1(kApplication));
            output.setValue(QStringLiteral("ui/scale-percent"), scale->value());
            output.setValue(QStringLiteral("ui/density"), density->currentData().toString());
            output.setValue(QStringLiteral("appearance/reduced-motion"), reducedMotion->isChecked());
            output.sync();
            if (output.status() != QSettings::NoError) {
                QMessageBox::warning(dialog, QStringLiteral("DAK Settings"),
                    QStringLiteral("Не удалось сохранить настройки текущего профиля."));
                return;
            }

            static const QFont baseFont = qApp->font();
            QFont nextFont = baseFont;
            const qreal baseSize = baseFont.pointSizeF() > 0.0 ? baseFont.pointSizeF() : 9.0;
            nextFont.setPointSizeF(qBound(7.0, baseSize * static_cast<qreal>(scale->value()) / 100.0, 18.0));
            qApp->setFont(nextFont);
            QMessageBox::information(dialog, QStringLiteral("DAK Settings"),
                QStringLiteral("Настройки сохранены. Масштаб применён к текущему host-приложению."));
        });
    dialog->show();
}

void showControlCenter(QWidget *parent)
{
    auto *dialog = makePanel(QStringLiteral("Control Center · DAK"), parent, QSize(860, 600));
    auto *layout = new QVBoxLayout(dialog);
    addHeading(layout, QStringLiteral("CONTROL CENTER"), QStringLiteral("Центр управления"),
        QStringLiteral("Быстрый доступ к приложениям, рабочим профилям и локальным параметрам."), dialog);

    const std::array<std::array<QString, 3>, 6> actions{{
        {QStringLiteral("Настройки"), QStringLiteral("settings-v2"), QStringLiteral("dak-settings")},
        {QStringLiteral("Монитор системы"), QStringLiteral("system-monitor"), QStringLiteral("system-monitor")},
        {QStringLiteral("Reaper Terminal"), QStringLiteral("terminal"), QStringLiteral("reaper-terminal")},
        {QStringLiteral("Рабочие пространства"), QStringLiteral("workspaces"), QStringLiteral("workspaces")},
        {QStringLiteral("Проводник"), QStringLiteral("file-manager"), QStringLiteral("expedition")},
        {QStringLiteral("Kavun Gallery"), QStringLiteral("gallery"), QStringLiteral("kavun")}
    }};
    auto *grid = new QGridLayout;
    for (std::size_t index = 0; index < actions.size(); ++index) {
        const auto &entry = actions[index];
        auto *button = new QPushButton(entry[0], dialog);
        button->setMinimumHeight(74);
        if (index == 0 || index == 1) setPrimary(button);
        QObject::connect(button, &QPushButton::clicked, dialog, [dialog, parent, entry] {
            dialog->hide();
            NativeApps::open(entry[1], entry[2], entry[0], parent);
            dialog->show();
        });
        grid->addWidget(button, static_cast<int>(index / 2), static_cast<int>(index % 2));
    }
    layout->addLayout(grid);
    auto *note = new QLabel(QStringLiteral(
        "Статус показывает host-оболочку. Ядро DAK пока не предоставляет полноценную пользовательскую сессию или kernel-owned compositor."),
        dialog);
    note->setWordWrap(true);
    note->setObjectName(QStringLiteral("muted"));
    layout->addWidget(note);
    dialog->show();
}

} // namespace

namespace MoraV3Panels {

bool open(const QString &action, const QString &appId, const QString &appName, QWidget *parent)
{
    Q_UNUSED(appId);
    Q_UNUSED(appName);

    if (action == QStringLiteral("app-catalog-v2")) {
        showAppCatalog(parent);
    } else if (action == QStringLiteral("terminal")) {
        showTerminal(parent);
    } else if (action == QStringLiteral("workspaces")) {
        showWorkspaces(parent);
    } else if (action == QStringLiteral("system-monitor")) {
        showSystemMonitor(parent);
    } else if (action == QStringLiteral("gallery")) {
        showGallery(parent);
    } else if (action == QStringLiteral("media-studio")) {
        showMediaStudio(parent);
    } else if (action == QStringLiteral("cloud-backup")) {
        showCloudBackup(parent);
    } else if (action == QStringLiteral("settings-v2")) {
        showSettings(parent);
    } else if (action == QStringLiteral("control-center")) {
        showControlCenter(parent);
    } else {
        return false;
    }
    return true;
}

} // namespace MoraV3Panels
