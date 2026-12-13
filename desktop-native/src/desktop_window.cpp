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
