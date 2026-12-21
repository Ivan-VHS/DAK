#include "desktop_window.hpp"
#include "native_apps.hpp"

#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QInputDevice>
#include <QScreen>
#include <QStringList>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace {
constexpr uint32_t kGridMinimumCardWidthDp = 248u;
constexpr uint32_t kGridHorizontalMarginDp = 14u;
constexpr uint32_t kGridGapDp = 16u;

QString cardStyle()
{
    return QStringLiteral(
        "QFrame#appCard { background:#141414; border:1px solid #3B3B3A; border-radius:16px; }"
        "QFrame#appCard:hover { border:1px solid #FFE600; background:#1F1F1F; }"
        "QLabel#appName { color:#FFFFFF; font-size:16px; font-weight:700; }"
        "QLabel#appState { color:#F5EED6; font-size:10px; font-weight:600; }"
        "QLabel#appDescription { color:#D4D4D4; font-size:11px; }"
        "QPushButton#launchButton { background:#FFE600; color:#0A0A0A; border:0; border-radius:9px; min-height:36px; padding:7px 14px; font-weight:700; }"
        "QPushButton#launchButton:hover { background:#E09F00; }"
        "QPushButton#launchButton:focus { border:2px solid #F7FF00; }");
}
}

DesktopWindow::DesktopWindow(ApplicationCatalog catalog, dak_global_state_store *continuumStore, QWidget *parent)
    : QMainWindow(parent), catalog_(std::move(catalog)), launcher_(catalog_.rootPath(), this), continuumStore_(continuumStore)
{
    setWindowTitle(QStringLiteral("Mora · DAK Native Desktop"));
    resize(1440, 900);
    setMinimumSize(960, 640);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background:#050505; color:#FFFFFF; font-family:'Segoe UI'; font-size:10pt; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:#141414; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:9px; padding:8px 10px; min-height:32px; selection-background-color:#FFE600; selection-color:#0A0A0A; }"
        "QComboBox::drop-down { border:0; width:28px; }"
        "QPushButton { background:#1F1F1F; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:9px; padding:8px 13px; min-height:30px; }"
        "QPushButton:hover { border-color:#FFE600; background:#2E2E2E; }"
        "QPushButton:focus { border:2px solid #F7FF00; }"
        "QScrollArea { border:0; background:transparent; }"
        "QLabel#emptyState { color:#D4D4D4; background:#141414; border:1px dashed #4A4A4A; border-radius:16px; padding:24px; font-size:13px; }"
        "QPushButton#dockButton { background:#141414; border:1px solid #3B3B3A; border-radius:10px; min-height:38px; padding:8px 14px; font-weight:600; }"
        "QPushButton#dockButton:hover { background:#1F1F1F; border-color:#FFE600; }"));
    buildUi();
}

void DesktopWindow::buildUi()
{
    auto *root = new QWidget(this);
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(28, 22, 28, 22);
    layout->setSpacing(17);

    auto *top = new QHBoxLayout;
    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK"), root);
    brand->setStyleSheet(QStringLiteral("font-size:15px; font-weight:800; letter-spacing:2px; color:#FFE600;"));
    continuumStatus_ = new QLabel(QStringLiteral("CONTINUUM / INITIALIZING"), root);
    continuumStatus_->setStyleSheet(QStringLiteral("font-size:11px; color:#D4D4D4;"));
    clock_ = new QLabel(root);
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    clock_->setStyleSheet(QStringLiteral("font-size:13px; color:#F5EED6;"));
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(continuumStatus_);
    top->addSpacing(18);
    top->addWidget(clock_);
    layout->addLayout(top);

    auto *headline = new QLabel(QStringLiteral("Ваша рабочая среда."), root);
    headline->setStyleSheet(QStringLiteral("font-size:25px; font-weight:750; color:#FFFFFF;"));
    auto *subtitle = new QLabel(QStringLiteral("Приложения, инструменты и рабочие пространства — в одном месте."), root);
    subtitle->setStyleSheet(QStringLiteral("font-size:11px; color:#D4D4D4;"));
    layout->addWidget(headline);
    layout->addWidget(subtitle);

    auto *toolbar = new QHBoxLayout;
    search_ = new QLineEdit(root);
    search_->setPlaceholderText(QStringLiteral("Найти приложение…"));
    category_ = new QComboBox(root);
    category_->addItems({QStringLiteral("Все приложения"), QStringLiteral("System"), QStringLiteral("Developer Tools"),
                         QStringLiteral("Productivity"), QStringLiteral("Multimedia"), QStringLiteral("Games"),
                         QStringLiteral("Tools"), QStringLiteral("Applications"), QStringLiteral("Utilities")});
    toolbar->addWidget(search_, 1);
    toolbar->addWidget(category_);
    layout->addLayout(toolbar);

    auto *catalogHeading = new QHBoxLayout;
    auto *catalogLabel = new QLabel(QStringLiteral("ПРИЛОЖЕНИЯ"), root);
    catalogLabel->setStyleSheet(QStringLiteral("font-size:12px; font-weight:800; letter-spacing:2px; color:#FFE600;"));
    status_ = new QLabel(root);
    status_->setStyleSheet(QStringLiteral("color:#D4D4D4;"));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    layout->addLayout(catalogHeading);

    gridScroll_ = new QScrollArea(root);
    gridScroll_->setWidgetResizable(true);
    gridScroll_->setFrameShape(QFrame::NoFrame);
    gridHost_ = new QWidget(gridScroll_);
    grid_ = new QGridLayout(gridHost_);
    grid_->setContentsMargins(4, 4, 10, 10);
    grid_->setHorizontalSpacing(16);
    grid_->setVerticalSpacing(16);
    grid_->setAlignment(Qt::AlignTop);
    emptyState_ = new QLabel(gridHost_);
    emptyState_->setObjectName(QStringLiteral("emptyState"));
    emptyState_->setAlignment(Qt::AlignCenter);
    emptyState_->setWordWrap(true);
    emptyState_->setMinimumHeight(180);
    emptyState_->hide();
    gridScroll_->setWidget(gridHost_);
    layout->addWidget(gridScroll_, 1);

    auto *dock = new QHBoxLayout;
    const auto addDockButton = [dock, root](const QString &title, const QString &id) {
        auto *button = new QPushButton(title, root);
        button->setObjectName(QStringLiteral("dockButton"));
        QObject::connect(button, &QPushButton::clicked, root, [root, id] {
            auto *window = qobject_cast<DesktopWindow *>(root->window());
            if (window) window->openApplication(id);
        });
        dock->addWidget(button);
    };
    addDockButton(QStringLiteral("Files"), QStringLiteral("files"));
    addDockButton(QStringLiteral("Notes"), QStringLiteral("notes"));
    addDockButton(QStringLiteral("Calculator"), QStringLiteral("calculator"));
    addDockButton(QStringLiteral("Settings"), QStringLiteral("setupup"));
    addDockButton(QStringLiteral("System"), QStringLiteral("sestem"));
    addDockButton(QStringLiteral("GPU / NPU"), QStringLiteral("hardware-monitor"));
    addDockButton(QStringLiteral("Drivers"), QStringLiteral("driver-manager"));
    addDockButton(QStringLiteral("Gamepad"), QStringLiteral("gamepad-hardware"));
    addDockButton(QStringLiteral("Audio"), QStringLiteral("audio-routing"));
    addDockButton(QStringLiteral("Local AI"), QStringLiteral("ai-inference"));
    dock->addStretch();
    layout->addLayout(dock);

    setCentralWidget(root);
    connect(search_, &QLineEdit::textChanged, this, &DesktopWindow::rebuildGrid);
    connect(category_, &QComboBox::currentTextChanged, this, &DesktopWindow::rebuildGrid);

    auto *fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullscreen, &QShortcut::activated, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    auto *quit = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    connect(quit, &QShortcut::activated, qApp, &QApplication::quit);
    const auto focusSearch = [this] {
        search_->setFocus(Qt::ShortcutFocusReason);
        search_->selectAll();
    };
    auto *commandPalette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(commandPalette, &QShortcut::activated, this, focusSearch);
    auto *commandPaletteSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Space), this);
    connect(commandPaletteSpace, &QShortcut::activated, this, focusSearch);
    auto *commandPaletteMeta = new QShortcut(QKeySequence(Qt::META | Qt::Key_K), this);
    connect(commandPaletteMeta, &QShortcut::activated, this, focusSearch);

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm:ss")));
        refreshContinuumContext();
    });
    timer->start(1000);
    clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm:ss")));
    refreshContinuumContext();
    rebuildGrid();
    QTimer::singleShot(0, this, [this] { updateGridColumns(); });
}


void DesktopWindow::refreshContinuumContext()
{
    if (continuumStore_ == nullptr) {
        continuumStatus_->setText(QStringLiteral("CONTINUUM / UNAVAILABLE"));
        return;
    }

    QScreen *activeScreen = screen();
    if (activeScreen == nullptr) activeScreen = QGuiApplication::primaryScreen();
    if (activeScreen == nullptr) {
        continuumStatus_->setText(QStringLiteral("DISPLAY / UNKNOWN"));
        return;
    }

    const QRect geometry = activeScreen->availableGeometry();
    const int dpi = qRound(activeScreen->logicalDotsPerInch());
    if (geometry.width() <= 0 || geometry.height() <= 0 || dpi < 40 || dpi > 1000) {
        continuumStatus_->setText(QStringLiteral("DISPLAY / INVALID MEASUREMENTS"));
        return;
    }

    bool hardwareKeyboard = false;
    bool pointingDevice = false;
    const QList<const QInputDevice *> inputDevices = QInputDevice::devices();
    for (const QInputDevice *device : inputDevices) {
        if (device == nullptr) continue;
        hardwareKeyboard = hardwareKeyboard || device->type() == QInputDevice::DeviceType::Keyboard;
        pointingDevice = pointingDevice ||
            device->type() == QInputDevice::DeviceType::Mouse ||
            device->type() == QInputDevice::DeviceType::TouchPad;
    }

    const uint64_t sourceTimestampNs =
        static_cast<uint64_t>(QDateTime::currentMSecsSinceEpoch()) * UINT64_C(1000000);
    // The desktop target has no Pytyliki-to-Continuum provider yet. Keep processor
    // fields UNKNOWN rather than publishing fabricated CPU or memory measurements.
    dak_device_context_v1 context{};
    context.struct_size = static_cast<uint32_t>(sizeof(context));
    context.status = static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE);
    context.valid_fields =
        DAK_DEVICE_FIELD_DISPLAY |
        DAK_DEVICE_FIELD_DENSITY |
        DAK_DEVICE_FIELD_KEYBOARD |
        DAK_DEVICE_FIELD_POINTER |
        DAK_DEVICE_FIELD_EXTERNAL_DISPLAY;
    context.width_px = static_cast<uint32_t>(geometry.width());
    context.height_px = static_cast<uint32_t>(geometry.height());
    context.density_dpi = static_cast<uint32_t>(dpi);
    context.hardware_keyboard = hardwareKeyboard ? 1u : 0u;
    context.pointing_device = pointingDevice ? 1u : 0u;
    context.external_display = QGuiApplication::screens().size() > 1 ? 1u : 0u;
    context.source_timestamp_ns = sourceTimestampNs;

    const dak_continuum_result published =
        dak_global_state_publish_device(continuumStore_, &context);
    if (published != DAK_CONTINUUM_OK) {
        continuumStatus_->setText(QStringLiteral("CONTINUUM / PUBLISH ERROR %1").arg(static_cast<int>(published)));
        return;
    }

    dak_global_state_view view{};
    if (dak_global_state_acquire(continuumStore_, &view) != DAK_CONTINUUM_OK) {
        continuumStatus_->setText(QStringLiteral("CONTINUUM / SNAPSHOT UNAVAILABLE"));
        return;
    }

    const dak_global_state_v1 *snapshot = view.snapshot;
    const uint32_t columns = snapshot->layout.grid_columns;
    QString nextLayout = QStringLiteral("UNKNOWN");
    switch (static_cast<dak_form_factor>(snapshot->layout.form_factor)) {
    case DAK_FORM_FACTOR_PHONE:
        nextLayout = QStringLiteral("PHONE");
        break;
    case DAK_FORM_FACTOR_TABLET:
        nextLayout = QStringLiteral("TABLET");
        break;
    case DAK_FORM_FACTOR_DESKTOP:
        nextLayout = QStringLiteral("DESKTOP");
        break;
    default:
        break;
    }

    const uint32_t nextPolicyColumns = columns >= 1u && columns <= 6u ? columns : 4u;
    const bool gridPolicyChanged = nextPolicyColumns != gridPolicyColumns_ || nextLayout != layoutLabel_;
    gridPolicyColumns_ = nextPolicyColumns;
    layoutLabel_ = nextLayout;
    QString processorSummary = QStringLiteral("CPU/MEMORY UNKNOWN");
    if (snapshot->processor.status == static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE)) {
        QStringList processorParts;
        if ((snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_LOGICAL_CPUS) != 0u) {
            processorParts.push_back(QStringLiteral("%1 logical CPUs").arg(snapshot->processor.logical_cpu_count));
        }
        if ((snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_MEMORY) != 0u) {
            const uint64_t totalMiB = snapshot->processor.memory_total_bytes / UINT64_C(1048576);
            const uint64_t availableMiB = snapshot->processor.memory_available_bytes / UINT64_C(1048576);
            processorParts.push_back(QStringLiteral("RAM %1/%2 MiB available").arg(availableMiB).arg(totalMiB));
        }
        if (!processorParts.isEmpty()) processorSummary = processorParts.join(QStringLiteral(" · "));
    }
    continuumStatus_->setText(
        QStringLiteral("CONTINUUM / %1 · K3 DEPTH %2 · %3 FPS POLICY · %4")
            .arg(layoutLabel_)
            .arg(snapshot->layout.max_expanded_k3_depth)
            .arg(snapshot->render_budget.target_frame_rate_hz)
            .arg(processorSummary));

    (void)dak_global_state_release(&view);
    if (gridPolicyChanged) updateGridColumns();
}

void DesktopWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    QTimer::singleShot(0, this, [this] { updateGridColumns(); });
}

void DesktopWindow::updateGridColumns()
{
    if (gridScroll_ == nullptr) return;
    const int width = gridScroll_->viewport()->width();
    if (width <= static_cast<int>(kGridHorizontalMarginDp)) return;

    dak_layout_policy_v1 policy{};
    policy.grid_columns = gridPolicyColumns_;
    const uint32_t logicalWidth = static_cast<uint32_t>(
        width - static_cast<int>(kGridHorizontalMarginDp));
    const uint32_t nextColumns = dak_layout_grid_columns_for_width(
        &policy, logicalWidth, kGridMinimumCardWidthDp, kGridGapDp);
    if (nextColumns == 0u || nextColumns == gridColumns_) return;

    gridColumns_ = nextColumns;
    if (grid_ != nullptr) rebuildGrid();
}

void DesktopWindow::rebuildGrid()
{
    while (QLayoutItem *item = grid_->takeAt(0)) {
        QWidget *widget = item->widget();
        if (widget != nullptr && widget != emptyState_) widget->deleteLater();
        if (widget == emptyState_) widget->hide();
        delete item;
    }
    const QString query = search_->text().trimmed().toCaseFolded();
    const QString selectedCategory = category_->currentText();
    int visible = 0;
    int index = 0;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (selectedCategory != QStringLiteral("Все приложения") && application.category != selectedCategory) continue;
        if (!query.isEmpty() && !application.name.toCaseFolded().contains(query)
            && !application.id.toCaseFolded().contains(query)
            && !application.description.toCaseFolded().contains(query)) continue;

        auto *card = new QFrame(gridHost_);
        card->setObjectName(QStringLiteral("appCard"));
        card->setStyleSheet(cardStyle());
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 16, 18, 16);
        cardLayout->setSpacing(9);
        auto *name = new QLabel(application.name, card);
        name->setObjectName(QStringLiteral("appName"));
        name->setWordWrap(true);
        auto *state = new QLabel(statusText(application), card);
        state->setObjectName(QStringLiteral("appState"));
        state->setWordWrap(true);
        auto *description = new QLabel(application.description, card);
        description->setObjectName(QStringLiteral("appDescription"));
        description->setWordWrap(true);
        description->setMinimumHeight(38);
        description->setMaximumHeight(52);
        auto *button = new QPushButton(application.launchable ? QStringLiteral("Открыть") : QStringLiteral("Подробнее"), card);
        button->setObjectName(QStringLiteral("launchButton"));
        button->setMinimumHeight(40);
        cardLayout->addWidget(name);
        cardLayout->addWidget(state);
        cardLayout->addWidget(description, 1);
        cardLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = application.id] { openApplication(id); });
        grid_->addWidget(card, index / static_cast<int>(gridColumns_), index % static_cast<int>(gridColumns_));
        ++index;
        ++visible;
    }
    if (visible == 0 && emptyState_ != nullptr) {
        emptyState_->setText(query.isEmpty()
            ? QStringLiteral("В этой категории пока нет приложений.")
            : QStringLiteral("Ничего не найдено. Измените запрос или выберите другую категорию."));
        grid_->addWidget(emptyState_, 0, 0, 1, static_cast<int>(gridColumns_));
        emptyState_->show();
    }

    for (int column = 0; column < 6; ++column) {
        grid_->setColumnStretch(column, 0);
    }
    for (uint32_t column = 0u; column < gridColumns_; ++column) {
        grid_->setColumnStretch(static_cast<int>(column), 1);
    }
    status_->setText(QStringLiteral("%1 приложений · %2 нативных модулей · %3 подключаемых процессов · %4 колонки")
        .arg(visible).arg(catalog_.nativeCount()).arg(catalog_.launchableCount()).arg(gridColumns_));
}

QString DesktopWindow::statusText(const ApplicationInfo &application) const
{
    if (!application.nativeAction.isEmpty()) return QStringLiteral("NATIVE · встроенный модуль");
    if (application.launchable) return QStringLiteral("READY · подключённый процесс");
    return QStringLiteral("NOT PORTED · спецификация / прототип");
}

void DesktopWindow::openApplication(const QString &id)
{
    const ApplicationInfo *application = catalog_.find(id);
    if (!application) return;
    if (!application->nativeAction.isEmpty()) {
        NativeApps::open(application->nativeAction, application->id, application->name, this);
        return;
    }
    if (application->launchable) {
        launchProcess(*application);
        return;
    }
    showApplicationInfo(*application);
}

void DesktopWindow::launchProcess(const ApplicationInfo &application)
{
    QString error;
    QProcess *process = launcher_.start(application, &error);
    if (!process) {
        QMessageBox::warning(this, QStringLiteral("DAK · %1").arg(application.name), error);
        return;
    }

    bool guiProcess = application.id == QStringLiteral("ventusample-workbench")
        || application.id == QStringLiteral("oplague-workbench");
#ifdef Q_OS_WIN
    guiProcess = guiProcess || application.id == QStringLiteral("pytyliki-workbench");
#endif
    if (guiProcess) {
        status_->setText(QStringLiteral("%1 запущено как отдельное native-приложение.").arg(application.name));
        connect(process, &QProcess::finished, this, [this, name = application.name](int, QProcess::ExitStatus) {
            status_->setText(QStringLiteral("%1 закрыто.").arg(name));
        });
        connect(process, &QProcess::errorOccurred, this, [this, process, name = application.name](QProcess::ProcessError) {
            if (process->state() == QProcess::NotRunning)
                QMessageBox::warning(this, QStringLiteral("DAK"), QStringLiteral("%1: %2").arg(name, process->errorString()));
        });
    } else {
        showProcessOutput(application, process);
    }
}

void DesktopWindow::showProcessOutput(const ApplicationInfo &application, QProcess *process)
{
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("%1 · Native process").arg(application.name));
    dialog->resize(760, 520);
    auto *layout = new QVBoxLayout(dialog);
    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setPlaceholderText(QStringLiteral("Ожидание вывода процесса…"));
    auto *close = new QPushButton(QStringLiteral("Закрыть окно вывода"), dialog);
    layout->addWidget(output, 1);
    layout->addWidget(close);
    connect(process, &QProcess::readyReadStandardOutput, dialog, [process, output] {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(QString::fromLocal8Bit(process->readAllStandardOutput()));
    });
    connect(process, &QProcess::finished, dialog, [process, output](int code, QProcess::ExitStatus) {
        output->appendPlainText(QStringLiteral("\n[process finished: %1]").arg(code));
        process->deleteLater();
    });
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    dialog->show();
}

void DesktopWindow::showApplicationInfo(const ApplicationInfo &application)
{
    QMessageBox::information(this, application.name,
        QStringLiteral("%1\n\nКатегория: %2\nID: %3\nСостояние: native-порт ещё не реализован.\n\nЭто историческая запись приложения. Её браузерный прототип не считается нативной программой, поэтому кнопка запуска отключена до появления настоящей реализации.")
            .arg(application.description, application.category, application.id));
}
