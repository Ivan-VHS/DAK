#include "dak/arcade1b/fusion.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QFont>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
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
            drawOverlay(painter, arena, QStringLiteral("SECTOR CLEARED"),
                        QStringLiteral("R to run the sector again"));
        } else if (state_.outcome == static_cast<uint32_t>(DAK_FUSION_LOST)) {
            drawOverlay(painter, arena, QStringLiteral("HULL BREACHED"),
                        QStringLiteral("R to try a different rhythm"));
        }
    }

    void drawBackdrop(QPainter &painter, const QRectF &bounds) const
    {
        painter.save();
        if (GameKind != DAK_FUSION_RIFT_WARDEN) {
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
            return;
        }

        QLinearGradient night(bounds.topLeft(), bounds.bottomRight());
        night.setColorAt(0.0, QColor(24, 17, 15));
        night.setColorAt(0.42, QColor(13, 14, 19));
        night.setColorAt(1.0, QColor(8, 9, 12));
        painter.fillRect(bounds, night);

        const QRectF skyline(bounds.left(), bounds.top() + bounds.height() * 0.12,
                             bounds.width(), bounds.height() * 0.67);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(17, 16, 17, 235));
        painter.drawRect(QRectF(skyline.left(), skyline.top() + skyline.height() * 0.48,
                                skyline.width(), skyline.height() * 0.52));

        // Broken Gothic arches and towers make the orbit feel anchored in a place.
        for (int side = 0; side < 5; ++side) {
            const qreal x = skyline.left() + 18.0 +
                static_cast<qreal>(side) * (skyline.width() - 36.0) / 4.0;
            const qreal archWidth = side == 2 ? 86.0 : 64.0;
            const qreal archHeight = skyline.height() * (side == 2 ? 0.82 : 0.62);
            QPainterPath arch;
            arch.moveTo(x - archWidth * 0.5, skyline.bottom());
            arch.lineTo(x - archWidth * 0.5, skyline.bottom() - archHeight * 0.56);
            arch.cubicTo(x - archWidth * 0.48, skyline.bottom() - archHeight * 0.93,
                         x + archWidth * 0.12, skyline.bottom() - archHeight * 1.02,
                         x, skyline.bottom() - archHeight);
            arch.cubicTo(x + archWidth * 0.15, skyline.bottom() - archHeight * 1.02,
                         x + archWidth * 0.48, skyline.bottom() - archHeight * 0.93,
                         x + archWidth * 0.5, skyline.bottom() - archHeight * 0.56);
            arch.lineTo(x + archWidth * 0.5, skyline.bottom());
            arch.closeSubpath();
            painter.setPen(QPen(QColor(77, 61, 48, 170), 3.0));
            painter.setBrush(QColor(21, 19, 19, 244));
            painter.drawPath(arch);
            painter.setPen(QPen(QColor(135, 101, 66, 58), 1.0));
            painter.drawLine(x - archWidth * 0.38, skyline.bottom() - archHeight * 0.18,
                             x + archWidth * 0.38, skyline.bottom() - archHeight * 0.18);
        }

        const bool hogfather = state_.boss_hp > 4U;
        const bool swamp = state_.boss_hp > 2U && !hogfather;

        if (hogfather) {
            // Snowbound village roofs and warm windows: the folk-horror arena.
            for (int house = 0; house < 2; ++house) {
                const qreal x = bounds.left() + (house == 0 ? 12.0 : bounds.width() - 132.0);
                const qreal base = skyline.bottom() - 10.0;
                QPainterPath roof;
                roof.moveTo(x - 8.0, base - 26.0);
                roof.lineTo(x + 52.0, base - 76.0);
                roof.lineTo(x + 116.0, base - 25.0);
                roof.closeSubpath();
                painter.setPen(QPen(QColor(64, 43, 34, 230), 3.0));
                painter.setBrush(QColor(35, 27, 25, 248));
                painter.drawPath(roof);
                painter.setPen(QPen(QColor(210, 196, 169, 125), 3.0, Qt::SolidLine,
                                    Qt::RoundCap));
                painter.drawLine(QPointF(x + 1.0, base - 30.0),
                                 QPointF(x + 51.0, base - 69.0));
                painter.drawLine(QPointF(x + 56.0, base - 70.0),
                                 QPointF(x + 109.0, base - 28.0));
                painter.setPen(QPen(QColor(86, 61, 45, 230), 2.0));
                painter.setBrush(QColor(26, 24, 23, 245));
                painter.drawRect(QRectF(x + 10.0, base - 29.0, 94.0, 42.0));
                for (int window = 0; window < 2; ++window) {
                    const QRectF pane(x + 25.0 + window * 45.0, base - 20.0, 15.0, 18.0);
                    QRadialGradient windowGlow(pane.center(), 24.0);
                    windowGlow.setColorAt(0.0, QColor(255, 181, 88, 110));
                    windowGlow.setColorAt(1.0, QColor(255, 142, 52, 0));
                    painter.setPen(Qt::NoPen);
                    painter.setBrush(windowGlow);
                    painter.drawEllipse(pane.center(), 24.0, 24.0);
                    painter.setBrush(QColor(255, 180, 79, 220));
                    painter.drawRect(pane);
                }
            }
            painter.setPen(QPen(QColor(230, 219, 195, 78), 2.0));
            painter.drawLine(QPointF(bounds.left(), floorTop + 2.0),
                             QPointF(bounds.right(), floorTop + 2.0));
        } else if (swamp) {
            // A drowned graveyard replaces the village: headstones, dead roots and fungi.
            painter.setPen(QPen(QColor(42, 54, 43, 210), 7.0, Qt::SolidLine, Qt::RoundCap));
            for (int tree = 0; tree < 2; ++tree) {
                const qreal x = bounds.left() + (tree == 0 ? 36.0 : bounds.width() - 36.0);
                const qreal direction = tree == 0 ? 1.0 : -1.0;
                painter.drawLine(QPointF(x, floorTop + 10.0),
                                 QPointF(x + direction * 8.0, skyline.top() + 48.0));
                painter.drawLine(QPointF(x + direction * 4.0, skyline.top() + 112.0),
                                 QPointF(x + direction * 54.0, skyline.top() + 66.0));
                painter.drawLine(QPointF(x + direction * 8.0, skyline.top() + 91.0),
                                 QPointF(x - direction * 27.0, skyline.top() + 38.0));
                painter.drawLine(QPointF(x + direction * 33.0, skyline.top() + 83.0),
                                 QPointF(x + direction * 70.0, skyline.top() + 54.0));
            }
            for (int grave = 0; grave < 5; ++grave) {
                const qreal x = bounds.left() + 105.0 + grave * 48.0;
                const qreal y = floorTop - 18.0 - (grave % 2) * 8.0;
                QPainterPath stone;
                stone.moveTo(x - 13.0, y + 34.0);
                stone.lineTo(x - 13.0, y + 10.0);
                stone.cubicTo(x - 13.0, y - 9.0, x + 13.0, y - 9.0, x + 13.0, y + 10.0);
                stone.lineTo(x + 13.0, y + 34.0);
                stone.closeSubpath();
                painter.setPen(QPen(QColor(99, 108, 88, 120), 1.6));
                painter.setBrush(QColor(35, 43, 39, 226));
                painter.drawPath(stone);
                painter.setPen(QPen(QColor(148, 158, 126, 90), 1.0));
                painter.drawLine(QPointF(x - 6.0, y + 12.0),
                                 QPointF(x + 6.0, y + 12.0));
            }
            for (int fungus = 0; fungus < 7; ++fungus) {
                const qreal x = bounds.left() + 56.0 + fungus * 71.0;
                const qreal y = floorTop + 22.0 + (fungus % 3) * 5.0;
                QRadialGradient glow(QPointF(x, y), 19.0);
                glow.setColorAt(0.0, QColor(142, 183, 99, 112));
                glow.setColorAt(1.0, QColor(94, 133, 69, 0));
                painter.setPen(Qt::NoPen);
                painter.setBrush(glow);
                painter.drawEllipse(QPointF(x, y), 19.0, 19.0);
                painter.setBrush(QColor(149, 164, 102, 210));
                painter.drawEllipse(QPointF(x, y), 3.0, 5.0);
            }
        } else {
            // The executioner's courtyard is a mechanical castle, not another ruin.
            for (int side = 0; side < 2; ++side) {
                const QPointF gearCenter(
                    bounds.left() + (side == 0 ? 77.0 : bounds.width() - 77.0),
                    skyline.top() + skyline.height() * 0.49);
                const qreal gearRadius = 32.0;
                painter.setPen(QPen(QColor(129, 91, 56, 150), 4.0));
                painter.setBrush(QColor(28, 27, 26, 214));
                painter.drawEllipse(gearCenter, gearRadius, gearRadius);
                painter.setPen(QPen(QColor(190, 139, 79, 150), 2.0));
                painter.drawEllipse(gearCenter, 14.0, 14.0);
                for (int tooth = 0; tooth < 12; ++tooth) {
                    const double a = static_cast<double>(tooth) / 12.0 * 2.0 * Pi;
                    const QPointF from(gearCenter.x() + std::cos(a) * (gearRadius - 3.0),
                                       gearCenter.y() + std::sin(a) * (gearRadius - 3.0));
                    const QPointF to(gearCenter.x() + std::cos(a) * (gearRadius + 7.0),
                                     gearCenter.y() + std::sin(a) * (gearRadius + 7.0));
                    painter.drawLine(from, to);
                }
            }
            painter.setPen(QPen(QColor(139, 103, 69, 135), 3.0));
            painter.drawLine(QPointF(bounds.left() + 22.0, skyline.top() + 30.0),
                             QPointF(bounds.left() + 22.0, floorTop - 3.0));
            painter.drawLine(QPointF(bounds.right() - 22.0, skyline.top() + 30.0),
                             QPointF(bounds.right() - 22.0, floorTop - 3.0));
            painter.setPen(QPen(QColor(186, 153, 113, 85), 2.0));
            painter.drawLine(QPointF(bounds.left() + 22.0, skyline.top() + 38.0),
                             QPointF(bounds.left() + 77.0, skyline.top() + 38.0));
            painter.drawLine(QPointF(bounds.right() - 77.0, skyline.top() + 38.0),
                             QPointF(bounds.right() - 22.0, skyline.top() + 38.0));
        }

        // The three Warden masks tint the same arena without changing combat rules.
        const QColor mistColor = hogfather ? QColor(107, 75, 61, 52)
            : (swamp ? QColor(65, 106, 75, 74) : QColor(92, 66, 107, 58));
        for (int layer = 0; layer < 3; ++layer) {
            QRadialGradient mist(
                QPointF(bounds.left() + bounds.width() * (0.22 + layer * 0.27),
                        bounds.top() + bounds.height() * 0.57),
                bounds.width() * (0.24 + layer * 0.08));
            mist.setColorAt(0.0, mistColor);
            mist.setColorAt(1.0, QColor(mistColor.red(), mistColor.green(),
                                        mistColor.blue(), 0));
            painter.setPen(Qt::NoPen);
            painter.setBrush(mist);
            painter.drawEllipse(mist.center(), mist.radius(), mist.radius() * 0.38);
        }

        // Wet flagstones: broken perspective seams and irregular joints.
        const qreal floorTop = bounds.top() + bounds.height() * 0.70;
        painter.setPen(QPen(QColor(118, 94, 75, 72), 1.0));
        for (int row = 0; row < 5; ++row) {
            const qreal y = floorTop + static_cast<qreal>(row) * 17.0;
            painter.drawLine(QPointF(bounds.left(), y), QPointF(bounds.right(), y + row * 1.5));
        }
        for (int column = -3; column < 18; ++column) {
            const qreal x = bounds.left() + static_cast<qreal>(column) * bounds.width() / 13.0;
            painter.drawLine(QPointF(bounds.center().x(), floorTop),
                             QPointF(x, bounds.bottom()));
        }
        painter.setPen(QPen(QColor(214, 151, 81, 26), 1.0));
        for (int stone = 0; stone < 28; ++stone) {
            const qreal x = bounds.left() + static_cast<qreal>((stone * 47) % 997) /
                997.0 * bounds.width();
            const qreal y = floorTop + static_cast<qreal>((stone * 31) % 73);
            painter.drawLine(QPointF(x, y), QPointF(x + 12.0, y + 2.0));
        }

        // Visible lanterns are the warm practical light sources for this scene.
        for (int side = 0; side < 2; ++side) {
            const QPointF lantern(bounds.left() + (side == 0 ? 54.0 : bounds.width() - 54.0),
                                  bounds.top() + bounds.height() * 0.44);
            QRadialGradient fire(lantern, 112.0);
            fire.setColorAt(0.0, QColor(255, 160, 53, 88));
            fire.setColorAt(0.18, QColor(255, 125, 35, 46));
            fire.setColorAt(1.0, QColor(255, 125, 35, 0));
            painter.setPen(Qt::NoPen);
            painter.setBrush(fire);
            painter.drawEllipse(lantern, 112.0, 112.0);
            painter.setPen(QPen(QColor(111, 75, 43), 2.0));
            painter.setBrush(QColor(37, 26, 21));
            painter.drawRoundedRect(QRectF(lantern.x() - 6.0, lantern.y() - 12.0,
                                           12.0, 24.0), 3.0, 3.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(255, 184, 84));
            painter.drawEllipse(lantern, 3.0, 7.0);
        }

        // Slow, deterministic weather: ash in the first mask, spores in the second,
        // and rain in the final mechanism form. No random state enters simulation.
        for (int particle = 0; particle < 54; ++particle) {
            const qreal x = bounds.left() +
                static_cast<qreal>((particle * 83 + static_cast<int>(state_.tick_index % 97U) * 3) % 997) /
                997.0 * bounds.width();
            const qreal y = bounds.top() +
                static_cast<qreal>((particle * 47 + static_cast<int>(state_.tick_index % 131U) * 2) % 613) /
                613.0 * bounds.height();
            if (swamp) {
                painter.setPen(QPen(QColor(146, 184, 110, 94), 1.4));
                painter.drawPoint(QPointF(x, y));
            } else if (!hogfather) {
                painter.setPen(QPen(QColor(112, 157, 171, 86), 1.0));
                painter.drawLine(QPointF(x, y), QPointF(x - 4.0, y + 10.0));
            } else {
                painter.setPen(QPen(QColor(218, 201, 176, 95), 1.2));
                painter.drawLine(QPointF(x, y), QPointF(x + 2.0, y + 4.0));
            }
        }

        if (state_.last_hit_tick > 0U && state_.tick_index - state_.last_hit_tick < 8U) {
            const int alpha = static_cast<int>(
                46U - (state_.tick_index - state_.last_hit_tick) * 5U);
            painter.fillRect(bounds, QColor(153, 24, 22, qMax(0, alpha)));
        }
        painter.restore();
    }

    void drawPanel(QPainter &painter, const QRectF &area) const
    {
        painter.save();
        if (GameKind != DAK_FUSION_RIFT_WARDEN) {
            painter.setPen(QPen(QColor(128, 176, 220, 70), 1.2));
            painter.setBrush(QColor(15, 27, 44, 218));
            painter.drawRoundedRect(area, 18.0, 18.0);
            painter.setPen(QPen(QColor(223, 241, 255, 28), 1.0));
            painter.drawLine(area.left() + 18.0, area.top() + 1.0,
                             area.right() - 18.0, area.top() + 1.0);
            painter.restore();
            return;
        }

        QLinearGradient bronze(area.topLeft(), area.bottomRight());
        bronze.setColorAt(0.0, QColor(64, 46, 34, 238));
        bronze.setColorAt(0.45, QColor(27, 25, 24, 244));
        bronze.setColorAt(1.0, QColor(45, 33, 27, 238));
        painter.setPen(QPen(QColor(139, 105, 67, 190), 1.5));
        painter.setBrush(bronze);
        painter.drawRoundedRect(area, 8.0, 8.0);
        painter.setPen(QPen(QColor(224, 180, 102, 72), 1.0));
        painter.drawRoundedRect(area.adjusted(5.0, 5.0, -5.0, -5.0), 5.0, 5.0);
        painter.setPen(QPen(QColor(206, 165, 102, 120), 1.1));
        const qreal ornament = qMin<qreal>(18.0, area.height() * 0.22);
        painter.drawLine(area.left() + 16.0, area.top() + ornament,
                         area.left() + 48.0, area.top() + ornament);
        painter.drawLine(area.right() - 48.0, area.bottom() - ornament,
                         area.right() - 16.0, area.bottom() - ornament);
        painter.restore();
    }

    void drawHeader(QPainter &painter, const QRectF &area) const
    {
        painter.save();
        const bool rift = GameKind == DAK_FUSION_RIFT_WARDEN;
        const QColor accent = rift
            ? (state_.boss_phase == 0U ? QColor(255, 179, 61) : QColor(177, 111, 211))
            : QColor(92, 224, 209);
        painter.setPen(rift ? QColor(239, 224, 196) : QColor(236, 245, 255));
        painter.setFont(QFont(rift ? QStringLiteral("Georgia") : QStringLiteral("Segoe UI"),
                              rift ? 22 : 19, QFont::DemiBold));
        painter.drawText(QRectF(area.left() + 24.0, area.top() + 8.0, 430.0, 36.0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral(DAK_FUSION_GAME_NAME));

        painter.setPen(rift ? QColor(191, 161, 127) : QColor(141, 164, 191));
        painter.setFont(QFont(rift ? QStringLiteral("Georgia") : QStringLiteral("Segoe UI"), 9));
        const QString description = !rift
            ? QStringLiteral("ORBITAL EXTRACTION  /  TETHER PHYSICS  /  PHASE-PULSE FLIGHT")
            : QStringLiteral("THE SIX SEALS  /  ORBITAL RITUAL  /  SOLID ↔ ECHO");
        painter.drawText(QRectF(area.left() + 25.0, area.top() + 48.0, 570.0, 20.0),
                         Qt::AlignLeft | Qt::AlignVCenter, description);

        drawMetric(painter, QRectF(area.right() - 560.0, area.top() + 19.0, 118.0, 47.0),
                   QStringLiteral("SCORE"), QString::number(state_.score), accent);
        drawMetric(painter, QRectF(area.right() - 430.0, area.top() + 19.0, 118.0, 47.0),
                   QStringLiteral("HULL"), QString::number(state_.hull),
                   rift ? QColor(196, 74, 56) : QColor(255, 130, 139));
        drawMetric(painter, QRectF(area.right() - 300.0, area.top() + 19.0, 118.0, 47.0),
                   QStringLiteral("PULSE"), QString::number(state_.pulse_chain),
                   rift ? QColor(255, 202, 101) : QColor(255, 211, 115));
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
        const bool rift = GameKind == DAK_FUSION_RIFT_WARDEN;
        const QColor accent = rift
            ? (state_.boss_phase == 0U ? QColor(255, 179, 61) : QColor(177, 111, 211))
            : QColor(92, 224, 209);
        const QRectF circle(center.x() - radius, center.y() - radius,
                            radius * 2.0, radius * 2.0);

        painter.setBrush(Qt::NoBrush);
        if (rift) {
            painter.setPen(QPen(QColor(96, 70, 51, 168), 3.0));
            painter.drawEllipse(circle.adjusted(-43.0, -43.0, 43.0, 43.0));
            painter.setPen(QPen(QColor(149, 111, 71, 190), 1.6));
            painter.drawEllipse(circle);
            painter.setPen(QPen(QColor(63, 106, 76, 125), 5.0, Qt::DotLine));
            painter.drawEllipse(circle.adjusted(35.0, 35.0, -35.0, -35.0));
            painter.setPen(QPen(QColor(195, 150, 93, 42), 1.0));
            for (int mark = 0; mark < 24; ++mark) {
                const double a = static_cast<double>(mark) / 24.0 * 2.0 * Pi;
                const QPointF from(center.x() + std::cos(a) * radius * 0.96,
                                   center.y() + std::sin(a) * radius * 0.96);
                const QPointF to(center.x() + std::cos(a) * radius * 1.04,
                                 center.y() + std::sin(a) * radius * 1.04);
                painter.drawLine(from, to);
            }
        } else {
            painter.setPen(QPen(QColor(51, 81, 112, 160), 1.0, Qt::DashLine));
            painter.drawEllipse(circle.adjusted(-38.0, -38.0, 38.0, 38.0));
            painter.setPen(QPen(QColor(79, 118, 154, 180), 1.4));
            painter.drawEllipse(circle);
            painter.setPen(QPen(QColor(38, 64, 94, 140), 1.0, Qt::DotLine));
            painter.drawEllipse(circle.adjusted(38.0, 38.0, -38.0, -38.0));
        }

        const double radialScale = static_cast<double>(state_.orbit_radius_q16) / 47000.0;
        const QPointF player = orbitPoint(
            center, radius * radialScale, static_cast<uint32_t>(state_.orbit_angle_q16));

        const double beatPhase = static_cast<double>(state_.tick_index % 48U) / 48.0;
        painter.setPen(QPen(rift ? QColor(255, 191, 88, 174) : QColor(255, 218, 124, 150),
                            rift ? 3.0 : 2.0));
        painter.drawArc(circle.adjusted(-10.0, -10.0, 10.0, 10.0),
                        90 * 16, -static_cast<int>(beatPhase * 360.0 * 16.0));

        if (rift) {
            const uint64_t nextAttackTick =
                (state_.tick_index / DAK_FUSION_WARDEN_ATTACK_INTERVAL_TICKS + 1U) * DAK_FUSION_WARDEN_ATTACK_INTERVAL_TICKS;
            const uint32_t telegraphAngle = movingAngle(
                state_.seed ^ UINT64_C(0xF1E1D5), nextAttackTick, 127U, 23U);
            const QPointF impact = orbitPoint(center, radius * 1.08, telegraphAngle);
            const uint64_t remaining = nextAttackTick - state_.tick_index;
            const int telegraphAlpha = remaining <= 7U ? 220 : 92;
            painter.setPen(QPen(QColor(183, 28, 28, telegraphAlpha), 2.2, Qt::DashLine));
            painter.drawLine(center, impact);
            painter.setPen(QPen(QColor(198, 54, 40, telegraphAlpha), 2.0));
            painter.setBrush(QColor(183, 28, 28, telegraphAlpha / 6));
            painter.drawEllipse(impact, 18.0, 18.0);
            painter.setPen(QColor(225, 177, 130, telegraphAlpha));
            painter.setFont(QFont(QStringLiteral("Georgia"), 8, QFont::Bold));
            painter.drawText(QRectF(impact.x() + 16.0, impact.y() - 23.0, 92.0, 18.0),
                             Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("INCOMING"));
        } else {
            const uint32_t hazardAngle = movingAngle(
                state_.seed ^ UINT64_C(0xBADC0FFEE), state_.tick_index, 173U, 37U);
            const QPointF hazard = orbitPoint(center, radius * 1.15, hazardAngle);
            painter.setPen(QPen(QColor(255, 112, 127, 160), 2.0));
            painter.setBrush(QColor(255, 88, 115, 58));
            painter.drawEllipse(hazard, 13.0, 13.0);
        }

        if (GameKind == DAK_FUSION_AETHER_RELAY) drawAetherTargets(painter, center, radius);
        else drawBoss(painter, center, radius);

        // A short orbit trail gives the tether trajectory visible inertia.
        if (rift) {
            for (int trail = 5; trail >= 1; --trail) {
                const int64_t lagged = static_cast<int64_t>(state_.orbit_angle_q16) -
                    static_cast<int64_t>(state_.orbit_speed_q16) * trail * 2;
                const int64_t wrapped = (lagged % static_cast<int64_t>(DAK_FUSION_FULL_TURN) +
                    static_cast<int64_t>(DAK_FUSION_FULL_TURN)) %
                    static_cast<int64_t>(DAK_FUSION_FULL_TURN);
                const QPointF trailPoint = orbitPoint(
                    center, radius * radialScale, static_cast<uint32_t>(wrapped));
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(255, 179, 61, 22 + (5 - trail) * 7));
                painter.drawEllipse(trailPoint, 6.0 + (5 - trail), 6.0 + (5 - trail));
            }
        }

        QRadialGradient playerGlow(player, rift ? 36.0 : 22.0);
        playerGlow.setColorAt(0.0, QColor(accent.red(), accent.green(), accent.blue(), 124));
        playerGlow.setColorAt(1.0, QColor(accent.red(), accent.green(), accent.blue(), 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(playerGlow);
        painter.drawEllipse(player, rift ? 36.0 : 22.0, rift ? 36.0 : 22.0);
        painter.setPen(QPen(QColor(accent.red(), accent.green(), accent.blue(), 190), 2.0));
        painter.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 42));
        painter.drawEllipse(player, 17.0, 17.0);
        painter.setPen(QPen(rift ? QColor(239, 226, 198) : QColor(239, 249, 255), 2.0));
        painter.setBrush(accent);
        painter.drawEllipse(player, 8.0, 8.0);

        if (state_.ghost_ticks > 0U) {
            painter.setPen(QPen(rift ? QColor(176, 115, 219, 200) : QColor(173, 225, 255, 180),
                                2.0, Qt::DashLine));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(player, 29.0, 29.0);
        }
        if (state_.shield_ticks > 0U) {
            painter.setPen(QPen(rift ? QColor(255, 202, 103, 220) : QColor(255, 227, 145, 190), 3.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(player, 39.0, 39.0);
        }

        painter.setPen(rift ? QColor(195, 170, 143) : QColor(173, 190, 210));
        painter.setFont(QFont(rift ? QStringLiteral("Courier New") : QStringLiteral("Segoe UI"), 8));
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
        const bool hogfather = state_.boss_hp > 4U;
        const bool swampGolem = state_.boss_hp > 2U && !hogfather;
        const QColor phaseLight = state_.boss_phase == 0U
            ? QColor(255, 178, 64) : QColor(172, 104, 209);
        const QColor hideColor = hogfather ? QColor(87, 45, 33)
            : (swampGolem ? QColor(53, 76, 52) : QColor(51, 48, 46));
        const QColor trimColor = hogfather ? QColor(163, 74, 41)
            : (swampGolem ? QColor(111, 126, 76) : QColor(151, 102, 59));
        const QString formName = hogfather ? QStringLiteral("HOGFATHER")
            : (swampGolem ? QStringLiteral("SWAMP GOLEM")
                          : QStringLiteral("CLOCKWORK EXECUTIONER"));

        painter.save();
        painter.translate(boss);
        const qreal scale = qBound<qreal>(0.78, static_cast<qreal>(radius) / 205.0, 1.18);
        painter.scale(scale, scale);

        QRadialGradient aura(QPointF(0.0, 0.0), 76.0);
        aura.setColorAt(0.0, QColor(phaseLight.red(), phaseLight.green(), phaseLight.blue(), 90));
        aura.setColorAt(0.45, QColor(phaseLight.red(), phaseLight.green(), phaseLight.blue(), 28));
        aura.setColorAt(1.0, QColor(phaseLight.red(), phaseLight.green(), phaseLight.blue(), 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(aura);
        painter.drawEllipse(QPointF(0.0, 0.0), 76.0, 76.0);

        // Shared heavy silhouette; each seal changes the Warden's material history.
        painter.setPen(QPen(QColor(21, 16, 14), 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath torso;
        if (hogfather) {
            torso.moveTo(-26.0, -6.0);
            torso.cubicTo(-34.0, 5.0, -29.0, 27.0, -19.0, 34.0);
            torso.lineTo(19.0, 34.0);
            torso.cubicTo(29.0, 24.0, 32.0, 4.0, 23.0, -7.0);
            torso.closeSubpath();
        } else if (swampGolem) {
            torso.moveTo(-30.0, 20.0);
            torso.lineTo(-27.0, -7.0);
            torso.lineTo(-16.0, -24.0);
            torso.lineTo(2.0, -30.0);
            torso.lineTo(25.0, -18.0);
            torso.lineTo(31.0, 10.0);
            torso.lineTo(24.0, 35.0);
            torso.lineTo(-21.0, 37.0);
            torso.closeSubpath();
        } else {
            torso.moveTo(-24.0, 32.0);
            torso.lineTo(-21.0, -13.0);
            torso.lineTo(-12.0, -27.0);
            torso.lineTo(13.0, -27.0);
            torso.lineTo(23.0, -13.0);
            torso.lineTo(25.0, 32.0);
            torso.closeSubpath();
        }
        QLinearGradient armor(-25.0, -30.0, 25.0, 38.0);
        armor.setColorAt(0.0, trimColor);
        armor.setColorAt(0.5, hideColor);
        armor.setColorAt(1.0, QColor(24, 22, 21));
        painter.setBrush(armor);
        painter.drawPath(torso);

        if (hogfather) {
            // Folkloric butcher mask, tusks, horns and a chipped cleaver.
            painter.setPen(QPen(QColor(27, 17, 14), 4.0, Qt::SolidLine, Qt::RoundCap));
            painter.setBrush(QColor(109, 54, 39));
            painter.drawEllipse(QRectF(-19.0, -43.0, 38.0, 35.0));
            painter.setPen(QPen(QColor(177, 111, 78), 2.0));
            painter.drawArc(QRectF(-18.0, -47.0, 36.0, 26.0), 15 * 16, 150 * 16);
            painter.drawLine(QPointF(-12.0, -39.0), QPointF(-31.0, -57.0));
            painter.drawLine(QPointF(12.0, -39.0), QPointF(31.0, -57.0));
            painter.setPen(QPen(QColor(233, 205, 170), 3.0));
            painter.drawLine(QPointF(-10.0, -12.0), QPointF(-15.0, -3.0));
            painter.drawLine(QPointF(10.0, -12.0), QPointF(15.0, -3.0));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(189, 36, 28));
            painter.drawEllipse(QPointF(-7.0, -29.0), 3.0, 2.2);
            painter.drawEllipse(QPointF(7.0, -29.0), 3.0, 2.2);
            painter.setPen(QPen(QColor(116, 82, 53), 5.0, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(QPointF(24.0, 2.0), QPointF(42.0, 30.0));
            painter.setPen(QPen(QColor(177, 144, 102), 3.0));
            painter.drawLine(QPointF(38.0, 25.0), QPointF(52.0, 9.0));
            painter.drawLine(QPointF(52.0, 9.0), QPointF(45.0, 2.0));
            painter.setPen(QPen(QColor(124, 74, 53), 2.0));
            painter.drawLine(QPointF(-19.0, 14.0), QPointF(17.0, 14.0));
        } else if (swampGolem) {
            // Moss, root scars, wet stone plates and a pair of ancient violet eyes.
            painter.setPen(QPen(QColor(91, 113, 70), 5.0, Qt::SolidLine, Qt::RoundCap));
            painter.drawArc(QRectF(-29.0, -43.0, 58.0, 35.0), 8 * 16, 164 * 16);
            painter.drawLine(QPointF(-22.0, 20.0), QPointF(-40.0, 41.0));
            painter.drawLine(QPointF(20.0, 22.0), QPointF(38.0, 42.0));
            painter.setPen(QPen(QColor(29, 37, 31), 3.0));
            painter.drawLine(QPointF(-5.0, -18.0), QPointF(-13.0, 0.0));
            painter.drawLine(QPointF(-13.0, 0.0), QPointF(-4.0, 10.0));
            painter.drawLine(QPointF(13.0, -12.0), QPointF(8.0, 10.0));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(123, 192, 122, 72));
            painter.drawEllipse(QRectF(-24.0, -3.0, 13.0, 6.0));
            painter.drawEllipse(QRectF(10.0, 11.0, 16.0, 7.0));
            painter.setBrush(QColor(155, 48, 203));
            painter.drawEllipse(QPointF(-9.0, -13.0), 4.0, 3.2);
            painter.drawEllipse(QPointF(9.0, -13.0), 4.0, 3.2);
            painter.setPen(QPen(QColor(186, 145, 97), 2.0));
            painter.drawEllipse(QRectF(-4.0, 16.0, 10.0, 8.0));
        } else {
            // Iron hood, turning gears and a long executioner's blade.
            painter.setPen(QPen(QColor(34, 31, 29), 4.0));
            painter.setBrush(QColor(62, 57, 51));
            painter.drawRoundedRect(QRectF(-18.0, -47.0, 36.0, 37.0), 7.0, 7.0);
            painter.setPen(QPen(QColor(141, 94, 54), 2.0));
            painter.drawArc(QRectF(-20.0, -51.0, 40.0, 40.0), 15 * 16, 150 * 16);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0, 120, 132));
            painter.drawEllipse(QPointF(-7.0, -28.0), 3.0, 2.0);
            painter.drawEllipse(QPointF(7.0, -28.0), 3.0, 2.0);
            painter.setPen(QPen(QColor(201, 141, 69), 2.0));
            painter.setBrush(QColor(33, 29, 25));
            painter.drawEllipse(QPointF(-15.0, 5.0), 8.0, 8.0);
            painter.drawEllipse(QPointF(15.0, 5.0), 8.0, 8.0);
            painter.setPen(QPen(QColor(217, 171, 102), 4.0, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(QPointF(24.0, -3.0), QPointF(47.0, 43.0));
            painter.setPen(QPen(QColor(139, 111, 77), 2.0));
            painter.drawLine(QPointF(36.0, 22.0), QPointF(56.0, 12.0));
            painter.setPen(QPen(QColor(255, 169, 69, 210), 3.0));
            painter.drawLine(QPointF(-5.0, -1.0), QPointF(5.0, -1.0));
        }

        // The active Solid/Echo phase shines from the mask and reflects on the armor.
        painter.setPen(Qt::NoPen);
        painter.setBrush(phaseLight);
        painter.drawEllipse(QPointF(0.0, -19.0), 2.5, 2.5);
        painter.setPen(QPen(QColor(203, 164, 107, 148), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(0.0, 0.0), 49.0, 49.0);

        const uint32_t landed = 6U - state_.boss_hp;
        painter.setPen(QPen(QColor(119, 91, 65), 1.0));
        for (uint32_t seal = 0U; seal < 6U; ++seal) {
            const qreal x = -30.0 + static_cast<qreal>(seal) * 12.0;
            painter.setBrush(seal < landed ? QColor(255, 184, 68) : QColor(46, 38, 31));
            painter.drawEllipse(QPointF(x, -66.0), 3.6, 3.6);
        }
        painter.setPen(QColor(225, 208, 180));
        painter.setFont(QFont(QStringLiteral("Georgia"), 8, QFont::Bold));
        painter.drawText(QRectF(-75.0, 55.0, 150.0, 14.0), Qt::AlignCenter, formName);
        painter.restore();
    }

    void drawMeters(QPainter &painter, const QRectF &area) const
    {
        const bool rift = GameKind == DAK_FUSION_RIFT_WARDEN;
        const QRectF meter(area.left() + 20.0, area.bottom() - 48.0, 200.0, 10.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(rift ? QColor(47, 37, 33) : QColor(32, 49, 69));
        painter.drawRoundedRect(meter, 5.0, 5.0);
        painter.setBrush(rift ? QColor(176, 48, 37) : QColor(255, 144, 125));
        painter.drawRoundedRect(QRectF(meter.left(), meter.top(),
            meter.width() * static_cast<double>(state_.heat) / 1000.0, meter.height()),
            5.0, 5.0);

        const QRectF charge(meter.left() + 220.0, meter.top(), meter.width(), meter.height());
        painter.setBrush(rift ? QColor(47, 37, 33) : QColor(32, 49, 69));
        painter.drawRoundedRect(charge, 5.0, 5.0);
        painter.setBrush(rift ? QColor(255, 179, 61) : QColor(92, 224, 209));
        painter.drawRoundedRect(QRectF(charge.left(), charge.top(),
            charge.width() * static_cast<double>(state_.charge) / 1000.0, charge.height()),
            5.0, 5.0);

        painter.setPen(rift ? QColor(206, 177, 144) : QColor(157, 179, 204));
        painter.setFont(QFont(rift ? QStringLiteral("Georgia") : QStringLiteral("Segoe UI"), 8));
        painter.drawText(QRectF(meter.left(), meter.top() - 18.0, 90.0, 15.0),
                         Qt::AlignLeft, rift ? QStringLiteral("OVERHEAT") : QStringLiteral("HEAT"));
        painter.drawText(QRectF(charge.left(), charge.top() - 18.0, 90.0, 15.0),
                         Qt::AlignLeft, QStringLiteral("TETHER"));
    }

    void drawFooter(QPainter &painter, const QRectF &area) const
    {
        painter.save();
        const bool rift = GameKind == DAK_FUSION_RIFT_WARDEN;
        painter.setPen(rift ? QColor(235, 213, 178) : QColor(210, 224, 240));
        painter.setFont(QFont(rift ? QStringLiteral("Georgia") : QStringLiteral("Segoe UI"),
                              10, QFont::DemiBold));
        const QString instruction = !rift
            ? QStringLiteral("HOLD  build tether torque  ·  RELEASE  sling across the orbit  ·  TAP ON BEAT  shift phase + pulse")
            : QStringLiteral("HOLD  wind the chain  ·  RELEASE  bend the orbit  ·  STRIKE ON BEAT  break the Warden's seal");
        painter.drawText(QRectF(area.left() + 22.0, area.top() + 8.0,
                                area.width() - 44.0, 23.0),
                         Qt::AlignCenter, instruction);
        painter.setPen(rift ? QColor(177, 147, 111) : QColor(122, 148, 177));
        painter.setFont(QFont(rift ? QStringLiteral("Courier New") : QStringLiteral("Segoe UI"), 8));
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
