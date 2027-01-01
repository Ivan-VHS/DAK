#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QVector>

class QEvent;
class QHBoxLayout;
class QLabel;
class QWidget;
class QToolButton;

class WindowTaskbarController final : public QObject {
public:
    explicit WindowTaskbarController(QWidget *shellWindow, QWidget *parent = nullptr);

    QWidget *widget() const noexcept;
    int windowCount() const noexcept;
    QString activeWorkspace() const;

    void refreshNow();
    void setActiveWorkspace(const QString &workspaceId);
    void moveToWorkspace(QWidget *window, const QString &workspaceId);
    void minimizeAll();
    void restoreAll();
    void arrangeCascade();
    void arrangeTiled();
    void activateNext();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QVector<QPointer<QWidget>> visibleWindows() const;
    void activate(QWidget *window);
    void rebuildButtons();

    QPointer<QWidget> shellWindow_;
    QPointer<QWidget> widget_;
    QVector<QPointer<QWidget>> managedWindows_;
    QHash<QWidget *, QPointer<QToolButton>> taskButtons_;
    QString activeWorkspace_ = QStringLiteral("DAK");
    QHBoxLayout *windowLayout_ = nullptr;
    QLabel *emptyState_ = nullptr;
};
