#include "potreby/combat.h"
#include "potreby/hyr_engine.h"
#include "potreby/hyr_ai.h"

#include <QApplication>
#include <QColor>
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
#include <QPainter>
#include <QPen>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <array>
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
        load_voice_effects();
        if (!load_martial_profiles()) return;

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
        const qreal card_height = 118.0;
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
            painter.drawText(QRectF(x + 8.0, y + 6.0, card_width - 16.0, 18.0),
                Qt::AlignLeft | Qt::AlignVCenter,
                QStringLiteral("%1").arg(static_cast<int>(index + 1U), 2, 10, QLatin1Char('0')));
            QFont name_font = painter.font();
            name_font.setPointSize(14);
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
    QHash<QString, QJsonObject> martial_profiles_;
    QHash<QString, QJsonObject> visual_identities_;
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
