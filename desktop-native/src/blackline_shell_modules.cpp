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
#include <QDir>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QKeySequence>
#include <QStringList>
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
        connect(activate, &QPushButton::clicked, this, [this, id = space.first, profile = space.second] {
            activateWorkspace(id, profile);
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

void BlacklineShellWindow::activateWorkspace(const QString &workspaceId, const QString &profileId)
{
    if (workspaceId.trimmed().isEmpty() || profileId.trimmed().isEmpty()) return;

    activeWorkspace_ = workspaceId;
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
    settings.setValue(QStringLiteral("workspace/active"), activeWorkspace_);
    settings.sync();

    applyProfile(profileId);
    if (workspaceStatus_ != nullptr) {
        workspaceStatus_->setText(QStringLiteral("ACTIVE WORKSPACE\n%1").arg(activeWorkspace_));
    }
    postNotification(QStringLiteral("Активировано рабочее пространство %1.").arg(activeWorkspace_));
}

void BlacklineShellWindow::openCommandPalette()
{
    struct CommandEntry {
        QString title;
        QString detail;
        QString type;
        QString target;
        QString auxiliary;
        QString searchText;
    };

    QList<CommandEntry> entries = {
        {QStringLiteral("Командный центр"), QStringLiteral("Обзор системы и быстрые действия"), QStringLiteral("page"), QStringLiteral("0"), {}, QStringLiteral("home overview command dashboard")},
        {QStringLiteral("Приложения"), QStringLiteral("Каталог и запуск приложений"), QStringLiteral("page"), QStringLiteral("1"), {}, QStringLiteral("apps applications launcher")},
        {QStringLiteral("Файлы"), QStringLiteral("Локальные файлы и архив"), QStringLiteral("page"), QStringLiteral("2"), {}, QStringLiteral("files file manager archive")},
        {QStringLiteral("Терминал"), QStringLiteral("Командная строка оболочки"), QStringLiteral("page"), QStringLiteral("3"), {}, QStringLiteral("terminal shell console")},
        {QStringLiteral("Система"), QStringLiteral("Состояние и доступные аппаратные панели"), QStringLiteral("page"), QStringLiteral("4"), {}, QStringLiteral("system hardware telemetry device")},
        {QStringLiteral("Настройки"), QStringLiteral("Внешний вид и параметры сеанса"), QStringLiteral("page"), QStringLiteral("5"), {}, QStringLiteral("settings appearance preferences")},
        {QStringLiteral("Магазин"), QStringLiteral("Каталог программных компонентов"), QStringLiteral("page"), QStringLiteral("6"), {}, QStringLiteral("store catalog packages")},
        {QStringLiteral("Рабочие пространства"), QStringLiteral("Локальные профили DAK, DEV, AUDIO и GAMES"), QStringLiteral("page"), QStringLiteral("7"), {}, QStringLiteral("workspace workspaces profiles")},
        {QStringLiteral("Уведомления"), QStringLiteral("История локальных событий оболочки"), QStringLiteral("page"), QStringLiteral("8"), {}, QStringLiteral("notifications events history")},
        {QStringLiteral("Центр управления"), QStringLiteral("Быстрые параметры оболочки и устройств"), QStringLiteral("page"), QStringLiteral("9"), {}, QStringLiteral("control center quick settings")},
        {QStringLiteral("Полноэкранный режим"), QStringLiteral("Переключить окно / полный экран"), QStringLiteral("fullscreen"), {}, {}, QStringLiteral("fullscreen window display")}
    };

    const QList<QPair<QString, QString>> workspaces = {
        {QStringLiteral("DAK"), QStringLiteral("mora-home")},
        {QStringLiteral("DEV"), QStringLiteral("dev-console")},
        {QStringLiteral("AUDIO"), QStringLiteral("studio")},
        {QStringLiteral("GAMES"), QStringLiteral("illidia-gaming")}
    };
    for (const auto &space : workspaces) {
        entries.push_back({
            QStringLiteral("Рабочее пространство: %1").arg(space.first),
            QStringLiteral("Локальный профиль · %1").arg(space.second),
            QStringLiteral("workspace"),
            space.first,
            space.second,
            QStringLiteral("workspace %1 %2").arg(space.first, space.second)
        });
    }

    if (profileSelector_ != nullptr) {
        for (int index = 0; index < profileSelector_->count(); ++index) {
            const QString profileId = profileSelector_->itemData(index).toString();
            if (profileId.isEmpty()) continue;
            const QString name = profileSelector_->itemText(index);
            entries.push_back({
                QStringLiteral("Визуальный профиль: %1").arg(name),
                QStringLiteral("Применить оформление оболочки"),
                QStringLiteral("profile"),
                profileId,
                {},
                QStringLiteral("theme profile appearance %1 %2").arg(name, profileId)
            });
        }
    }

    for (const ApplicationInfo &app : catalog_.applications()) {
        if (app.nativeAction.isEmpty() && !app.launchable) continue;
        entries.push_back({
            app.name,
            QStringLiteral("%1 · %2").arg(app.category, appDisplayState(app)),
            QStringLiteral("app"),
            app.id,
            {},
            QStringLiteral("%1 %2 %3 %4").arg(app.name).arg(app.id).arg(app.category).arg(app.description)
        });
    }

    QDialog dialog(this);
    dialog.setObjectName(QStringLiteral("moraCommandPalette"));
    dialog.setWindowTitle(QStringLiteral("Mora Command Deck"));
    dialog.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    dialog.setModal(true);
    dialog.resize(740, 570);
    dialog.setStyleSheet(QStringLiteral(
        "QDialog#moraCommandPalette { background:#0B0C0D; color:#F4F3EE; border:1px solid #D7B52B; border-radius:16px; }"
        "QLabel#commandPaletteTitle { color:#F2C94C; font-size:13px; font-weight:900; letter-spacing:2px; }"
        "QLabel#commandPaletteHint { color:#A7A8A5; font-size:11px; }"
        "QLineEdit#commandPaletteSearch { background:#151719; color:#F4F3EE; border:1px solid #3A3D3F; border-radius:10px; padding:14px 16px; font-size:17px; selection-background-color:#D7B52B; selection-color:#111111; }"
        "QLineEdit#commandPaletteSearch:focus { border:1px solid #D7B52B; }"
        "QListWidget#commandPaletteResults { background:#101213; color:#F4F3EE; border:1px solid #292D2F; border-radius:10px; padding:6px; outline:0; }"
        "QListWidget#commandPaletteResults::item { padding:12px 14px; border-bottom:1px solid #242729; }"
        "QListWidget#commandPaletteResults::item:selected { background:#29230F; color:#FFE28A; border-left:3px solid #F2C94C; }"
        "QLabel#commandPaletteEmpty { color:#A7A8A5; padding:18px; }"
        "QLabel#commandPaletteFooter { color:#8B8D8D; font-size:10px; }"
    ));

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("MORA  /  COMMAND DECK"), &dialog);
    title->setObjectName(QStringLiteral("commandPaletteTitle"));
    auto *hint = new QLabel(QStringLiteral("Найди раздел, приложение, рабочее пространство или визуальный профиль."), &dialog);
    hint->setObjectName(QStringLiteral("commandPaletteHint"));
    auto *search = new QLineEdit(&dialog);
    search->setObjectName(QStringLiteral("commandPaletteSearch"));
    search->setPlaceholderText(QStringLiteral("Поиск действий и приложений…"));
    auto *results = new QListWidget(&dialog);
    results->setObjectName(QStringLiteral("commandPaletteResults"));
    results->setSelectionMode(QAbstractItemView::SingleSelection);
    results->setUniformItemSizes(true);
    auto *emptyState = new QLabel(QStringLiteral("Совпадений нет. Попробуй другое название."), &dialog);
    emptyState->setObjectName(QStringLiteral("commandPaletteEmpty"));
    emptyState->setAlignment(Qt::AlignCenter);
    emptyState->hide();
    auto *footer = new QLabel(&dialog);
    footer->setObjectName(QStringLiteral("commandPaletteFooter"));

    for (const CommandEntry &entry : entries) {
        auto *item = new QListWidgetItem(
            QStringLiteral("%1    ·    %2").arg(entry.title, entry.detail), results);
        item->setData(Qt::UserRole, entry.type);
        item->setData(Qt::UserRole + 1, entry.target);
        item->setData(Qt::UserRole + 2, entry.auxiliary);
        item->setData(Qt::UserRole + 3, entry.searchText.toCaseFolded());
        item->setToolTip(entry.detail);
    }

    const auto refreshMatches = [search, results, footer, emptyState] {
        const QString query = search->text().trimmed().toCaseFolded();
        int matches = 0;
        int firstVisible = -1;
        for (int index = 0; index < results->count(); ++index) {
            QListWidgetItem *item = results->item(index);
            const bool visible = query.isEmpty()
                || item->data(Qt::UserRole + 3).toString().contains(query);
            item->setHidden(!visible);
            if (visible) {
                if (firstVisible < 0) firstVisible = index;
                ++matches;
            }
        }
        if (firstVisible >= 0) results->setCurrentRow(firstVisible);
        else results->setCurrentRow(-1);
        emptyState->setVisible(matches == 0);
        footer->setText(matches == 0
            ? QStringLiteral("0 РЕЗУЛЬТАТОВ  ·  Esc — закрыть")
            : QStringLiteral("%1 РЕЗУЛЬТАТОВ  ·  Enter — открыть  ·  Esc — закрыть").arg(matches));
    };

    QString selectedType;
    QString selectedTarget;
    QString selectedAuxiliary;
    const auto activateItem = [&dialog, &selectedType, &selectedTarget, &selectedAuxiliary](QListWidgetItem *item) {
        if (item == nullptr || item->isHidden()) return;
        selectedType = item->data(Qt::UserRole).toString();
        selectedTarget = item->data(Qt::UserRole + 1).toString();
        selectedAuxiliary = item->data(Qt::UserRole + 2).toString();
        dialog.accept();
    };

    connect(search, &QLineEdit::textChanged, &dialog, [refreshMatches] { refreshMatches(); });
    connect(results, &QListWidget::itemActivated, &dialog, activateItem);
    connect(search, &QLineEdit::returnPressed, &dialog, [&] {
        QListWidgetItem *item = results->currentItem();
        if (item == nullptr || item->isHidden()) {
            for (int index = 0; index < results->count(); ++index) {
                if (!results->item(index)->isHidden()) {
                    item = results->item(index);
                    break;
                }
            }
        }
        activateItem(item);
    });

    const auto moveSelection = [results](int direction) {
        int candidate = results->currentRow() + direction;
        while (candidate >= 0 && candidate < results->count() && results->item(candidate)->isHidden()) {
            candidate += direction;
        }
        if (candidate >= 0 && candidate < results->count()) results->setCurrentRow(candidate);
    };
    auto *nextResult = new QShortcut(QKeySequence(Qt::Key_Down), &dialog);
    nextResult->setContext(Qt::WidgetWithChildrenShortcut);
    connect(nextResult, &QShortcut::activated, &dialog, [moveSelection] { moveSelection(1); });
    auto *previousResult = new QShortcut(QKeySequence(Qt::Key_Up), &dialog);
    previousResult->setContext(Qt::WidgetWithChildrenShortcut);
    connect(previousResult, &QShortcut::activated, &dialog, [moveSelection] { moveSelection(-1); });

    layout->addWidget(title);
    layout->addWidget(hint);
    layout->addWidget(search);
    layout->addWidget(results, 1);
    layout->addWidget(emptyState);
    layout->addWidget(footer);
    refreshMatches();

    dialog.move(mapToGlobal(rect().center()) - QPoint(dialog.width() / 2, dialog.height() / 2));
    search->setFocus(Qt::ShortcutFocusReason);
    if (dialog.exec() != QDialog::Accepted) return;

    if (selectedType == QStringLiteral("page")) {
        bool indexOk = false;
        const int index = selectedTarget.toInt(&indexOk);
        if (indexOk) navigateTo(index);
    } else if (selectedType == QStringLiteral("app")) {
        openApplication(selectedTarget);
    } else if (selectedType == QStringLiteral("profile")) {
        applyProfile(selectedTarget);
    } else if (selectedType == QStringLiteral("workspace")) {
        activateWorkspace(selectedTarget, selectedAuxiliary);
    } else if (selectedType == QStringLiteral("fullscreen")) {
        isFullScreen() ? showMaximized() : showFullScreen();
    }
}
