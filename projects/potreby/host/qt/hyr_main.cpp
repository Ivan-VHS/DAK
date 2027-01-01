#include "potreby/combat.h"
#include "potreby/hyr_engine.h"
#include "potreby/hyr_ai.h"
#include "potreby_audio_system.h"
#include "potreby/replay.h"
#include "potreby/tactical_cells.h"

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

enum class FrontendScreen { MainMenu, CharacterSelect, TacticalPlan, Settings, ReplayTheater, ReplayViewer, Match, PauseMenu, Results };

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
        if (keys.contains(Qt::Key_W)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_JUMP);
    } else {
        if (keys.contains(Qt::Key_Left)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_LEFT);
        if (keys.contains(Qt::Key_Right)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_RIGHT);
        if (keys.contains(Qt::Key_J)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_LIGHT);
        if (keys.contains(Qt::Key_K)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_HEAVY);
        if (keys.contains(Qt::Key_L)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_SPECIAL);
        if (keys.contains(Qt::Key_Down)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_GUARD);
        if (keys.contains(Qt::Key_Up)) mask = static_cast<uint16_t>(mask | POTREBY_BUTTON_JUMP);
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
        if (start_timer) {
            QString audio_error;
            if (audio_.initialize(&audio_error)) {
                audio_.setMasterVolume(master_volume_);
                audio_.playMenuMusic();
            } else {
                show_notice(QStringLiteral("Audio unavailable: %1").arg(audio_error));
            }
        }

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
        switch (screen_) {
        case FrontendScreen::MainMenu: paint_main_menu(painter); break;
        case FrontendScreen::CharacterSelect: paint_roster_select(painter); break;
        case FrontendScreen::TacticalPlan: paint_tactical_plan(painter); break;
        case FrontendScreen::Settings: paint_settings(painter); break;
        case FrontendScreen::ReplayTheater: paint_replay_theater(painter); break;
        case FrontendScreen::ReplayViewer: paint_replay_viewer(painter); break;
        case FrontendScreen::Match: paint_match_screen(painter); break;
        case FrontendScreen::PauseMenu: paint_pause_menu(painter); break;
        case FrontendScreen::Results: paint_result_screen(painter); break;
        }
        paint_notice(painter);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->isAutoRepeat()) { event->accept(); return; }
        const int key = event->key();
        switch (screen_) {
        case FrontendScreen::MainMenu:
            if (key == Qt::Key_Up || key == Qt::Key_W) menu_index_ = (menu_index_ + 6) % 7;
            else if (key == Qt::Key_Down || key == Qt::Key_S) menu_index_ = (menu_index_ + 1) % 7;
            else if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) activate_main_menu_item();
            else if (key == Qt::Key_Escape) close();
            break;
        case FrontendScreen::CharacterSelect:
            if (key == Qt::Key_C) {
                cpu_opponent_ = !cpu_opponent_;
                audio_.playSfx(QStringLiteral("ui_select"));
            } else if (key == Qt::Key_Tab) {
                audio_.playSfx(QStringLiteral("ui_move"));
                const uint8_t next = static_cast<uint8_t>(1U - selection_player_);
                if (!selection_locked_[next]) selection_player_ = next;
            } else if (key == Qt::Key_A || key == Qt::Key_Left) cycle_selected_fighter(-1);
            else if (key == Qt::Key_D || key == Qt::Key_Right) cycle_selected_fighter(1);
            else if (key == Qt::Key_W || key == Qt::Key_Up) cycle_selected_fighter(-5);
            else if (key == Qt::Key_S || key == Qt::Key_Down) cycle_selected_fighter(5);
            else if (key == Qt::Key_Return || key == Qt::Key_Enter) confirm_selected_fighter();
            else if (key == Qt::Key_Escape) {
                audio_.playSfx(QStringLiteral("ui_back"));
                audio_.playMenuMusic();
                selecting_ = true; screen_ = FrontendScreen::MainMenu;
                selection_player_ = 0U; selection_locked_ = {{false, false}}; timer_.stop();
            }
            break;
        case FrontendScreen::TacticalPlan:
            handle_tactical_plan_key(key);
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
            break;
        case FrontendScreen::Match:
            if (key == Qt::Key_F2) {
                audio_.setEnabled(!audio_.isEnabled());
            } else if (key == Qt::Key_P || key == Qt::Key_Escape) {
                audio_.playSfx(QStringLiteral("sfx_pause"));
                audio_.setPaused(true);
                paused_ = true; screen_ = FrontendScreen::PauseMenu; pause_menu_index_ = 0; timer_.stop();
            } else if (key == Qt::Key_R) reset_match();
            else if (key == Qt::Key_C) toggle_cpu_opponent();
            else if (key == Qt::Key_F11) toggle_fullscreen();
            else pressed_keys_.insert(key);
            break;
        case FrontendScreen::PauseMenu:
            if (key == Qt::Key_Escape || key == Qt::Key_P) resume_match();
            else if (key == Qt::Key_Up || key == Qt::Key_W) pause_menu_index_ = (pause_menu_index_ + 5) % 6;
            else if (key == Qt::Key_Down || key == Qt::Key_S) pause_menu_index_ = (pause_menu_index_ + 1) % 6;
            else if (key == Qt::Key_Return || key == Qt::Key_Enter) activate_pause_menu_item();
            break;
        case FrontendScreen::Results:
            if (key == Qt::Key_S) save_current_replay();
            else if (key == Qt::Key_E) open_replay_theater(FrontendScreen::Results);
            else if (key == Qt::Key_Return || key == Qt::Key_Enter) continue_after_result();
            else if (key == Qt::Key_Escape) { timer_.stop(); tactical_mode_ = false; tactical_director_ready_ = false; screen_ = FrontendScreen::MainMenu; }
            break;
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
            if (point.x() < width() * 5 / 12 && point.y() >= top && point.y() < top + 7 * 58) {
                menu_index_ = qBound(0, (point.y() - top) / 58, 6);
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
        } else if (screen_ == FrontendScreen::TacticalPlan) {
            const int row_left = 36;
            const int card_top = 250;
            const int gap = 10;
            const int card_width = (width() - 72 - 7 * gap) / 8;
            if (point.y() >= card_top && point.y() <= card_top + 180 && point.x() >= row_left) {
                const int index = (point.x() - row_left) / (card_width + gap);
                if (index >= 0 && index < static_cast<int>(POTREBY_TACTICAL_CELL_COUNT)) {
                    tactical_cell_index_ = index;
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

    QString replay_directory() const
    {
        return QDir::cleanPath(QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation) + QStringLiteral("/replays"));
    }

    void refresh_replay_files()
    {
        QDir directory(replay_directory());
        if (!directory.exists()) directory.mkpath(QStringLiteral("."));
        replay_files_ = directory.entryInfoList(
            QStringList() << QStringLiteral("*.rpl"), QDir::Files, QDir::Time);
        if (replay_files_.isEmpty()) selected_replay_ = 0;
        else selected_replay_ = qBound(0, selected_replay_,
            static_cast<int>(replay_files_.size()) - 1);
    }

    void show_notice(const QString &message)
    {
        notice_ = message;
        update();
    }

    QString cpu_style_name() const
    {
        switch (cpu_style_) {
        case POTREBY_HYR_AI_STYLE_AGGRESSOR: return QStringLiteral("AGGRESSOR");
        case POTREBY_HYR_AI_STYLE_DUELIST: return QStringLiteral("DUELIST");
        case POTREBY_HYR_AI_STYLE_BREAKER: return QStringLiteral("BREAKER");
        default: return QStringLiteral("DUELIST");
        }
    }

    void toggle_fullscreen()
    {
        full_screen_ = !full_screen_;
        if (full_screen_) showFullScreen();
        else showNormal();
        save_settings();
        show_notice(full_screen_ ? QStringLiteral("Fullscreen enabled.")
                                 : QStringLiteral("Windowed mode enabled."));
    }

    void adjust_setting(int direction)
    {
        if (settings_category_ == 0) {
            toggle_fullscreen();
            return;
        }
        if (settings_category_ == 1) {
            master_volume_ = qBound(0, master_volume_ + direction * 5, 100);
            audio_.setMasterVolume(master_volume_);
            show_notice(QStringLiteral("Fighter voice volume: %1%.").arg(master_volume_));
        } else if (settings_category_ == 2) {
            show_notice(QStringLiteral("The current keyboard map is fixed; key remapping is not exposed in this build."));
        } else if (settings_category_ == 3) {
            if (settings_focus_ == 0) {
                const int next = (static_cast<int>(cpu_style_) + (direction > 0 ? 1 : 2)) % 3;
                cpu_style_ = static_cast<PotrebyHyrAiStyle>(next);
                show_notice(QStringLiteral("CPU style set to %1.").arg(cpu_style_name()));
            } else {
                const std::array<int, 4> durations{{30, 60, 99, 180}};
                int current = 0;
                for (size_t index = 0U; index < durations.size(); ++index) {
                    if (durations[index] == round_duration_seconds_) current = static_cast<int>(index);
                }
                current = (current + (direction > 0 ? 1 : 3)) % 4;
                round_duration_seconds_ = static_cast<uint16_t>(durations[static_cast<size_t>(current)]);
                show_notice(QStringLiteral("Round timer set to %1 seconds.").arg(round_duration_seconds_));
            }
        } else {
            high_contrast_ = !high_contrast_;
            show_notice(high_contrast_ ? QStringLiteral("High contrast enabled.")
                                       : QStringLiteral("High contrast disabled."));
        }
        save_settings();
    }

    void activate_main_menu_item()
    {
        switch (menu_index_) {
        case 0: begin_character_select(true); break;
        case 1: begin_character_select(false); break;
        case 2: begin_character_select(true, true); break;
        case 3: begin_character_select(false, true); break;
        case 4: open_replay_theater(FrontendScreen::MainMenu); break;
        case 5:
            settings_return_screen_ = FrontendScreen::MainMenu;
            settings_category_ = 0;
            settings_focus_ = 0;
            screen_ = FrontendScreen::Settings;
            break;
        default: close(); break;
        }
        update();
    }

    void begin_character_select(bool cpu_opponent, bool tactical_mode = false)
    {
        const bool adjusted_tactical_timer = tactical_mode && round_duration_seconds_ < 40U;
        if (adjusted_tactical_timer) round_duration_seconds_ = 60U;
        timer_.stop();
        cpu_opponent_ = cpu_opponent;
        tactical_mode_ = tactical_mode;
        tactical_director_ready_ = false;
        selecting_ = true;
        screen_ = FrontendScreen::CharacterSelect;
        selection_player_ = 0U;
        selection_locked_ = {{false, false}};
        selected_fighters_ = {{0, 1}};
        pressed_keys_.clear();
        paused_ = false;
        show_notice(tactical_mode_
            ? (cpu_opponent_
                ? QStringLiteral("TACTICAL CELL COMBAT / choose your fighter; then fill eight action cells.")
                : QStringLiteral("TACTICAL CELL COMBAT / choose both fighters; then both players fill eight cells."))
            : (cpu_opponent_
                ? QStringLiteral("QUICK DUEL / choose your fighter and the CPU opponent.")
                : QStringLiteral("LOCAL VERSUS / choose one fighter for each player.")));
        if (adjusted_tactical_timer) {
            show_notice(QStringLiteral("Tactical Cell Combat needs at least 40 seconds; round timer adjusted to 60 seconds."));
        }
    }

    void open_replay_theater(FrontendScreen return_screen)
    {
        replay_return_screen_ = return_screen;
        refresh_replay_files();
        screen_ = FrontendScreen::ReplayTheater;
        timer_.stop();
        replay_playing_ = false;
    }

    void resume_match()
    {
        paused_ = false;
        audio_.setPaused(false);
        audio_.playSfx(QStringLiteral("sfx_resume"));
        screen_ = FrontendScreen::Match;
        last_ns_ = clock_.nsecsElapsed();
        timer_.start(16);
        pressed_keys_.clear();
    }

    void activate_pause_menu_item()
    {
        switch (pause_menu_index_) {
        case 0: resume_match(); break;
        case 1: save_current_replay(); break;
        case 2: reset_match(); break;
        case 3:
            settings_return_screen_ = FrontendScreen::PauseMenu;
            settings_category_ = 0;
            settings_focus_ = 0;
            screen_ = FrontendScreen::Settings;
            break;
        case 4: open_replay_theater(FrontendScreen::PauseMenu); break;
        default:
            timer_.stop();
            paused_ = false;
            selecting_ = true;
            tactical_mode_ = false;
            tactical_director_ready_ = false;
            screen_ = FrontendScreen::MainMenu;
            audio_.setPaused(false);
            audio_.playMenuMusic();
            break;
        }
    }

    void continue_after_result()
    {
        if (match_.state == POTREBY_ROUND_OVER) {
            const PotrebyStatus status = potreby_match_next_round(&match_);
            if (status != POTREBY_OK) {
                show_notice(QStringLiteral("Could not advance round: %1")
                    .arg(QString::fromLatin1(potreby_status_name(status))));
                return;
            }
            if (tactical_mode_) {
                const PotrebyTacticalStatus tactical_status = potreby_tactical_director_init(
                    &tactical_director_, &match_, tactical_plans_.data(),
                    UINT64_C(0x544143544943414C) + match_.round_index + world_serial_);
                if (tactical_status != POTREBY_TACTICAL_OK) {
                    error_ = QString::fromLatin1(potreby_tactical_status_name(tactical_status));
                    return;
                }
                tactical_director_ready_ = true;
                for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
                    input_sequences_[index] = match_.fighters[index].last_input_sequence + 1U;
                }
            }
            if (replay_recording_) {
                const PotrebyReplayStatus replay_status =
                    potreby_replay_record_round_transition(&replay_, &match_);
                if (replay_status != POTREBY_REPLAY_OK) {
                    replay_recording_ = false;
                    recording_note_ = QStringLiteral("Replay recording stopped: %1")
                        .arg(QString::fromLatin1(potreby_replay_status_name(replay_status)));
                }
            }
            const PotrebyHyrEngineStatus engine_status =
                potreby_hyr_engine_init(&hyr_engine_, next_world_id());
            if (engine_status != POTREBY_HYR_ENGINE_OK) {
                error_ = QString::fromLatin1(potreby_hyr_engine_status_name(engine_status));
                return;
            }
            if (cpu_opponent_) {
                const PotrebyHyrAiStatus ai_status =
                    potreby_hyr_ai_init(&cpu_agent_, 1U, cpu_style_);
                if (ai_status != POTREBY_HYR_AI_OK) {
                    error_ = QString::fromLatin1(potreby_hyr_ai_status_name(ai_status));
                    return;
                }
            }
            if (!sync_hyr_world()) return;
            audio_.playRoundStart();
            audio_.setPaused(false);
            screen_ = FrontendScreen::Match;
            paused_ = false;
            last_ns_ = clock_.nsecsElapsed();
            timer_.start(16);
        } else {
            reset_match();
        }
        update();
    }

    void initialize_replay_recording()
    {
        replay_recording_ = false;
        replay_.events = nullptr;
        replay_.event_count = 0U;
        recording_note_ = QStringLiteral("Replay v1 recording currently supports Ivan vs Mora only.");
        if (replay_event_storage_.size() < 131072U) replay_event_storage_.resize(131072U);
        const PotrebyReplayStatus status = potreby_replay_init(
            &replay_, replay_event_storage_.data(),
            static_cast<uint32_t>(replay_event_storage_.size()), &match_);
        if (status == POTREBY_REPLAY_OK) {
            replay_recording_ = true;
            recording_note_ = QStringLiteral("CURRENT MATCH RECORDING: READY");
        }
    }

    void record_replay_input(uint8_t player, uint64_t sequence, uint16_t buttons)
    {
        if (!replay_recording_) return;
        const PotrebyReplayStatus status =
            potreby_replay_record_input(&replay_, player, sequence, buttons);
        if (status != POTREBY_REPLAY_OK) {
            replay_recording_ = false;
            recording_note_ = QStringLiteral("Replay recording stopped: %1")
                .arg(QString::fromLatin1(potreby_replay_status_name(status)));
        }
    }

    void record_replay_step()
    {
        if (!replay_recording_) return;
        const PotrebyReplayStatus status = potreby_replay_record_step(&replay_, &match_);
        if (status != POTREBY_REPLAY_OK) {
            replay_recording_ = false;
            recording_note_ = QStringLiteral("Replay recording stopped: %1")
                .arg(QString::fromLatin1(potreby_replay_status_name(status)));
        }
    }

    void save_current_replay()
    {
        if (!replay_recording_ || replay_.event_count == 0U) {
            show_notice(recording_note_.isEmpty()
                ? QStringLiteral("No compatible replay data is available for this match.")
                : recording_note_);
            return;
        }
        const size_t encoded_size = potreby_replay_encoded_size(&replay_);
        if (encoded_size == 0U || encoded_size > 8U * 1024U * 1024U) {
            show_notice(QStringLiteral("Replay could not be encoded: invalid replay size."));
            return;
        }
        QByteArray encoded;
        encoded.resize(static_cast<qsizetype>(encoded_size));
        size_t bytes_written = 0U;
        const PotrebyReplayStatus status = potreby_replay_encode(
            &replay_, reinterpret_cast<uint8_t *>(encoded.data()),
            encoded_size, &bytes_written);
        if (status != POTREBY_REPLAY_OK || bytes_written != encoded_size) {
            show_notice(QStringLiteral("Replay export failed: %1")
                .arg(QString::fromLatin1(potreby_replay_status_name(status))));
            return;
        }
        QDir directory(replay_directory());
        if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
            show_notice(QStringLiteral("Could not create the Potreby replay folder."));
            return;
        }
        const QString first_id = QString::fromLatin1(replay_.fighter_ids[0]);
        const QString second_id = QString::fromLatin1(replay_.fighter_ids[1]);
        const QString file_name = QDateTime::currentDateTime().toString(
            QStringLiteral("yyyyMMdd-HHmmss-zzz")) + QStringLiteral("_") +
            first_id + QStringLiteral("_vs_") + second_id + QStringLiteral(".rpl");
        QSaveFile file(directory.filePath(file_name));
        if (!file.open(QIODevice::WriteOnly) ||
            file.write(encoded.constData(), static_cast<qint64>(bytes_written)) !=
                static_cast<qint64>(bytes_written) || !file.commit()) {
            show_notice(QStringLiteral("Could not save replay: %1").arg(file.errorString()));
            return;
        }
        refresh_replay_files();
        show_notice(QStringLiteral("Replay saved: %1").arg(file_name));
    }

    bool copy_replay_file(const QString &source_path, const QString &destination_path)
    {
        QFile source(source_path);
        if (!source.open(QIODevice::ReadOnly)) {
            show_notice(QStringLiteral("Cannot read replay file: %1").arg(source.errorString()));
            return false;
        }
        QSaveFile destination(destination_path);
        if (!destination.open(QIODevice::WriteOnly)) {
            show_notice(QStringLiteral("Cannot create replay file: %1").arg(destination.errorString()));
            return false;
        }
        while (!source.atEnd()) {
            const QByteArray chunk = source.read(64 * 1024);
            if (chunk.isEmpty() && source.error() != QFile::NoError) {
                destination.cancelWriting();
                show_notice(QStringLiteral("Replay import/export read failed."));
                return false;
            }
            if (destination.write(chunk) != chunk.size()) {
                destination.cancelWriting();
                show_notice(QStringLiteral("Replay import/export write failed."));
                return false;
            }
        }
        if (!destination.commit()) {
            show_notice(QStringLiteral("Replay import/export could not be committed."));
            return false;
        }
        return true;
    }

    void import_replay()
    {
        const QString source = QFileDialog::getOpenFileName(
            this, QStringLiteral("Import Potreby replay"), QString(),
            QStringLiteral("Potreby replay (*.rpl)"));
        if (source.isEmpty()) return;
        QDir directory(replay_directory());
        if (!directory.exists()) directory.mkpath(QStringLiteral("."));
        QString file_name = QFileInfo(source).fileName();
        QString destination = directory.filePath(file_name);
        if (QFileInfo::exists(destination)) {
            file_name = QFileInfo(source).completeBaseName() + QStringLiteral("_") +
                QDateTime::currentDateTime().toString(QStringLiteral("hhmmss")) +
                QStringLiteral(".rpl");
            destination = directory.filePath(file_name);
        }
        if (copy_replay_file(source, destination)) {
            refresh_replay_files();
            show_notice(QStringLiteral("Replay imported: %1").arg(file_name));
        }
    }

    void export_selected_replay()
    {
        refresh_replay_files();
        if (replay_files_.isEmpty() || selected_replay_ < 0 ||
            selected_replay_ >= replay_files_.size()) {
            show_notice(QStringLiteral("Select a replay before exporting."));
            return;
        }
        const QFileInfo info = replay_files_[selected_replay_];
        const QString destination = QFileDialog::getSaveFileName(
            this, QStringLiteral("Export Potreby replay"),
            info.fileName(), QStringLiteral("Potreby replay (*.rpl)"));
        if (destination.isEmpty()) return;
        if (copy_replay_file(info.filePath(), destination)) show_notice(QStringLiteral("Replay exported."));
    }

    void delete_selected_replay()
    {
        refresh_replay_files();
        if (replay_files_.isEmpty() || selected_replay_ < 0 ||
            selected_replay_ >= replay_files_.size()) {
            show_notice(QStringLiteral("Select a replay before deleting."));
            return;
        }
        const QFileInfo info = replay_files_[selected_replay_];
        const auto choice = QMessageBox::question(
            this, QStringLiteral("Delete replay"),
            QStringLiteral("Permanently delete %1?").arg(info.fileName()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (choice != QMessageBox::Yes) return;
        if (!QFile::remove(info.filePath())) {
            show_notice(QStringLiteral("Replay file could not be deleted."));
            return;
        }
        refresh_replay_files();
        show_notice(QStringLiteral("Replay deleted."));
    }

    void load_selected_replay()
    {
        refresh_replay_files();
        if (replay_files_.isEmpty() || selected_replay_ < 0 ||
            selected_replay_ >= replay_files_.size()) {
            show_notice(QStringLiteral("There is no replay to play."));
            return;
        }
        const QFileInfo info = replay_files_[selected_replay_];
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly)) {
            show_notice(QStringLiteral("Cannot open replay: %1").arg(file.errorString()));
            return;
        }
        if (file.size() < static_cast<qint64>(POTREBY_REPLAY_HEADER_BYTES + POTREBY_REPLAY_TRAILER_BYTES) ||
            file.size() > 8 * 1024 * 1024) {
            show_notice(QStringLiteral("Replay file size is invalid or exceeds the safe limit."));
            return;
        }
        const QByteArray bytes = file.readAll();
        const size_t payload = static_cast<size_t>(bytes.size()) -
            POTREBY_REPLAY_HEADER_BYTES - POTREBY_REPLAY_TRAILER_BYTES;
        if (payload % POTREBY_REPLAY_EVENT_BYTES != 0U) {
            show_notice(QStringLiteral("Replay file has an invalid event section."));
            return;
        }
        const size_t event_capacity = payload / POTREBY_REPLAY_EVENT_BYTES;
        replay_event_storage_.assign(std::max<size_t>(1U, event_capacity), PotrebyReplayEvent{});
        const PotrebyReplayStatus decode_status = potreby_replay_decode(
            reinterpret_cast<const uint8_t *>(bytes.constData()),
            static_cast<size_t>(bytes.size()), &replay_, replay_event_storage_.data(),
            static_cast<uint32_t>(replay_event_storage_.size()));
        if (decode_status != POTREBY_REPLAY_OK) {
            show_notice(QStringLiteral("Replay rejected: %1")
                .arg(QString::fromLatin1(potreby_replay_status_name(decode_status))));
            return;
        }
        const PotrebyReplayStatus playback_status =
            potreby_replay_playback_start(&replay_, &match_, &replay_playback_);
        if (playback_status != POTREBY_REPLAY_OK) {
            show_notice(QStringLiteral("Replay cannot start: %1")
                .arg(QString::fromLatin1(potreby_replay_status_name(playback_status))));
            return;
        }
        const PotrebyHyrEngineStatus engine_status =
            potreby_hyr_engine_init(&hyr_engine_, next_world_id());
        if (engine_status != POTREBY_HYR_ENGINE_OK) {
            show_notice(QStringLiteral("Replay renderer could not start."));
            return;
        }
        if (!sync_hyr_world()) return;
        replay_file_name_ = info.fileName();
        replay_recording_ = false;
        replay_playing_ = true;
        replay_loaded_ = true;
        selecting_ = false;
        paused_ = false;
        screen_ = FrontendScreen::ReplayViewer;
        last_ns_ = clock_.nsecsElapsed();
        timer_.start(16);
        show_notice(QStringLiteral("Replay loaded. SPACE pauses playback; RIGHT advances one simulation step."));
    }

    void advance_replay()
    {
        if (!replay_loaded_ || !replay_playing_) {
            timer_.stop();
            return;
        }
        const uint64_t before_step = match_.step_index;
        for (uint32_t count = 0U; count < 8U && match_.step_index == before_step; ++count) {
            const PotrebyReplayStatus status =
                potreby_replay_playback_step(&replay_, &replay_playback_, &match_);
            if (status == POTREBY_REPLAY_COMPLETE) {
                replay_playing_ = false;
                timer_.stop();
                show_notice(QStringLiteral("Replay playback complete."));
                return;
            }
            if (status != POTREBY_REPLAY_OK) {
                replay_playing_ = false;
                timer_.stop();
                show_notice(QStringLiteral("Replay stopped: %1")
                    .arg(QString::fromLatin1(potreby_replay_status_name(status))));
                return;
            }
        }
        if (match_.step_index != before_step) {
            if (!sync_hyr_world()) {
                replay_playing_ = false;
                timer_.stop();
                return;
            }
            update();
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
        painter.drawText(left, 278, QStringLiteral("15 FIGHTERS   /   2 PLAYER SLOTS   /   DETERMINISTIC COMBAT"));

        const QStringList menu_items{
            QStringLiteral("QUICK DUEL"),
            QStringLiteral("LOCAL VERSUS"),
            QStringLiteral("TACTICAL VS CPU"),
            QStringLiteral("TACTICAL LOCAL VERSUS"),
            QStringLiteral("REPLAY THEATER"),
            QStringLiteral("SETTINGS"),
            QStringLiteral("EXIT GAME")
        };
        const int menu_top = height() / 2 - 42;
        for (int index = 0; index < menu_items.size(); ++index) {
            const QRect item(left, menu_top + index * 58, qMin(430, width() * 2 / 5), 48);
            const bool active = index == menu_index_;
            painter.fillRect(item, active ? QColor(QStringLiteral("#2A291B"))
                                          : QColor(QStringLiteral("#171714")));
            painter.setPen(QPen(active ? QColor(QStringLiteral("#F2E52E"))
                                       : QColor(QStringLiteral("#35352D")),
                                active ? 2.0 : 1.0));
            painter.drawRect(item);
            painter.setPen(active ? QColor(QStringLiteral("#F2E52E"))
                                  : QColor(QStringLiteral("#E7E5DA")));
            QFont item_font = painter.font();
            item_font.setPointSize(12);
            item_font.setBold(true);
            item_font.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
            painter.setFont(item_font);
            painter.drawText(item.adjusted(18, 0, -14, 0),
                Qt::AlignVCenter | Qt::AlignLeft, menu_items[index]);
            painter.setPen(active ? QColor(QStringLiteral("#F2E52E"))
                                  : QColor(QStringLiteral("#77766D")));
            painter.drawText(item.adjusted(0, 0, -17, 0),
                Qt::AlignVCenter | Qt::AlignRight, QStringLiteral("↗"));
        }

        const QRect hero(width() * 55 / 100, 102, width() * 41 / 100, height() - 170);
        painter.fillRect(hero, QColor(QStringLiteral("#191915")));
        painter.setPen(QPen(QColor(QStringLiteral("#565440")), 1.0));
        painter.drawRect(hero);
        if (render_hyr_surface()) {
            const QRectF stage(hero.x() + 12, hero.y() + 12, hero.width() - 24, hero.height() - 24);
            painter.drawImage(stage, stage_image_);
        }
        painter.fillRect(QRect(hero.x() + 14, hero.bottom() - 76, hero.width() - 28, 62),
            QColor(8, 8, 7, 215));
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont hero_font = painter.font();
        hero_font.setPointSize(12);
        hero_font.setBold(true);
        hero_font.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
        painter.setFont(hero_font);
        painter.drawText(QRect(hero.x() + 28, hero.bottom() - 68, hero.width() - 56, 24),
            Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("READY FOR THE NEXT ROUND"));
        painter.setPen(QColor(QStringLiteral("#F2F0E6")));
        QFont hero_sub = painter.font();
        hero_sub.setPointSize(9);
        hero_sub.setBold(false);
        painter.setFont(hero_sub);
        painter.drawText(QRect(hero.x() + 28, hero.bottom() - 42, hero.width() - 56, 20),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("%1  VS  %2").arg(
                QString::fromUtf8(potreby_fighter_at(
                    static_cast<size_t>(selected_fighters_[0]))->display_name),
                QString::fromUtf8(potreby_fighter_at(
                    static_cast<size_t>(selected_fighters_[1]))->display_name)));

        painter.setPen(QColor(QStringLiteral("#79786E")));
        painter.drawText(QRect(48, height() - 46, width() - 96, 22),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("↑ / ↓  NAVIGATE     ENTER  CONFIRM"));
        painter.drawText(QRect(48, height() - 46, width() - 96, 22),
            Qt::AlignRight | Qt::AlignVCenter,
            QStringLiteral("ARCADE FRONT END  /  0.5"));
    }

    void paint_roster_select(QPainter &painter)
    {
        paint_background(painter, QStringLiteral("Character select"));
        const int active_index = selected_fighters_[selection_player_];
        const PotrebyFighterDefinition *active =
            potreby_fighter_at(static_cast<size_t>(active_index));
        const QColor accent = active != nullptr
            ? QColor::fromRgba(active->accent_argb) : QColor(QStringLiteral("#F2E52E"));

        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont title = painter.font();
        title.setPointSize(29);
        title.setBold(true);
        title.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
        painter.setFont(title);
        painter.drawText(QRect(34, 48, width() - 68, 44),
            Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("CHOOSE YOUR FIGHTER"));

        QFont sub = painter.font();
        sub.setPointSize(9);
        sub.setBold(false);
        painter.setFont(sub);
        painter.setPen(QColor(QStringLiteral("#A5A397")));
        painter.drawText(QRect(36, 96, width() - 72, 24),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("%1 PICK   ·   P2: %2   ·   TAB TO SWITCH PLAYER")
                .arg(selection_player_ == 0U ? QStringLiteral("PLAYER 1") : QStringLiteral("PLAYER 2"),
                     cpu_opponent_ ? QStringLiteral("CPU OPPONENT") : QStringLiteral("LOCAL HUMAN")));

        const int margin = 34;
        const int gap = 9;
        const int detail_width = qBound(235, width() / 4, 310);
        const int grid_x = margin + detail_width + 22;
        const int grid_width = width() - grid_x - margin;
        const int card_width = (grid_width - gap * 4) / 5;
        const int card_height = qBound(104, (height() - 252) / 3, 134);
        const int grid_top = 142;

        painter.fillRect(QRect(margin, grid_top, detail_width, card_height * 3 + gap * 2),
            QColor(QStringLiteral("#171714")));
        painter.setPen(QPen(accent, 2.0));
        painter.drawRect(QRect(margin, grid_top, detail_width, card_height * 3 + gap * 2));

        painter.fillRect(QRect(margin + 14, grid_top + 14, detail_width - 28, 7), accent);
        QFont number = painter.font();
        number.setPointSize(58);
        number.setBold(true);
        painter.setFont(number);
        painter.setPen(accent);
        painter.drawText(QRect(margin + 18, grid_top + 30, detail_width - 36, 74),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("%1").arg(active_index + 1, 2, 10, QLatin1Char('0')));

        if (active != nullptr) {
            QFont fighter_name = painter.font();
            fighter_name.setPointSize(25);
            fighter_name.setBold(true);
            fighter_name.setLetterSpacing(QFont::AbsoluteSpacing, 0.5);
            painter.setFont(fighter_name);
            painter.setPen(QColor(QStringLiteral("#F2F0E6")));
            painter.drawText(QRect(margin + 18, grid_top + 126, detail_width - 36, 66),
                Qt::AlignLeft | Qt::AlignVCenter,
                QString::fromUtf8(active->display_name).toUpper());

            QFont detail = painter.font();
            detail.setPointSize(9);
            detail.setBold(false);
            painter.setFont(detail);
            painter.setPen(QColor(QStringLiteral("#A5A397")));
            painter.drawText(QRect(margin + 18, grid_top + 198, detail_width - 36, 28),
                Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("FIGHTER ID  /  %1").arg(QString::fromLatin1(active->id).toUpper()));
            painter.drawText(QRect(margin + 18, grid_top + 234, detail_width - 36, 22),
                Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("HEALTH     %1").arg(active->max_health));
            painter.drawText(QRect(margin + 18, grid_top + 258, detail_width - 36, 22),
                Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("WALK SPEED %1").arg(active->walk_speed_px_per_frame));
        }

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

    void paint_tactical_plan(QPainter &painter)
    {
        paint_background(painter, QStringLiteral("Tactical cell combat"));
        const QRect panel(28, 56, width() - 56, height() - 94);
        painter.fillRect(panel, QColor(QStringLiteral("#141411")));
        painter.setPen(QPen(QColor(QStringLiteral("#3D3B2C")), 1.0));
        painter.drawRect(panel);

        QFont title = painter.font();
        title.setPointSize(27);
        title.setBold(true);
        title.setLetterSpacing(QFont::AbsoluteSpacing, 0.8);
        painter.setFont(title);
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        painter.drawText(QRect(52, 82, width() - 104, 46),
            Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("TACTICAL CELL PLAN"));

        QFont subtitle = painter.font();
        subtitle.setPointSize(10);
        subtitle.setBold(false);
        painter.setFont(subtitle);
        painter.setPen(QColor(QStringLiteral("#B4B1A4")));
        painter.drawText(QRect(54, 132, width() - 108, 28),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("PLAYER %1  /  SELECT EIGHT ACTION CELLS")
                .arg(static_cast<int>(tactical_plan_player_) + 1));

        const int left = 36;
        const int top = 215;
        const int gap = 10;
        const int card_width = (width() - 72 - 7 * gap) / 8;
        const int card_height = 186;
        const PotrebyTacticalPlan &plan = tactical_plans_[tactical_plan_player_];
        for (int index = 0; index < static_cast<int>(POTREBY_TACTICAL_CELL_COUNT); ++index) {
            const QRect card(left + index * (card_width + gap), top, card_width, card_height);
            const uint8_t action = plan.actions[static_cast<size_t>(index)];
            const bool active = index == tactical_cell_index_;
            QColor accent(QStringLiteral("#77766D"));
            QString action_name = QStringLiteral("EMPTY");
            QString action_hint = QStringLiteral("SELECT");
            if (action == POTREBY_TACTICAL_HAND) {
                accent = QColor(QStringLiteral("#C9B98A"));
                action_name = QStringLiteral("HAND");
                action_hint = QStringLiteral("SHORT RANGE");
            } else if (action == POTREBY_TACTICAL_LEG) {
                accent = QColor(QStringLiteral("#8FA8B2"));
                action_name = QStringLiteral("LEG");
                action_hint = QStringLiteral("LONG RANGE");
            } else if (action == POTREBY_TACTICAL_DEFEND) {
                accent = QColor(QStringLiteral("#8FA28A"));
                action_name = QStringLiteral("DEFEND");
                action_hint = QStringLiteral("GUARD / EVADE");
            }
            painter.fillRect(card, active ? QColor(QStringLiteral("#242319"))
                                          : QColor(QStringLiteral("#1B1B17")));
            painter.setPen(QPen(active ? QColor(QStringLiteral("#F2E52E"))
                                       : QColor(QStringLiteral("#39392F")),
                                active ? 2.0 : 1.0));
            painter.drawRect(card);
            painter.fillRect(QRect(card.x() + 1, card.y() + 1, card.width() - 2, 6),
                active ? QColor(QStringLiteral("#F2E52E")) : accent);

            QFont number = painter.font();
            number.setPointSize(10);
            number.setBold(true);
            painter.setFont(number);
            painter.setPen(QColor(QStringLiteral("#908E82")));
            painter.drawText(QRect(card.x() + 10, card.y() + 20, card.width() - 20, 24),
                Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("CELL %1").arg(index + 1));

            QFont action_font = painter.font();
            action_font.setPointSize(card_width < 115 ? 13 : 16);
            action_font.setBold(true);
            action_font.setLetterSpacing(QFont::AbsoluteSpacing, 0.4);
            painter.setFont(action_font);
            painter.setPen(action == UINT8_MAX ? QColor(QStringLiteral("#77766D")) : accent);
            painter.drawText(QRect(card.x() + 5, card.y() + 66, card.width() - 10, 34),
                Qt::AlignCenter, action_name);

            QFont hint = painter.font();
            hint.setPointSize(7);
            hint.setBold(false);
            hint.setLetterSpacing(QFont::AbsoluteSpacing, 0.7);
            painter.setFont(hint);
            painter.setPen(QColor(QStringLiteral("#9B998D")));
            painter.drawText(QRect(card.x() + 4, card.y() + 105, card.width() - 8, 24),
                Qt::AlignCenter, action_hint);
            painter.drawText(QRect(card.x() + 4, card.y() + 146, card.width() - 8, 22),
                Qt::AlignCenter, action == UINT8_MAX
                    ? QStringLiteral("NOT SET") : QStringLiteral("5–15 SEC"));
        }

        const QRect guide(40, top + card_height + 26, width() - 80, 92);
        painter.fillRect(guide, QColor(QStringLiteral("#1D1D18")));
        painter.setPen(QPen(QColor(QStringLiteral("#39392F")), 1.0));
        painter.drawRect(guide);
        QFont controls = painter.font();
        controls.setPointSize(9);
        controls.setBold(true);
        painter.setFont(controls);
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        painter.drawText(QRect(guide.x() + 18, guide.y() + 12, guide.width() - 36, 24),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("1  HAND     2  LEG     3  DEFEND     ↑ / ↓  CYCLE ACTION"));
        painter.setPen(QColor(QStringLiteral("#B4B1A4")));
        painter.drawText(QRect(guide.x() + 18, guide.y() + 42, guide.width() - 36, 24),
            Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("← / →  SELECT CELL     ·     ENTER  NEXT EMPTY / CONFIRM PLAN     ·     BACKSPACE  CLEAR     ·     ESC  BACK"));
        painter.setPen(QColor(QStringLiteral("#77766D")));
        painter.drawText(QRect(guide.x() + 18, guide.y() + 68, guide.width() - 36, 18),
            Qt::AlignLeft | Qt::AlignVCenter,
            tactical_player_ == 0U && !cpu_opponent_
                ? QStringLiteral("PLAYER 1 CONFIRMS FIRST; PLAYER 2 BUILDS A SEPARATE PLAN NEXT.")
                : QStringLiteral("THE CPU PLAN IS GENERATED FROM THE MATCH SEED."));
    }

    void paint_tactical_hud(QPainter &painter)
    {
        if (!tactical_mode_ || !tactical_director_ready_) return;
        PotrebyTacticalLocation location{};
        if (potreby_tactical_locate(
            &tactical_director_.schedule, match_.round_frame, &location) != POTREBY_TACTICAL_OK) {
            return;
        }
        const auto action_name_for = [](uint8_t action) {
            return action == POTREBY_TACTICAL_HAND
                ? QStringLiteral("HAND") : action == POTREBY_TACTICAL_LEG
                    ? QStringLiteral("LEG") : QStringLiteral("DEFEND");
        };
        const QString player_one_action = action_name_for(tactical_plans_[0].actions[location.cell_index]);
        const QString player_two_action = action_name_for(tactical_plans_[1].actions[location.cell_index]);
        const QRect strip(24, 98, width() - 48, 26);
        painter.fillRect(strip, QColor(9, 9, 7, 220));
        painter.setPen(QPen(QColor(QStringLiteral("#676344")), 1.0));
        painter.drawRect(strip);
        painter.setPen(QColor(QStringLiteral("#F2E52E")));
        QFont font = painter.font();
        font.setPointSize(8);
        font.setBold(true);
        font.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
        painter.setFont(font);
        painter.drawText(strip.adjusted(10, 0, -10, 0),
            Qt::AlignVCenter | Qt::AlignLeft,
            QStringLiteral("TACTICAL  /  CELL %1 OF 8  /  P1 %2  ·  P2 %3  /  BEAT %4 OF 15  /  %5s LEFT")
                .arg(static_cast<int>(location.cell_index) + 1)
                .arg(player_one_action)
                .arg(player_two_action)
                .arg(static_cast<int>(location.beat_index) + 1)
                .arg((static_cast<double>(location.cell_remaining_frames) / 60.0), 0, 'f', 1));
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
        paint_tactical_hud(painter);

        painter.setPen(QColor(QStringLiteral("#D9DEE7")));
        painter.drawText(QRectF(24.0, static_cast<qreal>(height()) - 44.0,
                                static_cast<qreal>(width()) - 48.0, 24.0),
            Qt::AlignCenter,
            tactical_mode_
                ? QStringLiteral("8 CELL PLAN  ·  15 BEATS PER CELL  ·  5–15 SEC WINDOWS  ·  P  PAUSE")
                : (cpu_opponent_
                    ? QStringLiteral("SPACE TAP  ATTACK   ·   HOLD  GUARD   ·   C  LOCAL 2P   ·   P  PAUSE")
                    : QStringLiteral("P1  A / D · F / G / H · S · W JUMP       P2  ← / → · J / K / L · ↓ · ↑ JUMP       C  CPU   ·   P  PAUSE")));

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
        audio_.playSfx(QStringLiteral("ui_move"));
        update();
    }

    void confirm_selected_fighter()
    {
        if (selection_locked_[selection_player_]) return;
        if (selection_player_ == 0U) {
            audio_.playSfx(QStringLiteral("ui_select"));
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
        audio_.playSfx(QStringLiteral("ui_confirm"));
        selection_locked_[1] = true;
        selecting_ = false;
        if (tactical_mode_) begin_tactical_plan_setup();
        else reset_match();
    }

    void begin_tactical_plan_setup()
    {
        for (PotrebyTacticalPlan &plan : tactical_plans_) {
            for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
                plan.actions[index] = UINT8_MAX;
            }
        }
        tactical_plan_player_ = 0U;
        tactical_cell_index_ = 0;
        screen_ = FrontendScreen::TacticalPlan;
        timer_.stop();
        show_notice(QStringLiteral("Choose HAND / LEG / DEFEND for all eight cells. Enter confirms the plan."));
    }

    bool tactical_plan_complete(uint8_t player) const
    {
        if (player >= POTREBY_FIGHTER_COUNT) return false;
        for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
            if (tactical_plans_[player].actions[index] > POTREBY_TACTICAL_DEFEND) return false;
        }
        return true;
    }

    void handle_tactical_plan_key(int key)
    {
        if (key == Qt::Key_Escape) {
            tactical_mode_ = false;
            tactical_director_ready_ = false;
            selecting_ = true;
            selection_locked_ = {{false, false}};
            selection_player_ = 0U;
            screen_ = FrontendScreen::CharacterSelect;
            return;
        }
        if (key == Qt::Key_Left || key == Qt::Key_A) {
            tactical_cell_index_ = (tactical_cell_index_ + 7) % 8;
            return;
        }
        if (key == Qt::Key_Right || key == Qt::Key_D) {
            tactical_cell_index_ = (tactical_cell_index_ + 1) % 8;
            return;
        }
        uint8_t &action = tactical_plans_[tactical_plan_player_].actions[
            static_cast<size_t>(tactical_cell_index_)];
        if (key == Qt::Key_1) action = static_cast<uint8_t>(POTREBY_TACTICAL_HAND);
        else if (key == Qt::Key_2) action = static_cast<uint8_t>(POTREBY_TACTICAL_LEG);
        else if (key == Qt::Key_3) action = static_cast<uint8_t>(POTREBY_TACTICAL_DEFEND);
        else if (key == Qt::Key_Backspace || key == Qt::Key_Delete) action = UINT8_MAX;
        else if (key == Qt::Key_Up || key == Qt::Key_Down) {
            if (action > POTREBY_TACTICAL_DEFEND) action = static_cast<uint8_t>(POTREBY_TACTICAL_HAND);
            else action = static_cast<uint8_t>((action + (key == Qt::Key_Down ? 1U : 2U)) % 3U);
        } else if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) {
            if (action > POTREBY_TACTICAL_DEFEND) {
                show_notice(QStringLiteral("This cell is empty. Choose 1 HAND, 2 LEG or 3 DEFEND."));
                return;
            }
            if (!tactical_plan_complete(tactical_plan_player_)) {
                for (int offset = 1; offset <= 8; ++offset) {
                    const int next = (tactical_cell_index_ + offset) % 8;
                    if (tactical_plans_[tactical_plan_player_].actions[static_cast<size_t>(next)] >
                        POTREBY_TACTICAL_DEFEND) {
                        tactical_cell_index_ = next;
                        return;
                    }
                }
            }
            confirm_tactical_plan();
        }
    }

    void confirm_tactical_plan()
    {
        if (potreby_tactical_plan_validate(&tactical_plans_[tactical_plan_player_]) !=
            POTREBY_TACTICAL_OK) {
            show_notice(QStringLiteral("Fill all eight cells before starting the round."));
            return;
        }
        if (tactical_plan_player_ == 0U && !cpu_opponent_) {
            tactical_plan_player_ = 1U;
            tactical_cell_index_ = 0;
            show_notice(QStringLiteral("PLAYER 1 PLAN LOCKED / PLAYER 2: fill your eight cells."));
            return;
        }
        reset_match();
    }

    void play_voice_transition(
        uint8_t fighter_index,
        PotrebyFighterState previous,
        PotrebyFighterState current)
    {
        if (fighter_index >= POTREBY_FIGHTER_COUNT || previous == current) return;
        const PotrebyFighterDefinition *fighter = match_.fighters[fighter_index].definition;
        if (fighter == nullptr || fighter->id == nullptr) return;

        if (current == POTREBY_STATE_ACTIVE || current == POTREBY_STATE_HITSTUN ||
            current == POTREBY_STATE_BLOCKSTUN || current == POTREBY_STATE_KO) {
            audio_.playVoice(QString::fromLatin1(fighter->id));
        }
        if (current == POTREBY_STATE_HITSTUN) {
            const PotrebyFighter &attacker = match_.fighters[1U - fighter_index];
            audio_.playImpact(attacker.current_move);
        } else if (current == POTREBY_STATE_BLOCKSTUN) {
            audio_.playSfx(QStringLiteral("sfx_guard"));
        } else if (current == POTREBY_STATE_KO) {
            audio_.playSfx(QStringLiteral("sfx_ko"));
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
            if (tactical_mode_) {
                if (!tactical_director_ready_) {
                    error_ = QStringLiteral("Tactical director is not initialized.");
                    timer_.stop();
                    update();
                    return;
                }
                const PotrebyTacticalStatus tactical_status =
                    potreby_tactical_director_step(&tactical_director_, &match_);
                if (tactical_status != POTREBY_TACTICAL_OK) {
                    error_ = QString::fromLatin1(potreby_tactical_status_name(tactical_status));
                    timer_.stop();
                    update();
                    return;
                }
                if (tactical_director_.last_step_submitted != 0U) {
                    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
                        const uint64_t sequence = tactical_director_.last_input_sequence[index];
                        input_sequences_[index] = sequence + 1U;
                        record_replay_input(index, sequence,
                            tactical_director_.last_input_buttons[index]);
                    }
                }
            } else {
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
            const uint64_t player_one_sequence = input_sequences_[0]++;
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

            }

            const PotrebyFighterState previous_states[POTREBY_FIGHTER_COUNT] = {
                match_.fighters[0].state, match_.fighters[1].state
            };
            const uint16_t previous_health[POTREBY_FIGHTER_COUNT] = {
                match_.fighters[0].health, match_.fighters[1].health
            };
            const uint16_t previous_combos[POTREBY_FIGHTER_COUNT] = {
                match_.fighters[0].combo_hits, match_.fighters[1].combo_hits
            };
            const PotrebyRoundState previous_round_state = match_.state;
            const PotrebyStatus step_status = potreby_match_step(&match_);
            if (step_status == POTREBY_OK) {
                record_replay_step();
                for (uint8_t fighter_index = 0U; fighter_index < POTREBY_FIGHTER_COUNT; ++fighter_index) {
                    const PotrebyFighter &fighter = match_.fighters[fighter_index];
                    play_voice_transition(fighter_index, previous_states[fighter_index], fighter.state);
                    if (fighter.definition != nullptr && fighter.definition->max_health > 0U &&
                        previous_health[fighter_index] > static_cast<uint32_t>(fighter.definition->max_health) * 35U / 100U &&
                        fighter.health <= static_cast<uint32_t>(fighter.definition->max_health) * 35U / 100U) {
                        audio_.playSfx(QStringLiteral("sfx_low_hp"));
                    }
                    if (fighter.combo_hits > previous_combos[fighter_index]) {
                        audio_.playSfx(QStringLiteral("sfx_combo_confirm"));
                    }
                }
            }
            if (previous_round_state == POTREBY_ROUND_FIGHTING &&
                match_.state == POTREBY_MATCH_OVER) {
                audio_.playResultMusic(match_.result == POTREBY_RESULT_PLAYER_ONE);
            }
            if (step_status != POTREBY_OK) {
                if (step_status != POTREBY_MATCH_FINISHED) {
                    error_ = QString::fromLatin1(potreby_status_name(step_status));
                }
                timer_.stop();
                if (match_.state != POTREBY_ROUND_FIGHTING) screen_ = FrontendScreen::Results;
                break;
            }
#ifdef POTREBY_HAS_MULTIMEDIA
            audio_output_.emit_match_transitions(previous_fighters, match_, match_.step_index);
#endif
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
        if (tactical_mode_) {
            show_notice(QStringLiteral("The opponent type is locked for this tactical-cell match."));
            return;
        }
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
        const uint64_t match_seed = UINT64_C(0x5054524542594859) + world_serial_ + 1U;
        tactical_director_ready_ = false;
        const PotrebyStatus match_status = potreby_match_init_seeded(
            &match_, player_one->id, player_two->id, static_cast<uint16_t>(stage_width_px),
            round_duration_seconds_, match_seed);
        if (match_status != POTREBY_OK) {
            error_ = QString::fromLatin1(potreby_status_name(match_status));
            timer_.stop();
            update();
            return;
        }
        if (tactical_mode_) {
            if (cpu_opponent_) {
                uint64_t plan_state = match_seed ^ UINT64_C(0x435055504C414E31);
                for (uint8_t index = 0U; index < POTREBY_TACTICAL_CELL_COUNT; ++index) {
                    plan_state = plan_state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                    tactical_plans_[1].actions[index] = static_cast<uint8_t>((plan_state >> 32U) % 3U);
                }
            }
            const PotrebyTacticalStatus tactical_status = potreby_tactical_director_init(
                &tactical_director_, &match_, tactical_plans_.data(), match_seed);
            if (tactical_status != POTREBY_TACTICAL_OK) {
                error_ = QString::fromLatin1(potreby_tactical_status_name(tactical_status));
                timer_.stop();
                update();
                return;
            }
            tactical_director_ready_ = true;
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
        audio_.playBattleMusic();
        audio_.playRoundStart();
        audio_.setPaused(false);
        last_ns_ = clock_.nsecsElapsed();
        timer_.start(16);
        update();
    }

    PotrebyAudioOutput audio_output_;
    PotrebyMatch match_{};
    PotrebyHyrEngine hyr_engine_{};
    PotrebyHyrEngineReport hyr_report_{};
    PotrebyHyrAiAgent cpu_agent_{};
    PotrebyTacticalDirector tactical_director_{};
    std::array<PotrebyTacticalPlan, POTREBY_FIGHTER_COUNT> tactical_plans_{};
    PotrebyReplay replay_{};
    PotrebyReplayPlayback replay_playback_{};
    std::vector<PotrebyReplayEvent> replay_event_storage_;
    PotrebyAudioSystem audio_{};
    std::array<int, POTREBY_FIGHTER_COUNT> selected_fighters_{{0, 1}};
    std::array<bool, POTREBY_FIGHTER_COUNT> selection_locked_{{false, false}};
    FrontendScreen screen_ = FrontendScreen::MainMenu;
    FrontendScreen settings_return_screen_ = FrontendScreen::MainMenu;
    FrontendScreen replay_return_screen_ = FrontendScreen::MainMenu;
    uint8_t selection_player_ = 0U;
    uint8_t tactical_plan_player_ = 0U;
    int tactical_cell_index_ = 0;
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
    bool full_screen_ = false;
    bool high_contrast_ = false;
    bool replay_recording_ = false;
    bool tactical_mode_ = false;
    bool tactical_director_ready_ = false;
    bool replay_loaded_ = false;
    bool replay_playing_ = false;
    uint32_t space_hold_ticks_ = 0U;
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
