#include "desktop_window.hpp"
#include "native_apps.hpp"
#include "dak_desktop_motion.h"

#include "desktop_scene.h"

#include <QAbstractAnimation>
#include <QApplication>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QColor>
#include <QEasingCurve>
#include <QEvent>
#include <QFont>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QEnterEvent>
#include <QDialog>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QGridLayout>
#include <QLayout>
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
#include <QPen>
#include <QPoint>
#include <QRectF>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStyle>
#include <QShortcut>
#include <QSize>
#include <QStringList>
#include <QTextCursor>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QToolButton>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>

namespace {

QString shellStyle()
{
    const dak_desktop_palette *palette = dak_desktop_default_palette();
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
    const int savedScale = std::clamp(settings_.value(QStringLiteral("interface/scale_percent"), 100).toInt(), 75, 200);
    QFont interfaceFont = QApplication::font();
    interfaceFont.setPointSizeF(10.0 * static_cast<double>(savedScale) / 100.0);
    QApplication::setFont(interfaceFont);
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
    QSettings settings;
    const QString savedTheme = settings.value(QStringLiteral("ui/natural-triad"),
        QStringLiteral("triad-1-volcanic-amber")).toString();
    const int savedIndex = theme_->findData(savedTheme);
    theme_->setCurrentIndex(savedIndex >= 0 ? savedIndex : 0);
    applyTheme();
}

void DesktopWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (desktopGrid_ != nullptr) QTimer::singleShot(0, this, [this] { rebuildGrid(); });
}

void DesktopWindow::buildUi()
{
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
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
    top->addSpacing(12);
    top->addWidget(publisher);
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

    auto *canvas = new QFrame(root);
    canvas->setObjectName(QStringLiteral("workspaceCanvas"));
    auto *canvasLayout = new QVBoxLayout(canvas);
    canvasLayout->setContentsMargins(6, 4, 6, 4);
    canvasLayout->setSpacing(12);

    auto *canvasHeading = new QHBoxLayout;
    auto *headingCopy = new QVBoxLayout;
    headingCopy->setSpacing(3);
    workspaceHeading_ = new QLabel(QStringLiteral("Добро пожаловать домой"), canvas);
    workspaceHeading_->setObjectName(QStringLiteral("workspaceHeading"));
    auto *subtitle = new QLabel(
        QStringLiteral("Приложения, инструменты и рабочие пространства Duck — в одном месте."),
        canvas);
    subtitle->setObjectName(QStringLiteral("mutedText"));
    subtitle->setWordWrap(true);
    headingCopy->addWidget(workspaceHeading_);
    headingCopy->addWidget(subtitle);
    canvasHeading->addLayout(headingCopy, 1);

    auto *focusMode = new QPushButton(QStringLiteral("Режим фокуса"), canvas);
    focusMode->setObjectName(QStringLiteral("quietButton"));
    focusMode->setMinimumHeight(40);
    focusMode->setCheckable(true);
    focusMode->setAccessibleName(QStringLiteral("Переключить режим фокуса"));
    canvasHeading->addWidget(focusMode, 0, Qt::AlignRight | Qt::AlignVCenter);
    canvasLayout->addLayout(canvasHeading);

    auto *hero = new QFrame(canvas);
    hero->setObjectName(QStringLiteral("heroCard"));
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(22, 18, 22, 18);
    heroLayout->setSpacing(16);
    auto *heroCopy = new QVBoxLayout;
    heroCopy->setSpacing(6);
    heroCopy->addWidget(makeEyebrow(QStringLiteral("MORA  /  РАБОЧАЯ СРЕДА"), hero));
    auto *heroTitle = new QLabel(QStringLiteral("Всё нужное — под рукой."), hero);
    heroTitle->setObjectName(QStringLiteral("heroTitle"));
    auto *heroText = new QLabel(
        QStringLiteral("Открывайте нативные приложения, переключайте рабочие профили и держите важные инструменты рядом."),
        hero);
    heroText->setObjectName(QStringLiteral("heroCopy"));
    heroText->setWordWrap(true);
    heroCopy->addWidget(heroTitle);
    heroCopy->addWidget(heroText);
    heroLayout->addLayout(heroCopy, 1);

    auto *heroActions = new QVBoxLayout;
    auto *catalogButton = new QPushButton(QStringLiteral("Открыть каталог"), hero);
    catalogButton->setObjectName(QStringLiteral("primaryButton"));
    catalogButton->setMinimumSize(148, 44);
    connect(catalogButton, &QPushButton::clicked, this, [this] { showLauncher(); });
    auto *overviewButton = new QPushButton(QStringLiteral("Обзор окон"), hero);
    overviewButton->setObjectName(QStringLiteral("quietButton"));
    overviewButton->setMinimumSize(148, 42);
    connect(overviewButton, &QPushButton::clicked, this, [this] { showLauncher(); });
    heroActions->addWidget(catalogButton);
    heroActions->addWidget(overviewButton);
    heroLayout->addLayout(heroActions);
    canvasLayout->addWidget(hero, 0);

    auto *catalogHeader = new QHBoxLayout;
    auto *catalogTitle = new QLabel(QStringLiteral("Приложения"), canvas);
    catalogTitle->setObjectName(QStringLiteral("sectionTitle"));
    catalogHeader->addWidget(catalogTitle);
    status_ = new QLabel(canvas);
    status_->setObjectName(QStringLiteral("mutedText"));
    catalogHeader->addStretch();
    catalogHeader->addWidget(status_);
    canvasLayout->addLayout(catalogHeader);

    auto *filters = new QHBoxLayout;
    filters->setSpacing(6);
    category_ = new QComboBox(canvas);
    category_->setObjectName(QStringLiteral("categoryFilter"));
    category_->addItems({
        QStringLiteral("Все приложения"),
        QStringLiteral("System"),
        QStringLiteral("Developer Tools"),
        QStringLiteral("Productivity"),
        QStringLiteral("Multimedia"),
        QStringLiteral("Games"),
        QStringLiteral("Tools"),
        QStringLiteral("Applications"),
        QStringLiteral("Utilities")
    });
    category_->setMinimumHeight(42);
    filters->addWidget(category_);
    filters->addStretch();
    canvasLayout->addLayout(filters);

    gridScroll_ = new QScrollArea(canvas);
    gridScroll_->setObjectName(QStringLiteral("applicationGridScroll"));
    gridScroll_->setWidgetResizable(true);
    gridScroll_->setFrameShape(QFrame::NoFrame);
    gridHost_ = new QWidget(gridScroll_);
    grid_ = new QGridLayout(gridHost_);
    grid_->setContentsMargins(4, 4, 10, 10);
    grid_->setHorizontalSpacing(14);
    grid_->setVerticalSpacing(14);
    grid_->setAlignment(Qt::AlignTop);
    emptyState_ = new QLabel(gridHost_);
    emptyState_->setObjectName(QStringLiteral("emptyState"));
    emptyState_->setAlignment(Qt::AlignCenter);
    emptyState_->setWordWrap(true);
    emptyState_->setMinimumHeight(180);
    emptyState_->hide();
    gridScroll_->setWidget(gridHost_);
    canvasLayout->addWidget(gridScroll_, 1);

    connect(focusMode, &QPushButton::toggled, this, [root, leftRail, focusMode](bool enabled) {
        leftRail->setVisible(!enabled);
        focusMode->setText(enabled ? QStringLiteral("Выйти из фокуса") : QStringLiteral("Режим фокуса"));
        root->setProperty("focusMode", enabled);
        root->style()->unpolish(root);
        root->style()->polish(root);
    });
    auto *focusEscape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(focusEscape, &QShortcut::activated, this, [focusMode] {
        if (focusMode->isChecked()) focusMode->setChecked(false);
    });
    auto *focusShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), this);
    connect(focusShortcut, &QShortcut::activated, this, [focusMode] {
        focusMode->setChecked(!focusMode->isChecked());
    });

    auto *rightRail = makeCard(root, QStringLiteral("rightOrbitRail"));
    rightRail->setMinimumWidth(214);
    rightRail->setMaximumWidth(252);
    auto *rightLayout = qobject_cast<QVBoxLayout *>(rightRail->layout());
    rightLayout->addWidget(makeEyebrow(QStringLiteral("ORBIT  /  КОНТЕКСТ"), rightRail));

    auto *catalogCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *catalogLayout = qobject_cast<QVBoxLayout *>(catalogCard->layout());
    auto *catalogCardTitle = new QLabel(QStringLiteral("Каталог"), catalogCard);
    catalogCardTitle->setObjectName(QStringLiteral("cardTitle"));
    catalogLayout->addWidget(catalogCardTitle);
    const int totalApps = catalog_.applications().size();
    auto *catalogCount = new QLabel(
        QStringLiteral("%1 записей в каталоге").arg(totalApps), catalogCard);
    catalogCount->setObjectName(QStringLiteral("mutedText"));
    catalogCount->setWordWrap(true);
    catalogLayout->addWidget(catalogCount);

    const QVector<QPair<QString, QString>> groups{
        {QStringLiteral("Система"), QStringLiteral("system")},
        {QStringLiteral("Работа"), QStringLiteral("work")},
        {QStringLiteral("Творчество"), QStringLiteral("creative")},
        {QStringLiteral("Игры"), QStringLiteral("play")}
    };
    for (const auto &group : groups) {
        int count = 0;
        for (const ApplicationInfo &entry : catalog_.applications()) {
            const QString category = entry.category.toCaseFolded();
            if ((group.second == QStringLiteral("system")
                 && (category.contains(QStringLiteral("system"))
                     || category.contains(QStringLiteral("security"))))
                || (group.second == QStringLiteral("work")
                    && (category.contains(QStringLiteral("product"))
                        || category.contains(QStringLiteral("develop"))
                        || category.contains(QStringLiteral("file"))
                        || category.contains(QStringLiteral("note"))))
                || (group.second == QStringLiteral("creative")
                    && (category.contains(QStringLiteral("audio"))
                        || category.contains(QStringLiteral("photo"))
                        || category.contains(QStringLiteral("creative"))
                        || category.contains(QStringLiteral("media"))))
                || (group.second == QStringLiteral("play")
                    && (category.contains(QStringLiteral("game"))
                        || category.contains(QStringLiteral("gaming"))))) {
                ++count;
            }
        }

        auto *row = new QWidget(catalogCard);
        auto *rowLayout = new QVBoxLayout(row);
        rowLayout->setContentsMargins(0, 4, 0, 4);
        rowLayout->setSpacing(4);
        auto *labels = new QHBoxLayout;
        auto *name = new QLabel(group.first, row);
        name->setObjectName(QStringLiteral("mutedText"));
        auto *value = new QLabel(QString::number(count), row);
        value->setAlignment(Qt::AlignRight);
        labels->addWidget(name);
        labels->addStretch();
        labels->addWidget(value);
        auto *bar = new QProgressBar(row);
        bar->setObjectName(QStringLiteral("categoryBar"));
        bar->setRange(0, qMax(1, totalApps));
        bar->setValue(count);
        bar->setTextVisible(false);
        rowLayout->addLayout(labels);
        rowLayout->addWidget(bar);
        catalogLayout->addWidget(row);
    }
    rightLayout->addWidget(catalogCard);

    auto *sessionCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *sessionLayout = qobject_cast<QVBoxLayout *>(sessionCard->layout());
    sessionLayout->addWidget(makeEyebrow(QStringLiteral("СЕССИЯ"), sessionCard));
    auto *sessionNote = new QLabel(
        QStringLiteral("Qt 6 · отдельное host-приложение. Ядро Duck пока не запускает эту оболочку как compositor-session."),
        sessionCard);
    sessionNote->setObjectName(QStringLiteral("mutedText"));
    sessionNote->setWordWrap(true);
    sessionLayout->addWidget(sessionNote);
    rightLayout->addWidget(sessionCard);

    auto *nextCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *nextLayout = qobject_cast<QVBoxLayout *>(nextCard->layout());
    auto *nextTitle = new QLabel(QStringLiteral("Быстрый старт"), nextCard);
    nextTitle->setObjectName(QStringLiteral("cardTitle"));
    nextLayout->addWidget(nextTitle);
    auto *notesButton = new QPushButton(QStringLiteral("Открыть заметки"), nextCard);
    notesButton->setMinimumHeight(42);
    connect(notesButton, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("poi")); });
    auto *settingsButton = new QPushButton(QStringLiteral("Настройки"), nextCard);
    settingsButton->setMinimumHeight(42);
    connect(settingsButton, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("setupup")); });
    nextLayout->addWidget(notesButton);
    nextLayout->addWidget(settingsButton);
    rightLayout->addWidget(nextCard);
    rightLayout->addStretch(1);

    body->addWidget(leftRail, 0);
    body->addWidget(center, 1);
    body->addWidget(rightRail, 0);
    rootLayout->addLayout(body, 1);

    auto *dock = new QFrame(root);
    dock->setObjectName(QStringLiteral("dockBar"));
    auto *dockLayout = new QHBoxLayout(dock);
    dockLayout->setContentsMargins(10, 7, 10, 7);
    dockLayout->setSpacing(5);
    auto *dockStart = new QPushButton(QStringLiteral("◈"), dock);
    dockStart->setObjectName(QStringLiteral("startButton"));
    dockStart->setFixedSize(44, 42);
    dockStart->setToolTip(QStringLiteral("Меню Duck"));
    dockStart->setAccessibleName(QStringLiteral("Меню приложений Duck"));
    connect(dockStart, &QPushButton::clicked, this, [this] { showLauncher(); });
    dockLayout->addWidget(dockStart);

    auto *dockSeparator = new QFrame(dock);
    dockSeparator->setFrameShape(QFrame::VLine);
    dockSeparator->setObjectName(QStringLiteral("shellDivider"));
    dockLayout->addWidget(dockSeparator);

    const QVector<QPair<QString, QString>> dockApps{
        {QStringLiteral("Файлы"), QStringLiteral("desktop")},
        {QStringLiteral("Заметки"), QStringLiteral("poi")},
        {QStringLiteral("Фото"), QStringLiteral("kavun")},
        {QStringLiteral("Игры"), QStringLiteral("illidia")},
        {QStringLiteral("Настройки"), QStringLiteral("setupup")},
        {QStringLiteral("Reaper"), QStringLiteral("reaper-workbench")},
        {QStringLiteral("Pytyliki"), QStringLiteral("pytyliki-workbench")}
    };
    for (const auto &entry : dockApps) {
        if (catalog_.find(entry.second) == nullptr) continue;
        auto *button = new QPushButton(entry.first, dock);
        button->setObjectName(QStringLiteral("dockApp"));
        button->setMinimumHeight(42);
        button->setAccessibleName(QStringLiteral("Открыть %1").arg(entry.first));
        const QString id = entry.second;
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        dockLayout->addWidget(button);
    }
    dockLayout->addStretch(1);

    auto *dockStatus = new QLabel(QStringLiteral("LOCAL SESSION"), dock);
    dockStatus->setObjectName(QStringLiteral("continuumStatus"));
    dockLayout->addWidget(dockStatus);
    rootLayout->addWidget(dock, 0);
    setCentralWidget(root);

    connect(search_, &QLineEdit::textChanged, this, [this](const QString &) { rebuildGrid(); });
    connect(category_, &QComboBox::currentTextChanged, this, [this](const QString &) { rebuildGrid(); });
    connect(workspaceSelector_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                if (index >= 0) setWorkspace(workspaceSelector_->itemData(index).toString());
            });

    const QString savedWorkspace = QSettings().value(QStringLiteral("desktop/workspace"), QStringLiteral("home")).toString();
    activeWorkspace_ = savedWorkspace;
    setWorkspace(activeWorkspace_);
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
    activeWorkspace_ = workspaceIds().contains(workspaceId) ? workspaceId : QStringLiteral("home");
    const int index = workspaceSelector_->findData(activeWorkspace_);
    if (index >= 0 && workspaceSelector_->currentIndex() != index)
        workspaceSelector_->setCurrentIndex(index);

    QSettings settings;
    settings.setValue(QStringLiteral("desktop/workspace"), activeWorkspace_);
    updateGreeting();
    rebuildPinnedApps();
}

QString DesktopWindow::workspaceName() const
{
    if (activeWorkspace_ == QStringLiteral("studio")) return QStringLiteral("Studio");
    if (activeWorkspace_ == QStringLiteral("play")) return QStringLiteral("Play");
    if (activeWorkspace_ == QStringLiteral("system")) return QStringLiteral("System");
    return QStringLiteral("Home");
}

void DesktopWindow::updateGreeting()
{
    if (workspaceHeading_ == nullptr) return;
    if (activeWorkspace_ == QStringLiteral("studio")) {
        workspaceHeading_->setText(QStringLiteral("Творческая студия"));
        workspaceDescription_->setText(QStringLiteral("Инструменты производства, разработки и рабочих проектов."));
    } else if (activeWorkspace_ == QStringLiteral("play")) {
        workspaceHeading_->setText(QStringLiteral("Игровое пространство"));
        workspaceDescription_->setText(QStringLiteral("Игры, контроллеры и производительность."));
    } else if (activeWorkspace_ == QStringLiteral("system")) {
        workspaceHeading_->setText(QStringLiteral("Система под контролем"));
        workspaceDescription_->setText(QStringLiteral("Настройки, безопасность и диагностика."));
    } else {
        workspaceHeading_->setText(QStringLiteral("Добро пожаловать."));
        workspaceDescription_->setText(QStringLiteral("Личное пространство для повседневной работы."));
    }
}

void DesktopWindow::rebuildPinnedApps()
{
    if (pinnedGrid_ == nullptr) return;
    while (QLayoutItem *item = pinnedGrid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }

    QStringList preferred;
    if (activeWorkspace_ == QStringLiteral("studio")) {
        preferred = {QStringLiteral("reaper-workbench"), QStringLiteral("duckcut-workbench"), QStringLiteral("ventusample-workbench"),
                     QStringLiteral("pytyliki-workbench"), QStringLiteral("poi"),
                     QStringLiteral("setupup"), QStringLiteral("kavun")};
    } else if (activeWorkspace_ == QStringLiteral("play")) {
        preferred = {QStringLiteral("illidia"), QStringLiteral("gamecharager"),
                     QStringLiteral("mora-boost"), QStringLiteral("gamepad-hardware"),
                     QStringLiteral("hardware-monitor"), QStringLiteral("unify")};
    } else if (activeWorkspace_ == QStringLiteral("system")) {
        preferred = {QStringLiteral("sestem"), QStringLiteral("setupup"),
                     QStringLiteral("security"), QStringLiteral("updates"),
                     QStringLiteral("hardware-monitor"), QStringLiteral("driver-manager")};
    } else {
        preferred = {QStringLiteral("abriganza"), QStringLiteral("poi"),
                     QStringLiteral("kavun"), QStringLiteral("orriganize"),
                     QStringLiteral("sestem"), QStringLiteral("setupup")};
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
    const uint32_t requestedColumns = snapshot->layout.grid_columns;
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
            const uint64_t availableMiB = snapshot->processor.memory_available_bytes / UINT64_C(1048576);
            processorParts.push_back(QStringLiteral("RAM %1/%2 MiB available").arg(availableMiB).arg(totalMiB));
        }
        if (!processorParts.isEmpty()) processorSummary = processorParts.join(QStringLiteral(" · "));
    }
    continuumStatus_->setText(QStringLiteral("%1 · %2 · %3 FPS").arg(layoutLabel_)
        .arg(QString::number(dpi) + QStringLiteral(" DPI"))
        .arg(snapshot->render_budget.target_frame_rate_hz));
    continuumStatus_->setToolTip(QStringLiteral("%1 × %2 px · %3 DPI · %4 · CPU/RAM: %5")
        .arg(geometry.width()).arg(geometry.height()).arg(dpi)
        .arg(hardwareKeyboard ? QStringLiteral("Keyboard") : QStringLiteral("No keyboard"))
        .arg(processorSummary));

    (void)dak_global_state_release(&view);
    if (gridChanged) rebuildGrid();
}

void DesktopWindow::rebuildGrid()
{
    while (QLayoutItem *item = desktopGrid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }

    const dak_desktop_scene_input_v1 input{
        static_cast<uint32_t>(sizeof(dak_desktop_scene_input_v1)),
        DAK_DESKTOP_SCENE_ABI_V1,
        static_cast<uint32_t>(std::max(320, width())),
        static_cast<uint32_t>(std::max(200, height())),
        static_cast<uint32_t>(std::clamp(settings_.value(QStringLiteral("interface/scale_percent"), 100).toInt(), 75, 200) * 10),
        static_cast<uint32_t>(std::min(catalog_.applications().size(), static_cast<qsizetype>(DAK_DESKTOP_SCENE_MAX_ICONS))),
        reducedMotion_ ? 1u : 0u,
        ecoVisuals_ ? 1u : 0u
    };
    dak_desktop_scene_metrics_v1 metrics{};
    if (dak_desktop_scene_calculate_v1(&input, &metrics) != DAK_DESKTOP_SCENE_OK) {
        status_->setText(QStringLiteral("Размер рабочей области не поддерживается."));
        return;
    }
    sceneMetrics_ = metrics;
    if (topBar_ != nullptr) topBar_->setFixedHeight(static_cast<int>(metrics.top_bar_height_px));
    if (dock_ != nullptr) dock_->setFixedHeight(static_cast<int>(metrics.dock_height_px));
    const int columns = static_cast<int>(std::clamp(gridColumns_, 1u, 6u));
    const int iconSize = static_cast<int>(metrics.icon_size_px);
    const int cellWidth = std::max(112, static_cast<int>(metrics.icon_cell_width_px) + 12);
    const int cellHeight = std::max(104, static_cast<int>(metrics.icon_cell_height_px));

    int visible = 0;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (visible >= static_cast<int>(DAK_DESKTOP_SCENE_MAX_ICONS)) break;
        auto *button = new MotionIconButton(desktopGridHost_, iconSize, !reducedMotion_ && !ecoVisuals_);
        button->setObjectName(QStringLiteral("desktopIcon"));
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIcon(QIcon(iconPixmap(application, iconSize)));
        button->setIconSize(QSize(iconSize, iconSize));
        button->setText(application.name);
        button->setToolTip(QStringLiteral("%1\n%2\n%3").arg(application.name, application.description, statusText(application)));
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedSize(cellWidth, cellHeight);
        connect(button, &QToolButton::clicked, this, [this, id = application.id] { openApplication(id); });
        desktopGrid_->addWidget(button, visible / columns, visible % columns, Qt::AlignTop | Qt::AlignLeft);
        ++visible;
    }

    for (int column = 0; column < columns; ++column) desktopGrid_->setColumnStretch(column, 0);
    desktopGrid_->setColumnStretch(columns, 1);
    desktopGridHost_->setMinimumWidth(columns * cellWidth + (columns - 1) * desktopGrid_->horizontalSpacing());
    status_->setText(QStringLiteral("%1 приложений  ·  %2 нативных модулей  ·  %3 подключённых запусков  ·  рабочая область %4")
        .arg(visible).arg(catalog_.nativeCount()).arg(catalog_.launchableCount()).arg(currentWorkspace_ + 1));
}

QString DesktopWindow::statusText(const ApplicationInfo &application) const
{
    if (application.state == QStringLiteral("needs-build")) return QStringLiteral("NEEDS BUILD · требуется Qt WebEngine");
    if (!application.nativeAction.isEmpty()) return QStringLiteral("NATIVE · встроенный модуль");
    if (application.installedPackage) return QStringLiteral("INSTALLED · VERIFIED · %1").arg(application.packageVersion);
    if (application.launchable) return QStringLiteral("READY · отдельный процесс");
    return QStringLiteral("NOT PORTED · спецификация / прототип");
}

void DesktopWindow::openApplication(const QString &id)
{
    if (id == QStringLiteral("mora-innovation-hub")) {
        openInnovationHub();
        return;
    }
    const ApplicationInfo *application = catalog_.find(id);
    if (application == nullptr) {
        status_->setText(QStringLiteral("Приложение не найдено в каталоге."));
        return;
    }
    status_->setText(QStringLiteral("Открывается: %1").arg(application->name));
    if (application->nativeAction == QStringLiteral("dak-system-center")) {
        showSystemCenter();
        return;
    }
    if (!application->nativeAction.isEmpty()) {
        NativeApps::open(application->nativeAction, application->id, application->name, this);
        pushNotification(application->name, QStringLiteral("Открыто нативное приложение в текущем рабочем пространстве."));
        QTimer::singleShot(60, this, &DesktopWindow::refreshManagedWindows);
        return;
    }
    if (application->launchable) {
        launchProcess(*application);
        return;
    }
    showApplicationInfo(*application);
}

void DesktopWindow::openInnovationHub()
{
    if (!innovationHub_) innovationHub_ = new MoraInnovationHub(this, continuumStore_, catalog_.rootPath());
    innovationHub_->showNormal();
    innovationHub_->raise();
    innovationHub_->activateWindow();
}

void DesktopWindow::launchProcess(const ApplicationInfo &application)
{
    if (application.installedPackage) {
        const QString details = QStringLiteral(
            "Запустить %1 версии %2?\n\nИздатель: %3\nПлатформа: %4\nSHA-256: %5\n\n"
            "Процесс запускается с правами текущего пользователя, без shell и без повышения привилегий.")
            .arg(application.name, application.packageVersion, application.packageRepository,
                 application.packageTarget, application.packageSha256);
        if (QMessageBox::question(this, QStringLiteral("Duck · Подтверждение запуска"), details,
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
    }

    QString error;
    QProcess *process = launcher_.start(application, &error);
    if (!process) {
        QMessageBox::warning(this, QStringLiteral("DAK · %1").arg(application.name), error);
        pushNotification(QStringLiteral("Не удалось запустить %1").arg(application.name), error);
        return;
    }

    const bool guiProcess = application.id == QStringLiteral("ventusample-workbench")
        || application.id == QStringLiteral("oplague-workbench")
#ifdef Q_OS_WIN
        || application.id == QStringLiteral("pytyliki-workbench")
#endif
        ;
    pushNotification(application.name, QStringLiteral("Внешний процесс запущен через каталог DAK."));
    if (guiProcess) {
        status_->setText(QStringLiteral("%1 запущено в отдельном окне.").arg(application.name));
        connect(process, &QProcess::finished, this, [this, name = application.name](int, QProcess::ExitStatus) {
            status_->setText(QStringLiteral("%1 закрыто.").arg(name));
            pushNotification(name, QStringLiteral("Приложение завершило работу."));
        });
        connect(process, &QProcess::errorOccurred, this, [this, process, name = application.name](QProcess::ProcessError) {
            if (process->state() == QProcess::NotRunning) {
                const QString message = process->errorString();
                QMessageBox::warning(this, QStringLiteral("DAK"), QStringLiteral("%1: %2").arg(name, message));
                pushNotification(QStringLiteral("Ошибка %1").arg(name), message);
            }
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
    dialog->setStyleSheet(desktopStyle());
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
    connect(process, &QProcess::readyReadStandardError, dialog, [process, output] {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(QString::fromLocal8Bit(process->readAllStandardError()));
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
        QStringLiteral("%1\n\nКатегория: %2\nID: %3\nСостояние: native-порт ещё не реализован.\n\nDAK не выдаёт браузерный прототип или историческую запись каталога за готовую нативную программу.")
            .arg(application.description, application.category, application.id));
}

void DesktopWindow::placeAndShowPanel(QDialog *panel, QWidget *anchor, int durationMs)
{
    if (panel == nullptr || anchor == nullptr) return;
    const QRect screenBounds = screen() ? screen()->availableGeometry() : QRect(0, 0, width(), height());
    const QSize availableSize(std::max(320, screenBounds.width() - 16),
        std::max(240, screenBounds.height() - 16));
    panel->setMinimumSize(QSize(320, 240));
    panel->setMaximumSize(availableSize);
    const QSize desired = panel->sizeHint().expandedTo(panel->minimumSize()).boundedTo(availableSize);
    panel->resize(desired);
    const QPoint anchorTop = anchor->mapToGlobal(QPoint(0, 0));
    const QPoint anchorBottom = anchor->mapToGlobal(QPoint(0, anchor->height()));
    int x = anchorTop.x();
    int y = anchorTop.y() - panel->height() - 12;
    if (y < screenBounds.top() + 8) y = anchorBottom.y() + 12;
    const int minimumX = screenBounds.left() + 8;
    const int minimumY = screenBounds.top() + 8;
    const int maximumX = std::max(minimumX, screenBounds.right() - panel->width() - 8);
    const int maximumY = std::max(minimumY, screenBounds.bottom() - panel->height() - 8);
    x = std::clamp(x, minimumX, maximumX);
    y = std::clamp(y, minimumY, maximumY);
    const QRect target(QPoint(x, y), panel->size());
    QRect start = target;
    start.translate(0, 12);

    if (reducedMotion_ || ecoVisuals_ || durationMs <= 0) {
        panel->setGeometry(target);
        panel->show();
        panel->raise();
        return;
    }

    auto *opacity = new QGraphicsOpacityEffect(panel);
    opacity->setOpacity(0.0);
    panel->setGraphicsEffect(opacity);
    panel->setGeometry(start);
    panel->show();
    panel->raise();

    auto *group = new QParallelAnimationGroup(panel);
    auto *geometryAnimation = new QPropertyAnimation(panel, "geometry", group);
    geometryAnimation->setDuration(durationMs);
    geometryAnimation->setStartValue(start);
    geometryAnimation->setEndValue(target);
    geometryAnimation->setEasingCurve(QEasingCurve::OutCubic);
    auto *fadeAnimation = new QPropertyAnimation(opacity, "opacity", group);
    fadeAnimation->setDuration(std::min(durationMs, 160));
    fadeAnimation->setStartValue(0.0);
    fadeAnimation->setEndValue(1.0);
    fadeAnimation->setEasingCurve(QEasingCurve::OutQuad);
    group->addAnimation(geometryAnimation);
    group->addAnimation(fadeAnimation);
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void DesktopWindow::closePanel(QPointer<QDialog> &panel)
{
    if (!panel) return;
    QDialog *target = panel.data();
    panel.clear();
    if (reducedMotion_ || ecoVisuals_) {
        target->close();
        return;
    }
    auto *effect = qobject_cast<QGraphicsOpacityEffect *>(target->graphicsEffect());
    if (effect == nullptr) {
        effect = new QGraphicsOpacityEffect(target);
        target->setGraphicsEffect(effect);
    }
    auto *fade = new QPropertyAnimation(effect, "opacity", target);
    fade->setDuration(110);
    fade->setStartValue(effect->opacity());
    fade->setEndValue(0.0);
    fade->setEasingCurve(QEasingCurve::InQuad);
    connect(fade, &QPropertyAnimation::finished, target, &QDialog::close);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

void DesktopWindow::showStartMenu()
{
    if (startPanel_) {
        closePanel(startPanel_);
        return;
    }
    auto *panel = createShellPanel(this, QStringLiteral("start"), QStringLiteral("Приложения DAK"),
        QStringLiteral("Нативные модули, доступные процессы и каталог экосистемы."));
    startPanel_ = panel;
    panel->setFixedSize(520, 620);
    auto *layout = qobject_cast<QVBoxLayout *>(panel->layout());
    auto *search = new QLineEdit(panel);
    search->setObjectName(QStringLiteral("panelSearch"));
    search->setPlaceholderText(QStringLiteral("Найти приложение или действие…"));
    auto *list = new QListWidget(panel);
    list->setObjectName(QStringLiteral("appList"));
    list->setSpacing(2);
    list->setUniformItemSizes(true);
    for (const ApplicationInfo &application : catalog_.applications()) {
        auto *item = new QListWidgetItem(QIcon(iconPixmap(application, 28)), application.name, list);
        item->setData(Qt::UserRole, application.id);
        item->setData(Qt::UserRole + 1, application.description);
        item->setData(Qt::UserRole + 2, application.category);
        item->setToolTip(QStringLiteral("%1\n%2").arg(application.description, statusText(application)));
    }
    layout->addWidget(search);
    layout->addWidget(list, 1);
    auto *footer = new QLabel(QStringLiteral("Ctrl+K  ·  Поиск   /   Ctrl+Alt+← →  ·  Рабочие пространства"), panel);
    footer->setObjectName(QStringLiteral("panelSubtitle"));
    layout->addWidget(footer);
    connect(search, &QLineEdit::textChanged, list, [list](const QString &query) {
        const QString needle = query.trimmed().toCaseFolded();
        for (int i = 0; i < list->count(); ++i) {
            QListWidgetItem *item = list->item(i);
            item->setHidden(!needle.isEmpty() && !item->text().toCaseFolded().contains(needle)
                && !item->data(Qt::UserRole).toString().toCaseFolded().contains(needle)
                && !item->data(Qt::UserRole + 1).toString().toCaseFolded().contains(needle)
                && !item->data(Qt::UserRole + 2).toString().toCaseFolded().contains(needle));
        }
    });
    const auto launchSelected = [this, list] {
        QListWidgetItem *item = list->currentItem();
        if (item == nullptr) return;
        const QString id = item->data(Qt::UserRole).toString();
        closePanel(startPanel_);
        openApplication(id);
    };
    connect(list, &QListWidget::itemActivated, panel, [launchSelected](QListWidgetItem *) { launchSelected(); });
    connect(search, &QLineEdit::returnPressed, panel, launchSelected);
    connect(search, &QLineEdit::textChanged, panel, [list](const QString &) {
        int firstVisible = -1;
        for (int i = 0; i < list->count(); ++i) {
            if (!list->item(i)->isHidden()) {
                firstVisible = i;
                break;
            }
        }
        list->setCurrentRow(firstVisible);
    });
    placeAndShowPanel(panel, startButton_, static_cast<int>(sceneMetrics_.menu_duration_ms));
    search->setFocus(Qt::PopupFocusReason);
}

void DesktopWindow::showQuickSettings()
{
    if (quickPanel_) {
        closePanel(quickPanel_);
        return;
    }
    auto *panel = createShellPanel(this, QStringLiteral("quick-settings"), QStringLiteral("Быстрые настройки"),
        QStringLiteral("Параметры оболочки сохраняются локально. Изменения оборудования не выполняются автоматически."));
    quickPanel_ = panel;
    panel->setFixedSize(420, 650);
    auto *layout = qobject_cast<QVBoxLayout *>(panel->layout());

    auto *motion = new QCheckBox(QStringLiteral("Сокращённое движение и эффекты"), panel);
    motion->setChecked(reducedMotion_);
    auto *eco = new QCheckBox(QStringLiteral("Эко-режим визуальных эффектов"), panel);
    eco->setChecked(ecoVisuals_);
    layout->addWidget(motion);
    layout->addWidget(eco);
    auto *separator = new QFrame(panel);
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet(QStringLiteral("color:#E1DFDF;"));
    layout->addWidget(separator);

    auto *scaleRow = new QWidget(panel);
    auto *scaleLayout = new QHBoxLayout(scaleRow);
    scaleLayout->setContentsMargins(0, 0, 0, 0);
    auto *scaleLabel = new QLabel(QStringLiteral("Масштаб интерфейса"), scaleRow);
    scaleLabel->setObjectName(QStringLiteral("panelSubtitle"));
    auto *scale = new QComboBox(scaleRow);
    scale->addItems({QStringLiteral("75%"), QStringLiteral("85%"), QStringLiteral("90%"),
        QStringLiteral("100%"), QStringLiteral("110%"), QStringLiteral("125%"),
        QStringLiteral("150%"), QStringLiteral("175%"), QStringLiteral("200%")});
    const int savedScale = std::clamp(settings_.value(QStringLiteral("interface/scale_percent"), 100).toInt(), 75, 200);
    const int scaleIndex = scale->findText(QStringLiteral("%1%").arg(savedScale));
    if (scaleIndex >= 0) scale->setCurrentIndex(scaleIndex);
    scaleLayout->addWidget(scaleLabel, 1);
    scaleLayout->addWidget(scale);
    layout->addWidget(scaleRow);
    connect(scale, &QComboBox::currentTextChanged, this, [this](const QString &value) {
        QString digits = value;
        digits.remove('%');
        bool ok = false;
        const int percent = digits.toInt(&ok);
        if (!ok || percent < 75 || percent > 200) return;
        settings_.setValue(QStringLiteral("interface/scale_percent"), percent);
        QFont font = QApplication::font();
        font.setPointSizeF(10.0 * static_cast<double>(percent) / 100.0);
        QApplication::setFont(font);
        rebuildGrid();
    });

    const auto addAction = [layout, panel](const QString &caption, const std::function<void()> &action) {
        auto *button = panelButton(caption, panel);
        layout->addWidget(button);
        QObject::connect(button, &QPushButton::clicked, panel, action);
    };
    addAction(QStringLiteral("Разложить окна плиткой"), [this] { arrangeManagedWindows(false); });
    addAction(QStringLiteral("Разложить окна каскадом"), [this] { arrangeManagedWindows(true); });
    addAction(QStringLiteral("Свернуть все окна"), [this] { minimizeManagedWindows(); });
    addAction(QStringLiteral("Восстановить окна"), [this] { restoreManagedWindows(); });
    addAction(QStringLiteral("Открыть системные настройки"), [this] { openApplication(QStringLiteral("setupup")); });
    addAction(QStringLiteral("Аудио и маршрутизация"), [this] { openApplication(QStringLiteral("audio-routing")); });
    addAction(QStringLiteral("Монитор GPU / NPU"), [this] { openApplication(QStringLiteral("hardware-monitor")); });
    addAction(QStringLiteral("Подключённые устройства"), [this] { openApplication(QStringLiteral("driver-manager")); });
    layout->addStretch();

    connect(motion, &QCheckBox::toggled, this, [this](bool checked) {
        reducedMotion_ = checked;
        settings_.setValue(QStringLiteral("interface/reduced_motion"), checked);
        rebuildGrid();
        pushNotification(QStringLiteral("Анимация оболочки"), checked
            ? QStringLiteral("Сокращённое движение включено.")
            : QStringLiteral("Полная анимация оболочки включена."));
    });
    connect(eco, &QCheckBox::toggled, this, [this](bool checked) {
        ecoVisuals_ = checked;
        settings_.setValue(QStringLiteral("interface/eco_visuals"), checked);
        rebuildGrid();
        pushNotification(QStringLiteral("Эко-режим"), checked
            ? QStringLiteral("Эффекты и переходы отключены.")
            : QStringLiteral("Стандартные эффекты восстановлены."));
    });
    QWidget *anchor = qobject_cast<QWidget *>(sender());
    if (anchor == nullptr) anchor = startButton_;
    placeAndShowPanel(panel, anchor, static_cast<int>(sceneMetrics_.menu_duration_ms));
}

void DesktopWindow::showNotifications()
{
    if (notificationPanel_) {
        closePanel(notificationPanel_);
        return;
    }
    auto *panel = createShellPanel(this, QStringLiteral("notifications"), QStringLiteral("Уведомления"),
        QStringLiteral("Локальные события этой оболочки. Системная доставка уведомлений ядром DAK пока не заявляется."));
    notificationPanel_ = panel;
    panel->setFixedSize(420, 520);
    auto *layout = qobject_cast<QVBoxLayout *>(panel->layout());
    auto *list = new QListWidget(panel);
    list->setObjectName(QStringLiteral("notificationList"));
    for (ShellNotification &notification : notifications_) {
        const QString marker = notification.read ? QStringLiteral("○") : QStringLiteral("●");
        const QString itemText = QStringLiteral("%1  %2\n%3\n%4")
            .arg(marker).arg(notification.title).arg(notification.body)
            .arg(notification.createdAt.toString(QStringLiteral("dd.MM  HH:mm")));
        auto *item = new QListWidgetItem(itemText, list);
        item->setData(Qt::UserRole, notification.createdAt.toString(Qt::ISODate));
    }
    if (notifications_.isEmpty()) {
        auto *item = new QListWidgetItem(QStringLiteral("Пока нет уведомлений."), list);
        item->setFlags(Qt::NoItemFlags);
    }
    layout->addWidget(list, 1);
    auto *actions = new QHBoxLayout;
    auto *markRead = panelButton(QStringLiteral("Отметить прочитанными"), panel);
    auto *clear = panelButton(QStringLiteral("Очистить"), panel);
    actions->addWidget(markRead);
    actions->addWidget(clear);
    layout->addLayout(actions);
    connect(markRead, &QPushButton::clicked, panel, [this, list] {
        for (ShellNotification &notification : notifications_) notification.read = true;
        persistNotifications();
        for (int i = 0; i < list->count(); ++i) {
            QString text = list->item(i)->text();
            if (text.startsWith(QStringLiteral("●"))) text.replace(0, 1, QStringLiteral("○"));
            list->item(i)->setText(text);
        }
    });
    connect(clear, &QPushButton::clicked, panel, [this, list] {
        notifications_.clear();
        persistNotifications();
        list->clear();
        list->addItem(QStringLiteral("Пока нет уведомлений."));
    });
    QWidget *anchor = qobject_cast<QWidget *>(sender());
    if (anchor == nullptr) anchor = startButton_;
    placeAndShowPanel(panel, anchor, static_cast<int>(sceneMetrics_.menu_duration_ms));
}

void DesktopWindow::showCalendar()
{
    if (calendarPanel_) {
        closePanel(calendarPanel_);
        return;
    }
    auto *panel = createShellPanel(this, QStringLiteral("calendar"), QStringLiteral("Календарь"),
        QStringLiteral("Локальная дата и календарная сетка системы."));
    calendarPanel_ = panel;
    panel->setFixedSize(360, 410);
    auto *layout = qobject_cast<QVBoxLayout *>(panel->layout());
    auto *calendar = new QCalendarWidget(panel);
    calendar->setSelectedDate(QDate::currentDate());
    calendar->setGridVisible(true);
    layout->addWidget(calendar, 1);
    QWidget *anchor = qobject_cast<QWidget *>(sender());
    if (anchor == nullptr) anchor = startButton_;
    placeAndShowPanel(panel, anchor, static_cast<int>(sceneMetrics_.menu_duration_ms));
}

void DesktopWindow::showSystemOverview()
{
    openApplication(QStringLiteral("sestem"));
}

void DesktopWindow::pushNotification(const QString &title, const QString &body)
{
    notifications_.prepend({title.left(120), body.left(512), QDateTime::currentDateTime(), false});
    while (notifications_.size() > 30) notifications_.removeLast();
    persistNotifications();
    if (status_) status_->setText(title);
    if (notificationButton_ != nullptr && !reducedMotion_ && !ecoVisuals_ && sceneMetrics_.attention_duration_ms > 0u) {
        auto *effect = qobject_cast<QGraphicsOpacityEffect *>(notificationButton_->graphicsEffect());
        if (effect == nullptr) {
            effect = new QGraphicsOpacityEffect(notificationButton_);
            notificationButton_->setGraphicsEffect(effect);
        }
        const auto previous = notificationButton_->findChildren<QPropertyAnimation *>(QStringLiteral("notificationAttention"));
        for (QPropertyAnimation *animation : previous) {
            animation->stop();
            animation->deleteLater();
        }
        auto *pulse = new QPropertyAnimation(effect, "opacity", notificationButton_);
        pulse->setObjectName(QStringLiteral("notificationAttention"));
        pulse->setDuration(static_cast<int>(sceneMetrics_.attention_duration_ms));
        pulse->setKeyValueAt(0.0, 0.55);
        pulse->setKeyValueAt(0.35, 1.0);
        pulse->setKeyValueAt(0.65, 0.72);
        pulse->setKeyValueAt(1.0, 1.0);
        pulse->setEasingCurve(QEasingCurve::InOutSine);
        pulse->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

void DesktopWindow::persistNotifications()
{
    QVariantList saved;
    saved.reserve(notifications_.size());
    for (const ShellNotification &notification : notifications_) {
        QVariantMap item;
        item.insert(QStringLiteral("title"), notification.title);
        item.insert(QStringLiteral("body"), notification.body);
        item.insert(QStringLiteral("created_at"), notification.createdAt.toString(Qt::ISODate));
        item.insert(QStringLiteral("read"), notification.read);
        saved.push_back(item);
    }
    settings_.setValue(QStringLiteral("shell/notifications"), saved);
}

void DesktopWindow::refreshManagedWindows()
{
    for (QWidget *candidate : QApplication::topLevelWidgets()) {
        if (candidate == nullptr || candidate == this || qobject_cast<QDialog *>(candidate) == nullptr
            || candidate->parentWidget() != this || candidate->property("dak.shell.panel").toBool()) continue;

        bool known = false;
        for (const ManagedWindow &entry : managedWindows_) {
            if (entry.window == candidate) {
                known = true;
                break;
            }
        }
        if (known) continue;

        candidate->setProperty("dak.workspace", currentWorkspace_);
        candidate->setProperty("dak.restore_visible", true);
        QWidget *taskHost = taskLayout_->parentWidget();
        auto *button = dockButton(candidate->windowTitle().isEmpty() ? QStringLiteral("Окно") : candidate->windowTitle(),
            candidate->windowTitle(), taskHost, QStringLiteral("dockTask"));
        button->setCheckable(true);
        button->setMaximumWidth(170);
        button->setMinimumHeight(48);
        const QPointer<QWidget> guarded(candidate);
        connect(button, &QToolButton::clicked, this, [this, guarded] {
            if (!guarded) return;
            const int workspace = guarded->property("dak.workspace").toInt();
            if (workspace != currentWorkspace_) switchWorkspace(workspace);
            if (guarded->isVisible() && !guarded->isMinimized() && guarded->isActiveWindow()) {
                guarded->showMinimized();
            } else {
                guarded->showNormal();
                guarded->raise();
                guarded->activateWindow();
            }
        });
        taskLayout_->addWidget(button);
        managedWindows_.push_back({candidate, button});
    }

    for (int index = managedWindows_.size() - 1; index >= 0; --index) {
        ManagedWindow &entry = managedWindows_[index];
        if (!entry.window) {
            if (entry.taskButton) entry.taskButton->deleteLater();
            managedWindows_.removeAt(index);
            continue;
        }
        const bool visibleOnWorkspace = entry.window->property("dak.workspace").toInt() == currentWorkspace_;
        if (entry.taskButton) {
            entry.taskButton->setVisible(visibleOnWorkspace);
            entry.taskButton->setText(entry.window->windowTitle().isEmpty()
                ? QStringLiteral("Окно") : entry.window->windowTitle().left(22));
            entry.taskButton->setChecked(visibleOnWorkspace && entry.window->isVisible()
                && !entry.window->isMinimized() && entry.window->isActiveWindow());
        }
    }
}

void DesktopWindow::switchWorkspace(int workspace)
{
    if (workspace < 0 || workspace >= 4 || workspace == currentWorkspace_) return;
    const int previous = currentWorkspace_;
    for (ManagedWindow &entry : managedWindows_) {
        if (!entry.window) continue;
        const int assigned = entry.window->property("dak.workspace").toInt();
        if (assigned == previous) {
            entry.window->setProperty("dak.was_minimized", entry.window->isMinimized());
            entry.window->setProperty("dak.restore_visible", entry.window->isVisible() || entry.window->isMinimized());
            entry.window->hide();
        }
    }
    currentWorkspace_ = workspace;
    for (ManagedWindow &entry : managedWindows_) {
        if (!entry.window || entry.window->property("dak.workspace").toInt() != currentWorkspace_
            || !entry.window->property("dak.restore_visible").toBool()) continue;
        if (entry.window->property("dak.was_minimized").toBool()) entry.window->showMinimized();
        else entry.window->show();
    }
    updateWorkspaceButtons();
    rebuildGrid();
    refreshManagedWindows();
    pushNotification(QStringLiteral("Рабочее пространство %1").arg(workspace + 1),
        QStringLiteral("Активировано пространство %1 из 4.").arg(workspace + 1));
}

void DesktopWindow::updateWorkspaceButtons()
{
    for (int index = 0; index < 4; ++index) {
        if (workspaceButtons_[index]) workspaceButtons_[index]->setChecked(index == currentWorkspace_);
    }
}

void DesktopWindow::animateWindowGeometry(QWidget *window, const QRect &target, int durationMs)
{
    if (window == nullptr) return;
    if (reducedMotion_ || ecoVisuals_ || durationMs <= 0) {
        window->setGeometry(target);
        return;
    }
    auto *animation = new QPropertyAnimation(window, "geometry", window);
    animation->setDuration(durationMs);
    animation->setStartValue(window->geometry());
    animation->setEndValue(target);
    animation->setEasingCurve(QEasingCurve::InOutCubic);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void DesktopWindow::arrangeManagedWindows(bool cascade)
{
    QVector<QPointer<QWidget>> windows;
    for (const ManagedWindow &entry : managedWindows_) {
        if (entry.window && entry.window->property("dak.workspace").toInt() == currentWorkspace_)
            windows.push_back(entry.window);
    }
    if (windows.isEmpty()) {
        pushNotification(QStringLiteral("Управление окнами"), QStringLiteral("В текущем рабочем пространстве нет открытых окон."));
        return;
    }

    const QRect display = screen() ? screen()->availableGeometry() : geometry();
    dak_desktop_scene_input_v1 input{
        static_cast<uint32_t>(sizeof(dak_desktop_scene_input_v1)), DAK_DESKTOP_SCENE_ABI_V1,
        static_cast<uint32_t>(std::max(320, display.width())), static_cast<uint32_t>(std::max(200, display.height())),
        static_cast<uint32_t>(std::clamp(settings_.value(QStringLiteral("interface/scale_percent"), 100).toInt(), 75, 200) * 10),
        static_cast<uint32_t>(std::min(catalog_.applications().size(), static_cast<qsizetype>(DAK_DESKTOP_SCENE_MAX_ICONS))),
        reducedMotion_ ? 1u : 0u, ecoVisuals_ ? 1u : 0u
    };
    dak_desktop_scene_metrics_v1 metrics{};
    if (dak_desktop_scene_calculate_v1(&input, &metrics) != DAK_DESKTOP_SCENE_OK) {
        pushNotification(QStringLiteral("Управление окнами"), QStringLiteral("Недостаточно места для безопасной раскладки."));
        return;
    }

    const int count = windows.size();
    const int columns = cascade ? 1 : std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<double>(count)))));
    const int rows = cascade ? 1 : (count + columns - 1) / columns;
    const int margin = static_cast<int>(metrics.outer_margin_px);
    const int top = static_cast<int>(metrics.work_area_top_px) + margin;
    const int bottom = display.height() - static_cast<int>(metrics.dock_height_px) - margin;
    const int availableWidth = std::max(1, display.width() - margin * 2);
    const int availableHeight = std::max(1, bottom - top);
    const int cellWidth = std::max(320, availableWidth / columns);
    const int cellHeight = std::max(220, availableHeight / rows);
    for (int index = 0; index < count; ++index) {
        QWidget *window = windows[index].data();
        if (!window) continue;
        dak_desktop_scene_rect_v1 requested{};
        if (cascade) {
            requested = {margin + (index % 8) * 34, top + (index % 8) * 30, 780, 540};
        } else {
            requested = {(index % columns) * cellWidth + margin,
                (index / columns) * cellHeight + top,
                cellWidth - 10, cellHeight - 10};
        }
        dak_desktop_scene_rect_v1 clamped{};
        if (dak_desktop_scene_clamp_window_v1(&metrics, &requested, 320u, 220u, &clamped) != DAK_DESKTOP_SCENE_OK)
            continue;
        const QRect target(display.left() + clamped.x, display.top() + clamped.y, clamped.width, clamped.height);
        window->showNormal();
        animateWindowGeometry(window, target, static_cast<int>(metrics.window_duration_ms));
    }
    pushNotification(QStringLiteral("Управление окнами"), cascade
        ? QStringLiteral("Окна расположены каскадом.") : QStringLiteral("Окна разложены плиткой."));
}

void DesktopWindow::minimizeManagedWindows()
{
    int count = 0;
    for (const ManagedWindow &entry : managedWindows_) {
        if (entry.window && entry.window->property("dak.workspace").toInt() == currentWorkspace_
            && entry.window->isVisible()) {
            entry.window->showMinimized();
            ++count;
        }
    }
    pushNotification(QStringLiteral("Управление окнами"), QStringLiteral("Свёрнуто окон: %1.").arg(count));
}

void DesktopWindow::restoreManagedWindows()
{
    int count = 0;
    for (const ManagedWindow &entry : managedWindows_) {
        if (!entry.window || entry.window->property("dak.workspace").toInt() != currentWorkspace_) continue;
        entry.window->showNormal();
        ++count;
    }
    pushNotification(QStringLiteral("Управление окнами"), QStringLiteral("Восстановлено окон: %1.").arg(count));
}
