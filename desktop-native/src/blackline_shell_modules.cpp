#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "blackline_desktop_profiles.h"

#include <QAbstractButton>
#include <QApplication>
#include <QFont>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QScrollArea>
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
    layout->setSpacing(10);
    layout->addWidget(makeEyebrow(QStringLiteral("08 // MORA SPACES"), page));
    layout->addWidget(makeHeading(QStringLiteral("РАБОЧИЕ ПРОСТРАНСТВА / SPACES"), page));
    auto *notice = new QLabel(
        QStringLiteral("Локальные контексты Mora: название, описание и профиль оформления. "
                       "Это не виртуальные рабочие столы композитора; переключение не запускает процессы."), page);
    notice->setObjectName(QStringLiteral("mutedText"));
    notice->setWordWrap(true);
    layout->addWidget(notice);

    auto *toolbar = new QHBoxLayout;
    workspaceSummary_ = new QLabel(page);
    workspaceSummary_->setObjectName(QStringLiteral("softText"));
    toolbar->addWidget(workspaceSummary_);
    toolbar->addStretch(1);
    auto *create = makeAction(QStringLiteral("+ СОЗДАТЬ ПРОСТРАНСТВО"), page, true);
    create->setEnabled(workspaceStoreWarning_.isEmpty());
    connect(create, &QPushButton::clicked, this, [this] { createWorkspace(); });
    toolbar->addWidget(create);
    layout->addLayout(toolbar);

    workspaceStoreNotice_ = new QLabel(page);
    workspaceStoreNotice_->setObjectName(QStringLiteral("mutedText"));
    workspaceStoreNotice_->setWordWrap(true);
    workspaceStoreNotice_->setVisible(!workspaceStoreWarning_.isEmpty());
    if (!workspaceStoreWarning_.isEmpty())
        workspaceStoreNotice_->setText(QStringLiteral("ХРАНИЛИЩЕ ТОЛЬКО ДЛЯ ЧТЕНИЯ · %1").arg(workspaceStoreWarning_));
    layout->addWidget(workspaceStoreNotice_);

    auto *scroll = new QScrollArea(page);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *host = new QWidget(scroll);
    workspaceGrid_ = new QGridLayout(host);
    workspaceGrid_->setContentsMargins(2, 2, 8, 8);
    workspaceGrid_->setSpacing(14);
    scroll->setWidget(host);
    layout->addWidget(scroll, 1);
    refreshWorkspacesPage();
    return page;
}

void BlacklineShellWindow::refreshWorkspacesPage()
{
    if (workspaceGrid_ == nullptr) return;
    while (QLayoutItem *item = workspaceGrid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) { widget->hide(); widget->deleteLater(); }
        delete item;
    }
    int customCount = 0;
    int index = 0;
    const QString activeId = workspaceStore_.activeWorkspace().id;
    QWidget *host = workspaceGrid_->parentWidget();
    for (const MoraWorkspaceProfile &space : workspaceStore_.workspaces()) {
        if (!space.builtIn) ++customCount;
        auto *card = makePanel(space.name.toUpper(), host);
        auto *box = qobject_cast<QVBoxLayout *>(card->layout());
        auto *kind = new QLabel(space.builtIn ? QStringLiteral("BUILT-IN SPACE") : QStringLiteral("CUSTOM SPACE"), card);
        kind->setObjectName(QStringLiteral("eyebrow"));
        box->addWidget(kind);
        auto *details = new QLabel(QStringLiteral("%1\nAPPEARANCE · %2")
            .arg(space.description, space.appearanceProfileId.toUpper()), card);
        details->setObjectName(QStringLiteral("mutedText"));
        details->setWordWrap(true);
        box->addWidget(details, 1);
        const bool active = space.id == activeId;
        auto *state = new QLabel(active ? QStringLiteral("● ACTIVE NOW") : QStringLiteral("○ AVAILABLE"), card);
        state->setObjectName(active ? QStringLiteral("statusText") : QStringLiteral("mutedText"));
        box->addWidget(state);
        auto *actions = new QHBoxLayout;
        auto *activate = makeAction(active ? QStringLiteral("АКТИВНО") : QStringLiteral("АКТИВИРОВАТЬ"), card, true);
        activate->setEnabled(!active && workspaceStoreWarning_.isEmpty());
        connect(activate, &QPushButton::clicked, this, [this, id = space.id] { activateWorkspace(id); });
        actions->addWidget(activate);
        if (!space.builtIn) {
            auto *edit = makeAction(QStringLiteral("ИЗМЕНИТЬ"), card);
            edit->setEnabled(workspaceStoreWarning_.isEmpty());
            connect(edit, &QPushButton::clicked, this, [this, id = space.id] { editWorkspace(id); });
            actions->addWidget(edit);
            auto *remove = makeAction(QStringLiteral("УДАЛИТЬ"), card);
            remove->setEnabled(workspaceStoreWarning_.isEmpty());
            connect(remove, &QPushButton::clicked, this, [this, id = space.id] { removeWorkspace(id); });
            actions->addWidget(remove);
        }
        box->addLayout(actions);
        workspaceGrid_->addWidget(card, index / 2, index % 2);
        ++index;
    }
    if (workspaceSummary_ != nullptr) {
        workspaceSummary_->setText(QStringLiteral("%1 ПРОСТРАНСТВ · %2 ПОЛЬЗОВАТЕЛЬСКИХ · Ctrl+Alt+← / →")
            .arg(workspaceStore_.workspaces().size()).arg(customCount));
    }
}

void BlacklineShellWindow::activateWorkspace(const QString &workspaceId)
{
    QString error;
    if (!workspaceStore_.activate(workspaceId, &error)) {
        QMessageBox::warning(this, QStringLiteral("MORA SPACES"), error);
        return;
    }
    const MoraWorkspaceProfile active = workspaceStore_.activeWorkspace();
    activeWorkspace_ = active.name;
    applyProfile(active.appearanceProfileId);
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    settings.setValue(QStringLiteral("workspace/active"), active.id);
    settings.sync();
    if (workspaceStatus_ != nullptr)
        workspaceStatus_->setText(QStringLiteral("ACTIVE WORKSPACE\n%1").arg(activeWorkspace_));
    if (status_ != nullptr) status_->setText(QStringLiteral("LOCAL SPACE · %1").arg(activeWorkspace_));
    refreshWorkspacesPage();
    postNotification(QStringLiteral("Активировано пространство Mora: %1").arg(activeWorkspace_));
}

void BlacklineShellWindow::createWorkspace()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("CREATE MORA SPACE"));
    dialog.setMinimumWidth(460);
    auto *name = new QLineEdit(&dialog);
    name->setMaxLength(MoraWorkspaceStore::MaxNameLength);
    name->setPlaceholderText(QStringLiteral("Например, RESEARCH"));
    auto *description = new QLineEdit(&dialog);
    description->setMaxLength(MoraWorkspaceStore::MaxDescriptionLength);
    description->setPlaceholderText(QStringLiteral("Кратко опишите назначение"));
    auto *appearance = new QComboBox(&dialog);
    for (int i = 0; profileSelector_ != nullptr && i < profileSelector_->count(); ++i)
        appearance->addItem(profileSelector_->itemText(i), profileSelector_->itemData(i));
    const int selected = appearance->findData(activeProfileId_);
    if (selected >= 0) appearance->setCurrentIndex(selected);
    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("Название"), name);
    form->addRow(QStringLiteral("Описание"), description);
    form->addRow(QStringLiteral("Оформление"), appearance);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("СОЗДАТЬ"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("ОТМЕНА"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    auto *body = new QVBoxLayout(&dialog);
    body->addLayout(form);
    body->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) return;
    QString id, error;
    if (!workspaceStore_.create(name->text(), description->text(), appearance->currentData().toString(), &id, &error)) {
        QMessageBox::warning(this, QStringLiteral("MORA SPACES"), error);
        return;
    }
    activateWorkspace(id);
}

void BlacklineShellWindow::editWorkspace(const QString &workspaceId)
{
    MoraWorkspaceProfile selected;
    bool found = false;
    for (const auto &space : workspaceStore_.workspaces()) {
        if (space.id == workspaceId && !space.builtIn) { selected = space; found = true; break; }
    }
    if (!found) return;
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("EDIT MORA SPACE"));
    dialog.setMinimumWidth(460);
    auto *name = new QLineEdit(selected.name, &dialog);
    name->setMaxLength(MoraWorkspaceStore::MaxNameLength);
    auto *description = new QLineEdit(selected.description, &dialog);
    description->setMaxLength(MoraWorkspaceStore::MaxDescriptionLength);
    auto *appearance = new QComboBox(&dialog);
    for (int i = 0; profileSelector_ != nullptr && i < profileSelector_->count(); ++i)
        appearance->addItem(profileSelector_->itemText(i), profileSelector_->itemData(i));
    const int selectedIndex = appearance->findData(selected.appearanceProfileId);
    if (selectedIndex >= 0) appearance->setCurrentIndex(selectedIndex);
    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("Название"), name);
    form->addRow(QStringLiteral("Описание"), description);
    form->addRow(QStringLiteral("Оформление"), appearance);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("СОХРАНИТЬ"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("ОТМЕНА"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    auto *body = new QVBoxLayout(&dialog);
    body->addLayout(form);
    body->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) return;
    QString error;
    if (!workspaceStore_.updateCustom(workspaceId, name->text(), description->text(),
                                       appearance->currentData().toString(), &error)) {
        QMessageBox::warning(this, QStringLiteral("MORA SPACES"), error);
        return;
    }
    if (workspaceStore_.activeWorkspace().id == workspaceId) activateWorkspace(workspaceId);
    else refreshWorkspacesPage();
}

void BlacklineShellWindow::removeWorkspace(const QString &workspaceId)
{
    const auto answer = QMessageBox::question(this, QStringLiteral("REMOVE MORA SPACE"),
        QStringLiteral("Удалить пользовательское пространство? Встроенные пространства защищены."),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer != QMessageBox::Yes) return;
    QString error;
    if (!workspaceStore_.remove(workspaceId, &error)) {
        QMessageBox::warning(this, QStringLiteral("MORA SPACES"), error);
        return;
    }
    const MoraWorkspaceProfile active = workspaceStore_.activeWorkspace();
    activeWorkspace_ = active.name;
    applyProfile(active.appearanceProfileId);
    if (workspaceStatus_ != nullptr)
        workspaceStatus_->setText(QStringLiteral("ACTIVE WORKSPACE\n%1").arg(activeWorkspace_));
    if (status_ != nullptr) status_->setText(QStringLiteral("LOCAL SPACE · %1").arg(activeWorkspace_));
    refreshWorkspacesPage();
    postNotification(QStringLiteral("Пространство удалено. Активно: %1").arg(activeWorkspace_));
}

void BlacklineShellWindow::cycleWorkspace(int direction)
{
    const auto spaces = workspaceStore_.workspaces();
    if (spaces.size() < 2) return;
    int current = 0;
    const QString active = workspaceStore_.activeWorkspace().id;
    for (int i = 0; i < spaces.size(); ++i) if (spaces.at(i).id == active) { current = i; break; }
    const int step = direction < 0 ? spaces.size() - 1 : 1;
    activateWorkspace(spaces.at((current + step) % spaces.size()).id);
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
