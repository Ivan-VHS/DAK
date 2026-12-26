#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "blackline_desktop_profiles.h"
#include "workspace_capsule.hpp"

#include <QAbstractButton>
#include <QApplication>
#include <QFont>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFileDialog>
#include <QFileInfo>
#include <QVariant>
#include <QDir>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QSettings>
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

    auto *capsule = makePanel(QStringLiteral("MORA WORKSPACE CAPSULE"), options);
    auto *capsuleLayout = qobject_cast<QVBoxLayout *>(capsule->layout());
    auto *capsuleDescription = new QLabel(
        QStringLiteral("Переносимый профиль сохраняет только рабочее пространство, дизайн, тему, масштаб и параметры доступности. Пользовательские файлы, учётные данные и пути хоста не включаются."),
        capsule);
    capsuleDescription->setWordWrap(true);
    capsuleDescription->setObjectName(QStringLiteral("mutedText"));
    capsuleLayout->addWidget(capsuleDescription);
    auto *capsuleActions = new QHBoxLayout;
    auto *exportCapsule = makeAction(QStringLiteral("ЭКСПОРТИРОВАТЬ ПРОФИЛЬ"), capsule, true);
    auto *importCapsule = makeAction(QStringLiteral("ИМПОРТИРОВАТЬ ПРОФИЛЬ"), capsule);
    capsuleActions->addWidget(exportCapsule);
    capsuleActions->addWidget(importCapsule);
    capsuleLayout->addLayout(capsuleActions);

    connect(exportCapsule, &QPushButton::clicked, this, [this] {
        QSettings stored(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
        mora_workspace_capsule::WorkspaceSettings capsuleSettings;
        capsuleSettings.workspace = activeWorkspace_;
        capsuleSettings.profile = activeProfileId_;
        capsuleSettings.wallpaper = stored.value(QStringLiteral("appearance/wallpaper"), QStringLiteral("profile")).toString();
        capsuleSettings.scale = stored.value(QStringLiteral("appearance/scale"), QStringLiteral("100%")).toString();
        capsuleSettings.highContrast = stored.value(QStringLiteral("appearance/high-contrast"), false).toBool();
        capsuleSettings.reducedMotion = stored.value(QStringLiteral("appearance/reduced-motion"), true).toBool();

        const QString destination = QFileDialog::getSaveFileName(
            this,
            QStringLiteral("Экспорт профиля Mora"),
            QDir::home().filePath(QStringLiteral("DAK-Mora-Workspace.mora-profile.json")),
            QStringLiteral("Mora Workspace Capsule (*.mora-profile.json);;JSON files (*.json)"));
        if (destination.isEmpty()) return;

        QString error;
        if (!mora_workspace_capsule::saveFile(destination, capsuleSettings, &error)) {
            QMessageBox::warning(this, QStringLiteral("Mora Workspace Capsule"), error);
            return;
        }
        postNotification(QStringLiteral("Профиль Mora экспортирован: %1").arg(QFileInfo(destination).fileName()));
        if (status_ != nullptr) status_->setText(QStringLiteral("WORKSPACE CAPSULE EXPORTED"));
    });

    connect(importCapsule, &QPushButton::clicked, this, [this] {
        const QString source = QFileDialog::getOpenFileName(
            this,
            QStringLiteral("Импорт профиля Mora"),
            QDir::homePath(),
            QStringLiteral("Mora Workspace Capsule (*.mora-profile.json);;JSON files (*.json)"));
        if (source.isEmpty()) return;

        mora_workspace_capsule::WorkspaceSettings capsuleSettings;
        QString error;
        if (!mora_workspace_capsule::loadFile(source, &capsuleSettings, &error)) {
            QMessageBox::warning(this, QStringLiteral("Mora Workspace Capsule"), error);
            return;
        }

        const QByteArray profileId = capsuleSettings.profile.toUtf8();
        const dak_blackline_profile *profile = dak_blackline_profile_find(profileId.constData());
        if (profile == nullptr || dak_blackline_profile_validate(profile) != DAK_BLACKLINE_PROFILE_ISSUE_NONE) {
            QMessageBox::warning(this, QStringLiteral("Mora Workspace Capsule"),
                QStringLiteral("Этот дизайн-профиль отсутствует или не прошёл проверку в текущей версии Mora."));
            return;
        }

        const QString summary = QStringLiteral(
            "Будут заменены только локальные параметры оболочки:\n\n"
            "Рабочее пространство: %1\n"
            "Дизайн-профиль: %2\n"
            "Обои: %3\n"
            "Масштаб: %4\n"
            "Повышенный контраст: %5\n"
            "Сокращение движения: %6\n\n"
            "Приложения, файлы, учётные данные, системные службы и параметры ядра не затрагиваются.")
            .arg(capsuleSettings.workspace,
                 QString::fromUtf8(profile->name),
                 capsuleSettings.wallpaper,
                 capsuleSettings.scale,
                 capsuleSettings.highContrast ? QStringLiteral("да") : QStringLiteral("нет"),
                 capsuleSettings.reducedMotion ? QStringLiteral("да") : QStringLiteral("нет"));
        if (QMessageBox::question(this, QStringLiteral("Подтвердить импорт профиля"), summary,
                QMessageBox::Apply | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Apply) {
            return;
        }

        const QStringList keys = {
            QStringLiteral("workspace/active"),
            QStringLiteral("appearance/profile"),
            QStringLiteral("appearance/wallpaper"),
            QStringLiteral("appearance/scale"),
            QStringLiteral("appearance/high-contrast"),
            QStringLiteral("appearance/reduced-motion")
        };
        QSettings output(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
        output.sync();
        QVariantMap previousValues;
        QStringList previouslyPresent;
        for (const QString &key : keys) {
            if (output.contains(key)) {
                previouslyPresent.append(key);
                previousValues.insert(key, output.value(key));
            }
        }

        output.setValue(QStringLiteral("workspace/active"), capsuleSettings.workspace);
        output.setValue(QStringLiteral("appearance/profile"), capsuleSettings.profile);
        output.setValue(QStringLiteral("appearance/wallpaper"), capsuleSettings.wallpaper);
        output.setValue(QStringLiteral("appearance/scale"), capsuleSettings.scale);
        output.setValue(QStringLiteral("appearance/high-contrast"), capsuleSettings.highContrast);
        output.setValue(QStringLiteral("appearance/reduced-motion"), capsuleSettings.reducedMotion);
        output.sync();
        if (output.status() != QSettings::NoError) {
            for (const QString &key : keys) {
                if (previouslyPresent.contains(key)) output.setValue(key, previousValues.value(key));
                else output.remove(key);
            }
            output.sync();
            QMessageBox::warning(this, QStringLiteral("Mora Workspace Capsule"),
                QStringLiteral("Не удалось сохранить настройки. Предыдущие значения восстановлены насколько позволило хранилище."));
            return;
        }

        activeWorkspace_ = capsuleSettings.workspace;
        applyProfile(capsuleSettings.profile, false);
        if (workspaceStatus_ != nullptr) {
            workspaceStatus_->setText(QStringLiteral("ACTIVE WORKSPACE\n%1").arg(activeWorkspace_));
        }
        postNotification(QStringLiteral("Профиль Mora импортирован: %1.").arg(QFileInfo(source).fileName()));
        if (status_ != nullptr) status_->setText(QStringLiteral("WORKSPACE CAPSULE RESTORED"));
    });

    optionsLayout->addWidget(capsule);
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
            activeWorkspace_ = id;
            QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
            settings.setValue(QStringLiteral("workspace/active"), id);
            settings.sync();
            applyProfile(profile);
            workspaceStatus_->setText(QStringLiteral("ACTIVE WORKSPACE\n%1").arg(activeWorkspace_));
            postNotification(QStringLiteral("Активирован профиль рабочего пространства %1.").arg(id));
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
