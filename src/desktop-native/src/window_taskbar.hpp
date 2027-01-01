#pragma once

#include <QPointer>
#include <QVector>
#include <QObject>

class QEvent;
class QHBoxLayout;
class QLabel;
class QWidget;

class WindowTaskbarController final : public QObject {
public:
    explicit WindowTaskbarController(QWidget *shellWindow, QWidget *parent = nullptr);

    QWidget *widget() const noexcept;
    int windowCount() const noexcept;

    void refreshNow();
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
    QVector<QPointer<QWidget>> windows_;
    QHBoxLayout *windowLayout_ = nullptr;
    QLabel *emptyState_ = nullptr;
};
