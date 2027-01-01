#include <QAbstractItemView>
#include "native_apps.hpp"
#include "office_suite.hpp"
#include "game_catalog.hpp"
#include "desktop_preferences.h"
#include "mora_v3_panels.hpp"
#include "native_hardware_panels.hpp"
#include "system_center.hpp"
#include "file_workbench.hpp"
#include "virtualization_lab.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QFrame>
#include <QGridLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFont>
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
#include <QScrollArea>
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
#include <QTabWidget>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QTreeView>
#include <QVBoxLayout>
#include <memory>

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

void NativeApps::open(const QString &action, const QString &appId, const QString &appName,
                      const QString &repositoryRoot, QWidget *parent)
{
    if (NativeProductPanels::handles(appId)) {
        NativeProductPanels::open(appId, appName, repositoryRoot, parent);
        return;
    }
    if (action == QStringLiteral("system-center")) {
        showSystemCenter(repositoryRoot, parent);
    } else if (action == QStringLiteral("browser")) {
#ifdef Q_OS_WIN
        const QString browserPath = QDir(repositoryRoot).filePath(QStringLiteral("release/bin/dak-browser.exe"));
#else
        const QString browserPath = QDir(repositoryRoot).filePath(QStringLiteral("release/bin/dak-browser"));
#endif
        const QString canonicalRoot = QFileInfo(repositoryRoot).canonicalFilePath();
        const QFileInfo browserInfo(browserPath);
        const QString canonicalBrowser = browserInfo.canonicalFilePath();
        const QString relative = canonicalRoot.isEmpty() || canonicalBrowser.isEmpty()
            ? QString() : QDir::fromNativeSeparators(QDir(canonicalRoot).relativeFilePath(canonicalBrowser));
        const bool insidePackage = !relative.isEmpty()
            && relative != QStringLiteral("..")
            && !relative.startsWith(QStringLiteral("../"))
            && !QDir::isAbsolutePath(relative);
#ifdef Q_OS_WIN
        const bool executableReady = browserInfo.isFile();
#else
        const bool executableReady = browserInfo.isFile() && browserInfo.isExecutable();
#endif
        if (!insidePackage || !executableReady || browserInfo.isSymLink()) {
            QMessageBox::information(parent, appName,
                QStringLiteral("Glassinecracks is not installed yet. Build and install the optional Qt WebEngine target first."));
            return;
        }
        if (!QProcess::startDetached(canonicalBrowser, QStringList{}, canonicalRoot)) {
            QMessageBox::warning(parent, appName,
                QStringLiteral("The Glassinecracks process could not be started."));
        }
    } else if (action == QStringLiteral("virtualization-lab")) {
        showVirtualizationLab(parent);
    } else if (action == QStringLiteral("gaming-center")) {
        showGamingCenter(repositoryRoot, appId, parent);
    } else if (action == QStringLiteral("virtual-machine-center")) {
        showVirtualMachineCenter(parent);
    } else if (action == QStringLiteral("security-status")) {
        showSecurityCenter(repositoryRoot, parent);
    } else if (action == QStringLiteral("system-overview")
        || action == QStringLiteral("release-status") || action == QStringLiteral("performance-status")
        || action == QStringLiteral("app-catalog")) {
        showSystemOverview(parent);
    } else if (action == QStringLiteral("settings")) {
        showSettings(parent);
    } else if (action == QStringLiteral("office-suite")) {
        MoraOffice::open(repositoryRoot, parent);
    } else if (action == QStringLiteral("duck-system-panel")) {
        showDuckSystemPanel(appId, appName, repositoryRoot, parent);
    } else if (action == QStringLiteral("file-manager")) {
        showFileManager(parent);
    } else if (action == QStringLiteral("executable-inspector")) {
        showExecutableInspector(parent);
    } else if (action == QStringLiteral("archive-inspector")) {
        showFileInspector(parent, false);
    } else if (action == QStringLiteral("file-verifier")) {
        showFileInspector(parent, true);
    } else if (action == QStringLiteral("application-forge")) {
        showApplicationForge(parent);
    } else if (action == QStringLiteral("notes")) {
        showNotes(appId, appName, parent);
    } else if (action == QStringLiteral("local-collection")) {
        showLocalCollection(appId, appName, parent);
    } else if (action == QStringLiteral("calculator")) {
        showCalculator(parent);
    } else if (action == QStringLiteral("browser")) {
#ifdef Q_OS_WIN
        const QString browserFileName = QStringLiteral("dak-browser.exe");
#else
        const QString browserFileName = QStringLiteral("dak-browser");
#endif
        const QStringList browserCandidates{
            QDir(repositoryRoot).filePath(QStringLiteral("release/bin/") + browserFileName),
            QDir(repositoryRoot).filePath(QStringLiteral("usr/bin/") + browserFileName)
        };
        const QString canonicalRoot = QFileInfo(repositoryRoot).canonicalFilePath();
        QString canonicalBrowser;
        for (const QString &candidate : browserCandidates) {
            const QFileInfo browserInfo(candidate);
            const QString candidatePath = browserInfo.canonicalFilePath();
            const QString relativeBrowser = canonicalRoot.isEmpty() || candidatePath.isEmpty()
                ? QString()
                : QDir::fromNativeSeparators(QDir(canonicalRoot).relativeFilePath(candidatePath));
            const bool insideRoot = !relativeBrowser.isEmpty()
                && relativeBrowser != QStringLiteral("..")
                && !relativeBrowser.startsWith(QStringLiteral("../"))
                && !QDir::isAbsolutePath(relativeBrowser);
#ifdef Q_OS_WIN
            const bool executableReady = browserInfo.isFile();
#else
            const bool executableReady = browserInfo.isFile() && browserInfo.isExecutable();
#endif
            if (executableReady && !browserInfo.isSymLink() && insideRoot) {
                canonicalBrowser = candidatePath;
                break;
            }
        }
        if (canonicalBrowser.isEmpty()) {
            QMessageBox::warning(parent, appName,
                QStringLiteral("DAK Browser ещё не собран или не установлен внутри каталога DAK. "
                               "Соберите цель dak-browser с Qt WebEngine."));
            return;
        }
        if (!QProcess::startDetached(canonicalBrowser, {}, canonicalRoot)) {
            QMessageBox::critical(parent, appName,
                QStringLiteral("Не удалось запустить DAK Browser. Проверьте Qt WebEngine и системные библиотеки."));
        }
    } else if (action == QStringLiteral("clock")) {
        auto *dialog = makeDialog(QStringLiteral("DAK Clock"), parent);
        auto *layout = new QVBoxLayout(dialog);
        auto *time = new QLabel(dialog);
        time->setAlignment(Qt::AlignCenter);
        time->setWordWrap(true);
        QFont clockFont = time->font();
        clockFont.setPixelSize(64);
        clockFont.setWeight(QFont::Bold);
        time->setFont(clockFont);
        time->setStyleSheet(QStringLiteral("color:#ffd400;"));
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
    } else if (action.startsWith(QStringLiteral("sovereign-"))) {
        SovereignApps::open(action, repositoryRoot, parent);
    } else {
        QMessageBox::information(parent, appName,
            QStringLiteral("%1 is present in the historical application catalogue, but its native application service has not been ported yet.\n\nThe native shell does not open a browser or pretend a prototype is a finished application.").arg(appName));
    }
}

void NativeApps::showDuckSystemPanel(const QString &appId, const QString &appName,
                                     const QString &repositoryRoot, QWidget *parent)
{
    auto *dialog = makeDialog(appName, parent);
    dialog->resize(960, 680);
    dialog->setMinimumSize(720, 520);
    dialog->setStyleSheet(QStringLiteral(
        "QDialog{background:#080a0a;color:#f7f7f2;}"
        "QLabel{color:#f7f7f2;}"
        "QLineEdit,QComboBox,QSpinBox,QListWidget{background:#111515;color:#fff;"
        "border:1px solid rgba(255,212,0,.28);border-radius:8px;padding:8px;}"
        "QPushButton{background:#f2cc30;color:#17150a;border:1px solid #ffe36b;"
        "border-radius:8px;padding:9px 14px;font-weight:700;}"
        "QPushButton:hover{background:#ffe36b;}"
        "QPushButton:disabled{color:#777;background:#262626;border-color:#383838;}"
        "QCheckBox{spacing:9px;color:#eee;}"
        "QListWidget::item{padding:7px;border-bottom:1px solid #242828;}"
        "QListWidget::item:selected{background:#342d0c;color:#ffe36b;}"
    ));

    auto *layout = new QVBoxLayout(dialog);
    auto *kicker = new QLabel(QStringLiteral("DUCK OS  /  SYSTEM APPLICATION"), dialog);
    kicker->setStyleSheet(QStringLiteral("color:#e8c84e;font-size:10px;font-weight:800;letter-spacing:2px;"));
    auto *title = new QLabel(appName, dialog);
    QFont titleFont = title->font();
    titleFont.setPixelSize(26);
    titleFont.setWeight(QFont::Bold);
    title->setFont(titleFont);
    auto *description = new QLabel(dialog);
    description->setWordWrap(true);
    description->setStyleSheet(QStringLiteral("color:rgba(255,255,255,.64);"));
    layout->addWidget(kicker);
    layout->addWidget(title);
    layout->addWidget(description);

    auto *content = new QWidget(dialog);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 10, 0, 0);
    layout->addWidget(content, 1);
    auto *status = new QLabel(dialog);
    status->setWordWrap(true);
    status->setStyleSheet(QStringLiteral("color:#e5c84e;padding:8px 0;"));
    layout->addWidget(status);

    const auto addSectionTitle = [contentLayout](const QString &text) {
        auto *label = new QLabel(text, contentLayout->parentWidget());
        label->setStyleSheet(QStringLiteral(
            "color:#e8c84e;font-size:11px;font-weight:800;letter-spacing:1px;"
            "padding:9px 0 4px;border-bottom:1px solid rgba(255,212,0,.22);"));
        contentLayout->addWidget(label);
    };

    if (appId == QStringLiteral("general-settings")) {
        description->setText(QStringLiteral("Сведения о host-среде и основные характеристики рабочего места."));
        addSectionTitle(QStringLiteral("СВЕДЕНИЯ ОБ УСТРОЙСТВЕ"));
        auto *form = new QFormLayout;
        form->addRow(QStringLiteral("Платформа"), new QLabel(QSysInfo::prettyProductName(), content));
        form->addRow(QStringLiteral("Тип системы"), new QLabel(QSysInfo::productType(), content));
        form->addRow(QStringLiteral("Версия host"), new QLabel(QSysInfo::productVersion(), content));
        form->addRow(QStringLiteral("Архитектура CPU"), new QLabel(QSysInfo::currentCpuArchitecture(), content));
        const QStorageInfo rootStorage = QStorageInfo::root();
        const QString freeSpace = rootStorage.isValid()
            ? QStringLiteral("%1 GiB").arg(static_cast<double>(rootStorage.bytesAvailable()) / (1024.0 * 1024.0 * 1024.0), 0, 'f', 1)
            : QStringLiteral("Недоступно");
        form->addRow(QStringLiteral("Свободное место host"), new QLabel(freeSpace, content));
        contentLayout->addLayout(form);
        status->setText(QStringLiteral("Показаны реальные сведения host-платформы. Драйверы, питание и параметры ядра не изменялись."));
    } else if (appId == QStringLiteral("accounts")) {
        description->setText(QStringLiteral("Локальные профили Mora. Эта панель не создаёт системные аккаунты Duck и не хранит пароли."));
        addSectionTitle(QStringLiteral("ПРОФИЛИ MORA"));
        auto *list = new QListWidget(content);
        list->setSelectionMode(QAbstractItemView::SingleSelection);
        contentLayout->addWidget(list, 1);
        auto *name = new QLineEdit(content);
        name->setMaxLength(48);
        name->setPlaceholderText(QStringLiteral("Имя нового профиля"));
        auto *role = new QComboBox(content);
        role->addItem(QStringLiteral("Стандартный профиль"), QStringLiteral("standard"));
        role->addItem(QStringLiteral("Администратор профиля"), QStringLiteral("profile-admin"));
        auto *form = new QHBoxLayout;
        form->addWidget(name, 2);
        form->addWidget(role, 1);
        auto *add = new QPushButton(QStringLiteral("＋ Создать"), content);
        form->addWidget(add);
        contentLayout->addLayout(form);
        auto *actions = new QHBoxLayout;
        auto *activate = new QPushButton(QStringLiteral("Сделать активным"), content);
        auto *remove = new QPushButton(QStringLiteral("Удалить профиль"), content);
        actions->addWidget(activate);
        actions->addWidget(remove);
        contentLayout->addLayout(actions);

        const auto refresh = [list] {
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Mora Profiles"));
            QStringList profiles = settings.value(QStringLiteral("profiles")).toStringList();
            if (profiles.isEmpty()) {
                profiles.append(QStringLiteral("Основной пользователь"));
                settings.setValue(QStringLiteral("profiles"), profiles);
            }
            const QString active = settings.value(QStringLiteral("active"), profiles.first()).toString();
            list->clear();
            for (const QString &profile : profiles) {
                const QString roleId = settings.value(QStringLiteral("roles/") + profile, QStringLiteral("owner")).toString();
                const QString roleName = roleId == QStringLiteral("owner") ? QStringLiteral("Владелец профиля")
                    : (roleId == QStringLiteral("profile-admin") ? QStringLiteral("Администратор профиля")
                                                                  : QStringLiteral("Стандартный профиль"));
                auto *item = new QListWidgetItem(profile + QStringLiteral("   ·   ") + roleName, list);
                item->setData(Qt::UserRole, profile);
                if (profile == active) item->setText(item->text() + QStringLiteral("   ·   ACTIVE"));
            }
            if (list->count() > 0) list->setCurrentRow(0);
        };
        refresh();
        QObject::connect(add, &QPushButton::clicked, dialog, [name, role, status, refresh] {
            const QString value = name->text().trimmed().simplified();
            if (value.isEmpty() || value.size() > 48) {
                status->setText(QStringLiteral("Имя профиля должно содержать от 1 до 48 символов."));
                return;
            }
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Mora Profiles"));
            QStringList profiles = settings.value(QStringLiteral("profiles")).toStringList();
            if (profiles.isEmpty()) profiles.append(QStringLiteral("Основной пользователь"));
            if (profiles.size() >= 12 || profiles.contains(value, Qt::CaseInsensitive)) {
                status->setText(QStringLiteral("Профиль уже существует или достигнут лимит в 12 записей."));
                return;
            }
            profiles.append(value);
            settings.setValue(QStringLiteral("profiles"), profiles);
            settings.setValue(QStringLiteral("roles/") + value, role->currentData().toString());
            name->clear();
            refresh();
            status->setText(QStringLiteral("Профиль сохранён локально в Mora. Аутентификация ОС не менялась."));
        });
        QObject::connect(activate, &QPushButton::clicked, dialog, [list, status, refresh] {
            const auto *item = list->currentItem();
            if (!item) return;
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Mora Profiles"));
            settings.setValue(QStringLiteral("active"), item->data(Qt::UserRole).toString());
            refresh();
            status->setText(QStringLiteral("Активный профиль Mora обновлён."));
        });
        QObject::connect(remove, &QPushButton::clicked, dialog, [list, status, refresh] {
            const auto *item = list->currentItem();
            if (!item) return;
            const QString selected = item->data(Qt::UserRole).toString();
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Mora Profiles"));
            const QString active = settings.value(QStringLiteral("active"), QStringLiteral("Основной пользователь")).toString();
            if (selected == QStringLiteral("Основной пользователь") || selected == active) {
                status->setText(QStringLiteral("Нельзя удалить основной или активный профиль."));
                return;
            }
            QStringList profiles = settings.value(QStringLiteral("profiles")).toStringList();
            profiles.removeAll(selected);
            settings.setValue(QStringLiteral("profiles"), profiles);
            settings.remove(QStringLiteral("roles/") + selected);
            refresh();
            status->setText(QStringLiteral("Профиль удалён из локального списка Mora."));
        });
        status->setText(QStringLiteral("Локальные профили Mora. Это не системные логины и не граница безопасности ОС."));
    } else if (appId == QStringLiteral("rescue-scan")) {
        description->setText(QStringLiteral("Read-only проверка файловой структуры пакета DAK и доступности хранилища."));
        addSectionTitle(QStringLiteral("ПРОВЕРКИ ЦЕЛОСТНОСТИ"));
        auto *results = new QListWidget(content);
        contentLayout->addWidget(results, 1);
        auto *run = new QPushButton(QStringLiteral("Запустить быструю проверку"), content);
        contentLayout->addWidget(run);
        QObject::connect(run, &QPushButton::clicked, dialog, [results, status, repositoryRoot] {
            const QStringList paths{
                QStringLiteral("mora/apps.json"),
                QStringLiteral("desktop/wallpapers/wallpapers.v1.json"),
                QStringLiteral("ecosystem/mora/app.js"),
                QStringLiteral("ecosystem/mora/duck-system-apps.js"),
                QStringLiteral("ecosystem/mora/duck-system-apps.css")
            };
            results->clear();
            int passed = 0;
            const QDir root(repositoryRoot);
            for (const QString &relative : paths) {
                const QFileInfo info(root.filePath(relative));
                const bool ok = info.exists() && info.isFile() && info.size() > 0;
                if (ok) ++passed;
                auto *item = new QListWidgetItem((ok ? QStringLiteral("●  OK   ") : QStringLiteral("●  MISSING   "))
                    + relative, results);
                item->setForeground(QBrush(ok ? QColor(QStringLiteral("#55df83")) : QColor(QStringLiteral("#f1bd4b"))));
            }
            const QStorageInfo volume = QStorageInfo::root();
            const bool storageOk = volume.isValid() && volume.isReady();
            if (storageOk) ++passed;
            results->addItem((storageOk ? QStringLiteral("●  OK   ") : QStringLiteral("●  UNKNOWN   "))
                + QStringLiteral("Host storage availability"));
            status->setText(QStringLiteral("%1 из %2 проверок пройдены. Проверка только читает метаданные; автоматическое исправление системных файлов не выполняется.")
                .arg(passed).arg(paths.size() + 1));
        });
        status->setText(QStringLiteral("Нажмите «Запустить». Проверка не удаляет и не изменяет файлы."));
    } else if (appId == QStringLiteral("emergency")) {
        description->setText(QStringLiteral("Аварийные действия ограничены локальными настройками Mora."));
        addSectionTitle(QStringLiteral("ВОССТАНОВЛЕНИЕ ПРОФИЛЯ"));
        auto *safeMode = new QPushButton(QStringLiteral("Включить безопасное оформление"), content);
        auto *backup = new QPushButton(QStringLiteral("Экспортировать резервную копию"), content);
        contentLayout->addWidget(safeMode);
        contentLayout->addWidget(backup);
        QObject::connect(safeMode, &QPushButton::clicked, dialog, [status] {
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
            settings.setValue(QStringLiteral("appearance/reduced-motion"), true);
            settings.setValue(QStringLiteral("appearance/high-contrast"), true);
            settings.setValue(QStringLiteral("appearance/theme"), QStringLiteral("dark"));
            settings.setValue(QStringLiteral("appearance/wallpaper"), QStringLiteral("mora-expedition"));
            status->setText(QStringLiteral("Безопасные предпочтения Mora сохранены. Перезапуск или изменение загрузчика не выполнялись."));
        });
        QObject::connect(backup, &QPushButton::clicked, dialog, [status, dialog] {
            const QString path = QFileDialog::getSaveFileName(dialog,
                QStringLiteral("Экспорт параметров Duck Mora"), QStringLiteral("duck-mora-recovery.json"),
                QStringLiteral("JSON (*.json)"));
            if (path.isEmpty()) return;
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
            QJsonObject appearance;
            for (const QString &key : settings.allKeys()) {
                if (!key.startsWith(QStringLiteral("appearance/"))) continue;
                appearance.insert(key, settings.value(key).toString());
            }
            QJsonObject document;
            document.insert(QStringLiteral("contract"), QStringLiteral("duckos.native.mora-recovery.v1"));
            document.insert(QStringLiteral("version"), 1);
            document.insert(QStringLiteral("appearance"), appearance);
            const QByteArray payload = QJsonDocument(document).toJson(QJsonDocument::Indented);
            QSaveFile output(path);
            if (!output.open(QIODevice::WriteOnly) || output.write(payload) != payload.size() || !output.commit()) {
                status->setText(QStringLiteral("Не удалось записать резервную копию: %1").arg(output.errorString()));
                return;
            }
            status->setText(QStringLiteral("Резервная копия параметров оформления сохранена."));
        });
        status->setText(QStringLiteral("Резервная копия содержит только настройки оформления. Разделы и загрузчик не затрагиваются."));
    } else if (appId == QStringLiteral("live-wallpapers")) {
        description->setText(QStringLiteral("Каталог локальных оригинальных SVG-обоев Duck."));
        addSectionTitle(QStringLiteral("DUCK SIGNATURE WALLPAPERS"));
        auto *list = new QListWidget(content);
        const QList<QPair<QString, QString>> wallpapers{
            {QStringLiteral("mora-expedition"), QStringLiteral("00-mora-expedition.svg · Экспедиция за горизонтом")},
            {QStringLiteral("quiet-orbit"), QStringLiteral("01-quiet-orbit.svg · Тихая орбита")},
            {QStringLiteral("soft-eclipse"), QStringLiteral("02-soft-eclipse.svg · Мягкое затмение")},
            {QStringLiteral("asteroid-survey"), QStringLiteral("03-asteroid-survey.svg · Карта астероидов")},
            {QStringLiteral("deep-field"), QStringLiteral("04-deep-field.svg · Глубокое поле")},
            {QStringLiteral("monolith-geometry"), QStringLiteral("05-monolith-geometry.svg · Геометрия монолита")},
            {QStringLiteral("lunar-contours"), QStringLiteral("06-lunar-contours.svg · Лунные контуры")},
            {QStringLiteral("binary-horizon"), QStringLiteral("07-binary-horizon.svg · Двойной горизонт")},
            {QStringLiteral("navigation-mesh"), QStringLiteral("08-navigation-mesh.svg · Навигационная сетка")},
            {QStringLiteral("signal-circuit"), QStringLiteral("09-signal-circuit.svg · Тихая схема")},
            {QStringLiteral("nebula-drift"), QStringLiteral("10-nebula-drift.svg · Туманность")},
            {QStringLiteral("solar-compass"), QStringLiteral("11-solar-compass.svg · Солнечный компас")},
            {QStringLiteral("dark-matter"), QStringLiteral("12-dark-matter.svg · Тёмная материя")}
        };
        const QDir root(QDir(repositoryRoot).filePath(QStringLiteral("desktop/wallpapers")));
        for (const auto &wallpaper : wallpapers) {
            auto *item = new QListWidgetItem(wallpaper.second, list);
            item->setData(Qt::UserRole, wallpaper.first);
            item->setData(Qt::UserRole + 1, root.filePath(wallpaper.second.left(2) + QLatin1Char('-') + wallpaper.second.mid(6, wallpaper.second.indexOf(QStringLiteral(" · ")) - 6)));
        }
        contentLayout->addWidget(list, 1);
        auto *apply = new QPushButton(QStringLiteral("Сохранить выбор обоев"), content);
        contentLayout->addWidget(apply);
        QObject::connect(apply, &QPushButton::clicked, dialog, [list, status] {
            const auto *item = list->currentItem();
            if (!item) {
                status->setText(QStringLiteral("Сначала выберите сцену."));
                return;
            }
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
            settings.setValue(QStringLiteral("appearance/wallpaper"), item->data(Qt::UserRole).toString());
            status->setText(QStringLiteral("Выбор сохранён в настройках host-профиля. Для отображения в Qt-композиторе нужен wallpaper provider."));
        });
        if (list->count() > 0) list->setCurrentRow(0);
        status->setText(QStringLiteral("13 оригинальных вариантов. Выбор сохраняется; этот диалог не подменяет compositor wallpaper engine."));
    } else if (appId == QStringLiteral("personalization")) {
        description->setText(QStringLiteral("Оформление host-профиля Duck с фиксированным фирменным жёлтым акцентом."));
        addSectionTitle(QStringLiteral("ТЕМА И ДОСТУПНОСТЬ"));
        QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
        auto *form = new QFormLayout;
        auto *theme = new QComboBox(content);
        theme->addItem(QStringLiteral("Тёмная"), QStringLiteral("dark"));
        theme->addItem(QStringLiteral("Светлая"), QStringLiteral("light"));
        const int themeIndex = theme->findData(settings.value(QStringLiteral("appearance/theme"), QStringLiteral("dark")));
        theme->setCurrentIndex(themeIndex >= 0 ? themeIndex : 0);
        auto *scale = new QSpinBox(content);
        scale->setRange(90, 120);
        scale->setSingleStep(5);
        scale->setSuffix(QStringLiteral("%"));
        scale->setValue(settings.value(QStringLiteral("appearance/scale"), 100).toInt());
        auto *reducedMotion = new QCheckBox(QStringLiteral("Уменьшить анимацию"), content);
        reducedMotion->setChecked(settings.value(QStringLiteral("appearance/reduced-motion"), false).toBool());
        auto *highContrast = new QCheckBox(QStringLiteral("Высокая контрастность"), content);
        highContrast->setChecked(settings.value(QStringLiteral("appearance/high-contrast"), false).toBool());
        form->addRow(QStringLiteral("Тема"), theme);
        form->addRow(QStringLiteral("Масштаб"), scale);
        form->addRow(QStringLiteral("Доступность"), reducedMotion);
        form->addRow(QString(), highContrast);
        contentLayout->addLayout(form);
        auto *apply = new QPushButton(QStringLiteral("Применить оформление"), content);
        contentLayout->addWidget(apply);
        QObject::connect(apply, &QPushButton::clicked, dialog,
            [theme, scale, reducedMotion, highContrast, status] {
                QSettings output(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
                output.setValue(QStringLiteral("appearance/theme"), theme->currentData().toString());
                output.setValue(QStringLiteral("appearance/scale"), scale->value());
                output.setValue(QStringLiteral("appearance/reduced-motion"), reducedMotion->isChecked());
                output.setValue(QStringLiteral("appearance/high-contrast"), highContrast->isChecked());
                output.setValue(QStringLiteral("appearance/accent"), QStringLiteral("#FFD400"));
                status->setText(QStringLiteral("Параметры сохранены в native host-профиле. Применение к композитору зависит от его theme provider."));
            });
        status->setText(QStringLiteral("Фирменная палитра Duck: чёрный, белый и жёлтый. Изменение темы сохраняется локально."));
    } else {
        description->setText(QStringLiteral("Системная панель Duck."));
        status->setText(QStringLiteral("Для этого приложения ещё не выбран доступный native provider."));
    }

    dialog->show();
}



void NativeApps::showLocalCollection(const QString &appId, const QString &title, QWidget *parent)
{
    static const QRegularExpression safeId(QStringLiteral("^[a-z0-9-]{1,64}$"));
    if (!safeId.match(appId).hasMatch()) {
        QMessageBox::warning(parent, QStringLiteral("DAK"), QStringLiteral("Invalid local application identifier."));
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
            QMessageBox::warning(dialog, QStringLiteral("DAK"), QStringLiteral("Local collection is larger than the 1 MiB safety limit."));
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
                QMessageBox::warning(dialog, QStringLiteral("DAK"), QStringLiteral("Local data is invalid JSON and was not loaded."));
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
            QMessageBox::warning(dialog, QStringLiteral("DAK"), QStringLiteral("Collection is limited to 500 entries."));
            return;
        }
        QJsonArray entries;
        for (int index = 0; index < list->count(); ++index)
            entries.append(list->item(index)->text());
        QSaveFile output(fileName);
        if (!output.open(QIODevice::WriteOnly)) {
            QMessageBox::warning(dialog, QStringLiteral("DAK"), output.errorString());
            return;
        }
        const QByteArray payload = QJsonDocument(entries).toJson(QJsonDocument::Compact);
        if (output.write(payload) != payload.size() || !output.commit()) {
            QMessageBox::warning(dialog, QStringLiteral("DAK"), output.errorString());
            return;
        }
        QMessageBox::information(dialog, QStringLiteral("DAK"), QStringLiteral("Сохранено локально."));
    };

    const auto addEntry = [editor, list, dialog] {
        const QString value = editor->text().trimmed();
        if (value.isEmpty()) return;
        if (list->count() >= 500) {
            QMessageBox::warning(dialog, QStringLiteral("DAK"), QStringLiteral("Collection is limited to 500 entries."));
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
            QMessageBox::warning(dialog, QStringLiteral("DAK"), output.errorString());
            return;
        }
        output.write(editor->toPlainText().toUtf8());
        QMessageBox::information(dialog, QStringLiteral("DAK"), QStringLiteral("Сохранено локально."));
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
    const QString savedAccent = settings.value(QStringLiteral("appearance/accent"), QStringLiteral("#ffd400")).toString();
    const int current = accent->findData(savedAccent);
    accent->setCurrentIndex(current >= 0 ? current : 0);

    auto *reducedMotion = new QCheckBox(QStringLiteral("Уменьшить анимацию"), dialog);
    reducedMotion->setChecked(settings.value(QStringLiteral("appearance/reduced-motion"), false).toBool());
    form->addRow(QStringLiteral("Акцент оболочки"), accent);
    form->addRow(QStringLiteral("Доступность"), reducedMotion);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Close, dialog);
    auto *importButton = buttons->addButton(QStringLiteral("Импорт…"), QDialogButtonBox::ActionRole);
    auto *exportButton = buttons->addButton(QStringLiteral("Экспорт…"), QDialogButtonBox::ActionRole);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);

    QObject::connect(exportButton, &QPushButton::clicked, dialog,
        [accent, reducedMotion, dialog] {
            const QString path = QFileDialog::getSaveFileName(
                dialog, QStringLiteral("Экспорт настроек DAK"),
                QStringLiteral("dak-native-preferences.json"),
                QStringLiteral("JSON (*.json)"));
            if (path.isEmpty()) return;

            QJsonObject document;
            document.insert(QStringLiteral("contract"), QStringLiteral("dak.native.preferences.v1"));
            document.insert(QStringLiteral("version"), 1);
            document.insert(QStringLiteral("accent"), accent->currentIndex());
            document.insert(QStringLiteral("reducedMotion"), reducedMotion->isChecked());
            const QByteArray payload = QJsonDocument(document).toJson(QJsonDocument::Indented);
            if (payload.size() > 64 * 1024) {
                QMessageBox::warning(dialog, QStringLiteral("SetupUP"),
                    QStringLiteral("Экспорт отклонён: размер настроек превышает 64 КиБ."));
                return;
            }

            QSaveFile output(path);
            if (!output.open(QIODevice::WriteOnly)
                || output.write(payload) != payload.size()
                || !output.commit()) {
                QMessageBox::warning(dialog, QStringLiteral("SetupUP"),
                    QStringLiteral("Не удалось сохранить настройки: %1").arg(output.errorString()));
                return;
            }
            QMessageBox::information(dialog, QStringLiteral("SetupUP"),
                QStringLiteral("Резервная копия настроек создана."));
        });

    QObject::connect(importButton, &QPushButton::clicked, dialog,
        [accent, reducedMotion, dialog] {
            const QString path = QFileDialog::getOpenFileName(
                dialog, QStringLiteral("Импорт настроек DAK"), QDir::homePath(),
                QStringLiteral("JSON (*.json)"));
            if (path.isEmpty()) return;

            QFile input(path);
            if (!input.open(QIODevice::ReadOnly) || input.size() > 64 * 1024) {
                QMessageBox::warning(dialog, QStringLiteral("SetupUP"),
                    QStringLiteral("Импорт отклонён: файл недоступен или превышает 64 КиБ."));
                return;
            }

            QJsonParseError parseError;
            const QJsonDocument parsed = QJsonDocument::fromJson(input.readAll(), &parseError);
            if (parseError.error != QJsonParseError::NoError || !parsed.isObject()) {
                QMessageBox::warning(dialog, QStringLiteral("SetupUP"),
                    QStringLiteral("Импорт отклонён: некорректный JSON."));
                return;
            }

            const QJsonObject object = parsed.object();
            const QJsonValue versionValue = object.value(QStringLiteral("version"));
            const QJsonValue accentValue = object.value(QStringLiteral("accent"));
            const QJsonValue motionValue = object.value(QStringLiteral("reducedMotion"));
            if (object.value(QStringLiteral("contract")).toString()
                    != QStringLiteral("dak.native.preferences.v1")
                || !versionValue.isDouble() || versionValue.toInt(-1) != 1
                || !accentValue.isDouble() || accentValue.toInt(-1) < 0
                || accentValue.toInt(-1) > 2
                || accentValue.toDouble() != static_cast<double>(accentValue.toInt(-1))
                || !motionValue.isBool()) {
                QMessageBox::warning(dialog, QStringLiteral("SetupUP"),
                    QStringLiteral("Импорт отклонён: версия или значения не поддерживаются."));
                return;
            }

            dak_desktop_preferences_v1 preferences{};
            dak_desktop_preferences_default(&preferences);
            preferences.accent = static_cast<uint32_t>(accentValue.toInt());
            preferences.flags = motionValue.toBool()
                ? static_cast<uint32_t>(DAK_DESKTOP_PREF_REDUCED_MOTION) : 0u;
            if (!dak_desktop_preferences_validate(&preferences)) {
                QMessageBox::warning(dialog, QStringLiteral("SetupUP"),
                    QStringLiteral("Импорт отклонён: запись настроек не прошла проверку."));
                return;
            }

            accent->setCurrentIndex(static_cast<int>(preferences.accent));
            reducedMotion->setChecked(
                (preferences.flags & DAK_DESKTOP_PREF_REDUCED_MOTION) != 0u);
            QMessageBox::information(dialog, QStringLiteral("SetupUP"),
                QStringLiteral("Настройки загружены в форму. Нажмите «Сохранить», чтобы применить их."));
        });

    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog,
        [accent, reducedMotion, dialog] {
            dak_desktop_preferences_v1 preferences{};
            dak_desktop_preferences_default(&preferences);
            preferences.accent = static_cast<uint32_t>(accent->currentIndex());
            preferences.flags = reducedMotion->isChecked()
                ? static_cast<uint32_t>(DAK_DESKTOP_PREF_REDUCED_MOTION) : 0u;
            if (!dak_desktop_preferences_validate(&preferences)) {
                QMessageBox::warning(dialog, QStringLiteral("SetupUP"),
                    QStringLiteral("Настройки отклонены: недопустимое значение."));
                return;
            }

            QSettings output(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
            output.setValue(QStringLiteral("appearance/accent"), accent->currentData().toString());
            output.setValue(QStringLiteral("appearance/reduced-motion"),
                            (preferences.flags & DAK_DESKTOP_PREF_REDUCED_MOTION) != 0u);
            output.setValue(QStringLiteral("appearance/schema-version"),
                            static_cast<int>(preferences.version));
            QMessageBox::information(dialog, QStringLiteral("SetupUP"),
                QStringLiteral("Настройки сохранены в профиле этого пользователя. Перезапусти оболочку, чтобы обновить акцент."));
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
            QMessageBox::warning(parent, QStringLiteral("DAK"), file.errorString());
            return;
        }
        QCryptographicHash hash(QCryptographicHash::Sha256);
        while (!file.atEnd()) {
            const QByteArray chunk = file.read(1024 * 1024);
            if (chunk.isEmpty() && file.error() != QFileDevice::NoError) {
                QMessageBox::warning(parent, QStringLiteral("DAK"), file.errorString());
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
    auto *dialog = makeDialog(QStringLiteral("Duck Calculator"), parent);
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
    QFont resultFont = result->font();
    resultFont.setPixelSize(48);
    resultFont.setWeight(QFont::Bold);
    result->setFont(resultFont);
    result->setWordWrap(true);
    result->setStyleSheet(QStringLiteral("color:#ffd400;"));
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
    auto *dialog = makeDialog(QStringLiteral("Sestem · Duck status"), parent);
    auto *layout = new QVBoxLayout(dialog);
    auto *text = new QLabel(dialog);
    text->setWordWrap(true);
    text->setText(QStringLiteral(
        "<b>Duck Native Desktop</b><br>"
        "Duck Blackline is running as a native Qt Widgets application. No browser engine or WebView is loaded.<br><br>"
        "<b>Host:</b> %1<br><b>Architecture:</b> %2<br><b>Qt:</b> %3<br>"
        "<b>Kernel user session:</b> the current Stage 1 path validates the initramfs archive but does not yet extract it, mount the VFS, execute /init or start this desktop from the kernel.<br>"
        "<b>Process model:</b> host QProcess launcher with explicit per-app targets; not a DAK kernel process manager.")
        .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(), QString::fromLatin1(qVersion())));
    layout->addWidget(text);
    dialog->show();
}

void NativeApps::showSecurityCenter(const QString &repositoryRoot, QWidget *parent)
{
    auto *dialog = makeDialog(QStringLiteral("Beelzebub · Security Center"), parent);
    dialog->resize(980, 700);
    auto *layout = new QVBoxLayout(dialog);

    auto *heading = new QLabel(QStringLiteral("BEELZEBUB / LOCAL DEFENCE"), dialog);
    heading->setStyleSheet(QStringLiteral("font-size:22px;font-weight:900;color:#A8D78C;"));
    auto *description = new QLabel(
        QStringLiteral("Локальная проверка выбранной папки через поставляемый сканер Beelzebub. "
                       "Проверка читает файлы и не запускает их. Она не является on-access защитой и "
                       "не заменяет драйвер ядра или системный firewall."),
        dialog);
    description->setWordWrap(true);
    layout->addWidget(heading);
    layout->addWidget(description);

    const QString root = QFileInfo(repositoryRoot).canonicalFilePath();
    const QString jarCandidate = QDir(root).filePath(
        QStringLiteral("apps/beelzebub-av/build/beelzebub-av.jar"));
    const QFileInfo jarInfo(jarCandidate);
    const QString canonicalJar = jarInfo.canonicalFilePath();
    const QString normalizedRoot = QDir::fromNativeSeparators(QDir::cleanPath(root));
    const QString normalizedJar = QDir::fromNativeSeparators(canonicalJar);
    QString rootPrefix = normalizedRoot;
    if (!rootPrefix.isEmpty() && !rootPrefix.endsWith(QLatin1Char('/'))) rootPrefix.append(QLatin1Char('/'));
#ifdef Q_OS_WIN
    constexpr Qt::CaseSensitivity packagePathCase = Qt::CaseInsensitive;
#else
    constexpr Qt::CaseSensitivity packagePathCase = Qt::CaseSensitive;
#endif
    const bool jarInsidePackage = !rootPrefix.isEmpty()
        && !normalizedJar.isEmpty()
        && normalizedJar.startsWith(rootPrefix, packagePathCase);
    const bool scannerReady = jarInfo.isFile() && !jarInfo.isSymLink() && jarInsidePackage;
    const QString javaPath = QStandardPaths::findExecutable(QStringLiteral("java"));
    const bool runtimeReady = !javaPath.isEmpty();

    auto *availability = new QLabel(dialog);
    availability->setWordWrap(true);
    if (scannerReady && runtimeReady) {
        availability->setText(QStringLiteral("SCANNER READY · Java runtime found · local JAR verified inside the Duck package"));
        availability->setStyleSheet(QStringLiteral("color:#A8D78C;font-weight:800;"));
    } else {
        QStringList missing;
        if (!scannerReady) missing << QStringLiteral("Не найден локальный пакет apps/beelzebub-av/build/beelzebub-av.jar.");
        if (!runtimeReady) missing << QStringLiteral("Не найден Java runtime в PATH.");
        availability->setText(QStringLiteral("SCANNER UNAVAILABLE · %1").arg(missing.join(QLatin1Char(' '))));
        availability->setStyleSheet(QStringLiteral("color:#D4AD72;font-weight:800;"));
    }
    layout->addWidget(availability);

    auto *targetLabel = new QLabel(QStringLiteral("Папка для проверки не выбрана."), dialog);
    targetLabel->setWordWrap(true);
    layout->addWidget(targetLabel);

    auto *actions = new QHBoxLayout;
    auto *choose = new QPushButton(QStringLiteral("Выбрать папку"), dialog);
    auto *scan = new QPushButton(QStringLiteral("Запустить проверку"), dialog);
    auto *launch = new QPushButton(QStringLiteral("Открыть Beelzebub"), dialog);
    auto *cancel = new QPushButton(QStringLiteral("Остановить"), dialog);
    scan->setEnabled(scannerReady && runtimeReady);
    launch->setEnabled(scannerReady && runtimeReady);
    cancel->setEnabled(false);
    actions->addWidget(choose);
    actions->addWidget(scan);
    actions->addWidget(launch);
    actions->addWidget(cancel);
    layout->addLayout(actions);

    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setMaximumBlockCount(3000);
    output->setPlaceholderText(QStringLiteral("Здесь появятся отчёт сканера и результаты диагностики."));
    layout->addWidget(output, 1);

    auto *process = new QProcess(dialog);
    process->setProcessChannelMode(QProcess::MergedChannels);
    auto selectedDirectory = std::make_shared<QString>();
    auto scanReport = std::make_shared<QByteArray>();

    QObject::connect(choose, &QPushButton::clicked, dialog, [dialog, targetLabel, selectedDirectory] {
        const QString selected = QFileDialog::getExistingDirectory(
            dialog, QStringLiteral("Выберите папку для локальной проверки"), QDir::homePath());
        if (selected.isEmpty()) return;
        *selectedDirectory = QFileInfo(selected).canonicalFilePath();
        if (selectedDirectory->isEmpty() || !QFileInfo(*selectedDirectory).isDir()) {
            selectedDirectory->clear();
            targetLabel->setText(QStringLiteral("Не удалось проверить выбранную папку."));
            return;
        }
        targetLabel->setText(QStringLiteral("TARGET · %1").arg(QDir::toNativeSeparators(*selectedDirectory)));
    });

    QObject::connect(process, &QProcess::readyRead, dialog, [process, output, scanReport] {
        const QByteArray bytes = process->readAll();
        *scanReport += bytes;
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(QString::fromUtf8(bytes));
        output->moveCursor(QTextCursor::End);
    });

    QObject::connect(process,
        qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
        dialog,
        [scan, cancel, output, scanReport](int exitCode, QProcess::ExitStatus exitStatus) {
            scan->setEnabled(true);
            cancel->setEnabled(false);
            QJsonParseError reportError;
            const QJsonDocument report = QJsonDocument::fromJson(*scanReport, &reportError);
            const bool coverageComplete = reportError.error == QJsonParseError::NoError
                && report.isObject()
                && report.object().value(QStringLiteral("coverage_complete")).toBool(false);
            if (exitStatus != QProcess::NormalExit) {
                output->appendPlainText(QStringLiteral("\nRESULT · INDETERMINATE · scanner did not exit normally."));
            } else if (!coverageComplete) {
                output->appendPlainText(QStringLiteral("\nRESULT · INCOMPLETE · the scan report does not prove complete coverage."));
            } else if (exitCode == 0) {
                output->appendPlainText(QStringLiteral("\nRESULT · NO LOCAL INDICATOR MATCHED · this is not a vendor-wide clean verdict."));
            } else if (exitCode == 1) {
                output->appendPlainText(QStringLiteral("\nRESULT · FINDING REPORTED · review the evidence; no file was automatically quarantined."));
            } else {
                output->appendPlainText(QStringLiteral("\nRESULT · INDETERMINATE · scan could not be completed reliably."));
            }
        });

    QObject::connect(process, &QProcess::errorOccurred, dialog,
        [scan, cancel, output, process](QProcess::ProcessError error) {
            Q_UNUSED(error);
            if (process->state() == QProcess::NotRunning) {
                scan->setEnabled(true);
                cancel->setEnabled(false);
                output->appendPlainText(QStringLiteral("\nPROCESS ERROR · %1").arg(process->errorString()));
            }
        });

    QObject::connect(scan, &QPushButton::clicked, dialog,
        [scan, cancel, output, process, selectedDirectory, scanReport, javaPath, canonicalJar, root] {
            if (selectedDirectory->isEmpty()) {
                output->appendPlainText(QStringLiteral("Select a folder before starting a scan."));
                return;
            }
            if (process->state() != QProcess::NotRunning) return;
            output->clear();
            scanReport->clear();
            output->appendPlainText(QStringLiteral("Starting bounded local scan…"));
            output->appendPlainText(QStringLiteral("Target: %1").arg(QDir::toNativeSeparators(*selectedDirectory)));
            scan->setEnabled(false);
            cancel->setEnabled(true);
            process->setWorkingDirectory(root);
            process->start(javaPath, {
                QStringLiteral("-jar"), canonicalJar,
                QStringLiteral("--scan"), *selectedDirectory
            });
        });

    QObject::connect(cancel, &QPushButton::clicked, dialog, [process, output] {
        if (process->state() == QProcess::NotRunning) return;
        output->appendPlainText(QStringLiteral("\nCancellation requested by the user."));
        process->terminate();
        QTimer::singleShot(3000, process, [process] {
            if (process->state() != QProcess::NotRunning) process->kill();
        });
    });

    QObject::connect(launch, &QPushButton::clicked, dialog,
        [dialog, javaPath, canonicalJar, root] {
            if (!QProcess::startDetached(javaPath,
                {QStringLiteral("-jar"), canonicalJar}, root)) {
                QMessageBox::warning(dialog, QStringLiteral("Beelzebub"),
                    QStringLiteral("Не удалось открыть локальный интерфейс Beelzebub."));
            }
        });

    dialog->show();
}

void NativeApps::showApplicationForge(QWidget *parent)
{
    auto *dialog = makeDialog(QStringLiteral("Application Forge"), parent);
    dialog->resize(940, 720);
    auto *layout = new QVBoxLayout(dialog);
    auto *form = new QFormLayout();

    auto makePathRow = [dialog](QLineEdit **field, const QString &placeholder, bool directory) {
        auto *row = new QWidget(dialog);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        auto *lineEdit = new QLineEdit(row);
        lineEdit->setPlaceholderText(placeholder);
        *field = lineEdit;
        auto *browse = new QPushButton(QStringLiteral("Browse…"), row);
        rowLayout->addWidget(lineEdit, 1);
        rowLayout->addWidget(browse);
        QObject::connect(browse, &QPushButton::clicked, row, [dialog, lineEdit, directory] {
            const QString selected = directory
                ? QFileDialog::getExistingDirectory(dialog, QStringLiteral("Select directory"))
                : QFileDialog::getOpenFileName(dialog, QStringLiteral("Select JSON request"), {}, QStringLiteral("JSON files (*.json)"));
            if (!selected.isEmpty()) lineEdit->setText(selected);
        });
        return row;
    };

    QLineEdit *requestPath = nullptr;
    QLineEdit *workspaceRoot = nullptr;
    QLineEdit *outputParent = nullptr;
    QLineEdit *workspaceName = nullptr;
    form->addRow(QStringLiteral("Request JSON"), makePathRow(&requestPath, QStringLiteral("Select an Application Forge request"), false));
    form->addRow(QStringLiteral("Workspace to scan (optional)"), makePathRow(&workspaceRoot, QStringLiteral("Existing Git workspace"), true));
    form->addRow(QStringLiteral("Output parent (optional)"), makePathRow(&outputParent, QStringLiteral("New workspace will be created here"), true));
    workspaceName = new QLineEdit(dialog);
    workspaceName->setPlaceholderText(QStringLiteral("Defaults to project ID"));
    form->addRow(QStringLiteral("New workspace name"), workspaceName);
    layout->addLayout(form);

    auto *approval = new QCheckBox(
        QStringLiteral("I understand that this writes a new generated workspace; do not execute generated code."),
        dialog);
    layout->addWidget(approval);
    auto *run = new QPushButton(QStringLiteral("Analyze / Generate"), dialog);
    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setPlaceholderText(QStringLiteral("Application Forge output and diagnostics appear here."));
    layout->addWidget(run);
    layout->addWidget(output, 1);

    auto *process = new QProcess(dialog);
    process->setProcessChannelMode(QProcess::MergedChannels);
    auto *timeout = new QTimer(dialog);
    timeout->setSingleShot(true);
    QObject::connect(timeout, &QTimer::timeout, dialog, [process, output] {
        if (process->state() != QProcess::NotRunning) {
            output->appendPlainText(QStringLiteral("\n[DAK] Application Forge exceeded the 60-second desktop limit; stopping the CLI."));
            process->kill();
        }
    });
    QObject::connect(process, &QProcess::readyRead, dialog, [process, output] {
        output->appendPlainText(QString::fromUtf8(process->readAll()));
    });
    QObject::connect(process,
        qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
        dialog,
        [run, timeout, output](int code, QProcess::ExitStatus status) {
            timeout->stop();
            run->setEnabled(true);
            output->appendPlainText(status == QProcess::NormalExit
                ? QStringLiteral("\n[DAK] Application Forge finished with exit code %1.").arg(code)
                : QStringLiteral("\n[DAK] Application Forge terminated abnormally."));
        });
    QObject::connect(process, &QProcess::errorOccurred, dialog,
        [run, timeout, output, process](QProcess::ProcessError error) {
            Q_UNUSED(error);
            if (process->state() == QProcess::NotRunning) {
                timeout->stop();
                run->setEnabled(true);
                output->appendPlainText(QStringLiteral("\n[DAK] Could not start the dakos CLI: %1").arg(process->errorString()));
            }
        });

    QObject::connect(run, &QPushButton::clicked, dialog,
        [dialog, requestPath, workspaceRoot, outputParent, workspaceName, approval, run, output, process, timeout] {
            const QString request = requestPath->text().trimmed();
            if (request.isEmpty() || !QFileInfo(request).isFile()) {
                QMessageBox::warning(dialog, QStringLiteral("Application Forge"),
                    QStringLiteral("Select an existing Application Forge JSON request."));
                return;
            }
            const QString destination = outputParent->text().trimmed();
            const bool writeRequested = !destination.isEmpty();
            if (writeRequested) {
                if (!QFileInfo(destination).isDir() || !approval->isChecked()) {
                    QMessageBox::warning(dialog, QStringLiteral("Application Forge"),
                        QStringLiteral("Choose an existing output parent and tick the explicit write approval."));
                    return;
                }
                if (QMessageBox::question(dialog, QStringLiteral("Confirm generated workspace"),
                    QStringLiteral("Write the verified scaffold into a new directory under:\n%1\n\nExisting files will not be replaced; generated code will not run. Continue?").arg(destination),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
                    return;
                }
            }

            QString program = QStandardPaths::findExecutable(QStringLiteral("dakos"));
            if (program.isEmpty()) {
                QMessageBox::warning(dialog, QStringLiteral("Application Forge"),
                    QStringLiteral("The dakos CLI is not installed or is not available in PATH."));
                return;
            }
            QStringList arguments{
                QStringLiteral("reaper"), QStringLiteral("forge"),
                QStringLiteral("--input"), request
            };
            const QString scanRoot = workspaceRoot->text().trimmed();
            if (!scanRoot.isEmpty()) {
                if (!QFileInfo(scanRoot).isDir()) {
                    QMessageBox::warning(dialog, QStringLiteral("Application Forge"),
                        QStringLiteral("The workspace scan path must be an existing directory."));
                    return;
                }
                arguments << QStringLiteral("--workspace-root") << scanRoot;
            }
            if (writeRequested) {
                arguments << QStringLiteral("--write-to") << destination;
                const QString name = workspaceName->text().trimmed();
                if (!name.isEmpty()) arguments << QStringLiteral("--workspace-name") << name;
                arguments << QStringLiteral("--approve-write");
            }

            output->clear();
            output->appendPlainText(QStringLiteral("[DAK] Starting local Application Forge…"));
            run->setEnabled(false);
            process->setProgram(program);
            process->setArguments(arguments);
            process->setWorkingDirectory(QDir::currentPath());
            process->start();
            if (!process->waitForStarted(3000)) {
                run->setEnabled(true);
                timeout->stop();
                output->appendPlainText(QStringLiteral("[DAK] Start failed: %1").arg(process->errorString()));
                return;
            }
            timeout->start(60000);
        });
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


void NativeApps::showGamingCenter(const QString &rootPath, const QString &appId, QWidget *parent)
{
    QSettings stored(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Native Desktop"));
    auto *dialog = makeDialog(QStringLiteral("DAK Gaming Center · Mora"), parent);
    dialog->resize(1120, 780);
    dialog->setMinimumSize(880, 640);
    dialog->setStyleSheet(QStringLiteral(
        "QDialog { background:#050505; color:#FFFFFF; }"
        "QTabWidget::pane { border:1px solid #414141; }"
        "QTabBar::tab { background:#151515; color:#E6E6E6; padding:10px 18px; border:1px solid #414141; }"
        "QTabBar::tab:selected { background:#FFE600; color:#090909; font-weight:700; }"
        "QFrame#gameCard { background:#111111; border:1px solid #44402D; border-radius:12px; }"
        "QLabel#gameTitle { color:#FFFFFF; font-size:18px; font-weight:800; }"
        "QLabel#gameStatus { color:#FFE600; font-size:11px; font-weight:700; }"
        "QPushButton#gameLaunchDisabled { background:#222222; color:#888888; border:1px solid #3A3A3A; }"
        "QLabel#mutedText { color:#B7B7B7; }"));

    auto *layout = new QVBoxLayout(dialog);
    auto *intro = new QLabel(
        QStringLiteral("Единая библиотека игровых проектов DAK. Здесь собраны игры из основной ветки, "
                       "открытых интеграций и текущих концептов; состояние каждой карточки показано явно."),
        dialog);
    intro->setWordWrap(true);
    intro->setStyleSheet(QStringLiteral("color:#D4D4D4; padding:4px 2px 8px 2px;"));
    layout->addWidget(intro);

    auto *tabs = new QTabWidget(dialog);
    layout->addWidget(tabs, 1);

    auto *gamesPage = new QWidget(tabs);
    auto *gamesLayout = new QVBoxLayout(gamesPage);
    auto *catalogHeading = new QHBoxLayout;
    auto *catalogTitle = new QLabel(QStringLiteral("БИБЛИОТЕКА ИГР"), gamesPage);
    catalogTitle->setStyleSheet(QStringLiteral("color:#FFE600; font-size:12px; font-weight:800; letter-spacing:2px;"));
    auto *catalogStatus = new QLabel(gamesPage);
    catalogStatus->setObjectName(QStringLiteral("mutedText"));
    catalogHeading->addWidget(catalogTitle);
    catalogHeading->addStretch();
    catalogHeading->addWidget(catalogStatus);
    gamesLayout->addLayout(catalogHeading);

    auto *search = new QLineEdit(gamesPage);
    search->setPlaceholderText(QStringLiteral("Найти игру по названию, жанру или набору…"));
    search->setClearButtonEnabled(true);
    gamesLayout->addWidget(search);

    auto *gameScroll = new QScrollArea(gamesPage);
    gameScroll->setWidgetResizable(true);
    gameScroll->setFrameShape(QFrame::NoFrame);
    auto *gameGridHost = new QWidget(gameScroll);
    auto *gameGrid = new QGridLayout(gameGridHost);
    gameGrid->setContentsMargins(2, 8, 8, 8);
    gameGrid->setHorizontalSpacing(12);
    gameGrid->setVerticalSpacing(12);
    gameGrid->setColumnStretch(0, 1);
    gameGrid->setColumnStretch(1, 1);
    gameScroll->setWidget(gameGridHost);
    gamesLayout->addWidget(gameScroll, 1);

    const auto resolveBundledGame = [](const QString &targetName) {
        QString executableName = targetName;
#ifdef Q_OS_WIN
        executableName += QStringLiteral(".exe");
#endif
        const QString applicationDirectory = QCoreApplication::applicationDirPath();
        const QStringList searchDirectories{
            applicationDirectory,
            QDir(applicationDirectory).filePath(QStringLiteral("../..")),
            QDir(applicationDirectory).filePath(QStringLiteral("../../../../"))
        };
        for (const QString &directory : searchDirectories) {
            const QFileInfo candidate(QDir(directory).filePath(executableName));
            if (candidate.isFile() && candidate.isExecutable()) {
                const QString canonical = candidate.canonicalFilePath();
                if (!canonical.isEmpty()) return canonical;
            }
        }
        return QString();
    };
    const QString riftWardenExecutable = resolveBundledGame(QStringLiteral("rift_warden"));
    const QString aetherRelayExecutable = resolveBundledGame(QStringLiteral("aether_relay"));

    const QStringList catalogueCandidates{
        QDir(rootPath).filePath(QStringLiteral("../config/catalogs/games.v1.json")),
        QDir(rootPath).filePath(QStringLiteral("config/catalogs/games.v1.json")),
        QDir(rootPath).filePath(QStringLiteral("catalogs/games.v1.json"))
    };
    QString cataloguePath;
    for (const QString &candidate : catalogueCandidates) {
        if (QFileInfo(candidate).isFile()) {
            cataloguePath = QFileInfo(candidate).canonicalFilePath();
            if (!cataloguePath.isEmpty()) break;
        }
    }
    if (cataloguePath.isEmpty()) cataloguePath = catalogueCandidates.first();

    GameCatalog gameCatalog;
    QString catalogueError;
    QVector<QFrame *> gameCards;
    if (!GameCatalog::load(cataloguePath, &gameCatalog, &catalogueError)) {
        catalogStatus->setText(QStringLiteral("КАТАЛОГ НЕДОСТУПЕН"));
        auto *problem = new QLabel(
            QStringLiteral("Список игр не загружен. Каталог не подменён пустыми или выдуманными данными.\n%1")
                .arg(catalogueError),
            gameGridHost);
        problem->setWordWrap(true);
        problem->setStyleSheet(QStringLiteral("color:#E0BD62; padding:14px; border:1px solid #49402A;"));
        gameGrid->addWidget(problem, 0, 0, 1, 2);
    } else {
        int launchableCount = 0;
        int index = 0;
        for (const GameCatalogEntry &entry : gameCatalog.games()) {
            const bool bundledGameAvailable =
                (entry.id == QStringLiteral("rift-warden") && !riftWardenExecutable.isEmpty()) ||
                (entry.id == QStringLiteral("aether-relay") && !aetherRelayExecutable.isEmpty());
            if (entry.launchable || entry.id == QStringLiteral("triad-shift") ||
                bundledGameAvailable) {
                ++launchableCount;
            }

            auto *card = new QFrame(gameGridHost);
            card->setObjectName(QStringLiteral("gameCard"));
            card->setMinimumHeight(220);
            auto *cardLayout = new QVBoxLayout(card);
            cardLayout->setContentsMargins(16, 14, 16, 14);
            cardLayout->setSpacing(8);

            auto *heading = new QHBoxLayout;
            auto *name = new QLabel(entry.name, card);
            name->setObjectName(QStringLiteral("gameTitle"));
            name->setWordWrap(true);
            auto *maturity = new QLabel(entry.statusLabel, card);
            maturity->setObjectName(QStringLiteral("gameStatus"));
            maturity->setWordWrap(true);
            heading->addWidget(name, 1);
            heading->addWidget(maturity, 0, Qt::AlignRight | Qt::AlignTop);
            cardLayout->addLayout(heading);

            auto *genre = new QLabel(entry.genre, card);
            genre->setStyleSheet(QStringLiteral("color:#D9C66A; font-size:12px; font-weight:700;"));
            genre->setWordWrap(true);
            cardLayout->addWidget(genre);

            auto *collection = new QLabel(entry.collection, card);
            collection->setObjectName(QStringLiteral("mutedText"));
            collection->setStyleSheet(QStringLiteral("color:#AFAFAF; font-size:11px;"));
            collection->setWordWrap(true);
            cardLayout->addWidget(collection);

            auto *summary = new QLabel(entry.summary, card);
            summary->setStyleSheet(QStringLiteral("color:#E2E2E2;"));
            summary->setWordWrap(true);
            cardLayout->addWidget(summary, 1);
            card->setProperty("catalogSearchText",
                (entry.name + QLatin1Char(' ') + entry.genre + QLatin1Char(' ')
                 + entry.collection + QLatin1Char(' ') + entry.summary).toCaseFolded());

            auto *actions = new QHBoxLayout;
            auto *launch = new QPushButton(card);
            if (entry.id == QStringLiteral("triad-shift")) {
                launch->setText(QStringLiteral("ИГРАТЬ  /  PULSE"));
                launch->setObjectName(QStringLiteral("gameLaunchBuiltIn"));
                launch->setEnabled(true);
                launch->setToolTip(QStringLiteral("Встроенная игра DAK: открыть нативный TRI//SHIFT. Один жест, три равных мира."));
                launch->setStyleSheet(QStringLiteral(
                    "QPushButton#gameLaunchBuiltIn{background:#ffd400;color:#080808;"
                    "border:1px solid #fff0a0;border-radius:9px;padding:9px 16px;font-weight:900;}"
                    "QPushButton#gameLaunchBuiltIn:hover{background:#ffe76a;}"));
                QObject::connect(launch, &QPushButton::clicked, dialog, [dialog] {
                    TriadArcadeWindow game(dialog);
                    game.exec();
                });
            } else if (entry.id == QStringLiteral("rift-warden") ||
                       entry.id == QStringLiteral("aether-relay")) {
                const QString executable = entry.id == QStringLiteral("rift-warden")
                    ? riftWardenExecutable : aetherRelayExecutable;
                if (!executable.isEmpty()) {
                    launch->setText(entry.id == QStringLiteral("rift-warden")
                        ? QStringLiteral("ИГРАТЬ  /  RIFT WARDEN")
                        : QStringLiteral("ИГРАТЬ  /  AETHER RELAY"));
                    launch->setObjectName(QStringLiteral("gameLaunchBuiltIn"));
                    launch->setEnabled(true);
                    launch->setStyleSheet(QStringLiteral(
                        "QPushButton#gameLaunchBuiltIn{background:#b77a39;color:#170f0b;"
                        "border:1px solid #e0b76e;border-radius:9px;padding:9px 16px;font-weight:900;}"
                        "QPushButton#gameLaunchBuiltIn:hover{background:#e0ac58;}"));
                    launch->setToolTip(QStringLiteral("Запустить установленный нативный Qt host из пакета DAK."));
                    QObject::connect(launch, &QPushButton::clicked, dialog, [dialog, executable] {
                        const QFileInfo executableInfo(executable);
                        const bool executableStillValid = executableInfo.isFile() && executableInfo.isExecutable();
                        if (!executableStillValid || !QProcess::startDetached(
                                executable, QStringList(), executableInfo.absolutePath())) {
                            QMessageBox::warning(dialog, QStringLiteral("DAK Gaming Center"),
                                QStringLiteral("Не удалось запустить проверенный игровой host. "
                                               "Проверьте пакет и повторите сборку."));
                        }
                    });
                } else {
                    launch->setText(QStringLiteral("ИГРОВОЙ HOST НЕ СОБРАН"));
                    launch->setObjectName(QStringLiteral("gameLaunchDisabled"));
                    launch->setEnabled(false);
                    launch->setToolTip(QStringLiteral(
                        "Для запуска требуется собрать и установить нативный host вместе с DAK Desktop."));
                }
            } else {
                launch->setText(QStringLiteral("Запуск не подключён"));
                launch->setObjectName(QStringLiteral("gameLaunchDisabled"));
                launch->setEnabled(false);
                launch->setToolTip(QStringLiteral(
                    "Для этой игры ещё нет подтверждённого установленного пакета и host-launch adapter."));
            }
            actions->addWidget(launch);

            const auto addExternalLink = [dialog, card, actions](
                const QString &label,
                const QString &url,
                const QString &tooltip) {
                if (url.isEmpty()) return;
                auto *button = new QPushButton(label, card);
                button->setToolTip(tooltip);
                QObject::connect(button, &QPushButton::clicked, dialog, [dialog, url] {
                    const QUrl target(url);
                    const bool trusted = target.isValid()
                        && target.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0
                        && target.host().compare(QStringLiteral("github.com"), Qt::CaseInsensitive) == 0
                        && target.userInfo().isEmpty()
                        && target.port(-1) == -1;
                    if (!trusted || !QDesktopServices::openUrl(target)) {
                        QMessageBox::warning(dialog, QStringLiteral("DAK Gaming Center"),
                            QStringLiteral("Не удалось открыть проверенную HTTPS-ссылку GitHub."));
                    }
                });
                actions->addWidget(button);
            };

            addExternalLink(QStringLiteral("Исходники / diff"), entry.sourceUrl,
                            QStringLiteral("Открыть исходные изменения игры на GitHub."));
            addExternalLink(QStringLiteral("Статус проекта"), entry.trackingUrl,
                            QStringLiteral("Открыть карточку PR или источник статуса проекта."));
            if (entry.sourceUrl.isEmpty() && entry.trackingUrl.isEmpty()) {
                auto *notPublished = new QLabel(QStringLiteral("Материалы ещё не опубликованы"), card);
                notPublished->setObjectName(QStringLiteral("mutedText"));
                actions->addWidget(notPublished, 1);
            }
            actions->addStretch();
            cardLayout->addLayout(actions);

            const QString searchText = QStringList{
                entry.name, entry.genre, entry.collection, entry.statusLabel, entry.summary
            }.join(QLatin1Char(' ')).toCaseFolded();
            card->setProperty("gameSearchText", searchText);
            gameCards.push_back(card);

            QObject::connect(search, &QLineEdit::textChanged, card,
                [card](const QString &query) {
                    card->setVisible(card->property("catalogSearchText").toString()
                        .contains(query.trimmed().toCaseFolded()));
                });
            gameGrid->addWidget(card, index / 2, index % 2);
            ++index;
        }

        catalogStatus->setText(
            QStringLiteral("%1 проектов · %2 готовы к запуску")
                .arg(gameCatalog.games().size()).arg(launchableCount));
        if (gameCatalog.games().isEmpty()) {
            auto *empty = new QLabel(QStringLiteral("В каталоге пока нет игровых проектов."), gameGridHost);
            gameGrid->addWidget(empty, 0, 0);
        }
        QObject::connect(search, &QLineEdit::textChanged, gamesPage,
            [gameCards](const QString &query) {
                const QString needle = query.trimmed().toCaseFolded();
                for (QFrame *card : gameCards) {
                    if (card == nullptr) continue;
                    const QString haystack = card->property("gameSearchText").toString();
                    card->setVisible(needle.isEmpty() || haystack.contains(needle));
                }
            });
    }

    tabs->addTab(gamesPage, QStringLiteral("Игры · Illidia"));

    auto *profilePage = new QWidget(tabs);
    auto *profileLayout = new QVBoxLayout(profilePage);
    auto *profileIntro = new QLabel(
        QStringLiteral("Локальные игровые предпочтения пользователя. Пока не подключены DAK-native провайдеры, "
                       "эти значения хранятся в профиле и не меняют параметры ядра или оборудования."),
        profilePage);
    profileIntro->setWordWrap(true);
    profileIntro->setStyleSheet(QStringLiteral("color:#B7B7B7; padding:8px;"));
    profileLayout->addWidget(profileIntro);

    auto *form = new QFormLayout;
    auto *mode = new QComboBox(profilePage);
    mode->addItem(QStringLiteral("Balanced"), QStringLiteral("balanced"));
    mode->addItem(QStringLiteral("Performance"), QStringLiteral("performance"));
    mode->addItem(QStringLiteral("Quiet"), QStringLiteral("quiet"));
    mode->addItem(QStringLiteral("Handheld"), QStringLiteral("handheld"));
    const QString savedMode = stored.value(QStringLiteral("gaming/mode"), QStringLiteral("balanced")).toString();
    const int modeIndex = mode->findData(savedMode);
    mode->setCurrentIndex(modeIndex >= 0 ? modeIndex : 0);

    auto *fpsCap = new QSpinBox(profilePage);
    fpsCap->setRange(0, 1000);
    fpsCap->setSpecialValueText(QStringLiteral("Без ограничения"));
    fpsCap->setSuffix(QStringLiteral(" FPS"));
    fpsCap->setValue(stored.value(QStringLiteral("gaming/fps-cap"), 120).toInt());

    auto *refresh = new QSpinBox(profilePage);
    refresh->setRange(30, 1000);
    refresh->setSuffix(QStringLiteral(" Hz"));
    refresh->setValue(stored.value(QStringLiteral("gaming/display-refresh"), 144).toInt());

    auto *renderScale = new QSpinBox(profilePage);
    renderScale->setRange(50, 200);
    renderScale->setSuffix(QStringLiteral(" %"));
    renderScale->setValue(stored.value(QStringLiteral("gaming/render-scale-percent"), 100).toInt());

    auto *backgroundBudget = new QSpinBox(profilePage);
    backgroundBudget->setRange(0, 100);
    backgroundBudget->setSuffix(QStringLiteral(" %"));
    backgroundBudget->setValue(stored.value(QStringLiteral("gaming/background-budget-percent"), 25).toInt());

    auto *overlay = new QCheckBox(QStringLiteral("Разрешить игровой overlay (предпочтение)"), profilePage);
    overlay->setChecked(stored.value(QStringLiteral("gaming/overlay-enabled"), false).toBool());
    auto *telemetry = new QCheckBox(QStringLiteral("Разрешить локальную игровую телеметрию"), profilePage);
    telemetry->setChecked(stored.value(QStringLiteral("gaming/telemetry-opt-in"), false).toBool());
    auto *restore = new QCheckBox(QStringLiteral("Восстанавливать профильные настройки после игровой сессии"), profilePage);
    restore->setChecked(stored.value(QStringLiteral("gaming/restore-on-exit"), true).toBool());

    form->addRow(QStringLiteral("Режим"), mode);
    form->addRow(QStringLiteral("Ограничение кадров"), fpsCap);
    form->addRow(QStringLiteral("Целевая частота дисплея"), refresh);
    form->addRow(QStringLiteral("Масштаб рендеринга"), renderScale);
    form->addRow(QStringLiteral("Бюджет фоновых задач"), backgroundBudget);
    form->addRow(QString(), overlay);
    form->addRow(QString(), telemetry);
    form->addRow(QString(), restore);
    profileLayout->addLayout(form);

    auto *boundary = new QLabel(
        QStringLiteral("Эти поля пока не управляют FPS limiter, scheduler, GPU selection, драйверами, TDP, частотами, "
                       "напряжением, вентиляторами, VRR/HDR, аудиоустройствами или другими процессами. "
                       "Телеметрия выключена по умолчанию; неизвестные значения не подменяются нулём."),
        profilePage);
    boundary->setWordWrap(true);
    boundary->setStyleSheet(QStringLiteral("color:#E0BD62; padding:10px; border:1px solid #49402A;"));
    profileLayout->addWidget(boundary);

    auto *save = new QPushButton(QStringLiteral("Сохранить локальный профиль"), profilePage);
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
    profileLayout->addWidget(save);
    profileLayout->addStretch(1);
    tabs->addTab(profilePage, QStringLiteral("Профиль · Mora Boost"));
    tabs->setCurrentIndex(appId == QStringLiteral("mora-boost") ? 1 : 0);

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

