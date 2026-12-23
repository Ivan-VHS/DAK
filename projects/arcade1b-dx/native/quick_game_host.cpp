#include <dak/arcade1b/arcade1b.h>

#include <QApplication>
#include <QElapsedTimer>
#include <QFocusEvent>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QRandomGenerator>
#include <QVariant>
#include <QSettings>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

#ifndef DAK_ARCADE1B_GAME_KIND
#error "DAK_ARCADE1B_GAME_KIND must select a standalone game mode."
#endif

#ifndef DAK_ARCADE1B_GAME_NAME
#define DAK_ARCADE1B_GAME_NAME "ARCADE1B-DX"
#endif

namespace {

constexpr double Pi = 3.14159265358979323846;
constexpr double Tau = Pi * 2.0;
constexpr uint64_t TickNanoseconds = UINT64_C(1000000000) / DAK_ARCADE1B_TICK_HZ;
constexpr uint32_t PendulumTargetCount = 12U;
constexpr uint32_t PhaseTargetCount = 12U;
constexpr uint32_t PulseTargetCount = 12U;
constexpr uint32_t PhaseObstaclePeriod = 90U;
constexpr uint32_t PulseBeatPeriod = 48U;
constexpr uint32_t PulseBeatWindow = 4U;

constexpr DakArcade1BGameKind GameKind =
    static_cast<DakArcade1BGameKind>(DAK_ARCADE1B_GAME_KIND);

enum class RunState : uint8_t {
    Ready,
    Playing,
    Paused,
    Won,
    Lost
};

double wrapped_distance(double angle)
{
    return std::abs(std::remainder(angle, Tau));
}

QColor accent_color()
{
    if constexpr (GameKind == DAK_ARCADE1B_PENDULUM_LATCH)
        return QColor(248, 194, 73);
    if constexpr (GameKind == DAK_ARCADE1B_PHASE_SHIFT)
        return QColor(90, 220, 255);
    return QColor(191, 143, 255);
}

QString title_text()
{
    return QString::fromLatin1(DAK_ARCADE1B_GAME_NAME);
}

QString settings_key()
{
    return QStringLiteral("bestScore");
}

class QuickArcade final : public QWidget {
public:
    QuickArcade()
        : settings_(QStringLiteral("Ivan-VHS"),
                    QString::fromLatin1(DAK_ARCADE1B_GAME_NAME))
    {
        setWindowTitle(title_text() + QStringLiteral(" · ARCADE1B-DX"));
        setMinimumSize(760, 540);
        resize(960, 640);
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);

        best_score_ = settings_.value(settings_key(), QVariant::fromValue<qulonglong>(0)).toULongLong();
        clock_.start();
        last_ns_ = clock_.nsecsElapsed();

        reset_run();
        connect(&timer_, &QTimer::timeout, this, [this]() { on_timer(); });
        timer_.start(8);
    }

    int run_self_test()
    {
        DakArcade1BProfile profile{};
        dak_arcade1b_legacy_profile(&profile);
        profile.regen_per_loop = 1U;
        profile.fuel_refill_units = 1U;
        profile.ghost_burnout_ticks = 100U;
        profile.pulse_anti_spam_ticks = 20U;
        profile.pulse_lockout_ticks = 30U;

        DakArcade1BState test_state{};
        if (dak_arcade1b_state_init(
                &test_state, GameKind, UINT64_C(0x4152434144453142), &profile) != DAK_ARCADE1B_OK) {
            return 10;
        }

        DakArcade1BLoopModifiers modifiers{
            DAK_ARCADE1B_Q16_ONE, DAK_ARCADE1B_Q16_ONE, 0U, 0U
        };
        for (uint32_t tick = 0U; tick < 240U; ++tick) {
            DakArcade1BFrameInput input{};
            input.dt_ticks = 1U;
            if (tick == 24U || tick == 72U || tick == 120U || tick == 168U) {
                input.pressed_this_frame = DAK_ARCADE1B_PRESS_ACTION;
                if constexpr (GameKind == DAK_ARCADE1B_PULSE_VAULT) {
                    input.pressed_this_frame |= DAK_ARCADE1B_ON_BEAT;
                }
            }
            if constexpr (GameKind == DAK_ARCADE1B_PENDULUM_LATCH) {
                if (tick >= 30U && tick < 42U) {
                    input.held = DAK_ARCADE1B_HELD_ACTION;
                    input.hold_duration_ticks = tick - 29U;
                }
            } else if constexpr (GameKind == DAK_ARCADE1B_PHASE_SHIFT) {
                if (tick >= 30U && tick < 36U) {
                    input.held = DAK_ARCADE1B_HELD_GHOST;
                    input.hold_duration_ticks = tick - 29U;
                }
            }

            const DakArcade1BResult result =
                dak_arcade1b_step(&test_state, &input, &modifiers);
            if (result != DAK_ARCADE1B_OK && result != DAK_ARCADE1B_GAME_OVER) return 11;
        }

        uint64_t digest = 0U;
        DakArcade1BSnapshot snapshot{};
        if (dak_arcade1b_state_digest64(&test_state, &digest) != DAK_ARCADE1B_OK ||
            dak_arcade1b_snapshot_capture(&test_state, &snapshot) != DAK_ARCADE1B_OK ||
            digest == 0U) {
            return 12;
        }

        DakArcade1BState restored{};
        if (dak_arcade1b_snapshot_restore(&restored, &snapshot) != DAK_ARCADE1B_OK)
            return 13;

        uint64_t restored_digest = 0U;
        if (dak_arcade1b_state_digest64(&restored, &restored_digest) != DAK_ARCADE1B_OK ||
            restored_digest != digest) {
            return 14;
        }

        resize(960, 640);
        QImage frame(size(), QImage::Format_ARGB32);
        if (frame.isNull()) return 15;
        frame.fill(QColor(8, 12, 22));
        render(&frame);
        return frame.isNull() ? 16 : 0;
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor(8, 12, 22));
        draw_background(painter);

        const int width = this->width();
        const int height = this->height();
        const QColor accent = accent_color();

        painter.setPen(QColor(225, 233, 246));
        QFont title_font(QStringLiteral("Segoe UI"), 22, QFont::Bold);
        painter.setFont(title_font);
        painter.drawText(QRectF(30.0, 22.0, width - 60.0, 34.0),
                         Qt::AlignLeft | Qt::AlignVCenter, title_text());

        QFont hud_font(QStringLiteral("Segoe UI"), 10, QFont::DemiBold);
        painter.setFont(hud_font);
        painter.setPen(QColor(147, 164, 187));
        painter.drawText(QRectF(30.0, 60.0, width - 60.0, 22.0),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("SCORE  %1     BEST  %2     LOOP  %3     TICK  %4")
                .arg(static_cast<qulonglong>(state_.status.score))
                .arg(static_cast<qulonglong>(best_score_))
                .arg(state_.status.loop_index + 1U)
                .arg(static_cast<qulonglong>(state_.tick_index)));

        const QRectF play_area(30.0, 100.0, width - 60.0, height - 190.0);
        painter.setPen(QPen(QColor(34, 48, 70), 1.0));
        painter.setBrush(QColor(12, 19, 33));
        painter.drawRoundedRect(play_area, 18.0, 18.0);

        if constexpr (GameKind == DAK_ARCADE1B_PENDULUM_LATCH) {
            draw_pendulum(painter, play_area, accent);
        } else if constexpr (GameKind == DAK_ARCADE1B_PHASE_SHIFT) {
            draw_phase_shift(painter, play_area, accent);
        } else {
            draw_pulse_vault(painter, play_area, accent);
        }

        draw_footer(painter, width, height, accent);

        if (run_state_ == RunState::Ready) {
            draw_overlay(painter, play_area, QStringLiteral("PRESS SPACE"),
                         QStringLiteral("One button. One timing window. Start when ready."),
                         accent);
        } else if (run_state_ == RunState::Paused) {
            draw_overlay(painter, play_area, QStringLiteral("PAUSED"),
                         QStringLiteral("Press P to continue · R to restart"), accent);
        } else if (run_state_ == RunState::Won) {
            draw_overlay(painter, play_area, QStringLiteral("PERFECT RUN"),
                         QStringLiteral("You cleared the pattern. Press SPACE to play again."),
                         QColor(125, 238, 170));
        } else if (run_state_ == RunState::Lost) {
            draw_overlay(painter, play_area, QStringLiteral("RUN OVER"),
                         QStringLiteral("Press SPACE or R to try again."),
                         QColor(255, 111, 132));
        }
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->isAutoRepeat()) {
            event->accept();
            return;
        }

        if (event->key() == Qt::Key_P) {
            if (run_state_ == RunState::Playing) run_state_ = RunState::Paused;
            else if (run_state_ == RunState::Paused) run_state_ = RunState::Playing;
            update();
            event->accept();
            return;
        }

        if (event->key() == Qt::Key_R) {
            reset_run();
            update();
            event->accept();
            return;
        }

        if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return ||
            event->key() == Qt::Key_Enter) {
            if (run_state_ == RunState::Won || run_state_ == RunState::Lost) {
                reset_run();
            }
            if (run_state_ == RunState::Ready) {
                run_state_ = RunState::Playing;
                space_down_ = false;
                pending_press_ = false;
                hold_ticks_ = 0U;
            } else if (run_state_ == RunState::Playing && !space_down_) {
                space_down_ = true;
                if constexpr (GameKind != DAK_ARCADE1B_PENDULUM_LATCH)
                    pending_press_ = true;
                hold_ticks_ = 0U;
            }
            update();
            event->accept();
            return;
        }

        QWidget::keyPressEvent(event);
    }

    void keyReleaseEvent(QKeyEvent *event) override
    {
        if (event->isAutoRepeat()) {
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return ||
            event->key() == Qt::Key_Enter) {
            if (space_down_ && GameKind == DAK_ARCADE1B_PENDULUM_LATCH) {
                released_hold_ticks_ = hold_ticks_;
                if (hold_ticks_ <= 3U) pending_press_ = true;
            }
            space_down_ = false;
            hold_ticks_ = 0U;
            event->accept();
            return;
        }
        QWidget::keyReleaseEvent(event);
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        space_down_ = false;
        hold_ticks_ = 0U;
        QWidget::focusOutEvent(event);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            if (run_state_ == RunState::Won || run_state_ == RunState::Lost) reset_run();
            if (run_state_ == RunState::Ready) {
                run_state_ = RunState::Playing;
                space_down_ = false;
                pending_press_ = false;
                hold_ticks_ = 0U;
            } else if (run_state_ == RunState::Playing && !space_down_) {
                space_down_ = true;
                if constexpr (GameKind != DAK_ARCADE1B_PENDULUM_LATCH)
                    pending_press_ = true;
                hold_ticks_ = 0U;
            }
            update();
            event->accept();
            return;
        }
        QWidget::mousePressEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            if (space_down_ && GameKind == DAK_ARCADE1B_PENDULUM_LATCH) {
                released_hold_ticks_ = hold_ticks_;
                if (hold_ticks_ <= 3U) pending_press_ = true;
            }
            space_down_ = false;
            hold_ticks_ = 0U;
            event->accept();
            return;
        }
        QWidget::mouseReleaseEvent(event);
    }

private:
    void reset_run()
    {
        DakArcade1BProfile profile{};
        dak_arcade1b_legacy_profile(&profile);
        profile.regen_per_loop = 1U;
        profile.fuel_refill_units = 1U;
        profile.ghost_burnout_ticks = 100U;
        profile.pulse_anti_spam_ticks = 20U;
        profile.pulse_lockout_ticks = 30U;

        uint64_t seed = QRandomGenerator::global()->generate64();
        if (seed == 0U) seed = UINT64_C(0x4152434144453142);

        const DakArcade1BResult result =
            dak_arcade1b_state_init(&state_, GameKind, seed, &profile);
        if (result != DAK_ARCADE1B_OK) {
            run_state_ = RunState::Lost;
            return;
        }

        run_state_ = RunState::Ready;
        won_ = false;
        space_down_ = false;
        pending_press_ = false;
        hold_ticks_ = 0U;
        released_hold_ticks_ = 0U;
        accumulator_ns_ = 0U;
        pendulum_angle_ = -0.85;
        pendulum_successes_ = 0U;
        hazard_tick_ = 0U;
        hazard_serial_ = 0U;
        phase_survived_ = 0U;
        pulse_tick_ = 0U;
        missed_beats_ = 0U;
        last_score_ = 0U;
        last_ns_ = clock_.isValid() ? clock_.nsecsElapsed() : 0;
    }

    void on_timer()
    {
        const qint64 now = clock_.nsecsElapsed();
        qint64 elapsed = now - last_ns_;
        last_ns_ = now;
        if (elapsed < 0) elapsed = 0;
        if (elapsed > INT64_C(250000000)) elapsed = INT64_C(250000000);

        if (run_state_ == RunState::Playing) {
            accumulator_ns_ += static_cast<uint64_t>(elapsed);
            uint32_t steps = 0U;
            while (accumulator_ns_ >= TickNanoseconds && steps < 8U &&
                   run_state_ == RunState::Playing) {
                accumulator_ns_ -= TickNanoseconds;
                step_game();
                ++steps;
            }
        }
        update();
    }

    void step_game()
    {
        DakArcade1BFrameInput input{};
        input.dt_ticks = 1U;

        if (pending_press_) input.pressed_this_frame |= DAK_ARCADE1B_PRESS_ACTION;
        pending_press_ = false;

        if (space_down_) {
            if (hold_ticks_ < UINT32_MAX) ++hold_ticks_;
            input.hold_duration_ticks = hold_ticks_;
            if constexpr (GameKind == DAK_ARCADE1B_PENDULUM_LATCH)
                input.held |= DAK_ARCADE1B_HELD_ACTION;
            if constexpr (GameKind == DAK_ARCADE1B_PHASE_SHIFT)
                input.held |= DAK_ARCADE1B_HELD_GHOST;
        } else {
            input.hold_duration_ticks = released_hold_ticks_;
            released_hold_ticks_ = 0U;
            hold_ticks_ = 0U;
        }

        if constexpr (GameKind == DAK_ARCADE1B_PENDULUM_LATCH) {
            step_pendulum(input);
        } else if constexpr (GameKind == DAK_ARCADE1B_PHASE_SHIFT) {
            step_phase_shift(input);
        } else {
            step_pulse_vault(input);
        }

        const DakArcade1BLoopModifiers modifiers{
            DAK_ARCADE1B_Q16_ONE, DAK_ARCADE1B_Q16_ONE, 0U, 0U
        };
        const DakArcade1BResult result = dak_arcade1b_step(&state_, &input, &modifiers);
        if (result != DAK_ARCADE1B_OK && result != DAK_ARCADE1B_GAME_OVER) {
            finish(false);
            return;
        }

        if (state_.status.score > best_score_ && state_.status.score > last_score_) {
            last_score_ = state_.status.score;
        }
        if (state_.status.game_over != 0U && run_state_ == RunState::Playing) {
            finish(won_);
            return;
        }
        if constexpr (GameKind == DAK_ARCADE1B_PENDULUM_LATCH) {
            if (won_) {
                finish(true);
                return;
            }
        }

        if constexpr (GameKind == DAK_ARCADE1B_PHASE_SHIFT) {
            advance_phase_hazard();
        } else if constexpr (GameKind == DAK_ARCADE1B_PULSE_VAULT) {
            ++pulse_tick_;
            if (state_.pulse_master_lock != 0U) {
                won_ = true;
                finish(true);
            }
        }

        update();
    }

    void step_pendulum(DakArcade1BFrameInput &input)
    {
        if ((input.pressed_this_frame & DAK_ARCADE1B_PRESS_ACTION) == 0U) {
            const double speed = static_cast<double>(state_.pendulum_speed_q16) / 65536.0;
            if (speed > 0.0) {
                pendulum_angle_ += speed * static_cast<double>(state_.pendulum_direction);
                if (pendulum_angle_ > 1.15) {
                    pendulum_angle_ = 1.15;
                    state_.pendulum_direction = -1;
                } else if (pendulum_angle_ < -1.15) {
                    pendulum_angle_ = -1.15;
                    state_.pendulum_direction = 1;
                }
            }
            return;
        }

        const bool perfect = wrapped_distance(pendulum_angle_) < 0.15;
        if (perfect) {
            input.pressed_this_frame |= DAK_ARCADE1B_ON_BEAT;
            ++pendulum_successes_;
            if ((pendulum_successes_ % 4U) == 0U)
                input.pressed_this_frame |= DAK_ARCADE1B_COMPLETE_LOOP;
            if (pendulum_successes_ >= PendulumTargetCount) {
                won_ = true;
            }
        } else {
            if (state_.status.player_hp > 0) --state_.status.player_hp;
            state_.status.combo = 0U;
            if (state_.status.player_hp <= 0) state_.status.game_over = 1U;
        }
    }

    void step_phase_shift(DakArcade1BFrameInput &input)
    {
        const uint32_t phase_tick = hazard_tick_ % PhaseObstaclePeriod;
        const double progress = static_cast<double>(phase_tick) /
                                static_cast<double>(PhaseObstaclePeriod - 1U);
        const uint32_t safe_layer = (hazard_serial_ % 2U) == 0U ? 1U : 0U;
        const uint32_t next_layer = state_.phase_layer ^ 1U;
        const bool near_window = progress >= 0.82 && progress <= 0.97;

        if ((input.pressed_this_frame & DAK_ARCADE1B_PRESS_ACTION) != 0U &&
            near_window && next_layer == safe_layer) {
            input.pressed_this_frame |= DAK_ARCADE1B_NEAR_OBSTACLE;
        }
    }

    void advance_phase_hazard()
    {
        ++hazard_tick_;
        if ((hazard_tick_ % PhaseObstaclePeriod) != 0U) return;

        const uint32_t safe_layer = (hazard_serial_ % 2U) == 0U ? 1U : 0U;
        const bool ghosted = state_.ghost_active != 0U;
        if (state_.phase_layer == safe_layer || ghosted) {
            ++phase_survived_;
            if (phase_survived_ >= PhaseTargetCount) {
                won_ = true;
                state_.status.game_over = 1U;
                finish(true);
            }
        } else {
            if (state_.status.player_hp > 0) --state_.status.player_hp;
            state_.status.combo = 0U;
            if (state_.status.player_hp <= 0) {
                state_.status.game_over = 1U;
                finish(false);
            }
        }
        ++hazard_serial_;
    }

    void step_pulse_vault(DakArcade1BFrameInput &input)
    {
        const uint32_t phase_tick = pulse_tick_ % PulseBeatPeriod;
        const uint32_t distance_to_beat =
            std::min(phase_tick, PulseBeatPeriod - phase_tick);
        const bool on_beat = distance_to_beat <= PulseBeatWindow;

        if ((input.pressed_this_frame & DAK_ARCADE1B_PRESS_ACTION) != 0U) {
            if (on_beat) {
                input.pressed_this_frame |= DAK_ARCADE1B_ON_BEAT;
            } else {
                ++missed_beats_;
            }
        }
    }

    void finish(bool won)
    {
        run_state_ = won ? RunState::Won : RunState::Lost;
        space_down_ = false;
        pending_press_ = false;
        hold_ticks_ = 0U;

        if (won && state_.status.score > best_score_) {
            best_score_ = state_.status.score;
            settings_.setValue(settings_key(),
                               QVariant::fromValue<qulonglong>(best_score_));
            settings_.sync();
        } else if (state_.status.score > best_score_) {
            best_score_ = state_.status.score;
            settings_.setValue(settings_key(),
                               QVariant::fromValue<qulonglong>(best_score_));
            settings_.sync();
        }
        update();
    }

    void draw_background(QPainter &painter)
    {
        const QColor accent = accent_color();
        painter.setPen(QPen(QColor(23, 36, 57), 1.0));
        const int width = this->width();
        const int height = this->height();
        for (int x = 0; x < width; x += 32)
            painter.drawLine(x, 0, x, height);
        for (int y = 0; y < height; y += 32)
            painter.drawLine(0, y, width, y);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 12));
        painter.drawEllipse(QPointF(width * 0.5, height * 0.52), 290.0, 245.0);
    }

    void draw_pendulum(QPainter &painter, const QRectF &area, const QColor &accent)
    {
        const QPointF pivot(area.center().x(), area.top() + 92.0);
        const double length = std::min(area.height() * 0.58, area.width() * 0.32);
        const double angle = pendulum_angle_;
        const QPointF bob(pivot.x() + std::sin(angle) * length,
                          pivot.y() + std::cos(angle) * length);

        painter.setPen(QPen(QColor(64, 84, 112), 2.0));
        painter.drawArc(QRectF(pivot.x() - length, pivot.y() - length,
                               length * 2.0, length * 2.0), 20 * 16, 140 * 16);
        painter.setPen(QPen(QColor(121, 143, 174), 4.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(pivot, bob);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(184, 199, 220));
        painter.drawEllipse(pivot, 7.0, 7.0);
        painter.setBrush(accent);
        painter.drawEllipse(bob, 24.0, 24.0);
        painter.setPen(QPen(QColor(255, 255, 255, 170), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(bob, 15.0, 15.0);

        const QPointF target(pivot.x(), pivot.y() + length);
        painter.setPen(QPen(QColor(124, 242, 174), 3.0, Qt::DashLine));
        painter.drawEllipse(target, 34.0, 34.0);
        painter.setPen(QColor(184, 199, 220));
        painter.drawText(QRectF(area.left() + 24.0, area.bottom() - 92.0,
                                area.width() - 48.0, 24.0),
            Qt::AlignCenter,
            QStringLiteral("BUILD MOMENTUM  ·  TAP + RELEASE WHEN THE WEIGHT CROSSES THE GOLDEN GATE"));

        draw_meter(painter, QRectF(area.left() + 80.0, area.bottom() - 52.0,
                                   area.width() - 160.0, 12.0),
                   std::min(1.0, static_cast<double>(state_.pendulum_speed_q16) /
                                  static_cast<double>(65536 * 4)), accent);
        painter.setPen(accent);
        painter.drawText(QRectF(area.left() + 18.0, area.top() + 20.0,
                                area.width() - 36.0, 26.0),
            Qt::AlignCenter,
            QStringLiteral("LATCHES  %1 / %2   ·   INTEGRITY  %3")
                .arg(pendulum_successes_).arg(PendulumTargetCount)
                .arg(state_.status.player_hp));
    }

    void draw_phase_shift(QPainter &painter, const QRectF &area, const QColor &accent)
    {
        const double progress = static_cast<double>(hazard_tick_ % PhaseObstaclePeriod) /
                                static_cast<double>(PhaseObstaclePeriod);
        const double obstacle_x = area.right() - 60.0 - progress * (area.width() - 180.0);
        const double lane_top = area.center().y() - 72.0;
        const double lane_bottom = area.center().y() + 72.0;
        const double player_x = area.left() + 105.0;
        const bool ghosted = state_.ghost_active != 0U;
        const uint32_t safe_layer = (hazard_serial_ % 2U) == 0U ? 1U : 0U;

        painter.setPen(QPen(QColor(57, 77, 107), 2.0, Qt::DashLine));
        painter.drawLine(QPointF(area.left() + 30.0, lane_top),
                         QPointF(area.right() - 30.0, lane_top));
        painter.drawLine(QPointF(area.left() + 30.0, lane_bottom),
                         QPointF(area.right() - 30.0, lane_bottom));

        const QPointF player(player_x,
            state_.phase_layer == 0U ? lane_bottom : lane_top);
        painter.setPen(Qt::NoPen);
        painter.setBrush(state_.phase_layer == 0U ? QColor(70, 154, 255) : accent);
        painter.drawEllipse(player, 18.0, 18.0);
        if (ghosted) {
            painter.setPen(QPen(QColor(180, 245, 255, 160), 3.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(player, 32.0, 32.0);
        }

        const QColor hazard(255, 109, 120);
        const QRectF top_lane(area.left() + 30.0, lane_top - 32.0,
                              area.width() - 60.0, 64.0);
        const QRectF bottom_lane(area.left() + 30.0, lane_bottom - 32.0,
                                 area.width() - 60.0, 64.0);
        const QRectF safe_lane = safe_layer == 1U ? top_lane : bottom_lane;
        painter.setPen(QPen(QColor(accent.red(), accent.green(), accent.blue(), 130), 2.0));
        painter.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 24));
        painter.drawRoundedRect(safe_lane, 12.0, 12.0);

        painter.setPen(QPen(hazard, 3.0));
        painter.setBrush(QColor(hazard.red(), hazard.green(), hazard.blue(), 65));
        const double blocked_y = safe_layer == 1U ? lane_bottom : lane_top;
        painter.drawRoundedRect(QRectF(obstacle_x - 14.0, blocked_y - 24.0,
                                       28.0, 48.0), 8.0, 8.0);

        painter.setPen(QColor(185, 201, 224));
        painter.drawText(QRectF(area.left() + 28.0, area.top() + 22.0,
                                area.width() - 56.0, 25.0),
            Qt::AlignCenter,
            QStringLiteral("TAP TO SWITCH LANES  ·  HOLD TO PHASE THROUGH"));

        painter.setPen(accent);
        painter.drawText(QRectF(area.left() + 24.0, area.bottom() - 62.0,
                                area.width() - 48.0, 28.0),
            Qt::AlignCenter,
            QStringLiteral("GATES CLEARED  %1 / %2   ·   INTEGRITY  %3")
                .arg(phase_survived_).arg(PhaseTargetCount)
                .arg(state_.status.player_hp));
        draw_meter(painter, QRectF(area.left() + 80.0, area.bottom() - 28.0,
                                   area.width() - 160.0, 9.0), progress, accent);
    }

    void draw_pulse_vault(QPainter &painter, const QRectF &area, const QColor &accent)
    {
        const double beat_phase = static_cast<double>(pulse_tick_ % PulseBeatPeriod) /
                                  static_cast<double>(PulseBeatPeriod);
        const double pulse_radius = 40.0 + (1.0 - beat_phase) * 110.0;
        const QPointF center(area.center().x(), area.center().y() - 18.0);

        painter.setPen(QPen(QColor(accent.red(), accent.green(), accent.blue(), 130), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, pulse_radius, pulse_radius);
        painter.setPen(QPen(QColor(accent.red(), accent.green(), accent.blue(), 65), 2.0));
        painter.drawEllipse(center, pulse_radius + 26.0, pulse_radius + 26.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(accent);
        painter.drawEllipse(center, 13.0, 13.0);

        const int phase_latches = static_cast<int>(state_.pulse_latches);
        const double spacing = 54.0;
        const double row_width = spacing * 3.0;
        const double first_x = center.x() - row_width / 2.0;
        const double marker_y = area.bottom() - 104.0;
        for (int i = 0; i < 4; ++i) {
            const QPointF marker(first_x + static_cast<double>(i) * spacing, marker_y);
            painter.setPen(QPen(i < phase_latches ? accent : QColor(59, 74, 98), 3.0));
            painter.setBrush(i < phase_latches ? accent : QColor(15, 24, 40));
            painter.drawEllipse(marker, 14.0, 14.0);
        }

        painter.setPen(QColor(187, 204, 228));
        painter.drawText(QRectF(area.left() + 20.0, area.top() + 24.0,
                                area.width() - 40.0, 24.0),
            Qt::AlignCenter,
            QStringLiteral("TAP SPACE ON THE BEAT  ·  FOUR CLEAN HITS OPEN THE NEXT SEAL"));

        const uint32_t beat_distance = std::min(
            pulse_tick_ % PulseBeatPeriod, PulseBeatPeriod - (pulse_tick_ % PulseBeatPeriod));
        painter.setPen(accent);
        painter.drawText(QRectF(area.left() + 22.0, marker_y + 30.0,
                                area.width() - 44.0, 24.0),
            Qt::AlignCenter,
            state_.status.lockout_remaining > 0U
                ? QStringLiteral("LOCKOUT  %1").arg(state_.status.lockout_remaining)
                : QStringLiteral("BEAT WINDOW  %1 TICKS").arg(beat_distance));

        painter.setPen(QColor(150, 168, 195));
        painter.drawText(QRectF(area.left() + 20.0, area.bottom() - 42.0,
                                area.width() - 40.0, 20.0),
            Qt::AlignCenter,
            QStringLiteral("SEALS  %1 / 12   ·   PHASE %2 / 3   ·   MISSED TAPS %3")
                .arg(state_.status.score / 10U)
                .arg(state_.phase + 1U)
                .arg(missed_beats_));
    }

    void draw_footer(QPainter &painter, int width, int height, const QColor &accent)
    {
        painter.setPen(QColor(157, 174, 199));
        QFont font(QStringLiteral("Segoe UI"), 10);
        painter.setFont(font);
        painter.drawText(QRectF(28.0, height - 66.0, width - 56.0, 22.0),
            Qt::AlignCenter,
            QStringLiteral("SPACE / CLICK  PLAY     ·     P  PAUSE     ·     R  RESTART"));
        painter.setPen(accent);
        painter.drawText(QRectF(28.0, height - 40.0, width - 56.0, 22.0),
            Qt::AlignCenter,
            QStringLiteral("ARCADE1B-DX  ·  60 HZ DETERMINISTIC CORE  ·  LOCAL BEST SAVED"));
    }

    void draw_overlay(QPainter &painter, const QRectF &area,
                      const QString &heading, const QString &subheading,
                      const QColor &accent)
    {
        painter.fillRect(area, QColor(5, 9, 17, 210));
        QFont heading_font(QStringLiteral("Segoe UI"), 30, QFont::Bold);
        painter.setFont(heading_font);
        painter.setPen(accent);
        painter.drawText(QRectF(area.left() + 20.0, area.center().y() - 48.0,
                                area.width() - 40.0, 44.0),
                         Qt::AlignCenter, heading);

        QFont sub_font(QStringLiteral("Segoe UI"), 11);
        painter.setFont(sub_font);
        painter.setPen(QColor(193, 207, 228));
        painter.drawText(QRectF(area.left() + 26.0, area.center().y() + 8.0,
                                area.width() - 52.0, 42.0),
                         Qt::AlignCenter, subheading);
    }

    static void draw_meter(QPainter &painter, const QRectF &area,
                           double value, const QColor &accent)
    {
        const double normalized = std::clamp(value, 0.0, 1.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(31, 45, 65));
        painter.drawRoundedRect(area, area.height() / 2.0, area.height() / 2.0);
        QRectF fill = area;
        fill.setWidth(area.width() * normalized);
        painter.setBrush(accent);
        painter.drawRoundedRect(fill, area.height() / 2.0, area.height() / 2.0);
    }

    QSettings settings_;
    DakArcade1BState state_{};
    QTimer timer_;
    QElapsedTimer clock_;
    qint64 last_ns_ = 0;
    uint64_t accumulator_ns_ = 0U;
    uint64_t best_score_ = 0U;
    uint64_t last_score_ = 0U;
    RunState run_state_ = RunState::Ready;
    bool space_down_ = false;
    bool pending_press_ = false;
    bool won_ = false;
    uint32_t hold_ticks_ = 0U;
    uint32_t released_hold_ticks_ = 0U;
    uint32_t pendulum_successes_ = 0U;
    uint32_t hazard_tick_ = 0U;
    uint32_t hazard_serial_ = 0U;
    uint32_t phase_survived_ = 0U;
    uint32_t pulse_tick_ = 0U;
    uint32_t missed_beats_ = 0U;
    double pendulum_angle_ = -0.85;
};

} // namespace

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    application.setApplicationName(QString::fromLatin1(DAK_ARCADE1B_GAME_NAME));

    QuickArcade game;
    if (application.arguments().contains(QStringLiteral("--self-test")))
        return game.run_self_test();

    game.show();
    game.setFocus();
    return application.exec();
}
