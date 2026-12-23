#include "potreby/combat.h"
#include "potreby/hyr_engine.h"
#include "potreby/hyr_ai.h"

#include <QApplication>
#include <QColor>
#include <QElapsedTimer>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFont>
#include <QImage>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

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
        if (keys.contains(Qt::Key_Space)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_LIGHT);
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
        load_fighter_art();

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
        painter.setPen(QPen(QColor(QStringLiteral("#697481")), 2.0));
        painter.drawLine(QPointF(origin_x, floor_y), QPointF(origin_x + stage_width, floor_y));

        draw_health_bar(painter, 32.0, 24.0, 390.0, match_.fighters[0], false);
        draw_health_bar(painter, static_cast<qreal>(width()) - 422.0, 24.0,
                        390.0, match_.fighters[1], true);

        const uint32_t seconds_left = (match_.timer_frames + POTREBY_FRAME_RATE_HZ - 1U) /
            POTREBY_FRAME_RATE_HZ;
        QFont score_font = painter.font();
        score_font.setPointSize(10);
        score_font.setBold(true);
        painter.setFont(score_font);
        painter.setPen(QColor(QStringLiteral("#F2C94C")));
        painter.drawText(QRectF(24.0, 62.0, static_cast<qreal>(width()) - 48.0, 18.0),
            Qt::AlignCenter,
            QStringLiteral("ROUND %1     ·     SCORE %2 : %3     ·     %4 SEC")
                .arg(match_.round_index)
                .arg(match_.round_wins[0])
                .arg(match_.round_wins[1])
                .arg(seconds_left));

        painter.setPen(QColor(QStringLiteral("#D9DEE7")));
        painter.drawText(QRectF(24.0, static_cast<qreal>(height()) - 44.0,
                                static_cast<qreal>(width()) - 48.0, 24.0),
            Qt::AlignCenter,
            QStringLiteral("P1  A/D MOVE · F/G/H ATTACK · S GUARD · SPACE LIGHT   |   P2  ←/→ · J/K/L · ↓ GUARD   |   C CPU/2P · P PAUSE · R REMATCH"));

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
            QString headline;
            if (match_.result == POTREBY_RESULT_PLAYER_ONE) {
                headline = match_.state == POTREBY_MATCH_OVER
                    ? QStringLiteral("%1 WINS THE MATCH").arg(QString::fromUtf8(match_.fighters[0].definition->display_name))
                    : QStringLiteral("%1 TAKES THE ROUND").arg(QString::fromUtf8(match_.fighters[0].definition->display_name));
            } else if (match_.result == POTREBY_RESULT_PLAYER_TWO) {
                headline = match_.state == POTREBY_MATCH_OVER
                    ? QStringLiteral("%1 WINS THE MATCH").arg(QString::fromUtf8(match_.fighters[1].definition->display_name))
                    : QStringLiteral("%1 TAKES THE ROUND").arg(QString::fromUtf8(match_.fighters[1].definition->display_name));
            } else {
                headline = match_.state == POTREBY_MATCH_OVER
                    ? QStringLiteral("MATCH DRAW")
                    : QStringLiteral("ROUND DRAW");
            }
            QFont title = painter.font();
            title.setPointSize(24);
            title.setBold(true);
            painter.setFont(title);
            painter.setPen(QColor(QStringLiteral("#F2C94C")));
            painter.drawText(QRectF(0.0, origin_y + 72.0, static_cast<qreal>(width()), 48.0),
                Qt::AlignCenter, headline);
            QFont next_font = painter.font();
            next_font.setPointSize(11);
            next_font.setBold(true);
            painter.setFont(next_font);
            painter.setPen(QColor(QStringLiteral("#FFFFFF")));
            painter.drawText(QRectF(0.0, origin_y + 122.0, static_cast<qreal>(width()), 28.0),
                Qt::AlignCenter,
                match_.state == POTREBY_MATCH_OVER
                    ? QStringLiteral("ENTER REMATCH · R RESTART · SCORE %1 : %2")
                        .arg(match_.round_wins[0]).arg(match_.round_wins[1])
                    : QStringLiteral("ENTER NEXT ROUND · R RESTART MATCH"));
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
        if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) &&
            !event->isAutoRepeat() && match_.state != POTREBY_ROUND_FIGHTING) {
            if (match_.state == POTREBY_MATCH_OVER) reset_match();
            else advance_to_next_round();
            event->accept();
            return;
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
    void load_fighter_art()
    {
        fighter_atlas_.load(QStringLiteral(":/potreby/art/fighters_atlas.png"));
        if (fighter_atlas_.isNull()) return;

        QFile file(QStringLiteral(":/potreby/art/fighter-art-index.json"));
        if (!file.open(QIODevice::ReadOnly)) return;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (!document.isObject()) return;

        const QJsonArray fighters = document.object().value(QStringLiteral("fighters")).toArray();
        for (const QJsonValue &entry : fighters) {
            if (!entry.isObject()) continue;
            const QJsonObject fighter = entry.toObject();
            const QString id = fighter.value(QStringLiteral("id")).toString();
            if (id.isEmpty() || id == QStringLiteral("shcherbaty")) continue;
            const QJsonObject portrait = fighter.value(QStringLiteral("portrait")).toObject();
            const QRect source(portrait.value(QStringLiteral("x")).toInt(-1),
                portrait.value(QStringLiteral("y")).toInt(-1),
                portrait.value(QStringLiteral("width")).toInt(0),
                portrait.value(QStringLiteral("height")).toInt(0));
            if (source.isValid() && fighter_atlas_.rect().contains(source))
                portrait_rects_.insert(id, source);
        }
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

    void paint_roster_select(QPainter &painter)
    {
        painter.fillRect(rect(), QColor(QStringLiteral("#0B0D11")));
        painter.setPen(QColor(QStringLiteral("#F2C94C")));
        QFont heading = painter.font();
        heading.setPointSize(24);
        heading.setBold(true);
        painter.setFont(heading);
        painter.drawText(QRectF(24.0, 20.0, static_cast<qreal>(width()) - 48.0, 44.0),
            Qt::AlignCenter, QStringLiteral("POTREBY  ·  FIGHTER SELECT  ·  15"));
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
        const qreal margin = 34.0;
        const qreal gap = 10.0;
        const qreal card_width = (static_cast<qreal>(width()) - 2.0 * margin - 4.0 * gap) / 5.0;
        const qreal card_height = 100.0;
        const qreal top = 112.0;
        for (size_t index = 0U; index < potreby_fighter_roster_count(); ++index) {
            const PotrebyFighterDefinition *fighter = potreby_fighter_at(index);
            if (fighter == nullptr) continue;
            const qreal x = margin + static_cast<qreal>(index % 5U) * (card_width + gap);
            const qreal y = top + static_cast<qreal>(index / 5U) * (card_height + gap);
            const QRectF card(x, y, card_width, card_height);
            const QColor accent = QColor::fromRgba(fighter->accent_argb);
            painter.fillRect(card, QColor(QStringLiteral("#171C24")));
            painter.setPen(QPen(accent, (selected_fighters_[0] == static_cast<int>(index) ||
                                          selected_fighters_[1] == static_cast<int>(index)) ? 3.0 : 1.0));
            painter.drawRect(card);
            painter.setPen(QColor(QStringLiteral("#F2C94C")));
            painter.drawText(QRectF(x + 8.0, y + 6.0, card_width - 16.0, 14.0),
                Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("%1").arg(static_cast<int>(index + 1U), 2, 10, QLatin1Char('0')));

            const QRect portrait_source = portrait_rects_.value(QString::fromLatin1(fighter->id));
            const QRectF portrait_target(x + 8.0, y + 24.0, 56.0, 56.0);
            if (!portrait_source.isEmpty()) {
                painter.drawImage(portrait_target, fighter_atlas_, QRectF(portrait_source));
            } else {
                painter.fillRect(portrait_target, accent.darker(280));
                QFont initials_font = painter.font();
                initials_font.setPointSize(15);
                initials_font.setBold(true);
                painter.setFont(initials_font);
                painter.setPen(QColor(QStringLiteral("#FFFFFF")));
                painter.drawText(portrait_target, Qt::AlignCenter,
                    QString::fromUtf8(fighter->display_name).left(2).toUpper());
            }

            QFont name_font = painter.font();
            name_font.setPointSize(12);
            name_font.setBold(true);
            painter.setFont(name_font);
            painter.setPen(Qt::white);
            painter.drawText(QRectF(x + 72.0, y + 30.0, card_width - 80.0, 28.0),
                Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8(fighter->display_name));
            QFont stat_font = painter.font();
            stat_font.setPointSize(8);
            stat_font.setBold(false);
            painter.setFont(stat_font);
            painter.setPen(QColor(QStringLiteral("#AEB8C4")));
            painter.drawText(QRectF(x + 72.0, y + 56.0, card_width - 80.0, 24.0),
                Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("HP %1 · SPD %2")
                    .arg(fighter->max_health)
                    .arg(fighter->walk_speed_px_per_frame));
            if (selected_fighters_[0] == static_cast<int>(index)) {
                painter.setPen(QColor(QStringLiteral("#F2C94C")));
                painter.drawText(QRectF(x + 8.0, y + 80.0, card_width / 2.0 - 8.0, 16.0),
                    Qt::AlignLeft, QStringLiteral("P1"));
            }
            if (selected_fighters_[1] == static_cast<int>(index)) {
                painter.setPen(QColor(QStringLiteral("#9C8BFF")));
                painter.drawText(QRectF(x + card_width / 2.0, y + 80.0, card_width / 2.0 - 8.0, 16.0),
                    Qt::AlignRight, QStringLiteral("P2"));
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
        const int roster_count = static_cast<int>(potreby_fighter_roster_count());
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
            const uint16_t player_one_buttons = button_mask(pressed_keys_, 0U);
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

    void advance_to_next_round()
    {
        const PotrebyStatus status = potreby_match_next_round(&match_);
        if (status != POTREBY_OK) {
            error_ = QString::fromLatin1(potreby_status_name(status));
            update();
            return;
        }
        pressed_keys_.clear();
        input_sequences_[0] = 1U;
        input_sequences_[1] = 1U;
        paused_ = false;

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
        paused_ = false;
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
    QImage fighter_atlas_;
    QHash<QString, QRect> portrait_rects_;
    std::array<int, POTREBY_FIGHTER_COUNT> selected_fighters_{{0, 1}};
    std::array<bool, POTREBY_FIGHTER_COUNT> selection_locked_{{false, false}};
    uint8_t selection_player_ = 0U;
    bool selecting_ = true;
    bool cpu_opponent_ = true;
    bool paused_ = false;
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
