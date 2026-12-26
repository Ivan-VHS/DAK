#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "blackline_desktop_profiles.h"

#include <QAbstractButton>
#include <QApplication>
#include <QFont>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDateTime>
#include <QDir>
#include <QFormLayout>
#include <QFrame>
#include <QGuiApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QScreen>
#include <QSysInfo>
#include <QVBoxLayout>
#include <QWidget>

using namespace blackline_ui;

QWidget *BlacklineShellWindow::buildSettingsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("06 // APPEARANCE & SESSION"), page));
    layout->addWidget(makeHeading(QStringLiteral("НАСТРОЙКИ / DESIGN SYSTEM"), page));
    auto *split = new QHBoxLayout;
    auto *groups = makePanel(QStringLiteral("КАТЕГОРИИ"), page);
    auto *groupsLayout = qobject_cast<QVBoxLayout *>(groups->layout());
    for (const QString &group : {QStringLiteral("Внешний вид"), QStringLiteral("Рабочий стол"),
        QStringLiteral("Специальные возможности"), QStringLiteral("Локальные данные"), QStringLiteral("Безопасность")}) {
        auto *label = new QLabel(QStringLiteral("///  %1").arg(group), groups);
        label->setObjectName(QStringLiteral("projectLine"));
        groupsLayout->addWidget(label);
    }
    split->addWidget(groups, 1);

    auto *options = makePanel(QStringLiteral("BLACKLINE APPEARANCE"), page);
    auto *form = new QFormLayout;
    auto *contrast = new QCheckBox(QStringLiteral("Повышенный контраст оболочки"), options);
    auto *motion = new QCheckBox(QStringLiteral("Сократить декоративные эффекты"), options);
    auto *scale = new QComboBox(options);
    scale->addItems({QStringLiteral("90%"), QStringLiteral("100%"), QStringLiteral("110%"), QStringLiteral("125%"), QStringLiteral("150%")});
    auto *wallpaper = new QComboBox(options);
    wallpaper->addItem(QStringLiteral("Палитра активного профиля"), QStringLiteral("profile"));
    wallpaper->addItem(QStringLiteral("Carbon · чёрный"), QStringLiteral("carbon"));
    wallpaper->addItem(QStringLiteral("Midnight · холодный"), QStringLiteral("midnight"));
    wallpaper->addItem(QStringLiteral("Amber · тёплый"), QStringLiteral("amber"));
    wallpaper->addItem(QStringLiteral("Dynamic · по времени суток"), QStringLiteral("dynamic"));
    auto *profileText = new QLabel(QStringLiteral("Профиль дизайна выбирается в верхней панели. Системные цвета и масштаб приложений вне DAK не изменяются."), options);
    profileText->setWordWrap(true);
    profileText->setObjectName(QStringLiteral("mutedText"));
    QSettings stored(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    contrast->setChecked(stored.value(QStringLiteral("appearance/high-contrast"), false).toBool());
    const int wallpaperIndex = wallpaper->findData(
        stored.value(QStringLiteral("appearance/wallpaper"), QStringLiteral("profile")).toString());
    if (wallpaperIndex >= 0) wallpaper->setCurrentIndex(wallpaperIndex);
    motion->setChecked(stored.value(QStringLiteral("appearance/reduced-motion"), true).toBool());
    const int scaleIndex = scale->findText(stored.value(QStringLiteral("appearance/scale"), QStringLiteral("100%")).toString());
    if (scaleIndex >= 0) scale->setCurrentIndex(scaleIndex);
    form->addRow(QStringLiteral("Масштаб оболочки"), scale);
    form->addRow(QStringLiteral("Фон рабочего стола"), wallpaper);
    form->addRow(QString(), contrast);
    form->addRow(QString(), motion);
    auto *optionsLayout = qobject_cast<QVBoxLayout *>(options->layout());
    optionsLayout->addLayout(form);
    optionsLayout->addWidget(profileText);
    QString hostUser = qEnvironmentVariable("USERNAME");
    if (hostUser.isEmpty()) hostUser = qEnvironmentVariable("USER");
    if (hostUser.isEmpty()) hostUser = QStringLiteral("unknown");
    auto *userContext = new QLabel(
        QStringLiteral("ТЕКУЩАЯ УЧЁТНАЯ ЗАПИСЬ HOST\n%1 · %2\n"
                       "Это сведения о пользователе хост-системы. Создание системных пользователей Duck "
                       "станет доступно после подключения kernel account service.")
            .arg(hostUser, QDir::toNativeSeparators(QDir::homePath())), options);
    userContext->setWordWrap(true);
    userContext->setObjectName(QStringLiteral("mutedText"));
    optionsLayout->addWidget(userContext);
    auto *save = makeAction(QStringLiteral("СОХРАНИТЬ ЛОКАЛЬНЫЕ НАСТРОЙКИ"), options, true);
    connect(save, &QPushButton::clicked, this, [contrast, motion, scale, wallpaper, this] {
        QSettings output(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
        output.setValue(QStringLiteral("appearance/high-contrast"), contrast->isChecked());
        output.setValue(QStringLiteral("appearance/reduced-motion"), motion->isChecked());
        output.setValue(QStringLiteral("appearance/scale"), scale->currentText());
        output.setValue(QStringLiteral("appearance/wallpaper"), wallpaper->currentData().toString());
        output.sync();
        if (output.status() != QSettings::NoError) {
            QMessageBox::warning(this, QStringLiteral("DAK Settings"), QStringLiteral("Не удалось сохранить профиль оболочки."));
            return;
        }
        QFont font = QApplication::font();
        bool ok = false;
        const int percent = scale->currentText().remove(QLatin1Char('%')).toInt(&ok);
        if (ok) font.setPointSize(qBound(8, (10 * percent + 50) / 100, 24));
        setFont(font);
        applyProfile(activeProfileId_, false);
        postNotification(QStringLiteral("Настройки оболочки сохранены локально."));
        status_->setText(QStringLiteral("SETTINGS SAVED · LOCAL PROFILE"));
    });
    optionsLayout->addWidget(save);
    split->addWidget(options, 2);
    layout->addLayout(split, 1);
    return page;
}

void BlacklineShellWindow::setWorkspace(const QString &workspaceId)
{
    static const QList<QPair<QString, QString>> workspaces = {
        {QStringLiteral("DAK"), QStringLiteral("mora-home")},
        {QStringLiteral("DEV"), QStringLiteral("dev-console")},
        {QStringLiteral("AUDIO"), QStringLiteral("studio")},
        {QStringLiteral("GAMES"), QStringLiteral("illidia-gaming")}
    };

    QString profileId;
    for (const auto &workspace : workspaces) {
        if (workspace.first == workspaceId) {
            profileId = workspace.second;
            break;
        }
    }
    if (profileId.isEmpty()) return;
    if (activeWorkspace_ == workspaceId && activeProfileId_ == profileId) return;

    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    settings.setValue(QStringLiteral("workspace/active"), workspaceId);
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        QMessageBox::warning(this, QStringLiteral("Mora Workspace"),
            QStringLiteral("Не удалось сохранить выбранное рабочее пространство."));
        return;
    }

    activeWorkspace_ = workspaceId;
    applyProfile(profileId);
    if (workspaceStatus_ != nullptr) {
        workspaceStatus_->setText(QStringLiteral("ACTIVE WORKSPACE\n%1").arg(activeWorkspace_));
    }
    postNotification(QStringLiteral("Активировано рабочее пространство %1.").arg(workspaceId));
}

void BlacklineShellWindow::showQuickPanel()
{
    if (quickPanelButton_ == nullptr) return;

    auto *panel = new QDialog(this, Qt::Popup);
    panel->setObjectName(QStringLiteral("moraQuickPanel"));
    panel->setAttribute(Qt::WA_DeleteOnClose);
    panel->setWindowFlag(Qt::FramelessWindowHint, true);
    panel->setFixedWidth(472);
    panel->setStyleSheet(QStringLiteral(
        "QDialog#moraQuickPanel { background:#080808; color:#FFFFFF; border:1px solid #FFD400; }"
        "QLabel { color:#FFFFFF; }"
        "QLabel#pageHeading { color:#FFFFFF; font-size:22px; font-weight:800; }"
        "QLabel#eyebrow { color:#FFD400; font-size:10px; font-weight:700; }"
        "QFrame#blacklinePanel { background:#151515; border:1px solid #3A3A3A; border-radius:13px; }"
        "QLabel#panelHeading { color:#FFD400; font-weight:700; }"
        "QLabel#statValue { color:#FFFFFF; }"
        "QComboBox { background:#151515; color:#FFFFFF; border:1px solid #505050; border-radius:8px; min-height:34px; padding:3px 8px; }"
        "QComboBox QAbstractItemView { background:#151515; color:#FFFFFF; selection-background-color:#3A3100; }"
        "QPushButton#secondaryAction { background:#1A1A1A; color:#FFFFFF; border:1px solid #414141; border-radius:9px; padding:7px 10px; }"
        "QPushButton#secondaryAction:hover { border-color:#FFD400; }"
        "QPushButton#primaryAction { background:#FFD400; color:#080808; border:0; border-radius:9px; font-weight:800; padding:7px 10px; }"));

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout;
    auto *title = makeHeading(QStringLiteral("MORA QUICK PANEL"), panel);
    auto *close = makeAction(QStringLiteral("CLOSE"), panel);
    close->setMinimumWidth(72);
    close->setMaximumWidth(82);
    close->setMinimumHeight(38);
    header->addWidget(title, 1);
    header->addWidget(close);
    connect(close, &QPushButton::clicked, panel, [panel] { panel->close(); });
    layout->addLayout(header);
    layout->addWidget(makeEyebrow(QStringLiteral("LIVE LOCAL SNAPSHOT · HOST MODE"), panel));

    int launchReady = 0;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (application.launchable || !application.nativeAction.isEmpty()) ++launchReady;
    }
    const int totalApplications = static_cast<int>(catalog_.applications().size());
    QSettings localSettings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    const int localEvents = static_cast<int>(localSettings.value(QStringLiteral("notifications/history")).toStringList().size());

    auto *factsHost = new QWidget(panel);
    auto *facts = new QGridLayout(factsHost);
    facts->setContentsMargins(0, 0, 0, 0);
    facts->setSpacing(8);
    const auto addFact = [facts, factsHost](int row, int column, const QString &label, const QString &value) {
        auto *card = makePanel(label, factsHost);
        auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
        if (cardLayout != nullptr) cardLayout->addWidget(makeValue(value, card));
        facts->addWidget(card, row, column);
    };
    addFact(0, 0, QStringLiteral("HOST PLATFORM"),
        QSysInfo::prettyProductName() + QStringLiteral("\n") + QSysInfo::currentCpuArchitecture());
    addFact(0, 1, QStringLiteral("ROOT STORAGE"), storageStatusText());
    addFact(1, 0, QStringLiteral("APPLICATION ROUTES"),
        QStringLiteral("%1 / %2 have a native launch route").arg(launchReady).arg(totalApplications));
    addFact(1, 1, QStringLiteral("LOCAL SESSION"),
        QStringLiteral("Continuum: %1\nJournal: %2 events")
            .arg(continuumStore_ != nullptr
                ? QStringLiteral("host store available")
                : QStringLiteral("not attached"))
            .arg(localEvents));
    layout->addWidget(factsHost);

    auto *session = makePanel(QStringLiteral("SESSION"), panel);
    auto *sessionLayout = qobject_cast<QVBoxLayout *>(session->layout());
    auto *form = new QFormLayout;
    auto *workspace = new QComboBox(session);
    workspace->setObjectName(QStringLiteral("quickWorkspaceSelector"));
    workspace->addItem(QStringLiteral("DAK · HOME"), QStringLiteral("DAK"));
    workspace->addItem(QStringLiteral("DEV · WORKBENCH"), QStringLiteral("DEV"));
    workspace->addItem(QStringLiteral("AUDIO · STUDIO"), QStringLiteral("AUDIO"));
    workspace->addItem(QStringLiteral("GAMES · ILLIDIA"), QStringLiteral("GAMES"));
    int workspaceIndex = workspace->findData(activeWorkspace_);
    if (workspaceIndex < 0 && !activeWorkspace_.isEmpty()) {
        workspace->addItem(activeWorkspace_ + QStringLiteral(" · SAVED"), activeWorkspace_);
        workspaceIndex = workspace->count() - 1;
    }
    if (workspaceIndex >= 0) workspace->setCurrentIndex(workspaceIndex);

    auto *profile = new QComboBox(session);
    profile->setObjectName(QStringLiteral("quickProfileSelector"));
    if (profileSelector_ != nullptr) {
        for (int index = 0; index < profileSelector_->count(); ++index) {
            profile->addItem(profileSelector_->itemText(index), profileSelector_->itemData(index));
        }
        profile->setCurrentIndex(profileSelector_->currentIndex());
    }
    form->addRow(QStringLiteral("Рабочее пространство"), workspace);
    form->addRow(QStringLiteral("Визуальный профиль"), profile);
    if (sessionLayout != nullptr) sessionLayout->addLayout(form);
    layout->addWidget(session);

    connect(workspace, &QComboBox::currentIndexChanged, panel, [this, panel, workspace](int index) {
        if (index < 0) return;
        const QString selected = workspace->itemData(index).toString();
        setWorkspace(selected);
        panel->close();
    });
    connect(profile, &QComboBox::currentIndexChanged, panel, [this, panel, profile](int index) {
        if (index < 0 || profileSelector_ == nullptr) return;
        const int sourceIndex = profileSelector_->findData(profile->itemData(index));
        if (sourceIndex >= 0 && sourceIndex != profileSelector_->currentIndex()) {
            profileSelector_->setCurrentIndex(sourceIndex);
        }
        panel->close();
    });

    auto *navigation = makePanel(QStringLiteral("GO TO"), panel);
    auto *navigationGrid = new QGridLayout;
    navigationGrid->setContentsMargins(0, 0, 0, 0);
    navigationGrid->setSpacing(8);
    const QList<QPair<QString, int>> destinations = {
        {QStringLiteral("SYSTEM"), 4},
        {QStringLiteral("SETTINGS"), 5},
        {QStringLiteral("WORKSPACES"), 7},
        {QStringLiteral("EVENTS"), 8},
        {QStringLiteral("CONTROL CENTER"), 9}
    };
    int destinationIndex = 0;
    for (const auto &destination : destinations) {
        auto *button = makeAction(destination.first, navigation, destinationIndex == 4);
        button->setMinimumHeight(40);
        connect(button, &QPushButton::clicked, panel, [this, panel, page = destination.second] {
            panel->close();
            navigateTo(page);
        });
        navigationGrid->addWidget(button, destinationIndex / 2, destinationIndex % 2);
        ++destinationIndex;
    }
    auto *navigationLayout = qobject_cast<QVBoxLayout *>(navigation->layout());
    if (navigationLayout != nullptr) navigationLayout->addLayout(navigationGrid);
    layout->addWidget(navigation);
    layout->addWidget(makeEyebrow(QStringLiteral("LOCAL HOST ADAPTER · NO KERNEL-LEVEL OR HARDWARE WRITES"), panel));

    panel->adjustSize();
    QPoint anchor = quickPanelButton_->mapToGlobal(
        QPoint(quickPanelButton_->width(), quickPanelButton_->height() + 8));
    QScreen *screen = QGuiApplication::screenAt(anchor);
    if (screen == nullptr) screen = QGuiApplication::primaryScreen();
    QPoint position(anchor.x() - panel->width(), anchor.y());
    if (screen != nullptr) {
        const QRect bounds = screen->availableGeometry().adjusted(8, 8, -8, -8);
        const int maximumX = qMax(bounds.left(), bounds.right() - panel->width() + 1);
        position.setX(qBound(bounds.left(), position.x(), maximumX));
        if (position.y() + panel->height() > bounds.bottom()) {
            position.setY(qMax(bounds.top(), anchor.y() - panel->height() - 12));
        }
        const int maximumY = qMax(bounds.top(), bounds.bottom() - panel->height() + 1);
        position.setY(qBound(bounds.top(), position.y(), maximumY));
    }
    panel->move(position);
    panel->show();
}

QWidget *BlacklineShellWindow::buildStorePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("07 // SOFTWARE CATALOG"), page));
    layout->addWidget(makeHeading(QStringLiteral("DAK STORE / NATIVE CATALOG"), page));
    auto *feature = makePanel(QStringLiteral("APPLICATION DELIVERY POLICY"), page);
    auto *featureLayout = qobject_cast<QVBoxLayout *>(feature->layout());
    featureLayout->addWidget(new QLabel(QStringLiteral("Каталог показывает только реальные статусы локальных приложений. Установка пакетов не имитируется: для неё требуется подключённый подписанный package service."), feature));
    layout->addWidget(feature);

    auto *scrollContent = new QWidget(page);
    auto *grid = new QGridLayout(scrollContent);
    grid->setSpacing(12);
    int row = 0;
    for (const ApplicationInfo &app : catalog_.applications()) {
        auto *card = makePanel(app.name, scrollContent);
        auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
        auto *state = new QLabel(appDisplayState(app), card);
        state->setObjectName(QStringLiteral("eyebrow"));
        auto *description = new QLabel(app.description, card);
        description->setWordWrap(true);
        description->setMinimumHeight(48);
        auto *open = makeAction(app.launchable || !app.nativeAction.isEmpty()
            ? QStringLiteral("ЗАПУСТИТЬ") : QStringLiteral("НЕТ НАТИВНОЙ СБОРКИ"), card,
            app.launchable || !app.nativeAction.isEmpty());
        open->setEnabled(app.launchable || !app.nativeAction.isEmpty());
        cardLayout->addWidget(state);
        cardLayout->addWidget(description, 1);
        cardLayout->addWidget(open);
        connect(open, &QPushButton::clicked, this, [this, id = app.id] { openApplication(id); });
        grid->addWidget(card, row / 3, row % 3);
        ++row;
    }
    layout->addWidget(wrapInScroll(scrollContent, page), 1);
    return page;
}

QWidget *BlacklineShellWindow::buildWorkspacesPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("08 // LOCAL WORKSPACE PRESETS"), page));
    layout->addWidget(makeHeading(QStringLiteral("РАБОЧИЕ СТОЛЫ / WORKSPACES"), page));
    auto *notice = new QLabel(QStringLiteral("Это локальные профили расположения и оформления оболочки. Они не заявляют о наличии kernel-level виртуальных рабочих столов или отдельного compositor."), page);
    notice->setObjectName(QStringLiteral("mutedText"));
    notice->setWordWrap(true);
    layout->addWidget(notice);
    auto *gridHost = new QWidget(page);
    auto *grid = new QGridLayout(gridHost);
    grid->setSpacing(14);
    const QList<QPair<QString, QString>> spaces = {
        {QStringLiteral("DAK"), QStringLiteral("mora-home")},
        {QStringLiteral("DEV"), QStringLiteral("dev-console")},
        {QStringLiteral("AUDIO"), QStringLiteral("studio")},
        {QStringLiteral("GAMES"), QStringLiteral("illidia-gaming")}
    };
    int index = 0;
    for (const auto &space : spaces) {
        auto *card = makePanel(space.first, gridHost);
        auto *box = qobject_cast<QVBoxLayout *>(card->layout());
        auto *details = new QLabel(QStringLiteral("LOCAL PROFILE\nDesign: %1").arg(space.second), card);
        details->setObjectName(QStringLiteral("mutedText"));
        box->addWidget(details, 1);
        auto *activate = makeAction(QStringLiteral("АКТИВИРОВАТЬ"), card, true);
        box->addWidget(activate);
        connect(activate, &QPushButton::clicked, this, [this, id = space.first] {
            setWorkspace(id);
        });
        grid->addWidget(card, index / 2, index % 2);
        ++index;
    }
    layout->addWidget(gridHost, 1);
    return page;
}

QWidget *BlacklineShellWindow::buildNotificationsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("09 // LOCAL EVENT JOURNAL"), page));
    layout->addWidget(makeHeading(QStringLiteral("УВЕДОМЛЕНИЯ / HISTORY"), page));
    auto *panel = makePanel(QStringLiteral("DAK SHELL EVENTS"), page);
    auto *panelLayout = qobject_cast<QVBoxLayout *>(panel->layout());
    notificationList_ = new QListWidget(panel);
    notificationList_->setObjectName(QStringLiteral("notificationList"));
    auto *clear = makeAction(QStringLiteral("ОЧИСТИТЬ ИСТОРИЮ"), panel);
    connect(clear, &QPushButton::clicked, this, [this] {
        QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
        settings.remove(QStringLiteral("notifications/history"));
        refreshNotifications();
        status_->setText(QStringLiteral("NOTIFICATION HISTORY CLEARED"));
    });
    panelLayout->addWidget(notificationList_, 1);
    panelLayout->addWidget(clear, 0, Qt::AlignRight);
    layout->addWidget(panel, 1);
    return page;
}

QWidget *BlacklineShellWindow::buildControlPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("10 // LOCAL CONTROL SURFACE"), page));
    layout->addWidget(makeHeading(QStringLiteral("ЦЕНТР УПРАВЛЕНИЯ / QUICK CONTROL"), page));
    auto *gridHost = new QWidget(page);
    auto *grid = new QGridLayout(gridHost);
    grid->setSpacing(14);

    auto *fullscreen = makePanel(QStringLiteral("DISPLAY MODE"), gridHost);
    auto *fullscreenLayout = qobject_cast<QVBoxLayout *>(fullscreen->layout());
    fullscreenLayout->addWidget(new QLabel(QStringLiteral("Переключение режима окна Duck Native Desktop."), fullscreen));
    auto *fullscreenButton = makeAction(QStringLiteral("FULLSCREEN / WINDOWED"), fullscreen, true);
    connect(fullscreenButton, &QPushButton::clicked, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    fullscreenLayout->addWidget(fullscreenButton);
    grid->addWidget(fullscreen, 0, 0);

    auto *theme = makePanel(QStringLiteral("DESIGN PROFILE"), gridHost);
    auto *themeLayout = qobject_cast<QVBoxLayout *>(theme->layout());
    themeLayout->addWidget(new QLabel(QStringLiteral("Десять проверенных профилей с отдельной схемой компоновки и акцентной палитрой."), theme));
    auto *nextTheme = makeAction(QStringLiteral("NEXT BLACKLINE PROFILE"), theme, true);
    connect(nextTheme, &QPushButton::clicked, this, [this] {
        if (profileSelector_ == nullptr || profileSelector_->count() == 0) return;
        const int next = (profileSelector_->currentIndex() + 1) % profileSelector_->count();
        profileSelector_->setCurrentIndex(next);
    });
    themeLayout->addWidget(nextTheme);
    grid->addWidget(theme, 0, 1);

    auto *providers = makePanel(QStringLiteral("DEVICE PROVIDERS"), gridHost);
    auto *providersLayout = qobject_cast<QVBoxLayout *>(providers->layout());
    for (const QString &provider : {QStringLiteral("Wi-Fi / Bluetooth: provider not connected"),
        QStringLiteral("Brightness: provider not connected"), QStringLiteral("Power profile: host policy only"),
        QStringLiteral("Audio route: available through native panel"), QStringLiteral("GPU counters: available through native panel on supported hosts")}) {
        auto *label = new QLabel(provider, providers);
        label->setWordWrap(true);
        providersLayout->addWidget(label);
    }
    grid->addWidget(providers, 0, 2);

    auto *native = makePanel(QStringLiteral("NATIVE HARDWARE"), gridHost);
    auto *nativeLayout = qobject_cast<QVBoxLayout *>(native->layout());
    auto *hardware = makeAction(QStringLiteral("OPEN HARDWARE MONITOR"), native);
    auto *audio = makeAction(QStringLiteral("OPEN AUDIO ROUTING"), native);
    connect(hardware, &QPushButton::clicked, this, [this] {
        NativeApps::open(QStringLiteral("hardware-monitor"), QStringLiteral("hardware-monitor"), QStringLiteral("GPU / NPU Monitor"), catalog_.rootPath(), this);
    });
    connect(audio, &QPushButton::clicked, this, [this] {
        NativeApps::open(QStringLiteral("audio-routing"), QStringLiteral("audio-routing"), QStringLiteral("Audio Routing"), catalog_.rootPath(), this);
    });
    nativeLayout->addWidget(hardware);
    nativeLayout->addWidget(audio);
    nativeLayout->addWidget(new QLabel(QStringLiteral("Radio, brightness, sleep and driver state remain read-only until a trusted provider is connected."), native));
    grid->addWidget(native, 1, 0, 1, 3);

    layout->addWidget(gridHost, 1);
    return page;
}
