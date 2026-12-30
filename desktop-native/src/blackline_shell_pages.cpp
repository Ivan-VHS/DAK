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
    auto *pulse = makeAction(QStringLiteral("LIVE PULSE"), hero);
    connect(pulse, &QPushButton::clicked, this, [this] { navigateTo(10); });
    heroRow->addWidget(pulse);
    heroLayout->addLayout(heroRow);
    homeActivitySummary_ = new QLabel(QStringLiteral("LIVE PULSE · WAITING FOR HOST TASKS"), hero);
    homeActivitySummary_->setObjectName(QStringLiteral("mutedText"));
    heroLayout->addWidget(homeActivitySummary_);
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
    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(10);
    layout->addWidget(makeEyebrow(QStringLiteral("05 // SYSTEM OBSERVATORY"), page));
    layout->addWidget(makeHeading(QStringLiteral("DAK SYSTEM PULSE / LIVE READINESS"), page));

    auto *summaryRow = new QHBoxLayout;
    systemPulseSummary_ = new QLabel(QStringLiteral("COLLECTING LOCAL SIGNALS…"), page);
    systemPulseSummary_->setObjectName(QStringLiteral("systemPulseSummary"));
    systemPulseSummary_->setWordWrap(true);
    systemPulseSummary_->setStyleSheet(QStringLiteral(
        "font-size:11px;font-weight:800;letter-spacing:1px;color:#FFE600;"));
    systemPulseUpdated_ = new QLabel(QStringLiteral("NOT SAMPLED"), page);
    systemPulseUpdated_->setObjectName(QStringLiteral("mutedText"));
    auto *refresh = makeAction(QStringLiteral("REFRESH SNAPSHOT"), page, true);
    connect(refresh, &QPushButton::clicked, this, [this] { refreshSystemFacts(); });
    summaryRow->addWidget(systemPulseSummary_, 1);
    summaryRow->addWidget(systemPulseUpdated_);
    summaryRow->addWidget(refresh);
    layout->addLayout(summaryRow);

    auto *gridHost = new QWidget(page);
    auto *grid = new QGridLayout(gridHost);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);

    const auto addSignal = [grid, gridHost](
        int row, int column, const QString &title, const QString &value,
        const QString &detail, QLabel **stateOutput, QLabel **valueOutput) {
        auto *panel = makePanel(title, gridHost);
        auto *box = qobject_cast<QVBoxLayout *>(panel->layout());
        auto *state = new QLabel(QStringLiteral("UNKNOWN"), panel);
        state->setObjectName(QStringLiteral("eyebrow"));
        auto *mainValue = makeValue(value, panel);
        mainValue->setWordWrap(true);
        mainValue->setMinimumHeight(30);
        auto *description = new QLabel(detail, panel);
        description->setObjectName(QStringLiteral("mutedText"));
        description->setWordWrap(true);
        box->addWidget(state);
        box->addWidget(mainValue);
        box->addWidget(description, 1);
        grid->addWidget(panel, row, column);
        if (stateOutput != nullptr) *stateOutput = state;
        if (valueOutput != nullptr) *valueOutput = mainValue;
    };

    addSignal(0, 0, QStringLiteral("DESKTOP SESSION"),
        QStringLiteral("MORA HOST SHELL"),
        QStringLiteral("Qt 6 desktop process is running on the host. This is not a kernel-launched DAK session."),
        &sessionState_, nullptr);
    addSignal(0, 1, QStringLiteral("BOOT + KERNEL"),
        QStringLiteral("KERNEL SESSION NOT ATTACHED"),
        QStringLiteral("Boot and kernel bring-up are tracked separately; this desktop process does not claim a native kernel boot."),
        &kernelState_, nullptr);
    addSignal(0, 2, QStringLiteral("APPLICATION SURFACE"),
        QStringLiteral("Reading validated catalogue…"),
        QStringLiteral("Inventory is split into native actions, launchable processes and catalogue-only entries."),
        &applicationState_, &applicationInventory_);
    addSignal(1, 0, QStringLiteral("CONTINUUM STATE"),
        QStringLiteral("Checking shared state store…"),
        QStringLiteral("A host-side store does not imply that a kernel desktop provider is attached."),
        &continuumState_, &continuumValue_);

    auto *storagePanel = makePanel(QStringLiteral("ROOT STORAGE"), gridHost);
    auto *storageLayout = qobject_cast<QVBoxLayout *>(storagePanel->layout());
    storageState_ = new QLabel(QStringLiteral("UNKNOWN"), storagePanel);
    storageState_->setObjectName(QStringLiteral("eyebrow"));
    storageValue_ = makeValue(QStringLiteral("Storage provider not sampled"), storagePanel);
    storageValue_->setWordWrap(true);
    storageProgress_ = new QProgressBar(storagePanel);
    storageProgress_->setRange(0, 100);
    storageProgress_->setValue(0);
    storageProgress_->setTextVisible(false);
    storageProgress_->setFixedHeight(8);
    storageProgress_->setStyleSheet(QStringLiteral(
        "QProgressBar { background:#242424; border:0; border-radius:4px; }"
        "QProgressBar::chunk { background:#FFD400; border-radius:4px; }"));
    auto *storageDetail = new QLabel(
        QStringLiteral("Host root-volume capacity. At or below 10% free is marked LIMITED."),
        storagePanel);
    storageDetail->setObjectName(QStringLiteral("mutedText"));
    storageDetail->setWordWrap(true);
    storageLayout->addWidget(storageState_);
    storageLayout->addWidget(storageValue_);
    storageLayout->addWidget(storageProgress_);
    storageLayout->addWidget(storageDetail, 1);
    grid->addWidget(storagePanel, 1, 1);

    addSignal(1, 2, QStringLiteral("NETWORK TELEMETRY"),
        QStringLiteral("NO PROVIDER CONNECTED"),
        QStringLiteral("No live connectivity or bandwidth provider is currently attached to this overview."),
        &networkState_, nullptr);
    addSignal(2, 0, QStringLiteral("GPU / NPU PROVIDERS"),
        QStringLiteral("LIVE SAMPLE NOT ATTACHED"),
        QStringLiteral("Use the native hardware monitor for host-supported adapter counters. Unknown is not treated as healthy."),
        &computeState_, nullptr);
    addSignal(2, 1, QStringLiteral("REAL-TIME SECURITY"),
        QStringLiteral("ON-DEMAND SCAN ONLY"),
        QStringLiteral("Real-time file interception and launch blocking are not connected in this desktop session."),
        &securityState_, nullptr);
    addSignal(2, 2, QStringLiteral("SYSTEM BOUNDARY"),
        QStringLiteral("HOST ≠ KERNEL"),
        QStringLiteral("Every value on this page is scoped to the active host adapter unless a dedicated provider says otherwise."),
        nullptr, nullptr);

    for (int column = 0; column < 3; ++column) grid->setColumnStretch(column, 1);
    layout->addWidget(gridHost, 1);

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

    auto *note = new QLabel(
        QStringLiteral("UNKNOWN and UNAVAILABLE stay visible. No readiness percentage is calculated from missing telemetry."),
        page);
    note->setObjectName(QStringLiteral("mutedText"));
    note->setWordWrap(true);
    layout->addWidget(note);
    return page;
}

