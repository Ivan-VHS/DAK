#include "desktop_window.hpp"
#include "native_apps.hpp"

#include "desktop_scene.h"

#include <QAbstractAnimation>
#include <QApplication>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QEnterEvent>
#include <QDialog>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDevice>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QParallelAnimationGroup>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>

namespace {

QString shellStyle()
{
    return QStringLiteral(
        "QMainWindow#dakDesktop { background:#1E1C20; }"
        "QWidget#desktopRoot { background:#1E1C20; color:#FFFFFF; }"
        "QFrame#topBar { background:#171619; border:0; border-bottom:1px solid #343238; }"
        "QLabel#brand { color:#FFD700; font-size:16px; font-weight:900; letter-spacing:1px; }"
        "QLabel#clock { color:#FFFFFF; font-size:20px; font-weight:800; }"
        "QLabel#date { color:#D8D8D8; font-size:14px; font-weight:700; }"
        "QLabel#shellStatus { color:#BDBBC0; font-size:10px; }"
        "QPushButton#settingsButton { background:#FFD700; color:#080808; border:0; border-radius:5px; padding:9px 18px; font-weight:800; }"
        "QPushButton#settingsButton:hover { background:#FFE45C; }"
        "QToolButton#statusButton { background:#96949A; color:#111111; border:0; border-radius:5px; padding:5px 12px; font-weight:700; }"
        "QScrollArea#desktopScroll { background:transparent; border:0; }"
        "QToolButton#desktopIcon { color:#FFFFFF; background:transparent; border:1px solid transparent; border-radius:5px; padding:4px; font-size:11px; }"
        "QToolButton#desktopIcon:hover { background:rgba(255,255,255,0.08); border-color:#FFD700; }"
        "QFrame#dock { background:#F5F5F4; border:1px solid #FFFFFF; }"
        "QToolButton#startButton { background:#FFD700; color:#080808; border:0; border-radius:0px; font-size:23px; font-weight:900; padding:8px 16px; }"
        "QToolButton#startButton:hover { background:#FFE45C; }"
        "QToolButton#dockPin { background:#181719; color:#FFFFFF; border:0; border-radius:0px; padding:8px 12px; font-size:13px; }"
        "QToolButton#dockPin:hover { background:#343238; border-bottom:3px solid #FFD700; }"
        "QToolButton#dockTask { background:#181719; color:#FFFFFF; border:0; border-radius:0px; padding:8px 12px; font-size:12px; }"
        "QToolButton#dockTask:checked { background:#37343B; border-bottom:4px solid #FFD700; }"
        "QToolButton#dockUtility { background:transparent; color:#181719; border:0; padding:7px; font-size:19px; font-weight:700; }"
        "QToolButton#dockUtility:hover { background:#E6E4E2; border-radius:4px; }"
        "QToolButton#workspaceButton { background:transparent; color:#181719; border:0; padding:8px 10px; font-weight:800; }"
        "QToolButton#workspaceButton:checked { background:#FFD700; color:#080808; }"
        "QLineEdit#panelSearch { background:#FFFFFF; color:#171619; border:1px solid #C8C6C8; border-radius:6px; padding:10px 12px; }"
        "QListWidget#appList, QListWidget#notificationList { background:#FFFFFF; color:#171619; border:0; outline:0; }"
        "QListWidget#appList::item, QListWidget#notificationList::item { padding:10px; border-bottom:1px solid #EAE8E8; }"
        "QListWidget#appList::item:selected { background:#FFF0A8; color:#171619; }"
        "QLabel#panelTitle { color:#171619; font-size:18px; font-weight:800; }"
        "QLabel#panelSubtitle { color:#68666B; font-size:11px; }"
        "QPushButton#panelAction { background:#19181B; color:#FFFFFF; border:0; border-radius:5px; padding:9px 12px; font-weight:700; }"
        "QPushButton#panelAction:hover { background:#3A373E; }"
        "QCheckBox { color:#171619; spacing:8px; padding:7px 0; }"
        "QCheckBox::indicator { width:18px; height:18px; }"
        "QCalendarWidget QWidget { background:#FFFFFF; color:#171619; }"
        "QCalendarWidget QToolButton { color:#171619; background:#F4F3F1; padding:6px; }"
        "QCalendarWidget QAbstractItemView:enabled { color:#171619; selection-background-color:#FFD700; selection-color:#111111; }"
        "QDialog#shellPanel { background:#FFFFFF; color:#171619; border:1px solid #D5D3D3; }"
        "QLabel#desktopHint { color:#AAA7AD; font-size:10px; }"
        "QLabel#desktopStatus { color:#D8D8D8; font-size:11px; }"
        "QFrame#dockSeparator { background:#FFD700; border:0; min-width:5px; max-width:5px; margin:5px 2px; }");
}

QPixmap iconPixmap(const ApplicationInfo &application, int size)
{
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF surface(1.0, 1.0, static_cast<qreal>(size - 2), static_cast<qreal>(size - 2));
    painter.setBrush(QColor(QStringLiteral("#FFFFFF")));
    painter.setPen(QPen(QColor(QStringLiteral("#C7C5C8")), 1.0));
    painter.drawRoundedRect(surface, 4.0, 4.0);
    painter.fillRect(QRectF(2.0, static_cast<qreal>(size - 7), static_cast<qreal>(size - 4), 5.0),
        QColor(QStringLiteral("#FFD700")));
    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(std::max(16, size / 3));
    painter.setFont(font);
    painter.setPen(QColor(QStringLiteral("#171619")));
    const QString mark = application.name.trimmed().left(2).toUpper();
    painter.drawText(surface.adjusted(0.0, 0.0, 0.0, -4.0), Qt::AlignCenter, mark);
    return pixmap;
}

QDialog *createShellPanel(QWidget *parent, const QString &objectName, const QString &title,
    const QString &subtitle)
{
    auto *panel = new QDialog(parent, Qt::Popup | Qt::FramelessWindowHint);
    panel->setObjectName(QStringLiteral("shellPanel"));
    panel->setProperty("dak.shell.panel", true);
    panel->setAttribute(Qt::WA_DeleteOnClose, true);
    panel->setProperty("dak.panel.kind", objectName);
    panel->setStyleSheet(shellStyle());
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(10);
    auto *heading = new QLabel(title, panel);
    heading->setObjectName(QStringLiteral("panelTitle"));
    auto *detail = new QLabel(subtitle, panel);
    detail->setObjectName(QStringLiteral("panelSubtitle"));
    detail->setWordWrap(true);
    layout->addWidget(heading);
    layout->addWidget(detail);
    return panel;
}

QPushButton *panelButton(const QString &text, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(QStringLiteral("panelAction"));
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

class MotionIconButton final : public QToolButton {
public:
    explicit MotionIconButton(QWidget *parent, int iconSize, bool motionEnabled)
        : QToolButton(parent), baseIconSize_(iconSize), motionEnabled_(motionEnabled)
    {
        setIconSize(QSize(baseIconSize_, baseIconSize_));
    }

    void setMotionEnabled(bool enabled) { motionEnabled_ = enabled; }

protected:
    void enterEvent(QEnterEvent *event) override
    {
        QToolButton::enterEvent(event);
        animateIcon(static_cast<int>(std::lround(static_cast<double>(baseIconSize_) * 1.07)));
    }

    void leaveEvent(QEvent *event) override
    {
        QToolButton::leaveEvent(event);
        animateIcon(baseIconSize_);
    }

private:
    void animateIcon(int targetSize)
    {
        if (!motionEnabled_) {
            setIconSize(QSize(targetSize, targetSize));
            return;
        }
        if (iconAnimation_) {
            iconAnimation_->stop();
            iconAnimation_->deleteLater();
        }
        iconAnimation_ = new QPropertyAnimation(this, "iconSize", this);
        iconAnimation_->setDuration(140);
        iconAnimation_->setStartValue(iconSize());
        iconAnimation_->setEndValue(QSize(targetSize, targetSize));
        iconAnimation_->setEasingCurve(QEasingCurve::OutCubic);
        iconAnimation_->start(QAbstractAnimation::DeleteWhenStopped);
    }

    int baseIconSize_ = 48;
    bool motionEnabled_ = true;
    QPointer<QPropertyAnimation> iconAnimation_;
};

QToolButton *dockButton(const QString &text, const QString &tooltip, QWidget *parent,
    const QString &objectName)
{
    auto *button = new QToolButton(parent);
    button->setText(text);
    button->setToolTip(tooltip);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

} // namespace

DesktopWindow::DesktopWindow(ApplicationCatalog catalog, dak_global_state_store *continuumStore, QWidget *parent)
    : QMainWindow(parent), catalog_(std::move(catalog)), launcher_(catalog_.rootPath(), this),
      continuumStore_(continuumStore), settings_()
{
    setObjectName(QStringLiteral("dakDesktop"));
    setWindowTitle(QStringLiteral("Mora · DAK Desktop"));
    resize(1440, 900);
    setMinimumSize(800, 560);
    setStyleSheet(shellStyle());

    reducedMotion_ = settings_.value(QStringLiteral("interface/reduced_motion"), false).toBool();
    ecoVisuals_ = settings_.value(QStringLiteral("interface/eco_visuals"), false).toBool();
    const QVariantList savedNotifications = settings_.value(QStringLiteral("shell/notifications")).toList();
    for (const QVariant &entry : savedNotifications) {
        const QVariantMap item = entry.toMap();
        const QDateTime created = QDateTime::fromString(item.value(QStringLiteral("created_at")).toString(), Qt::ISODate);
        if (item.value(QStringLiteral("title")).toString().isEmpty() || !created.isValid()) continue;
        notifications_.push_back({item.value(QStringLiteral("title")).toString(),
            item.value(QStringLiteral("body")).toString(), created,
            item.value(QStringLiteral("read")).toBool()});
        if (notifications_.size() >= 30) break;
    }

    buildUi();
}

void DesktopWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (desktopGrid_ != nullptr) QTimer::singleShot(0, this, [this] { rebuildGrid(); });
}

void DesktopWindow::buildUi()
{
    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("desktopRoot"));
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    topBar_ = new QFrame(root);
    topBar_->setObjectName(QStringLiteral("topBar"));
    topBar_->setFixedHeight(58);
    auto *top = new QHBoxLayout(topBar_);
    top->setContentsMargins(14, 7, 18, 7);
    top->setSpacing(14);

    auto *settingsButton = new QPushButton(QStringLiteral("Настройки"), topBar_);
    settingsButton->setObjectName(QStringLiteral("settingsButton"));
    settingsButton->setCursor(Qt::PointingHandCursor);
    connect(settingsButton, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("setupup")); });

    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK"), topBar_);
    brand->setObjectName(QStringLiteral("brand"));
    top->addWidget(settingsButton);
    top->addSpacing(4);
    top->addWidget(brand);
    top->addStretch();

    continuumStatus_ = new QLabel(QStringLiteral("CONTINUUM / INITIALIZING"), topBar_);
    continuumStatus_->setObjectName(QStringLiteral("shellStatus"));
    continuumStatus_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    auto *statusButton = new QToolButton(topBar_);
    statusButton->setObjectName(QStringLiteral("statusButton"));
    statusButton->setText(QStringLiteral("Строка\nсостояний"));
    statusButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    statusButton->setCursor(Qt::PointingHandCursor);
    connect(statusButton, &QToolButton::clicked, this, &DesktopWindow::showSystemOverview);
    date_ = new QLabel(topBar_);
    date_->setObjectName(QStringLiteral("date"));
    clock_ = new QLabel(topBar_);
    clock_->setObjectName(QStringLiteral("clock"));
    top->addWidget(continuumStatus_);
    top->addWidget(date_);
    top->addWidget(clock_);
    top->addWidget(statusButton);
    layout->addWidget(topBar_);

    auto *desktop = new QWidget(root);
    desktop->setObjectName(QStringLiteral("desktopCanvas"));
    desktop->setStyleSheet(QStringLiteral("QWidget#desktopCanvas { background:#1E1C20; }"));
    auto *desktopLayout = new QVBoxLayout(desktop);
    desktopLayout->setContentsMargins(24, 20, 24, 8);
    desktopLayout->setSpacing(4);

    auto *scroll = new QScrollArea(desktop);
    scroll->setObjectName(QStringLiteral("desktopScroll"));
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->viewport()->setStyleSheet(QStringLiteral("background:transparent;"));
    desktopGridHost_ = new QWidget(scroll);
    desktopGridHost_->setObjectName(QStringLiteral("desktopIconGrid"));
    desktopGridHost_->setStyleSheet(QStringLiteral("background:transparent;"));
    desktopGrid_ = new QGridLayout(desktopGridHost_);
    desktopGrid_->setContentsMargins(0, 0, 0, 0);
    desktopGrid_->setHorizontalSpacing(14);
    desktopGrid_->setVerticalSpacing(12);
    desktopGrid_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    scroll->setWidget(desktopGridHost_);
    desktopLayout->addWidget(scroll, 1);

    auto *desktopFooter = new QHBoxLayout;
    auto *desktopHint = new QLabel(QStringLiteral("DAK  ·  MORA WORKSPACE"), desktop);
    desktopHint->setObjectName(QStringLiteral("desktopHint"));
    status_ = new QLabel(QStringLiteral("Готово"), desktop);
    status_->setObjectName(QStringLiteral("desktopStatus"));
    desktopFooter->addWidget(desktopHint);
    desktopFooter->addStretch();
    desktopFooter->addWidget(status_);
    desktopLayout->addLayout(desktopFooter);
    layout->addWidget(desktop, 1);

    dock_ = new QFrame(root);
    dock_->setObjectName(QStringLiteral("dock"));
    dock_->setFixedHeight(78);
    auto *dockRow = new QHBoxLayout(dock_);
    dockRow->setContentsMargins(22, 8, 22, 8);
    dockRow->setSpacing(12);

    startButton_ = dockButton(QStringLiteral("ПУСК"), QStringLiteral("Открыть каталог приложений"), dock_,
        QStringLiteral("startButton"));
    QFont startFont = startButton_->font();
    startFont.setPointSize(19);
    startFont.setBold(true);
    startButton_->setFont(startFont);
    startButton_->setMinimumWidth(116);
    startButton_->setMinimumHeight(54);
    connect(startButton_, &QToolButton::clicked, this, &DesktopWindow::showStartMenu);
    dockRow->addWidget(startButton_);

    auto *dockDivider = new QFrame(dock_);
    dockDivider->setObjectName(QStringLiteral("dockSeparator"));
    dockRow->addWidget(dockDivider);

    const auto addPinned = [this, dockRow](const QString &caption, const QString &id) {
        auto *button = dockButton(caption, caption, dock_, QStringLiteral("dockPin"));
        button->setMinimumHeight(48);
        connect(button, &QToolButton::clicked, this, [this, id] { openApplication(id); });
        dockRow->addWidget(button);
    };
    addPinned(QStringLiteral("Файлы"), QStringLiteral("files"));
    addPinned(QStringLiteral("Заметки"), QStringLiteral("notes"));
    addPinned(QStringLiteral("Калькулятор"), QStringLiteral("calculator"));

    auto *taskHost = new QWidget(dock_);
    auto *taskHostLayout = new QHBoxLayout(taskHost);
    taskHostLayout->setContentsMargins(0, 0, 0, 0);
    taskHostLayout->setSpacing(6);
    taskLayout_ = taskHostLayout;
    dockRow->addWidget(taskHost, 1);

    auto *workspaceDivider = new QFrame(dock_);
    workspaceDivider->setObjectName(QStringLiteral("dockSeparator"));
    dockRow->addWidget(workspaceDivider);
    for (int index = 0; index < 4; ++index) {
        auto *button = dockButton(QString::number(index + 1),
            QStringLiteral("Рабочее пространство %1").arg(index + 1), dock_,
            QStringLiteral("workspaceButton"));
        button->setCheckable(true);
        button->setFixedWidth(34);
        workspaceButtons_[index] = button;
        connect(button, &QToolButton::clicked, this, [this, index] { switchWorkspace(index); });
        dockRow->addWidget(button);
    }

    auto *trayDivider = new QFrame(dock_);
    trayDivider->setObjectName(QStringLiteral("dockSeparator"));
    dockRow->addWidget(trayDivider);

    auto *quickButton = dockButton(QStringLiteral("◇"), QStringLiteral("Быстрые настройки и управление окнами"), dock_,
        QStringLiteral("dockUtility"));
    notificationButton_ = dockButton(QStringLiteral("◉"), QStringLiteral("Центр уведомлений оболочки"), dock_,
        QStringLiteral("dockUtility"));
    auto *calendarButton = dockButton(QStringLiteral("▦"), QStringLiteral("Календарь"), dock_,
        QStringLiteral("dockUtility"));
    auto *systemButton = dockButton(QStringLiteral("⚙"), QStringLiteral("Состояние системы"), dock_,
        QStringLiteral("dockUtility"));
    for (QToolButton *button : {quickButton, notificationButton_, calendarButton, systemButton}) {
        button->setFixedSize(42, 48);
        dockRow->addWidget(button);
    }
    connect(quickButton, &QToolButton::clicked, this, &DesktopWindow::showQuickSettings);
    connect(notificationButton_, &QToolButton::clicked, this, &DesktopWindow::showNotifications);
    connect(calendarButton, &QToolButton::clicked, this, &DesktopWindow::showCalendar);
    connect(systemButton, &QToolButton::clicked, this, &DesktopWindow::showSystemOverview);
    layout->addWidget(dock_);

    setCentralWidget(root);
    updateWorkspaceButtons();

    auto *fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullscreen, &QShortcut::activated, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    auto *quit = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    connect(quit, &QShortcut::activated, qApp, &QApplication::quit);
    const auto focusStart = [this] { showStartMenu(); };
    auto *commandPalette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(commandPalette, &QShortcut::activated, this, focusStart);
    auto *commandPaletteSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Space), this);
    connect(commandPaletteSpace, &QShortcut::activated, this, focusStart);
    auto *commandPaletteMeta = new QShortcut(QKeySequence(Qt::META | Qt::Key_K), this);
    connect(commandPaletteMeta, &QShortcut::activated, this, focusStart);
    auto *nextWorkspace = new QShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Right), this);
    connect(nextWorkspace, &QShortcut::activated, this, [this] { switchWorkspace((currentWorkspace_ + 1) % 4); });
    auto *previousWorkspace = new QShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_Left), this);
    connect(previousWorkspace, &QShortcut::activated, this, [this] { switchWorkspace((currentWorkspace_ + 3) % 4); });

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        refreshClock();
        refreshContinuumContext();
    });
    timer->start(1000);
    auto *windowTimer = new QTimer(this);
    connect(windowTimer, &QTimer::timeout, this, &DesktopWindow::refreshManagedWindows);
    windowTimer->start(450);

    refreshClock();
    refreshContinuumContext();
    rebuildGrid();
    refreshManagedWindows();
}

void DesktopWindow::refreshClock()
{
    const QDateTime now = QDateTime::currentDateTime();
    if (clock_) clock_->setText(now.toString(QStringLiteral("HH:mm")));
    if (date_) date_->setText(now.toString(QStringLiteral("ddd. dd.MM.yyyy")));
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
        pointingDevice = pointingDevice || device->type() == QInputDevice::DeviceType::Mouse
            || device->type() == QInputDevice::DeviceType::TouchPad;
    }

    const uint64_t sourceTimestampNs = static_cast<uint64_t>(QDateTime::currentMSecsSinceEpoch()) * UINT64_C(1000000);
    // This host shell has no qualified Pytyliki processor provider yet. Unknown stays unknown.
    dak_device_context_v1 context{};
    context.struct_size = static_cast<uint32_t>(sizeof(context));
    context.status = static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE);
    context.valid_fields = DAK_DEVICE_FIELD_DISPLAY | DAK_DEVICE_FIELD_DENSITY
        | DAK_DEVICE_FIELD_KEYBOARD | DAK_DEVICE_FIELD_POINTER | DAK_DEVICE_FIELD_EXTERNAL_DISPLAY;
    context.width_px = static_cast<uint32_t>(geometry.width());
    context.height_px = static_cast<uint32_t>(geometry.height());
    context.density_dpi = static_cast<uint32_t>(dpi);
    context.hardware_keyboard = hardwareKeyboard ? 1u : 0u;
    context.pointing_device = pointingDevice ? 1u : 0u;
    context.external_display = QGuiApplication::screens().size() > 1 ? 1u : 0u;
    context.source_timestamp_ns = sourceTimestampNs;

    const dak_continuum_result published = dak_global_state_publish_device(continuumStore_, &context);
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
    case DAK_FORM_FACTOR_PHONE: nextLayout = QStringLiteral("PHONE"); break;
    case DAK_FORM_FACTOR_TABLET: nextLayout = QStringLiteral("TABLET"); break;
    case DAK_FORM_FACTOR_DESKTOP: nextLayout = QStringLiteral("DESKTOP"); break;
    default: break;
    }

    const bool gridChanged = columns != gridColumns_ || nextLayout != layoutLabel_;
    gridColumns_ = columns >= 1u && columns <= 6u ? columns : 3u;
    layoutLabel_ = nextLayout;
    QString processorSummary = QStringLiteral("CPU/MEMORY UNKNOWN");
    if (snapshot->processor.status == static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE)) {
        QStringList processorParts;
        if ((snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_LOGICAL_CPUS) != 0u)
            processorParts.push_back(QStringLiteral("%1 logical CPUs").arg(snapshot->processor.logical_cpu_count));
        if ((snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_MEMORY) != 0u) {
            const uint64_t totalMiB = snapshot->processor.memory_total_bytes / UINT64_C(1048576);
