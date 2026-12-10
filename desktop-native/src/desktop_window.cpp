#include "desktop_window.hpp"
#include "native_apps.hpp"
#include "mora_layout_contract.h"

#include <QApplication>
#include <QAbstractButton>
#include <QButtonGroup>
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
#include <QSignalBlocker>
#include <QScrollArea>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QWidget>

namespace {
QString cardStyle()
{
    return QStringLiteral(
        "QFrame#appCard { background:#141414; border:1px solid #4A4A4A; border-radius:12px; }"
        "QFrame#appCard:hover { border:1px solid #FFE600; background:#1F1F1F; }"
        "QLabel#appName { color:#FFFFFF; font-size:15px; font-weight:700; }"
        "QLabel#appState { color:#D4D4D4; font-size:11px; }"
        "QPushButton#launchButton { background:#FFE600; color:#0A0A0A; border:0; border-radius:8px; padding:8px 14px; font-weight:700; }");
}

bool applicationBelongsToWorkspace(const ApplicationInfo &application, const QString &workspaceId)
{
    const QString category = application.category.toCaseFolded();
    const QString id = application.id.toCaseFolded();

    if (workspaceId == QStringLiteral("home")) return true;
    if (workspaceId == QStringLiteral("studio")) {
        return category == QStringLiteral("productivity")
            || category == QStringLiteral("multimedia")
            || category == QStringLiteral("developer tools")
            || id.contains(QStringLiteral("reaper"))
            || id.contains(QStringLiteral("pytyliki"))
            || id.contains(QStringLiteral("oplague"))
            || id.contains(QStringLiteral("ventusample"));
    }
    if (workspaceId == QStringLiteral("play")) {
        return category == QStringLiteral("games")
            || id.contains(QStringLiteral("illidia"))
            || id.contains(QStringLiteral("game"));
    }
    if (workspaceId == QStringLiteral("system")) {
        return category == QStringLiteral("system")
            || category == QStringLiteral("tools")
            || category == QStringLiteral("utilities")
            || id.contains(QStringLiteral("security"))
            || id.contains(QStringLiteral("hardware"))
            || id.contains(QStringLiteral("driver"))
            || id.contains(QStringLiteral("settings"));
    }
    return false;
}
}

DesktopWindow::DesktopWindow(ApplicationCatalog catalog, dak_global_state_store *continuumStore, QWidget *parent)
    : QMainWindow(parent), catalog_(std::move(catalog)), launcher_(catalog_.rootPath(), this), continuumStore_(continuumStore)
{
    setWindowTitle(QStringLiteral("Mora · DAK Native Desktop"));
    resize(1440, 900);
    setMinimumSize(720, 520);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background:#050505; color:#FFFFFF; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:#141414; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:8px; padding:8px; }"
        "QPushButton { background:#1F1F1F; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:8px; padding:8px 12px; }"
        "QPushButton:hover { border-color:#FFE600; }"
        "QPushButton:checked { background:#2B2400; color:#FFE600; border-color:#FFE600; }"
        "QScrollArea { border:0; }"));
    buildUi();
}

void DesktopWindow::buildUi()
{
    auto *root = new QWidget(this);
    rootLayout_ = new QVBoxLayout(root);
    rootLayout_->setContentsMargins(32, 24, 32, 20);
    rootLayout_->setSpacing(18);

    auto *top = new QHBoxLayout;
    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK CONTINUUM"), root);
    brand->setStyleSheet(QStringLiteral("font-size:17px; font-weight:800; color:#FFE600;"));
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
    focusButton_ = new QPushButton(QStringLiteral("Фокус"), root);
    focusButton_->setCheckable(true);
    focusButton_->setMinimumSize(92, 44);
    top->addSpacing(12);
    top->addWidget(focusButton_);
    rootLayout_->addLayout(top);

    headline_ = new QLabel(QStringLiteral("СПОКОЙНОЕ РАБОЧЕЕ ПРОСТРАНСТВО"), root);
    headline_->setStyleSheet(QStringLiteral("font-size:10px; font-weight:800; letter-spacing:2px; color:#F5EED6;"));
    subtitle_ = new QLabel(QStringLiteral("Чистая рабочая поверхность · локальные пространства · быстрый доступ к инструментам"), root);
    subtitle_->setStyleSheet(QStringLiteral("color:#D4D4D4;"));
    rootLayout_->addWidget(headline_);
    rootLayout_->addWidget(subtitle_);

    workspaceBar_ = new QWidget(root);
    auto *workspaceLayout = new QHBoxLayout(workspaceBar_);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(8);
    workspaceGroup_ = new QButtonGroup(this);
    workspaceGroup_->setExclusive(true);
    const QList<QPair<QString, QString>> workspaces{
        {QStringLiteral("Главная"), QStringLiteral("home")},
        {QStringLiteral("Студия"), QStringLiteral("studio")},
        {QStringLiteral("Игры"), QStringLiteral("play")},
        {QStringLiteral("Система"), QStringLiteral("system")}
    };
    for (const auto &entry : workspaces) {
        auto *button = new QPushButton(entry.first, workspaceBar_);
        button->setCheckable(true);
        button->setMinimumHeight(44);
        button->setProperty("workspaceId", entry.second);
        workspaceGroup_->addButton(button);
        workspaceLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = entry.second] {
            setWorkspace(id);
        });
        if (entry.second == activeWorkspace_) button->setChecked(true);
    }
    workspaceLayout->addStretch();
    rootLayout_->addWidget(workspaceBar_);

    auto *toolbar = new QHBoxLayout;
    search_ = new QLineEdit(root);
    search_->setPlaceholderText(QStringLiteral("Найти приложение…"));
    search_->setMinimumHeight(44);
    category_ = new QComboBox(root);
    category_->setMinimumHeight(44);
    category_->addItems({QStringLiteral("Все приложения"), QStringLiteral("System"), QStringLiteral("Developer Tools"),
                         QStringLiteral("Productivity"), QStringLiteral("Multimedia"), QStringLiteral("Games"),
                         QStringLiteral("Tools"), QStringLiteral("Applications"), QStringLiteral("Utilities")});
    toolbar->addWidget(search_, 1);
    toolbar->addWidget(category_);
    rootLayout_->addLayout(toolbar);

    auto *catalogHeading = new QHBoxLayout;
    auto *catalogLabel = new QLabel(QStringLiteral("ПРИЛОЖЕНИЯ"), root);
    catalogLabel->setStyleSheet(QStringLiteral("font-size:12px; font-weight:800; letter-spacing:2px; color:#FFE600;"));
    status_ = new QLabel(root);
    status_->setStyleSheet(QStringLiteral("color:#D4D4D4;"));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    rootLayout_->addLayout(catalogHeading);

    auto *content = new QHBoxLayout;
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(18);

    auto *scroll = new QScrollArea(root);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    gridHost_ = new QWidget(scroll);
    grid_ = new QGridLayout(gridHost_);
    grid_->setContentsMargins(2, 2, 8, 8);
    grid_->setHorizontalSpacing(18);
    grid_->setVerticalSpacing(18);
    scroll->setWidget(gridHost_);
    content->addWidget(scroll, 1);

    auto *contextCard = new QFrame(root);
    contextCard->setObjectName(QStringLiteral("contextRail"));
    contextCard->setMinimumWidth(210);
    contextCard->setMaximumWidth(260);
    contextCard->setStyleSheet(QStringLiteral(
        "QFrame#contextRail { background:#111111; border:1px solid #343434; border-radius:12px; }"
        "QLabel { background:transparent; border:0; }"));
    auto *contextLayout = new QVBoxLayout(contextCard);
    contextLayout->setContentsMargins(16, 16, 16, 16);
    contextLayout->setSpacing(10);
    contextTitle_ = new QLabel(QStringLiteral("Главная"), contextCard);
    contextTitle_->setStyleSheet(QStringLiteral("font-size:16px; font-weight:700; color:#FFFFFF;"));
    contextSummary_ = new QLabel(contextCard);
    contextSummary_->setWordWrap(true);
    contextSummary_->setStyleSheet(QStringLiteral("font-size:11px; color:#FFE600;"));
    contextBody_ = new QLabel(contextCard);
    contextBody_->setWordWrap(true);
    contextBody_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    contextBody_->setStyleSheet(QStringLiteral("font-size:12px; color:#D4D4D4;"));
    contextLayout->addWidget(contextTitle_);
    contextLayout->addWidget(contextSummary_);
    contextLayout->addWidget(contextBody_, 1);
    contextPanel_ = contextCard;
    content->addWidget(contextPanel_);
    rootLayout_->addLayout(content, 1);

    auto *dockScroll = new QScrollArea(root);
    dockScroll->setWidgetResizable(true);
    dockScroll->setFrameShape(QFrame::NoFrame);
    dockScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    dockScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    dockHost_ = new QWidget(dockScroll);
    auto *dock = new QHBoxLayout(dockHost_);
    dock->setContentsMargins(6, 4, 6, 4);
    dock->setSpacing(8);
    const auto addDockButton = [dock, root, this](const QString &title, const QString &id) {
        auto *button = new QPushButton(title, dockHost_);
        button->setMinimumSize(88, 44);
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
    addDockButton(QStringLiteral("Sestem"), QStringLiteral("sestem"));
    dock->addStretch();
    dockScroll->setWidget(dockHost_);
    dockScroll->setMinimumHeight(58);
    dockScroll->setMaximumHeight(66);
    rootLayout_->addWidget(dockScroll);

    setCentralWidget(root);
    connect(search_, &QLineEdit::textChanged, this, &DesktopWindow::rebuildGrid);
    connect(category_, &QComboBox::currentTextChanged, this, &DesktopWindow::rebuildGrid);
    connect(focusButton_, &QPushButton::toggled, this, &DesktopWindow::setFocusMode);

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

    const QList<QPair<int, QString>> workspaceShortcuts{
        {Qt::Key_1, QStringLiteral("home")},
        {Qt::Key_2, QStringLiteral("studio")},
        {Qt::Key_3, QStringLiteral("play")},
        {Qt::Key_4, QStringLiteral("system")}
    };
    for (const auto &entry : workspaceShortcuts) {
        auto *shortcut = new QShortcut(QKeySequence(Qt::ALT | entry.first), this);
        connect(shortcut, &QShortcut::activated, this, [this, id = entry.second] {
            setWorkspace(id);
        });
    }
    auto *focusShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), this);
    connect(focusShortcut, &QShortcut::activated, this, [this] {
        setFocusMode(!focusMode_);
    });
    auto *escapeFocus = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escapeFocus, &QShortcut::activated, this, [this] {
        if (focusMode_) setFocusMode(false);
    });

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm:ss")));
        refreshContinuumContext();
    });
    timer->start(1000);
    clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm:ss")));
    refreshContinuumContext();
    applyLayoutProfile();
    setWorkspace(QStringLiteral("home"));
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

    continuumGridColumns_ = columns >= 1u && columns <= 6u ? columns : 4u;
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
        QStringLiteral("CONTINUUM / %1 · %2 · K3 DEPTH %3 · %4 FPS POLICY · %5")
            .arg(layoutLabel_)
            .arg(layoutProfileLabel_)
            .arg(snapshot->layout.max_expanded_k3_depth)
            .arg(snapshot->render_budget.target_frame_rate_hz)
            .arg(processorSummary));

    (void)dak_global_state_release(&view);
    applyLayoutProfile();
}

void DesktopWindow::rebuildGrid()
{
    while (QLayoutItem *item = grid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }
    const QString query = search_->text().trimmed().toCaseFolded();
    const QString selectedCategory = category_->currentText();
    int visible = 0;
    int index = 0;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (!applicationBelongsToWorkspace(application, activeWorkspace_)) continue;
        if (selectedCategory != QStringLiteral("Все приложения") && application.category != selectedCategory) continue;
        if (!query.isEmpty() && !application.name.toCaseFolded().contains(query)
            && !application.id.toCaseFolded().contains(query)
            && !application.description.toCaseFolded().contains(query)) continue;

        auto *card = new QFrame(gridHost_);
        card->setObjectName(QStringLiteral("appCard"));
        card->setStyleSheet(cardStyle());
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(14, 12, 14, 12);
        auto *name = new QLabel(application.name, card);
        name->setObjectName(QStringLiteral("appName"));
        auto *state = new QLabel(statusText(application), card);
        state->setObjectName(QStringLiteral("appState"));
        state->setWordWrap(true);
        auto *description = new QLabel(application.description, card);
        description->setStyleSheet(QStringLiteral("color:#D4D4D4;"));
        description->setWordWrap(true);
        description->setMaximumHeight(42);
        auto *button = new QPushButton(application.launchable ? QStringLiteral("Открыть") : QStringLiteral("Подробнее"), card);
        button->setObjectName(QStringLiteral("launchButton"));
        button->setMinimumHeight(44);
        cardLayout->addWidget(name);
        cardLayout->addWidget(state);
        cardLayout->addWidget(description, 1);
        cardLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = application.id] { openApplication(id); });
        grid_->addWidget(card, index / static_cast<int>(gridColumns_), index % static_cast<int>(gridColumns_));
        ++index;
        ++visible;
    }
    status_->setText(QStringLiteral("%1 приложений · %2 нативных модулей · %3 подключаемых процессов · %4 columns")
        .arg(visible).arg(catalog_.nativeCount()).arg(catalog_.launchableCount()).arg(gridColumns_));
    updateWorkspaceSummary(visible);
}


void DesktopWindow::applyLayoutProfile()
{
    if (rootLayout_ == nullptr || grid_ == nullptr) return;

    const int logicalWidth = width();
    const int logicalHeight = height();
    if (logicalWidth < static_cast<int>(DAK_MORA_LAYOUT_MIN_WIDTH_PX)
        || logicalHeight < static_cast<int>(DAK_MORA_LAYOUT_MIN_HEIGHT_PX)) {
        return;
    }

    int scaleMilli = qRound(devicePixelRatioF() * 1000.0);
    if (scaleMilli < 750 || scaleMilli > 4000) scaleMilli = 1000;

    dak_mora_layout_profile_v1 profile{};
    const dak_mora_layout_result result = dak_mora_layout_resolve_v1(
        static_cast<uint32_t>(logicalWidth),
        static_cast<uint32_t>(logicalHeight),
        static_cast<uint32_t>(scaleMilli),
        accessibilityScaleMilli_,
        &profile);
    if (result != DAK_MORA_LAYOUT_OK) return;

    const uint32_t nextColumns = qMax(
        UINT32_C(1), qMin(continuumGridColumns_, profile.app_columns));
    const bool columnsChanged = nextColumns != gridColumns_;
    gridColumns_ = nextColumns;
    contextRailAvailable_ = profile.show_context_rail != 0u;

    rootLayout_->setContentsMargins(
        static_cast<int>(profile.safe_margin_px),
        static_cast<int>(profile.safe_margin_px * 3u / 4u),
        static_cast<int>(profile.safe_margin_px),
        static_cast<int>(profile.safe_margin_px / 2u));
    rootLayout_->setSpacing(static_cast<int>(profile.gap_px));
    grid_->setHorizontalSpacing(static_cast<int>(profile.gap_px));
    grid_->setVerticalSpacing(static_cast<int>(profile.gap_px));

    switch (static_cast<dak_mora_layout_class>(profile.layout_class)) {
    case DAK_MORA_LAYOUT_COMPACT:
        layoutProfileLabel_ = QStringLiteral("COMPACT");
        break;
    case DAK_MORA_LAYOUT_MEDIUM:
        layoutProfileLabel_ = QStringLiteral("MEDIUM");
        break;
    case DAK_MORA_LAYOUT_WIDE:
        layoutProfileLabel_ = QStringLiteral("WIDE");
        break;
    case DAK_MORA_LAYOUT_ULTRAWIDE:
        layoutProfileLabel_ = QStringLiteral("ULTRAWIDE");
        break;
    default:
        layoutProfileLabel_ = QStringLiteral("UNKNOWN");
        break;
    }

    if (contextPanel_ != nullptr) {
        contextPanel_->setVisible(contextRailAvailable_ && !focusMode_);
    }
    if (dockHost_ != nullptr && dockHost_->layout() != nullptr) {
        dockHost_->layout()->setSpacing(
            profile.dock_mode == DAK_MORA_DOCK_SCROLL ? 6 : 8);
    }
    if (columnsChanged) rebuildGrid();
}

void DesktopWindow::setWorkspace(const QString &workspaceId)
{
    if (workspaceId != QStringLiteral("home")
        && workspaceId != QStringLiteral("studio")
        && workspaceId != QStringLiteral("play")
        && workspaceId != QStringLiteral("system")) {
        return;
    }

    activeWorkspace_ = workspaceId;
    if (workspaceGroup_ != nullptr) {
        for (QAbstractButton *button : workspaceGroup_->buttons()) {
            if (button->property("workspaceId").toString() == workspaceId) {
                button->setChecked(true);
                break;
            }
        }
    }
    rebuildGrid();
}

void DesktopWindow::setFocusMode(bool enabled)
{
    focusMode_ = enabled;
    if (focusButton_ != nullptr) {
        const QSignalBlocker blocker(focusButton_);
        focusButton_->setChecked(enabled);
        focusButton_->setText(enabled
            ? QStringLiteral("Выйти из фокуса")
            : QStringLiteral("Фокус"));
        focusButton_->setMinimumWidth(enabled ? 144 : 92);
    }
    if (headline_ != nullptr) headline_->setVisible(!enabled);
    if (subtitle_ != nullptr) subtitle_->setVisible(!enabled);
    if (workspaceBar_ != nullptr) workspaceBar_->setVisible(!enabled);
    if (contextPanel_ != nullptr) {
        contextPanel_->setVisible(!enabled && contextRailAvailable_);
    }
}

void DesktopWindow::updateWorkspaceSummary(int visibleApplications)
{
    if (contextTitle_ == nullptr || contextSummary_ == nullptr || contextBody_ == nullptr) return;

    QString title = QStringLiteral("Главная");
    QString description = QStringLiteral(
        "Все приложения и инструменты собраны в одном каталоге. Поиск и запуск выполняются локально.");
    if (activeWorkspace_ == QStringLiteral("studio")) {
        title = QStringLiteral("Студия");
        description = QStringLiteral(
            "Инструменты разработки, проектной работы и мультимедиа. Состав определяется каталогом DAK.");
    } else if (activeWorkspace_ == QStringLiteral("play")) {
        title = QStringLiteral("Игры");
        description = QStringLiteral(
            "Игровые приложения и связанные инструменты. Здесь отображаются зарегистрированные элементы каталога.");
    } else if (activeWorkspace_ == QStringLiteral("system")) {
        title = QStringLiteral("Система");
        description = QStringLiteral(
            "Системные инструменты, диагностика и утилиты. Пространство не выдаёт приложениям дополнительные полномочия.");
    }

    int available = 0;
    int nativeRoutes = 0;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (!applicationBelongsToWorkspace(application, activeWorkspace_)) continue;
        ++available;
        if (!application.nativeAction.isEmpty() || application.launchable) ++nativeRoutes;
    }

    contextTitle_->setText(title);
    contextSummary_->setText(
        QStringLiteral("%1 в пространстве · %2 показано").arg(available).arg(visibleApplications));
    contextBody_->setText(description + QStringLiteral(
        "\n\n%1 элементов имеют зарегистрированный нативный маршрут или безопасный запуск. "
        "Фактическая доступность проверяется каталогом и launcher перед действием.").arg(nativeRoutes));
}

void DesktopWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    applyLayoutProfile();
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
