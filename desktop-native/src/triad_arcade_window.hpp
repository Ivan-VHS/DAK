#pragma once

#include "triad_arcade_rules.hpp"

#include <QDialog>
#include <QElapsedTimer>
#include <QTimer>

class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;

class TriadArcadeWindow final : public QDialog {
public:
    explicit TriadArcadeWindow(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private:
    void advanceFrame();
    void queuePulse();
    void resetRun();
    void saveBestScore();
    void drawWorld(QPainter &painter) const;
    void drawOrbit(QPainter &painter) const;
    void drawOverdrive(QPainter &painter) const;
    void drawCircus(QPainter &painter) const;
    void drawHud(QPainter &painter) const;
    void drawOverlay(QPainter &painter) const;

    dak::games::triad::State state_;
    QTimer frameTimer_;
    QElapsedTimer clock_;
    qint64 lastFrameNs_ = 0;
    qint64 accumulatorNs_ = 0;
    qint64 bestScore_ = 0;
    bool started_ = false;
    bool paused_ = false;
    bool inputDown_ = false;
    bool tapQueued_ = false;
    bool scoreSaved_ = false;
};
