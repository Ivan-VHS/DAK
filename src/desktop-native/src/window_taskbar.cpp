#include "window_taskbar.hpp"

#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QMenu>
#include <QMap>
#include <QStringList>
#include <QPointer>
#include <QScrollArea>
#include <QScreen>
#include <QSet>
#include <QShortcut>
#include <QSizePolicy>
#include <QTimer>
#include <QToolButton>
#include <QWidget>

#include <algorithm>
#include <cmath>

namespace {
bool isTaskbarCandidate(const QWidget *window, const QWidget *shellWindow)
{
    if (window == nullptr || window == shellWindow || !window->isWindow()) {
        return false;
    }

    const Qt::WindowType type = window->windowType();
    if (type == Qt::ToolTip || type == Qt::SplashScreen || type == Qt::Tool || type == Qt::Popup) {
        return false;
    }
    if (window->property("moraTaskbarIgnore").toBool()
        || window->property("dak.shell.panel").toBool()) {
        return false;
    }
    return !window->windowTitle().trimmed().isEmpty();
}

QString taskLabel(const QWidget *window)
{
    const QString title = window->windowTitle().simplified();
    return title.size() > 24 ? title.left(22) + QStringLiteral("…") : title;
}

bool isKnownWorkspace(const QString &workspaceId)
{
    static const QStringList known = {
        QStringLiteral("DAK"),
        QStringLiteral("DEV"),
        QStringLiteral("AUDIO"),
        QStringLiteral("GAMES")
    };
    return known.contains(workspaceId);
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
    root->setMinimumWidth(96);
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
        "QToolButton#windowTaskButton { color:#F4F4F4; background:#242424; border:1px solid #474747; border-radius:8px; min-width:82px; max-width:190px; min-height:30px; padding:3px 10px; text-align:left; }"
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
    return static_cast<int>(visibleWindows().size());
}

QString WindowTaskbarController::activeWorkspace() const
{
    return activeWorkspace_;
}

QVector<QPointer<QWidget>> WindowTaskbarController::visibleWindows() const
{
    QVector<QPointer<QWidget>> result;
    for (const QPointer<QWidget> &entry : managedWindows_) {
        if (entry.isNull()) {
            continue;
        }
        QWidget *window = entry.data();
        const QString workspace = window->property("mora.workspace").toString();
        if (workspace == activeWorkspace_ && (window->isVisible() || window->isMinimized())) {
            result.push_back(entry);
        }
    }
    return result;
}

void WindowTaskbarController::refreshNow()
{
    if (widget_.isNull()) {
        return;
    }

    constexpr qsizetype maximumManagedWindows = 64;
    for (QWidget *candidate : QApplication::topLevelWidgets()) {
        if (managedWindows_.size() >= maximumManagedWindows
            || !isTaskbarCandidate(candidate, shellWindow_)
            || (!candidate->isVisible() && !candidate->isMinimized())) {
            continue;
        }

        bool known = false;
        for (const QPointer<QWidget> &entry : managedWindows_) {
            if (entry.data() == candidate) {
                known = true;
                break;
            }
        }
        if (known) {
            continue;
        }

        candidate->setProperty("mora.workspace", activeWorkspace_);
        candidate->setProperty("mora.workspace_hidden", false);
        candidate->setProperty("mora.restore_visible", true);
        candidate->setProperty("mora.was_minimized", candidate->isMinimized());
        managedWindows_.push_back(QPointer<QWidget>(candidate));
    }

    for (qsizetype index = managedWindows_.size() - 1; index >= 0; --index) {
        QWidget *window = managedWindows_.at(index).data();
        if (window == nullptr) {
            managedWindows_.removeAt(index);
            continue;
        }
        const bool workspaceHidden = window->property("mora.workspace_hidden").toBool();
        const bool closed = window->property("mora.closed").toBool();
        if (closed || (!workspaceHidden && !window->isVisible() && !window->isMinimized())) {
            managedWindows_.removeAt(index);
        }
    }

    rebuildButtons();
}

void WindowTaskbarController::setActiveWorkspace(const QString &workspaceId)
{
    const QString nextWorkspace = isKnownWorkspace(workspaceId)
        ? workspaceId : QStringLiteral("DAK");
    if (nextWorkspace == activeWorkspace_) {
        refreshNow();
        return;
    }

    const QString previousWorkspace = activeWorkspace_;
    for (const QPointer<QWidget> &entry : managedWindows_) {
        QWidget *window = entry.data();
        if (window == nullptr
            || window->property("mora.workspace").toString() != previousWorkspace) {
            continue;
        }

        const bool shouldRestore = window->isVisible() || window->isMinimized();
        window->setProperty("mora.restore_visible", shouldRestore);
        window->setProperty("mora.was_minimized", window->isMinimized());
        if (shouldRestore) {
            window->setProperty("mora.workspace_hidden", true);
            window->hide();
        }
    }

    activeWorkspace_ = nextWorkspace;
    for (const QPointer<QWidget> &entry : managedWindows_) {
        QWidget *window = entry.data();
        if (window == nullptr
            || window->property("mora.workspace").toString() != activeWorkspace_
            || !window->property("mora.restore_visible").toBool()) {
            continue;
        }

        window->setProperty("mora.workspace_hidden", false);
        if (window->property("mora.was_minimized").toBool()) {
            window->showMinimized();
        } else {
            window->show();
        }
    }

    refreshNow();
}

void WindowTaskbarController::moveToWorkspace(QWidget *window, const QString &workspaceId)
{
    if (window == nullptr || !isKnownWorkspace(workspaceId)) {
        return;
    }

    window->setProperty("mora.workspace", workspaceId);
    window->setProperty("mora.restore_visible", true);
    window->setProperty("mora.was_minimized", false);

    if (workspaceId == activeWorkspace_) {
        window->setProperty("mora.workspace_hidden", false);
        window->showNormal();
        window->raise();
        window->activateWindow();
    } else {
        window->setProperty("mora.workspace_hidden", true);
        window->hide();
    }
    refreshNow();
}

void WindowTaskbarController::rebuildButtons()
{
    if (windowLayout_ == nullptr || emptyState_ == nullptr) {
        return;
    }

    const QVector<QPointer<QWidget>> windows = visibleWindows();
    QSet<QWidget *> current;
    for (const QPointer<QWidget> &entry : windows) {
        if (!entry.isNull()) {
            current.insert(entry.data());
        }
    }

    bool layoutChanged = false;
    for (auto it = taskButtons_.begin(); it != taskButtons_.end();) {
        if (current.contains(it.key())) {
            ++it;
            continue;
        }
        if (!it.value().isNull()) {
            windowLayout_->removeWidget(it.value().data());
            it.value()->deleteLater();
        }
        it = taskButtons_.erase(it);
        layoutChanged = true;
    }

    emptyState_->setVisible(windows.isEmpty());

    for (const QPointer<QWidget> &entry : windows) {
        if (entry.isNull()) {
            continue;
        }

        const QPointer<QWidget> target = entry;
        QToolButton *button = taskButtons_.value(target.data()).data();
        if (button == nullptr) {
            button = new QToolButton(widget_);
            button->setObjectName(QStringLiteral("windowTaskButton"));
            button->setToolButtonStyle(Qt::ToolButtonTextOnly);
            button->setCheckable(true);
            button->setContextMenuPolicy(Qt::CustomContextMenu);
            taskButtons_.insert(target.data(), QPointer<QToolButton>(button));
            windowLayout_->addWidget(button);
            layoutChanged = true;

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
                QMenu *moveMenu = context.addMenu(QStringLiteral("Переместить в"));
                const QStringList workspaces = {
                    QStringLiteral("DAK"),
                    QStringLiteral("DEV"),
                    QStringLiteral("AUDIO"),
                    QStringLiteral("GAMES")
                };
                QMap<QAction *, QString> moveActions;
                for (const QString &workspace : workspaces) {
                    moveActions.insert(moveMenu->addAction(workspace), workspace);
                }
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
                } else if (moveActions.contains(chosen)) {
                    moveToWorkspace(target, moveActions.value(chosen));
                }
                QTimer::singleShot(0, this, [this] { refreshNow(); });
            });
        }

        button->setText(taskLabel(target));
        button->setChecked(target->isActiveWindow());
        button->setToolTip(target->windowTitle()
            + QStringLiteral("\\nНажми, чтобы переключиться или свернуть окно."));
        button->setVisible(true);
    }

    if (layoutChanged) {
        if (QWidget *contents = windowLayout_->parentWidget()) {
            contents->adjustSize();
            contents->updateGeometry();
        }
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
    const QVector<QPointer<QWidget>> targets = visibleWindows();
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
        QWidget *window = targets.at(index).data();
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
    const QVector<QPointer<QWidget>> targets = visibleWindows();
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
        QWidget *window = targets.at(index).data();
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
    const QVector<QPointer<QWidget>> windows = visibleWindows();
    if (windows.isEmpty()) {
        return;
    }

    qsizetype activeIndex = -1;
    for (qsizetype index = 0; index < windows.size(); ++index) {
        if (!windows.at(index).isNull() && windows.at(index)->isActiveWindow()) {
            activeIndex = index;
            break;
        }
    }

    const qsizetype nextIndex = (activeIndex + 1) % windows.size();
    if (!windows.at(nextIndex).isNull()) {
        activate(windows.at(nextIndex));
    }
    QTimer::singleShot(0, this, [this] { refreshNow(); });
}

bool WindowTaskbarController::eventFilter(QObject *watched, QEvent *event)
{
    if (event == nullptr || widget_.isNull()) {
        return QObject::eventFilter(watched, event);
    }

    auto *window = qobject_cast<QWidget *>(watched);
    if (window == nullptr || !window->isWindow()) {
        return QObject::eventFilter(watched, event);
    }

    if (event->type() == QEvent::Close) {
        const QPointer<QWidget> guarded(window);
        QTimer::singleShot(0, this, [this, guarded] {
            if (!guarded.isNull()
                && !guarded->isVisible()
                && !guarded->isMinimized()
                && !guarded->property("mora.workspace_hidden").toBool()) {
                guarded->setProperty("mora.closed", true);
            }
            refreshNow();
        });
    } else if (event->type() == QEvent::Show
               || event->type() == QEvent::Hide
               || event->type() == QEvent::WindowStateChange
               || event->type() == QEvent::WindowActivate
               || event->type() == QEvent::WindowDeactivate) {
        QTimer::singleShot(0, this, [this] { refreshNow(); });
    }

    return QObject::eventFilter(watched, event);
}
