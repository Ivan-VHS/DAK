#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "system_pulse.hpp"
#include "window_taskbar.hpp"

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
#include <QMenu>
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
    setWindowTitle(QStringLiteral("DAK OS // MORA"));
    resize(1600, 960);
    setMinimumSize(960, 640);
    setWindowFlag(Qt::Window, true);
    buildUi();

    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    activeWorkspace_ = settings.value(QStringLiteral("workspace/active"), QStringLiteral("DAK")).toString();
    if (windowTaskbar_ != nullptr) windowTaskbar_->setActiveWorkspace(activeWorkspace_);
    applyProfile(settings.value(QStringLiteral("appearance/profile"), QStringLiteral("nxe-noir")).toString(), false);
    refreshSystemFacts();
    refreshNotifications();

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        const QDateTime now = QDateTime::currentDateTime();
        if (clock_ != nullptr) {
            clock_->setText(now.toString(QStringLiteral("ddd · dd MMM yyyy · HH:mm")));
        }
        if (auto *homeClock = findChild<QLabel *>(QStringLiteral("homeClock"))) {
            homeClock->setText(now.toString(QStringLiteral("HH:mm")));
        }
        if (auto *homeDate = findChild<QLabel *>(QStringLiteral("homeDate"))) {
            homeDate->setText(now.toString(QStringLiteral("dddd  ·  dd MMMM yyyy")));
        }
        refreshSystemFacts();
    });
    timer->start(1000);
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

    auto *brand = new QLabel(QStringLiteral("DAK OS\nBLACKLINE"), sidebar);
    brand->setObjectName(QStringLiteral("brandMark"));
    brand->setWordWrap(true);
    sidebarLayout->addWidget(brand);
    sidebarLayout->addWidget(makeEyebrow(QStringLiteral("NATIVE DESKTOP // v1"), sidebar));

    const QStringList names = {
        QStringLiteral("КОМАНДНЫЙ ЦЕНТР"), QStringLiteral("ПРИЛОЖЕНИЯ"), QStringLiteral("ФАЙЛЫ"),
        QStringLiteral("ТЕРМИНАЛ"), QStringLiteral("СИСТЕМНЫЙ ИНТЕЛЛЕКТ"), QStringLiteral("НАСТРОЙКИ"),
        QStringLiteral("МАГАЗИН"), QStringLiteral("РАБОЧИЕ СТОЛЫ"), QStringLiteral("УВЕДОМЛЕНИЯ"),
        QStringLiteral("ЦЕНТР УПРАВЛЕНИЯ")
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
        const auto answer = QMessageBox::question(this, QStringLiteral("DUCK BLACKLINE"),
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
    auto *startButton = makeAction(QStringLiteral("DAK"), topbar, true);
    startButton->setObjectName(QStringLiteral("moraTopbarStart"));
    startButton->setMinimumWidth(64);
    startButton->setToolTip(QStringLiteral("Главное меню DAK"));
    auto *startMenu = new QMenu(startButton);
    startMenu->setObjectName(QStringLiteral("moraStartMenu"));
    const QList<QPair<QString, int>> startEntries = {
        {QStringLiteral("Главный экран"), 0},
        {QStringLiteral("Приложения"), 1},
        {QStringLiteral("Файлы"), 2},
        {QStringLiteral("Терминал"), 3},
        {QStringLiteral("Система"), 4},
        {QStringLiteral("Настройки"), 5},
        {QStringLiteral("Рабочие столы"), 7},
        {QStringLiteral("Уведомления"), 8},
        {QStringLiteral("Центр управления"), 9}
    };
    for (const auto &entry : startEntries) {
        QAction *action = startMenu->addAction(entry.first);
        connect(action, &QAction::triggered, this, [this, page = entry.second] {
            navigateTo(page);
        });
    }
    startButton->setMenu(startMenu);
    topbarLayout->addWidget(startButton);

    pageTitle_ = new QLabel(QStringLiteral("COMMAND"), topbar);
    pageTitle_->setObjectName(QStringLiteral("topbarTitle"));
    topbarLayout->addWidget(pageTitle_);

    auto *searchButton = makeAction(QStringLiteral("ПОИСК"), topbar);
    searchButton->setObjectName(QStringLiteral("moraTopbarSearch"));
    searchButton->setMinimumWidth(68);
    searchButton->setToolTip(QStringLiteral("Поиск приложений и системных команд"));
    searchButton->setAccessibleName(QStringLiteral("Поиск приложений и системных команд"));
    connect(searchButton, &QPushButton::clicked, this, [this] {
        navigateTo(1);
        if (applicationSearch_ != nullptr) {
            applicationSearch_->setFocus(Qt::ShortcutFocusReason);
            applicationSearch_->selectAll();
        }
    });
    topbarLayout->addWidget(searchButton);

    auto *notificationsButton = makeAction(QStringLiteral("УВЕД."), topbar);
    notificationsButton->setObjectName(QStringLiteral("moraTopbarNotifications"));
    notificationsButton->setMinimumWidth(58);
    notificationsButton->setToolTip(QStringLiteral("Открыть историю уведомлений"));
    notificationsButton->setAccessibleName(QStringLiteral("Открыть историю уведомлений"));
    connect(notificationsButton, &QPushButton::clicked, this, [this] { navigateTo(8); });
    topbarLayout->addWidget(notificationsButton);

    auto *quickSettingsButton = makeAction(QStringLiteral("НАСТР."), topbar);
    quickSettingsButton->setObjectName(QStringLiteral("moraTopbarQuickSettings"));
    quickSettingsButton->setMinimumWidth(64);
    quickSettingsButton->setToolTip(QStringLiteral("Открыть быстрые настройки"));
    quickSettingsButton->setAccessibleName(QStringLiteral("Открыть быстрые настройки"));
    connect(quickSettingsButton, &QPushButton::clicked, this, [this] { navigateTo(9); });
    topbarLayout->addWidget(quickSettingsButton);

    topbarLayout->addStretch(1);
    profileSelector_ = new QComboBox(topbar);
    profileSelector_->setObjectName(QStringLiteral("profileSelector"));
    profileSelector_->setMaximumWidth(136);
    for (size_t index = 0U; index < dak_blackline_profile_count(); ++index) {
        const dak_blackline_profile *profile = dak_blackline_profile_at(index);
        if (profile == nullptr || dak_blackline_profile_validate(profile) != DAK_BLACKLINE_PROFILE_ISSUE_NONE) continue;
        profileSelector_->addItem(QString::fromUtf8(profile->name), QString::fromUtf8(profile->id));
    }
    topbarLayout->addWidget(profileSelector_);
    auto *pulseIndicator = createSystemPulseIndicator(topbar);
    connect(pulseIndicator, &QPushButton::clicked, this, [this] { navigateTo(9); });
    topbarLayout->addWidget(pulseIndicator);
    clock_ = new QLabel(topbar);
    clock_->setObjectName(QStringLiteral("clockLabel"));
    clock_->setMinimumWidth(184);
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
    contentLayout->addWidget(pages_, 1);

    auto *dock = new QFrame(content);
    dock_ = dock;
    dock->setObjectName(QStringLiteral("blacklineDock"));
    auto *dockLayout = new QHBoxLayout(dock);
    dockLayout->setContentsMargins(10, 6, 10, 6);
    dockLayout->setSpacing(8);
    const QList<QPair<QString, int>> dockEntries = {
        {QStringLiteral("ПУСК"), 0},
        {QStringLiteral("ПРИЛ."), 1},
        {QStringLiteral("ФАЙЛЫ"), 2},
        {QStringLiteral("ТЕРМ."), 3},
        {QStringLiteral("СИСТ."), 4},
        {QStringLiteral("НАСТР."), 5}
    };
    for (const auto &entry : dockEntries) {
        auto *button = makeAction(entry.first, dock);
        button->setMinimumWidth(60);
        button->setMaximumWidth(94);
        button->setToolTip(entry.first);
        connect(button, &QPushButton::clicked, this, [this, page = entry.second] { navigateTo(page); });
        dockLayout->addWidget(button);
    }
    windowTaskbar_ = new WindowTaskbarController(this, dock);
    windowTaskbar_->widget()->setMinimumWidth(96);
    windowTaskbar_->setActiveWorkspace(activeWorkspace_);
    dockLayout->addWidget(windowTaskbar_->widget(), 1);

    dockLayout->addStretch(1);
    status_ = new QLabel(QStringLiteral("HOST · MORA"), dock);
    status_->setObjectName(QStringLiteral("statusLabel"));
    dockLayout->addWidget(status_);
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
    auto *palette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(palette, &QShortcut::activated, this, [this] {
        navigateTo(1);
        if (applicationSearch_ != nullptr) {
            applicationSearch_->setFocus(Qt::ShortcutFocusReason);
            applicationSearch_->selectAll();
        }
    });
    for (int index = 0; index < 9; ++index) {
        auto *shortcut = new QShortcut(QKeySequence(Qt::CTRL | (Qt::Key_1 + index)), this);
        connect(shortcut, &QShortcut::activated, this, [this, index] { navigateTo(index); });
    }
}

bool BlacklineShellWindow::shellContractSatisfied() const
{
    return pages_ != nullptr
        && pages_->count() == 10
        && navigation_ != nullptr
        && navigation_->buttons().size() == 10
        && profileSelector_ != nullptr
        && profileSelector_->count() > 0
        && catalog_.find(QStringLiteral("files")) != nullptr
        && catalog_.find(QStringLiteral("security")) != nullptr
        && systemAtlas_ != nullptr
        && systemAtlas_->isValid()
        && findChild<QScrollArea *>(QStringLiteral("moraHomePage")) != nullptr
        && findChild<QLabel *>(QStringLiteral("homeClock")) != nullptr
        && findChild<QWidget *>(QStringLiteral("homeQuickLaunch")) != nullptr
        && findChild<QWidget *>(QStringLiteral("homeSessionPanel")) != nullptr
        && findChild<QLabel *>(QStringLiteral("homeKernelBoundary")) != nullptr
        && findChild<QWidget *>(QStringLiteral("homeSystemPanel")) != nullptr
        && findChild<QWidget *>(QStringLiteral("homeWorkspacePanel")) != nullptr
        && findChild<QPushButton *>(QStringLiteral("moraTopbarStart")) != nullptr
        && findChild<QPushButton *>(QStringLiteral("moraTopbarSearch")) != nullptr
        && findChild<QPushButton *>(QStringLiteral("moraTopbarNotifications")) != nullptr
        && findChild<QPushButton *>(QStringLiteral("moraTopbarQuickSettings")) != nullptr
        && findChild<QWidget *>(QStringLiteral("moraRunningWindows")) != nullptr;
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

bool BlacklineShellWindow::shellContractSatisfied() const
{
    return pages_ != nullptr
        && pages_->count() == 10
        && navigation_ != nullptr
        && navigation_->buttons().size() == 10
        && profileSelector_ != nullptr
        && profileSelector_->count() > 0
        && catalog_.find(QStringLiteral("files")) != nullptr
        && catalog_.find(QStringLiteral("security")) != nullptr;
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

void BlacklineShellWindow::navigateTo(int index)
{
    if (pages_ == nullptr || index < 0 || index >= pages_->count()) return;
    pages_->setCurrentIndex(index);
    if (navigation_ != nullptr) {
        if (QAbstractButton *button = navigation_->button(index)) button->setChecked(true);
    }
    static const QStringList titles = {
        QStringLiteral("COMMAND"), QStringLiteral("APPLICATIONS"), QStringLiteral("FILES"),
        QStringLiteral("TERMINAL"), QStringLiteral("INTELLIGENCE"), QStringLiteral("SETTINGS"),
        QStringLiteral("STORE"), QStringLiteral("WORKSPACES"), QStringLiteral("NOTIFICATIONS"),
        QStringLiteral("CONTROL")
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
    const QString profileBackground = colorHex(profile->background);
    const QString surface = colorHex(profile->surface);
    const QString raised = colorHex(profile->raised);
    const QString text = colorHex(profile->text);
    const QString secondary = colorHex(profile->secondary);
    const QString accent = colorHex(profile->accent);
    const QString onAccent = colorHex(profile->on_accent);
    const QString border = colorHex(profile->border);
    const QString focus = colorHex(profile->focus);
    QSettings appearance(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    const QString wallpaperMode = appearance.value(QStringLiteral("appearance/wallpaper"), QStringLiteral("profile")).toString();
    QString background = profileBackground;
    if (wallpaperMode == QStringLiteral("carbon")) background = QStringLiteral("#090A0B");
    else if (wallpaperMode == QStringLiteral("midnight")) background = QStringLiteral("#070A12");
    else if (wallpaperMode == QStringLiteral("amber")) background = QStringLiteral("#120E08");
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
        "QMainWindow { background:%1; }"
        "QWidget#blacklineRoot { background:%3; background:qradialgradient(cx:0.50 cy:0.16 radius:1.15, fx:0.50 fy:0.16, stop:0 #1A1E21, stop:0.42 #0B0E10, stop:1 #050607); color:%2; }"
        "QWidget { color:%2; font-size:%12px; }"
        "QFrame#blacklineSidebar, QFrame#blacklineTopbar, QFrame#blacklineDock { background:%3; background:qlineargradient(x1:0 y1:0 x2:1 y2:1, stop:0 rgba(255,255,255,25), stop:0.26 rgba(255,255,255,12), stop:1 rgba(17,20,23,224)); border:1px solid %4; border-top:1px solid rgba(255,230,0,58); border-radius:17px; }"
        "QFrame#blacklinePanel { background:%3; background:qlineargradient(x1:0 y1:0 x2:1 y2:1, stop:0 rgba(255,255,255,22), stop:0.24 rgba(255,255,255,10), stop:1 rgba(18,21,24,220)); border:1px solid %4; border-top:1px solid rgba(255,255,255,64); border-radius:18px; }"
        "QFrame#blacklinePanel:hover { border-color:rgba(255,230,0,92); }"
        "QLabel#brandMark { color:%5; font-size:25px; font-weight:900; letter-spacing:1px; }"
        "QLabel#pageHeading { color:%2; font-size:29px; font-weight:900; letter-spacing:1px; }"
        "QLabel#heroClock { color:%2; font-size:84px; font-weight:900; }"
        "QLabel#eyebrow { color:%5; font-size:11px; font-weight:800; letter-spacing:1px; }"
        "QLabel#panelHeading { color:%5; font-size:13px; font-weight:900; letter-spacing:1px; }"
        "QLabel#statValue { color:%2; font-size:17px; font-weight:700; }"
        "QLabel#mutedText, QLabel#statusLabel, QLabel#workspaceStatus { color:%6; }"
        "QLabel#topbarTitle { color:%2; font-size:16px; font-weight:900; letter-spacing:2px; }"
        "QLabel#clockLabel { color:%6; font-size:12px; font-weight:700; }"
        "QLabel#projectLine { color:%2; border-bottom:1px solid rgba(255,255,255,32); padding:8px; }"
        "QPushButton#navButton { background:rgba(255,255,255,9); color:%2; border:1px solid rgba(255,255,255,28); border-radius:11px; padding:9px; min-height:44px; text-align:left; font-weight:700; }"
        "QPushButton#navButton:hover { background:rgba(255,255,255,22); border-color:rgba(255,230,0,90); }"
        "QPushButton#navButton:checked { background:rgba(255,230,0,36); color:%2; border:1px solid rgba(255,230,0,160); border-left:3px solid %5; }"
        "QPushButton#primaryAction { background:qlineargradient(x1:0 y1:0 x2:0 y2:1, stop:0 #FFF06A, stop:1 %5); color:%8; border:1px solid rgba(255,245,150,190); border-radius:11px; padding:9px 14px; font-weight:900; }"
        "QPushButton#secondaryAction { background:rgba(255,255,255,12); color:%2; border:1px solid rgba(255,255,255,38); border-radius:11px; padding:9px 14px; font-weight:700; }"
        "QPushButton:hover { border-color:%9; }"
        "QPushButton:focus { border:2px solid %9; }"
        "QLineEdit, QComboBox, QListWidget, QPlainTextEdit { background:rgba(12,15,17,218); color:%2; border:1px solid rgba(255,255,255,42); border-radius:10px; padding:8px; selection-background-color:%5; selection-color:%8; }"
        "QPlainTextEdit#terminalOutput { background:%10; color:%11; font-family:Consolas, 'Cascadia Mono', monospace; font-size:14px; }"
        "QScrollArea { border:0; background:transparent; }"
        "QCheckBox { spacing:10px; padding:8px; }"
        "QCheckBox::indicator { width:18px; height:18px; }"
        "QComboBox QAbstractItemView { background:%7; color:%2; selection-background-color:%5; selection-color:%8; }"
        "QFrame#homeHero { background:qlineargradient(x1:0 y1:0 x2:1 y2:1, stop:0 rgba(255,230,0,34), stop:0.18 rgba(255,255,255,20), stop:1 rgba(12,15,17,224)); border:1px solid rgba(255,230,0,102); border-radius:22px; }"
        "QFrame#homeSessionPanel { background:qlineargradient(x1:0 y1:0 x2:1 y2:1, stop:0 rgba(255,255,255,18), stop:1 rgba(12,15,17,232)); border:1px solid rgba(255,255,255,46); border-radius:20px; }"
        "QFrame#homeQuickCard { background:qlineargradient(x1:0 y1:0 x2:0 y2:1, stop:0 rgba(255,255,255,19), stop:1 rgba(10,12,14,205)); border:1px solid rgba(255,255,255,34); border-radius:13px; }"
        "QFrame#homeQuickCard:hover { border-color:rgba(255,230,0,108); background:rgba(255,255,255,20); }"
        "QLabel#homeTitle { color:%2; font-size:27px; font-weight:900; letter-spacing:0.4px; }"
        "QLabel#homeSubtitle, QLabel#homeHeroDescription, QLabel#homeSessionDetail, QLabel#homeMuted { color:%6; font-size:12px; }"
        "QLabel#homeClock { color:%2; font-size:58px; font-weight:900; letter-spacing:-2px; }"
        "QLabel#homeDate { color:%6; font-size:11px; font-weight:700; }"
        "QLabel#homeHeroHeading { color:%2; font-size:21px; font-weight:850; }"
        "QLabel#homeSessionState { color:%5; font-size:12px; font-weight:900; }"
        "QLabel#homeKernelBoundary { color:%5; background:rgba(255,230,0,16); border:1px solid rgba(255,230,0,70); border-radius:10px; padding:10px; font-size:11px; font-weight:900; }"
        "QLabel#homeQuickName { color:%2; font-size:15px; font-weight:850; }"
        "QLabel#homeQuickState, QLabel#homeMetricSource { color:%5; font-size:10px; font-weight:800; letter-spacing:0.6px; }"
        "QLabel#homeQuickDescription { color:%6; font-size:11px; }"
        "QLabel#homeMetricOs, QLabel#homeMetricArchitecture, QLabel#homeMetricCpu, QLabel#homeMetricStorage { color:%2; background:rgba(255,255,255,9); border:1px solid rgba(255,255,255,24); border-radius:9px; padding:8px; font-size:11px; font-weight:700; }"
        "QLabel#homeProviderNote { color:%6; font-size:10px; }"
        "QLabel#homeCatalogSummary { color:%5; font-size:10px; font-weight:850; }"
        "QPushButton#homeCommandButton, QPushButton#homeOpenCatalog, QPushButton#homeQuickOpen { min-height:44px; background:qlineargradient(x1:0 y1:0 x2:0 y2:1, stop:0 #FFF06A, stop:1 %5); color:%8; border:1px solid rgba(255,245,150,190); border-radius:11px; padding:9px 14px; font-weight:900; }"
        "QPushButton#homeAllAppsButton { min-height:44px; background:rgba(255,255,255,12); color:%2; border:1px solid rgba(255,255,255,38); border-radius:11px; padding:9px 14px; font-weight:700; }"
        "QPushButton#homeWorkspaceButton { min-height:48px; background:rgba(255,255,255,10); border:1px solid rgba(255,255,255,34); border-radius:11px; font-weight:850; }"
        "QPushButton#homeWorkspaceButton[active=\"true\"] { background:rgba(255,230,0,36); border-color:rgba(255,230,0,145); color:%2; }"
        "QWidget#blacklineRoot[profileLayout=\"3\"] QLabel#pageHeading { font-size:36px; letter-spacing:2px; }"
        "QWidget#blacklineRoot[profileLayout=\"4\"] QFrame#blacklinePanel { border-radius:2px; }"
        "QWidget#blacklineRoot[profileLayout=\"5\"] QFrame#blacklinePanel { border-radius:5px; }"
        "QWidget#blacklineRoot[profileLayout=\"6\"] QLabel#pageHeading { font-size:34px; letter-spacing:3px; }"
        "QWidget#blacklineRoot[profileLayout=\"7\"] QFrame#blacklinePanel { border-radius:3px; }"
        "QWidget#blacklineRoot[profileLayout=\"8\"] QPlainTextEdit#terminalOutput { border:2px solid %5; }"
        "QWidget#blacklineRoot[profileLayout=\"10\"] QFrame#blacklinePanel { border-left:3px solid %5; }"
        "QWidget#blacklineRoot[wallpaperTone=\"carbon\"] { background:qradialgradient(cx:0.5 cy:0.2 radius:1.0, fx:0.5 fy:0.2, stop:0 #131719, stop:1 #050607); }"
        "QWidget#blacklineRoot[wallpaperTone=\"midnight\"] { background:qradialgradient(cx:0.5 cy:0.1 radius:1.3, fx:0.5 fy:0.1, stop:0 #171B20, stop:1 #040506); }"
        "QWidget#blacklineRoot[wallpaperTone=\"amber\"] { background:qradialgradient(cx:0.8 cy:0.1 radius:1.0, fx:0.8 fy:0.1, stop:0 rgba(255,230,0,22), stop:0.4 #0C0F10, stop:1 #050607); }"
        "QWidget#blacklineRoot[wallpaperTone=\"dawn\"], QWidget#blacklineRoot[wallpaperTone=\"day\"] { background:qradialgradient(cx:0.5 cy:0.0 radius:1.3, fx:0.5 fy:0.0, stop:0 #1A1D1E, stop:1 #050607); }"
        "QWidget#blacklineRoot[wallpaperTone=\"dusk\"], QWidget#blacklineRoot[wallpaperTone=\"night\"] { background:qradialgradient(cx:0.8 cy:0.1 radius:1.2, fx:0.8 fy:0.1, stop:0 #141619, stop:1 #050607); }"
    );
    stylesheet = stylesheet.arg(background).arg(resolvedText).arg(surface).arg(resolvedBorder)
        .arg(accent).arg(secondary).arg(raised).arg(onAccent).arg(focus)
        .arg(QStringLiteral("#050607")).arg(QStringLiteral("#E7EDF0")).arg(fontSizePx);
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
        postNotification(QStringLiteral("Активирован дизайн-профиль %1.").arg(QString::fromUtf8(profile->name)));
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

    if (status_ != nullptr) {
        status_->setText(QStringLiteral("PROFILE · %1 · LOCAL SHELL").arg(QString::fromUtf8(profile->name)));
    }
}
