#include "triad_arcade_window.hpp"

#include <QColor>
#include <QFont>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>
#include <QSettings>
#include <QTimer>

#include <algorithm>
#include <array>
#include <cmath>

namespace {
constexpr qreal kCanvasWidth = 1600.0;
constexpr qreal kCanvasHeight = 900.0;
constexpr qint64 kTickNs = 16'666'667;
constexpr qint64 kMaximumFrameNs = 250'000'000;
constexpr qreal kPi = 3.14159265358979323846;

QColor ink(int red, int green, int blue, int alpha = 255)
{
    return QColor(red, green, blue, alpha);
}

QPointF orbitPoint(qreal centerX, qreal centerY, qreal radius, qreal angleDegrees)
{
    const qreal radians = angleDegrees * kPi / 180.0;
    return {centerX + std::cos(radians) * radius,
            centerY + std::sin(radians) * radius};
}

void drawGlow(QPainter &painter, const QPointF &center, qreal radius,
              const QColor &color, int layers = 5)
{
    for (int layer = layers; layer >= 1; --layer) {
        QColor halo = color;
        halo.setAlpha(std::max(3, color.alpha() / (layer * 2)));
        painter.setPen(Qt::NoPen);
        painter.setBrush(halo);
        const qreal extent = radius + static_cast<qreal>(layer * 9);
        painter.drawEllipse(center, extent, extent);
    }
}

void drawGlassPanel(QPainter &painter, const QRectF &rect, qreal radius,
                    const QColor &accent = ink(255, 212, 0, 105))
{
    painter.setPen(QPen(ink(255, 255, 255, 22), 1.0));
    painter.setBrush(ink(18, 20, 27, 224));
    painter.drawRoundedRect(rect, radius, radius);

    QRectF inner = rect.adjusted(2.0, 2.0, -2.0, -2.0);
    painter.setPen(QPen(accent, 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(inner, std::max<qreal>(2.0, radius - 2.0),
                            std::max<qreal>(2.0, radius - 2.0));
}

void drawText(QPainter &painter, const QRectF &rect, const QString &text,
              int pixelSize, const QColor &color,
              Qt::Alignment alignment = Qt::AlignLeft | Qt::AlignVCenter,
              int weight = QFont::DemiBold,
              const QString &family = QStringLiteral("Segoe UI"))
{
    QFont font(family);
    font.setPixelSize(pixelSize);
    font.setWeight(static_cast<QFont::Weight>(weight));
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(rect, alignment, text);
}

void drawPill(QPainter &painter, const QRectF &rect, const QString &label,
              const QColor &fill, const QColor &textColor)
{
    painter.setPen(QPen(ink(255, 255, 255, 55), 1.0));
    painter.setBrush(fill);
    painter.drawRoundedRect(rect, rect.height() / 2.0, rect.height() / 2.0);
    drawText(painter, rect, label, 13, textColor, Qt::AlignCenter, QFont::Bold);
}

void drawStarField(QPainter &painter, std::uint64_t tick, int count, int alpha)
{
    painter.setPen(Qt::NoPen);
    for (int index = 0; index < count; ++index) {
        const auto seed = static_cast<std::uint32_t>(index * 7919 + 104729);
        const qreal x = static_cast<qreal>((seed * 37U) % 1530U) + 35.0;
        const qreal baseY = static_cast<qreal>((seed * 97U) % 820U) + 25.0;
        const qreal drift = static_cast<qreal>((tick / 3U + seed) % 860U);
        const qreal y = std::fmod(baseY + drift * 0.12, 850.0);
        const int shimmer = static_cast<int>((tick / 11U + seed) % 44U);
        QColor dot = ink(222, 231, 246, std::min(240, alpha + shimmer));
        painter.setBrush(dot);
        const qreal radius = (index % 7 == 0) ? 2.2 : 1.1;
        painter.drawEllipse(QPointF(x, y), radius, radius);
    }
}
}

TriadArcadeWindow::TriadArcadeWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("TRI//SHIFT · Illidia"));
    setMinimumSize(960, 540);
    resize(1280, 720);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(false);
    setStyleSheet(QStringLiteral(
        "QDialog{background:#05060a;color:#fff;border:1px solid #4a421c;}"));

    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Native Desktop"));
    bestScore_ = std::max<qint64>(0,
        settings.value(QStringLiteral("triad-shift/best-score"), 0).toLongLong());

    state_ = dak::games::triad::newGame();
    clock_.start();
    lastFrameNs_ = clock_.nsecsElapsed();

    frameTimer_.setTimerType(Qt::PreciseTimer);
    frameTimer_.setInterval(8);
    connect(&frameTimer_, &QTimer::timeout, this, [this] { advanceFrame(); });
    frameTimer_.start();
}

void TriadArcadeWindow::resetRun()
{
    state_ = dak::games::triad::newGame();
    accumulatorNs_ = 0;
    inputDown_ = false;
    tapQueued_ = false;
    started_ = true;
    paused_ = false;
    scoreSaved_ = false;
    setFocus(Qt::OtherFocusReason);
    update();
}

void TriadArcadeWindow::saveBestScore()
{
    if (scoreSaved_ || state_.score <= bestScore_) {
        scoreSaved_ = true;
        return;
    }

    bestScore_ = state_.score;
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Native Desktop"));
    settings.setValue(QStringLiteral("triad-shift/best-score"),
                      static_cast<qlonglong>(bestScore_));
    settings.sync();
    scoreSaved_ = true;
}

void TriadArcadeWindow::queuePulse()
{
    if (!started_ || state_.lives == 0) {
        resetRun();
        return;
    }
    if (paused_) {
        paused_ = false;
        inputDown_ = false;
        tapQueued_ = false;
        update();
        return;
    }
    tapQueued_ = true;
}

void TriadArcadeWindow::advanceFrame()
{
    const qint64 now = clock_.nsecsElapsed();
    const qint64 elapsed = std::clamp(now - lastFrameNs_, qint64{0}, kMaximumFrameNs);
    lastFrameNs_ = now;

    if (!started_ || paused_ || state_.lives == 0) {
        accumulatorNs_ = 0;
        if (state_.lives == 0) saveBestScore();
        update();
        return;
    }

    accumulatorNs_ = std::min(accumulatorNs_ + elapsed, kMaximumFrameNs);
    int steps = 0;
    while (accumulatorNs_ >= kTickNs && steps < 8) {
        const bool down = inputDown_ || tapQueued_;
        state_ = dak::games::triad::advance(state_, down);
        tapQueued_ = false;
        accumulatorNs_ -= kTickNs;
        ++steps;
        if (state_.lives == 0) {
            saveBestScore();
            accumulatorNs_ = 0;
            break;
        }
    }

    if (steps == 8 && accumulatorNs_ >= kTickNs) {
        accumulatorNs_ = kTickNs - 1;
    }
    update();
}

void TriadArcadeWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        queuePulse();
        event->accept();
        return;
    }
    QDialog::mousePressEvent(event);
}

void TriadArcadeWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        if (started_ && state_.lives > 0) {
            paused_ = !paused_;
            inputDown_ = false;
            tapQueued_ = false;
            update();
        } else {
            close();
        }
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return
        || event->key() == Qt::Key_Enter) {
        if (!event->isAutoRepeat()) {
            if (!started_ || paused_ || state_.lives == 0) queuePulse();
            else inputDown_ = true;
        }
        event->accept();
        return;
    }
    QDialog::keyPressEvent(event);
}

void TriadArcadeWindow::keyReleaseEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Space || event->key() == Qt::Key_Return
         || event->key() == Qt::Key_Enter) && !event->isAutoRepeat()) {
        inputDown_ = false;
        event->accept();
        return;
    }
    QDialog::keyReleaseEvent(event);
}

void TriadArcadeWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.fillRect(rect(), ink(4, 5, 9));

    const qreal scale = std::min(width() / kCanvasWidth, height() / kCanvasHeight);
    const qreal offsetX = (static_cast<qreal>(width()) - kCanvasWidth * scale) / 2.0;
    const qreal offsetY = (static_cast<qreal>(height()) - kCanvasHeight * scale) / 2.0;
    painter.translate(offsetX, offsetY);
    painter.scale(scale, scale);
    painter.setClipRect(QRectF(0, 0, kCanvasWidth, kCanvasHeight));

    drawWorld(painter);
    drawHud(painter);
    drawOverlay(painter);
}

void TriadArcadeWindow::drawWorld(QPainter &painter) const
{
    switch (state_.phase) {
    case dak::games::triad::Phase::Orbit: drawOrbit(painter); break;
    case dak::games::triad::Phase::Overdrive: drawOverdrive(painter); break;
    case dak::games::triad::Phase::Circus: drawCircus(painter); break;
    }

    painter.setPen(QPen(ink(255, 212, 0, 38), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(18, 18, 1564, 864), 26, 26);
}

void TriadArcadeWindow::drawOrbit(QPainter &painter) const
{
    QLinearGradient sky(0, 0, 0, 900);
    sky.setColorAt(0.0, ink(10, 13, 27));
    sky.setColorAt(0.55, ink(8, 8, 17));
    sky.setColorAt(1.0, ink(4, 5, 10));
    painter.fillRect(QRectF(0, 0, 1600, 900), sky);
    drawStarField(painter, state_.tick, 105, 90);

    QRadialGradient nebula(QPointF(800, 470), 520);
    nebula.setColorAt(0.0, ink(255, 210, 0, 28));
    nebula.setColorAt(0.42, ink(71, 79, 145, 24));
    nebula.setColorAt(1.0, ink(6, 7, 12, 0));
    painter.fillRect(QRectF(180, 80, 1240, 740), nebula);

    const QPointF center(800, 475);
    for (int ring = 0; ring < 5; ++ring) {
        const qreal radius = 120.0 + static_cast<qreal>(ring) * 65.0;
        QColor ringColor = (ring % 2 == 0) ? ink(255, 212, 0, 120) : ink(232, 239, 255, 74);
        painter.setPen(QPen(ringColor, ring == 4 ? 2.4 : 1.2,
                            ring == 3 ? Qt::DashLine : Qt::SolidLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, radius, radius);
    }

    painter.save();
    painter.translate(center);
    painter.rotate(static_cast<qreal>((state_.tick * 2U) % 360U));
    for (int ray = 0; ray < 36; ++ray) {
        painter.setPen(QPen(ink(255, 222, 80, ray % 3 == 0 ? 48 : 18), 1.0));
        painter.drawLine(QPointF(210, 0), QPointF(ray % 3 == 0 ? 246 : 232, 0));
        painter.rotate(10.0);
    }
    painter.restore();

    drawGlow(painter, center, 48, ink(255, 212, 0, 50), 6);
    QRadialGradient core(center, 66);
    core.setColorAt(0.0, ink(255, 245, 180));
    core.setColorAt(0.22, ink(255, 212, 0));
    core.setColorAt(0.65, ink(125, 93, 11));
    core.setColorAt(1.0, ink(26, 26, 32));
    painter.setBrush(core);
    painter.setPen(QPen(ink(255, 248, 204), 2.0));
    painter.drawEllipse(center, 43, 43);
    painter.setPen(QPen(ink(255, 255, 255, 130), 1.0));
    painter.drawEllipse(center, 61, 61);

    const qreal angle = static_cast<qreal>((state_.tick * 3U) % 360U);
    const QPointF ship = orbitPoint(center.x(), center.y(), 262.0, angle);
    painter.save();
    painter.translate(ship);
    painter.rotate(angle + 90.0);
    drawGlow(painter, QPointF(0, 0), 16, ink(255, 212, 0, 105), 4);
    QPainterPath craft;
    craft.moveTo(0, -27);
    craft.lineTo(19, 18);
    craft.lineTo(0, 10);
    craft.lineTo(-19, 18);
    craft.closeSubpath();
    QLinearGradient body(0, -24, 0, 24);
    body.setColorAt(0.0, ink(255, 255, 242));
    body.setColorAt(0.4, ink(255, 212, 0));
    body.setColorAt(1.0, ink(110, 75, 8));
    painter.setBrush(body);
    painter.setPen(QPen(ink(255, 255, 255), 1.5));
    painter.drawPath(craft);
    painter.setPen(QPen(ink(255, 234, 140), 3.0));
    painter.drawLine(QPointF(-5, 18), QPointF(-1, 34));
    painter.drawLine(QPointF(5, 18), QPointF(1, 34));
    painter.restore();

    if (state_.orbitTargetActive) {
        const qreal meteorAngle = static_cast<qreal>((state_.phaseTick * 2U + 35U) % 360U);
        const QPointF meteor = orbitPoint(center.x(), center.y(), 372.0, meteorAngle);
        drawGlow(painter, meteor, state_.orbitTargetHealth > 1 ? 37 : 22,
                 ink(255, 177, 45, 150), 6);
        painter.setBrush(ink(30, 27, 25));
        painter.setPen(QPen(ink(255, 214, 82), 2.5));
        painter.drawEllipse(meteor, state_.orbitTargetHealth > 1 ? 31 : 20,
                            state_.orbitTargetHealth > 1 ? 31 : 20);
        painter.setPen(QPen(ink(255, 239, 185, 190), 2.0));
        painter.drawLine(meteor + QPointF(-26, -21), meteor + QPointF(-48, -42));
        painter.drawLine(meteor + QPointF(-16, -27), meteor + QPointF(-29, -54));
        for (int pip = 0; pip < state_.orbitTargetHealth; ++pip) {
            painter.setBrush(ink(255, 212, 0));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(QPointF(760 + static_cast<qreal>(pip) * 28, 665), 7, 7);
        }
        drawText(painter, QRectF(590, 706, 420, 28),
                 state_.orbitTargetHealth > 1 ? QStringLiteral("BOSS CORE  ·  BREAK THE SHIELD")
                                              : QStringLiteral("METEOR LOCK  ·  PULSE TO CLEAR"),
                 15, ink(255, 222, 130), Qt::AlignCenter, QFont::Bold);
    } else {
        drawText(painter, QRectF(620, 706, 360, 28),
                 QStringLiteral("ORBITAL FIELD  ·  RADIAL VOLLEY READY"),
                 14, ink(189, 197, 215), Qt::AlignCenter);
    }

    if (state_.pulseFlashTicks > 0) {
        painter.setPen(QPen(ink(255, 244, 174, 220), 3.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(ship, 34 + state_.pulseFlashTicks * 4,
                            34 + state_.pulseFlashTicks * 4);
        painter.setPen(QPen(ink(255, 212, 0, 100), 1.0));
        painter.drawEllipse(center, 250 + state_.pulseFlashTicks * 5,
                            250 + state_.pulseFlashTicks * 5);
    }
}

void TriadArcadeWindow::drawOverdrive(QPainter &painter) const
{
    QLinearGradient sky(0, 0, 0, 900);
    sky.setColorAt(0.0, ink(13, 17, 36));
    sky.setColorAt(0.48, ink(16, 16, 25));
    sky.setColorAt(1.0, ink(4, 5, 10));
    painter.fillRect(QRectF(0, 0, 1600, 900), sky);

    for (int building = 0; building < 23; ++building) {
        const qreal x = static_cast<qreal>(building) * 74.0 - 26.0;
        const qreal height = 105.0 + static_cast<qreal>((building * 73) % 205);
        const QRectF tower(x, 360.0 - height, 48.0 + (building % 3) * 7.0, height + 90.0);
        painter.setPen(QPen(ink(101, 115, 165, 65), 1.0));
        painter.setBrush(ink(18, 22, 39, 235));
        painter.drawRect(tower);
        for (int window = 0; window < 4; ++window) {
            const qreal wx = tower.left() + 8.0 + static_cast<qreal>(window % 2) * 17.0;
            const qreal wy = tower.top() + 16.0 + static_cast<qreal>(window) * 24.0;
            painter.setPen(Qt::NoPen);
            painter.setBrush(ink(255, 212, 0, (building + window) % 3 == 0 ? 90 : 30));
            painter.drawRect(QRectF(wx, wy, 5, 9));
        }
    }

    const qreal flow = static_cast<qreal>((state_.tick * 13U) % 120U) / 120.0;
    QPainterPath road;
    road.moveTo(285, 900);
    road.lineTo(620, 240);
    road.lineTo(980, 240);
    road.lineTo(1315, 900);
    road.closeSubpath();
    QLinearGradient asphalt(0, 240, 0, 900);
    asphalt.setColorAt(0.0, ink(35, 39, 54));
    asphalt.setColorAt(1.0, ink(7, 9, 16));
    painter.setBrush(asphalt);
    painter.setPen(QPen(ink(255, 255, 255, 28), 1.0));
    painter.drawPath(road);

    QPainterPath leftShoulder;
    leftShoulder.moveTo(285, 900);
    leftShoulder.lineTo(620, 240);
    painter.setPen(QPen(ink(255, 212, 0, 220), 4.0));
    painter.drawPath(leftShoulder);
    QPainterPath rightShoulder;
    rightShoulder.moveTo(1315, 900);
    rightShoulder.lineTo(980, 240);
    painter.drawPath(rightShoulder);

    painter.setPen(QPen(ink(255, 255, 255, 110), 2.0, Qt::DashLine));
    for (int divider = 1; divider <= 2; ++divider) {
        const qreal topX = 620.0 + static_cast<qreal>(divider) * 120.0;
        const qreal bottomX = 285.0 + static_cast<qreal>(divider) * 343.0;
        painter.drawLine(QPointF(topX, 240), QPointF(bottomX, 900));
    }

    painter.setPen(Qt::NoPen);
    for (int stripe = 0; stripe < 12; ++stripe) {
        const qreal progress = std::fmod(static_cast<qreal>(stripe) / 12.0 + flow, 1.0);
        const qreal y = 270.0 + progress * 600.0;
        const qreal halfWidth = 15.0 + progress * 29.0;
        const qreal scaleX = 620.0 - progress * 335.0;
        const qreal laneWidth = 120.0 + progress * 223.0;
        for (int lane = 1; lane <= 2; ++lane) {
            const qreal x = scaleX + lane * laneWidth;
            painter.setBrush(ink(255, 255, 255, 65 + static_cast<int>(progress * 40.0)));
            painter.drawRoundedRect(QRectF(x - halfWidth / 2.0, y, halfWidth,
                                           3.0 + progress * 5.0), 2, 2);
        }
    }

    const std::uint8_t nextSegment = static_cast<std::uint8_t>(state_.phaseTick / 120U + 1U);
    const auto hazardLane = static_cast<std::uint8_t>((nextSegment * 2U + 1U) % 3U);
    const qreal obstacleX = 560.0 + static_cast<qreal>(hazardLane) * 240.0;
    const qreal obstacleY = 340.0 + std::fmod(static_cast<qreal>(state_.phaseTick * 5U), 190.0);
    drawGlow(painter, QPointF(obstacleX, obstacleY), 27, ink(255, 212, 0, 75), 4);
    painter.setBrush(ink(28, 30, 40));
    painter.setPen(QPen(ink(255, 212, 0, 210), 2.0));
    QPainterPath obstacle;
    obstacle.moveTo(obstacleX, obstacleY - 27);
    obstacle.lineTo(obstacleX + 43, obstacleY - 3);
    obstacle.lineTo(obstacleX + 33, obstacleY + 26);
    obstacle.lineTo(obstacleX - 33, obstacleY + 26);
    obstacle.lineTo(obstacleX - 43, obstacleY - 3);
    obstacle.closeSubpath();
    painter.drawPath(obstacle);

    const qreal carX = 560.0 + static_cast<qreal>(state_.lane) * 240.0;
    const QPointF carCenter(carX, 704);
    drawGlow(painter, carCenter, 58, ink(255, 212, 0, 75), 6);
    painter.save();
    painter.translate(carX, 704);
    QPainterPath car;
    car.moveTo(-50, 28);
    car.lineTo(-43, -25);
    car.quadTo(-36, -48, -17, -54);
    car.lineTo(17, -54);
    car.quadTo(36, -48, 43, -25);
    car.lineTo(50, 28);
    car.quadTo(0, 43, -50, 28);
    car.closeSubpath();
    QLinearGradient paint(0, -55, 0, 45);
    paint.setColorAt(0.0, ink(255, 252, 214));
    paint.setColorAt(0.34, ink(255, 212, 0));
    paint.setColorAt(1.0, ink(118, 79, 5));
    painter.setBrush(paint);
    painter.setPen(QPen(ink(255, 255, 255), 2.0));
    painter.drawPath(car);
    painter.setBrush(ink(19, 32, 48, 235));
    painter.setPen(QPen(ink(255, 239, 173, 180), 1.2));
    painter.drawRoundedRect(QRectF(-25, -41, 50, 30), 12, 12);
    painter.setPen(QPen(ink(255, 255, 235), 3.0));
    painter.drawLine(QPointF(-32, 20), QPointF(-43, 30));
    painter.drawLine(QPointF(32, 20), QPointF(43, 30));
    painter.restore();

    drawText(painter, QRectF(540, 570, 520, 28),
             QStringLiteral("TAP TO SHIFT  ·  CLEAN GATES BUILD NITRO"),
             14, ink(220, 225, 241), Qt::AlignCenter);
}

void TriadArcadeWindow::drawCircus(QPainter &painter) const
{
    QLinearGradient tent(0, 0, 0, 900);
    tent.setColorAt(0.0, ink(33, 15, 39));
    tent.setColorAt(0.5, ink(18, 14, 27));
    tent.setColorAt(1.0, ink(5, 5, 11));
    painter.fillRect(QRectF(0, 0, 1600, 900), tent);

    QRadialGradient stageGlow(QPointF(800, 440), 680);
    stageGlow.setColorAt(0.0, ink(255, 212, 0, 45));
    stageGlow.setColorAt(0.55, ink(137, 72, 144, 28));
    stageGlow.setColorAt(1.0, ink(5, 5, 11, 0));
    painter.fillRect(QRectF(120, 70, 1360, 720), stageGlow);

    QPainterPath canopy;
    canopy.moveTo(110, 310);
    canopy.cubicTo(340, 28, 1260, 28, 1490, 310);
    canopy.lineTo(1395, 348);
    canopy.cubicTo(1170, 130, 430, 130, 205, 348);
    canopy.closeSubpath();
    QLinearGradient fabric(0, 100, 0, 360);
    fabric.setColorAt(0.0, ink(48, 28, 56));
    fabric.setColorAt(1.0, ink(15, 15, 24));
    painter.setBrush(fabric);
    painter.setPen(QPen(ink(255, 212, 0, 120), 2.0));
    painter.drawPath(canopy);

    for (int fold = 0; fold < 15; ++fold) {
        const qreal x = 175.0 + static_cast<qreal>(fold) * 90.0;
        painter.setPen(QPen(ink(255, 255, 255, fold % 2 == 0 ? 28 : 12), 1.2));
        painter.drawLine(QPointF(x, 285), QPointF(800 + (x - 800) * 1.26, 730));
    }

    for (int hoop = 0; hoop < 4; ++hoop) {
        const qreal x = 330.0 + static_cast<qreal>(hoop) * 310.0;
        const qreal y = 350.0 + (hoop % 2) * 85.0;
        const qreal radius = 62.0 + static_cast<qreal>((hoop * 13) % 32);
        painter.setPen(QPen(ink(255, 212, 0, 40), 12.0));
        painter.drawEllipse(QPointF(x, y), radius, radius);
        painter.setPen(QPen(ink(255, 239, 162, 180), 2.0));
        painter.drawEllipse(QPointF(x, y), radius, radius);
    }

    QLinearGradient floor(0, 730, 0, 830);
    floor.setColorAt(0.0, ink(46, 38, 34));
    floor.setColorAt(1.0, ink(9, 9, 13));
    painter.setBrush(floor);
    painter.setPen(QPen(ink(255, 212, 0, 125), 2.0));
    painter.drawRoundedRect(QRectF(150, 735, 1300, 95), 22, 22);

    const qreal acrobatY = static_cast<qreal>(state_.acrobatY);
    QPainterPath rope;
    rope.moveTo(250, 665);
    rope.quadTo(800, 626, 1350, 665);
    painter.setPen(QPen(ink(255, 255, 255, 160), 3.0));
    painter.drawPath(rope);
    painter.setPen(QPen(ink(255, 212, 0, 100), 1.0));
    painter.drawLine(QPointF(250, 671), QPointF(1350, 671));

    const QPointF performer(800, acrobatY);
    painter.setPen(QPen(ink(255, 212, 0, 110), 2.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(performer, 51, 51);
    drawGlow(painter, performer, 24, ink(255, 212, 0, 105), 6);
    painter.setBrush(ink(255, 212, 0));
    painter.setPen(QPen(ink(255, 255, 242), 2.0));
    painter.drawEllipse(QPointF(800, acrobatY - 25), 13, 13);
    painter.setPen(QPen(ink(255, 244, 193), 8.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(800, acrobatY - 10), QPointF(800, acrobatY + 24));
    painter.drawLine(QPointF(800, acrobatY + 1), QPointF(772, acrobatY + 12));
    painter.drawLine(QPointF(800, acrobatY + 1), QPointF(828, acrobatY + 12));
    painter.setPen(QPen(ink(255, 212, 0), 7.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(800, acrobatY + 23), QPointF(781, acrobatY + 47));
    painter.drawLine(QPointF(800, acrobatY + 23), QPointF(820, acrobatY + 47));

    for (int spotlight = 0; spotlight < 2; ++spotlight) {
        const qreal sourceX = spotlight == 0 ? 350.0 : 1250.0;
        const qreal targetX = spotlight == 0 ? 670.0 : 930.0;
        QPainterPath beam;
        beam.moveTo(sourceX, 285);
        beam.lineTo(targetX + 90, 690);
        beam.lineTo(targetX - 90, 690);
        beam.closeSubpath();
        painter.fillPath(beam, ink(255, 236, 177, 12));
    }

    const bool ceilingGate = ((state_.phaseTick / 120U + 1U) % 2U) == 1U;
    painter.setPen(QPen(ink(255, 212, 0, 210), 2.0));
    painter.setBrush(ink(255, 212, 0, 35));
    if (ceilingGate) {
        painter.drawRoundedRect(QRectF(640, 230, 320, 22), 10, 10);
        drawText(painter, QRectF(620, 262, 360, 24),
                 QStringLiteral("CEILING GATE"), 13, ink(255, 221, 146), Qt::AlignCenter);
    } else {
        painter.drawRoundedRect(QRectF(640, 690, 320, 22), 10, 10);
        drawText(painter, QRectF(620, 660, 360, 24),
                 QStringLiteral("FLOOR GATE"), 13, ink(255, 221, 146), Qt::AlignCenter);
    }

    drawText(painter, QRectF(560, 540, 480, 28),
             QStringLiteral("TAP TO FLIP GRAVITY  ·  STAY BETWEEN THE GATES"),
             14, ink(230, 224, 234), Qt::AlignCenter);
}

void TriadArcadeWindow::drawHud(QPainter &painter) const
{
    drawGlassPanel(painter, QRectF(44, 32, 1512, 124), 24);
    drawText(painter, QRectF(76, 52, 210, 18),
             QStringLiteral("ILLIDIA  /  ORIGINAL ARCADE"), 11,
             ink(255, 212, 0), Qt::AlignLeft, QFont::Bold);
    drawText(painter, QRectF(72, 75, 350, 52),
             QStringLiteral("TRI//SHIFT"), 38, ink(255, 255, 255),
             Qt::AlignLeft, QFont::Black);
    drawText(painter, QRectF(378, 93, 250, 22),
             QStringLiteral("ONE TAP. THREE WORLDS."), 13,
             ink(170, 179, 196), Qt::AlignLeft, QFont::DemiBold);

    drawText(painter, QRectF(662, 48, 275, 16),
             QStringLiteral("THE ENDLESS CIRCUIT"), 11,
             ink(255, 212, 0), Qt::AlignCenter, QFont::Bold);
    const std::array<QString, 3> labels{
        QStringLiteral("ORBIT"), QStringLiteral("OVERDRIVE"), QStringLiteral("CIRKUS")};
    const std::array<QColor, 3> tones{
        ink(255, 212, 0), ink(112, 206, 255), ink(223, 170, 255)};
    const int active = static_cast<int>(state_.phase);
    for (int index = 0; index < 3; ++index) {
        const QRectF segment(660.0 + static_cast<qreal>(index) * 104.0, 77, 94, 34);
        drawPill(painter, segment, labels[static_cast<std::size_t>(index)],
                 index == active ? ink(255, 212, 0, 42) : ink(255, 255, 255, 9),
                 index == active ? ink(255, 231, 151) : ink(160, 166, 182));
    }
    const qreal progress = static_cast<qreal>(state_.phaseTick)
        / static_cast<qreal>(dak::games::triad::kPhaseTicks);
    painter.setPen(Qt::NoPen);
    painter.setBrush(ink(255, 255, 255, 20));
    painter.drawRoundedRect(QRectF(660, 119, 302, 4), 2, 2);
    painter.setBrush(tones[static_cast<std::size_t>(active)]);
    painter.drawRoundedRect(QRectF(660, 119, 302 * progress, 4), 2, 2);

    drawText(painter, QRectF(1030, 50, 180, 18),
             QStringLiteral("SCORE"), 11, ink(165, 174, 190), Qt::AlignRight, QFont::Bold);
    drawText(painter, QRectF(1010, 73, 200, 51),
             QString::number(state_.score).rightJustified(7, QLatin1Char('0')),
             31, ink(255, 255, 255), Qt::AlignRight, QFont::Black,
             QStringLiteral("Consolas"));
    drawText(painter, QRectF(1230, 50, 130, 18),
             QStringLiteral("BEST"), 11, ink(165, 174, 190), Qt::AlignRight, QFont::Bold);
    drawText(painter, QRectF(1220, 80, 140, 28),
             QString::number(bestScore_), 19, ink(255, 212, 0), Qt::AlignRight, QFont::Bold);
    drawText(painter, QRectF(1390, 50, 112, 18),
             QStringLiteral("HULL"), 11, ink(165, 174, 190), Qt::AlignRight, QFont::Bold);
    for (int life = 0; life < 3; ++life) {
        const QRectF cell(1400.0 + static_cast<qreal>(life) * 34.0, 83, 24, 24);
        painter.setPen(QPen(life < state_.lives ? ink(255, 212, 0, 220) : ink(255, 255, 255, 25), 1.3));
        painter.setBrush(life < state_.lives ? ink(255, 212, 0, 42) : ink(255, 255, 255, 8));
        painter.drawRoundedRect(cell, 7, 7);
        drawText(painter, cell, QStringLiteral("◆"), 11,
                 life < state_.lives ? ink(255, 227, 134) : ink(120, 124, 136),
                 Qt::AlignCenter, QFont::Bold);
    }

    drawGlassPanel(painter, QRectF(474, 794, 652, 78), 22,
                   ink(255, 212, 0, 150));
    QRadialGradient buttonGlow(QPointF(800, 834), 280);
    buttonGlow.setColorAt(0.0, ink(255, 212, 0, 90));
    buttonGlow.setColorAt(1.0, ink(255, 212, 0, 0));
    painter.fillRect(QRectF(510, 800, 580, 65), buttonGlow);
    QLinearGradient button(0, 800, 0, 866);
    button.setColorAt(0.0, ink(255, 238, 145));
    button.setColorAt(0.48, ink(255, 212, 0));
    button.setColorAt(1.0, ink(192, 139, 0));
    painter.setBrush(button);
    painter.setPen(QPen(ink(255, 255, 230), 1.5));
    painter.drawRoundedRect(QRectF(610, 803, 380, 60), 18, 18);
    drawText(painter, QRectF(610, 805, 380, 55),
             QStringLiteral("P U L S E"), 23, ink(13, 13, 16),
             Qt::AlignCenter, QFont::Black);
    drawText(painter, QRectF(514, 820, 82, 24),
             QStringLiteral("SPACE"), 12, ink(255, 226, 133), Qt::AlignCenter, QFont::Bold);
    drawText(painter, QRectF(1005, 820, 92, 24),
             QStringLiteral("CLICK"), 12, ink(255, 226, 133), Qt::AlignCenter, QFont::Bold);

    drawText(painter, QRectF(584, 875, 432, 18),
             QStringLiteral("60 HZ  ·  LOCAL RUN  ·  NO LOADOUTS  ·  NO MENUS"),
             10, ink(139, 146, 162), Qt::AlignCenter, QFont::DemiBold);
    if (state_.combo > 1 && started_ && state_.lives > 0) {
        drawPill(painter, QRectF(1300, 790, 190, 44),
                 QStringLiteral("COMBO  ×%1").arg(state_.combo),
                 ink(255, 212, 0, 30), ink(255, 224, 134));
    }
}

void TriadArcadeWindow::drawOverlay(QPainter &painter) const
{
    if (started_ && !paused_ && state_.lives > 0) return;

    painter.fillRect(QRectF(0, 0, 1600, 900), ink(3, 4, 8, 174));
    QRadialGradient aura(QPointF(800, 440), 520);
    aura.setColorAt(0.0, ink(255, 212, 0, 55));
    aura.setColorAt(1.0, ink(255, 212, 0, 0));
    painter.fillRect(QRectF(210, 80, 1180, 740), aura);
    drawGlassPanel(painter, QRectF(300, 190, 1000, 500), 34,
                   ink(255, 212, 0, 150));

    if (!started_) {
        drawText(painter, QRectF(390, 260, 820, 34),
                 QStringLiteral("THE ILLIDIA ONE-BUTTON ARCADE"), 16,
                 ink(255, 212, 0), Qt::AlignCenter, QFont::Bold);
        drawText(painter, QRectF(380, 315, 840, 100),
                 QStringLiteral("TRI//SHIFT"), 78, ink(255, 255, 255),
                 Qt::AlignCenter, QFont::Black);
        drawText(painter, QRectF(450, 426, 700, 44),
                 QStringLiteral("ONE TAP. THREE WORLDS. ONE ENDLESS RUN."),
                 20, ink(224, 229, 242), Qt::AlignCenter, QFont::Bold);
        const std::array<QString, 3> names{
            QStringLiteral("ORBIT  /  RADIAL FIRE"),
            QStringLiteral("OVERDRIVE  /  LANE SHIFT"),
            QStringLiteral("CIRKUS  /  GRAVITY FLIP")};
        for (int index = 0; index < 3; ++index) {
            const QRectF card(390.0 + static_cast<qreal>(index) * 278.0, 520, 258, 58);
            drawPill(painter, card, names[static_cast<std::size_t>(index)],
                     ink(255, 255, 255, 9), ink(240, 237, 223));
        }
        drawText(painter, QRectF(520, 615, 560, 36),
                 QStringLiteral("TAP  /  CLICK  /  SPACE TO ENTER"),
                 16, ink(255, 221, 127), Qt::AlignCenter, QFont::Bold);
        return;
    }

    if (paused_) {
        drawText(painter, QRectF(400, 335, 800, 90),
                 QStringLiteral("PAUSED"), 62, ink(255, 255, 255),
                 Qt::AlignCenter, QFont::Black);
        drawText(painter, QRectF(480, 450, 640, 42),
                 QStringLiteral("TAP TO CONTINUE  ·  ESC TO RESUME"),
                 17, ink(255, 221, 127), Qt::AlignCenter, QFont::Bold);
        return;
    }

    drawText(painter, QRectF(400, 295, 800, 84),
             QStringLiteral("RUN ENDED"), 58, ink(255, 255, 255),
             Qt::AlignCenter, QFont::Black);
    drawText(painter, QRectF(450, 395, 700, 38),
             QStringLiteral("SCORE  %1").arg(state_.score),
             25, ink(255, 212, 0), Qt::AlignCenter, QFont::Bold);
    drawText(painter, QRectF(450, 448, 700, 30),
             QStringLiteral("BEST  %1").arg(bestScore_),
             18, ink(195, 202, 217), Qt::AlignCenter, QFont::DemiBold);
    drawText(painter, QRectF(450, 560, 700, 42),
             QStringLiteral("TAP TO RUN IT BACK"),
             19, ink(255, 221, 127), Qt::AlignCenter, QFont::Bold);
}
