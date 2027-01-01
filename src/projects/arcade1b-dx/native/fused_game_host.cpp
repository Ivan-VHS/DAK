#include "dak/arcade1b/fusion.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QFont>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QRadialGradient>
#include <QTimer>
#include <QWidget>

#include <cmath>
#include <cstdint>
#include <cstring>

#ifndef DAK_FUSION_GAME_KIND
#error DAK_FUSION_GAME_KIND must select one of the two fused games.
#endif

#ifndef DAK_FUSION_GAME_NAME
#define DAK_FUSION_GAME_NAME "DAK Fused Game"
#endif

namespace {
constexpr DakFusionGameKind GameKind =
    static_cast<DakFusionGameKind>(DAK_FUSION_GAME_KIND);
constexpr uint64_t TickNanoseconds = UINT64_C(1000000000) / DAK_FUSION_TICK_HZ;
constexpr double FullTurn = static_cast<double>(DAK_FUSION_FULL_TURN);
constexpr double Pi = 3.14159265358979323846;

uint32_t movingAngle(uint64_t seed, uint64_t tick, uint32_t rate, uint32_t shift)
{
    const uint32_t seedPart = static_cast<uint32_t>(seed >> shift);
    const uint32_t tickPart = static_cast<uint32_t>(
        (tick % DAK_FUSION_FULL_TURN) * (rate % DAK_FUSION_FULL_TURN));
    return (seedPart + tickPart) % DAK_FUSION_FULL_TURN;
}

QPointF orbitPoint(const QPointF &center, double radius, uint32_t angle)
{
    const double phase = static_cast<double>(angle) / FullTurn * 2.0 * Pi;
    return QPointF(center.x() + std::cos(phase) * radius,
                   center.y() + std::sin(phase) * radius);
}

class FusionWindow final : public QWidget {
public:
    FusionWindow()
    {
        setWindowTitle(QStringLiteral(DAK_FUSION_GAME_NAME) +
                       QStringLiteral("  //  DAK native arcade"));
        setMinimumSize(960, 640);
        resize(1180, 760);
        setFocusPolicy(Qt::StrongFocus);
        setAttribute(Qt::WA_OpaquePaintEvent);
        resetRun();

        timer_.setInterval(8);
        connect(&timer_, &QTimer::timeout, this, [this] { advanceFrame(); });
        clock_.start();
        timer_.start();
    }

private:
    void resetRun()
    {
        const uint64_t seed = UINT64_C(0xD4A71C5EED) ^
            (static_cast<uint64_t>(GameKind) * UINT64_C(0x9E3779B97F4A7C15));
        (void)dak_fusion_state_init(&state_, GameKind, seed);
        accumulatorNs_ = 0U;
        actionDown_ = false;
        pendingPress_ = false;
        paused_ = false;
        clock_.restart();
        update();
    }

    void advanceFrame()
    {
        if (paused_ || state_.outcome != static_cast<uint32_t>(DAK_FUSION_RUNNING)) {
            update();
            return;
        }

        qint64 elapsed = clock_.nsecsElapsed();
        clock_.restart();
        if (elapsed < 0) elapsed = 0;
        if (elapsed > INT64_C(250000000)) elapsed = INT64_C(250000000);
        accumulatorNs_ += static_cast<uint64_t>(elapsed);

        uint32_t steps = 0U;
        while (accumulatorNs_ >= TickNanoseconds && steps < 8U &&
               state_.outcome == static_cast<uint32_t>(DAK_FUSION_RUNNING)) {
            accumulatorNs_ -= TickNanoseconds;
            DakFusionInput input{};
            input.pressed = pendingPress_ ? 1U : 0U;
            input.held = actionDown_ ? 1U : 0U;
            input.dt_ticks = 1U;
            pendingPress_ = false;
            (void)dak_fusion_step(&state_, &input);
            ++steps;
        }
        update();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor(5, 10, 19));

        const QRectF bounds = QRectF(rect()).adjusted(18.0, 18.0, -18.0, -18.0);
        const QRectF header(bounds.left(), bounds.top(), bounds.width(), 88.0);
        const QRectF arena(bounds.left(), bounds.top() + 106.0,
                           bounds.width(), bounds.height() - 210.0);
        const QRectF footer(bounds.left(), bounds.bottom() - 86.0,
                            bounds.width(), 66.0);

        drawBackdrop(painter, bounds);
        drawPanel(painter, header);
        drawPanel(painter, footer);
        drawHeader(painter, header);
        drawArena(painter, arena);
        drawFooter(painter, footer);

        if (paused_) {
            drawOverlay(painter, arena, QStringLiteral("PAUSED"),
                        QStringLiteral("P to resume  ·  R to restart"));
        } else if (state_.outcome == static_cast<uint32_t>(DAK_FUSION_WON)) {
            drawOverlay(painter, arena,
                        GameKind == DAK_FUSION_RIFT_WARDEN
                            ? QStringLiteral("WARDEN DEFEATED")
                            : QStringLiteral("SECTOR CLEARED"),
                        QStringLiteral("R to run the sector again"));
        } else if (state_.outcome == static_cast<uint32_t>(DAK_FUSION_LOST)) {
            drawOverlay(painter, arena, QStringLiteral("HULL BREACHED"),
                        QStringLiteral("R to try a different rhythm"));
        }
    }

    void drawBackdrop(QPainter &painter, const QRectF &bounds) const
    {
        painter.save();
        painter.setPen(QPen(QColor(31, 51, 77, 90), 1.0));
        for (int x = static_cast<int>(bounds.left()); x < bounds.right(); x += 36)
            painter.drawLine(x, static_cast<int>(bounds.top()),
                             x, static_cast<int>(bounds.bottom()));
        for (int y = static_cast<int>(bounds.top()); y < bounds.bottom(); y += 36)
            painter.drawLine(static_cast<int>(bounds.left()), y,
                             static_cast<int>(bounds.right()), y);

        QRadialGradient glow(bounds.center(), bounds.width() * 0.58);
        glow.setColorAt(0.0, QColor(26, 73, 111, 52));
        glow.setColorAt(1.0, QColor(4, 8, 15, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(glow);
        painter.drawEllipse(bounds.center(), bounds.width() * 0.58,
                            bounds.height() * 0.8);
        painter.restore();
    }

    void drawPanel(QPainter &painter, const QRectF &area) const
    {
        painter.save();
        painter.setPen(QPen(QColor(128, 176, 220, 70), 1.2));
        painter.setBrush(QColor(15, 27, 44, 218));
        painter.drawRoundedRect(area, 18.0, 18.0);
        painter.setPen(QPen(QColor(223, 241, 255, 28), 1.0));
        painter.drawLine(area.left() + 18.0, area.top() + 1.0,
                         area.right() - 18.0, area.top() + 1.0);
        painter.restore();
    }

    void drawHeader(QPainter &painter, const QRectF &area) const
    {
        const QColor accent = GameKind == DAK_FUSION_AETHER_RELAY
            ? QColor(92, 224, 209) : QColor(206, 155, 255);
        painter.save();
        painter.setPen(QColor(236, 245, 255));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 19, QFont::DemiBold));
        painter.drawText(QRectF(area.left() + 24.0, area.top() + 12.0, 430.0, 32.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral(DAK_FUSION_GAME_NAME));

        painter.setPen(QColor(141, 164, 191));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 9));
        const QString description = GameKind == DAK_FUSION_AETHER_RELAY
            ? QStringLiteral("ORBITAL EXTRACTION  /  TETHER PHYSICS  /  PHASE-PULSE FLIGHT")
            : QStringLiteral("ARENA BOSS FIGHT  /  ORBITAL DODGE  /  SIX PHASE-LOCKED COUNTERS");
        painter.drawText(QRectF(area.left() + 25.0, area.top() + 47.0, 570.0, 20.0),
                         Qt::AlignLeft | Qt::AlignVCenter, description);

        drawMetric(painter, QRectF(area.right() - 560.0, area.top() + 19.0, 118.0, 47.0),
                   QStringLiteral("SCORE"), QString::number(state_.score), accent);
        drawMetric(painter, QRectF(area.right() - 430.0, area.top() + 19.0, 118.0, 47.0),
                   QStringLiteral("HULL"), QString::number(state_.hull),
                   QColor(255, 130, 139));
        drawMetric(painter, QRectF(area.right() - 300.0, area.top() + 19.0, 118.0, 47.0),
                   QStringLiteral("PULSE"), QString::number(state_.pulse_chain),
                   QColor(255, 211, 115));
        drawMetric(painter, QRectF(area.right() - 170.0, area.top() + 19.0, 144.0, 47.0),
                   QStringLiteral("PHASE"),
                   state_.phase_layer == 0U ? QStringLiteral("SOLID")
                                            : QStringLiteral("ECHO"), accent);
        painter.restore();
    }

    void drawMetric(QPainter &painter, const QRectF &area, const QString &label,
                    const QString &value, const QColor &accent) const
    {
        painter.save();
        painter.setPen(QColor(118, 143, 173));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 7, QFont::DemiBold));
        painter.drawText(QRectF(area.left(), area.top(), area.width(), 14.0),
                         Qt::AlignCenter, label);
        painter.setPen(accent);
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 12, QFont::DemiBold));
        painter.drawText(QRectF(area.left(), area.top() + 15.0, area.width(), 24.0),
                         Qt::AlignCenter, value);
        painter.restore();
    }

    void drawArena(QPainter &painter, const QRectF &area) const
    {
        painter.save();
        const QPointF center = area.center();
        const double radius = qMin(area.width(), area.height()) * 0.34;
        const QColor accent = GameKind == DAK_FUSION_AETHER_RELAY
            ? QColor(92, 224, 209) : QColor(206, 155, 255);
        const QRectF circle(center.x() - radius, center.y() - radius,
                            radius * 2.0, radius * 2.0);

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(51, 81, 112, 160), 1.0, Qt::DashLine));
        painter.drawEllipse(circle.adjusted(-38.0, -38.0, 38.0, 38.0));
        painter.setPen(QPen(QColor(79, 118, 154, 180), 1.4));
        painter.drawEllipse(circle);
        painter.setPen(QPen(QColor(38, 64, 94, 140), 1.0, Qt::DotLine));
        painter.drawEllipse(circle.adjusted(38.0, 38.0, -38.0, -38.0));

        const double radialScale = static_cast<double>(state_.orbit_radius_q16) / 47000.0;
        const QPointF player = orbitPoint(
            center, radius * radialScale, static_cast<uint32_t>(state_.orbit_angle_q16));

        const double beatPhase = static_cast<double>(state_.tick_index % 48U) / 48.0;
        painter.setPen(QPen(QColor(255, 218, 124, 150), 2.0));
        painter.drawArc(circle.adjusted(-10.0, -10.0, 10.0, 10.0),
                        90 * 16, -static_cast<int>(beatPhase * 360.0 * 16.0));

        if (GameKind == DAK_FUSION_AETHER_RELAY) {
            const uint32_t hazardAngle = movingAngle(
                state_.seed ^ UINT64_C(0xBADC0FFEE), state_.tick_index, 173U, 37U);
            const QPointF hazard = orbitPoint(center, radius * 1.15, hazardAngle);
            painter.setPen(QPen(QColor(255, 112, 127, 160), 2.0));
            painter.setBrush(QColor(255, 88, 115, 58));
            painter.drawEllipse(hazard, 13.0, 13.0);
            drawAetherTargets(painter, center, radius);
        } else {
            drawBoss(painter, center, radius);
        }

        painter.setPen(QPen(QColor(accent.red(), accent.green(), accent.blue(), 180), 2.0));
        painter.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 30));
        painter.drawEllipse(player, 17.0, 17.0);
        painter.setPen(QPen(QColor(239, 249, 255), 2.0));
        painter.setBrush(accent);
        painter.drawEllipse(player, 8.0, 8.0);

        if (state_.ghost_ticks > 0U) {
            painter.setPen(QPen(QColor(173, 225, 255, 180), 2.0, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(player, 29.0, 29.0);
        }
        if (state_.shield_ticks > 0U) {
            painter.setPen(QPen(QColor(255, 227, 145, 190), 3.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(player, 39.0, 39.0);
        }

        painter.setPen(QColor(173, 190, 210));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 9));
        painter.drawText(QRectF(area.left() + 20.0, area.top() + 18.0, 250.0, 22.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("SEED  %1").arg(state_.seed, 16, 16, QLatin1Char('0')));
        painter.drawText(QRectF(area.left() + 20.0, area.top() + 42.0, 250.0, 22.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("TICK  %1").arg(state_.tick_index));

        drawMeters(painter, area);
        painter.restore();
    }

    void drawAetherTargets(QPainter &painter, const QPointF &center, double radius) const
    {
        const uint32_t cargoAngle = movingAngle(
            state_.seed ^ (static_cast<uint64_t>(state_.cargo_collected) *
                           UINT64_C(0x9E3779B9)),
            state_.tick_index, 97U, 11U);
        const uint32_t gateAngle = movingAngle(
            state_.seed ^ UINT64_C(0x51A7E), state_.tick_index, 59U, 29U);
        const QPointF cargo = orbitPoint(center, radius * 0.92, cargoAngle);
        const QPointF gate = orbitPoint(center, radius * 1.15, gateAngle);

        painter.setPen(QPen(QColor(124, 245, 178, 185), 2.0));
        painter.setBrush(QColor(124, 245, 178, 45));
        painter.drawEllipse(cargo, 10.0, 10.0);
        painter.setPen(QPen(QColor(255, 211, 115, 200), 2.5));
        painter.setBrush(QColor(255, 211, 115, 35));
        painter.drawEllipse(gate, 15.0, 15.0);
        painter.setPen(QColor(192, 211, 232));
        painter.drawText(QRectF(gate.x() + 18.0, gate.y() - 12.0, 100.0, 20.0),
                         Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("GATE"));
    }

    void drawBoss(QPainter &painter, const QPointF &center, double radius) const
    {
        const uint32_t bossAngle = movingAngle(
            state_.seed ^ UINT64_C(0xA11CE5EED),
            state_.tick_index, 71U, 19U);
        const QPointF boss = orbitPoint(center, radius * 1.06, bossAngle);
        const QColor phaseColor = state_.boss_phase == 0U
            ? QColor(115, 185, 255) : QColor(217, 145, 255);
        const QColor bossColor = state_.boss_vulnerable_ticks > 0U
            ? QColor(255, 222, 126) : phaseColor;

        if (state_.boss_telegraph_ticks > 0U) {
            const QPointF strike = orbitPoint(
                center, radius * 1.06, state_.boss_attack_angle_q16);
            const QColor warning(255, 94, 112, 220);
            const QRectF outerBand = circleFor(center, radius * 1.23);
            const QRectF innerBand = circleFor(center, radius * 0.77);
            const QRectF targetBand =
                state_.boss_attack_kind == DAK_FUSION_BOSS_ATTACK_OUTER_SWEEP
                    ? outerBand
                    : state_.boss_attack_kind == DAK_FUSION_BOSS_ATTACK_INNER_RUPTURE
                        ? innerBand : circleFor(center, radius);
            const int startAngle = static_cast<int>(
                (static_cast<uint64_t>(state_.boss_attack_angle_q16) * 360U) /
                DAK_FUSION_FULL_TURN) * 16;
            painter.setPen(QPen(warning, 5.0, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawArc(targetBand, startAngle + 24 * 16, -48 * 16);
            painter.setPen(QPen(warning, 2.0));
            painter.drawLine(center, strike);
            painter.setBrush(QColor(255, 86, 108, 72));
            painter.drawEllipse(strike, 15.0, 15.0);
        }

        if (state_.boss_attack_active_ticks > 0U) {
            painter.setPen(QPen(QColor(255, 87, 105, 210), 4.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(center, radius * 1.20, radius * 1.20);
        }

        painter.setPen(QPen(bossColor, state_.boss_vulnerable_ticks > 0U ? 5.0 : 3.0));
        painter.setBrush(QColor(bossColor.red(), bossColor.green(), bossColor.blue(), 55));
        painter.drawEllipse(boss, 24.0, 24.0);
        painter.drawEllipse(boss, 13.0, 13.0);
        painter.setPen(QPen(QColor(242, 246, 255, 180), 1.5));
        painter.drawLine(boss + QPointF(-10.0, 0.0), boss + QPointF(10.0, 0.0));
        painter.drawLine(boss + QPointF(0.0, -10.0), boss + QPointF(0.0, 10.0));

        const QRectF healthTrack(center.x() - 84.0, center.y() - radius * 1.34,
                                 168.0, 10.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(26, 37, 55, 230));
        painter.drawRoundedRect(healthTrack, 5.0, 5.0);
        const double segmentGap = 3.0;
        const double segmentWidth = (healthTrack.width() - 5.0 * segmentGap) / 6.0;
        for (uint32_t index = 0U; index < 6U; ++index) {
            const QRectF segment(healthTrack.left() +
                                     static_cast<double>(index) * (segmentWidth + segmentGap),
                                 healthTrack.top(), segmentWidth, healthTrack.height());
            painter.setBrush(index < state_.boss_hp
                ? bossColor : QColor(54, 67, 87, 170));
            painter.drawRoundedRect(segment, 3.0, 3.0);
        }

        QString stageName = QStringLiteral("GRAVITIC SWEEP");
        if (state_.boss_stage == DAK_FUSION_BOSS_STAGE_RUPTURE)
            stageName = QStringLiteral("RIFT CORE RUPTURE");
        else if (state_.boss_stage == DAK_FUSION_BOSS_STAGE_PHASE_HUNT)
            stageName = QStringLiteral("PHASE HUNT");
        painter.setPen(QColor(221, 231, 245));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 8, QFont::DemiBold));
        painter.drawText(QRectF(healthTrack.left(), healthTrack.top() - 22.0,
                                healthTrack.width(), 18.0),
                         Qt::AlignCenter,
                         QStringLiteral("WARDEN  ·  %1  ·  %2/6")
                             .arg(stageName).arg(state_.boss_hp));

        if (state_.boss_telegraph_ticks > 0U) {
            const QString attackName =
                state_.boss_attack_kind == DAK_FUSION_BOSS_ATTACK_OUTER_SWEEP
                    ? QStringLiteral("OUTER SWEEP")
                    : state_.boss_attack_kind == DAK_FUSION_BOSS_ATTACK_INNER_RUPTURE
                        ? QStringLiteral("INNER RUPTURE")
                        : QStringLiteral("PHASE HUNT");
            painter.setPen(QColor(255, 132, 146));
            painter.setFont(QFont(QStringLiteral("Segoe UI"), 10, QFont::Bold));
            painter.drawText(QRectF(center.x() - 150.0, center.y() + radius * 0.90,
                                    300.0, 22.0),
                             Qt::AlignCenter,
                             QStringLiteral("%1  IN %2")
                                 .arg(attackName)
                                 .arg(state_.boss_telegraph_ticks));
        } else if (state_.boss_vulnerable_ticks > 0U) {
            painter.setPen(QColor(255, 225, 143));
            painter.setFont(QFont(QStringLiteral("Segoe UI"), 10, QFont::Bold));
            painter.drawText(QRectF(center.x() - 150.0, center.y() + radius * 0.90,
                                    300.0, 22.0),
                             Qt::AlignCenter,
                             QStringLiteral("CORE EXPOSED  ·  BEAT + PHASE + ANGLE"));
        }
    }

    QRectF circleFor(const QPointF &center, double radius) const
    {
        return QRectF(center.x() - radius, center.y() - radius,
                      radius * 2.0, radius * 2.0);
    }

    void drawMeters(QPainter &painter, const QRectF &area) const
    {
        const QRectF meter(area.left() + 20.0, area.bottom() - 48.0, 200.0, 10.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(32, 49, 69));
        painter.drawRoundedRect(meter, 5.0, 5.0);
        painter.setBrush(QColor(255, 144, 125));
        painter.drawRoundedRect(QRectF(meter.left(), meter.top(),
            meter.width() * static_cast<double>(state_.heat) / 1000.0, meter.height()),
            5.0, 5.0);

        const QRectF charge(meter.left() + 220.0, meter.top(), meter.width(), meter.height());
        painter.setBrush(QColor(32, 49, 69));
        painter.drawRoundedRect(charge, 5.0, 5.0);
        painter.setBrush(QColor(92, 224, 209));
        painter.drawRoundedRect(QRectF(charge.left(), charge.top(),
            charge.width() * static_cast<double>(state_.charge) / 1000.0, charge.height()),
            5.0, 5.0);

        painter.setPen(QColor(157, 179, 204));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 8));
        painter.drawText(QRectF(meter.left(), meter.top() - 18.0, 90.0, 15.0),
                         Qt::AlignLeft, QStringLiteral("HEAT"));
        painter.drawText(QRectF(charge.left(), charge.top() - 18.0, 90.0, 15.0),
                         Qt::AlignLeft, QStringLiteral("TETHER"));
    }

    void drawFooter(QPainter &painter, const QRectF &area) const
    {
        painter.save();
        painter.setPen(QColor(210, 224, 240));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 10, QFont::DemiBold));
        const QString instruction = GameKind == DAK_FUSION_AETHER_RELAY
            ? QStringLiteral("HOLD  build tether torque  ·  RELEASE  sling across the orbit  ·  TAP ON BEAT  shift phase + pulse")
            : QStringLiteral("READ THE RED TELEGRAPH  ·  DODGE THE ATTACK LANE  ·  COUNTER WHEN THE CORE OPENS ON BEAT");
        painter.drawText(QRectF(area.left() + 22.0, area.top() + 8.0,
                                area.width() - 44.0, 23.0),
                         Qt::AlignCenter, instruction);
        painter.setPen(QColor(122, 148, 177));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 8));
        painter.drawText(QRectF(area.left() + 22.0, area.top() + 34.0,
                                area.width() - 44.0, 18.0),
                         Qt::AlignCenter,
                         QStringLiteral("SPACE / LEFT CLICK  ·  P PAUSE  ·  R RESTART"));
        painter.restore();
    }

    void drawOverlay(QPainter &painter, const QRectF &area,
                     const QString &heading, const QString &detail) const
    {
        painter.save();
        painter.fillRect(area, QColor(5, 9, 17, 185));
        painter.setPen(QPen(QColor(136, 188, 225, 120), 1.4));
        painter.setBrush(QColor(12, 23, 39, 232));
        const QRectF card(area.center().x() - 230.0, area.center().y() - 72.0,
                          460.0, 144.0);
        painter.drawRoundedRect(card, 20.0, 20.0);
        painter.setPen(QColor(231, 243, 255));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 22, QFont::DemiBold));
        painter.drawText(QRectF(card.left() + 18.0, card.top() + 26.0,
                                card.width() - 36.0, 38.0),
                         Qt::AlignCenter, heading);
        painter.setPen(QColor(155, 183, 211));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 10));
        painter.drawText(QRectF(card.left() + 18.0, card.top() + 78.0,
                                card.width() - 36.0, 24.0),
                         Qt::AlignCenter, detail);
        painter.restore();
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->isAutoRepeat()) {
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return) {
            if (!actionDown_ &&
                state_.outcome == static_cast<uint32_t>(DAK_FUSION_RUNNING)) {
                actionDown_ = true;
                pendingPress_ = true;
            }
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_P) {
            paused_ = !paused_;
            actionDown_ = false;
            event->accept();
            update();
            return;
        }
        if (event->key() == Qt::Key_R) {
            resetRun();
            event->accept();
            return;
        }
        QWidget::keyPressEvent(event);
    }

    void keyReleaseEvent(QKeyEvent *event) override
    {
        if (!event->isAutoRepeat() &&
            (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return)) {
            actionDown_ = false;
            event->accept();
            return;
        }
        QWidget::keyReleaseEvent(event);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton &&
            state_.outcome == static_cast<uint32_t>(DAK_FUSION_RUNNING)) {
            if (!actionDown_) {
                actionDown_ = true;
                pendingPress_ = true;
            }
            setFocus();
            event->accept();
            return;
        }
        QWidget::mousePressEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            actionDown_ = false;
            event->accept();
            return;
        }
        QWidget::mouseReleaseEvent(event);
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        actionDown_ = false;
        QWidget::focusOutEvent(event);
    }

    DakFusionState state_{};
    QTimer timer_;
    QElapsedTimer clock_;
    uint64_t accumulatorNs_ = 0U;
    bool actionDown_ = false;
    bool pendingPress_ = false;
    bool paused_ = false;
};

int selfTest()
{
    DakFusionState state{};
    DakFusionInput input{};
    uint64_t digest = 0U;
    if (dak_fusion_state_init(&state, GameKind, UINT64_C(0xD4A71C5EED)) != DAK_FUSION_OK)
        return 1;

    for (uint32_t tick = 0U; tick < 240U; ++tick) {
        input.pressed = tick % 48U == 0U ? 1U : 0U;
        input.held = tick % 72U < 12U ? 1U : 0U;
        input.dt_ticks = 1U;
        if (state.outcome == static_cast<uint32_t>(DAK_FUSION_RUNNING) &&
            dak_fusion_step(&state, &input) != DAK_FUSION_OK) return 2;
    }
    if (dak_fusion_state_digest(&state, &digest) != DAK_FUSION_OK || digest == 0U)
        return 3;
    return state.struct_size == sizeof(state) ? 0 : 4;
}
}

int main(int argc, char *argv[])
{
    if (argc > 1 && std::strcmp(argv[1], "--self-test") == 0)
        return selfTest();

    QApplication application(argc, argv);
    FusionWindow window;
    window.show();
    return application.exec();
}
