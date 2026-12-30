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
            if (!started_ || paused_ || state_.lives == 0) {
                queuePulse();
            } else {
                inputDown_ = true;
                tapQueued_ = true;
            }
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
    QLinearGradient night(0, 0, 0, 900);
    night.setColorAt(0.0, ink(5, 8, 18));
    night.setColorAt(0.48, ink(11, 12, 20));
    night.setColorAt(1.0, ink(4, 5, 9));
    painter.fillRect(QRectF(0, 0, 1600, 900), night);
    drawStarField(painter, state_.tick, 116, 95);

    // A single fused arena: the circus canopy crowns the orbital field and the highway.
    QPainterPath canopy;
    canopy.moveTo(90, 345);
    canopy.cubicTo(330, 35, 1270, 35, 1510, 345);
    canopy.lineTo(1420, 382);
    canopy.cubicTo(1180, 145, 420, 145, 180, 382);
    canopy.closeSubpath();
    QLinearGradient fabric(0, 90, 0, 390);
    fabric.setColorAt(0.0, ink(41, 29, 49, 175));
    fabric.setColorAt(1.0, ink(9, 10, 17, 25));
    painter.setBrush(fabric);
    painter.setPen(QPen(ink(255, 212, 0, 105), 2.0));
    painter.drawPath(canopy);
    for (int fold = 0; fold < 17; ++fold) {
        const qreal x = 135.0 + static_cast<qreal>(fold) * 82.0;
        painter.setPen(QPen(ink(255, 255, 255, fold % 2 == 0 ? 24 : 10), 1.0));
        painter.drawLine(QPointF(x, 320), QPointF(800.0 + (x - 800.0) * 1.26, 705));
    }

    // ORBIT: the radial reactor and its target remain live throughout the run.
    const QPointF orbitCenter(315, 495);
    QRadialGradient nebula(orbitCenter, 315);
    nebula.setColorAt(0.0, ink(255, 212, 0, 36));
    nebula.setColorAt(0.55, ink(94, 105, 148, 25));
    nebula.setColorAt(1.0, ink(8, 9, 15, 0));
    painter.fillRect(QRectF(35, 190, 565, 610), nebula);
    for (int ring = 0; ring < 5; ++ring) {
        const qreal radius = 92.0 + static_cast<qreal>(ring) * 43.0;
        painter.setPen(QPen(ink(255, 212, 0, ring % 2 == 0 ? 125 : 58),
                            ring == 4 ? 2.0 : 1.1,
                            ring == 3 ? Qt::DashLine : Qt::SolidLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(orbitCenter, radius, radius);
    }
    painter.save();
    painter.translate(orbitCenter);
    painter.rotate(static_cast<qreal>((state_.tick * 2U) % 360U));
    for (int spoke = 0; spoke < 24; ++spoke) {
        painter.setPen(QPen(ink(255, 229, 138, spoke % 3 == 0 ? 105 : 28), 1.0));
        painter.drawLine(QPointF(175, 0), QPointF(spoke % 3 == 0 ? 195 : 184, 0));
        painter.rotate(15.0);
    }
    painter.restore();
    drawGlow(painter, orbitCenter, 24, ink(255, 212, 0, 75), 5);
    QRadialGradient reactor(orbitCenter, 34);
    reactor.setColorAt(0.0, ink(255, 255, 222));
    reactor.setColorAt(0.32, ink(255, 212, 0));
    reactor.setColorAt(1.0, ink(105, 68, 8));
    painter.setBrush(reactor);
    painter.setPen(QPen(ink(255, 246, 199), 1.8));
    painter.drawEllipse(orbitCenter, 25, 25);

    const qreal orbitAngle = static_cast<qreal>((state_.tick * 3U) % 360U);
    const QPointF ship = orbitPoint(orbitCenter.x(), orbitCenter.y(), 156.0, orbitAngle);
    painter.save();
    painter.translate(ship);
    painter.rotate(orbitAngle + 90.0);
    drawGlow(painter, QPointF(0, 0), 11, ink(255, 212, 0, 95), 4);
    QPainterPath craft;
    craft.moveTo(0, -21);
    craft.lineTo(14, 14);
    craft.lineTo(0, 8);
    craft.lineTo(-14, 14);
    craft.closeSubpath();
    QLinearGradient craftPaint(0, -21, 0, 18);
    craftPaint.setColorAt(0.0, ink(255, 255, 245));
    craftPaint.setColorAt(0.55, ink(255, 212, 0));
    craftPaint.setColorAt(1.0, ink(110, 76, 8));
    painter.setBrush(craftPaint);
    painter.setPen(QPen(ink(255, 255, 255), 1.2));
    painter.drawPath(craft);
    painter.restore();

    if (state_.orbitTargetActive) {
        const qreal targetAngle = static_cast<qreal>((state_.tick * 4U + 35U) % 360U);
        const QPointF target = orbitPoint(orbitCenter.x(), orbitCenter.y(), 222.0, targetAngle);
        drawGlow(painter, target, state_.orbitTargetHealth > 1 ? 28.0 : 18.0,
                 ink(255, 173, 52, 135), 5);
        painter.setBrush(ink(29, 30, 34));
        painter.setPen(QPen(ink(255, 218, 104), 2.0));
        painter.drawEllipse(target, state_.orbitTargetHealth > 1 ? 24.0 : 16.0,
                            state_.orbitTargetHealth > 1 ? 24.0 : 16.0);
        painter.setPen(QPen(ink(255, 246, 207), 2.0));
        painter.drawLine(target + QPointF(-16, -12), target + QPointF(-34, -28));
        for (int pip = 0; pip < state_.orbitTargetHealth; ++pip) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(ink(255, 212, 0));
            painter.drawEllipse(QPointF(245.0 + static_cast<qreal>(pip) * 24.0, 720), 5, 5);
        }
    }

    // ROAD: an endless three-lane highway is the centre spine of the fused arena.
    QPainterPath road;
    road.moveTo(520, 810);
    road.lineTo(670, 300);
    road.lineTo(930, 300);
    road.lineTo(1080, 810);
    road.closeSubpath();
    QLinearGradient asphalt(0, 300, 0, 810);
    asphalt.setColorAt(0.0, ink(40, 43, 55, 238));
    asphalt.setColorAt(1.0, ink(6, 8, 14, 250));
    painter.setBrush(asphalt);
    painter.setPen(QPen(ink(255, 255, 255, 38), 1.3));
    painter.drawPath(road);
    painter.setPen(QPen(ink(255, 212, 0, 190), 3.0));
    painter.drawLine(QPointF(520, 810), QPointF(670, 300));
    painter.drawLine(QPointF(1080, 810), QPointF(930, 300));
    for (int divider = 1; divider <= 2; ++divider) {
        const qreal topX = 670.0 + static_cast<qreal>(divider) * 86.0;
        const qreal bottomX = 520.0 + static_cast<qreal>(divider) * 186.0;
        painter.setPen(QPen(ink(240, 242, 248, 100), 1.8, Qt::DashLine));
        painter.drawLine(QPointF(topX, 305), QPointF(bottomX, 805));
    }
    const qreal flow = static_cast<qreal>((state_.tick * 13U) % 120U) / 120.0;
    for (int stripe = 0; stripe < 10; ++stripe) {
        const qreal progress = std::fmod(static_cast<qreal>(stripe) / 10.0 + flow, 1.0);
        const qreal y = 330.0 + progress * 450.0;
        const qreal laneWidth = 86.0 + progress * 100.0;
        const qreal centerX = 800.0;
        painter.setPen(QPen(ink(255, 255, 255, 32 + static_cast<int>(progress * 46.0)),
                            2.0 + progress * 2.5));
        for (int lane = 0; lane < 3; ++lane) {
            const qreal x = centerX + (static_cast<qreal>(lane) - 1.0) * laneWidth;
            painter.drawLine(QPointF(x, y), QPointF(x, y + 6.0 + progress * 15.0));
        }
    }

    const std::uint64_t gateIndex = state_.tick / dak::games::triad::kGateTicks;
    const std::uint8_t roadLane = dak::games::triad::hazardLane(gateIndex);
    const qreal obstacleX = 800.0 + (static_cast<qreal>(roadLane) - 1.0) * 186.0;
    const qreal obstacleY = 410.0 + static_cast<qreal>(state_.gateTick) * 1.65;
    drawGlow(painter, QPointF(obstacleX, obstacleY), 23, ink(255, 212, 0, 90), 4);
    painter.setBrush(ink(24, 27, 35));
    painter.setPen(QPen(ink(255, 216, 85), 2.0));
    QPainterPath traffic;
    traffic.moveTo(obstacleX, obstacleY - 22);
    traffic.lineTo(obstacleX + 31, obstacleY - 2);
    traffic.lineTo(obstacleX + 24, obstacleY + 20);
    traffic.lineTo(obstacleX - 24, obstacleY + 20);
    traffic.lineTo(obstacleX - 31, obstacleY - 2);
    traffic.closeSubpath();
    painter.drawPath(traffic);

    const qreal carX = 800.0 + (static_cast<qreal>(state_.lane) - 1.0) * 186.0;
    drawGlow(painter, QPointF(carX, 720), 35, ink(255, 212, 0, 95), 5);
    painter.save();
    painter.translate(carX, 720);
    QPainterPath car;
    car.moveTo(-35, 30);
    car.lineTo(-31, -23);
    car.quadTo(-23, -42, -11, -48);
    car.lineTo(11, -48);
    car.quadTo(23, -42, 31, -23);
    car.lineTo(35, 30);
    car.quadTo(0, 40, -35, 30);
    car.closeSubpath();
    QLinearGradient carPaint(0, -48, 0, 40);
    carPaint.setColorAt(0.0, ink(255, 255, 239));
    carPaint.setColorAt(0.38, ink(255, 212, 0));
    carPaint.setColorAt(1.0, ink(126, 83, 5));
    painter.setBrush(carPaint);
    painter.setPen(QPen(ink(255, 255, 255), 1.8));
    painter.drawPath(car);
    painter.setBrush(ink(18, 31, 48, 245));
    painter.setPen(QPen(ink(255, 244, 188, 180), 1.0));
    painter.drawRoundedRect(QRectF(-17, -35, 34, 25), 8, 8);
    if (state_.nitroTicks > 0U) {
        drawGlow(painter, QPointF(0, 45), 11, ink(255, 212, 0, 130), 4);
        painter.setPen(QPen(ink(255, 231, 130, 220), 4.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(-13, 31), QPointF(-17, 62));
        painter.drawLine(QPointF(13, 31), QPointF(17, 62));
    }
    painter.restore();

    // CIRCUS: the high wire, rings and performer stay visible over the road.
    const std::array<QPointF, 4> hoops{
        QPointF(1128, 340), QPointF(1258, 420),
        QPointF(1392, 330), QPointF(1470, 465)};
    for (std::size_t index = 0; index < hoops.size(); ++index) {
        const qreal radius = index % 2U == 0U ? 45.0 : 35.0;
        painter.setPen(QPen(ink(255, 212, 0, 42), 9.0));
        painter.drawEllipse(hoops[index], radius, radius);
        painter.setPen(QPen(ink(255, 237, 165, 175), 1.8));
        painter.drawEllipse(hoops[index], radius, radius);
    }
    painter.setPen(QPen(ink(255, 255, 255, 140), 2.3));
    painter.drawLine(QPointF(1105, 690), QPointF(1530, 690));
    painter.setPen(QPen(ink(255, 212, 0, 140), 1.0));
    painter.drawLine(QPointF(1105, 696), QPointF(1530, 696));

    for (int platform = 0; platform < 3; ++platform) {
        const qreal x = 1120.0 + static_cast<qreal>(platform) * 145.0;
        const qreal y = 610.0 - static_cast<qreal>((platform % 2) * 105);
        painter.setBrush(ink(27, 24, 31));
        painter.setPen(QPen(ink(255, 212, 0, 205), 2.0));
        painter.drawRoundedRect(QRectF(x, y, 105, 16), 8, 8);
        painter.setPen(QPen(ink(255, 238, 168, 130), 1.0));
        painter.drawLine(QPointF(x + 8, y + 4), QPointF(x + 97, y + 4));
    }

    const qreal performerY = 205.0
        + (static_cast<qreal>(state_.acrobatY - dak::games::triad::kCeilingY) * 0.82);
    const QPointF performer(1320, performerY);
    drawGlow(painter, performer, 18, ink(255, 212, 0, 100), 5);
    painter.setPen(QPen(ink(255, 244, 195), 7.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(performer + QPointF(0, -8), performer + QPointF(0, 25));
    painter.drawLine(performer + QPointF(0, 0), performer + QPointF(-22, 13));
    painter.drawLine(performer + QPointF(0, 0), performer + QPointF(22, 13));
    painter.setPen(QPen(ink(255, 212, 0), 6.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(performer + QPointF(0, 24), performer + QPointF(-17, 47));
    painter.drawLine(performer + QPointF(0, 24), performer + QPointF(18, 47));
    painter.setPen(QPen(ink(255, 255, 239), 1.5));
    painter.setBrush(ink(255, 212, 0));
    painter.drawEllipse(performer + QPointF(0, -20), 10, 10);

    const bool highGate = dak::games::triad::ceilingGate(gateIndex);
    const qreal gateY = highGate ? 245.0 : 635.0;
    painter.setPen(QPen(ink(255, 212, 0, 225), 2.2, Qt::DashLine));
    painter.drawLine(QPointF(1160, gateY), QPointF(1510, gateY));
    drawText(painter, QRectF(1160, gateY + (highGate ? 9.0 : -31.0), 350, 24),
             highGate ? QStringLiteral("HIGH GATE") : QStringLiteral("LOW GATE"),
             12, ink(255, 226, 134), Qt::AlignCenter, QFont::Bold);

    // Three independent clear lamps, one shared checkpoint and one shared life pool.
    const int displaySpeed = static_cast<int>(state_.speed)
        + (state_.nitroTicks > 0U ? 4 : 0);
    QString orbitLabel = QStringLiteral("ORBIT  /  TARGET CLEAR");
    if (state_.orbitTargetActive) {
        orbitLabel = state_.orbitTargetHealth > 1U
            ? QStringLiteral("ORBIT  /  BOSS CORE ×%1").arg(state_.orbitTargetHealth)
            : QStringLiteral("ORBIT  /  METEOR LOCK");
    }
    const std::array<QString, 3> names{
        orbitLabel,
        QStringLiteral("ROAD  /  %1 KM/H  ·  %2 KM  ·  NITRO %3%")
            .arg(displaySpeed).arg(state_.distance / 1000).arg(state_.nitroCharge),
        QStringLiteral("CIRCUS  /  GRAVITY %1").arg(state_.gravity < 0 ? QStringLiteral("UP") : QStringLiteral("DOWN"))};
    const std::array<std::uint8_t, 3> masks{
        dak::games::triad::kOrbitMask, dak::games::triad::kRoadMask,
        dak::games::triad::kCircusMask};
    for (std::size_t index = 0; index < masks.size(); ++index) {
        const qreal x = 60.0 + static_cast<qreal>(index) * 500.0;
        const bool clean = (state_.lastCleanMask & masks[index]) != 0U;
        const bool hit = (state_.lastHitMask & masks[index]) != 0U;
        const QColor status = clean ? ink(255, 212, 0, 235)
            : (hit ? ink(245, 112, 92, 230) : ink(226, 231, 241, 175));
        drawPill(painter, QRectF(x, 753, 450, 34), names[index],
                 ink(9, 11, 17, 210), status);
    }

    if (state_.shieldTicks > 0U) {
        const std::array<QPointF, 3> shieldCenters{
            orbitCenter, QPointF(800, 720), performer};
        for (const QPointF &center : shieldCenters) {
            painter.setPen(QPen(ink(255, 230, 140, 105), 1.6, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(center, 54.0, 54.0);
        }
    }

    if (state_.pulseFlashTicks > 0) {
        for (const QPointF center : {orbitCenter, QPointF(800, 600), performer}) {
            painter.setPen(QPen(ink(255, 245, 184, 200), 2.0));
            painter.setBrush(Qt::NoBrush);
            const qreal radius = 22.0 + static_cast<qreal>(state_.pulseFlashTicks) * 7.0;
            painter.drawEllipse(center, radius, radius);
            drawGlow(painter, center, radius * 0.35, ink(255, 212, 0, 65), 3);
        }
    }

    painter.setPen(QPen(ink(255, 212, 0, 42), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(18, 18, 1564, 864), 26, 26);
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
    drawText(painter, QRectF(378, 93, 245, 22),
             QStringLiteral("ONE PULSE. THREE ACTIONS."), 13,
             ink(190, 198, 214), Qt::AlignLeft, QFont::DemiBold);

    drawText(painter, QRectF(650, 48, 330, 16),
             QStringLiteral("ALL THREE SYSTEMS LIVE"), 11,
             ink(255, 212, 0), Qt::AlignCenter, QFont::Bold);
    const std::array<QString, 3> labels{
        QStringLiteral("FIRE"), QStringLiteral("SHIFT"), QStringLiteral("FLIP")};
    for (int index = 0; index < 3; ++index) {
        const QRectF segment(662.0 + static_cast<qreal>(index) * 105.0, 76, 94, 32);
        drawPill(painter, segment, labels[static_cast<std::size_t>(index)],
                 ink(255, 212, 0, 30), ink(255, 228, 148));
    }
    const qreal progress = static_cast<qreal>(state_.gateTick)
        / static_cast<qreal>(dak::games::triad::kGateTicks);
    painter.setPen(Qt::NoPen);
    painter.setBrush(ink(255, 255, 255, 22));
    painter.drawRoundedRect(QRectF(662, 119, 302, 4), 2, 2);
    painter.setBrush(ink(255, 212, 0));
    painter.drawRoundedRect(QRectF(662, 119, 302 * progress, 4), 2, 2);

    drawText(painter, QRectF(1020, 50, 180, 18),
             QStringLiteral("SCORE"), 11, ink(165, 174, 190), Qt::AlignRight, QFont::Bold);
    drawText(painter, QRectF(1000, 73, 200, 51),
             QString::number(state_.score).rightJustified(7, QLatin1Char('0')),
             31, ink(255, 255, 255), Qt::AlignRight, QFont::Black,
             QStringLiteral("Consolas"));
    drawText(painter, QRectF(1210, 50, 150, 18),
             QStringLiteral("BEST"), 11, ink(165, 174, 190), Qt::AlignRight, QFont::Bold);
    drawText(painter, QRectF(1210, 80, 150, 28),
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
    const int shieldSeconds = (static_cast<int>(state_.shieldTicks) + 59) / 60;
    drawText(painter, QRectF(1360, 118, 165, 18),
             shieldSeconds > 0 ? QStringLiteral("SHIELD  %1s").arg(shieldSeconds)
                               : QStringLiteral("SHIELD  OFF"),
             10, shieldSeconds > 0 ? ink(255, 224, 132) : ink(145, 151, 165),
             Qt::AlignRight, QFont::Bold);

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
             QStringLiteral("60 HZ  ·  ONE SHARED RUN  ·  ONE SHARED LIFE POOL"),
             10, ink(139, 146, 162), Qt::AlignCenter, QFont::DemiBold);
    if (state_.combo > 1 && started_ && state_.lives > 0) {
        drawPill(painter, QRectF(1300, 790, 190, 44),
                 QStringLiteral("TRI-COMBO  ×%1").arg(state_.combo),
                 ink(255, 212, 0, 30), ink(255, 224, 134));
    }
}

void TriadArcadeWindow::drawOverlay(QPainter &painter) const
{
    if (started_ && !paused_ && state_.lives > 0) return;

    painter.fillRect(QRectF(0, 0, 1600, 900), ink(3, 4, 8, 178));
    QRadialGradient aura(QPointF(800, 440), 520);
    aura.setColorAt(0.0, ink(255, 212, 0, 58));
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
        drawText(painter, QRectF(430, 420, 740, 44),
                 QStringLiteral("ONE PULSE  /  THREE ACTIONS  /  ONE ENDLESS RUN"),
                 19, ink(224, 229, 242), Qt::AlignCenter, QFont::Bold);

        const std::array<QString, 3> names{
            QStringLiteral("RADIAL FIRE"),
            QStringLiteral("THREE-LANE SHIFT"),
            QStringLiteral("GRAVITY FLIP")};
        const std::array<QString, 3> sub{
            QStringLiteral("BREAK THE ORBIT CORE"),
            QStringLiteral("DODGE THE TRAFFIC GATE"),
            QStringLiteral("CLEAR THE HIGH / LOW GATE")};
        for (int index = 0; index < 3; ++index) {
            const qreal x = 370.0 + static_cast<qreal>(index) * 292.0;
            const QRectF card(x, 505, 272, 84);
            drawGlassPanel(painter, card, 16, ink(255, 212, 0, 95));
            drawText(painter, card.adjusted(10, 9, -10, -38),
                     names[static_cast<std::size_t>(index)], 15,
                     ink(255, 222, 127), Qt::AlignCenter, QFont::Bold);
            drawText(painter, card.adjusted(8, 42, -8, -6),
                     sub[static_cast<std::size_t>(index)], 11,
                     ink(205, 211, 224), Qt::AlignCenter, QFont::DemiBold);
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
