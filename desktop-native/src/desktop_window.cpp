#include "desktop_window.hpp"
#include "native_apps.hpp"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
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
#include <QScrollArea>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace {
#ifndef DUCKOS_SOURCE_ROOT
#define DUCKOS_SOURCE_ROOT "."
#endif

struct MoraPalette {
    QString canvas;
    QString page;
    QString surface;
    QString elevated;
    QString text;
    QString secondary;
    QString muted;
    QString border;
    QString accent;
    QString accentStrong;
};

MoraPalette loadMoraPalette()
{
    MoraPalette palette{
        QStringLiteral("#090A0D"), QStringLiteral("#111317"), QStringLiteral("#191C21"),
        QStringLiteral("#242830"), QStringLiteral("#F6F2E8"), QStringLiteral("#D4D0C5"),
        QStringLiteral("#AAA79F"), QStringLiteral("#4A4D52"), QStringLiteral("#E3B72F"),
        QStringLiteral("#FFE36C")
    };

    const QString tokenPath = QDir(QString::fromUtf8(DUCKOS_SOURCE_ROOT))
        .filePath(QStringLiteral("design-system/mora-visual-tokens.v1.json"));
    QFile tokenFile(tokenPath);
    if (!tokenFile.open(QIODevice::ReadOnly)) return palette;

    const QJsonDocument document = QJsonDocument::fromJson(tokenFile.readAll());
    if (!document.isObject()) return palette;
    const QJsonObject palettes = document.object().value(QStringLiteral("palettes")).toObject();
    const QJsonObject dark = palettes.value(QStringLiteral("dark")).toObject();
    if (dark.isEmpty()) return palette;

    const auto token = [&dark](const QString &name, const QString &fallback) {
        const QString value = dark.value(name).toString();
        return value.startsWith(QLatin1Char('#')) && value.size() == 7 ? value : fallback;
    };
    palette.canvas = token(QStringLiteral("canvas"), palette.canvas);
    palette.page = token(QStringLiteral("page"), palette.page);
    palette.surface = token(QStringLiteral("surface"), palette.surface);
    palette.elevated = token(QStringLiteral("elevated"), palette.elevated);
    palette.text = token(QStringLiteral("text"), palette.text);
    palette.secondary = token(QStringLiteral("secondary"), palette.secondary);
    palette.muted = token(QStringLiteral("muted"), palette.muted);
    palette.border = token(QStringLiteral("border"), palette.border);
    palette.accent = token(QStringLiteral("accent"), palette.accent);
    palette.accentStrong = token(QStringLiteral("accentStrong"), palette.accentStrong);
    return palette;
}

const MoraPalette &moraPalette()
{
    static const MoraPalette palette = loadMoraPalette();
    return palette;
}

QString desktopStyleSheet()
{
    const MoraPalette &p = moraPalette();
    return QStringLiteral(
        "QMainWindow, QWidget { color:%1; font-family:'Segoe UI'; font-size:9pt; }"
        "QWidget#moraDesktopRoot { background:%2; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:%3; color:%1; border:1px solid %4; border-radius:10px; padding:9px 11px; selection-background-color:%5; }"
        "QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus { border:1px solid %5; }"
        "QPushButton { background:%6; color:%1; border:1px solid %4; border-radius:10px; padding:9px 13px; }"
        "QPushButton:hover { border-color:%5; background:%7; }"
        "QPushButton:pressed { background:%5; color:%2; }"
        "QScrollArea { border:0; background:transparent; }"
        "QScrollArea QWidget#qt_scrollarea_viewport { background:%2; }"
        "QScrollBar:vertical { width:8px; margin:2px; background:transparent; }"
        "QScrollBar::handle:vertical { min-height:30px; border-radius:4px; background:%4; }"
        "QScrollBar::handle:vertical:hover { background:%5; }"
        "QFrame#moraHeroPanel { border:1px solid %4; border-radius:20px; background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %7,stop:.58 %3,stop:1 %2); }"
        "QLabel#heroEyebrow { color:%8; font-size:8px; font-weight:800; letter-spacing:2px; }"
        "QLabel#heroTitle { color:%1; font-size:25px; font-weight:800; }"
        "QLabel#heroText { color:%8; font-size:9px; }"
        "QLabel#heroSeal { color:%5; background:rgba(227,183,47,24); border:1px solid %4; border-radius:15px; font-size:14px; font-weight:800; padding:16px; }"
        "QLabel#appCount { color:%8; font-size:8px; }"
        "QFrame#appCard { background:%3; border:1px solid %4; border-radius:15px; }"
        "QFrame#appCard:hover { border:1px solid %5; background:%7; }"
        "QLabel#appName { color:%1; font-size:14px; font-weight:750; }"
        "QLabel#appState { color:%5; font-size:8px; font-weight:700; }"
        "QPushButton#launchButton { background:%5; color:%2; border:1px solid %9; border-radius:9px; padding:9px 14px; font-weight:800; }"
        "QPushButton#launchButton:hover { background:%10; border-color:%10; }"
    ).arg(p.text).arg(p.canvas).arg(p.surface).arg(p.border).arg(p.accent)
     .arg(p.elevated).arg(p.page).arg(p.secondary).arg(p.accentStrong).arg(p.accentStrong);
}

QString cardStyle()
{
    const MoraPalette &p = moraPalette();
    return QStringLiteral(
        "QFrame#appCard { background:%1; border:1px solid %2; border-radius:15px; }"
        "QFrame#appCard:hover { border:1px solid %3; background:%4; }"
        "QLabel#appName { color:%5; font-size:14px; font-weight:750; }"
        "QLabel#appState { color:%3; font-size:8px; font-weight:700; }"
        "QPushButton#launchButton { background:%3; color:%6; border:1px solid %7; border-radius:9px; padding:9px 14px; font-weight:800; }"
        "QPushButton#launchButton:hover { background:%8; border-color:%8; }")
        .arg(p.surface).arg(p.border).arg(p.accent).arg(p.elevated)
        .arg(p.text).arg(p.canvas).arg(p.accentStrong).arg(p.accentStrong);
}
}

DesktopWindow::DesktopWindow(ApplicationCatalog catalog, dak_global_state_store *continuumStore, QWidget *parent)
    : QMainWindow(parent), catalog_(std::move(catalog)), launcher_(catalog_.rootPath(), this), continuumStore_(continuumStore)
{
    setWindowTitle(QStringLiteral("Mora · DAK Native Desktop"));
    resize(1440, 900);
    setMinimumSize(960, 640);
    setStyleSheet(desktopStyleSheet());
    buildUi();
}

void DesktopWindow::buildUi()
{
    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("moraDesktopRoot"));
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(28, 22, 28, 20);
    layout->setSpacing(13);

    auto *top = new QHBoxLayout;
    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK CONTINUUM"), root);
    brand->setStyleSheet(QStringLiteral("font-size:16px; font-weight:850; color:%1; letter-spacing:1px;").arg(moraPalette().accent));
    continuumStatus_ = new QLabel(QStringLiteral("CONTINUUM / INITIALIZING"), root);
    continuumStatus_->setStyleSheet(QStringLiteral("font-size:8px; color:%1; background:%2; border:1px solid %3; border-radius:9px; padding:7px 10px;").arg(moraPalette().secondary, moraPalette().surface, moraPalette().border));
    clock_ = new QLabel(root);
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    clock_->setStyleSheet(QStringLiteral("font-size:12px; color:%1; font-weight:650;").arg(moraPalette().text));
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(continuumStatus_);
    top->addSpacing(18);
    top->addWidget(clock_);
    layout->addLayout(top);

    auto *headline = new QLabel(QStringLiteral("Живая рабочая среда DAK"), root);
    headline->setStyleSheet(QStringLiteral("font-size:8px; font-weight:800; color:%1; letter-spacing:2px;").arg(moraPalette().accent));
    auto *subtitle = new QLabel(QStringLiteral("Native Qt desktop · реальные окна и процессы · без браузера, WebView и HTML-оболочки"), root);
    subtitle->setStyleSheet(QStringLiteral("color:%1; font-size:9px;").arg(moraPalette().secondary));
    layout->addWidget(headline);
    layout->addWidget(subtitle);

    auto *hero = new QFrame(root);
    hero->setObjectName(QStringLiteral("moraHeroPanel"));
    hero->setMinimumHeight(132);
    hero->setMaximumHeight(156);
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(22, 17, 22, 17);
    auto *heroCopy = new QVBoxLayout;
    heroCopy->setSpacing(7);
    auto *heroEyebrow = new QLabel(QStringLiteral("MORA / FIELD NOTES    ·    NATIVE HOST"), hero);
    heroEyebrow->setObjectName(QStringLiteral("heroEyebrow"));
    auto *heroTitle = new QLabel(QStringLiteral("Рабочая среда без границ"), hero);
    heroTitle->setObjectName(QStringLiteral("heroTitle"));
    auto *heroText = new QLabel(QStringLiteral("Приложения, локальные процессы и инструменты DAK — в едином рабочем пространстве."), hero);
    heroText->setObjectName(QStringLiteral("heroText"));
    heroText->setWordWrap(true);
    heroCopy->addWidget(heroEyebrow);
    heroCopy->addWidget(heroTitle);
    heroCopy->addWidget(heroText);
    auto *heroSeal = new QLabel(QStringLiteral("MORA\nDAK"), hero);
    heroSeal->setObjectName(QStringLiteral("heroSeal"));
    heroSeal->setAlignment(Qt::AlignCenter);
    heroSeal->setMinimumWidth(86);
    heroLayout->addLayout(heroCopy, 1);
    heroLayout->addWidget(heroSeal, 0, Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(hero);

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
    catalogLabel->setStyleSheet(QStringLiteral("font-size:10px; font-weight:850; letter-spacing:2px; color:%1;").arg(moraPalette().accent));
    status_ = new QLabel(root);
    status_->setObjectName(QStringLiteral("appCount"));
    status_->setStyleSheet(QStringLiteral("color:%1; font-size:8px;").arg(moraPalette().secondary));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    layout->addLayout(catalogHeading);

    auto *scroll = new QScrollArea(root);
    scroll->setWidgetResizable(true);
    gridHost_ = new QWidget(scroll);
    grid_ = new QGridLayout(gridHost_);
    grid_->setContentsMargins(2, 2, 8, 8);
    grid_->setHorizontalSpacing(12);
    grid_->setVerticalSpacing(12);
    scroll->setWidget(gridHost_);
    layout->addWidget(scroll, 1);

    auto *dock = new QHBoxLayout;
    const auto addDockButton = [dock, root](const QString &title, const QString &id) {
        auto *button = new QPushButton(title, root);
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
        card->setStyleSheet(cardStyle());
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(14, 12, 14, 12);
        auto *name = new QLabel(application.name, card);
        name->setObjectName(QStringLiteral("appName"));
        auto *state = new QLabel(statusText(application), card);
        state->setObjectName(QStringLiteral("appState"));
        state->setWordWrap(true);
        auto *description = new QLabel(application.description, card);
        description->setStyleSheet(QStringLiteral("color:%1; font-size:9px;").arg(moraPalette().secondary));
        description->setWordWrap(true);
        description->setMaximumHeight(42);
        auto *button = new QPushButton(application.launchable ? QStringLiteral("Открыть") : QStringLiteral("Подробнее"), card);
        button->setObjectName(QStringLiteral("launchButton"));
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
