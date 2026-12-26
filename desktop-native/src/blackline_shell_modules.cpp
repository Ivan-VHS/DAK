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
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QStringList>
#include <QDir>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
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

QWidget *BlacklineShellWindow::buildSystemAtlasPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(10);
    layout->addWidget(makeEyebrow(QStringLiteral("11 // ARCHITECTURE SNAPSHOT"), page));
    layout->addWidget(makeHeading(QStringLiteral("SYSTEM ATLAS / ЕДИНАЯ КАРТА"), page));

    auto *intro = new QLabel(
        QStringLiteral("Архитектурные слои, зрелость подсистем, владение проектами и явные границы интеграции. "
                       "Это проверяемый снимок реестров, а не live-телеметрия."),
        page);
    intro->setWordWrap(true);
    intro->setObjectName(QStringLiteral("mutedText"));
    layout->addWidget(intro);

    const QString atlasPath = QDir(catalog_.rootPath()).filePath(
        QStringLiteral("control-center/system-atlas.v1.json"));
    QFile file(atlasPath);
    if (!file.open(QIODevice::ReadOnly) || file.size() < 2 || file.size() > 4 * 1024 * 1024) {
        auto *missing = makePanel(QStringLiteral("ATLAS SNAPSHOT NOT AVAILABLE"), page);
        auto *missingLayout = qobject_cast<QVBoxLayout *>(missing->layout());
        auto *message = new QLabel(
            QStringLiteral("Не удалось загрузить локальный снимок Atlas. "
                           "Выполни: python tools/build_system_atlas.py"),
            missing);
        message->setWordWrap(true);
        missingLayout->addWidget(message);
        layout->addWidget(missing, 1);
        return page;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        auto *invalid = makePanel(QStringLiteral("ATLAS SNAPSHOT INVALID"), page);
        auto *invalidLayout = qobject_cast<QVBoxLayout *>(invalid->layout());
        auto *message = new QLabel(parseError.errorString(), invalid);
        message->setWordWrap(true);
        invalidLayout->addWidget(message);
        layout->addWidget(invalid, 1);
        return page;
    }

    const QJsonObject atlas = document.object();
    if (atlas.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.system-atlas.v1")
        || atlas.value(QStringLiteral("repository")).toString() != QStringLiteral("Ivan-VHS/DAK")) {
        auto *invalid = makePanel(QStringLiteral("ATLAS CONTRACT MISMATCH"), page);
        auto *invalidLayout = qobject_cast<QVBoxLayout *>(invalid->layout());
        invalidLayout->addWidget(new QLabel(
            QStringLiteral("Схема или идентификатор репозитория не соответствует DAK System Atlas v1."),
            invalid));
        layout->addWidget(invalid, 1);
        return page;
    }

    const QJsonObject counts = atlas.value(QStringLiteral("counts")).toObject();
    const QJsonArray layers = atlas.value(QStringLiteral("layers")).toArray();
    const QJsonArray systems = atlas.value(QStringLiteral("systems")).toArray();
    const QJsonArray portfolio = atlas.value(QStringLiteral("portfolio")).toArray();
    const QJsonArray integrations = atlas.value(QStringLiteral("integration_contracts")).toArray();
    if (counts.value(QStringLiteral("layers")).toInt(-1) != layers.size()
        || counts.value(QStringLiteral("systems")).toInt(-1) != systems.size()
        || counts.value(QStringLiteral("repositories")).toInt(-1) != portfolio.size()
        || counts.value(QStringLiteral("integration_contracts")).toInt(-1) != integrations.size()) {
        auto *invalid = makePanel(QStringLiteral("ATLAS COUNTS DO NOT MATCH"), page);
        auto *invalidLayout = qobject_cast<QVBoxLayout *>(invalid->layout());
        invalidLayout->addWidget(new QLabel(
            QStringLiteral("Счётчики снимка не соответствуют содержимому массивов. Пересобери Atlas."),
            invalid));
        layout->addWidget(invalid, 1);
        return page;
    }

    auto *scroll = new QScrollArea(page);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(2, 2, 8, 8);
    contentLayout->setSpacing(14);

    auto *metrics = new QGridLayout;
    metrics->setHorizontalSpacing(10);
    metrics->setVerticalSpacing(10);
    const QList<QPair<QString, QString>> metricValues = {
        {QStringLiteral("ARCHITECTURE LAYERS"), QString::number(layers.size())},
        {QStringLiteral("OS SYSTEMS"), QString::number(systems.size())},
        {QStringLiteral("PORTFOLIO OWNERS"), QString::number(portfolio.size())},
        {QStringLiteral("INTEGRATION CONTRACTS"), QString::number(integrations.size())}
    };
    int metricIndex = 0;
    for (const auto &metric : metricValues) {
        auto *card = makePanel(metric.first, content);
        auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
        auto *value = makeHeading(metric.second, card);
        value->setObjectName(QStringLiteral("statValue"));
        cardLayout->addWidget(value);
        metrics->addWidget(card, 0, metricIndex++);
    }
    contentLayout->addLayout(metrics);

    auto arrayLines = [](const QJsonValue &value) {
        QStringList result;
        if (!value.isArray()) return result;
        for (const QJsonValue &entry : value.toArray()) {
            if (entry.isString() && !entry.toString().isEmpty()) {
                result.append(QStringLiteral("• ") + entry.toString());
            } else if (entry.isArray()) {
                QStringList edge;
                for (const QJsonValue &part : entry.toArray()) {
                    if (part.isString()) edge.append(part.toString());
                }
                if (!edge.isEmpty()) result.append(QStringLiteral("• ") + edge.join(QStringLiteral(" → ")));
            }
        }
        return result;
    };

    auto addSectionLabel = [contentLayout, content](const QString &eyebrow,
                                                     const QString &heading,
                                                     const QString &description) {
        contentLayout->addWidget(makeEyebrow(eyebrow, content));
        contentLayout->addWidget(makeHeading(heading, content));
        auto *note = new QLabel(description, content);
        note->setWordWrap(true);
        note->setObjectName(QStringLiteral("mutedText"));
        contentLayout->addWidget(note);
    };

    auto addCard = [content](QGridLayout *grid, int columns, int index,
                             const QString &heading, const QString &state,
                             const QString &description, const QString &details) {
        auto *card = makePanel(heading, content);
        auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
        cardLayout->addWidget(makeEyebrow(state, card));
        auto *body = new QLabel(description, card);
        body->setWordWrap(true);
        cardLayout->addWidget(body);
        if (!details.isEmpty()) {
            auto *detail = new QLabel(details, card);
            detail->setWordWrap(true);
            detail->setObjectName(QStringLiteral("mutedText"));
            detail->setTextInteractionFlags(Qt::TextSelectableByMouse);
            cardLayout->addWidget(detail);
        }
        grid->addWidget(card, index / columns, index % columns);
    };

    addSectionLabel(QStringLiteral("01 / PLATFORM TOPOLOGY"),
        QStringLiteral("АРХИТЕКТУРНЫЕ СЛОИ"),
        QStringLiteral("Слои задают границы ответственности. Разрешённые зависимости описывают контракт, "
                       "а не измеренный граф компоновки или выполнения."));
    auto *layersGridHost = new QWidget(content);
    auto *layersGrid = new QGridLayout(layersGridHost);
    layersGrid->setSpacing(10);
    int index = 0;
    for (const QJsonValue &value : layers) {
        if (!value.isObject()) continue;
        const QJsonObject layer = value.toObject();
        const QString details =
            QStringLiteral("PATHS\n") + arrayLines(layer.value(QStringLiteral("current_paths"))).join(QLatin1Char('\n'))
            + QStringLiteral("\n\nALLOWED CONTRACTS\n")
            + arrayLines(layer.value(QStringLiteral("allowed_dependencies"))).join(QLatin1Char('\n'))
            + QStringLiteral("\n\nFORBIDDEN DEPENDENCIES\n")
            + arrayLines(layer.value(QStringLiteral("forbidden_dependencies"))).join(QLatin1Char('\n'));
        addCard(layersGrid, 2, index++,
            layer.value(QStringLiteral("name")).toString(),
            QStringLiteral("LAYER · ") + layer.value(QStringLiteral("status")).toString(),
            layer.value(QStringLiteral("responsibility")).toString(), details);
    }
    contentLayout->addWidget(layersGridHost);

    addSectionLabel(QStringLiteral("02 / CAPABILITY MATURITY"),
        QStringLiteral("СИСТЕМЫ ОС"),
        QStringLiteral("Зрелость перенесена из канонического реестра без автоматического повышения."));
    auto *systemsGridHost = new QWidget(content);
    auto *systemsGrid = new QGridLayout(systemsGridHost);
    systemsGrid->setSpacing(10);
    index = 0;
    for (const QJsonValue &value : systems) {
        if (!value.isObject()) continue;
        const QJsonObject system = value.toObject();
        const QString details =
            QStringLiteral("EVIDENCE\n") + arrayLines(system.value(QStringLiteral("evidence_paths"))).join(QLatin1Char('\n'))
            + QStringLiteral("\n\nACCEPTANCE GATE\n") + system.value(QStringLiteral("acceptance_gate")).toString();
        addCard(systemsGrid, 2, index++,
            system.value(QStringLiteral("name")).toString(),
            system.value(QStringLiteral("id")).toString() + QStringLiteral(" · ")
                + system.value(QStringLiteral("maturity")).toString().toUpper(),
            system.value(QStringLiteral("responsibility")).toString(), details);
    }
    contentLayout->addWidget(systemsGridHost);

    addSectionLabel(QStringLiteral("03 / ONE OWNER PER CAPABILITY"),
        QStringLiteral("ПОРТФЕЛЬ ПРОЕКТОВ"),
        QStringLiteral("Каждый проект показывает собственную область ответственности и то, чем он не владеет."));
    auto *portfolioGridHost = new QWidget(content);
    auto *portfolioGrid = new QGridLayout(portfolioGridHost);
    portfolioGrid->setSpacing(10);
    index = 0;
    for (const QJsonValue &value : portfolio) {
        if (!value.isObject()) continue;
        const QJsonObject project = value.toObject();
        const QString details =
            QStringLiteral("OWNS\n") + arrayLines(project.value(QStringLiteral("owns"))).join(QLatin1Char('\n'))
            + QStringLiteral("\n\nDOES NOT OWN\n")
            + arrayLines(project.value(QStringLiteral("does_not_own"))).join(QLatin1Char('\n'));
        addCard(portfolioGrid, 2, index++,
            project.value(QStringLiteral("repository")).toString(),
            QStringLiteral("DOMAIN OWNER"),
            project.value(QStringLiteral("domain")).toString(), details);
    }
    contentLayout->addWidget(portfolioGridHost);

    addSectionLabel(QStringLiteral("04 / PEER CONNECTIONS"),
        QStringLiteral("КОНТРАКТЫ ИНТЕГРАЦИИ"),
        QStringLiteral("Связи описывают ограниченные обмены через версионированные контракты, а не общие импорты исходников."));
    auto *integrationsGridHost = new QWidget(content);
    auto *integrationsGrid = new QGridLayout(integrationsGridHost);
    integrationsGrid->setSpacing(10);
    index = 0;
    for (const QJsonValue &value : integrations) {
        if (!value.isObject()) continue;
        const QJsonObject contract = value.toObject();
        const QString details =
            QStringLiteral("PURPOSE\n") + contract.value(QStringLiteral("purpose")).toString()
            + QStringLiteral("\n\nBOUNDARY\n") + contract.value(QStringLiteral("boundary")).toString();
        addCard(integrationsGrid, 2, index++,
            contract.value(QStringLiteral("peer")).toString(),
            QStringLiteral("VERSIONED PEER CONTRACT"),
            QStringLiteral("Ограниченная интеграция портфеля DAK."), details);
    }
    contentLayout->addWidget(integrationsGridHost);

    auto *footnote = makePanel(QStringLiteral("SOURCE OF TRUTH / INTERPRETATION"), content);
    auto *footnoteLayout = qobject_cast<QVBoxLayout *>(footnote->layout());
    for (const QString &line : {
        QStringLiteral("• Snapshot generated from four canonical architecture registries."),
        QStringLiteral("• Build/link/runtime dependency graph and CI state are not measured here."),
        QStringLiteral("• Source presence does not upgrade implementation maturity."),
        QStringLiteral("• Page is read-only; it does not move files or alter runtime privileges.")
    }) {
        auto *label = new QLabel(line, footnote);
        label->setWordWrap(true);
        label->setObjectName(QStringLiteral("mutedText"));
        footnoteLayout->addWidget(label);
    }
    contentLayout->addWidget(footnote);
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);
    return page;
}

