#include "potreby/combat.h"
#include "potreby/hyr_engine.h"
#include "potreby/hyr_ai.h"

#include <QApplication>
#include <QCoreApplication>
#include <QColor>
#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <QUrl>

#ifndef POTREBY_WITH_QT_MULTIMEDIA
#define POTREBY_WITH_QT_MULTIMEDIA 0
#endif
#if POTREBY_WITH_QT_MULTIMEDIA
#include <QAudioOutput>
#include <QMediaPlayer>
#endif
#include <QElapsedTimer>
#include <QFont>
#include <QImage>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <cstddef>
#include <cstdint>

namespace {

constexpr uint32_t stage_width_px = 960U;
constexpr uint32_t stage_height_px = 540U;
constexpr int32_t floor_y_px = 385;
constexpr uint64_t max_frame_delta_ns = UINT64_C(250000000);
constexpr uint32_t max_steps_per_frame = 16U;
constexpr uint64_t world_id_prefix = UINT64_C(0x5054525948595200);

uint16_t button_mask(const QSet<int> &keys, uint8_t player)
{
    uint16_t mask = 0U;
    if (player == 0U) {
        if (keys.contains(Qt::Key_A)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_LEFT);
        if (keys.contains(Qt::Key_D)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_RIGHT);
        if (keys.contains(Qt::Key_F)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_LIGHT);
        if (keys.contains(Qt::Key_G)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_HEAVY);
        if (keys.contains(Qt::Key_H)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_SPECIAL);
        if (keys.contains(Qt::Key_S)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_GUARD);
    } else {
        if (keys.contains(Qt::Key_Left)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_LEFT);
        if (keys.contains(Qt::Key_Right)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_RIGHT);
        if (keys.contains(Qt::Key_J)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_LIGHT);
        if (keys.contains(Qt::Key_K)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_HEAVY);
        if (keys.contains(Qt::Key_L)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_SPECIAL);
        if (keys.contains(Qt::Key_Down)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_GUARD);
    }
    return mask;
}

class PotrebyWidget final : public QWidget {
public:
    explicit PotrebyWidget(bool start_timer, QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setWindowTitle(QStringLiteral("POTREBY: QUICK DUEL · HopeYouRise Engine"));
        setMinimumSize(960, 600);
        setFocusPolicy(Qt::StrongFocus);
        stage_image_ = QImage(
            static_cast<int>(stage_width_px),
            static_cast<int>(stage_height_px),
            QImage::Format_ARGB32);

        const PotrebyStatus match_status = potreby_match_init_seeded(
            &match_, "ivan", "mora", static_cast<uint16_t>(stage_width_px),
            POTREBY_DEFAULT_ROUND_SECONDS, UINT64_C(0x5054524542594859));
        if (match_status != POTREBY_OK) {
            error_ = QString::fromLatin1(potreby_status_name(match_status));
            return;
        }

        const PotrebyHyrEngineStatus engine_status =
            potreby_hyr_engine_init(&hyr_engine_, next_world_id());
        if (engine_status != POTREBY_HYR_ENGINE_OK) {
            error_ = QString::fromLatin1(potreby_hyr_engine_status_name(engine_status));
            return;
        }
        const PotrebyHyrAiStatus cpu_status = potreby_hyr_ai_init(
            &cpu_agent_, 1U, POTREBY_HYR_AI_STYLE_DUELIST);
        if (cpu_status != POTREBY_HYR_AI_OK) {
            error_ = QString::fromLatin1(potreby_hyr_ai_status_name(cpu_status));
            return;
        }
        if (!sync_hyr_world()) return;
        if (start_timer) initialize_music();

        clock_.start();
        last_ns_ = clock_.nsecsElapsed();
        connect(&timer_, &QTimer::timeout, this, [this]() { advance_simulation(); });
        if (start_timer) timer_.start(16);
    }

    bool valid() const noexcept { return error_.isEmpty(); }
    QString error() const { return error_; }
    uint64_t engine_hash() const noexcept { return hyr_report_.world_state_hash; }

    void advance_for_test(uint64_t elapsed_ns)
    {
        advance_elapsed(elapsed_ns);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.fillRect(rect(), QColor(QStringLiteral("#0D0F13")));

        if (!valid()) {
            painter.setPen(Qt::white);
            painter.drawText(rect(), Qt::AlignCenter, error_);
            return;
        }

        if (!render_hyr_surface()) {
            painter.setPen(QColor(QStringLiteral("#FF7777")));
            painter.drawText(rect(), Qt::AlignCenter, error_);
            return;
        }

        const qreal available_width = static_cast<qreal>(width() - 64);
        const qreal available_height = static_cast<qreal>(height() - 170);
        const qreal scale = qMin(
            available_width / static_cast<qreal>(stage_width_px),
            available_height / static_cast<qreal>(stage_height_px));
        const qreal stage_width = static_cast<qreal>(stage_width_px) * scale;
        const qreal stage_height = static_cast<qreal>(stage_height_px) * scale;
        const qreal origin_x = (static_cast<qreal>(width()) - stage_width) / 2.0;
        const qreal origin_y = 108.0 + qMax(0.0, (available_height - stage_height) / 2.0);
        const QRectF stage_rect(origin_x, origin_y, stage_width, stage_height);
        const qreal floor_y = origin_y + static_cast<qreal>(floor_y_px) * scale;

        painter.fillRect(stage_rect, QColor(QStringLiteral("#171B22")));
        painter.drawImage(stage_rect, stage_image_);
        painter.setPen(QPen(QColor(QStringLiteral("#697481")), 2.0));
        painter.drawLine(QPointF(origin_x, floor_y), QPointF(origin_x + stage_width, floor_y));

        draw_health_bar(painter, 32.0, 24.0, 390.0, match_.fighters[0], false);
        draw_health_bar(painter, static_cast<qreal>(width()) - 422.0, 24.0,
                        390.0, match_.fighters[1], true);

        painter.setPen(QColor(QStringLiteral("#D9DEE7")));
        painter.drawText(QRectF(24.0, static_cast<qreal>(height()) - 44.0,
                                static_cast<qreal>(width()) - 48.0, 24.0),
            Qt::AlignCenter,
            cpu_opponent_
                ? QStringLiteral("SPACE TAP  ATTACK   ·   HOLD  GUARD   ·   C  LOCAL 2P   ·   P  PAUSE   ·   F2  MUSIC")
                : QStringLiteral("P1  A / D · F / G / H · S       P2  ← / → · J / K / L · ↓       C  CPU   ·   P  PAUSE   ·   F2  MUSIC"));

        QFont hud = painter.font();
        hud.setPointSize(9);
        painter.setFont(hud);
        painter.setPen(QColor(QStringLiteral("#9AA6B2")));
        painter.drawText(QRectF(24.0, 78.0, static_cast<qreal>(width()) - 48.0, 20.0),
            Qt::AlignCenter,
            QStringLiteral("HYR 60 Hz  ·  tick %1  ·  AABB pairs %2  ·  world %3  ·  music %4")
                .arg(static_cast<qulonglong>(hyr_report_.clock.tick))
                .arg(static_cast<qulonglong>(hyr_report_.collision_pair_count))
                .arg(static_cast<qulonglong>(hyr_report_.world_state_hash), 16, 16, QLatin1Char('0'))
                .arg(music_available_ ? (music_enabled_ ? QStringLiteral("ON") : QStringLiteral("OFF"))
                                      : QStringLiteral("N/A")));

        if (paused_) {
            painter.fillRect(stage_rect, QColor(8, 10, 14, 190));
            QFont pause_font = painter.font();
            pause_font.setPointSize(26);
            pause_font.setBold(true);
            painter.setFont(pause_font);
            painter.setPen(QColor(QStringLiteral("#F2C94C")));
            painter.drawText(stage_rect, Qt::AlignCenter, QStringLiteral("PAUSED  ·  PRESS P"));
        }

        if (match_.state != POTREBY_ROUND_FIGHTING) {
            QFont title = painter.font();
            title.setPointSize(24);
            title.setBold(true);
            painter.setFont(title);
            painter.setPen(QColor(QStringLiteral("#F2C94C")));
            painter.drawText(QRectF(0.0, origin_y + 80.0, static_cast<qreal>(width()), 48.0),
                Qt::AlignCenter,
                match_.state == POTREBY_MATCH_OVER
                    ? QStringLiteral("MATCH OVER")
                    : QStringLiteral("ROUND OVER  ·  PRESS R"));
        }
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_R && !event->isAutoRepeat()) {
            reset_match();
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_C && !event->isAutoRepeat()) {
            toggle_cpu_opponent();
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_F2 && !event->isAutoRepeat()) {
            toggle_music();
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_P && !event->isAutoRepeat()) {
            paused_ = !paused_;
            event->accept();
            update();
            return;
        }
        if (!event->isAutoRepeat()) pressed_keys_.insert(event->key());
        event->accept();
    }

    void keyReleaseEvent(QKeyEvent *event) override
    {
        if (!event->isAutoRepeat()) pressed_keys_.remove(event->key());
        event->accept();
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        pressed_keys_.clear();
        QWidget::focusOutEvent(event);
    }

private:
    QString locate_music_file() const
    {
        const QString relative_path =
            QStringLiteral("assets/music/pixel_showdown_remastered.mp3");
        const QStringList candidates = {
            QDir(QCoreApplication::applicationDirPath()).filePath(relative_path),
            QDir(QCoreApplication::applicationDirPath()).filePath(
                QStringLiteral("../share/potreby/") + relative_path),
            QDir::current().filePath(
                QStringLiteral("projects/potreby/") + relative_path),
            QDir::current().filePath(relative_path)
        };
        for (const QString &candidate : candidates) {
            const QFileInfo file(candidate);
            if (file.isFile() && file.isReadable()) return file.absoluteFilePath();
        }
        return {};
    }

    void initialize_music()
    {
#if POTREBY_WITH_QT_MULTIMEDIA
        const QString path = locate_music_file();
        if (path.isEmpty()) return;

        music_output_ = new QAudioOutput(this);
        music_output_->setVolume(0.32F);
        music_player_ = new QMediaPlayer(this);
        music_player_->setAudioOutput(music_output_);
        music_player_->setLoops(QMediaPlayer::Infinite);
        connect(music_player_, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &) {
                music_enabled_ = false;
                music_available_ = false;
                if (music_player_ != nullptr) music_player_->stop();
            });
        music_player_->setSource(QUrl::fromLocalFile(path));
        music_available_ = true;
#endif
    }

    void toggle_music()
    {
#if POTREBY_WITH_QT_MULTIMEDIA
        if (!music_available_ || music_player_ == nullptr) return;
        music_enabled_ = !music_enabled_;
        if (music_enabled_) {
            music_player_->play();
        } else {
            music_player_->stop();
        }
        update();
#endif
    }

    uint64_t next_world_id() noexcept
    {
        ++world_serial_;
        return world_id_prefix | world_serial_;
    }

    bool sync_hyr_world()
    {
        const PotrebyHyrEngineStatus status =
            potreby_hyr_engine_sync_match(&hyr_engine_, &match_, &hyr_report_);
        if (status != POTREBY_HYR_ENGINE_OK) {
            error_ = QString::fromLatin1(potreby_hyr_engine_status_name(status));
            timer_.stop();
            return false;
        }
        return true;
    }

    bool render_hyr_surface()
    {
        if (stage_image_.isNull()) return false;
        const HyrSurface surface{
            reinterpret_cast<uint32_t *>(stage_image_.bits()),
            static_cast<size_t>(stage_image_.sizeInBytes()),
            stage_width_px,
            stage_height_px,
            static_cast<uint32_t>(stage_image_.bytesPerLine() / static_cast<int>(sizeof(uint32_t)))
        };
        const HyrCamera camera{
            0,
            -floor_y_px * HYR_Q16_ONE,
            HYR_Q16_ONE
        };
        const PotrebyHyrEngineStatus status = potreby_hyr_engine_render_software(
            &hyr_engine_, surface, camera, UINT32_C(0x00000000));
        if (status != POTREBY_HYR_ENGINE_OK) {
            error_ = QString::fromLatin1(potreby_hyr_engine_status_name(status));
            return false;
        }
        return true;
    }

    void draw_health_bar(QPainter &painter, qreal x, qreal y, qreal width,
                         const PotrebyFighter &fighter, bool right_aligned)
    {
        const uint16_t maximum = fighter.definition != nullptr
            ? fighter.definition->max_health : 0U;
        const qreal fraction = maximum == 0U ? 0.0
            : static_cast<qreal>(fighter.health) / static_cast<qreal>(maximum);
        const qreal fill_width = width * fraction;
        const qreal fill_x = right_aligned ? x + width - fill_width : x;
        const QColor accent = fighter.definition != nullptr
            ? QColor::fromRgba(fighter.definition->accent_argb)
            : QColor(QStringLiteral("#D6B45B"));

        painter.fillRect(QRectF(x, y, width, 16.0), QColor(QStringLiteral("#303842")));
        painter.fillRect(QRectF(fill_x, y, fill_width, 16.0), accent);
        painter.setPen(QPen(QColor(QStringLiteral("#AEB8C4")), 1.0));
        painter.drawRect(QRectF(x, y, width, 16.0));

        painter.setPen(QColor(QStringLiteral("#E6EAF0")));
        const QString label = fighter.definition != nullptr
            ? QString::fromUtf8(fighter.definition->display_name)
            : QStringLiteral("FIGHTER");
        painter.drawText(QRectF(x, y + 20.0, width, 18.0),
            right_aligned ? Qt::AlignRight : Qt::AlignLeft, label.toUpper());
    }

    void advance_simulation()
    {
        const qint64 now = clock_.nsecsElapsed();
        qint64 elapsed = now - last_ns_;
        last_ns_ = now;
        if (elapsed < 0) elapsed = 0;
        advance_elapsed(static_cast<uint64_t>(elapsed));
    }

    void advance_elapsed(uint64_t elapsed_ns)
    {
        if (!valid() || match_.state != POTREBY_ROUND_FIGHTING) {
            timer_.stop();
            update();
            return;
        }
        if (paused_) {
            update();
            return;
        }
        if (elapsed_ns > max_frame_delta_ns) elapsed_ns = max_frame_delta_ns;

        PotrebyHyrEngineReport clock_report{};
        const PotrebyHyrEngineStatus clock_status = potreby_hyr_engine_advance_clock(
            &hyr_engine_, elapsed_ns, max_steps_per_frame, &clock_report);
        if (clock_status != POTREBY_HYR_ENGINE_OK) {
            error_ = QString::fromLatin1(potreby_hyr_engine_status_name(clock_status));
            timer_.stop();
            update();
            return;
        }

        for (uint32_t step = 0U; step < clock_report.clock.steps; ++step) {
            uint16_t player_one_buttons = 0U;
            if (pressed_keys_.contains(Qt::Key_Space)) {
                if (space_hold_ticks_ == 0U) {
                    player_one_buttons = POTREBY_BUTTON_LIGHT;
                } else {
                    player_one_buttons = POTREBY_BUTTON_GUARD;
                }
                if (space_hold_ticks_ < UINT32_MAX) ++space_hold_ticks_;
            } else {
                space_hold_ticks_ = 0U;
            }
            const PotrebyStatus player_one_status = potreby_match_submit_input(
                &match_, 0U, input_sequences_[0]++, player_one_buttons);
            if (player_one_status != POTREBY_OK) {
                error_ = QString::fromLatin1(potreby_status_name(player_one_status));
                timer_.stop();
                update();
                return;
            }

            if (cpu_opponent_) {
                PotrebyHyrAiDecision decision{};
                const PotrebyHyrAiStatus ai_status = potreby_hyr_ai_submit(
                    &match_, &cpu_agent_, input_sequences_[1]++, &decision);
                if (ai_status != POTREBY_HYR_AI_OK) {
                    error_ = QString::fromLatin1(potreby_hyr_ai_status_name(ai_status));
                    timer_.stop();
                    update();
                    return;
                }
            } else {
                const PotrebyStatus player_two_status = potreby_match_submit_input(
                    &match_, 1U, input_sequences_[1]++, button_mask(pressed_keys_, 1U));
                if (player_two_status != POTREBY_OK) {
                    error_ = QString::fromLatin1(potreby_status_name(player_two_status));
                    timer_.stop();
                    update();
                    return;
                }
            }

            const PotrebyStatus step_status = potreby_match_step(&match_);
            if (step_status != POTREBY_OK) {
                if (step_status != POTREBY_MATCH_FINISHED) {
                    error_ = QString::fromLatin1(potreby_status_name(step_status));
                }
                timer_.stop();
                break;
            }
            if (match_.state != POTREBY_ROUND_FIGHTING) {
                timer_.stop();
                break;
            }
        }

        if (!sync_hyr_world()) {
            update();
            return;
        }
        hyr_report_.clock = clock_report.clock;
        update();
    }

    void toggle_cpu_opponent()
    {
        cpu_opponent_ = !cpu_opponent_;
        input_sequences_[1] = match_.fighters[1].last_input_sequence + 1U;
        if (cpu_opponent_) {
            const PotrebyHyrAiStatus status = potreby_hyr_ai_init(
                &cpu_agent_, 1U, POTREBY_HYR_AI_STYLE_DUELIST);
            if (status != POTREBY_HYR_AI_OK) {
                cpu_opponent_ = true;
                error_ = QString::fromLatin1(potreby_hyr_ai_status_name(status));
            }
        }
        update();
    }

    void reset_match()
    {
        pressed_keys_.clear();
        input_sequences_[0] = 1U;
        input_sequences_[1] = 1U;

        const PotrebyStatus match_status = potreby_match_init_seeded(
            &match_, "ivan", "mora", static_cast<uint16_t>(stage_width_px),
            POTREBY_DEFAULT_ROUND_SECONDS,
            UINT64_C(0x5054524542594859) + world_serial_ + 1U);
        if (match_status != POTREBY_OK) {
            error_ = QString::fromLatin1(potreby_status_name(match_status));
            timer_.stop();
            update();
            return;
        }

        const PotrebyHyrEngineStatus engine_status =
            potreby_hyr_engine_init(&hyr_engine_, next_world_id());
        if (engine_status != POTREBY_HYR_ENGINE_OK) {
            error_ = QString::fromLatin1(potreby_hyr_engine_status_name(engine_status));
            timer_.stop();
            update();
            return;
        }
        if (cpu_opponent_) {
            const PotrebyHyrAiStatus ai_status = potreby_hyr_ai_init(
                &cpu_agent_, 1U, POTREBY_HYR_AI_STYLE_DUELIST);
            if (ai_status != POTREBY_HYR_AI_OK) {
                error_ = QString::fromLatin1(potreby_hyr_ai_status_name(ai_status));
                timer_.stop();
                update();
                return;
            }
        }
        error_.clear();
        if (!sync_hyr_world()) return;
        last_ns_ = clock_.nsecsElapsed();
        if (!timer_.isActive()) timer_.start(16);
        update();
    }

#if POTREBY_WITH_QT_MULTIMEDIA
    QAudioOutput *music_output_ = nullptr;
    QMediaPlayer *music_player_ = nullptr;
#endif
    bool music_available_ = false;
    bool music_enabled_ = false;
    PotrebyMatch match_{};
    PotrebyHyrEngine hyr_engine_{};
    PotrebyHyrEngineReport hyr_report_{};
    PotrebyHyrAiAgent cpu_agent_{};
    bool cpu_opponent_ = true;
    bool paused_ = false;
    uint32_t space_hold_ticks_ = 0U;
    QSet<int> pressed_keys_;
    QTimer timer_;
    QElapsedTimer clock_;
    QImage stage_image_;
    qint64 last_ns_ = 0;
    uint64_t world_serial_ = 0U;
    uint64_t input_sequences_[POTREBY_FIGHTER_COUNT]{1U, 1U};
    QString error_;
};

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("Potreby"));

    const bool self_test = application.arguments().contains(QStringLiteral("--self-test"));
    PotrebyWidget game(!self_test);
    if (!game.valid()) {
        qCritical("%s", qPrintable(game.error()));
        return 2;
    }

    if (self_test) {
        game.resize(1024, 720);
        game.advance_for_test(UINT64_C(16666667));
        QImage smoke_image(game.size(), QImage::Format_ARGB32);
        smoke_image.fill(Qt::transparent);
        game.render(&smoke_image);
        return game.engine_hash() != 0U ? 0 : 3;
    }

    game.show();
    game.setFocus();
    return application.exec();
}
