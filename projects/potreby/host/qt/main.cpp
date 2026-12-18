#include "potreby/combat.h"

#include <QApplication>
#include <QColor>
#include <QElapsedTimer>
#include <QFocusEvent>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QPainter>
#include <QSet>
#include <QTimer>
#include <QWidget>

#include <cstdint>
#include <cstring>
#include <limits>

#ifndef POTREBY_DATA_DIR
#define POTREBY_DATA_DIR "projects/potreby/data"
#endif

namespace {

constexpr quint64 tick_units = UINT64_C(1000000000);
constexpr uint32_t stage_width_px = 780U;
constexpr qreal stage_height_px = 420.0;
constexpr qreal stage_floor_px = 345.0;

bool read_json_object(const QString &path, QJsonObject *object, QString *error)
{
    QFile file(path);
    if (object == nullptr || error == nullptr) return false;
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("Cannot open %1: %2").arg(path, file.errorString());
        return false;
    }

    QJsonParseError parse_error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parse_error);
    if (parse_error.error != QJsonParseError::NoError || !document.isObject()) {
        *error = QStringLiteral("Invalid JSON in %1: %2").arg(path, parse_error.errorString());
        return false;
    }

    *object = document.object();
    return true;
}

bool read_unsigned(
    const QJsonObject &object,
    const QString &key,
    uint32_t maximum,
    uint32_t *value,
    QString *error
)
{
    const QJsonValue raw = object.value(key);
    if (value == nullptr || !raw.isDouble()) {
        if (error) *error = QStringLiteral("Missing integer field: %1").arg(key);
        return false;
    }

    const double number = raw.toDouble();
    if (number < 0.0 || number > static_cast<double>(maximum)
        || number != static_cast<double>(static_cast<uint32_t>(number))) {
        if (error) *error = QStringLiteral("Out-of-range integer field: %1").arg(key);
        return false;
    }

    *value = static_cast<uint32_t>(number);
    return true;
}

bool pixels_to_q16(uint32_t pixels, int32_t *value)
{
    if (value == nullptr || pixels > 30000U) return false;
    const uint64_t converted = static_cast<uint64_t>(pixels)
        * static_cast<uint64_t>(POTREBY_Q16_ONE);
    if (converted > static_cast<uint64_t>(std::numeric_limits<int32_t>::max())) return false;
    *value = static_cast<int32_t>(converted);
    return true;
}

bool find_hitbox(const QJsonArray &hitboxes, const QString &wanted, QJsonObject *result)
{
    for (const QJsonValue &value : hitboxes) {
        if (!value.isObject()) continue;
        const QJsonObject item = value.toObject();
        if (item.value(QStringLiteral("id")).toString() == wanted) {
            if (result) *result = item;
            return true;
        }
    }
    return false;
}

struct HostFighter {
    PotrebyFighterDef definition{};
    QString display_name;
    QColor body;
    QColor accent;
    QColor outline;
};

bool load_fighter(const QString &directory, const QString &expected_id, HostFighter *fighter, QString *error)
{
    if (fighter == nullptr || error == nullptr) return false;

    QJsonObject fighter_json;
    QJsonObject moves_json;
    QJsonObject hitboxes_json;
    QJsonObject palette_json;
    if (!read_json_object(directory + QStringLiteral("/fighter.json"), &fighter_json, error)
        || !read_json_object(directory + QStringLiteral("/moves.json"), &moves_json, error)
        || !read_json_object(directory + QStringLiteral("/hitboxes.json"), &hitboxes_json, error)
        || !read_json_object(directory + QStringLiteral("/palette.json"), &palette_json, error)) {
        return false;
    }

    if (fighter_json.value(QStringLiteral("schema")).toString() != QStringLiteral("potreby.fighter.v1")
        || moves_json.value(QStringLiteral("schema")).toString() != QStringLiteral("potreby.moves.v1")
        || hitboxes_json.value(QStringLiteral("schema")).toString() != QStringLiteral("potreby.hitboxes.v1")
        || palette_json.value(QStringLiteral("schema")).toString() != QStringLiteral("potreby.palette.v1")) {
        *error = QStringLiteral("Unsupported Potreby data schema in %1").arg(directory);
        return false;
    }

    const QString fighter_id = fighter_json.value(QStringLiteral("id")).toString();
    const QByteArray id_bytes = fighter_id.toUtf8();
    if (fighter_id != expected_id
        || id_bytes.isEmpty()
        || id_bytes.size() >= static_cast<qsizetype>(POTREBY_FIGHTER_ID_CAPACITY)) {
        *error = QStringLiteral("Potreby roster must contain %1 in its canonical slot").arg(expected_id);
        return false;
    }

    HostFighter loaded;
    std::memcpy(loaded.definition.id, id_bytes.constData(), static_cast<size_t>(id_bytes.size()));
    loaded.definition.id[static_cast<size_t>(id_bytes.size())] = '\0';
    loaded.display_name = fighter_json.value(QStringLiteral("display_name")).toString();
    if (loaded.display_name.isEmpty()) {
        *error = QStringLiteral("Missing display_name for %1").arg(expected_id);
        return false;
    }

    uint32_t body_width = 0U;
    uint32_t body_height = 0U;
    uint32_t walk_speed_q16 = 0U;
    if (!read_unsigned(fighter_json, QStringLiteral("max_health"), 65535U,
                       &loaded.definition.max_health, error)
        || !read_unsigned(fighter_json, QStringLiteral("hitstun_frames"), 600U,
                          &loaded.definition.hitstun_frames, error)
        || !read_unsigned(fighter_json, QStringLiteral("walk_speed_q16"),
                          static_cast<uint32_t>(std::numeric_limits<int32_t>::max()),
                          &walk_speed_q16, error)
        || !read_unsigned(fighter_json, QStringLiteral("body_width_px"), 30000U, &body_width, error)
        || !read_unsigned(fighter_json, QStringLiteral("body_height_px"), 30000U, &body_height, error)
        || body_width == 0U || body_height == 0U
        || !pixels_to_q16(body_width, &loaded.definition.body_width_q16)
        || !pixels_to_q16(body_height, &loaded.definition.body_height_q16)) {
        if (error->isEmpty()) *error = QStringLiteral("Invalid body dimensions for %1").arg(expected_id);
        return false;
    }

    loaded.definition.walk_speed_q16 = static_cast<int32_t>(walk_speed_q16);

    const QJsonArray moves = moves_json.value(QStringLiteral("moves")).toArray();
    const QJsonArray hitboxes = hitboxes_json.value(QStringLiteral("hitboxes")).toArray();
    if (moves.isEmpty() || moves.size() > static_cast<qsizetype>(POTREBY_MAX_MOVES)) {
        *error = QStringLiteral("Invalid move count for %1").arg(expected_id);
        return false;
    }

    loaded.definition.move_count = static_cast<uint32_t>(moves.size());
    for (qsizetype index = 0; index < moves.size(); ++index) {
        if (!moves.at(index).isObject()) {
            *error = QStringLiteral("Move entry is not an object for %1").arg(expected_id);
            return false;
        }
        const QJsonObject move_json = moves.at(index).toObject();
        PotrebyMoveDef &move = loaded.definition.moves[static_cast<size_t>(index)];
        uint32_t offset_x = 0U;
        uint32_t offset_y = 0U;
        uint32_t hitbox_width = 0U;
        uint32_t hitbox_height = 0U;
        if (!read_unsigned(move_json, QStringLiteral("id"), 65535U, &move.move_id, error)
            || !read_unsigned(move_json, QStringLiteral("startup_frames"), 600U, &move.startup_frames, error)
            || !read_unsigned(move_json, QStringLiteral("active_frames"), 600U, &move.active_frames, error)
            || !read_unsigned(move_json, QStringLiteral("recovery_frames"), 600U, &move.recovery_frames, error)
            || !read_unsigned(move_json, QStringLiteral("damage"), 65535U, &move.damage, error)) {
            return false;
        }

        const QString hitbox_id = move_json.value(QStringLiteral("hitbox_id")).toString();
        QJsonObject hitbox_json;
        if (hitbox_id.isEmpty() || !find_hitbox(hitboxes, hitbox_id, &hitbox_json)
            || !read_unsigned(hitbox_json, QStringLiteral("offset_x_px"), 30000U, &offset_x, error)
            || !read_unsigned(hitbox_json, QStringLiteral("offset_y_px"), 30000U, &offset_y, error)
            || !read_unsigned(hitbox_json, QStringLiteral("width_px"), 30000U, &hitbox_width, error)
            || !read_unsigned(hitbox_json, QStringLiteral("height_px"), 30000U, &hitbox_height, error)
            || !pixels_to_q16(offset_x, &move.hitbox_offset_x_q16)
            || !pixels_to_q16(offset_y, &move.hitbox_offset_y_q16)
            || !pixels_to_q16(hitbox_width, &move.hitbox_width_q16)
            || !pixels_to_q16(hitbox_height, &move.hitbox_height_q16)) {
            if (error->isEmpty()) *error = QStringLiteral("Invalid hitbox %1 for %2").arg(hitbox_id, expected_id);
            return false;
        }
    }

    const QJsonObject colors = palette_json.value(QStringLiteral("colors")).toObject();
    loaded.body = QColor(colors.value(QStringLiteral("body")).toString());
    loaded.accent = QColor(colors.value(QStringLiteral("accent")).toString());
    loaded.outline = QColor(colors.value(QStringLiteral("outline")).toString());
    if (!loaded.body.isValid() || !loaded.accent.isValid() || !loaded.outline.isValid()) {
        *error = QStringLiteral("Invalid palette for %1").arg(expected_id);
        return false;
    }

    *fighter = loaded;
    return true;
}

} // namespace

class PotrebyWidget final : public QWidget {
public:
    explicit PotrebyWidget(bool start_timer = true, QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(800, 450);
        setFocusPolicy(Qt::StrongFocus);

        const QString root = QString::fromUtf8(POTREBY_DATA_DIR);
        if (!load_fighter(root + QStringLiteral("/fighters/ivan"),
                          QStringLiteral("ivan"), &fighters_[0], &error_)
            || !load_fighter(root + QStringLiteral("/fighters/mora"),
                             QStringLiteral("mora"), &fighters_[1], &error_)) {
            return;
        }

        const PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT] = {
            fighters_[0].definition,
            fighters_[1].definition
        };
        const PotrebyStatus status = potreby_match_init(&match_, definitions, stage_width_px);
        if (status != POTREBY_OK) {
            error_ = QString::fromLatin1(potreby_status_name(status));
            return;
        }

        clock_.start();
        last_ns_ = clock_.nsecsElapsed();
        connect(&timer_, &QTimer::timeout, this, [this]() { advance_simulation(); });
        if (start_timer) timer_.start(16);
    }

    bool valid() const { return error_.isEmpty(); }
    QString error() const { return error_; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.fillRect(rect(), QColor(QStringLiteral("#101014")));

        if (!valid()) {
            painter.setPen(Qt::white);
            painter.drawText(rect(), Qt::AlignCenter, error_);
            return;
        }

        const qreal scale = qMin(
            static_cast<qreal>(width() - 80) / static_cast<qreal>(stage_width_px),
            static_cast<qreal>(height() - 120) / stage_height_px
        );
        const qreal origin_x = (static_cast<qreal>(width()) - 780.0 * scale) / 2.0;
        const qreal top_y = (static_cast<qreal>(height()) - stage_height_px * scale) / 2.0;
        const qreal floor_y = top_y + stage_floor_px * scale;

        painter.fillRect(QRectF(origin_x, top_y, 780.0 * scale, 420.0 * scale),
                         QColor(QStringLiteral("#1A1A20")));
        painter.fillRect(QRectF(origin_x, floor_y, 780.0 * scale, 75.0 * scale),
                         QColor(QStringLiteral("#25252D")));
        painter.setPen(QPen(QColor(QStringLiteral("#8A8A96")), 2.0));
        painter.drawLine(QPointF(origin_x, floor_y), QPointF(origin_x + 780.0 * scale, floor_y));

        draw_health_bar(painter, 40.0, 34.0, 330.0, 18.0,
                        match_.fighters[0].health, match_.definitions[0].max_health,
                        fighters_[0].body, fighters_[0].display_name, false);
        draw_health_bar(painter, static_cast<qreal>(width()) - 370.0, 34.0, 330.0, 18.0,
                        match_.fighters[1].health, match_.definitions[1].max_health,
                        fighters_[1].body, fighters_[1].display_name, true);

        draw_fighter(painter, 0U, origin_x, floor_y, scale);
        draw_fighter(painter, 1U, origin_x, floor_y, scale);

        painter.setPen(QColor(QStringLiteral("#D0D0D8")));
        painter.drawText(QRectF(24.0, static_cast<qreal>(height()) - 44.0,
                                static_cast<qreal>(width()) - 48.0, 24.0),
                         Qt::AlignCenter,
                         QStringLiteral("IVAN  A / D · F attack · G block        MORA  ← / → · K attack · ↓ block        R reset"));

        if (match_.winner >= 0) {
            const QString winner_name = fighters_[static_cast<size_t>(match_.winner)].display_name;
            painter.setPen(QColor(QStringLiteral("#F2C94C")));
            QFont font = painter.font();
            font.setPointSize(22);
            font.setBold(true);
            painter.setFont(font);
            painter.drawText(QRectF(0.0, 70.0, static_cast<qreal>(width()), 42.0),
                             Qt::AlignCenter, winner_name + QStringLiteral(" WINS"));
        }
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_R && !event->isAutoRepeat()) {
            reset_match();
            event->accept();
            return;
        }
        pressed_keys_.insert(event->key());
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
    void draw_health_bar(
        QPainter &painter,
        qreal x,
        qreal y,
        qreal width,
        qreal height,
        uint32_t health,
        uint32_t maximum,
        const QColor &color,
        const QString &name,
        bool right_aligned
    )
    {
        painter.fillRect(QRectF(x, y, width, height), QColor(QStringLiteral("#34343D")));
        const qreal fraction = maximum == 0U ? 0.0
            : static_cast<qreal>(health) / static_cast<qreal>(maximum);
        const qreal fill_width = width * fraction;
        const qreal fill_x = right_aligned ? x + width - fill_width : x;
        painter.fillRect(QRectF(fill_x, y, fill_width, height), color);
        painter.setPen(QPen(QColor(QStringLiteral("#D0D0D8")), 1.0));
        painter.drawRect(QRectF(x, y, width, height));
        painter.drawText(QRectF(x, y + 24.0, width, 18.0),
                         right_aligned ? Qt::AlignRight : Qt::AlignLeft,
                         name.toUpper());
    }

    void draw_fighter(QPainter &painter, uint32_t index, qreal origin_x, qreal floor_y, qreal scale)
    {
        const PotrebyFighterState &state = match_.fighters[index];
        const PotrebyFighterDef &definition = match_.definitions[index];
        const HostFighter &style = fighters_[index];
        const qreal center_x = origin_x + static_cast<qreal>(state.x_q16)
            / static_cast<qreal>(POTREBY_Q16_ONE) * scale;
        const qreal body_width = static_cast<qreal>(definition.body_width_q16)
            / static_cast<qreal>(POTREBY_Q16_ONE) * scale;
        const qreal body_height = static_cast<qreal>(definition.body_height_q16)
            / static_cast<qreal>(POTREBY_Q16_ONE) * scale;
        const qreal left = center_x - body_width / 2.0;
        const qreal top = floor_y - body_height;

        painter.setPen(Qt::NoPen);
        painter.setBrush(style.outline);
        painter.drawRect(QRectF(left - 2.0 * scale, top - 2.0 * scale,
                                body_width + 4.0 * scale, body_height + 2.0 * scale));
        painter.setBrush(style.body);
        painter.drawRect(QRectF(left, top + 13.0 * scale, body_width, body_height - 13.0 * scale));
        painter.setBrush(style.accent);
        painter.drawRect(QRectF(left + 5.0 * scale, top, body_width - 10.0 * scale, 13.0 * scale));

        painter.setBrush(style.outline);
        painter.drawRect(QRectF(left - 4.0 * scale, floor_y - 12.0 * scale,
                                12.0 * scale, 12.0 * scale));
        painter.drawRect(QRectF(left + body_width - 8.0 * scale, floor_y - 12.0 * scale,
                                12.0 * scale, 12.0 * scale));

        if (state.action == static_cast<uint8_t>(POTREBY_ACTION_ATTACK)) {
            const qreal arm_x = state.facing > 0 ? left + body_width : left - 20.0 * scale;
            painter.setBrush(style.accent);
            painter.drawRect(QRectF(arm_x, top + 19.0 * scale, 20.0 * scale, 8.0 * scale));
        } else if (state.action == static_cast<uint8_t>(POTREBY_ACTION_BLOCK)) {
            painter.setPen(QPen(style.accent, 2.0 * scale));
            const qreal shield_x = state.facing > 0 ? left + body_width + 4.0 * scale
                                                    : left - 12.0 * scale;
            painter.drawRect(QRectF(shield_x, top + 11.0 * scale, 8.0 * scale, 25.0 * scale));
        } else if (state.action == static_cast<uint8_t>(POTREBY_ACTION_HITSTUN)) {
            painter.setPen(QPen(QColor(QStringLiteral("#F2C94C")), 2.0 * scale));
            painter.drawLine(QPointF(center_x - 20.0 * scale, top - 9.0 * scale),
                             QPointF(center_x + 20.0 * scale, top - 9.0 * scale));
        }
    }

    uint32_t input_for_player(uint32_t player) const
    {
        uint32_t mask = 0U;
        if (player == 0U) {
            if (pressed_keys_.contains(Qt::Key_A)) mask |= POTREBY_BUTTON_LEFT;
            if (pressed_keys_.contains(Qt::Key_D)) mask |= POTREBY_BUTTON_RIGHT;
            if (pressed_keys_.contains(Qt::Key_F)) mask |= POTREBY_BUTTON_ATTACK;
            if (pressed_keys_.contains(Qt::Key_G)) mask |= POTREBY_BUTTON_BLOCK;
        } else {
            if (pressed_keys_.contains(Qt::Key_Left)) mask |= POTREBY_BUTTON_LEFT;
            if (pressed_keys_.contains(Qt::Key_Right)) mask |= POTREBY_BUTTON_RIGHT;
            if (pressed_keys_.contains(Qt::Key_K)) mask |= POTREBY_BUTTON_ATTACK;
            if (pressed_keys_.contains(Qt::Key_Down)) mask |= POTREBY_BUTTON_BLOCK;
        }
        return mask;
    }

    void advance_simulation()
    {
        const qint64 now = clock_.nsecsElapsed();
        qint64 elapsed = now - last_ns_;
        last_ns_ = now;
        if (elapsed < 0) elapsed = 0;
        if (elapsed > INT64_C(250000000)) elapsed = INT64_C(250000000);
        if (match_.winner >= 0) {
            timer_.stop();
            update();
            return;
        }
        accumulator_ += static_cast<quint64>(elapsed) * static_cast<quint64>(POTREBY_TICK_RATE_HZ);

        uint32_t steps = 0U;
        while (accumulator_ >= tick_units && steps < 16U && match_.winner < 0) {
            (void)potreby_match_set_input(&match_, 0U, input_for_player(0U));
            (void)potreby_match_set_input(&match_, 1U, input_for_player(1U));
            accumulator_ -= tick_units;
            const PotrebyStatus status = potreby_match_step(&match_);
            if (status != POTREBY_OK && status != POTREBY_MATCH_OVER) {
                error_ = QString::fromLatin1(potreby_status_name(status));
                timer_.stop();
                break;
            }
            ++steps;
        }
        if (match_.winner >= 0) timer_.stop();
        update();
    }

    void reset_match()
    {
        const PotrebyFighterDef definitions[POTREBY_PLAYER_COUNT] = {
            fighters_[0].definition,
            fighters_[1].definition
        };
        pressed_keys_.clear();
        accumulator_ = 0U;
        const PotrebyStatus status = potreby_match_init(&match_, definitions, stage_width_px);
        if (status != POTREBY_OK) {
            error_ = QString::fromLatin1(potreby_status_name(status));
            timer_.stop();
        } else if (!timer_.isActive()) {
            timer_.start(16);
        }
        last_ns_ = clock_.nsecsElapsed();
        update();
    }

    HostFighter fighters_[POTREBY_PLAYER_COUNT]{};
    PotrebyMatch match_{};
    QSet<int> pressed_keys_;
    QTimer timer_;
    QElapsedTimer clock_;
    qint64 last_ns_ = 0;
    quint64 accumulator_ = 0U;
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
    if (self_test) return 0;

    game.setWindowTitle(QStringLiteral("Potreby · Duck"));
    game.show();
    game.setFocus();
    return application.exec();
}
