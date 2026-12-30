#include "blackline_shell.hpp"
#include "desktop_palette.h"
#include "blackline_shell_helpers.hpp"
#include "command_palette_dialog.hpp"

#include "native_apps.hpp"
#include "blackline_desktop_profiles.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QFont>
#include <QKeySequence>
#include <QButtonGroup>
#include <QBoxLayout>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStyle>
#include <QTextCursor>
#include <QSettings>
#include <QStorageInfo>
#include <QStackedWidget>
#include <QStringList>
#include <QSysInfo>
#include <QThread>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QProcess>
#include <QScreen>
#include <QResizeEvent>
#include <QGuiApplication>

#include <algorithm>
#include <utility>


using namespace blackline_ui;

BlacklineShellWindow::BlacklineShellWindow(
    ApplicationCatalog catalog,
    dak_global_state_store *continuumStore,
    QWidget *parent)
    : QMainWindow(parent),
      catalog_(std::move(catalog)),
      launcher_(catalog_.rootPath(), this),
      continuumStore_(continuumStore)
{
    workspaceStore_.load(&workspaceStoreWarning_);
    setWindowTitle(QStringLiteral("DAK // BLACKLINE"));
    resize(1600, 960);
    setMinimumSize(960, 640);
    setWindowFlag(Qt::Window, true);
    buildUi();
    commandEntries_ = buildCommandPaletteEntries();

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        trayIcon_ = new QSystemTrayIcon(QApplication::style()->standardIcon(QStyle::SP_ComputerIcon), this);
        trayIcon_->setToolTip(QStringLiteral("DAK · Mora Attention Center"));
        trayIcon_->setVisible(true);
        connect(trayIcon_, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
                    navigateTo(8);
                }
            });
    }

    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    if (!workspaceStore_.hasSavedState()) {
        const QString legacy = settings.value(QStringLiteral("workspace/active")).toString().trimmed();
        for (const auto &space : workspaceStore_.workspaces()) {
            if (space.name.compare(legacy, Qt::CaseInsensitive) == 0 || space.id.compare(legacy, Qt::CaseInsensitive) == 0) {
                QString migrationError;
                workspaceStore_.activate(space.id, &migrationError);
                break;
            }
        }
    }
    const MoraWorkspaceProfile active = workspaceStore_.activeWorkspace();
    activeWorkspace_ = active.name;
    const QString savedAppearance = settings.value(QStringLiteral("appearance/profile"), active.appearanceProfileId).toString();
    applyProfile(savedAppearance, false);
    if (workspaceStatus_ != nullptr) workspaceStatus_->setText(QStringLiteral("ACTIVE WORKSPACE\n%1").arg(activeWorkspace_));
    refreshWorkspacesPage();
    refreshSystemFacts();
    refreshNotifications();
    refreshActivity();

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        if (clock_ != nullptr) {
            clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd · dd MMM yyyy · HH:mm:ss")));
        }
    });
    timer->start(1000);

    auto *pulseTimer = new QTimer(this);
    connect(pulseTimer, &QTimer::timeout, this, [this] { refreshSystemFacts(); });
    pulseTimer->start(5000);
    auto *wallpaperTimer = new QTimer(this);
    connect(wallpaperTimer, &QTimer::timeout, this, [this] { refreshDynamicWallpaper(); });
    wallpaperTimer->start(60000);
    if (clock_ != nullptr) {
        clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd · dd MMM yyyy · HH:mm:ss")));
    }
}

void BlacklineShellWindow::buildUi()
{
    auto *root = new QWidget(this);
    root_ = root;
    root->setObjectName(QStringLiteral("blacklineRoot"));
    auto *rootLayout = new QHBoxLayout(root);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(12);

    auto *sidebar = new QFrame(root);
    sidebar_ = sidebar;
    sidebar->setObjectName(QStringLiteral("blacklineSidebar"));
    sidebar->setMinimumWidth(190);
    sidebar->setMaximumWidth(232);
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(12, 14, 12, 14);
    sidebarLayout->setSpacing(8);

    auto *brand = new QLabel(QStringLiteral("DUCK OS\nBLACKLINE"), sidebar);
    brand->setObjectName(QStringLiteral("brandMark"));
    brand->setWordWrap(true);
    sidebarLayout->addWidget(brand);
    sidebarLayout->addWidget(makeEyebrow(QStringLiteral("NATIVE DESKTOP // v1"), sidebar));

    const QStringList names = {
        QStringLiteral("КОМАНДНЫЙ ЦЕНТР"), QStringLiteral("ПРИЛОЖЕНИЯ"), QStringLiteral("ФАЙЛЫ"),
        QStringLiteral("ТЕРМИНАЛ"), QStringLiteral("СИСТЕМА"), QStringLiteral("НАСТРОЙКИ"),
        QStringLiteral("МАГАЗИН"), QStringLiteral("РАБОЧИЕ СТОЛЫ"), QStringLiteral("УВЕДОМЛЕНИЯ"),
        QStringLiteral("ЦЕНТР УПРАВЛЕНИЯ"), QStringLiteral("АКТИВНОСТЬ")
    };
    navigation_ = new QButtonGroup(this);
    navigation_->setExclusive(true);
    for (int index = 0; index < names.size(); ++index) {
        auto *button = new QPushButton(QStringLiteral("%1  /  %2").arg(index + 1, 2, 10, QLatin1Char('0')).arg(names.at(index)), sidebar);
        button->setObjectName(QStringLiteral("navButton"));
        button->setCheckable(true);
        button->setMinimumHeight(46);
        navigation_->addButton(button, index);
        sidebarLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, index] { navigateTo(index); });
    }
    sidebarLayout->addStretch(1);
    workspaceStatus_ = new QLabel(sidebar);
    workspaceStatus_->setObjectName(QStringLiteral("workspaceStatus"));
    workspaceStatus_->setWordWrap(true);
    sidebarLayout->addWidget(workspaceStatus_);
    auto *power = makeAction(QStringLiteral("ЗАВЕРШИТЬ ОБОЛОЧКУ"), sidebar);
    connect(power, &QPushButton::clicked, this, [this] {
        const auto answer = QMessageBox::question(this, QStringLiteral("DAK BLACKLINE"),
            QStringLiteral("Закрыть только окно нативной оболочки DAK? Системное питание компьютера не будет изменено."),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer == QMessageBox::Yes) close();
    });
    sidebarLayout->addWidget(power);

    auto *content = new QWidget(root);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(8, 2, 4, 2);
    contentLayout->setSpacing(10);

    auto *topbar = new QFrame(content);
    topbar->setObjectName(QStringLiteral("blacklineTopbar"));
    auto *topbarLayout = new QHBoxLayout(topbar);
    topbarLayout->setContentsMargins(16, 8, 16, 8);
    pageTitle_ = new QLabel(QStringLiteral("COMMAND"), topbar);
    pageTitle_->setObjectName(QStringLiteral("topbarTitle"));
    topbarLayout->addWidget(pageTitle_);
    auto *quickOpen = makeAction(QStringLiteral("SEARCH  ·  CTRL K"), topbar);
    quickOpen->setMinimumHeight(36);
    quickOpen->setMinimumWidth(164);
    quickOpen->setAccessibleName(QStringLiteral("Open Mora command palette"));
    connect(quickOpen, &QPushButton::clicked, this, [this] { openCommandPalette(); });
    topbarLayout->addWidget(quickOpen);
    topbarLayout->addStretch(1);
    activityBadge_ = new QLabel(QStringLiteral("PULSE · 0"), topbar);
    activityBadge_->setObjectName(QStringLiteral("statusLabel"));
    topbarLayout->addWidget(activityBadge_);
    profileSelector_ = new QComboBox(topbar);
    profileSelector_->setObjectName(QStringLiteral("profileSelector"));
    for (size_t index = 0U; index < dak_blackline_profile_count(); ++index) {
        const dak_blackline_profile *profile = dak_blackline_profile_at(index);
        if (profile == nullptr || dak_blackline_profile_validate(profile) != DAK_BLACKLINE_PROFILE_ISSUE_NONE) continue;
        profileSelector_->addItem(QString::fromUtf8(profile->name), QString::fromUtf8(profile->id));
    }
    topbarLayout->addWidget(profileSelector_);
    quickPanelButton_ = makeAction(QStringLiteral("QUICK PANEL"), topbar);
    quickPanelButton_->setProperty("quickPanelRole", true);
    quickPanelButton_->setMinimumHeight(40);
    quickPanelButton_->setMaximumWidth(132);
    quickPanelButton_->setAccessibleName(QStringLiteral("Mora Quick Panel"));
    quickPanelButton_->setToolTip(QStringLiteral("Открыть быструю системную панель · Ctrl+Shift+Space"));
    topbarLayout->addWidget(quickPanelButton_);
    connect(quickPanelButton_, &QPushButton::clicked, this, [this] { showQuickPanel(); });
    clock_ = new QLabel(topbar);
    clock_->setObjectName(QStringLiteral("clockLabel"));
    clock_->setMinimumWidth(250);
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    topbarLayout->addWidget(clock_);
    contentLayout->addWidget(topbar);

    pages_ = new QStackedWidget(content);
    pages_->setObjectName(QStringLiteral("blacklinePages"));
    pages_->addWidget(buildHomePage());
    pages_->addWidget(buildApplicationsPage());
    pages_->addWidget(buildFilesPage());
    pages_->addWidget(buildTerminalPage());
    pages_->addWidget(buildSystemPage());
    pages_->addWidget(buildSettingsPage());
    pages_->addWidget(buildStorePage());
    pages_->addWidget(buildWorkspacesPage());
    pages_->addWidget(buildNotificationsPage());
    pages_->addWidget(buildControlPage());
    pages_->addWidget(buildActivityPage());
    contentLayout->addWidget(pages_, 1);

    auto *dock = new QFrame(content);
    dock_ = dock;
    dock->setObjectName(QStringLiteral("blacklineDock"));
    auto *dockLayout = new QHBoxLayout(dock);
    dockLayout->setContentsMargins(10, 6, 10, 6);
    dockLayout->setSpacing(8);
    const QList<QPair<QString, int>> dockEntries = {
        {QStringLiteral("HOME"), 0}, {QStringLiteral("APPS"), 1}, {QStringLiteral("FILES"), 2},
        {QStringLiteral("SHELL"), 3}, {QStringLiteral("SYSTEM"), 4}, {QStringLiteral("CONTROL"), 9},
        {QStringLiteral("PULSE"), 10}
    };
    for (const auto &entry : dockEntries) {
        auto *button = makeAction(entry.first, dock);
        button->setMinimumWidth(68);
        connect(button, &QPushButton::clicked, this, [this, page = entry.second] { navigateTo(page); });
        dockLayout->addWidget(button);
    }
    auto *commandButton = makeAction(QStringLiteral("⌘  COMMAND"), dock, true);
    commandButton->setMinimumWidth(112);
    commandButton->setToolTip(QStringLiteral("Открыть командную палитру · Ctrl+K"));
    connect(commandButton, &QPushButton::clicked, this, [this] { openCommandPalette(); });
    dockLayout->addWidget(commandButton);
    dockLayout->addStretch(1);
    pulseButton_ = new MoraPulseButton(dock);
    connect(pulseButton_, &QPushButton::clicked, this, [this] { navigateTo(4); });
    dockLayout->addWidget(pulseButton_);
    contentLayout->addWidget(dock);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(content, 1);
    setCentralWidget(root);

    connect(profileSelector_, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index < 0) return;
        applyProfile(profileSelector_->itemData(index).toString());
    });

    auto *fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullscreen, &QShortcut::activated, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    auto *quickPanelShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Space), this);
    connect(quickPanelShortcut, &QShortcut::activated, this, [this] { showQuickPanel(); });
    auto *palette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(palette, &QShortcut::activated, this, [this] { openCommandPalette(); });
    for (int index = 0; index < 9; ++index) {
        auto *shortcut = new QShortcut(QKeySequence(Qt::CTRL | (Qt::Key_1 + index)), this);
        connect(shortcut, &QShortcut::activated, this, [this, index] { navigateTo(index); });
    }
    auto *previousSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Left), this);
    connect(previousSpace, &QShortcut::activated, this, [this] { cycleWorkspace(-1); });
    auto *nextSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Right), this);
    connect(nextSpace, &QShortcut::activated, this, [this] { cycleWorkspace(1); });
}


QVector<CommandPaletteEntry> BlacklineShellWindow::buildCommandPaletteEntries()
{
    QVector<CommandPaletteEntry> entries;
    entries.reserve(80);

    const auto add = [&entries](
        const QString &id,
        const QString &title,
        const QString &description,
        const QString &group,
        const QString &keywords,
        std::function<void()> invoke) {
        entries.append({id, title, description, group, keywords, std::move(invoke)});
    };

    struct PageCommand {
        QString id;
        QString title;
        QString description;
        QString keywords;
        int page;
    };
    const PageCommand pages[] = {
        {QStringLiteral("page.command"), QStringLiteral("Командный центр"), QStringLiteral("Главная страница Mora."),
            QStringLiteral("home dashboard главный экран"), 0},
        {QStringLiteral("page.applications"), QStringLiteral("Каталог приложений"), QStringLiteral("Поиск по нативным и доступным приложениям."),
            QStringLiteral("apps launcher запуск каталог"), 1},
        {QStringLiteral("page.files"), QStringLiteral("Файлы"), QStringLiteral("Локальный файловый workbench и безопасный предпросмотр."),
            QStringLiteral("files explorer archive browse"), 2},
        {QStringLiteral("page.terminal"), QStringLiteral("Диагностический терминал"), QStringLiteral("Фиксированный allowlist команд только для чтения."),
            QStringLiteral("terminal shell diagnostics cli"), 3},
        {QStringLiteral("page.system"), QStringLiteral("Сведения о системе"), QStringLiteral("Факты о host-ОС, ядре, архитектуре и накопителе."),
            QStringLiteral("system hardware cpu storage"), 4},
        {QStringLiteral("page.settings"), QStringLiteral("Настройки Mora"), QStringLiteral("Локальные параметры оболочки и доступности."),
            QStringLiteral("settings preferences appearance accessibility"), 5},
        {QStringLiteral("page.store"), QStringLiteral("Каталог ПО"), QStringLiteral("Состояния приложений и доступных пакетов."),
            QStringLiteral("store software packages catalog"), 6},
        {QStringLiteral("page.workspaces"), QStringLiteral("Рабочие пространства"), QStringLiteral("Текущий локальный контекст рабочего стола."),
            QStringLiteral("workspace projects context"), 7},
        {QStringLiteral("page.notifications"), QStringLiteral("Центр уведомлений"), QStringLiteral("История локальных событий оболочки."),
            QStringLiteral("notifications alerts activity history"), 8},
        {QStringLiteral("page.control"), QStringLiteral("Центр управления"), QStringLiteral("Общий каталог системных компонентов и статусов."),
            QStringLiteral("control center components services"), 9}
    };

    for (const PageCommand &page : pages) {
        add(page.id, page.title, page.description, QStringLiteral("Навигация"), page.keywords,
            [this, index = page.page] { navigateTo(index); });
    }

    add(QStringLiteral("shell.toggle-fullscreen"), QStringLiteral("Переключить полноэкранный режим"),
        QStringLiteral("Включить или вернуть обычное окно Mora."), QStringLiteral("Оболочка"),
        QStringLiteral("fullscreen full screen window F11 display"),
        [this] { isFullScreen() ? showMaximized() : showFullScreen(); });

    add(QStringLiteral("shell.refresh-system"), QStringLiteral("Обновить системные сведения"),
        QStringLiteral("Повторно запросить доступные факты host-системы."), QStringLiteral("Система"),
        QStringLiteral("refresh reload system facts hardware"),
        [this] { refreshSystemFacts(); navigateTo(4); });

    add(QStringLiteral("shell.refresh-notifications"), QStringLiteral("Обновить уведомления"),
        QStringLiteral("Перечитать локальную историю уведомлений."), QStringLiteral("Оболочка"),
        QStringLiteral("refresh notifications history activity"),
        [this] { refreshNotifications(); navigateTo(8); });

    add(QStringLiteral("shell.clear-notifications"), QStringLiteral("Очистить историю уведомлений"),
        QStringLiteral("Удалить сохранённую историю локальных событий."), QStringLiteral("Оболочка"),
        QStringLiteral("clear delete notifications history reset"),
        [this] {
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
            settings.remove(QStringLiteral("notifications/history"));
            settings.sync();
            if (settings.status() != QSettings::NoError) {
                QMessageBox::warning(this, QStringLiteral("Mora"), QStringLiteral("Не удалось очистить локальную историю."));
                return;
            }
            refreshNotifications();
            postNotification(QStringLiteral("История уведомлений очищена."));
            navigateTo(8);
        });

    add(QStringLiteral("shell.clear-terminal"), QStringLiteral("Очистить терминал"),
        QStringLiteral("Сбросить только видимый буфер диагностического терминала."), QStringLiteral("Диагностика"),
        QStringLiteral("terminal clear console buffer"),
        [this] {
            navigateTo(3);
            if (terminalOutput_ != nullptr) {
                terminalOutput_->clear();
                terminalOutput_->appendPlainText(QStringLiteral(
                    "MORA LOCAL DIAGNOSTICS\n"
                    "Команды ограничены встроенным allowlist. Внешний shell не запускается.\n"));
            }
            if (terminalInput_ != nullptr) terminalInput_->clear();
        });

    add(QStringLiteral("shell.focus-app-search"), QStringLiteral("Найти приложение"),
        QStringLiteral("Перейти в каталог и поставить курсор в поле поиска."), QStringLiteral("Приложения"),
        QStringLiteral("search find app launcher focus"),
        [this] {
            navigateTo(1);
            if (applicationSearch_ != nullptr) {
                applicationSearch_->setFocus(Qt::ShortcutFocusReason);
                applicationSearch_->selectAll();
            }
        });

    add(QStringLiteral("shell.open-profile-selector"), QStringLiteral("Открыть выбор профиля"),
        QStringLiteral("Показать доступные проверенные профили оформления."), QStringLiteral("Персонализация"),
        QStringLiteral("profile design appearance theme selector"),
        [this] {
            if (profileSelector_ == nullptr) return;
            profileSelector_->setFocus(Qt::ShortcutFocusReason);
            profileSelector_->showPopup();
        });

    add(QStringLiteral("shell.reapply-profile"), QStringLiteral("Повторно применить профиль"),
        QStringLiteral("Пересобрать оформление из текущего проверенного профиля."), QStringLiteral("Персонализация"),
        QStringLiteral("profile apply restore design palette"),
        [this] { applyProfile(activeProfileId_); });

    add(QStringLiteral("shell.toggle-reduced-motion"), QStringLiteral("Переключить уменьшение анимации"),
        QStringLiteral("Сохранить локальную настройку reduced motion."), QStringLiteral("Доступность"),
        QStringLiteral("accessibility motion animation reduce performance"),
        [this] {
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
            const bool next = !settings.value(QStringLiteral("appearance/reduced-motion"), true).toBool();
            settings.setValue(QStringLiteral("appearance/reduced-motion"), next);
            settings.sync();
            if (settings.status() != QSettings::NoError) {
                QMessageBox::warning(this, QStringLiteral("Mora"), QStringLiteral("Не удалось сохранить настройку анимации."));
                return;
            }
            applyProfile(activeProfileId_, false);
            postNotification(next ? QStringLiteral("Уменьшение анимации включено.")
                                  : QStringLiteral("Уменьшение анимации выключено."));
        });

    add(QStringLiteral("shell.toggle-high-contrast"), QStringLiteral("Переключить повышенный контраст"),
        QStringLiteral("Сохранить контрастный режим локальной оболочки."), QStringLiteral("Доступность"),
        QStringLiteral("accessibility contrast text visibility"),
        [this] {
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
            const bool next = !settings.value(QStringLiteral("appearance/high-contrast"), false).toBool();
            settings.setValue(QStringLiteral("appearance/high-contrast"), next);
            settings.sync();
            if (settings.status() != QSettings::NoError) {
                QMessageBox::warning(this, QStringLiteral("Mora"), QStringLiteral("Не удалось сохранить настройку контрастности."));
                return;
            }
            applyProfile(activeProfileId_, false);
            postNotification(next ? QStringLiteral("Повышенный контраст включён.")
                                  : QStringLiteral("Повышенный контраст выключен."));
        });

    add(QStringLiteral("shell.toggle-dynamic-wallpaper"), QStringLiteral("Переключить динамические обои"),
        QStringLiteral("Менять локальную сцену по времени суток или оставить профильную."), QStringLiteral("Персонализация"),
        QStringLiteral("wallpaper background dynamic day night"),
        [this] {
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
            const QString current = settings.value(QStringLiteral("appearance/wallpaper"), QStringLiteral("profile")).toString();
            const QString next = current == QStringLiteral("dynamic") ? QStringLiteral("profile") : QStringLiteral("dynamic");
            settings.setValue(QStringLiteral("appearance/wallpaper"), next);
            settings.sync();
            if (settings.status() != QSettings::NoError) {
                QMessageBox::warning(this, QStringLiteral("Mora"), QStringLiteral("Не удалось сохранить режим обоев."));
                return;
            }
            refreshDynamicWallpaper();
            postNotification(next == QStringLiteral("dynamic")
                ? QStringLiteral("Динамические обои включены.")
                : QStringLiteral("Используется фон активного профиля."));
        });

    add(QStringLiteral("shell.refresh-wallpaper"), QStringLiteral("Обновить фон рабочего стола"),
        QStringLiteral("Применить текущий локальный режим фона."), QStringLiteral("Персонализация"),
        QStringLiteral("wallpaper refresh background profile"),
        [this] { refreshDynamicWallpaper(); });

    add(QStringLiteral("shell.copy-workspace"), QStringLiteral("Скопировать имя рабочего пространства"),
        QStringLiteral("Поместить текущее имя workspace в буфер обмена."), QStringLiteral("Рабочие пространства"),
        QStringLiteral("copy clipboard workspace project"),
        [this] { QApplication::clipboard()->setText(activeWorkspace_); });

    add(QStringLiteral("shell.copy-profile"), QStringLiteral("Скопировать ID профиля"),
        QStringLiteral("Поместить ID активного профиля в буфер обмена."), QStringLiteral("Персонализация"),
        QStringLiteral("copy clipboard profile identifier"),
        [this] { QApplication::clipboard()->setText(activeProfileId_); });

    add(QStringLiteral("shell.show-profile"), QStringLiteral("Показать активный профиль"),
        QStringLiteral("Показать ID и текущее состояние оформления."), QStringLiteral("Персонализация"),
        QStringLiteral("profile details inspect current design"),
        [this] {
            QMessageBox::information(this, QStringLiteral("Активный профиль Mora"),
                QStringLiteral("Профиль: %1\nРабочее пространство: %2")
                    .arg(activeProfileId_, activeWorkspace_));
        });

    add(QStringLiteral("shell.show-workspace"), QStringLiteral("Показать текущее рабочее пространство"),
        QStringLiteral("Открыть сведения о локальном workspace."), QStringLiteral("Рабочие пространства"),
        QStringLiteral("workspace details current project context"),
        [this] {
            QMessageBox::information(this, QStringLiteral("Рабочее пространство"),
                QStringLiteral("Активное пространство: %1").arg(activeWorkspace_));
        });

    add(QStringLiteral("shell.shortcuts-help"), QStringLiteral("Показать горячие клавиши"),
        QStringLiteral("Открыть краткую справку по управлению оболочкой."), QStringLiteral("Справка"),
        QStringLiteral("keyboard shortcuts hotkeys help"),
        [this] {
            QMessageBox::information(this, QStringLiteral("Горячие клавиши Mora"),
                QStringLiteral("Ctrl+K  — командная палитра\n"
                               "Ctrl+1…Ctrl+9  — разделы оболочки\n"
                               "F11  — полноэкранный режим\n"
                               "Enter  — выполнить выбранную команду\n"
                               "Esc  — закрыть палитру"));
        });

    const auto addTerminalCommand = [&add, this](
        const QString &id,
        const QString &title,
        const QString &description,
        const QString &keywords,
        const QString &command) {
        add(id, title, description, QStringLiteral("Диагностика"), keywords,
            [this, command] {
                navigateTo(3);
                if (terminalInput_ == nullptr) return;
                terminalInput_->setText(command);
                runTerminalCommand();
            });
    };

    addTerminalCommand(QStringLiteral("terminal.help"), QStringLiteral("Справка терминала"),
        QStringLiteral("Показать фиксированный список доступных диагностических команд."),
        QStringLiteral("terminal help commands"), QStringLiteral("help"));
    addTerminalCommand(QStringLiteral("terminal.version"), QStringLiteral("Версия оболочки"),
        QStringLiteral("Показать версию нативной оболочки."),
        QStringLiteral("version build release"), QStringLiteral("dak --version"));
    addTerminalCommand(QStringLiteral("terminal.system-status"), QStringLiteral("Состояние host-системы"),
        QStringLiteral("Прочитать сведения об ОС, ядре и архитектуре."),
        QStringLiteral("system os kernel architecture status"), QStringLiteral("system --status"));
    addTerminalCommand(QStringLiteral("terminal.storage-status"), QStringLiteral("Состояние накопителя"),
        QStringLiteral("Показать доступное и общее пространство корневого тома."),
        QStringLiteral("storage disk drive capacity free space"), QStringLiteral("storage --status"));
    addTerminalCommand(QStringLiteral("terminal.apps-list"), QStringLiteral("Список приложений"),
        QStringLiteral("Вывести записи реестра приложений и их статусы."),
        QStringLiteral("apps list registry catalogue"), QStringLiteral("apps --list"));
    addTerminalCommand(QStringLiteral("terminal.network-status"), QStringLiteral("Состояние сети"),
        QStringLiteral("Проверить наличие доверенного сетевого провайдера."),
        QStringLiteral("network connection provider status"), QStringLiteral("network --status"));

    add(QStringLiteral("apps.refresh-index"), QStringLiteral("Обновить список приложений"),
        QStringLiteral("Повторно построить карточки из текущего проверенного каталога."),
        QStringLiteral("Приложения"), QStringLiteral("apps refresh catalog index"),
        [this] { rebuildApplicationCards(); navigateTo(1); });

    int validProfiles = 0;
    for (size_t index = 0U; index < dak_blackline_profile_count(); ++index) {
        const dak_blackline_profile *profile = dak_blackline_profile_at(index);
        if (profile == nullptr || dak_blackline_profile_validate(profile) != DAK_BLACKLINE_PROFILE_ISSUE_NONE) continue;
        ++validProfiles;
        const QString profileId = QString::fromUtf8(profile->id);
        const QString profileName = QString::fromUtf8(profile->name);
        add(QStringLiteral("profile.") + profileId,
            QStringLiteral("Применить профиль: %1").arg(profileName),
            QStringLiteral("Переключить оформление на проверенный профиль %1.").arg(profileName),
            QStringLiteral("Профили"),
            QStringLiteral("profile theme design layout appearance %1 %2").arg(profileId, profileName),
            [this, profileId] {
                if (profileSelector_ != nullptr) {
                    const QSignalBlocker blocker(profileSelector_);
                    const int selected = profileSelector_->findData(profileId);
                    if (selected >= 0) profileSelector_->setCurrentIndex(selected);
                }
                applyProfile(profileId);
            });
    }

    for (const ApplicationInfo &application : catalog_.applications()) {
        const QString category = application.category.toCaseFolded();
        const bool audioOnlyUtility = application.id == QStringLiteral("concrete-thump")
            || application.id == QStringLiteral("audio-routing");
        if (audioOnlyUtility || category == QStringLiteral("audio")
            || category == QStringLiteral("multimedia")) continue;
        if (!application.launchable && application.nativeAction.isEmpty()) continue;

        const QString id = application.id;
        const QString name = application.name;
        const QString description = application.description;
        const QString keywords = QStringLiteral("application app launch run %1 %2 %3")
            .arg(id, name, application.category);
        add(QStringLiteral("app.") + id,
            QStringLiteral("Открыть приложение: %1").arg(name),
            appDisplayState(application) + QStringLiteral(" · ") + description,
            QStringLiteral("Приложения"),
            keywords,
            [this, id] { openApplication(id); });
    }

    return entries;
}

void BlacklineShellWindow::openCommandPalette()
{
    if (commandEntries_.isEmpty()) return;
    CommandPaletteDialog palette(commandEntries_, this);
    palette.exec();
}

bool BlacklineShellWindow::shellContractSatisfied() const
{
    return pages_ != nullptr
        && pages_->count() == 11
        && navigation_ != nullptr
        && navigation_->buttons().size() == 11
        && profileSelector_ != nullptr
        && commandPaletteShortcut_ != nullptr
        && profileSelector_->count() > 0
        && pulseButton_ != nullptr
        && catalog_.find(QStringLiteral("files")) != nullptr
        && catalog_.find(QStringLiteral("security")) != nullptr
        && workspaceGrid_ != nullptr
        && workspaceStore_.workspaces().size() >= 4;
}

void BlacklineShellWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    const int availableWidth = event->size().width();
    const int nextColumns = availableWidth < 1120 ? 2 : (availableWidth < 1500 ? 3 : 4);
    if (nextColumns != applicationColumns_) {
        applicationColumns_ = nextColumns;
        rebuildApplicationCards();
    }
}


void BlacklineShellWindow::openCommandPalette()
{
    struct Command {
        QString kind;
        QString id;
        QString title;
        QString detail;
        QString searchText;
    };

    QVector<Command> commands;
    const QList<QPair<QString, QStringList>> pages = {
        {QStringLiteral("Командный центр"), {QStringLiteral("home start desktop overview")}},
        {QStringLiteral("Приложения"), {QStringLiteral("apps launcher installed catalog")}},
        {QStringLiteral("Файлы"), {QStringLiteral("files folders storage explorer")}},
        {QStringLiteral("Терминал"), {QStringLiteral("terminal console commands read only")}},
        {QStringLiteral("Система"), {QStringLiteral("system status telemetry hardware observatory")}},
        {QStringLiteral("Настройки"), {QStringLiteral("settings appearance theme accessibility")}},
        {QStringLiteral("Магазин"), {QStringLiteral("store packages catalog install")}},
        {QStringLiteral("Рабочие столы"), {QStringLiteral("workspaces sessions context")}},
        {QStringLiteral("Уведомления"), {QStringLiteral("notifications activity history")}},
        {QStringLiteral("Центр управления"), {QStringLiteral("control center components repository")}}
    };

    for (int index = 0; index < pages.size(); ++index) {
        const auto &page = pages.at(index);
        commands.push_back({
            QStringLiteral("page"),
            QString::number(index),
            page.first,
            QStringLiteral("РАЗДЕЛ ОБОЛОЧКИ"),
            (page.first + QLatin1Char(' ') + page.second.join(QLatin1Char(' '))).toCaseFolded()
        });
    }

    for (const ApplicationInfo &app : catalog_.applications()) {
        if (app.nativeAction.isEmpty() && !app.launchable) {
            continue;
        }
        commands.push_back({
            QStringLiteral("app"),
            app.id,
            app.name,
            QStringLiteral("%1  ·  %2").arg(app.category, appDisplayState(app)),
            QStringList{app.name, app.id, app.category, app.description}.join(QLatin1Char(' ')).toCaseFolded()
        });
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Mora · Command Palette"));
    dialog.setModal(true);
    dialog.resize(780, 610);
    dialog.setMinimumSize(640, 440);
    dialog.setStyleSheet(QStringLiteral(
        "QDialog { background:#050505; color:#F5F5F5; }"
        "QLabel#paletteTitle { color:#FFE600; font-size:12px; font-weight:900; letter-spacing:2px; }"
        "QLabel#paletteHint { color:#A6A9AF; font-size:11px; }"
        "QLineEdit#paletteSearch { background:#141414; color:#FFFFFF; border:1px solid #4A4A4A;"
        " border-radius:12px; padding:14px 16px; font-size:16px; selection-background-color:#FFE600;"
        " selection-color:#050505; }"
        "QLineEdit#paletteSearch:focus { border:2px solid #FFE600; }"
        "QListWidget#paletteResults { background:#111315; color:#F5F5F5; border:1px solid #34373D;"
        " border-radius:12px; padding:6px; outline:0; }"
        "QListWidget#paletteResults::item { padding:13px 12px; border-bottom:1px solid #25282D; }"
        "QListWidget#paletteResults::item:selected { background:#2E2E2E; color:#FFE600;"
        " border-left:3px solid #FFE600; }"
    ));

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(18, 18, 18, 16);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("MORA  /  COMMAND PALETTE"), &dialog);
    title->setObjectName(QStringLiteral("paletteTitle"));
    auto *subtitle = new QLabel(
        QStringLiteral("Быстрый доступ к разделам и доступным нативным приложениям."), &dialog);
    subtitle->setObjectName(QStringLiteral("paletteHint"));
    auto *search = new QLineEdit(&dialog);
    search->setObjectName(QStringLiteral("paletteSearch"));
    search->setPlaceholderText(QStringLiteral("Найти приложение, раздел или действие…"));
    search->setClearButtonEnabled(true);
    auto *results = new QListWidget(&dialog);
    results->setObjectName(QStringLiteral("paletteResults"));
    results->setSpacing(2);
    results->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *footer = new QLabel(
        QStringLiteral("↑ ↓  НАВИГАЦИЯ     ENTER  ОТКРЫТЬ     ESC  ЗАКРЫТЬ     ·     ТОЛЬКО ДОСТУПНЫЕ ДЕЙСТВИЯ"),
        &dialog);
    footer->setObjectName(QStringLiteral("paletteHint"));

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(search);
    layout->addWidget(results, 1);
    layout->addWidget(footer);

    const auto rebuildResults = [&commands, results](const QString &queryText) {
        results->clear();
        const QString query = queryText.trimmed().toCaseFolded();
        int visible = 0;
        for (const Command &command : commands) {
            if (!query.isEmpty() && !command.searchText.contains(query)) {
                continue;
            }
            auto *item = new QListWidgetItem(
                QStringLiteral("%1    ·    %2").arg(command.title, command.detail), results);
            item->setData(Qt::UserRole, command.kind);
            item->setData(Qt::UserRole + 1, command.id);
            item->setToolTip(command.searchText);
            item->setSizeHint(QSize(0, 48));
            ++visible;
        }
        if (visible == 0) {
            auto *empty = new QListWidgetItem(
                QStringLiteral("Ничего не найдено · измени запрос или проверь написание."), results);
            empty->setFlags(Qt::NoItemFlags);
        } else {
            results->setCurrentRow(0);
        }
    };

    connect(search, &QLineEdit::textChanged, &dialog, rebuildResults);
    connect(search, &QLineEdit::returnPressed, &dialog, [&dialog, results] {
        const QListWidgetItem *current = results->currentItem();
        if (current != nullptr && current->flags().testFlag(Qt::ItemIsEnabled)) {
            dialog.accept();
        }
    });
    connect(results, &QListWidget::itemActivated, &dialog, [&dialog](QListWidgetItem *) {
        dialog.accept();
    });

    auto *moveDown = new QShortcut(QKeySequence(Qt::Key_Down), search);
    connect(moveDown, &QShortcut::activated, &dialog, [search, results] {
        if (!search->hasFocus() || results->count() == 0) {
            return;
        }
        results->setCurrentRow(0);
        results->setFocus(Qt::ShortcutFocusReason);
    });
    search->setFocus(Qt::ShortcutFocusReason);
    rebuildResults(QString());

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QListWidgetItem *selected = results->currentItem();
    if (selected == nullptr || !selected->flags().testFlag(Qt::ItemIsEnabled)) {
        return;
    }

    const QString kind = selected->data(Qt::UserRole).toString();
    const QString id = selected->data(Qt::UserRole + 1).toString();
    if (kind == QStringLiteral("page")) {
        bool ok = false;
        const int page = id.toInt(&ok);
        if (ok) {
            navigateTo(page);
        }
    } else if (kind == QStringLiteral("app")) {
        openApplication(id);
    }
}

void BlacklineShellWindow::navigateTo(int index)
{
    if (pages_ == nullptr || index < 0 || index >= pages_->count()) return;
    pages_->setCurrentIndex(index);
    if (navigation_ != nullptr) {
        if (QAbstractButton *button = navigation_->button(index)) button->setChecked(true);
    }
    static const QStringList titles = {
        QStringLiteral("COMMAND"), QStringLiteral("APPLICATIONS"), QStringLiteral("FILES"),
        QStringLiteral("TERMINAL"), QStringLiteral("SYSTEM"), QStringLiteral("SETTINGS"),
        QStringLiteral("STORE"), QStringLiteral("WORKSPACES"), QStringLiteral("NOTIFICATIONS"),
        QStringLiteral("CONTROL"), QStringLiteral("LIVE PULSE")
    };
    if (pageTitle_ != nullptr) pageTitle_->setText(titles.at(index));
    if (workspaceStatus_ != nullptr) workspaceStatus_->setText(QStringLiteral("ACTIVE WORKSPACE\n%1").arg(activeWorkspace_));
}

void BlacklineShellWindow::refreshDynamicWallpaper()
{
    if (root_ == nullptr) return;
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    const QString mode = settings.value(QStringLiteral("appearance/wallpaper"), QStringLiteral("profile")).toString();
    QString tone = mode;
    if (mode == QStringLiteral("dynamic")) {
        const int hour = QDateTime::currentDateTime().time().hour();
        tone = hour < 6 ? QStringLiteral("night")
            : (hour < 11 ? QStringLiteral("dawn")
            : (hour < 18 ? QStringLiteral("day") : QStringLiteral("dusk")));
    }
    if (tone != QStringLiteral("carbon") && tone != QStringLiteral("midnight")
        && tone != QStringLiteral("amber") && tone != QStringLiteral("dawn")
        && tone != QStringLiteral("day") && tone != QStringLiteral("dusk")
        && tone != QStringLiteral("night")) {
        tone = QStringLiteral("profile");
    }
    root_->setProperty("wallpaperTone", tone);
    if (QStyle *style = root_->style()) {
        style->unpolish(root_);
        style->polish(root_);
    }
    root_->update();
}

void BlacklineShellWindow::applyProfile(const QString &profileId, bool persist)
{
    const QByteArray id = profileId.toUtf8();
    const dak_blackline_profile *profile = dak_blackline_profile_find(id.constData());
    if (profile == nullptr || dak_blackline_profile_validate(profile) != DAK_BLACKLINE_PROFILE_ISSUE_NONE) {
        profile = dak_blackline_profile_at(0U);
    }
    if (profile == nullptr) return;

    activeProfileId_ = QString::fromUtf8(profile->id);
    const dak_desktop_palette *nativePalette = dak_desktop_default_palette();
    if (nativePalette == nullptr) return;
    const QString profileBackground = QString::fromLatin1(nativePalette->window_background);
    const QString surface = QString::fromLatin1(nativePalette->panel_background);
    const QString raised = QString::fromLatin1(nativePalette->raised_background);
    const QString text = QString::fromLatin1(nativePalette->foreground);
    const QString secondary = QString::fromLatin1(nativePalette->secondary_foreground);
    const QString accent = QString::fromLatin1(nativePalette->accent);
    const QString onAccent = QString::fromLatin1(nativePalette->accent_foreground);
    const QString border = QString::fromLatin1(nativePalette->border);
    const QString focus = QString::fromLatin1(nativePalette->accent_hover);
    QSettings appearance(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    const QString wallpaperMode = appearance.value(QStringLiteral("appearance/wallpaper"), QStringLiteral("profile")).toString();
    QString background = profileBackground;
    if (wallpaperMode == QStringLiteral("carbon") || wallpaperMode == QStringLiteral("midnight")
        || wallpaperMode == QStringLiteral("amber") || wallpaperMode == QStringLiteral("dawn")
        || wallpaperMode == QStringLiteral("day") || wallpaperMode == QStringLiteral("dusk")
        || wallpaperMode == QStringLiteral("night")) background = profileBackground;
    const bool highContrast = appearance.value(QStringLiteral("appearance/high-contrast"), false).toBool();
    const QString resolvedText = highContrast ? QStringLiteral("#FFFFFF") : text;
    const QString resolvedBorder = highContrast ? focus : border;

    const QString layoutStyle = QString::number(profile->layout);
    const QString sidebarStyle = QString::number(profile->sidebar_style);
    const QString dockStyle = QString::number(profile->dock_style);
    applicationColumns_ = profile->density == 0U ? 4 : (profile->density == 1U ? 3 : 2);
    bool scaleOk = false;
    const int scalePercent = appearance.value(QStringLiteral("appearance/scale"), QStringLiteral("100%"))
        .toString().remove(QLatin1Char('%')).toInt(&scaleOk);
    const int fontSizePx = scaleOk ? qBound(11, (13 * qBound(80, scalePercent, 150) + 50) / 100, 20) : 13;
    const bool reducedMotion = appearance.value(QStringLiteral("appearance/reduced-motion"), true).toBool();
    if (root_ != nullptr) root_->setProperty("reducedMotion", reducedMotion);

    if (root_ != nullptr) root_->setProperty("profileLayout", layoutStyle);
    if (sidebar_ != nullptr) {
        sidebar_->setProperty("sidebarStyle", sidebarStyle);
        static const int sidebarWidths[] = {190, 156, 176, 148, 156, 156, 196, 180, 168, 184};
        const size_t widthIndex = profile->sidebar_style <= 9U ? profile->sidebar_style : 1U;
        sidebar_->setFixedWidth(sidebarWidths[widthIndex]);
    }
    if (dock_ != nullptr) {
        dock_->setProperty("dockStyle", dockStyle);
        dock_->setVisible(profile->dock_style != 5U);
        if (auto *dockLayout = qobject_cast<QHBoxLayout *>(dock_->layout())) {
            dockLayout->setSpacing(profile->dock_style == 2U ? 14 : 8);
            dockLayout->setDirection((profile->dock_style == 3U || profile->dock_style == 7U)
                ? QBoxLayout::RightToLeft : QBoxLayout::LeftToRight);
        }
    }

    QString stylesheet = QStringLiteral(
        "QMainWindow, QWidget#blacklineRoot { background:%1; color:%2; }"
        "QWidget { color:%2; font-size:%12px; }"
        "QFrame#blacklineSidebar, QFrame#blacklineTopbar, QFrame#blacklineDock { background:%3; border:1px solid %4; border-radius:12px; }"
        "QFrame#blacklinePanel { background:%3; border:1px solid %4; border-radius:12px; }"
        "QFrame#blacklinePanel:hover { border-color:%5; }"
        "QLabel#brandMark { color:%5; font-size:25px; font-weight:900; letter-spacing:1px; }"
        "QLabel#pageHeading { color:%2; font-size:29px; font-weight:900; letter-spacing:1px; }"
        "QLabel#heroClock { color:%2; font-size:84px; font-weight:900; }"
        "QLabel#eyebrow { color:%5; font-size:11px; font-weight:800; letter-spacing:1px; }"
        "QLabel#panelHeading { color:%5; font-size:13px; font-weight:900; letter-spacing:1px; }"
        "QLabel#statValue { color:%2; font-size:17px; font-weight:700; }"
        "QLabel#mutedText, QLabel#statusLabel, QLabel#workspaceStatus { color:%6; }"
        "QLabel#topbarTitle { color:%2; font-size:16px; font-weight:900; letter-spacing:2px; }"
        "QLabel#clockLabel { color:%6; font-size:12px; font-weight:700; }"
        "QLabel#projectLine { color:%2; border-bottom:1px solid %4; padding:8px; }"
        "QPushButton#navButton { background:%7; color:%2; border:1px solid %4; border-radius:8px; padding:9px; text-align:left; font-weight:700; }"
        "QPushButton#navButton:hover { border-color:%5; }"
        "QPushButton#navButton:checked { background:%5; color:%8; border-color:%5; }"
        "QPushButton#primaryAction { background:%5; color:%8; border:1px solid %5; border-radius:8px; padding:9px 14px; font-weight:900; }"
        "QPushButton#secondaryAction { background:%7; color:%2; border:1px solid %4; border-radius:8px; padding:9px 14px; font-weight:700; }"
        "QPushButton:hover { border-color:%9; }"
        "QLineEdit, QComboBox, QListWidget, QPlainTextEdit { background:%7; color:%2; border:1px solid %4; border-radius:8px; padding:8px; selection-background-color:%5; selection-color:%8; }"
        "QPlainTextEdit#terminalOutput { background:%10; color:%11; font-family:Consolas, 'Cascadia Mono', monospace; font-size:14px; }"
        "QScrollArea { border:0; background:transparent; }"
        "QCheckBox { spacing:10px; padding:8px; }"
        "QCheckBox::indicator { width:18px; height:18px; }"
        "QComboBox QAbstractItemView { background:%7; color:%2; selection-background-color:%5; selection-color:%8; }"
        "QFrame#blacklineSidebar[sidebarStyle=\"2\"] { border-right:3px solid %5; border-radius:4px; }"
        "QFrame#blacklineSidebar[sidebarStyle=\"5\"] { border-left:3px solid %5; border-radius:2px; }"
        "QFrame#blacklineDock[dockStyle=\"2\"] { border-radius:22px; margin-left:40px; margin-right:40px; }"
        "QFrame#blacklineDock[dockStyle=\"3\"] { border-top:2px solid %5; border-radius:3px; }"
        "QFrame#blacklineDock[dockStyle=\"7\"] { border-bottom:3px solid %5; border-radius:3px; }"
        "QWidget#blacklineRoot[profileLayout=\"3\"] QLabel#pageHeading { font-size:36px; letter-spacing:2px; }"
        "QWidget#blacklineRoot[profileLayout=\"4\"] QFrame#blacklinePanel { border-radius:2px; }"
        "QWidget#blacklineRoot[profileLayout=\"5\"] QFrame#blacklinePanel { border-radius:5px; }"
        "QWidget#blacklineRoot[profileLayout=\"6\"] QLabel#pageHeading { font-size:34px; letter-spacing:3px; }"
        "QWidget#blacklineRoot[profileLayout=\"7\"] QFrame#blacklinePanel { border-radius:3px; }"
        "QWidget#blacklineRoot[profileLayout=\"8\"] QPlainTextEdit#terminalOutput { border:2px solid %5; }"
        "QWidget#blacklineRoot[profileLayout=\"10\"] QFrame#blacklinePanel { border-left:3px solid %5; }"
        "QWidget#blacklineRoot[wallpaperTone=\"carbon\"] { background:#080A0C; }"
        "QWidget#blacklineRoot[wallpaperTone=\"midnight\"] { background:#080A0C; }"
        "QWidget#blacklineRoot[wallpaperTone=\"amber\"] { background:#080A0C; }"
        "QWidget#blacklineRoot[wallpaperTone=\"dawn\"] { background:#080A0C; }"
        "QWidget#blacklineRoot[wallpaperTone=\"day\"] { background:#080A0C; }"
        "QWidget#blacklineRoot[wallpaperTone=\"dusk\"] { background:#080A0C; }"
        "QWidget#blacklineRoot[wallpaperTone=\"night\"] { background:#080A0C; }"
    );
    stylesheet = stylesheet.arg(background).arg(resolvedText).arg(surface).arg(resolvedBorder)
        .arg(accent).arg(secondary).arg(raised).arg(onAccent).arg(focus)
        .arg(surface).arg(secondary).arg(fontSizePx);
    setStyleSheet(stylesheet);
    refreshDynamicWallpaper();

    if (profileSelector_ != nullptr) {
        const int index = profileSelector_->findData(activeProfileId_);
        if (index >= 0 && profileSelector_->currentIndex() != index) {
            const QSignalBlocker blocker(profileSelector_);
            profileSelector_->setCurrentIndex(index);
        }
    }
    if (persist) {
        QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
        settings.setValue(QStringLiteral("appearance/profile"), activeProfileId_);
        settings.sync();
        postNotification(QStringLiteral("Активирован дизайн-профиль %1.").arg(QString::fromUtf8(profile->name)), QStringLiteral("Appearance"), dak::notifications::Severity::Success);
    }
    if (applicationCategory_ != nullptr) {
        const QString category = profile->layout == DAK_BLACKLINE_LAYOUT_STUDIO
            ? QStringLiteral("Multimedia")
            : (profile->layout == DAK_BLACKLINE_LAYOUT_GAMING ? QStringLiteral("Games") : QStringLiteral("Все приложения"));
        const int categoryIndex = applicationCategory_->findText(category);
        if (categoryIndex >= 0) applicationCategory_->setCurrentIndex(categoryIndex);
    }
    switch (profile->layout) {
    case DAK_BLACKLINE_LAYOUT_HOME:
    case DAK_BLACKLINE_LAYOUT_CINEMATIC:
        navigateTo(0);
        break;
    case DAK_BLACKLINE_LAYOUT_LAUNCHER:
        navigateTo(1);
        break;
    case DAK_BLACKLINE_LAYOUT_TIMELINE:
        navigateTo(8);
        break;
    case DAK_BLACKLINE_LAYOUT_GRID:
        navigateTo(4);
        break;
    case DAK_BLACKLINE_LAYOUT_MINIMAL:
    case DAK_BLACKLINE_LAYOUT_CONSOLE:
        navigateTo(3);
        break;
    case DAK_BLACKLINE_LAYOUT_STUDIO:
    case DAK_BLACKLINE_LAYOUT_GAMING:
        navigateTo(1);
        break;
    case DAK_BLACKLINE_LAYOUT_CONTROL:
        navigateTo(9);
        break;
    default:
        navigateTo(0);
        break;
    }
    rebuildApplicationCards();

}
