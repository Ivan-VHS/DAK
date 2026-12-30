#include "blackline_shell.hpp"
#include "system_atlas.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "blackline_desktop_profiles.h"
#include "system_readiness.hpp"

#include <QAbstractButton>
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <memory>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QProgressBar>
#include <QScrollArea>
#include <QSettings>
#include <QStorageInfo>
#include <QSysInfo>
#include <QTextCursor>
#include <QThread>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

using namespace blackline_ui;

QWidget *BlacklineShellWindow::buildHomePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(12);
    layout->addWidget(makeEyebrow(QStringLiteral("01 // DAK · MORA DESKTOP"), page));

    auto *hero = makePanel(QStringLiteral("BLACKLINE COMMAND"), page);
    auto *heroLayout = qobject_cast<QVBoxLayout *>(hero->layout());
    auto *clock = makeHeading(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm")), hero);
    clock->setObjectName(QStringLiteral("heroClock"));
    heroLayout->addWidget(clock);
    heroLayout->addWidget(new QLabel(
        QStringLiteral("Нативная оболочка DAK · управление приложениями, файлами и локальными системными сервисами."),
        hero));

    auto *heroRow = new QHBoxLayout;
    for (const QString &id : {QStringLiteral("files"), QStringLiteral("notes"),
                              QStringLiteral("calculator"), QStringLiteral("clock")}) {
        const ApplicationInfo *app = catalog_.find(id);
        if (app == nullptr) continue;
        auto *button = makeAction(app->name.toUpper(), hero);
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        heroRow->addWidget(button);
    }
    auto *pulse = makeAction(QStringLiteral("LIVE PULSE"), hero);
    connect(pulse, &QPushButton::clicked, this, [this] { navigateTo(10); });
    heroRow->addWidget(pulse);
    heroLayout->addLayout(heroRow);

    auto *intelligence = makeAction(
        QStringLiteral("MORA NEXUS  /  OPEN SYSTEM HUB"), hero, true);
    intelligence->setObjectName(QStringLiteral("systemIntelligenceShortcut"));
    connect(intelligence, &QPushButton::clicked, this, [this] { navigateTo(9); });
    heroLayout->addWidget(intelligence);
    layout->addWidget(hero, 2);

    auto *bottom = new QHBoxLayout;
    auto *system = makePanel(QStringLiteral("СИСТЕМНАЯ СВОДКА"), page);
    auto *systemLayout = qobject_cast<QVBoxLayout *>(system->layout());
    systemLayout->addWidget(makeValue(QStringLiteral("OS: ") + QSysInfo::prettyProductName(), system));
    systemLayout->addWidget(makeValue(QStringLiteral("ARCH: ") + QSysInfo::currentCpuArchitecture(), system));
    const int logicalThreads = QThread::idealThreadCount();
    systemLayout->addWidget(makeValue(logicalThreads > 0
        ? QStringLiteral("CPU THREADS: %1").arg(logicalThreads)
        : QStringLiteral("CPU THREADS: UNKNOWN"), system));
    systemLayout->addWidget(makeValue(storageStatusText(), system));
    auto *openSystemPulse = makeAction(QStringLiteral("OPEN SYSTEM PULSE"), system, true);
    connect(openSystemPulse, &QPushButton::clicked, this, [this] { navigateTo(4); });
    systemLayout->addWidget(openSystemPulse);
    bottom->addWidget(system, 2);

    auto *projects = makePanel(QStringLiteral("ПРОЕКТЫ / QUICK ACCESS"), page);
    auto *projectLayout = qobject_cast<QVBoxLayout *>(projects->layout());
    for (const QString &name : {QStringLiteral("DAK"), QStringLiteral("Reaper"),
                                QStringLiteral("VentuSample"), QStringLiteral("Jungelist")}) {
        auto *line = new QLabel(QStringLiteral("///  %1").arg(name), projects);
        line->setObjectName(QStringLiteral("projectLine"));
        projectLayout->addWidget(line);
    }
    bottom->addWidget(projects, 1);
    layout->addLayout(bottom, 2);
    return page;
}

QWidget *BlacklineShellWindow::buildApplicationsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("02 // APPLICATION MATRIX"), page));
    layout->addWidget(makeHeading(QStringLiteral("ПРИЛОЖЕНИЯ / LAUNCHER"), page));
    auto *filters = new QHBoxLayout;
    applicationSearch_ = new QLineEdit(page);
    applicationSearch_->setPlaceholderText(QStringLiteral("Поиск по имени, ID и описанию…"));
    applicationCategory_ = new QComboBox(page);
    applicationCategory_->addItems({QStringLiteral("Все приложения"), QStringLiteral("System"), QStringLiteral("Developer Tools"),
        QStringLiteral("Productivity"), QStringLiteral("Multimedia"), QStringLiteral("Games"), QStringLiteral("Tools"),
        QStringLiteral("Applications"), QStringLiteral("Utilities")});
    filters->addWidget(applicationSearch_, 1);
    filters->addWidget(applicationCategory_);
    layout->addLayout(filters);

    auto *content = new QWidget(page);
    content->setObjectName(QStringLiteral("appGridHost"));
    auto *grid = new QGridLayout(content);
    grid->setContentsMargins(2, 2, 8, 8);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);
    applicationResults_ = new QStackedWidget(page);
    applicationResults_->addWidget(content);
    layout->addWidget(wrapInScroll(applicationResults_, page), 1);

    connect(applicationSearch_, &QLineEdit::textChanged, this, [this] { rebuildApplicationCards(); });
    connect(applicationCategory_, &QComboBox::currentTextChanged, this, [this] { rebuildApplicationCards(); });
    rebuildApplicationCards();
    return page;
}

void BlacklineShellWindow::rebuildApplicationCards()
{
    if (applicationResults_ == nullptr || applicationResults_->count() == 0) return;
    auto *host = applicationResults_->widget(0);
    auto *grid = qobject_cast<QGridLayout *>(host->layout());
    if (grid == nullptr) return;
    while (QLayoutItem *item = grid->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }

    const QString query = applicationSearch_ == nullptr ? QString() : applicationSearch_->text().trimmed().toCaseFolded();
    const QString selectedCategory = applicationCategory_ == nullptr
        ? QStringLiteral("Все приложения") : applicationCategory_->currentText();
    int row = 0;
    int visible = 0;
    for (const ApplicationInfo &app : catalog_.applications()) {
        if (selectedCategory != QStringLiteral("Все приложения") && app.category != selectedCategory) continue;
        if (!query.isEmpty() && !app.name.toCaseFolded().contains(query)
            && !app.id.toCaseFolded().contains(query) && !app.description.toCaseFolded().contains(query)) continue;

        auto *card = makePanel(app.name, host);
        auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
        auto *state = new QLabel(appDisplayState(app), card);
        state->setObjectName(QStringLiteral("eyebrow"));
        auto *description = new QLabel(app.description, card);
        description->setWordWrap(true);
        description->setMinimumHeight(52);
        auto *launch = makeAction(app.launchable || !app.nativeAction.isEmpty()
            ? QStringLiteral("ОТКРЫТЬ") : QStringLiteral("ПОДРОБНЕЕ"), card, true);
        cardLayout->addWidget(state);
        cardLayout->addWidget(description, 1);
        cardLayout->addWidget(launch);
        connect(launch, &QPushButton::clicked, this, [this, id = app.id] { openApplication(id); });
        grid->addWidget(card, row / applicationColumns_, row % applicationColumns_);
        ++row;
        ++visible;
    }
    if (visible == 0) {
        auto *empty = new QLabel(QStringLiteral("По запросу ничего не найдено."), host);
        empty->setObjectName(QStringLiteral("mutedText"));
        grid->addWidget(empty, 0, 0);
    }
}

QWidget *BlacklineShellWindow::buildFilesPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("03 // FILE WORKBENCH"), page));
    layout->addWidget(makeHeading(QStringLiteral("ФАЙЛЫ / LOCAL ARCHIVE"), page));
    auto *split = new QHBoxLayout;
    auto *locations = makePanel(QStringLiteral("БЫСТРЫЕ РАСПОЛОЖЕНИЯ"), page);
    const QString home = QDir::homePath();
    const QList<QPair<QString, QString>> roots = {
        {QStringLiteral("Домашняя папка"), home},
        {QStringLiteral("Документы"), QDir(home).filePath(QStringLiteral("Documents"))},
        {QStringLiteral("Загрузки"), QDir(home).filePath(QStringLiteral("Downloads"))},
        {QStringLiteral("Рабочий стол"), QDir(home).filePath(QStringLiteral("Desktop"))}
    };
    auto *rootLayout = qobject_cast<QVBoxLayout *>(locations->layout());
    for (const auto &root : roots) {
        auto *label = new QLabel(QStringLiteral("▸  %1\n    %2").arg(root.first, QDir::toNativeSeparators(root.second)), locations);
        label->setObjectName(QStringLiteral("projectLine"));
        label->setWordWrap(true);
        rootLayout->addWidget(label);
    }
    rootLayout->addStretch(1);
    split->addWidget(locations, 1);

    auto *details = makePanel(QStringLiteral("FILE DETAILS / READ ONLY PREVIEW"), page);
    auto *detailsLayout = qobject_cast<QVBoxLayout *>(details->layout());
    fileSelection_ = new QLabel(QStringLiteral("Файл не выбран. Просмотр не запускает и не изменяет выбранный объект."), details);
    fileSelection_->setObjectName(QStringLiteral("mutedText"));
    fileSelection_->setWordWrap(true);
    detailsLayout->addWidget(fileSelection_, 1);
    auto *buttons = new QHBoxLayout;
    auto *browse = makeAction(QStringLiteral("ВЫБРАТЬ ФАЙЛ"), details, true);
    auto *workbench = makeAction(QStringLiteral("NATIVE FILE WORKBENCH"), details);
    buttons->addWidget(browse);
    buttons->addWidget(workbench);
    detailsLayout->addLayout(buttons);
    connect(browse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Выбрать файл для просмотра"), QDir::homePath());
        if (path.isEmpty()) return;
        const QFileInfo info(path);
        const QString detail = QStringLiteral("%1\n\nРазмер: %2\nТип: %3\nИзменён: %4\n\nРежим: только метаданные. Файл не запускается и не изменяется.")
            .arg(QDir::toNativeSeparators(info.absoluteFilePath()),
                 info.isFile() ? humanBytes(static_cast<quint64>(qMax<qint64>(0, info.size()))) : QStringLiteral("не файл"),
                 info.suffix().isEmpty() ? QStringLiteral("без расширения") : info.suffix().toUpper(),
                 info.lastModified().toString(Qt::ISODate));
        fileSelection_->setText(detail);
        postNotification(QStringLiteral("Файл выбран для просмотра: %1").arg(info.fileName()), QStringLiteral("Files"), dak::notifications::Severity::Info);
    });
    connect(workbench, &QPushButton::clicked, this, [this] {
        NativeApps::open(QStringLiteral("file-manager"), QStringLiteral("files"), QStringLiteral("Duck Files"), catalog_.rootPath(), this);
    });
    split->addWidget(details, 2);
    layout->addLayout(split, 1);
    return page;
}

QWidget *BlacklineShellWindow::buildTerminalPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("04 // LOCAL DIAGNOSTIC TERMINAL"), page));
    layout->addWidget(makeHeading(QStringLiteral("TERMINAL / SAFE MODE"), page));
    terminalOutput_ = new QPlainTextEdit(page);
    terminalOutput_->setObjectName(QStringLiteral("terminalOutput"));
    terminalOutput_->setReadOnly(true);
    terminalOutput_->setMaximumBlockCount(1200);
    terminalOutput_->setPlainText(QStringLiteral(
        "DUCK BLACKLINE LOCAL DIAGNOSTICS\n"
        "No shell interpreter is attached. Commands are handled by a fixed read-only allowlist.\n"
        "Type help to list supported commands.\n\n"));
    terminalInput_ = new QLineEdit(page);
    terminalInput_->setPlaceholderText(QStringLiteral("dak> help"));
    auto *run = makeAction(QStringLiteral("ВЫПОЛНИТЬ ДИАГНОСТИКУ"), page, true);
    auto *row = new QHBoxLayout;
    row->addWidget(terminalInput_, 1);
    row->addWidget(run);
    layout->addWidget(terminalOutput_, 1);
    layout->addLayout(row);
    connect(run, &QPushButton::clicked, this, [this] { runTerminalCommand(); });
    connect(terminalInput_, &QLineEdit::returnPressed, this, [this] { runTerminalCommand(); });
    return page;
}

void BlacklineShellWindow::runTerminalCommand()
{
    if (terminalInput_ == nullptr || terminalOutput_ == nullptr) return;
    const QString command = terminalInput_->text().trimmed();
    terminalInput_->clear();
    if (command.isEmpty()) return;
    terminalOutput_->appendPlainText(QStringLiteral("dak> %1").arg(command));

    if (command == QStringLiteral("help")) {
        terminalOutput_->appendPlainText(QStringLiteral(
            "help                  Show this command list\n"
            "dak --version         Show desktop shell version\n"
            "system --status       Read OS and architecture facts\n"
            "storage --status      Read root volume capacity\n"
            "apps --list           List application catalogue entries\n"
            "network --status      Show whether a trusted network provider is connected\n"
            "clear                 Clear this terminal view\n"
            "\nArbitrary commands, pipes, shell expansion and privileged actions are not accepted."));
    } else if (command == QStringLiteral("dak --version")) {
        terminalOutput_->appendPlainText(QStringLiteral("DUCK BLACKLINE NATIVE DESKTOP · v1.0 · HOST SHELL"));
    } else if (command == QStringLiteral("system --status")) {
        terminalOutput_->appendPlainText(systemStatusText());
    } else if (command == QStringLiteral("storage --status")) {
        terminalOutput_->appendPlainText(storageStatusText());
    } else if (command == QStringLiteral("apps --list")) {
        for (const ApplicationInfo &app : catalog_.applications()) {
            terminalOutput_->appendPlainText(QStringLiteral("%1  %2  [%3]").arg(app.id, app.name, appDisplayState(app)));
        }
    } else if (command == QStringLiteral("network --status")) {
        terminalOutput_->appendPlainText(QStringLiteral("Network telemetry provider: NOT CONNECTED. No live bandwidth value is available."));
    } else if (command == QStringLiteral("clear")) {
        terminalOutput_->clear();
        return;
    } else {
        terminalOutput_->appendPlainText(QStringLiteral("DENIED: unsupported command. This terminal does not execute host shell commands."));
    }
    terminalOutput_->appendPlainText(QString());
    terminalOutput_->moveCursor(QTextCursor::End);
}

QWidget *BlacklineShellWindow::buildSystemPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("systemIntelligencePage"));

    auto *outerLayout = new QVBoxLayout(page);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(12);

    layout->addWidget(makeEyebrow(QStringLiteral("05 // MOONTREACH · SYSTEM INTELLIGENCE"), content));
    layout->addWidget(makeHeading(QStringLiteral("SYSTEM INTELLIGENCE / DAK PULSE"), content));

    auto *intro = new QLabel(
        QStringLiteral("Единая картина системы: источник каждого показателя виден явно, неизвестное состояние не подменяется догадкой."),
        content);
    intro->setWordWrap(true);
    intro->setObjectName(QStringLiteral("mutedText"));
    layout->addWidget(intro);

    auto *hero = makePanel(QStringLiteral("SYSTEM POSTURE  /  HOST SNAPSHOT"), content);
    auto *heroRow = new QHBoxLayout;
    auto *posture = new QVBoxLayout;
    auto *hostState = new QLabel(QStringLiteral("HOST SNAPSHOT ACTIVE"), hero);
    hostState->setStyleSheet(QStringLiteral("font-size:15px;font-weight:900;color:#FFD600;"));
    auto *providerState = new QLabel(
        QStringLiteral("DAK KERNEL + SERVICE TELEMETRY  ·  PROVIDER NOT CONNECTED"), hero);
    providerState->setObjectName(QStringLiteral("mutedText"));
    providerState->setWordWrap(true);
    posture->addWidget(hostState);
    posture->addWidget(providerState);
    posture->addWidget(new QLabel(
        QStringLiteral("Доступны только сведения о хосте, на котором запущена эта нативная оболочка."),
        hero));
    heroRow->addLayout(posture, 1);

    auto *snapshotActions = new QVBoxLayout;
    auto *observedAt = new QLabel(hero);
    observedAt->setObjectName(QStringLiteral("intelligenceSnapshotTimestamp"));
    observedAt->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    observedAt->setStyleSheet(QStringLiteral("color:#D8D8D8;font-size:9px;"));
    auto *refresh = makeAction(QStringLiteral("REFRESH SNAPSHOT"), hero);
    refresh->setMinimumWidth(168);
    connect(refresh, &QPushButton::clicked, this, [this] {
        refreshSystemFacts();
        if (status_ != nullptr) status_->setText(QStringLiteral("HOST SNAPSHOT REFRESHED"));
    });
    snapshotActions->addWidget(observedAt);
    snapshotActions->addWidget(refresh);
    heroRow->addLayout(snapshotActions);
    qobject_cast<QVBoxLayout *>(hero->layout())->addLayout(heroRow);
    layout->addWidget(hero);

    auto *metricsHost = new QWidget(content);
    auto *metrics = new QGridLayout(metricsHost);
    metrics->setContentsMargins(0, 0, 0, 0);
    metrics->setSpacing(12);

    const auto addMetric = [metrics, metricsHost](
        int row, int column, const QString &title, const QString &initialValue, const QString &objectName) {
        auto *panel = makePanel(title, metricsHost);
        auto *value = makeValue(initialValue, panel);
        value->setObjectName(objectName);
        value->setMinimumHeight(40);
        qobject_cast<QVBoxLayout *>(panel->layout())->addWidget(value);
        metrics->addWidget(panel, row, column);
    };

    const int logicalThreads = QThread::idealThreadCount();
    addMetric(0, 0, QStringLiteral("HOST OPERATING SYSTEM"),
        QSysInfo::prettyProductName(), QStringLiteral("intelligenceHostOs"));
    addMetric(0, 1, QStringLiteral("HOST KERNEL"),
        QSysInfo::kernelVersion(), QStringLiteral("intelligenceHostKernel"));
    addMetric(0, 2, QStringLiteral("ARCHITECTURE"),
        QSysInfo::currentCpuArchitecture(), QStringLiteral("intelligenceArchitecture"));
    addMetric(1, 0, QStringLiteral("LOGICAL CPU THREADS"),
        logicalThreads > 0 ? QString::number(logicalThreads) : QStringLiteral("UNKNOWN"),
        QStringLiteral("intelligenceCpuThreads"));
    addMetric(1, 1, QStringLiteral("ROOT STORAGE"),
        storageStatusText(), QStringLiteral("intelligenceStorage"));
    addMetric(1, 2, QStringLiteral("SESSION STORE"),
        continuumStore_ != nullptr
            ? QStringLiteral("HOST-SIDE STORE ATTACHED · NOT KERNEL TELEMETRY")
            : QStringLiteral("NOT AVAILABLE"),
        QStringLiteral("intelligenceSessionStore"));
    layout->addWidget(metricsHost);

    auto *map = makePanel(QStringLiteral("SYSTEM MAP  /  DECLARED OWNERSHIP"), content);
    auto *mapGridHost = new QWidget(map);
    auto *mapGrid = new QGridLayout(mapGridHost);
    mapGrid->setContentsMargins(0, 0, 0, 0);
    mapGrid->setSpacing(10);

    const auto addMapNode = [mapGrid, mapGridHost](
        int row, int column, const QString &name, const QString &state, const QString &detail, bool active) {
        auto *node = new QFrame(mapGridHost);
        node->setStyleSheet(QStringLiteral(
            "QFrame { background:#141414; border:1px solid %1; border-radius:10px; }")
            .arg(active ? QStringLiteral("#FFD600") : QStringLiteral("#3A3A3A")));
        auto *nodeLayout = new QVBoxLayout(node);
        nodeLayout->setContentsMargins(12, 10, 12, 10);
        nodeLayout->setSpacing(5);
        auto *nameLabel = new QLabel(name, node);
        nameLabel->setStyleSheet(QStringLiteral("color:#FFFFFF;font-size:11px;font-weight:850;"));
        auto *stateLabel = new QLabel(state, node);
        stateLabel->setStyleSheet(QStringLiteral("color:%1;font-size:9px;font-weight:800;")
            .arg(active ? QStringLiteral("#FFD600") : QStringLiteral("#B8B8B8")));
        auto *detailLabel = new QLabel(detail, node);
        detailLabel->setWordWrap(true);
        detailLabel->setStyleSheet(QStringLiteral("color:#B8B8B8;font-size:9px;"));
        nodeLayout->addWidget(nameLabel);
        nodeLayout->addWidget(stateLabel);
        nodeLayout->addWidget(detailLabel);
        mapGrid->addWidget(node, row, column);
    };

    addMapNode(0, 0, QStringLiteral("01  BOOT / PLATFORM"),
        QStringLiteral("RUNTIME UNKNOWN"),
        QStringLiteral("Нет подключённого источника подтверждения загрузки DAK."), false);
    addMapNode(0, 1, QStringLiteral("02  KERNEL / DABI64"),
        QStringLiteral("RUNTIME UNKNOWN"),
        QStringLiteral("Состояние ядра и ABI не поступает в текущую host-сессию."), false);
    addMapNode(1, 0, QStringLiteral("03  SERVICE YARD"),
        QStringLiteral("RUNTIME UNKNOWN"),
        QStringLiteral("Нет подписанного снимка здоровья системных сервисов."), false);
    addMapNode(1, 1, QStringLiteral("04  MORA"),
        QStringLiteral("HOST DESKTOP OPEN"),
        QStringLiteral("Нативная Qt-оболочка запущена как приложение хост-системы."), true);

    qobject_cast<QVBoxLayout *>(map->layout())->addWidget(mapGridHost);
    auto *mapNote = new QLabel(
        QStringLiteral("Карта показывает архитектурные границы, а не притворяется live-графом процессов или зависимостей."),
        map);
    mapNote->setWordWrap(true);
    mapNote->setObjectName(QStringLiteral("mutedText"));
    qobject_cast<QVBoxLayout *>(map->layout())->addWidget(mapNote);
    layout->addWidget(map);

    auto *assuranceRow = new QHBoxLayout;
    auto *forecast = makePanel(QStringLiteral("FAILURE FORECAST  /  MOONTREACH"), content);
    auto *forecastState = new QLabel(QStringLiteral("FORECAST WITHHELD"), forecast);
    forecastState->setStyleSheet(QStringLiteral("font-size:14px;font-weight:900;color:#FFD600;"));
    auto *forecastDetail = new QLabel(
        QStringLiteral("Нет native health/event stream. Риск, вероятность и confidence не рассчитываются до подключения проверенного источника сигналов."),
        forecast);
    forecastDetail->setWordWrap(true);
    forecastDetail->setObjectName(QStringLiteral("mutedText"));
    qobject_cast<QVBoxLayout *>(forecast->layout())->addWidget(forecastState);
    qobject_cast<QVBoxLayout *>(forecast->layout())->addWidget(forecastDetail);
    assuranceRow->addWidget(forecast, 1);

    auto *updates = makePanel(QStringLiteral("UPDATES & RECOVERY"), content);
    auto *updatesState = new QLabel(QStringLiteral("NO SIGNED CANDIDATE"), updates);
    updatesState->setStyleSheet(QStringLiteral("font-size:14px;font-weight:900;color:#FFD600;"));
    auto *updatesDetail = new QLabel(
        QStringLiteral("Канал, подпись артефакта, inactive slot и rollback provider не подключены. Запись на диск и переключение загрузки недоступны."),
        updates);
    updatesDetail->setWordWrap(true);
    updatesDetail->setObjectName(QStringLiteral("mutedText"));
    auto *openControl = makeAction(QStringLiteral("OPEN SYSTEM CONTROL CENTER"), updates);
    connect(openControl, &QPushButton::clicked, this, [this] { navigateTo(9); });
    qobject_cast<QVBoxLayout *>(updates->layout())->addWidget(updatesState);
    qobject_cast<QVBoxLayout *>(updates->layout())->addWidget(updatesDetail);
    qobject_cast<QVBoxLayout *>(updates->layout())->addWidget(openControl);
    assuranceRow->addWidget(updates, 1);
    layout->addLayout(assuranceRow);

    auto *improvements = makePanel(QStringLiteral("IMPROVEMENT QUEUE  /  BLOCKED BY EVIDENCE"), content);
    const QList<QPair<QString, QString>> nextSteps = {
        {QStringLiteral("01  NATIVE TELEMETRY BRIDGE"),
         QStringLiteral("Подключить проверенный источник состояний ядра и сервисов.")},
        {QStringLiteral("02  SIGNED UPDATE PROVIDER"),
         QStringLiteral("Подтверждать канал, provenance, подпись и целевой слот до любой операции.")},
        {QStringLiteral("03  BOOT / SERVICE EVIDENCE"),
         QStringLiteral("Связать архитектурные компоненты с фактическими boot- и service-событиями.")}
    };
    for (const auto &step : nextSteps) {
        auto *line = new QWidget(improvements);
        auto *lineLayout = new QHBoxLayout(line);
        lineLayout->setContentsMargins(0, 3, 0, 3);
        auto *textStack = new QVBoxLayout;
        auto *title = new QLabel(step.first, line);
        title->setStyleSheet(QStringLiteral("color:#FFFFFF;font-weight:850;font-size:10px;"));
        auto *description = new QLabel(step.second, line);
        description->setWordWrap(true);
        description->setObjectName(QStringLiteral("mutedText"));
        textStack->addWidget(title);
        textStack->addWidget(description);
        auto *state = new QLabel(QStringLiteral("BLOCKED"), line);
        state->setStyleSheet(QStringLiteral("color:#FFD600;font-size:9px;font-weight:850;"));
        lineLayout->addLayout(textStack, 1);
        lineLayout->addWidget(state, 0, Qt::AlignTop);
        qobject_cast<QVBoxLayout *>(improvements->layout())->addWidget(line);
    }
    layout->addWidget(improvements);

    auto *security = makePanel(QStringLiteral("SECURITY / LOCAL DEFENCE"), content);
    auto *securityNote = new QLabel(
        QStringLiteral("Beelzebub выполняет проверку по запросу пользователя. Это не on-access защита: системное перехватывание файлов и блокировка запуска пока не подключены."),
        security);
    securityNote->setWordWrap(true);
    securityNote->setObjectName(QStringLiteral("mutedText"));
    auto *openDefender = makeAction(QStringLiteral("OPEN BEELZEBUB SECURITY CENTER"), security, true);
    connect(openDefender, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("security")); });
    qobject_cast<QVBoxLayout *>(security->layout())->addWidget(securityNote);
    qobject_cast<QVBoxLayout *>(security->layout())->addWidget(openDefender);
    layout->addWidget(security);

    auto *actions = new QHBoxLayout;
    const QList<QPair<QString, QString>> panels = {
        {QStringLiteral("GPU / NPU MONITOR"), QStringLiteral("hardware-monitor")},
        {QStringLiteral("DEVICE & DRIVER"), QStringLiteral("driver-manager")},
        {QStringLiteral("AUDIO ROUTING"), QStringLiteral("audio-routing")},
        {QStringLiteral("SECURITY CENTER"), QStringLiteral("security")}
    };
    for (const auto &entry : panels) {
        auto *button = makeAction(entry.first, content);
        connect(button, &QPushButton::clicked, this, [this, id = entry.second, title = entry.first] {
            if (id == QStringLiteral("security")) {
                openApplication(id);
                return;
            }
            NativeApps::open(id, id, title, catalog_.rootPath(), this);
        });
        actions->addWidget(button);
    }
    layout->addLayout(actions);

    outerLayout->addWidget(wrapInScroll(content, page), 1);
    return page;
}

