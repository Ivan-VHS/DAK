#include "window_taskbar.hpp"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QFrame>
#include <QLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScreen>
#include <QShortcut>
#include <QSizePolicy>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cmath>

namespace {
bool isTaskbarWindow(const QWidget *window, const QWidget *shellWindow)
{
    if (window == nullptr || window == shellWindow || !window->isWindow() || !window->isVisible()) {
        return false;
    }

    const Qt::WindowType type = window->windowType();
    if (type == Qt::ToolTip || type == Qt::SplashScreen || type == Qt::Tool || type == Qt::Popup) {
        return false;
    }

    if (window->property("moraTaskbarIgnore").toBool()) {
        return false;
    }

    return !window->windowTitle().trimmed().isEmpty();
}

QString taskLabel(const QWidget *window)
{
    const QString title = window->windowTitle().simplified();
    return title.size() > 24 ? title.left(22) + QStringLiteral("…") : title;
}
}

WindowTaskbarController::WindowTaskbarController(QWidget *shellWindow, QWidget *parent)
    : QObject(parent),
      shellWindow_(shellWindow)
{
    auto *root = new QFrame(parent);
    widget_ = root;
    root->setObjectName(QStringLiteral("moraRunningWindows"));
    root->setFrameShape(QFrame::NoFrame);
    root->setMinimumWidth(150);
    root->setMinimumHeight(42);

    auto *layout = new QHBoxLayout(root);
    layout->setContentsMargins(4, 0, 4, 0);
    layout->setSpacing(7);

    auto *heading = new QLabel(QStringLiteral("ОКНА"), root);
    heading->setObjectName(QStringLiteral("windowTaskbarHeading"));
    heading->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
    layout->addWidget(heading);

    auto *scroll = new QScrollArea(root);
    scroll->setObjectName(QStringLiteral("windowTaskbarScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(false);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumHeight(36);
    scroll->setMaximumHeight(40);

    auto *contents = new QWidget(scroll);
    contents->setObjectName(QStringLiteral("windowTaskbarButtons"));
    contents->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    windowLayout_ = new QHBoxLayout(contents);
    windowLayout_->setContentsMargins(0, 0, 0, 0);
    windowLayout_->setSpacing(5);
    windowLayout_->setSizeConstraint(QLayout::SetMinimumSize);

    emptyState_ = new QLabel(QStringLiteral("Нет открытых окон"), contents);
    emptyState_->setObjectName(QStringLiteral("windowTaskbarEmpty"));
    windowLayout_->addWidget(emptyState_);
    scroll->setWidget(contents);
    layout->addWidget(scroll, 1);

    auto *more = new QToolButton(root);
    more->setObjectName(QStringLiteral("windowTaskbarMenu"));
    more->setText(QStringLiteral("⋯"));
    more->setToolTip(QStringLiteral("Управление окнами"));
    more->setPopupMode(QToolButton::InstantPopup);
    auto *menu = new QMenu(more);
    QAction *minimize = menu->addAction(QStringLiteral("Свернуть все окна"));
    QAction *restore = menu->addAction(QStringLiteral("Восстановить все окна"));
    menu->addSeparator();
    QAction *cascade = menu->addAction(QStringLiteral("Разложить каскадом"));
    QAction *tile = menu->addAction(QStringLiteral("Разложить рядом"));
    more->setMenu(menu);
    connect(minimize, &QAction::triggered, this, [this] { minimizeAll(); });
    connect(restore, &QAction::triggered, this, [this] { restoreAll(); });
    connect(cascade, &QAction::triggered, this, [this] { arrangeCascade(); });
    connect(tile, &QAction::triggered, this, [this] { arrangeTiled(); });
    layout->addWidget(more);

    root->setStyleSheet(QStringLiteral(
        "QFrame#moraRunningWindows { background:transparent; border:0; }"
        "QLabel#windowTaskbarHeading { color:#E8C900; font-size:9px; font-weight:900; letter-spacing:1px; padding:0 4px; }"
        "QLabel#windowTaskbarEmpty { color:#A5A5A5; font-size:10px; padding:0 8px; }"
        "QToolButton#windowTaskbarMenu { color:#F4F4F4; background:#242424; border:1px solid #474747; border-radius:8px; min-width:30px; min-height:30px; font-size:18px; }"
        "QToolButton#windowTaskbarMenu:hover { border-color:#E8C900; }"
        "QToolButton#windowTaskButton { color:#F4F4F4; background:#242424; border:1px solid #474747; border-radius:8px; min-width:94px; max-width:200px; min-height:30px; padding:3px 10px; text-align:left; }"
        "QToolButton#windowTaskButton:hover { background:#333333; border-color:#E8C900; }"
        "QToolButton#windowTaskButton:checked { color:#FFE65A; background:#35321F; border-color:#E8C900; }"
    ));

    if (qApp != nullptr) {
        qApp->installEventFilter(this);
    }

    auto *timer = new QTimer(this);
    timer->setInterval(700);
    connect(timer, &QTimer::timeout, this, [this] { refreshNow(); });
    timer->start();

    if (shellWindow != nullptr) {
        auto *cycle = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+Tab")), shellWindow);
        cycle->setContext(Qt::ApplicationShortcut);
        connect(cycle, &QShortcut::activated, this, [this] { activateNext(); });
    }

    refreshNow();
}

QWidget *WindowTaskbarController::widget() const noexcept
{
    return widget_.data();
}

int WindowTaskbarController::windowCount() const noexcept
{
    return static_cast<int>(windows_.size());
}

QVector<QPointer<QWidget>> WindowTaskbarController::visibleWindows() const
{
    QVector<QPointer<QWidget>> result;
    constexpr qsizetype maximumManagedWindows = 64;
    for (QWidget *window : QApplication::topLevelWidgets()) {
        if (isTaskbarWindow(window, shellWindow_)) {
            result.push_back(QPointer<QWidget>(window));
            if (result.size() >= maximumManagedWindows) {
                break;
            }
        }
    }
    return result;
}

void WindowTaskbarController::refreshNow()
{
    if (widget_.isNull()) {
        return;
    }

    windows_ = visibleWindows();
    rebuildButtons();
}

void WindowTaskbarController::rebuildButtons()
{
    if (windowLayout_ == nullptr || emptyState_ == nullptr) {
        return;
    }

    while (QLayoutItem *item = windowLayout_->takeAt(0)) {
        if (QWidget *oldWidget = item->widget()) {
            if (oldWidget != emptyState_) {
                delete oldWidget;
            }
        }
        delete item;
    }

    emptyState_->setVisible(windows_.isEmpty());
    windowLayout_->addWidget(emptyState_);

    for (const QPointer<QWidget> &entry : windows_) {
        if (entry.isNull()) {
            continue;
        }

        const QPointer<QWidget> target = entry;
        auto *button = new QToolButton(widget_);
        button->setObjectName(QStringLiteral("windowTaskButton"));
        button->setText(taskLabel(target));
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setCheckable(true);
        button->setChecked(target->isActiveWindow());
        button->setToolTip(target->windowTitle()
            + QStringLiteral("\nНажми, чтобы переключиться или свернуть окно."));
        button->setContextMenuPolicy(Qt::CustomContextMenu);

        connect(button, &QToolButton::clicked, this, [this, target] {
            if (target.isNull()) {
                refreshNow();
                return;
            }

            if (target->isMinimized()) {
                target->showNormal();
                target->raise();
                target->activateWindow();
            } else if (target->isActiveWindow()) {
                target->showMinimized();
            } else {
                activate(target);
            }
            QTimer::singleShot(0, this, [this] { refreshNow(); });
        });

        connect(button, &QToolButton::customContextMenuRequested, this,
                [this, target, button](const QPoint &position) {
            if (target.isNull()) {
                return;
            }
            QMenu context(button);
            QAction *restore = context.addAction(QStringLiteral("Вернуть"));
            QAction *minimize = context.addAction(QStringLiteral("Свернуть"));
            QAction *maximize = context.addAction(QStringLiteral("Развернуть"));
            context.addSeparator();
            QAction *close = context.addAction(QStringLiteral("Закрыть окно"));
            QAction *chosen = context.exec(button->mapToGlobal(position));
            if (chosen == restore) {
                target->showNormal();
                activate(target);
            } else if (chosen == minimize) {
                target->showMinimized();
            } else if (chosen == maximize) {
                target->showMaximized();
                activate(target);
            } else if (chosen == close) {
                target->close();
            }
            QTimer::singleShot(0, this, [this] { refreshNow(); });
        });

        windowLayout_->addWidget(button);
    }

    if (QWidget *contents = windowLayout_->parentWidget()) {
        contents->adjustSize();
    }
}

void WindowTaskbarController::activate(QWidget *window)
{
    if (window == nullptr) {
        return;
    }
    if (window->isMinimized()) {
        window->showNormal();
    } else if (!window->isVisible()) {
        window->show();
    }
    window->raise();
    window->activateWindow();
}

void WindowTaskbarController::minimizeAll()
{
    for (const QPointer<QWidget> &entry : visibleWindows()) {
        if (!entry.isNull()) {
            entry->showMinimized();
        }
    }
    QTimer::singleShot(0, this, [this] { refreshNow(); });
}

void WindowTaskbarController::restoreAll()
{
    for (const QPointer<QWidget> &entry : visibleWindows()) {
        if (!entry.isNull() && entry->isMinimized()) {
            entry->showNormal();
        }
    }
    QTimer::singleShot(0, this, [this] { refreshNow(); });
}

void WindowTaskbarController::arrangeCascade()
{
    if (shellWindow_.isNull()) {
        return;
    }
    QVector<QPointer<QWidget>> targets = visibleWindows();
    if (targets.isEmpty()) {
        return;
    }

    QScreen *screen = shellWindow_->screen();
    if (screen == nullptr) {
        screen = QApplication::primaryScreen();
    }
    if (screen == nullptr) {
        return;
    }

    const QRect area = screen->availableGeometry();
    const int width = qBound(1, (area.width() * 4) / 5, area.width());
    const int height = qBound(1, (area.height() * 4) / 5, area.height());
    constexpr int offset = 28;

    for (int index = 0; index < targets.size(); ++index) {
        QWidget *window = targets.at(index);
        if (window == nullptr) {
            continue;
        }
        window->showNormal();
        const int x = area.left() + 18 + (index % 8) * offset;
        const int y = area.top() + 18 + (index % 8) * offset;
        window->setGeometry(x, y, width, height);
        window->raise();
    }
    refreshNow();
}

void WindowTaskbarController::arrangeTiled()
{
    if (shellWindow_.isNull()) {
        return;
    }
    QVector<QPointer<QWidget>> targets = visibleWindows();
    if (targets.isEmpty()) {
        return;
    }

    QScreen *screen = shellWindow_->screen();
    if (screen == nullptr) {
        screen = QApplication::primaryScreen();
    }
    if (screen == nullptr) {
        return;
    }

    const QRect area = screen->availableGeometry();
    const int count = static_cast<int>(targets.size());
    const int columns = static_cast<int>(std::ceil(std::sqrt(static_cast<double>(count))));
    const int rows = (count + columns - 1) / columns;
    const int cellWidth = qMax(1, area.width() / columns);
    const int cellHeight = qMax(1, area.height() / rows);

    for (int index = 0; index < count; ++index) {
        QWidget *window = targets.at(index);
        if (window == nullptr) {
            continue;
        }
        const int column = index % columns;
        const int row = index / columns;
        window->showNormal();
        window->setGeometry(area.left() + column * cellWidth,
                            area.top() + row * cellHeight,
                            cellWidth,
                            cellHeight);
    }
    refreshNow();
}

void WindowTaskbarController::activateNext()
{
    refreshNow();
    if (windows_.isEmpty()) {
        return;
    }

    int activeIndex = -1;
    qsizetype activeIndex = -1;
    for (qsizetype index = 0; index < windows_.size(); ++index) {
        if (!windows_.at(index).isNull() && windows_.at(index)->isActiveWindow()) {
            activeIndex = index;
            break;
        }
    }

    const qsizetype nextIndex = (activeIndex + 1) % windows_.size();
    if (!windows_.at(nextIndex).isNull()) {
        activate(windows_.at(nextIndex));
    }
    QTimer::singleShot(0, this, [this] { refreshNow(); });
}

bool WindowTaskbarController::eventFilter(QObject *watched, QEvent *event)
{
    if (event == nullptr || widget_.isNull()) {
        return QObject::eventFilter(watched, event);
    }

    switch (event->type()) {
    case QEvent::Show:
    case QEvent::Hide:
    case QEvent::Close:
    case QEvent::WindowStateChange:
    case QEvent::WindowActivate:
    case QEvent::WindowDeactivate:
        if (auto *window = qobject_cast<QWidget *>(watched);
            window != nullptr && window->isWindow()) {
            QTimer::singleShot(0, this, [this] { refreshNow(); });
        }
        break;
    default:
        break;
    }

    return QObject::eventFilter(watched, event);
}
