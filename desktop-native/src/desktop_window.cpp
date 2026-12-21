#include "desktop_window.hpp"
#include "native_apps.hpp"
#include "native_ui_contract.h"

#include <algorithm>
#include <QApplication>
#include <QComboBox>
#include <QCheckBox>
#include <QSignalBlocker>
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
#include <QListWidget>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <array>
#include <QScrollArea>
#include <QStyle>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace {
struct ShellPalette {
    const char *page, *surface, *text, *muted, *border, *cta, *onCta, *hover;
};
constexpr std::array<ShellPalette, 9> kShellPalettes{{
    {"#0A0B0E","#212225","#FFFFFF","#B6B6B7","#2F3033","#FFB800","#000000","#EBA900"},
    {"#0D1B2A","#222F3E","#FFFFFF","#B6BBBF","#2F3B49","#FF6B35","#000000","#FF7745"},
    {"#11221B","#283730","#FFFFFF","#B8BDBB","#36443D","#F2A900","#000000","#F3B014"},
    {"#F8FAFC","#E1E3E7","#000000","#4A4B4C","#D3D6DA","#0066FF","#FFFFFF","#1472FF"},
    {"#FAF6F0","#E4E0DB","#000000","#4B4A48","#D8D4CF","#D94E34","#000000","#DC5C44"},
    {"#EEF4F2","#D8DFDE","#000000","#474949","#CBD3D3","#FF4F5E","#000000","#FF5D6B"},
    {"#06121E","#1C2933","#FFFFFF","#B4B8BC","#2A3640","#00E5A8","#000000","#00D39B"},
    {"#1B1026","#31273A","#FFFFFF","#BBB7BE","#3F3547","#F5B700","#000000","#E1A800"},
    {"#0C0F0D","#232624","#FFFFFF","#B6B7B6","#313432","#A3E635","#000000","#96D431"}
}};
const ShellPalette &shellPalette(int index) {
    const int safe = std::clamp(index, 0, static_cast<int>(kShellPalettes.size()) - 1);
    return kShellPalettes[static_cast<std::size_t>(safe)];
}
QString cardStyle(int index) {
    const auto &p = shellPalette(index);
    return QStringLiteral(
        "QFrame#appCard { background:#111315; border:1px solid #34373D; border-radius:12px; }"
        "QFrame#appCard:hover { border:1px solid #665600; background:#1A1C20; }"
        "QLabel#appName { color:#F5F5F5; font-size:14px; font-weight:700; }"
        "QLabel#appState { color:#D8DADF; font-size:10px; }"
        "QLabel#appState[availability=\"ready\"] { color:#66C58A; }"
        "QLabel#appState[availability=\"planned\"] { color:#D8DADF; }"
        "QLabel#appDescription { color:#B8BBC1; font-size:11px; }"
        "QPushButton#launchButton { background:#FFD700; color:#050505; border:0; border-radius:8px; padding:8px 14px; font-weight:700; min-height:20px; }"
        "QPushButton#launchButton:hover { background:#FFE36A; }"
        "QPushButton#launchButton:focus { border:2px solid #FFFFFF; }");
}
}

DesktopWindow::DesktopWindow(ApplicationCatalog catalog, dak_global_state_store *continuumStore, QWidget *parent)
    : QMainWindow(parent), catalog_(std::move(catalog)), launcher_(catalog_.rootPath(), this), continuumStore_(continuumStore)
{
    accentColor_ = configuredAccent();
    setWindowTitle(QStringLiteral("Mora · DAK Native Desktop"));
    resize(1440, 900);
    setMinimumSize(960, 640);
    setStyleSheet(QStringLiteral(
        "QMainWindow { background:#050505; }"
        "QWidget#desktopRoot { background:#050505; color:#F5F5F5; }"
        "QLabel { color:#F5F5F5; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:#111315; color:#F5F5F5; border:1px solid #34373D; border-radius:9px; padding:8px 11px; min-height:22px; selection-background-color:#FFD700; selection-color:#050505; }"
        "QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus { border:1px solid #FFD700; }"
        "QComboBox::drop-down { border:0; width:26px; }"
        "QComboBox QAbstractItemView { background:#111315; color:#F5F5F5; border:1px solid #34373D; selection-background-color:#332A00; selection-color:#FFFFFF; outline:0; }"
        "QPushButton { background:#1A1C20; color:#F5F5F5; border:1px solid #34373D; border-radius:9px; padding:8px 12px; min-height:22px; }"
        "QPushButton:hover { border-color:#665600; background:#222427; }"
        "QPushButton:pressed { background:#332A00; }"
        "QPushButton:focus { border:2px solid #FFD700; }"
        "QScrollArea { border:0; background:transparent; }"
        "QWidget#appGridHost { background:#050505; }"
        "QFrame#brandRule { background:#FFD700; border:0; }"
        "QFrame#dockSurface { background:#111315; border:1px solid #34373D; border-radius:12px; }"
        "QPushButton#dockButton { background:#1A1C20; border:1px solid #34373D; border-radius:9px; padding:8px 15px; min-height:24px; }"
        "QPushButton#dockButton:hover { border-color:#665600; color:#FFD700; background:#222427; }"
        "QLabel#brandLabel { color:#FFD700; font-size:15px; font-weight:800; letter-spacing:1px; }"
        "QLabel#statusPill { color:#D8DADF; background:#1A1C20; border:1px solid #34373D; border-radius:8px; padding:6px 9px; font-size:10px; font-weight:700; }"
        "QLabel#desktopClock { color:#D8DADF; font-size:11px; }"
        "QLabel#pageTitle { color:#F5F5F5; font-size:22px; font-weight:700; }"
        "QLabel#pageSubtitle { color:#B8BBC1; font-size:11px; }"
        "QLabel#sectionTitle { color:#FFD700; font-size:10px; font-weight:800; letter-spacing:2px; }"
        "QLabel#catalogStatus { color:#B8BBC1; font-size:10px; }"));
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
    root->setObjectName(QStringLiteral("desktopRoot"));
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(28, 22, 28, 20);
    layout->setSpacing(15);

    auto *brandRule = new QFrame(root);
    brandRule->setObjectName(QStringLiteral("brandRule"));
    brandRule->setFixedHeight(3);
    layout->addWidget(brandRule);

    auto *top = new QHBoxLayout;
    top->setSpacing(14);
    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK CONTINUUM"), root);
    brand->setObjectName(QStringLiteral("brandLabel"));
    continuumStatus_ = new QLabel(QStringLiteral("CONTINUUM / INITIALIZING"), root);
    continuumStatus_->setObjectName(QStringLiteral("statusPill"));
    clock_ = new QLabel(root);
    clock_->setObjectName(QStringLiteral("desktopClock"));
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(continuumStatus_);
    top->addSpacing(18);
    top->addWidget(clock_);
    theme_ = new QComboBox(root);
    const QStringList themeLabels{
        QStringLiteral("01 · Вулкан / янтарь"), QStringLiteral("02 · Фьорд / медь"),
        QStringLiteral("03 · Хвоя / шафран"), QStringLiteral("04 · Ледник / кобальт"),
        QStringLiteral("05 · Дюна / терракота"), QStringLiteral("06 · Эвкалипт / коралл"),
        QStringLiteral("07 · Океан / биолюминесценция"), QStringLiteral("08 · Инжир / нектар"),
        QStringLiteral("09 · Базальт / мох")
    };
    const QStringList themeIds{
        "triad-1-volcanic-amber","triad-2-fjord-copper","triad-3-pine-saffron",
        "triad-4-alpine-cobalt","triad-5-dune-terracotta","triad-6-eucalyptus-coral",
        "triad-7-ocean-bioluminescence","triad-8-fig-nectar","triad-9-basalt-moss"
    };
    for (int index = 0; index < themeLabels.size(); ++index)
        theme_->addItem(themeLabels[index], themeIds[index]);
    top->addWidget(theme_);
    layout->addLayout(top);

    auto *headline = new QLabel(QStringLiteral("Рабочая среда DAK"), root);
    headline->setObjectName(QStringLiteral("pageTitle"));
    auto *subtitle = new QLabel(QStringLiteral("Нативные приложения · рабочие пространства · системные инструменты"), root);
    subtitle->setObjectName(QStringLiteral("pageSubtitle"));
    layout->addWidget(headline);
    layout->addWidget(subtitle);

    auto *chronoRow = new QHBoxLayout;
    auto *chronoConsent = new QCheckBox(
        QStringLiteral("CHRONO-SYNAPSE · разрешить локальные интервалы событий внутри DAK"),
        root);
    chronoConsent->setStyleSheet(QStringLiteral("color:#dddddd; font-size:16px;"));
    chronoStatus_ = new QLabel(QStringLiteral("OFF · события не собираются"), root);
    chronoStatus_->setStyleSheet(QStringLiteral("color:#a1a1a1; font-size:14px;"));
    chronoRow->addWidget(chronoConsent);
    chronoRow->addStretch();
    chronoRow->addWidget(chronoStatus_);
    layout->addLayout(chronoRow);
    connect(chronoConsent, &QCheckBox::toggled, this, [this, chronoConsent](bool enabled) {
        if (!enabled) {
            chronoSession_.stop();
            chronoStatus_->setText(QStringLiteral("OFF · буфер очищен"));
            return;
        }
        if (!chronoSession_.start()) {
            const QSignalBlocker blocker(chronoConsent);
            chronoConsent->setChecked(false);
            chronoStatus_->setText(QStringLiteral("UNAVAILABLE · локальная сессия не запущена"));
            return;
        }
        chronoStatus_->setText(QStringLiteral("ON · только тип события и интервалы · без содержимого"));
    });

    auto *toolbar = new QHBoxLayout;
    search_ = new QLineEdit(root);
    search_->setObjectName(QStringLiteral("applicationSearch"));
    search_->setClearButtonEnabled(true);
    search_->setMinimumHeight(42);
    search_->setPlaceholderText(QStringLiteral("Найти приложение или команду…"));
    category_ = new QComboBox(root);
    category_->setObjectName(QStringLiteral("applicationCategory"));
    category_->setMinimumWidth(190);
    category_->setMinimumHeight(42);
    category_->addItems({QStringLiteral("Все приложения"), QStringLiteral("System"), QStringLiteral("Developer Tools"),
                         QStringLiteral("Productivity"), QStringLiteral("Multimedia"), QStringLiteral("Games"),
                         QStringLiteral("Tools"), QStringLiteral("Applications"), QStringLiteral("Utilities")});
    toolbar->addWidget(search_, 1);
    toolbar->addWidget(category_);
    auto *commands = new QPushButton(QStringLiteral("Команды  Ctrl+K"), root);
    connect(commands, &QPushButton::clicked, this, &DesktopWindow::showCommandPalette);
    toolbar->addWidget(commands);
    layout->addLayout(toolbar);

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
    auto *catalogLabel = new QLabel(QStringLiteral("ПРИЛОЖЕНИЯ"), root);
    catalogLabel->setObjectName(QStringLiteral("sectionTitle"));
    status_ = new QLabel(root);
    status_->setObjectName(QStringLiteral("catalogStatus"));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    layout->addLayout(catalogHeading);

    auto *scroll = new QScrollArea(root);
    scroll->setObjectName(QStringLiteral("appScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    gridHost_ = new QWidget(scroll);
    gridHost_->setObjectName(QStringLiteral("appGridHost"));
    grid_ = new QGridLayout(gridHost_);
    grid_->setContentsMargins(2, 3, 8, 10);
    grid_->setHorizontalSpacing(14);
    grid_->setVerticalSpacing(14);
    scroll->setWidget(gridHost_);
    layout->addWidget(scroll, 1);

    auto *dockSurface = new QFrame(root);
    dockSurface->setObjectName(QStringLiteral("dockSurface"));
    auto *dock = new QHBoxLayout(dockSurface);
    dock->setContentsMargins(10, 8, 10, 8);
    dock->setSpacing(8);
    const auto addDockButton = [dock, dockSurface, root](const QString &title, const QString &id) {
        auto *button = new QPushButton(title, dockSurface);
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
    dock->addStretch();
    layout->addWidget(dockSurface);

    setCentralWidget(root);
    connect(search_, &QLineEdit::textChanged, this, &DesktopWindow::rebuildGrid);
    connect(category_, &QComboBox::currentTextChanged, this, &DesktopWindow::rebuildGrid);
    connect(theme_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) {
        applyTheme();
        rebuildGrid();
    });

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
    lastViewState_ = currentViewState();
    viewStateInitialized_ = true;
    refreshViewActions();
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

    const bool gridChanged = columns != gridColumns_ || nextLayout != layoutLabel_;
    gridColumns_ = columns >= 1u && columns <= 6u ? columns : 4u;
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
    if (gridChanged && grid_ != nullptr) rebuildGrid();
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
        button->setFocusPolicy(Qt::StrongFocus);
        button->setAccessibleName(application.launchable
            ? QStringLiteral("Открыть %1").arg(application.name)
            : QStringLiteral("Подробнее о %1").arg(application.name));
        button->setAccessibleDescription(application.launchable
            ? QStringLiteral("Запустить подключённое приложение")
            : QStringLiteral("Посмотреть сведения о состоянии и доступности приложения"));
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
