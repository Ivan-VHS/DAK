#include "potreby/combat.h"
#include "potreby/hyr_engine.h"
#include "potreby/hyr_ai.h"

#include <QApplication>
#include <QColor>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSoundEffect>
#include <QUrl>
#include <QFont>
#include <QImage>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QSvgRenderer>
#include <QPen>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <cstring>

namespace {

constexpr uint32_t stage_width_px = 960U;
constexpr uint32_t stage_height_px = 540U;
constexpr int32_t floor_y_px = 385;
constexpr uint64_t max_frame_delta_ns = UINT64_C(250000000);
constexpr uint32_t max_steps_per_frame = 16U;
constexpr uint64_t world_id_prefix = UINT64_C(0x5054525948595200);
constexpr size_t approved_fighter_count = 2U;

QString fighter_public_label(const char *fighter_id, const char *display_name)
{
    if (fighter_id != nullptr && std::strcmp(fighter_id, "ivan") == 0) {
        return QStringLiteral("AXIS-7");
    }
    if (fighter_id != nullptr && std::strcmp(fighter_id, "mora") == 0) {
        return QStringLiteral("LOOM-3");
    }
    return display_name != nullptr
        ? QString::fromUtf8(display_name)
        : QStringLiteral("FIGHTER");
}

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

        /* Embed the same reviewed SVG masters used by the source-art QA. */
        if (!fighter_art_[0].load(QStringLiteral(":/potreby/art/ivan-axis-7.svg")) ||
            !fighter_art_[1].load(QStringLiteral(":/potreby/art/mora-loom-3.svg")) ||
            !fighter_art_[0].isValid() || !fighter_art_[1].isValid()) {
            error_ = QStringLiteral("Potreby fighter artwork resources failed to load");
            return;
        }

        const PotrebyFighterDefinition *approved_axis = potreby_fighter_at(0U);
        const PotrebyFighterDefinition *approved_loom = potreby_fighter_at(1U);
        if (approved_axis == nullptr || approved_loom == nullptr ||
            std::strcmp(approved_axis->id, "ivan") != 0 ||
            std::strcmp(approved_loom->id, "mora") != 0) {
            error_ = QStringLiteral("Potreby approved roster must be AXIS-7 and LOOM-3");
            return;
        }

        const PotrebyStatus match_status = potreby_match_init_seeded(
            &match_, approved_axis->id, approved_loom->id, static_cast<uint16_t>(stage_width_px),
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
        load_voice_effects();

        clock_.start();
        last_ns_ = clock_.nsecsElapsed();
        connect(&timer_, &QTimer::timeout, this, [this]() { advance_simulation(); });
        if (start_timer && !selecting_) timer_.start(16);
    }

    bool valid() const noexcept { return error_.isEmpty(); }
    QString error() const { return error_; }
    uint64_t engine_hash() const noexcept { return hyr_report_.world_state_hash; }

    void advance_for_test(uint64_t elapsed_ns)
    {
        advance_elapsed(elapsed_ns);
    }

    void begin_gameplay_for_test() noexcept
    {
        selecting_ = false;
        paused_ = false;
    }

    int art_draw_count() const noexcept
    {
        return art_draw_count_;
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor(QStringLiteral("#0D0F13")));

        if (!valid()) {
            painter.setPen(Qt::white);
            painter.drawText(rect(), Qt::AlignCenter, error_);
            return;
        }
        if (selecting_) {
            paint_roster_select(painter);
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
        draw_gameplay_art(painter, origin_x, origin_y, scale);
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
                ? QStringLiteral("SPACE TAP  ATTACK   ·   HOLD  GUARD   ·   C  LOCAL 2P   ·   P  PAUSE")
                : QStringLiteral("P1  A / D · F / G / H · S       P2  ← / → · J / K / L · ↓       C  CPU   ·   P  PAUSE"));

        QFont hud = painter.font();
        hud.setPointSize(9);
        painter.setFont(hud);
        painter.setPen(QColor(QStringLiteral("#9AA6B2")));
        painter.drawText(QRectF(24.0, 78.0, static_cast<qreal>(width()) - 48.0, 20.0),
            Qt::AlignCenter,
            QStringLiteral("HYR 60 Hz  ·  tick %1  ·  AABB pairs %2  ·  world %3")
                .arg(static_cast<qulonglong>(hyr_report_.clock.tick))
                .arg(static_cast<qulonglong>(hyr_report_.collision_pair_count))
                .arg(static_cast<qulonglong>(hyr_report_.world_state_hash), 16, 16, QLatin1Char('0')));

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
        if (selecting_ && !event->isAutoRepeat()) {
            if (event->key() == Qt::Key_C) {
                cpu_opponent_ = !cpu_opponent_;
                update();
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_Tab) {
                const uint8_t next_player = static_cast<uint8_t>(1U - selection_player_);
                if (!selection_locked_[next_player]) selection_player_ = next_player;
                update();
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_A || event->key() == Qt::Key_Left) {
                cycle_selected_fighter(-1);
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_D || event->key() == Qt::Key_Right) {
                cycle_selected_fighter(1);
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
                confirm_selected_fighter();
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_Escape) {
                selection_player_ = 0U;
                selection_locked_ = {{false, false}};
                selected_fighters_ = {{0, 1}};
                update();
                event->accept();
                return;
            }
        }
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
    QSvgRenderer *art_renderer(const char *fighter_id) noexcept
    {
        if (fighter_id == nullptr) return nullptr;
        if (std::strcmp(fighter_id, "ivan") == 0) return &fighter_art_[0];
        if (std::strcmp(fighter_id, "mora") == 0) return &fighter_art_[1];
        return nullptr;
    }

    void draw_gameplay_art(
        QPainter &painter,
        qreal origin_x,
        qreal origin_y,
        qreal scale)
    {
        art_draw_count_ = 0;
        painter.save();
        painter.setClipRect(QRectF(
            origin_x, origin_y,
            static_cast<qreal>(stage_width_px) * scale,
            static_cast<qreal>(stage_height_px) * scale));
        painter.translate(origin_x, origin_y);
        painter.scale(scale, scale);

        for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
            const PotrebyFighter &fighter = match_.fighters[index];
            if (fighter.definition == nullptr) continue;
            QSvgRenderer *renderer = art_renderer(fighter.definition->id);
            if (renderer == nullptr || !renderer->isValid()) continue;

            const bool is_axis = std::strcmp(fighter.definition->id, "ivan") == 0;
            const qreal art_height = is_axis ? 170.0 : 154.0;
            const qreal art_width = is_axis ? 142.0 : 168.0;
            const qreal center_x = static_cast<qreal>(
                fighter.x_px + fighter.definition->pushbox.x +
                fighter.definition->pushbox.width / 2);
            const qreal floor_y = static_cast<qreal>(floor_y_px);
            const qreal phase = static_cast<qreal>(
                (match_.frame_index + static_cast<uint64_t>(index) * 29U) % 120U)
                * 0.05235987755982989;
            const qreal bob = std::sin(phase) * 2.2;
            const qreal facing = fighter.facing >= 0 ? 1.0 : -1.0;
            qreal rotation = std::sin(phase * 0.5) * 1.4;
            qreal scale_x = 1.0;
            qreal scale_y = 1.0;
            qreal opacity = 1.0;

            if (fighter.state == POTREBY_STATE_STARTUP) {
                rotation -= facing * 8.0;
                scale_x = 0.94;
                scale_y = 1.04;
            } else if (fighter.state == POTREBY_STATE_ACTIVE) {
                rotation += facing * 4.0;
                scale_x = 1.12;
                scale_y = 0.92;
            } else if (fighter.state == POTREBY_STATE_RECOVERY) {
                rotation -= facing * 3.0;
                scale_x = 1.03;
                scale_y = 0.97;
            } else if (fighter.state == POTREBY_STATE_HITSTUN) {
                rotation -= facing * 13.0;
                scale_x = 0.91;
                scale_y = 1.06;
                opacity = 0.94;
            } else if (fighter.state == POTREBY_STATE_BLOCKSTUN) {
                rotation += facing * 2.0;
                scale_x = 0.96;
                scale_y = 1.02;
            } else if (fighter.state == POTREBY_STATE_KO) {
                const qreal tumble = std::min<qreal>(fighter.state_frames, 22.0);
                rotation += facing * (tumble * 2.6);
                scale_x = 0.94;
                scale_y = 0.82;
                opacity = 0.82;
            }

            const int32_t movement_delta = fighter.x_px - fighter.previous_x_px;
            if (fighter.state == POTREBY_STATE_IDLE && movement_delta != 0) {
                rotation += std::clamp<qreal>(
                    static_cast<qreal>(movement_delta) * 0.7, -7.0, 7.0);
            }

            /* A soft contact shadow is anchored to the floor, not the sprite root. */
            QRadialGradient shadow(center_x, floor_y - 1.0, art_width * 0.52);
            shadow.setColorAt(0.0, QColor(0, 0, 0, 132));
            shadow.setColorAt(0.62, QColor(0, 0, 0, 64));
            shadow.setColorAt(1.0, QColor(0, 0, 0, 0));
            painter.setPen(Qt::NoPen);
            painter.setBrush(shadow);
            painter.drawEllipse(QRectF(
                center_x - art_width * 0.52,
                floor_y - 9.0,
                art_width * 1.04,
                18.0));

            /* Short, state-bounded cues preserve the fighter silhouette. */
            if (fighter.state == POTREBY_STATE_ACTIVE && fighter.state_frames <= 3U) {
                QPainterPath trail;
                trail.moveTo(center_x + facing * art_width * 0.18,
                             floor_y - art_height * 0.62);
                trail.cubicTo(
                    center_x + facing * art_width * 0.40,
                    floor_y - art_height * 0.88,
                    center_x + facing * art_width * 0.67,
                    floor_y - art_height * 0.72,
                    center_x + facing * art_width * 0.82,
                    floor_y - art_height * 0.48);
                painter.setPen(QPen(
                    QColor(226, 179, 98, 182), 4.0,
                    Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                painter.setBrush(Qt::NoBrush);
                painter.drawPath(trail);
                painter.setPen(QPen(
                    QColor(213, 236, 239, 150), 1.5,
                    Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                painter.drawPath(trail);
            } else if (fighter.state == POTREBY_STATE_BLOCKSTUN) {
                painter.setPen(QPen(QColor(124, 188, 205, 138), 2.5));
                painter.setBrush(Qt::NoBrush);
                painter.drawEllipse(QRectF(
                    center_x - art_width * 0.58,
                    floor_y - art_height * 0.88,
                    art_width * 1.16,
                    art_height * 0.78));
            } else if (fighter.state == POTREBY_STATE_HITSTUN &&
                       fighter.state_frames <= 3U) {
                painter.setPen(QPen(QColor(231, 190, 116, 168), 2.0,
                                    Qt::SolidLine, Qt::RoundCap));
                for (int ray = 0; ray < 5; ++ray) {
                    const qreal angle = (static_cast<qreal>(ray) * 1.2566370614359172)
                        + phase;
                    const QPointF inner(
                        center_x + std::cos(angle) * art_width * 0.28,
                        floor_y - art_height * 0.56 + std::sin(angle) * art_height * 0.23);
                    const QPointF outer(
                        center_x + std::cos(angle) * art_width * 0.39,
                        floor_y - art_height * 0.56 + std::sin(angle) * art_height * 0.32);
                    painter.drawLine(inner, outer);
                }
            }

            painter.save();
            painter.translate(center_x, floor_y + bob - art_height * 0.5);
            painter.rotate(rotation);
            painter.scale(facing * scale_x, scale_y);
            painter.setOpacity(opacity);
            renderer->render(
                &painter,
                QRectF(-art_width * 0.5, -art_height * 0.5, art_width, art_height));
            painter.restore();
            ++art_draw_count_;
        }

        painter.restore();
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
            ? fighter_public_label(fighter.definition->id, fighter.definition->display_name)
            : QStringLiteral("FIGHTER");
        painter.drawText(QRectF(x, y + 20.0, width, 18.0),
            right_aligned ? Qt::AlignRight : Qt::AlignLeft, label.toUpper());
    }

    void paint_roster_select(QPainter &painter)
    {
        painter.fillRect(rect(), QColor(QStringLiteral("#0B0D11")));
        painter.setPen(QColor(QStringLiteral("#F2C94C")));
        QFont heading = painter.font();
        heading.setPointSize(24);
        heading.setBold(true);
        painter.setFont(heading);
        painter.drawText(QRectF(24.0, 20.0, static_cast<qreal>(width()) - 48.0, 44.0),
            Qt::AlignCenter, QStringLiteral("POTREBY  ·  FIGHTER SELECT  ·  2 APPROVED FIGHTERS"));
        QFont small = painter.font();
        small.setPointSize(10);
        small.setBold(false);
        painter.setFont(small);
        painter.setPen(QColor(QStringLiteral("#AEB8C4")));
        const QString active = selection_player_ == 0U
            ? QStringLiteral("PLAYER 1 PICK")
            : QStringLiteral("PLAYER 2 PICK");
        painter.drawText(QRectF(24.0, 66.0, static_cast<qreal>(width()) - 48.0, 24.0),
            Qt::AlignCenter,
            QStringLiteral("%1     ·     P2: %2")
                .arg(active, cpu_opponent_ ? QStringLiteral("HOPE YOUR RISE CPU")
                                           : QStringLiteral("LOCAL HUMAN")));
        const qreal margin = 54.0;
        const qreal gap = 24.0;
        const qreal card_width = (static_cast<qreal>(width()) - 2.0 * margin - gap) / 2.0;
        const qreal card_height = 350.0;
        const qreal top = 126.0;
        for (size_t index = 0U; index < approved_fighter_count; ++index) {
            const PotrebyFighterDefinition *fighter = potreby_fighter_at(index);
            if (fighter == nullptr) continue;
            const qreal x = margin + static_cast<qreal>(index) * (card_width + gap);
            const qreal y = top;
            const QRectF card(x, y, card_width, card_height);
            const QColor accent = QColor::fromRgba(fighter->accent_argb);
            painter.fillRect(card, QColor(QStringLiteral("#171C24")));
            painter.setPen(QPen(accent, (selected_fighters_[0] == static_cast<int>(index) ||
                                          selected_fighters_[1] == static_cast<int>(index)) ? 3.0 : 1.0));
            painter.drawRect(card);
            painter.setPen(QColor(QStringLiteral("#F2C94C")));
            painter.drawText(QRectF(x + 8.0, y + 6.0, card_width - 16.0, 18.0),
                Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("%1").arg(static_cast<int>(index + 1U), 2, 10, QLatin1Char('0')));
            QSvgRenderer *art = art_renderer(fighter->id);
            const bool has_custom_art = art != nullptr && art->isValid();
            if (has_custom_art) {
                const bool axis_art = std::strcmp(fighter->id, "ivan") == 0;
                const qreal art_width = axis_art ? 160.0 : 208.0;
                const qreal art_height = 190.0;
                art->render(&painter, QRectF(
                    x + (card_width - art_width) / 2.0,
                    y + 28.0,
                    art_width,
                    art_height));
            }

            QFont name_font = painter.font();
            name_font.setPointSize(has_custom_art ? 22 : 14);
            name_font.setBold(true);
            painter.setFont(name_font);
            painter.setPen(Qt::white);
            const QString fighter_label = fighter_public_label(fighter->id, fighter->display_name);
            painter.drawText(
                has_custom_art
                    ? QRectF(x + 8.0, y + 228.0, card_width - 16.0, 32.0)
                    : QRectF(x + 8.0, y + 28.0, card_width - 16.0, 28.0),
                Qt::AlignCenter,
                fighter_label);

            if (!has_custom_art) {
                QFont stat_font = painter.font();
                stat_font.setPointSize(8);
                stat_font.setBold(false);
                painter.setFont(stat_font);
                painter.setPen(QColor(QStringLiteral("#AEB8C4")));
                painter.drawText(QRectF(x + 8.0, y + 61.0, card_width - 16.0, 16.0),
                    Qt::AlignCenter,
                    QStringLiteral("HP %1  ·  SPD %2")
                        .arg(fighter->max_health)
                        .arg(fighter->walk_speed_px_per_frame));
            }
            if (selected_fighters_[0] == static_cast<int>(index)) {
                painter.setPen(QColor(QStringLiteral("#F2C94C")));
                painter.drawText(QRectF(x + 12.0, y + 312.0, card_width / 2.0 - 18.0, 22.0),
                    Qt::AlignLeft, QStringLiteral("PLAYER 1"));
            }
            if (selected_fighters_[1] == static_cast<int>(index)) {
                painter.setPen(QColor(QStringLiteral("#9C8BFF")));
                painter.drawText(QRectF(x + card_width / 2.0, y + 312.0,
                                        card_width / 2.0 - 18.0, 22.0),
                    Qt::AlignRight, QStringLiteral("PLAYER 2"));
            }
        }
        QFont footer = painter.font();
        footer.setPointSize(10);
        footer.setBold(true);
        painter.setFont(footer);
        painter.setPen(QColor(QStringLiteral("#F2C94C")));
        painter.drawText(QRectF(24.0, static_cast<qreal>(height()) - 74.0,
                                static_cast<qreal>(width()) - 48.0, 22.0),
            Qt::AlignCenter,
            QStringLiteral("A / D OR  ← / →  CHOOSE     ·     TAB  SWITCH PLAYER     ·     ENTER  LOCK"));
        painter.setPen(QColor(QStringLiteral("#AEB8C4")));
        painter.drawText(QRectF(24.0, static_cast<qreal>(height()) - 46.0,
                                static_cast<qreal>(width()) - 48.0, 20.0),
            Qt::AlignCenter,
            QStringLiteral("C  TOGGLE CPU / LOCAL P2     ·     ESC  RESET PICKS"));
    }

    void cycle_selected_fighter(int direction)
    {
        if (selection_locked_[selection_player_]) return;
        int next = selected_fighters_[selection_player_];
        const int roster_count = static_cast<int>(approved_fighter_count);
        for (int attempt = 0; attempt < roster_count; ++attempt) {
            next = (next + direction + roster_count) % roster_count;
            if (selection_player_ == 0U || next != selected_fighters_[0]) break;
        }
        selected_fighters_[selection_player_] = next;
        update();
    }

    void confirm_selected_fighter()
    {
        if (selection_locked_[selection_player_]) return;
        if (selection_player_ == 0U) {
            selection_locked_[0] = true;
            selection_player_ = 1U;
            if (selected_fighters_[1] == selected_fighters_[0]) {
                selected_fighters_[1] = (selected_fighters_[1] + 1) %
                    static_cast<int>(potreby_fighter_roster_count());
            }
            update();
            return;
        }
        if (selected_fighters_[1] == selected_fighters_[0]) {
            cycle_selected_fighter(1);
            return;
        }
        selection_locked_[1] = true;
        selecting_ = false;
        reset_match();
    }

    void load_voice_effects()
    {
        for (size_t index = 0U; index < potreby_fighter_roster_count(); ++index) {
            const PotrebyFighterDefinition *fighter = potreby_fighter_at(index);
            if (fighter == nullptr) continue;
            QSoundEffect &effect = voice_effects_[index];
            effect.setSource(QUrl(QStringLiteral("qrc:/potreby/audio/%1.wav")
                .arg(QString::fromLatin1(fighter->id))));
            effect.setVolume(0.55);
        }
    }

    void play_voice_transition(
        uint8_t fighter_index,
        PotrebyFighterState previous,
        PotrebyFighterState current)
    {
        if (fighter_index >= POTREBY_FIGHTER_COUNT || previous == current) return;
        if (current == POTREBY_STATE_ACTIVE ||
            current == POTREBY_STATE_HITSTUN ||
            current == POTREBY_STATE_BLOCKSTUN ||
            current == POTREBY_STATE_KO) {
            const char *fighter_id = match_.fighters[fighter_index].definition != nullptr
                ? match_.fighters[fighter_index].definition->id : nullptr;
            if (fighter_id == nullptr) return;
            for (size_t index = 0U; index < potreby_fighter_roster_count(); ++index) {
                const PotrebyFighterDefinition *definition = potreby_fighter_at(index);
                if (definition != nullptr && std::strcmp(definition->id, fighter_id) == 0) {
                    QSoundEffect &effect = voice_effects_[index];
                    effect.stop();
                    effect.play();
                    return;
                }
            }
        }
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

            const PotrebyFighterState previous_states[POTREBY_FIGHTER_COUNT] = {
                match_.fighters[0].state, match_.fighters[1].state
            };
            const PotrebyStatus step_status = potreby_match_step(&match_);
            if (step_status == POTREBY_OK) {
                for (uint8_t fighter_index = 0U; fighter_index < POTREBY_FIGHTER_COUNT; ++fighter_index) {
                    play_voice_transition(fighter_index, previous_states[fighter_index],
                        match_.fighters[fighter_index].state);
                }
            }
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

        const PotrebyFighterDefinition *player_one =
            potreby_fighter_at(static_cast<size_t>(selected_fighters_[0]));
        const PotrebyFighterDefinition *player_two =
            potreby_fighter_at(static_cast<size_t>(selected_fighters_[1]));
        if (player_one == nullptr || player_two == nullptr) {
            error_ = QStringLiteral("Invalid fighter selection");
            timer_.stop();
            update();
            return;
        }
        const PotrebyStatus match_status = potreby_match_init_seeded(
            &match_, player_one->id, player_two->id, static_cast<uint16_t>(stage_width_px),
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

    PotrebyMatch match_{};
    PotrebyHyrEngine hyr_engine_{};
    PotrebyHyrEngineReport hyr_report_{};
    PotrebyHyrAiAgent cpu_agent_{};
    std::array<QSoundEffect, POTREBY_ROSTER_COUNT> voice_effects_{};
    std::array<int, POTREBY_FIGHTER_COUNT> selected_fighters_{{0, 1}};
    std::array<bool, POTREBY_FIGHTER_COUNT> selection_locked_{{false, false}};
    uint8_t selection_player_ = 0U;
    bool selecting_ = true;
    bool cpu_opponent_ = true;
    bool paused_ = false;
    uint32_t space_hold_ticks_ = 0U;
    QSet<int> pressed_keys_;
    QTimer timer_;
    QElapsedTimer clock_;
    QImage stage_image_;
    std::array<QSvgRenderer, 2> fighter_art_{};
    int art_draw_count_ = 0;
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
        game.begin_gameplay_for_test();
        game.advance_for_test(UINT64_C(16666667));
        QImage smoke_image(game.size(), QImage::Format_ARGB32);
        smoke_image.fill(Qt::transparent);
        game.render(&smoke_image);
        return game.engine_hash() != 0U && game.art_draw_count() == 2 ? 0 : 3;
    }

    game.show();
    game.setFocus();
    return application.exec();
}
