#include "blackline_shell.hpp"
#include "system_atlas.hpp"
#include "blackline_shell_helpers.hpp"
#include "native_apps.hpp"
#include "blackline_desktop_profiles.h"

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
    layout->addWidget(makeEyebrow(QStringLiteral("01 // DUCK · MORA DESKTOP"), page));
    auto *hero = makePanel(QStringLiteral("BLACKLINE COMMAND"), page);
    auto *heroLayout = qobject_cast<QVBoxLayout *>(hero->layout());
    auto *clock = makeHeading(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm")), hero);
    clock->setObjectName(QStringLiteral("heroClock"));
    heroLayout->addWidget(clock);
    heroLayout->addWidget(new QLabel(QStringLiteral("Нативная оболочка DAK · управление приложениями, файлами и локальными системными сервисами."), hero));
    auto *heroRow = new QHBoxLayout;
    for (const QString &id : {QStringLiteral("files"), QStringLiteral("notes"), QStringLiteral("calculator"), QStringLiteral("clock")}) {
        const ApplicationInfo *app = catalog_.find(id);
        if (app == nullptr) continue;
        auto *button = makeAction(app->name.toUpper(), hero);
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        heroRow->addWidget(button);
    }
    heroLayout->addLayout(heroRow);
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
    auto *pulse = makeAction(QStringLiteral("OPEN SYSTEM PULSE"), system, true);
    connect(pulse, &QPushButton::clicked, this, [this] { navigateTo(9); });
    systemLayout->addWidget(pulse);
    bottom->addWidget(system, 2);

    auto *projects = makePanel(QStringLiteral("ПРОЕКТЫ / QUICK ACCESS"), page);
    auto *projectLayout = qobject_cast<QVBoxLayout *>(projects->layout());
    for (const QString &name : {QStringLiteral("DAK"), QStringLiteral("Reaper"), QStringLiteral("VentuSample"), QStringLiteral("Jungelist")}) {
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
    auto *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    auto *scroll = new QScrollArea(page);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *content = new QWidget(scroll);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(12);

    layout->addWidget(makeEyebrow(QStringLiteral("05 // MORA SYSTEM ATLAS"), content));
    layout->addWidget(makeHeading(QStringLiteral("СИСТЕМА / ONE COMPOSITION GRAPH"), content));

    auto *atlasPanel = makePanel(QStringLiteral("SYSTEM ATLAS · READ-ONLY COMPOSITION"), content);
    auto *atlasLayout = qobject_cast<QVBoxLayout *>(atlasPanel->layout());
    auto *toolbar = new QHBoxLayout;
    auto *summary = new QLabel(atlasPanel);
    summary->setObjectName(QStringLiteral("statValue"));
    summary->setWordWrap(true);
    auto *refresh = makeAction(QStringLiteral("REFRESH ATLAS"), atlasPanel, true);
    auto *copyReport = makeAction(QStringLiteral("COPY REPORT"), atlasPanel);
    toolbar->addWidget(summary, 1);
    toolbar->addWidget(refresh);
    toolbar->addWidget(copyReport);
    atlasLayout->addLayout(toolbar);

    auto *atlasBody = new QWidget(atlasPanel);
    auto *atlasBodyLayout = new QVBoxLayout(atlasBody);
    atlasBodyLayout->setContentsMargins(0, 4, 0, 0);
    atlasBodyLayout->setSpacing(10);
    atlasLayout->addWidget(atlasBody);

    const QString packageRoot = catalog_.rootPath();
    const auto snapshot = std::make_shared<SystemAtlasSnapshot>();
    const auto renderAtlas = [atlasBodyLayout, summary, snapshot, packageRoot] {
        while (QLayoutItem *item = atlasBodyLayout->takeAt(0)) {
            if (QWidget *widget = item->widget()) delete widget;
            delete item;
        }

        *snapshot = SystemAtlas::inspect(packageRoot);
        const int evidenceTotal = snapshot->evidenceTotalCount();
        const int evidencePresent = snapshot->evidencePresentCount();
        const int peerTotal = snapshot->peers.size();
        const int peersPresent = snapshot->materializedPeerCount();
        summary->setText(QStringLiteral("SYSTEMS %1  ·  EVIDENCE %2/%3  ·  SOURCE SNAPSHOTS %4/%5")
            .arg(snapshot->modules.size())
            .arg(evidencePresent).arg(evidenceTotal)
            .arg(peersPresent).arg(peerTotal));

        if (!snapshot->error.isEmpty()) {
            auto *error = new QLabel(QStringLiteral("ATLAS WARNING · %1").arg(snapshot->error), atlasBodyLayout->parentWidget());
            error->setObjectName(QStringLiteral("mutedText"));
            error->setWordWrap(true);
            atlasBodyLayout->addWidget(error);
        }

        auto *flowPanel = makePanel(QStringLiteral("COMPOSITION ROUTE / DECLARED SYSTEM ORDER"),
            atlasBodyLayout->parentWidget());
        auto *flowLayout = qobject_cast<QVBoxLayout *>(flowPanel->layout());
        QStringList flowNames;
        for (const SystemAtlasModule &module : snapshot->modules) {
            flowNames.append(QStringLiteral("%1  %2").arg(module.id, module.name));
        }
        auto *flow = new QLabel(flowNames.isEmpty()
            ? QStringLiteral("Composition manifest unavailable.")
            : flowNames.join(QStringLiteral("    →    ")), flowPanel);
        flow->setObjectName(QStringLiteral("projectLine"));
        flow->setWordWrap(true);
        flowLayout->addWidget(flow);
        atlasBodyLayout->addWidget(flowPanel);

        auto *modulePanel = makePanel(QStringLiteral("01 / SYSTEM LAYERS · CONTRACT MATURITY + LOCAL EVIDENCE"),
            atlasBodyLayout->parentWidget());
        auto *modulePanelLayout = qobject_cast<QVBoxLayout *>(modulePanel->layout());
        auto *moduleGridHost = new QWidget(modulePanel);
        auto *moduleGrid = new QGridLayout(moduleGridHost);
        moduleGrid->setContentsMargins(0, 4, 0, 0);
        moduleGrid->setSpacing(10);

        for (int index = 0; index < snapshot->modules.size(); ++index) {
            const SystemAtlasModule &module = snapshot->modules.at(index);
            int present = 0;
            QStringList missing;
            for (const SystemAtlasEvidence &entry : module.evidence) {
                if (entry.present) {
                    ++present;
                } else {
                    missing.append(entry.safePath
                        ? entry.path
                        : QStringLiteral("REJECTED PATH: %1").arg(entry.path));
                }
            }

            auto *card = makePanel(QStringLiteral("%1  /  %2").arg(module.id, module.name), moduleGridHost);
            auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
            auto *state = new QLabel(QStringLiteral("MATURITY · %1     EVIDENCE · %2/%3")
                .arg(module.maturity.isEmpty() ? QStringLiteral("UNSPECIFIED") : module.maturity.toUpper())
                .arg(present).arg(module.evidence.size()), card);
            state->setObjectName(QStringLiteral("eyebrow"));
            auto *description = new QLabel(module.responsibility, card);
            description->setObjectName(QStringLiteral("mutedText"));
            description->setWordWrap(true);
            cardLayout->addWidget(state);
            cardLayout->addWidget(description, 1);
            if (!missing.isEmpty()) {
                auto *missingLabel = new QLabel(QStringLiteral("CHECK · %1").arg(missing.join(QStringLiteral(" · "))), card);
                missingLabel->setObjectName(QStringLiteral("mutedText"));
                missingLabel->setWordWrap(true);
                cardLayout->addWidget(missingLabel);
            } else {
                auto *presentLabel = new QLabel(QStringLiteral("ALL DECLARED EVIDENCE PATHS FOUND"), card);
                presentLabel->setObjectName(QStringLiteral("mutedText"));
                cardLayout->addWidget(presentLabel);
            }
            moduleGrid->addWidget(card, index / 3, index % 3);
        }
        modulePanelLayout->addWidget(moduleGridHost);
        atlasBodyLayout->addWidget(modulePanel);

        auto *portfolioPanel = makePanel(QStringLiteral("02 / FEDERATED SOURCE PORTFOLIO · OWNERSHIP BOUNDARIES"),
            atlasBodyLayout->parentWidget());
        auto *portfolioLayout = qobject_cast<QVBoxLayout *>(portfolioPanel->layout());
        auto *portfolioSummary = new QLabel(QStringLiteral("%1 of %2 declared peer snapshots are present in this checkout. Atlas never builds or executes them.")
            .arg(peersPresent).arg(peerTotal), portfolioPanel);
        portfolioSummary->setObjectName(QStringLiteral("mutedText"));
        portfolioSummary->setWordWrap(true);
        portfolioLayout->addWidget(portfolioSummary);

        auto *peerGridHost = new QWidget(portfolioPanel);
        auto *peerGrid = new QGridLayout(peerGridHost);
        peerGrid->setContentsMargins(0, 4, 0, 0);
        peerGrid->setSpacing(8);
        for (int index = 0; index < snapshot->peers.size(); ++index) {
            const SystemAtlasPeer &peer = snapshot->peers.at(index);
            const QString shortName = peer.repository.section(QLatin1Char('/'), 1);
            const QString state = !peer.safePath ? QStringLiteral("UNSAFE PATH REJECTED")
                : (peer.materialized ? QStringLiteral("SOURCE SNAPSHOT PRESENT")
                                     : QStringLiteral("SOURCE SNAPSHOT MISSING"));
            auto *card = makePanel(shortName, peerGridHost);
            auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
            auto *stateLabel = new QLabel(state, card);
            stateLabel->setObjectName(QStringLiteral("eyebrow"));
            auto *domain = new QLabel(peer.domain, card);
            domain->setObjectName(QStringLiteral("mutedText"));
            domain->setWordWrap(true);
            auto *path = new QLabel(peer.sourcePath, card);
            path->setObjectName(QStringLiteral("mutedText"));
            path->setWordWrap(true);
            cardLayout->addWidget(stateLabel);
            cardLayout->addWidget(domain);
            cardLayout->addWidget(path);
            peerGrid->addWidget(card, index / 4, index % 4);
        }
        portfolioLayout->addWidget(peerGridHost);
        atlasBodyLayout->addWidget(portfolioPanel);

        auto *boundaryPanel = makePanel(QStringLiteral("03 / TRUST BOUNDARIES · FORBIDDEN DEPENDENCIES"),
            atlasBodyLayout->parentWidget());
        auto *boundaryLayout = qobject_cast<QVBoxLayout *>(boundaryPanel->layout());
        auto *direction = new QLabel(snapshot->dependencyDirection.isEmpty()
            ? QStringLiteral("Dependency direction contract unavailable.")
            : QStringLiteral("DECLARED DIRECTION · %1").arg(snapshot->dependencyDirection.join(QStringLiteral("  →  "))),
            boundaryPanel);
        direction->setObjectName(QStringLiteral("mutedText"));
        direction->setWordWrap(true);
        boundaryLayout->addWidget(direction);
        for (const auto &edge : snapshot->forbiddenEdges) {
            auto *rule = new QLabel(QStringLiteral("%1   ↛   %2").arg(edge.first, edge.second), boundaryPanel);
            rule->setObjectName(QStringLiteral("projectLine"));
            rule->setWordWrap(true);
            boundaryLayout->addWidget(rule);
        }
        if (snapshot->forbiddenEdges.isEmpty()) {
            auto *unavailable = new QLabel(QStringLiteral("No forbidden-edge rules were loaded."), boundaryPanel);
            unavailable->setObjectName(QStringLiteral("mutedText"));
            boundaryLayout->addWidget(unavailable);
        }
        atlasBodyLayout->addWidget(boundaryPanel);

        auto *truth = new QLabel(QStringLiteral(
            "EVIDENCE VIEW ONLY · Manifest maturity is never promoted by file presence. "
            "This map does not claim a successful build, native DAK boot, live kernel service or driver readiness."),
            atlasBodyLayout->parentWidget());
        truth->setObjectName(QStringLiteral("mutedText"));
        truth->setWordWrap(true);
        atlasBodyLayout->addWidget(truth);
    };

    connect(refresh, &QPushButton::clicked, this, renderAtlas);
    connect(copyReport, &QPushButton::clicked, this, [snapshot] {
        QApplication::clipboard()->setText(snapshot->report());
    });
    renderAtlas();
    layout->addWidget(atlasPanel);

    auto *hostPanel = makePanel(QStringLiteral("HOST TELEMETRY · NOT DAK KERNEL PROOF"), content);
    auto *hostGrid = new QGridLayout;
    hostGrid->setSpacing(10);
    const auto addFact = [hostGrid, hostPanel](int row, int column, const QString &title, const QString &value) {
        auto *panel = makePanel(title, hostPanel);
        auto *box = qobject_cast<QVBoxLayout *>(panel->layout());
        box->addWidget(makeValue(value, panel));
        hostGrid->addWidget(panel, row, column);
    };
    addFact(0, 0, QStringLiteral("OPERATING SYSTEM"), QSysInfo::prettyProductName());
    addFact(0, 1, QStringLiteral("ARCHITECTURE"), QSysInfo::currentCpuArchitecture());
    addFact(0, 2, QStringLiteral("LOGICAL CPU THREADS"), QString::number(QThread::idealThreadCount()));
    addFact(1, 0, QStringLiteral("ROOT STORAGE"), storageStatusText());
    addFact(1, 1, QStringLiteral("NETWORK"), QStringLiteral("Unknown · provider not connected"));
    addFact(1, 2, QStringLiteral("GPU / NPU"), QStringLiteral("Unknown · use native hardware panel"));
    qobject_cast<QVBoxLayout *>(hostPanel->layout())->addLayout(hostGrid);
    layout->addWidget(hostPanel);

    auto *security = makePanel(QStringLiteral("SECURITY / LOCAL DEFENCE"), content);
    auto *securityLayout = qobject_cast<QVBoxLayout *>(security->layout());
    auto *securityNote = new QLabel(
        QStringLiteral("Beelzebub выполняет проверку по запросу пользователя. Это не on-access защита: "
                       "системное перехватывание файлов и блокировка запуска пока не подключены."),
        security);
    securityNote->setWordWrap(true);
    securityNote->setObjectName(QStringLiteral("mutedText"));
    auto *openDefender = makeAction(QStringLiteral("OPEN BEELZEBUB SECURITY CENTER"), security, true);
    connect(openDefender, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("security")); });
    securityLayout->addWidget(securityNote);
    securityLayout->addWidget(openDefender);
    layout->addWidget(security);

    auto *rccPanel = makePanel(QStringLiteral("RUNTIME CAPABILITY COMPLETION / RCC"), page);
    auto *rccLayout = qobject_cast<QVBoxLayout *>(rccPanel->layout());
    auto *rccSummary = new QLabel(rccPanel);
    rccSummary->setWordWrap(true);
    rccSummary->setObjectName(QStringLiteral("mutedText"));
    auto *rccProviders = new QLabel(rccPanel);
    rccProviders->setWordWrap(true);
    rccProviders->setObjectName(QStringLiteral("mutedText"));
    auto *rccDevices = new QListWidget(rccPanel);
    rccDevices->setObjectName(QStringLiteral("rccDeviceInventory"));
    rccDevices->setMinimumHeight(112);
    rccDevices->setMaximumHeight(192);

    auto *rccControls = new QHBoxLayout;
    auto *audioEndpoint = new QComboBox(rccPanel);
    audioEndpoint->setMinimumWidth(220);
    auto *refreshRcc = makeAction(QStringLiteral("REFRESH DEVICE INVENTORY"), rccPanel);
    auto *advancedHeadphones = makeAction(QStringLiteral("ADVANCED HEADPHONE SETTINGS"), rccPanel, true);
    advancedHeadphones->setEnabled(false);
    rccControls->addWidget(audioEndpoint, 1);
    rccControls->addWidget(refreshRcc);
    rccControls->addWidget(advancedHeadphones);
    auto *rccResult = new QLabel(QStringLiteral("RCC is ready. Device controls are shown only when advertised by the host adapter."), rccPanel);
    rccResult->setWordWrap(true);
    rccResult->setObjectName(QStringLiteral("mutedText"));

    const auto refreshRccView = [this, rccSummary, rccProviders, rccDevices,
                                 audioEndpoint, advancedHeadphones, rccResult] {
        const RccInventorySnapshot &snapshot = rccService_.refresh();
        rccSummary->setText(snapshot.status);
        rccProviders->setText(snapshot.providerStatus.join(QStringLiteral("  ·  ")));
        rccDevices->clear();
        audioEndpoint->clear();

        for (const RccDeviceView &device : snapshot.devices) {
            const QString operations = device.operations.join(QStringLiteral(", "));
            const QString label = QStringLiteral("%1  [%2]  ·  %3  ·  generation %4\\n%5")
                .arg(device.name)
                .arg(device.deviceClass)
                .arg(device.provider)
                .arg(static_cast<qulonglong>(device.generation))
                .arg(operations);
            rccDevices->addItem(label);
            if (device.deviceClass == QStringLiteral("Audio") && device.bound) {
                audioEndpoint->addItem(
                    QStringLiteral("%1 (%2)").arg(device.name, device.provider),
                    device.sourceId);
            }
        }
        advancedHeadphones->setEnabled(audioEndpoint->count() > 0);
        if (audioEndpoint->count() == 0) {
            rccResult->setText(QStringLiteral("No active audio endpoint was reported by the available host adapter."));
        } else {
            rccResult->setText(QStringLiteral("Inventory refreshed. Advanced options remain unavailable unless the selected audio adapter advertises audio.endpoint.configure."));
        }
    };
    connect(refreshRcc, &QPushButton::clicked, this, refreshRccView);
    connect(advancedHeadphones, &QPushButton::clicked, this,
        [this, audioEndpoint, rccResult] {
            const QString endpointId = audioEndpoint->currentData().toString();
            const RccRequestResult result =
                rccService_.requestAdvancedHeadphoneSettings(endpointId);
            QString task;
            if (result.taskId != 0u) {
                task = QStringLiteral("Task %1 · %2. ")
                    .arg(static_cast<qulonglong>(result.taskId))
                    .arg(result.taskState);
            }
            rccResult->setText(task + result.message);
        });
    rccLayout->addWidget(rccSummary);
    rccLayout->addWidget(rccProviders);
    rccLayout->addWidget(rccDevices);
    rccLayout->addLayout(rccControls);
    rccLayout->addWidget(rccResult);
    layout->addWidget(rccPanel);
    refreshRccView();

    auto *actions = new QHBoxLayout;
    const QList<QPair<QString, QString>> panels = {
        {QStringLiteral("GPU / NPU MONITOR"), QStringLiteral("hardware-monitor")},
        {QStringLiteral("DEVICE & DRIVER"), QStringLiteral("driver-manager")},
        {QStringLiteral("GAMEPAD"), QStringLiteral("gamepad-hardware")},
        {QStringLiteral("AUDIO ROUTING"), QStringLiteral("audio-routing")},
        {QStringLiteral("LOCAL AI"), QStringLiteral("ai-inference")}
    };
    for (const auto &entry : panels) {
        auto *button = makeAction(entry.first, content);
        connect(button, &QPushButton::clicked, this, [this, id = entry.second, title = entry.first] {
            NativeApps::open(id, id, title, catalog_.rootPath(), this);
        });
        actions->addWidget(button);
    }
    layout->addLayout(actions);
    layout->addStretch(1);

    scroll->setWidget(content);
    pageLayout->addWidget(scroll);
    return page;
}

