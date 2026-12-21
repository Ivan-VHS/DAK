#include "desktop_window.hpp"
#include "native_apps.hpp"
#include "dak_desktop_motion.h"

#include <algorithm>
#include <QApplication>
#include <QAbstractAnimation>
#include <QComboBox>
#include <QCheckBox>
#include <QSignalBlocker>
#include <QDateTime>
#include <QDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QSettings>
#include <QInputDevice>
#include <QScreen>
#include <QStringList>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QScrollArea>
#include <QStyle>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QWidget>

namespace {
uint32_t desktopMotionFlags()
{
    const QSettings settings;
    const QString reducedOverride = qEnvironmentVariable("UI_REDUCED_MOTION").trimmed().toLower();
    const QString ecoOverride = qEnvironmentVariable("DAK_ECO_VISUALS").trimmed().toLower();
    const bool reduced = settings.value(QStringLiteral("ui/reduceMotion"), false).toBool()
        || reducedOverride == QStringLiteral("1")
        || reducedOverride == QStringLiteral("true")
        || reducedOverride == QStringLiteral("yes")
        || reducedOverride == QStringLiteral("on");
    const bool eco = settings.value(QStringLiteral("ui/ecoVisuals"), false).toBool()
        || ecoOverride == QStringLiteral("1")
        || ecoOverride == QStringLiteral("true")
        || ecoOverride == QStringLiteral("yes")
        || ecoOverride == QStringLiteral("on");
    return (reduced ? DAK_DESKTOP_MOTION_REDUCED : 0u)
        | (eco ? DAK_DESKTOP_MOTION_ECO : 0u);
}

QString cardStyle()
{
    const dak_desktop_palette *palette = dak_desktop_default_palette();
    return QStringLiteral(
        "QFrame#appCard { background:#141414; border:1px solid #343434; border-radius:14px; }"
        "QFrame#appCard:hover { border:1px solid #FFE600; background:#1B1B1B; }"
        "QLabel#appName { color:#FFFFFF; font-size:15px; font-weight:700; }"
        "QLabel#appState { color:#A6A6A6; font-size:10px; letter-spacing:1px; }"
        "QPushButton#launchButton { background:#FFE600; color:#0A0A0A; border:0; border-radius:9px; padding:10px 16px; min-height:22px; font-weight:700; }"
        "QPushButton#launchButton:hover { background:#F5D000; }"
        "QPushButton#launchButton:focus { border:2px solid #FFFFFF; }");
}

QFrame *makeMetricCard(const QString &value, const QString &caption, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("metricCard"));
    card->setMinimumWidth(112);
    card->setStyleSheet(QStringLiteral(
        "QFrame#metricCard { background:#101010; border:1px solid #343434; border-radius:12px; }"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(13, 11, 13, 11);
    layout->setSpacing(3);

    auto *number = new QLabel(value, card);
    number->setStyleSheet(QStringLiteral("font-size:22px; font-weight:800; color:#FFE600;"));
    number->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *label = new QLabel(caption.toUpper(), card);
    label->setWordWrap(true);
    label->setStyleSheet(QStringLiteral("font-size:9px; font-weight:700; color:#A6A6A6; letter-spacing:1px;"));
    layout->addWidget(number);
    layout->addWidget(label);
    return card;
}
}

DesktopWindow::DesktopWindow(ApplicationCatalog catalog, dak_global_state_store *continuumStore, QWidget *parent)
    : QMainWindow(parent), catalog_(std::move(catalog)), launcher_(catalog_.rootPath(), this), continuumStore_(continuumStore)
{
    accentColor_ = configuredAccent();
    setWindowTitle(QStringLiteral("Mora · DAK Native Desktop"));
    resize(1440, 900);
    setMinimumSize(960, 640);
    const dak_desktop_palette *palette = dak_desktop_default_palette();
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background:#050505; color:#FFFFFF; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:#141414; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:8px; padding:8px; min-height:44px; }"
        "QPushButton { background:#1F1F1F; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:8px; padding:10px 16px; min-height:44px; }"
        "QPushButton:hover { border-color:#FFE600; }"
        "QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus, QPushButton:focus { border:2px solid #F7FF00; }"
        "QScrollArea { border:0; }"));
    buildUi();
    QSettings settings;
    const QString savedTheme = settings.value(QStringLiteral("ui/natural-triad"),
        QStringLiteral("triad-1-volcanic-amber")).toString();
    const int savedIndex = theme_->findData(savedTheme);
    theme_->setCurrentIndex(savedIndex >= 0 ? savedIndex : 0);
    applyTheme();
}

void DesktopWindow::buildUi()
{
    auto *root = new QWidget(this);
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(16);

    auto *top = new QHBoxLayout;
    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK"), root);
    brand->setStyleSheet(QStringLiteral("font-size:16px; font-weight:900; letter-spacing:2px; color:#FFE600;"));
    auto *publisher = new QLabel(QStringLiteral("IVAN-VHS"), root);
    publisher->setStyleSheet(QStringLiteral("font-size:10px; font-weight:800; letter-spacing:2px; color:#A6A6A6;"));
    continuumStatus_ = new QLabel(QStringLiteral("CONTINUUM / INITIALIZING"), root);
    continuumStatus_->setStyleSheet(QStringLiteral("font-size:10px; color:#A6A6A6;"));
    clock_ = new QLabel(root);
    clock_->setObjectName(QStringLiteral("desktopClock"));
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    clock_->setStyleSheet(QStringLiteral("font-size:12px; color:#F5F2E9; font-weight:600;"));
    top->addWidget(brand);
    top->addSpacing(12);
    top->addWidget(publisher);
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

    auto *hero = new QFrame(root);
    hero->setObjectName(QStringLiteral("workspaceHero"));
    hero->setStyleSheet(QStringLiteral(
        "QFrame#workspaceHero { background:#111111; border:1px solid #3A3A3A; border-radius:18px; }"));
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(22, 20, 22, 20);
    heroLayout->setSpacing(18);

    auto *heroCopy = new QVBoxLayout;
    heroCopy->setSpacing(6);
    auto *eyebrow = new QLabel(QStringLiteral("YOUR NATIVE WORKSPACE"), hero);
    eyebrow->setStyleSheet(QStringLiteral("font-size:10px; font-weight:800; letter-spacing:2px; color:#FFE600;"));
    auto *heroTitle = new QLabel(QStringLiteral("Всё необходимое — под рукой."), hero);
    heroTitle->setWordWrap(true);
    heroTitle->setStyleSheet(QStringLiteral("font-size:25px; font-weight:800; color:#F5F2E9;"));
    auto *heroDescription = new QLabel(
        QStringLiteral("Нативные приложения, системные инструменты и подключённые рабочие процессы."),
        hero);
    heroDescription->setWordWrap(true);
    heroDescription->setStyleSheet(QStringLiteral("font-size:12px; color:#A6A6A6;"));
    heroCopy->addWidget(eyebrow);
    heroCopy->addWidget(heroTitle);
    heroCopy->addWidget(heroDescription);
    heroCopy->addStretch(1);
    heroLayout->addLayout(heroCopy, 1);

    auto *metrics = new QHBoxLayout;
    metrics->setSpacing(8);
    metrics->addWidget(makeMetricCard(
        QString::number(catalog_.applications().size()), QStringLiteral("Applications"), hero));
    metrics->addWidget(makeMetricCard(
        QString::number(catalog_.nativeCount()), QStringLiteral("Native modules"), hero));
    metrics->addWidget(makeMetricCard(
        QString::number(catalog_.launchableCount()), QStringLiteral("Launchable"), hero));
    heroLayout->addLayout(metrics);
    layout->addWidget(hero);

    auto *toolbar = new QHBoxLayout;
    search_ = new QLineEdit(root);
    search_->setPlaceholderText(QStringLiteral("Найти приложение или инструмент…"));
    search_->setAccessibleName(QStringLiteral("Поиск по каталогу приложений"));
    search_->setMinimumHeight(42);
    category_ = new QComboBox(root);
    category_->setMinimumHeight(44);
    category_->addItems({QStringLiteral("Все приложения"), QStringLiteral("System"), QStringLiteral("Developer Tools"),
                         QStringLiteral("Productivity"), QStringLiteral("Multimedia"), QStringLiteral("Games"),
                         QStringLiteral("Tools"), QStringLiteral("Applications"), QStringLiteral("Utilities")});
    category_->setAccessibleName(QStringLiteral("Фильтр категории приложений"));
    category_->setMinimumHeight(42);
    toolbar->addWidget(search_, 1);
    toolbar->addWidget(category_);
    rootLayout_->addLayout(toolbar);

    auto *contextActions = new QHBoxLayout;
    undoViewButton_ = new QPushButton(QStringLiteral("↶  Отменить вид"), root);
    redoViewButton_ = new QPushButton(QStringLiteral("↷  Повторить вид"), root);
    auto *saveViewButton = new QPushButton(QStringLiteral("Снимок вида"), root);
    restoreViewButton_ = new QPushButton(QStringLiteral("Вернуть снимок"), root);
    auto *intentButton = new QPushButton(QStringLiteral("Намерение…"), root);
    auto *privacyButton = new QPushButton(QStringLiteral("Потоки данных"), root);
    contextActions->addWidget(undoViewButton_);
    contextActions->addWidget(redoViewButton_);
    contextActions->addWidget(saveViewButton);
    contextActions->addWidget(restoreViewButton_);
    contextActions->addWidget(intentButton);
    contextActions->addWidget(privacyButton);
    contextActions->addStretch();
    layout->addLayout(contextActions);

    connect(undoViewButton_, &QPushButton::clicked, this, [this] { undoViewChange(); });
    connect(redoViewButton_, &QPushButton::clicked, this, [this] { redoViewChange(); });
    connect(saveViewButton, &QPushButton::clicked, this, [this] { saveViewSnapshot(); });
    connect(restoreViewButton_, &QPushButton::clicked, this, [this] { restoreViewSnapshot(); });
    connect(intentButton, &QPushButton::clicked, this, [this] { previewIntent(); });
    connect(privacyButton, &QPushButton::clicked, this, [this] { showPrivacyDeclarations(); });
    refreshViewActions();

    auto *catalogHeading = new QHBoxLayout;
    auto *catalogLabel = new QLabel(QStringLiteral("APP LIBRARY"), root);
    catalogLabel->setStyleSheet(QStringLiteral("font-size:11px; font-weight:900; letter-spacing:2px; color:#F5F2E9;"));
    status_ = new QLabel(root);
    status_->setStyleSheet(QStringLiteral("color:#A6A6A6; font-size:10px;"));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    rootLayout_->addLayout(catalogHeading);

    auto *content = new QHBoxLayout;
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(18);

    auto *scroll = new QScrollArea(root);
    scroll->setObjectName(QStringLiteral("appScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    gridHost_ = new QWidget(scroll);
    gridHost_->setObjectName(QStringLiteral("appGridHost"));
    grid_ = new QGridLayout(gridHost_);
    grid_->setContentsMargins(2, 2, 8, 8);
    grid_->setHorizontalSpacing(18);
    grid_->setVerticalSpacing(18);
    scroll->setWidget(gridHost_);
    content->addWidget(scroll, 1);

    auto *dockFrame = new QFrame(root);
    dockFrame->setObjectName(QStringLiteral("dockFrame"));
    dockFrame->setStyleSheet(QStringLiteral(
        "QFrame#dockFrame { background:#111111; border:1px solid #343434; border-radius:14px; }"));
    auto *dock = new QHBoxLayout(dockFrame);
    dock->setContentsMargins(10, 8, 10, 8);
    dock->setSpacing(8);
    const auto addDockButton = [dock, root](const QString &title, const QString &id) {
        auto *button = new QPushButton(title, root);
        button->setMinimumHeight(42);
        button->setStyleSheet(QStringLiteral(
            "QPushButton { background:#1C1C1C; color:#F5F2E9; border:1px solid #343434; border-radius:10px; padding:8px 15px; }"
            "QPushButton:hover { border-color:#FFE600; color:#FFE600; }"
            "QPushButton:focus { border:2px solid #FFE600; }"));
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
    dock->addStretch();
    layout->addWidget(dockFrame);

    setCentralWidget(root);
    connect(search_, &QLineEdit::textChanged, this, &DesktopWindow::rebuildGrid);
    connect(category_, &QComboBox::currentTextChanged, this, &DesktopWindow::rebuildGrid);
    connect(focusButton_, &QPushButton::toggled, this, &DesktopWindow::setFocusMode);

    auto *fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullscreen, &QShortcut::activated, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    auto *palette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(palette, &QShortcut::activated, this, [this] {
        search_->setFocus(Qt::ShortcutFocusReason);
        search_->selectAll();
    });
    auto *clearSearch = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(clearSearch, &QShortcut::activated, this, [this] {
        if (!search_->text().isEmpty()) {
            search_->clear();
            search_->clearFocus();
        }
    });
    auto *openFiles = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), this);
    connect(openFiles, &QShortcut::activated, this, [this] { openApplication(QStringLiteral("files")); });

    auto *quit = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    connect(quit, &QShortcut::activated, qApp, &QApplication::quit);
    const auto focusSearch = [this] {
        search_->setFocus(Qt::ShortcutFocusReason);
        search_->selectAll();
    };
    auto *commandPalette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(commandPalette, &QShortcut::activated, this, focusSearch);
    auto *clearFilters = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    clearFilters->setObjectName(QStringLiteral("clearApplicationFiltersShortcut"));
    connect(clearFilters, &QShortcut::activated, this, [this] {
        if (!search_->text().isEmpty() || category_->currentIndex() != 0) {
            search_->clear();
            category_->setCurrentIndex(0);
            search_->setFocus(Qt::ShortcutFocusReason);
        }
    });
    auto *commandPaletteSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Space), this);
    connect(commandPaletteSpace, &QShortcut::activated, this, focusSearch);
    auto *commandPaletteMeta = new QShortcut(QKeySequence(Qt::META | Qt::Key_K), this);
    connect(commandPaletteMeta, &QShortcut::activated, this, &DesktopWindow::showCommandPalette);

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
        const auto chrono = chronoSession_.snapshot();
        if (chrono.enabled) {
            chronoStatus_->setText(
                QStringLiteral("ON · key intervals %1 · scroll intervals %2 · pointer-action intervals %3")
                    .arg(chrono.keyIntervalSamples)
                    .arg(chrono.scrollIntervalSamples)
                    .arg(chrono.pointerActionIntervalSamples));
        } else {
            chronoStatus_->setText(QStringLiteral("OFF · события не собираются"));
        }
        refreshContinuumContext();
    });
    timer->start(1000);
    clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm:ss")));
    refreshContinuumContext();
    rebuildGrid();

    const uint32_t duration = dak_desktop_motion_duration_ms(220u, desktopMotionFlags());
    if (duration > 0u) {
        QTimer::singleShot(0, this, [this, duration] {
            setWindowOpacity(0.0);
            auto *entrance = new QPropertyAnimation(this, "windowOpacity", this);
            entrance->setDuration(static_cast<int>(duration));
            entrance->setStartValue(0.0);
            entrance->setEndValue(1.0);
            entrance->setEasingCurve(QEasingCurve::OutCubic);
            entrance->start(QAbstractAnimation::DeleteWhenStopped);
        });
    }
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
    const uint32_t requestedColumns = snapshot->layout.grid_columns;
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

    const int logicalWidth = gridHost_ != nullptr ? gridHost_->width() : width();
    const uint32_t viewportWidth = logicalWidth > 0 ? static_cast<uint32_t>(logicalWidth) : 0u;
    const uint32_t resolvedColumns = dak_ui_resolve_grid_columns(requestedColumns, viewportWidth);
    const bool gridChanged = resolvedColumns != gridColumns_ || nextLayout != layoutLabel_;
    gridColumns_ = resolvedColumns;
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

void DesktopWindow::applyTheme()
{
    const auto &p = shellPalette(theme_ ? theme_->currentIndex() : 0);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background:%1; color:%2; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:%3; color:%2; border:1px solid %4; border-radius:8px; padding:8px; }"
        "QPushButton { background:%3; color:%2; border:1px solid %4; border-radius:8px; padding:8px 12px; }"
        "QPushButton:hover { border-color:%7; }"
        "QScrollArea { border:0; background:transparent; }"
        "QComboBox:focus, QLineEdit:focus { border:2px solid %7; }"
        "QLabel#mutedText { color:%6; } QLabel#accentText { color:%5; }")
        .arg(QString::fromLatin1(p.page), QString::fromLatin1(p.text),
             QString::fromLatin1(p.surface), QString::fromLatin1(p.border),
             QString::fromLatin1(p.cta), QString::fromLatin1(p.muted),
             QString::fromLatin1(p.hover)));
    QSettings settings;
    settings.setValue(QStringLiteral("ui/natural-triad"), theme_->currentData().toString());
    setProperty("naturalTriad", theme_->currentData().toString());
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
        card->setStyleSheet(cardStyle(theme_->currentIndex()));
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(14, 12, 14, 12);
        auto *name = new QLabel(application.name, card);
        name->setObjectName(QStringLiteral("appName"));
        auto *state = new QLabel(statusText(application), card);
        state->setObjectName(QStringLiteral("appState"));
        state->setWordWrap(true);
        state->setProperty(
            "availability",
            (!application.nativeAction.isEmpty() || application.launchable)
                ? QStringLiteral("ready")
                : QStringLiteral("planned"));
        state->style()->unpolish(state);
        state->style()->polish(state);
        auto *description = new QLabel(application.description, card);
        description->setObjectName(QStringLiteral("appDescription"));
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
    const bool hasFilter = !query.isEmpty() || selectedCategory != QStringLiteral("Все приложения");
    const dak_ui_content_state contentState = dak_ui_resolve_content_state(
        static_cast<size_t>(catalog_.applications().size()),
        static_cast<size_t>(visible),
        hasFilter ? 1 : 0);
    if (contentState != DAK_UI_CONTENT_READY) {
        QString message;
        switch (contentState) {
        case DAK_UI_CONTENT_EMPTY_CATALOG:
            message = QStringLiteral("Каталог приложений пуст. Проверьте источник каталога DAK.");
            break;
        case DAK_UI_CONTENT_FILTER_NO_MATCHES:
            message = QStringLiteral("Ничего не найдено. Нажмите Escape, чтобы очистить поиск и категорию.");
            break;
        case DAK_UI_CONTENT_NO_VISIBLE_APPS:
            message = QStringLiteral("В каталоге пока нет доступных для отображения приложений.");
            break;
        case DAK_UI_CONTENT_READY:
        default:
            break;
        }
        auto *emptyState = new QLabel(message, gridHost_);
        emptyState->setObjectName(QStringLiteral("applicationCatalogEmptyState"));
        emptyState->setAccessibleName(QStringLiteral("Пустое состояние каталога приложений"));
        emptyState->setAccessibleDescription(message);
        emptyState->setWordWrap(true);
        emptyState->setMinimumHeight(72);
        emptyState->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        grid_->addWidget(emptyState, 0, 0, 1, static_cast<int>(gridColumns_));
    }
    status_->setText(QStringLiteral("%1 приложений · %2 нативных модулей · %3 подключаемых процессов · %4 столбцов")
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
