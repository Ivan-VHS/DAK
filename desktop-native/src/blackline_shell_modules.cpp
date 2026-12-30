#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "system_pulse.hpp"
#include "moontreach_pulse_bridge.hpp"
#include "control_center_dialog.hpp"
#include "blackline_desktop_profiles.h"
#include "workspace_capsule.hpp"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QFont>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QFrame>
#include <QGuiApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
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
        postNotification(QStringLiteral("Настройки оболочки сохранены локально."), QStringLiteral("Settings"), dak::notifications::Severity::Success);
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
    layout->addWidget(makeEyebrow(QStringLiteral("09 // ATTENTION & NOTIFICATIONS"), page));
    layout->addWidget(makeHeading(QStringLiteral("ЦЕНТР УВЕДОМЛЕНИЙ / ATTENTION CENTER"), page));

    auto *panel = makePanel(QStringLiteral("MORA ACTIVITY INBOX"), page);
    auto *panelLayout = qobject_cast<QVBoxLayout *>(panel->layout());
    auto *scope = new QLabel(
        QStringLiteral("Локальные события нативной оболочки Mora. Системные события ядра и служб появятся после подключения соответствующих провайдеров."),
        panel);
    scope->setWordWrap(true);
    scope->setObjectName(QStringLiteral("mutedText"));
    panelLayout->addWidget(scope);

    auto *toolbar = new QHBoxLayout;
    notificationFilter_ = new QComboBox(panel);
    notificationFilter_->addItem(QStringLiteral("Все события"), static_cast<int>(dak::notifications::Filter::All));
    notificationFilter_->addItem(QStringLiteral("Непрочитанные"), static_cast<int>(dak::notifications::Filter::Unread));
    notificationFilter_->addItem(QStringLiteral("Важные"), static_cast<int>(dak::notifications::Filter::Important));
    toolbar->addWidget(notificationFilter_, 1);

    auto *markAll = makeAction(QStringLiteral("ОТМЕТИТЬ ВСЁ ПРОЧИТАННЫМ"), panel);
    toolbar->addWidget(markAll);
    auto *clear = makeAction(QStringLiteral("ОЧИСТИТЬ ИСТОРИЮ"), panel);
    toolbar->addWidget(clear);
    panelLayout->addLayout(toolbar);

    focusMode_ = new QCheckBox(
        QStringLiteral("Фокус / Не беспокоить — скрывать всплывающие уведомления"),
        panel);
    panelLayout->addWidget(focusMode_);

    notificationList_ = new QListWidget(panel);
    notificationList_->setObjectName(QStringLiteral("notificationList"));
    notificationList_->setSelectionMode(QAbstractItemView::SingleSelection);
    notificationList_->setAlternatingRowColors(true);
    panelLayout->addWidget(notificationList_, 1);

    connect(notificationFilter_, &QComboBox::currentIndexChanged, this, [this](int) {
        refreshNotifications();
    });
    connect(focusMode_, &QCheckBox::toggled, this, [this](bool enabled) {
        focusModeActive_ = enabled;
        QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Blackline Desktop"));
        settings.setValue(QStringLiteral("notifications/focus_mode"), enabled);
        settings.sync();
        if (status_ != nullptr) {
            status_->setText(enabled
                ? QStringLiteral("FOCUS MODE · TRAY ALERTS MUTED")
                : QStringLiteral("FOCUS MODE · OFF"));
        }
    });
    connect(markAll, &QPushButton::clicked, this, [this] {
        notificationModel_.markAllRead();
        persistNotifications();
        refreshNotifications();
    });
    connect(clear, &QPushButton::clicked, this, [this] {
        const auto answer = QMessageBox::question(
            this,
            QStringLiteral("Mora Attention Center"),
            QStringLiteral("Удалить локальную историю уведомлений? Это действие нельзя отменить."),
            QMessageBox::Yes | QMessageBox::Cancel,
            QMessageBox::Cancel);
        if (answer != QMessageBox::Yes) return;
        notificationModel_.clear();
        persistNotifications();
        refreshNotifications();
        if (status_ != nullptr) status_->setText(QStringLiteral("NOTIFICATION HISTORY CLEARED"));
    });
    connect(notificationList_, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (item == nullptr) return;
        const QString id = item->data(Qt::UserRole).toString();
        if (notificationModel_.markRead(id)) {
            persistNotifications();
            refreshNotifications();
        }
    });

    layout->addWidget(panel, 1);
    return page;
}

QWidget *BlacklineShellWindow::buildControlPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("systemPulseDashboard"));

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("10 // MORA NEXUS · SYSTEM HUB"), page));
    layout->addWidget(makeHeading(QStringLiteral("MORA NEXUS / SYSTEM HUB"), page));
    auto *systemMap = makePanel(QStringLiteral("SYSTEM MAP · ЕДИНАЯ КАРТА КОМПОНЕНТОВ"), page);
    auto *systemMapLayout = qobject_cast<QVBoxLayout *>(systemMap->layout());
    auto *systemMapDescription = new QLabel(
        QStringLiteral("Обзор системных слоёв, приложений, host-интеграций и незавершённых компонентов. "
                       "Каждый статус опирается на каталог; неизвестные runtime-возможности не объявляются готовыми."),
        systemMap);
    systemMapDescription->setWordWrap(true);
    auto *openSystemMap = makeAction(QStringLiteral("OPEN MORA SYSTEM MAP"), systemMap, true);
    connect(openSystemMap, &QPushButton::clicked, this, [this] {
        auto *dialog = new ControlCenterDialog(catalog_.rootPath(), this);
        if (!dialog->isValid()) {
            const QString error = dialog->errorString();
            dialog->deleteLater();
            QMessageBox::warning(this, QStringLiteral("Mora Nexus"), error);
            return;
        }
        dialog->show();
        dialog->raise();
        dialog->activateWindow();
    });
    systemMapLayout->addWidget(systemMapDescription);
    systemMapLayout->addWidget(openSystemMap);
    layout->addWidget(systemMap);

    auto *pulseOverview = new QHBoxLayout;
    pulseOverview->setSpacing(12);
    pulseOverview->addWidget(createSystemPulsePanel(page), 1);
    pulseOverview->addWidget(createMoonTreachPulsePanel(page), 1);
    layout->addLayout(pulseOverview);

    auto *gridHost = new QWidget(page);
    auto *grid = new QGridLayout(gridHost);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(14);

    auto *fullscreen = makePanel(QStringLiteral("DISPLAY MODE"), gridHost);
    auto *fullscreenLayout = qobject_cast<QVBoxLayout *>(fullscreen->layout());
    fullscreenLayout->addWidget(new QLabel(QStringLiteral("Переключение режима окна Mora Native Desktop."), fullscreen));
    auto *fullscreenButton = makeAction(QStringLiteral("FULLSCREEN / WINDOWED"), fullscreen, true);
    connect(fullscreenButton, &QPushButton::clicked, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    fullscreenLayout->addWidget(fullscreenButton);
    grid->addWidget(fullscreen, 0, 0);

    auto *theme = makePanel(QStringLiteral("DESIGN PROFILE"), gridHost);
    auto *themeLayout = qobject_cast<QVBoxLayout *>(theme->layout());
    themeLayout->addWidget(new QLabel(QStringLiteral("Десять профилей оформления с отдельной схемой компоновки и акцентной палитрой."), theme));
    auto *nextTheme = makeAction(QStringLiteral("NEXT BLACKLINE PROFILE"), theme, true);
    connect(nextTheme, &QPushButton::clicked, this, [this] {
        if (profileSelector_ == nullptr || profileSelector_->count() == 0) return;
        const int next = (profileSelector_->currentIndex() + 1) % profileSelector_->count();
        profileSelector_->setCurrentIndex(next);
    });
    themeLayout->addWidget(nextTheme);
    grid->addWidget(theme, 0, 1);

    auto *providersLayout = qobject_cast<QVBoxLayout *>(providers->layout());
    providersLayout->addWidget(providerGridHost);
    contentLayout->addWidget(providers);

    auto *actions = new QHBoxLayout;
    auto *observatory = makeAction(QStringLiteral("SYSTEM OBSERVATORY"), content);
    auto *hardware = makeAction(QStringLiteral("HARDWARE MONITOR"), content);
    auto *settings = makeAction(QStringLiteral("APPEARANCE & SETTINGS"), content);
    connect(observatory, &QPushButton::clicked, this, [this] { navigateTo(4); });
    connect(hardware, &QPushButton::clicked, this, [this] {
        NativeApps::open(QStringLiteral("hardware-monitor"), QStringLiteral("hardware-monitor"),
                         QStringLiteral("GPU / NPU Monitor"), catalog_.rootPath(), this);
    });
    connect(settings, &QPushButton::clicked, this, [this] { navigateTo(5); });
    actions->addWidget(observatory);
    actions->addWidget(hardware);
    actions->addWidget(settings);
    contentLayout->addLayout(actions);

    contentLayout->addWidget(gridHost);
    contentLayout->addWidget(new SystemConstellationPanel(catalog_.rootPath(), content));
    layout->addWidget(wrapInScroll(content, page), 1);
    return page;
}
