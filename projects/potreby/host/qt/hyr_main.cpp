#include "potreby/combat.h"
#include "potreby/hyr_engine.h"
#include "potreby/hyr_ai.h"
#include "potreby/visual_contract.h"

#include <QApplication>
#include <QCoreApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSoundEffect>
#include <QUrl>
#include <QFont>
#include <QHash>
#include <QImage>
#include <QKeyEvent>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QSaveFile>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {

enum class FrontendScreen { MainMenu, CharacterSelect, Settings, ReplayTheater, ReplayViewer, Match, PauseMenu, Results };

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
        if (keys.contains(Qt::Key_F) || keys.contains(Qt::Key_Space)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_LIGHT);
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
        PotrebyVisualProfile visual_profile{};
        const PotrebyVisualStatus visual_status = potreby_visual_profile_default(&visual_profile);
        if (visual_status != POTREBY_VISUAL_OK ||
            potreby_visual_profile_validate(&visual_profile) != POTREBY_VISUAL_OK) {
            error_ = QString::fromLatin1(potreby_visual_status_name(
                visual_status == POTREBY_VISUAL_OK ? POTREBY_VISUAL_INVALID_PROFILE : visual_status));
            return;
        }
        setWindowTitle(QStringLiteral("POTREBY: QUICK DUEL · HopeYouRise Engine"));
        setMinimumSize(960, 600);
        setFocusPolicy(Qt::StrongFocus);
        stage_image_ = QImage(
            static_cast<int>(stage_width_px),
            static_cast<int>(stage_height_px),
            QImage::Format_ARGB32);

        const PotrebyStatus match_status = potreby_match_init_seeded(
            &match_, "ivan", "mora", static_cast<uint16_t>(stage_width_px),
            round_duration_seconds_, UINT64_C(0x5054524542594859));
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
            &cpu_agent_, 1U, cpu_style_);
        if (cpu_status != POTREBY_HYR_AI_OK) {
            error_ = QString::fromLatin1(potreby_hyr_ai_status_name(cpu_status));
            return;
        }
        if (!sync_hyr_world()) return;
        load_voice_effects();
        if (!load_martial_profiles()) return;

        clock_.start();
        last_ns_ = clock_.nsecsElapsed();
        connect(&timer_, &QTimer::timeout, this, [this]() {
            if (screen_ == FrontendScreen::ReplayViewer) advance_replay();
            else advance_simulation();
        });
        if (start_timer && screen_ == FrontendScreen::Match) timer_.start(16);
    }

    bool valid() const noexcept { return error_.isEmpty(); }
    QString error() const { return error_; }
    uint64_t engine_hash() const noexcept { return hyr_report_.world_state_hash; }

    void advance_for_test(uint64_t elapsed_ns)
    {
        const FrontendScreen previous = screen_;
        screen_ = FrontendScreen::Match;
        advance_elapsed(elapsed_ns);
        screen_ = previous;
    }

    bool start_fullscreen() const noexcept { return full_screen_; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        if (!valid()) {
            painter.fillRect(rect(), QColor(QStringLiteral("#10100E")));
            painter.setPen(QColor(QStringLiteral("#F2E52E")));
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
            cpu_opponent_
                ? QStringLiteral("P1  A / D MOVE · F / G / H ATTACK · S GUARD · SPACE LIGHT   ·   C LOCAL 2P   ·   P PAUSE")
                : QStringLiteral("P1  A / D · F / G / H · S       P2  ← / → · J / K / L · ↓       SPACE LIGHT · C CPU · P PAUSE"));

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
        paint_notice(painter);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->isAutoRepeat()) { event->accept(); return; }
        const int key = event->key();
        switch (screen_) {
        case FrontendScreen::MainMenu:
            if (key == Qt::Key_Up || key == Qt::Key_W) menu_index_ = (menu_index_ + 4) % 5;
            else if (key == Qt::Key_Down || key == Qt::Key_S) menu_index_ = (menu_index_ + 1) % 5;
            else if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) activate_main_menu_item();
            else if (key == Qt::Key_Escape) close();
            break;
        case FrontendScreen::CharacterSelect:
            if (key == Qt::Key_C) cpu_opponent_ = !cpu_opponent_;
            else if (key == Qt::Key_Tab) {
                const uint8_t next = static_cast<uint8_t>(1U - selection_player_);
                if (!selection_locked_[next]) selection_player_ = next;
            } else if (key == Qt::Key_A || key == Qt::Key_Left) cycle_selected_fighter(-1);
            else if (key == Qt::Key_D || key == Qt::Key_Right) cycle_selected_fighter(1);
            else if (key == Qt::Key_W || key == Qt::Key_Up) cycle_selected_fighter(-5);
            else if (key == Qt::Key_S || key == Qt::Key_Down) cycle_selected_fighter(5);
            else if (key == Qt::Key_Return || key == Qt::Key_Enter) confirm_selected_fighter();
            else if (key == Qt::Key_Escape) {
                selecting_ = true; screen_ = FrontendScreen::MainMenu;
                selection_player_ = 0U; selection_locked_ = {{false, false}}; timer_.stop();
            }
            break;
        case FrontendScreen::Settings:
            if (key == Qt::Key_Escape || key == Qt::Key_Backspace) screen_ = settings_return_screen_;
            else if (key == Qt::Key_Left) { if (settings_category_ > 0) --settings_category_; settings_focus_ = 0; }
            else if (key == Qt::Key_Right) { settings_category_ = (settings_category_ + 1) % 4; settings_focus_ = 0; }
            else if (key == Qt::Key_Up || key == Qt::Key_Down) {
                const int count = settings_category_ == 1 ? 3 :
                    ((settings_category_ == 0 || settings_category_ == 2) ? 2 : 1);
                settings_focus_ = (settings_focus_ + (key == Qt::Key_Down ? 1 : count - 1)) % count;
            }
            else if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_D) adjust_setting(1);
            else if (key == Qt::Key_A) adjust_setting(-1);
            break;
        case FrontendScreen::ReplayTheater:
            if (key == Qt::Key_Escape || key == Qt::Key_Backspace) screen_ = replay_return_screen_;
            else if (key == Qt::Key_Up) {
                refresh_replay_files();
                if (!replay_files_.isEmpty()) selected_replay_ = (selected_replay_ + replay_files_.size() - 1) % replay_files_.size();
            } else if (key == Qt::Key_Down) {
                refresh_replay_files();
                if (!replay_files_.isEmpty()) selected_replay_ = (selected_replay_ + 1) % replay_files_.size();
            } else if (key == Qt::Key_Return || key == Qt::Key_Enter) load_selected_replay();
            else if (key == Qt::Key_I) import_replay();
            else if (key == Qt::Key_E) export_selected_replay();
            else if (key == Qt::Key_Delete) delete_selected_replay();
            else if (key == Qt::Key_R) refresh_replay_files();
            break;
        case FrontendScreen::ReplayViewer:
            if (key == Qt::Key_Escape || key == Qt::Key_Backspace) {
                timer_.stop(); replay_playing_ = false;
                screen_ = FrontendScreen::ReplayTheater; refresh_replay_files();
            } else if (key == Qt::Key_Space) {
                replay_playing_ = !replay_playing_;
                if (replay_playing_) timer_.start(16); else timer_.stop();
            } else if (key == Qt::Key_Right) {
                replay_playing_ = true; advance_replay(); replay_playing_ = false; timer_.stop();
            } else if (key == Qt::Key_Left) {
                show_notice(QStringLiteral("Replay format v1 supports forward deterministic playback; reverse stepping is unavailable."));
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
        if (!event->isAutoRepeat() && screen_ == FrontendScreen::Match) pressed_keys_.remove(event->key());
        event->accept();
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        const QPoint point = event->position().toPoint();
        if (screen_ == FrontendScreen::MainMenu) {
            const int top = height() / 2 - 42;
            if (point.x() < width() * 5 / 12 && point.y() >= top && point.y() < top + 5 * 58) {
                menu_index_ = qBound(0, (point.y() - top) / 58, 4);
                activate_main_menu_item();
            }
        } else if (screen_ == FrontendScreen::CharacterSelect) {
            const int detail_width = qBound(235, width() / 4, 310);
            const int left = 34 + detail_width + 22, top = 142, gap = 9;
            const int grid_width = width() - left - 34;
            const int card_width = (grid_width - 4 * gap) / 5;
            const int card_height = qBound(104, (height() - 252) / 3, 134);
            if (point.x() >= left && point.y() >= top) {
                const int column = (point.x() - left) / (card_width + gap);
                const int row = (point.y() - top) / (card_height + gap);
                const int index = row * 5 + column;
                if (column >= 0 && column < 5 && row >= 0 && row < 3 &&
                    index < static_cast<int>(potreby_fighter_roster_count())) {
                    const int previous = selected_fighters_[selection_player_];
                    selected_fighters_[selection_player_] = index;
                    if (previous == index) confirm_selected_fighter();
                }
            }
        } else if (screen_ == FrontendScreen::ReplayTheater) {
            if (point.x() < width() * 2 / 3 && point.y() >= 156) {
                const int index = (point.y() - 156) / 66;
                if (index >= 0 && index < replay_files_.size()) selected_replay_ = index;
            }
        } else if (screen_ == FrontendScreen::Settings && point.y() >= 78 && point.y() <= 126) {
            const int segment = qMax(1, width() / 4);
            settings_category_ = qBound(0, point.x() / segment, 3);
            settings_focus_ = 0;
        }
        update();
        event->accept();
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (screen_ == FrontendScreen::ReplayTheater) load_selected_replay();
        update();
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

        QFont name_font = painter.font();
        name_font.setPointSize(11);
        name_font.setBold(true);
        painter.setFont(name_font);
        painter.setPen(QColor(QStringLiteral("#E6EAF0")));
        const QString label = fighter.definition != nullptr
            ? QString::fromUtf8(fighter.definition->display_name)
            : QStringLiteral("FIGHTER");
        painter.drawText(QRectF(x, y + 20.0, width, 18.0),
            right_aligned ? Qt::AlignRight : Qt::AlignLeft, label.toUpper());

        const QJsonObject profile = fighter.definition != nullptr
            ? martial_profiles_.value(QString::fromLatin1(fighter.definition->id))
            : QJsonObject{};
        const QString style_badge = profile.value("style_badge").toString();
        if (!style_badge.isEmpty()) {
            QFont style_font = painter.font();
            style_font.setPointSize(8);
            style_font.setBold(true);
            painter.setFont(style_font);
            painter.setPen(QColor(QStringLiteral("#F2C94C")));
            painter.drawText(QRectF(x, y + 37.0, width, 14.0),
                right_aligned ? Qt::AlignRight : Qt::AlignLeft, style_badge);
        }
    }

    void paint_background(QPainter &painter, const QString &section)
    {
        painter.fillRect(rect(), QColor(QStringLiteral("#0C0C0A")));
        painter.setPen(QPen(QColor(high_contrast_ ? QStringLiteral("#39392F")
                                                    : QStringLiteral("#1A1A16")), 1.0));
        for (int y = 30; y < height(); y += 34) painter.drawLine(0, y, width(), y);
        for (int x = 48; x < width(); x += 224) painter.drawLine(x, 0, x, height());
        painter.fillRect(QRect(0, 0, width(), 5), QColor(QStringLiteral("#F2E52E")));
        painter.setPen(QColor(QStringLiteral("#77766D")));
        QFont meta = painter.font();
        meta.setPointSize(8);
        meta.setBold(true);
        meta.setLetterSpacing(QFont::AbsoluteSpacing, 2.1);
        painter.setFont(meta);
        painter.drawText(QRect(32, 18, width() - 64, 22),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("POTREBY   /   DAK ARCADE DIVISION"));
        painter.drawText(QRect(32, 18, width() - 64, 22),
            Qt::AlignRight | Qt::AlignVCenter, section.toUpper());
    }

    void paint_main_menu(QPainter &painter)
    {
        paint_background(painter, QStringLiteral("Main menu"));
        const int left = 48;
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont eyebrow = painter.font();
        eyebrow.setPointSize(10);
        eyebrow.setBold(true);
        eyebrow.setLetterSpacing(QFont::AbsoluteSpacing, 2.4);
        painter.setFont(eyebrow);
        painter.drawText(left, 103, QStringLiteral("THE FIGHTING GAME FOR DAK"));

        QFont logo = painter.font();
        logo.setFamily(QStringLiteral("Arial"));
        logo.setPointSize(qBound(58, width() / 10, 108));
        logo.setBold(true);
        logo.setLetterSpacing(QFont::AbsoluteSpacing, -2.0);
        painter.setFont(logo);
        painter.setPen(QColor(QStringLiteral("#F2F0E6")));
        painter.drawText(left - 4, 205, QStringLiteral("POTREBY"));
        painter.fillRect(QRect(left + 2, 220, 204, 7), QColor(QStringLiteral("#F2E52E")));

        QFont tagline = painter.font();
        tagline.setPointSize(13);
        tagline.setBold(true);
        tagline.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
        painter.setFont(tagline);
        painter.setPen(QColor(QStringLiteral("#C7C5B8")));
        painter.drawText(left, 252, QStringLiteral("PICK YOUR FIGHT. MAKE IT COUNT."));
        painter.setPen(QColor(QStringLiteral("#85847B")));
        QFont small = painter.font();
        small.setPointSize(9);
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
        const qreal card_height = 118.0;
        const qreal top = 112.0;
        for (size_t index = 0U; index < potreby_fighter_roster_count(); ++index) {
            const PotrebyFighterDefinition *fighter = potreby_fighter_at(index);
            if (fighter == nullptr) continue;
            const int column = static_cast<int>(index % 5U);
            const int row = static_cast<int>(index / 5U);
            const int x = grid_x + column * (card_width + gap);
            const int y = grid_top + row * (card_height + gap);
            const QRect card(x, y, card_width, card_height);
            const bool p1 = selected_fighters_[0] == static_cast<int>(index);
            const bool p2 = selected_fighters_[1] == static_cast<int>(index);
            const QColor fighter_accent = QColor::fromRgba(fighter->accent_argb);
            painter.fillRect(card, (p1 || p2) ? QColor(QStringLiteral("#29281E"))
                                               : QColor(QStringLiteral("#171714")));
            painter.setPen(QPen(p1 ? QColor(QStringLiteral("#F2E52E"))
                                   : p2 ? QColor(QStringLiteral("#A88DFF"))
                                        : QColor(QStringLiteral("#3B3B32")),
                                (p1 || p2) ? 2.0 : 1.0));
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
            painter.drawText(QRectF(x + 8.0, y + 28.0, card_width - 16.0, 28.0),
                Qt::AlignCenter, QString::fromUtf8(fighter->display_name));
            const QJsonObject profile =
                martial_profiles_.value(QString::fromLatin1(fighter->id));
            const QString style_badge =
                profile.value("style_badge").toString(QStringLiteral("STYLE PROFILE PENDING"));
            const QJsonObject moveset = profile.value("moveset").toObject();
            const QString special_name = moveset.value("special").toObject()
                .value("name").toString(QStringLiteral("Signature move pending"));

            const QJsonObject visual_identity =
                visual_identities_.value(QString::fromLatin1(fighter->id));
            const QString identity_marker = visual_identity.value("signature")
                .toString(QStringLiteral("CANON IDENTITY"));

            QFont style_font = painter.font();
            style_font.setPointSize(8);
            style_font.setBold(true);
            painter.setFont(style_font);
            painter.setPen(QColor(QStringLiteral("#F2C94C")));
            painter.drawText(QRectF(x + 8.0, y + 58.0, card_width - 16.0, 13.0),
                Qt::AlignCenter, style_badge);

            QFont identity_font = painter.font();
            identity_font.setPointSize(7);
            identity_font.setBold(true);
            painter.setFont(identity_font);
            painter.setPen(accent);
            painter.drawText(QRectF(x + 8.0, y + 72.0, card_width - 16.0, 12.0),
                Qt::AlignCenter, identity_marker);

            QFont move_font = painter.font();
            move_font.setPointSize(7);
            move_font.setBold(false);
            painter.setFont(move_font);
            painter.setPen(QColor(QStringLiteral("#AEB8C4")));
            painter.drawText(QRectF(x + 8.0, y + 87.0, card_width - 16.0, 12.0),
                Qt::AlignCenter, special_name);
            if (selected_fighters_[0] == static_cast<int>(index)) {
                painter.setPen(QColor(QStringLiteral("#F2C94C")));
                painter.drawText(QRectF(x + 8.0, y + 102.0, card_width / 2.0 - 8.0, 13.0),
                    Qt::AlignLeft, QStringLiteral("P1"));
            }
            if (selected_fighters_[1] == static_cast<int>(index)) {
                painter.setPen(QColor(QStringLiteral("#9C8BFF")));
                painter.drawText(QRectF(x + card_width / 2.0, y + 102.0, card_width / 2.0 - 8.0, 13.0),
                    Qt::AlignRight, QStringLiteral("P2"));
            }
        }

        painter.setPen(QColor(QStringLiteral("#85847A")));
        QFont footer = painter.font();
        footer.setPointSize(8);
        footer.setBold(true);
        footer.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
        painter.setFont(footer);
        painter.drawText(QRect(34, height() - 57, width() - 68, 22),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("A / D OR ARROWS  SELECT     ·     TAB  SWITCH PLAYER     ·     ENTER  LOCK IN"));
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        painter.drawText(QRect(34, height() - 32, width() - 68, 18),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("ESC  BACK TO MAIN MENU     ·     C  CPU / LOCAL OPPONENT"));
    }

    void paint_settings(QPainter &painter)
    {
        paint_background(painter, QStringLiteral("Settings"));
        const QStringList tabs{
            QStringLiteral("DISPLAY"), QStringLiteral("CONTROLS"),
            QStringLiteral("GAMEPLAY"), QStringLiteral("ACCESSIBILITY")
        };
        const int margin = 36;
        const int tab_gap = 8;
        const int tab_width = (width() - margin * 2 - tab_gap * 3) / 4;
        for (int index = 0; index < tabs.size(); ++index) {
            const QRect tab(margin + index * (tab_width + tab_gap), 78, tab_width, 48);
            const bool active = index == settings_category_;
            painter.fillRect(tab, active ? QColor(QStringLiteral("#2B2A1E"))
                                         : QColor(QStringLiteral("#171714")));
            painter.setPen(QPen(active ? QColor(QStringLiteral("#F2E52E"))
                                       : QColor(QStringLiteral("#3B3B33")), 1.0));
            painter.drawRect(tab);
            painter.setPen(active ? QColor(QStringLiteral("#F2E52E"))
                                  : QColor(QStringLiteral("#A5A397")));
            QFont tab_font = painter.font();
            tab_font.setPointSize(9);
            tab_font.setBold(true);
            painter.setFont(tab_font);
            painter.drawText(tab, Qt::AlignCenter, tabs[index]);
        }

        const QRect panel(36, 150, width() - 72, height() - 230);
        painter.fillRect(panel, QColor(QStringLiteral("#171714")));
        painter.setPen(QPen(QColor(QStringLiteral("#38382F")), 1.0));
        painter.drawRect(panel);
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont section = painter.font();
        section.setPointSize(23);
        section.setBold(true);
        painter.setFont(section);
        painter.drawText(QRect(64, 174, panel.width() - 56, 40),
            Qt::AlignLeft | Qt::AlignVCenter, tabs[settings_category_] + QStringLiteral(" SETTINGS"));

        QStringList labels;
        QStringList values;
        QStringList descriptions;
        switch (settings_category_) {
        case 0:
            labels << QStringLiteral("WINDOW MODE");
            values << (full_screen_ ? QStringLiteral("FULLSCREEN") : QStringLiteral("WINDOWED"));
            descriptions << QStringLiteral("Toggle between windowed and fullscreen presentation.");
            break;
        case 1:
            labels << QStringLiteral("PLAYER ONE")
                   << QStringLiteral("PLAYER TWO")
                   << QStringLiteral("GAME MENU");
            values << QStringLiteral("SPACE  TAP ATTACK     HOLD  GUARD")
                   << QStringLiteral("ARROWS  MOVE     J / K / L  ATTACK     DOWN  GUARD")
                   << QStringLiteral("ARROWS  NAVIGATE     ENTER  CONFIRM     P / ESC  PAUSE");
            descriptions << QStringLiteral("The current host exposes tap-attack and hold-guard input.")
                        << QStringLiteral("Local-versus controls are shared on the same keyboard.")
                        << QStringLiteral("The keyboard map is fixed; remapping is not exposed yet.");
            break;
        case 2:
            labels << QStringLiteral("CPU FIGHTING STYLE") << QStringLiteral("ROUND TIMER");
            values << cpu_style_name() << QStringLiteral("%1 SECONDS").arg(round_duration_seconds_);
            descriptions << QStringLiteral("Select the opponent decision policy.")
                        << QStringLiteral("Applied to the next match; current replay format stores this duration.");
            break;
        default:
            labels << QStringLiteral("HIGH CONTRAST PANELS");
            values << (high_contrast_ ? QStringLiteral("ON") : QStringLiteral("OFF"));
            descriptions << QStringLiteral("Increase panel borders and text contrast in the arcade interface.");
            break;
        }

        const int row_top = 242;
        const int row_height = qMin(112, (panel.height() - 108) /
            qMax(1, static_cast<int>(labels.size())));
        for (int index = 0; index < labels.size(); ++index) {
            const int y = row_top + index * row_height;
            const QRect row(64, y, panel.width() - 56, row_height - 10);
            const bool selected = settings_focus_ == index;
            if (selected) {
                painter.fillRect(row, QColor(QStringLiteral("#242319")));
                painter.setPen(QPen(QColor(QStringLiteral("#F2E52E")), 1.5));
                painter.drawRect(row);
            }
            painter.setPen(QColor(QStringLiteral("#F2F0E6")));
            QFont label_font = painter.font();
            label_font.setPointSize(12);
            label_font.setBold(true);
            painter.setFont(label_font);
            painter.drawText(QRect(row.x() + 16, row.y() + 12, row.width() * 45 / 100, 24),
                Qt::AlignLeft | Qt::AlignVCenter, labels[index]);
            QFont description_font = painter.font();
            description_font.setPointSize(8);
            description_font.setBold(false);
            painter.setFont(description_font);
            painter.setPen(QColor(QStringLiteral("#929187")));
            painter.drawText(QRect(row.x() + 16, row.y() + 40, row.width() * 58 / 100, 34),
                Qt::AlignLeft | Qt::AlignVCenter, descriptions[index]);
            QFont value_font = painter.font();
            value_font.setPointSize(12);
            value_font.setBold(true);
            painter.setFont(value_font);
            painter.setPen(selected ? QColor(QStringLiteral("#F2E52E"))
                                    : QColor(QStringLiteral("#D8D6CA")));
            painter.drawText(QRect(row.x() + row.width() * 60 / 100, row.y() + 12,
                                   row.width() * 36 / 100, row.height() - 24),
                Qt::AlignRight | Qt::AlignVCenter, values[index]);
        }

        painter.setPen(QColor(QStringLiteral("#8B8A80")));
        QFont foot = painter.font();
        foot.setPointSize(8);
        foot.setBold(true);
        painter.setFont(foot);
        painter.drawText(QRect(48, height() - 57, width() - 96, 22),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("← / →  CHANGE VALUE     ·     ↑ / ↓  SELECT ROW     ·     ENTER  APPLY     ·     ESC  BACK"));
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        painter.drawText(QRect(48, height() - 32, width() - 96, 18),
            Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("SETTINGS ARE STORED IN THE USER PROFILE"));
    }

    void paint_replay_theater(QPainter &painter)
    {
        refresh_replay_files();
        paint_background(painter, QStringLiteral("Replay theater"));
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont title = painter.font();
        title.setPointSize(31);
        title.setBold(true);
        painter.setFont(title);
        painter.drawText(QRect(36, 52, width() - 72, 48),
            Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("REPLAY THEATER"));
        painter.setPen(QColor(QStringLiteral("#A5A397")));
        QFont sub = painter.font();
        sub.setPointSize(9);
        sub.setBold(false);
        painter.setFont(sub);
        painter.drawText(QRect(38, 101, width() - 76, 22),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("%1 SAVED MATCHES   ·   DETERMINISTIC .RPL ARCHIVE")
                .arg(replay_files_.size()));

        const int left_width = width() * 61 / 100;
        const QRect list_panel(36, 138, left_width - 24, height() - 220);
        const QRect detail_panel(left_width + 18, 138, width() - left_width - 54, height() - 220);
        painter.fillRect(list_panel, QColor(QStringLiteral("#171714")));
        painter.fillRect(detail_panel, QColor(QStringLiteral("#171714")));
        painter.setPen(QPen(QColor(QStringLiteral("#39392F")), 1.0));
        painter.drawRect(list_panel);
        painter.drawRect(detail_panel);

        if (replay_files_.isEmpty()) {
            painter.setPen(QColor(QStringLiteral("#F2E52E")));
            QFont empty = painter.font();
            empty.setPointSize(23);
            empty.setBold(true);
            painter.setFont(empty);
            painter.drawText(list_panel.adjusted(22, 30, -22, -30),
                Qt::AlignCenter, QStringLiteral("NO SAVED FIGHTS"));
            painter.setPen(QColor(QStringLiteral("#939287")));
            QFont hint = painter.font();
            hint.setPointSize(9);
            hint.setBold(false);
            painter.setFont(hint);
            painter.drawText(list_panel.adjusted(34, 98, -34, -45),
                Qt::AlignCenter | Qt::TextWordWrap,
                QStringLiteral("Save a replay from the pause or result screen. Files are stored in the Potreby user-data directory."));
        } else {
            for (int index = 0; index < replay_files_.size(); ++index) {
                const QFileInfo &info = replay_files_[index];
                const int y = list_panel.y() + 14 + index * 68;
                if (y + 58 > list_panel.bottom() - 8) break;
                const QRect row(list_panel.x() + 12, y, list_panel.width() - 24, 58);
                const bool selected = index == selected_replay_;
                painter.fillRect(row, selected ? QColor(QStringLiteral("#29281D"))
                                               : QColor(QStringLiteral("#20201B")));
                painter.setPen(QPen(selected ? QColor(QStringLiteral("#F2E52E"))
                                             : QColor(QStringLiteral("#3E3E35")), 1.0));
                painter.drawRect(row);
                painter.setPen(QColor(QStringLiteral("#F2F0E6")));
                QFont name = painter.font();
                name.setPointSize(10);
                name.setBold(true);
                painter.setFont(name);
                painter.drawText(QRect(row.x() + 12, row.y() + 6, row.width() - 24, 20),
                    Qt::AlignLeft | Qt::AlignVCenter, info.completeBaseName());
                painter.setPen(QColor(QStringLiteral("#929187")));
                QFont meta = painter.font();
                meta.setPointSize(8);
                meta.setBold(false);
                painter.setFont(meta);
                painter.drawText(QRect(row.x() + 12, row.y() + 30, row.width() - 24, 18),
                    Qt::AlignLeft | Qt::AlignVCenter,
                    QStringLiteral("%1   ·   %2 KB")
                        .arg(info.lastModified().toString(QStringLiteral("yyyy-MM-dd  hh:mm")))
                        .arg(info.size() / 1024));
            }
        }

        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont detail_title = painter.font();
        detail_title.setPointSize(16);
        detail_title.setBold(true);
        painter.setFont(detail_title);
        painter.drawText(QRect(detail_panel.x() + 18, detail_panel.y() + 20,
                               detail_panel.width() - 36, 30),
            Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("MATCH FILE"));
        if (!replay_files_.isEmpty() && selected_replay_ >= 0 &&
            selected_replay_ < replay_files_.size()) {
            const QFileInfo &info = replay_files_[selected_replay_];
            painter.setPen(QColor(QStringLiteral("#F2F0E6")));
            QFont file_name = painter.font();
            file_name.setPointSize(11);
            painter.setFont(file_name);
            painter.drawText(QRect(detail_panel.x() + 18, detail_panel.y() + 66,
                                   detail_panel.width() - 36, 48),
                Qt::AlignLeft | Qt::TextWordWrap, info.fileName());
            painter.setPen(QColor(QStringLiteral("#96958B")));
            QFont facts = painter.font();
            facts.setPointSize(9);
            facts.setBold(false);
            painter.setFont(facts);
            painter.drawText(QRect(detail_panel.x() + 18, detail_panel.y() + 126,
                                   detail_panel.width() - 36, 100),
                Qt::AlignLeft | Qt::AlignTop,
                QStringLiteral("FILE SIZE     %1 KB\nSAVED         %2\nFORMAT        POTRPLY1")
                    .arg(info.size() / 1024)
                    .arg(info.lastModified().toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"))));
        } else {
            painter.setPen(QColor(QStringLiteral("#939287")));
            painter.drawText(QRect(detail_panel.x() + 18, detail_panel.y() + 66,
                                   detail_panel.width() - 36, 100),
                Qt::AlignLeft | Qt::AlignTop,
                QStringLiteral("Select a replay to inspect, play, export or delete it."));
        }
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        painter.drawText(QRect(detail_panel.x() + 18, detail_panel.bottom() - 106,
                               detail_panel.width() - 36, 80),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("ENTER  PLAY\nI  IMPORT   E  EXPORT\nDEL  DELETE"));
        painter.setPen(QColor(QStringLiteral("#8B8A80")));
        painter.drawText(QRect(36, height() - 58, width() - 72, 22),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("ESC  BACK     ·     R  REFRESH"));
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        painter.drawText(QRect(36, height() - 32, width() - 72, 18),
            Qt::AlignLeft | Qt::AlignVCenter, replay_recording_ ?
                QStringLiteral("CURRENT MATCH RECORDING: READY") : recording_note_);
    }

    void paint_match_screen(QPainter &painter)
    {
        painter.fillRect(rect(), QColor(QStringLiteral("#0B0D11")));
        painter.fillRect(QRect(0, 0, width(), 5), QColor(QStringLiteral("#F2E52E")));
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
        painter.setPen(QPen(QColor(QStringLiteral("#D3D0C3")), 2.0));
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

        if (match_.state != POTREBY_ROUND_FIGHTING) {
            QFont title = painter.font();
            title.setPointSize(24);
            title.setBold(true);
            painter.setFont(title);
            painter.setPen(QColor(QStringLiteral("#F2E52E")));
            painter.drawText(QRectF(0.0, origin_y + 80.0,
                                    static_cast<qreal>(width()), 48.0),
                Qt::AlignCenter,
                match_.state == POTREBY_MATCH_OVER
                    ? QStringLiteral("MATCH OVER")
                    : QStringLiteral("ROUND OVER"));
        }
    }

    void paint_pause_menu(QPainter &painter)
    {
        paint_match_screen(painter);
        painter.fillRect(rect(), QColor(7, 7, 6, 205));
        const QStringList items{
            QStringLiteral("RESUME MATCH"),
            QStringLiteral("SAVE REPLAY"),
            QStringLiteral("RESTART MATCH"),
            QStringLiteral("SETTINGS"),
            QStringLiteral("REPLAY THEATER"),
            QStringLiteral("MAIN MENU")
        };
        const int panel_width = qMin(560, width() - 80);
        const QRect panel((width() - panel_width) / 2, 118, panel_width, height() - 206);
        painter.fillRect(panel, QColor(QStringLiteral("#171714")));
        painter.setPen(QPen(QColor(QStringLiteral("#F2E52E")), 2.0));
        painter.drawRect(panel);
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont title = painter.font();
        title.setPointSize(30);
        title.setBold(true);
        painter.setFont(title);
        painter.drawText(QRect(panel.x() + 28, panel.y() + 24, panel.width() - 56, 42),
            Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("PAUSED"));
        const int top = panel.y() + 90;
        for (int index = 0; index < items.size(); ++index) {
            const QRect row(panel.x() + 24, top + index * 52, panel.width() - 48, 44);
            const bool active = index == pause_menu_index_;
            painter.fillRect(row, active ? QColor(QStringLiteral("#2B2A1D"))
                                         : QColor(QStringLiteral("#20201B")));
            painter.setPen(QPen(active ? QColor(QStringLiteral("#F2E52E"))
                                       : QColor(QStringLiteral("#3A3A31")), 1.0));
            painter.drawRect(row);
            painter.setPen(active ? QColor(QStringLiteral("#F2E52E"))
                                  : QColor(QStringLiteral("#E2E0D5")));
            QFont row_font = painter.font();
            row_font.setPointSize(11);
            row_font.setBold(true);
            painter.setFont(row_font);
            painter.drawText(row.adjusted(16, 0, -12, 0),
                Qt::AlignLeft | Qt::AlignVCenter, items[index]);
        }
    }

    void paint_result_screen(QPainter &painter)
    {
        paint_match_screen(painter);
        painter.fillRect(rect(), QColor(5, 5, 4, 205));
        const bool match_over = match_.state == POTREBY_MATCH_OVER;
        const QString winner = match_.result == POTREBY_RESULT_PLAYER_ONE
            ? QString::fromUtf8(match_.fighters[0].definition->display_name)
            : match_.result == POTREBY_RESULT_PLAYER_TWO
                ? QString::fromUtf8(match_.fighters[1].definition->display_name)
                : QStringLiteral("DRAW");
        const QRect panel(width() / 2 - 310, height() / 2 - 178, 620, 356);
        painter.fillRect(panel, QColor(QStringLiteral("#181814")));
        painter.setPen(QPen(QColor(QStringLiteral("#F2E52E")), 2.0));
        painter.drawRect(panel);
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont title = painter.font();
        title.setPointSize(15);
        title.setBold(true);
        title.setLetterSpacing(QFont::AbsoluteSpacing, 2.0);
        painter.setFont(title);
        painter.drawText(QRect(panel.x() + 32, panel.y() + 26, panel.width() - 64, 30),
            Qt::AlignCenter, match_over ? QStringLiteral("MATCH COMPLETE")
                                        : QStringLiteral("ROUND COMPLETE"));
        QFont winner_font = painter.font();
        winner_font.setPointSize(36);
        winner_font.setBold(true);
        winner_font.setLetterSpacing(QFont::AbsoluteSpacing, 0.5);
        painter.setFont(winner_font);
        painter.setPen(QColor(QStringLiteral("#F2F0E6")));
        painter.drawText(QRect(panel.x() + 28, panel.y() + 82, panel.width() - 56, 58),
            Qt::AlignCenter, winner.toUpper());
        QFont detail = painter.font();
        detail.setPointSize(10);
        detail.setBold(false);
        painter.setFont(detail);
        painter.setPen(QColor(QStringLiteral("#A5A397")));
        painter.drawText(QRect(panel.x() + 32, panel.y() + 158, panel.width() - 64, 38),
            Qt::AlignCenter,
            QStringLiteral("ROUND %1  ·  P1 %2  /  P2 %3")
                .arg(match_.round_index)
                .arg(match_.round_wins[0])
                .arg(match_.round_wins[1]));
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        painter.drawText(QRect(panel.x() + 30, panel.y() + 228, panel.width() - 60, 28),
            Qt::AlignCenter,
            match_over ? QStringLiteral("ENTER  REMATCH     ·     S  SAVE REPLAY     ·     E  REPLAY THEATER")
                       : QStringLiteral("ENTER  NEXT ROUND     ·     S  SAVE REPLAY     ·     E  REPLAY THEATER"));
        painter.setPen(QColor(QStringLiteral("#929187")));
        painter.drawText(QRect(panel.x() + 32, panel.y() + 271, panel.width() - 64, 24),
            Qt::AlignCenter, QStringLiteral("ESC  MAIN MENU"));
    }

    void paint_replay_viewer(QPainter &painter)
    {
        paint_match_screen(painter);
        painter.fillRect(QRect(0, 0, width(), 5), QColor(QStringLiteral("#F2E52E")));
        painter.fillRect(QRect(18, height() - 78, width() - 36, 50),
            QColor(10, 10, 8, 225));
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont label = painter.font();
        label.setPointSize(10);
        label.setBold(true);
        painter.setFont(label);
        painter.drawText(QRect(34, height() - 70, width() - 68, 20),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("REPLAY THEATER  /  %1")
                .arg(replay_file_name_));
        painter.setPen(QColor(QStringLiteral("#F2F0E6")));
        painter.drawText(QRect(34, height() - 46, width() - 68, 16),
            Qt::AlignLeft | Qt::AlignVCenter,
            replay_playing_ ? QStringLiteral("PLAYING  ·  SPACE PAUSE  ·  ESC LIBRARY")
                            : QStringLiteral("PAUSED  ·  SPACE PLAY  ·  RIGHT STEP  ·  ESC LIBRARY"));
    }

    void paint_notice(QPainter &painter)
    {
        if (notice_.isEmpty()) return;
        const int width = qMin(this->width() - 48, 780);
        const QRect notice_rect(24, height() - 105, width, 34);
        painter.fillRect(notice_rect, QColor(QStringLiteral("#29281C")));
        painter.setPen(QPen(QColor(QStringLiteral("#F2E52E")), 1.0));
        painter.drawRect(notice_rect);
        painter.setPen(QColor(QStringLiteral("#F2F0E6")));
        QFont notice_font = painter.font();
        notice_font.setPointSize(9);
        notice_font.setBold(true);
        painter.setFont(notice_font);
        painter.drawText(notice_rect.adjusted(12, 0, -10, 0),
            Qt::AlignLeft | Qt::AlignVCenter, notice_);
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

    bool load_martial_profiles()
    {
        QFile file(QStringLiteral(":/potreby/data/martial-arts-motion.v1.json"));
        if (!file.open(QIODevice::ReadOnly)) {
            error_ = QStringLiteral("Cannot open Potreby martial movement profile");
            return false;
        }

        QJsonParseError parse_error{};
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parse_error);
        if (parse_error.error != QJsonParseError::NoError || !document.isObject()) {
            error_ = QStringLiteral("Invalid Potreby martial movement JSON");
            return false;
        }

        const QJsonObject root = document.object();
        const QJsonArray fighters = root.value("fighters").toArray();
        const QJsonArray styles = root.value("styles").toArray();
        if (root.value("schema").toString() !=
                QStringLiteral("potreby.martial-arts-motion.v1") ||
            root.value("version").toInt(-1) != 1 ||
            fighters.size() != static_cast<int>(potreby_fighter_roster_count()) ||
            styles.size() != 100) {
            error_ = QStringLiteral("Potreby martial movement profile contract mismatch");
            return false;
        }

        QHash<QString, QJsonObject> loaded_profiles;
        for (const QJsonValue &value : fighters) {
            if (!value.isObject()) {
                error_ = QStringLiteral("Potreby martial fighter profile is not an object");
                return false;
            }
            const QJsonObject profile = value.toObject();
            const QString fighter_id = profile.value("fighter_id").toString();
            const int style_count = profile.value("style_count").toInt(-1);
            if (fighter_id.isEmpty() || loaded_profiles.contains(fighter_id) ||
                (style_count != 6 && style_count != 7) ||
                profile.value("style_ids").toArray().size() != style_count ||
                profile.value("moveset").toObject().isEmpty()) {
                error_ = QStringLiteral("Potreby martial fighter profile is malformed");
                return false;
            }
            loaded_profiles.insert(fighter_id, profile);
        }

        QSet<int> style_ids;
        for (const QJsonValue &value : styles) {
            if (!value.isObject()) {
                error_ = QStringLiteral("Potreby martial style entry is not an object");
                return false;
            }
            const int style_id = value.toObject().value("id").toInt(-1);
            if (style_id < 1 || style_id > 100 || style_ids.contains(style_id)) {
                error_ = QStringLiteral("Potreby martial style IDs are invalid or duplicated");
                return false;
            }
            style_ids.insert(style_id);
        }
        if (style_ids.size() != 100) {
            error_ = QStringLiteral("Potreby martial style catalogue is incomplete");
            return false;
        }

        for (size_t index = 0U; index < potreby_fighter_roster_count(); ++index) {
            const PotrebyFighterDefinition *fighter = potreby_fighter_at(index);
            if (fighter == nullptr ||
                !loaded_profiles.contains(QString::fromLatin1(fighter->id))) {
                error_ = QStringLiteral("Potreby martial profile does not match the canonical roster");
                return false;
            }
        }

        QFile identity_file(QStringLiteral(":/potreby/data/fighter-visual-identity.v1.json"));
        if (!identity_file.open(QIODevice::ReadOnly)) {
            error_ = QStringLiteral("Cannot open Potreby fighter visual identity profile");
            return false;
        }
        QJsonParseError identity_parse_error{};
        const QJsonDocument identity_document =
            QJsonDocument::fromJson(identity_file.readAll(), &identity_parse_error);
        if (identity_parse_error.error != QJsonParseError::NoError ||
            !identity_document.isObject()) {
            error_ = QStringLiteral("Invalid Potreby fighter visual identity JSON");
            return false;
        }

        const QJsonObject identity_root = identity_document.object();
        const QJsonArray identity_fighters = identity_root.value("fighters").toArray();
        if (identity_root.value("schema").toString() !=
                QStringLiteral("potreby.fighter-visual-identity.v1") ||
            identity_root.value("version").toInt(-1) != 1 ||
            identity_root.value("policy").toObject().value("canonical_roster_only").toBool(false) !=
                true ||
            identity_fighters.size() != static_cast<int>(potreby_fighter_roster_count())) {
            error_ = QStringLiteral("Potreby fighter visual identity contract mismatch");
            return false;
        }

        QHash<QString, QJsonObject> loaded_visual_identities;
        QSet<QString> visual_signatures;
        for (const QJsonValue &value : identity_fighters) {
            if (!value.isObject()) {
                error_ = QStringLiteral("Potreby fighter visual identity is not an object");
                return false;
            }
            const QJsonObject identity = value.toObject();
            const QString fighter_id = identity.value("id").toString();
            const QString signature = identity.value("signature").toString();
            if (fighter_id.isEmpty() || loaded_visual_identities.contains(fighter_id) ||
                signature.isEmpty() || visual_signatures.contains(signature) ||
                identity.value("fighter_id").toInt(-1) < 1 ||
                identity.value("fighter_id").toInt(-1) >
                    static_cast<int>(potreby_fighter_roster_count()) ||
                identity.value("silhouette").toString().isEmpty() ||
                identity.value("head").toString().isEmpty() ||
                identity.value("costume").toString().isEmpty() ||
                identity.value("lock").toArray().size() < 2 ||
                identity.value("avoid").toArray().size() < 2) {
                error_ = QStringLiteral("Potreby fighter visual identity is malformed or duplicated");
                return false;
            }
            visual_signatures.insert(signature);
            loaded_visual_identities.insert(fighter_id, identity);
        }

        for (size_t index = 0U; index < potreby_fighter_roster_count(); ++index) {
            const PotrebyFighterDefinition *fighter = potreby_fighter_at(index);
            if (fighter == nullptr) {
                error_ = QStringLiteral("Potreby canonical fighter registry is invalid");
                return false;
            }
            const QString fighter_id = QString::fromLatin1(fighter->id);
            if (!loaded_profiles.contains(fighter_id) ||
                !loaded_visual_identities.contains(fighter_id)) {
                error_ = QStringLiteral("Potreby fighter profiles do not match the canonical roster");
                return false;
            }
            const QJsonObject identity = loaded_visual_identities.value(fighter_id);
            const QString expected_accent = QString::number(
                static_cast<qulonglong>(fighter->accent_argb), 16)
                .rightJustified(8, QLatin1Char('0')).toUpper();
            if (identity.value("fighter_id").toInt(-1) != static_cast<int>(index + 1U) ||
                identity.value("accent_argb").toString() != expected_accent) {
                error_ = QStringLiteral("Potreby fighter visual identity changed its canonical ID or palette");
                return false;
            }
        }

        martial_profiles_ = loaded_profiles;
        visual_identities_ = loaded_visual_identities;
        return true;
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
        if (!valid() || screen_ != FrontendScreen::Match ||
            match_.state != POTREBY_ROUND_FIGHTING) {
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
                &match_, 0U, player_one_sequence, player_one_buttons);
            if (player_one_status != POTREBY_OK) {
                error_ = QString::fromLatin1(potreby_status_name(player_one_status));
                timer_.stop();
                update();
                return;
            }
            record_replay_input(0U, player_one_sequence, player_one_buttons);

            if (cpu_opponent_) {
                PotrebyHyrAiDecision decision{};
                const uint64_t player_two_sequence = input_sequences_[1]++;
                const PotrebyHyrAiStatus ai_status = potreby_hyr_ai_submit(
                    &match_, &cpu_agent_, player_two_sequence, &decision);
                if (ai_status != POTREBY_HYR_AI_OK) {
                    error_ = QString::fromLatin1(potreby_hyr_ai_status_name(ai_status));
                    timer_.stop();
                    update();
                    return;
                }
                record_replay_input(1U, player_two_sequence, decision.buttons);
            } else {
                const uint64_t player_two_sequence = input_sequences_[1]++;
                const uint16_t player_two_buttons = button_mask(pressed_keys_, 1U);
                const PotrebyStatus player_two_status = potreby_match_submit_input(
                    &match_, 1U, player_two_sequence, player_two_buttons);
                if (player_two_status != POTREBY_OK) {
                    error_ = QString::fromLatin1(potreby_status_name(player_two_status));
                    timer_.stop();
                    update();
                    return;
                }
                record_replay_input(1U, player_two_sequence, player_two_buttons);
            }

            const PotrebyStatus step_status = potreby_match_step(&match_);
            if (step_status != POTREBY_OK) {
                if (step_status != POTREBY_MATCH_FINISHED) {
                    error_ = QString::fromLatin1(potreby_status_name(step_status));
                }
                timer_.stop();
                if (match_.state != POTREBY_ROUND_FIGHTING) screen_ = FrontendScreen::Results;
                break;
            }
            if (match_.state != POTREBY_ROUND_FIGHTING) {
                timer_.stop();
                screen_ = FrontendScreen::Results;
                paused_ = false;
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
                &cpu_agent_, 1U, cpu_style_);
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
            round_duration_seconds_,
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
                &cpu_agent_, 1U, cpu_style_);
            if (ai_status != POTREBY_HYR_AI_OK) {
                error_ = QString::fromLatin1(potreby_hyr_ai_status_name(ai_status));
                timer_.stop();
                update();
                return;
            }
        }
        error_.clear();
        paused_ = false;
        selecting_ = false;
        replay_loaded_ = false;
        replay_playing_ = false;
        screen_ = FrontendScreen::Match;
        initialize_replay_recording();
        if (!sync_hyr_world()) return;
        last_ns_ = clock_.nsecsElapsed();
        timer_.start(16);
        update();
    }

    PotrebyAudioOutput audio_output_;
    PotrebyMatch match_{};
    PotrebyHyrEngine hyr_engine_{};
    PotrebyHyrEngineReport hyr_report_{};
    PotrebyHyrAiAgent cpu_agent_{};
    std::array<QSoundEffect, POTREBY_ROSTER_COUNT> voice_effects_{};
    QHash<QString, QJsonObject> martial_profiles_;
    QHash<QString, QJsonObject> visual_identities_;
    std::array<int, POTREBY_FIGHTER_COUNT> selected_fighters_{{0, 1}};
    std::array<bool, POTREBY_FIGHTER_COUNT> selection_locked_{{false, false}};
    FrontendScreen screen_ = FrontendScreen::MainMenu;
    FrontendScreen settings_return_screen_ = FrontendScreen::MainMenu;
    FrontendScreen replay_return_screen_ = FrontendScreen::MainMenu;
    uint8_t selection_player_ = 0U;
    int menu_index_ = 0;
    int pause_menu_index_ = 0;
    int settings_category_ = 0;
    int settings_focus_ = 0;
    int selected_replay_ = 0;
    uint16_t round_duration_seconds_ = POTREBY_DEFAULT_ROUND_SECONDS;
    PotrebyHyrAiStyle cpu_style_ = POTREBY_HYR_AI_STYLE_DUELIST;
    QFileInfoList replay_files_;
    QString replay_file_name_;
    QString recording_note_;
    QString notice_;
    QString error_;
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
};

} // namespace

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    application.setOrganizationName(QStringLiteral("DAK"));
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

    game.resize(1360, 850);
    if (game.start_fullscreen()) game.showFullScreen();
    else game.show();
    game.setFocus();
    return application.exec();
}
