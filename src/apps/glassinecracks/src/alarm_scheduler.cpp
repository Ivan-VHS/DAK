#include "alarm_scheduler.hpp"

#include <array>
#include <cstddef>
#include <QStringList>

namespace glassinecracks {
namespace {

constexpr quint8 kAllDays = 0x7Fu;
constexpr int kMaximumSearchDays = 8;

} // namespace

bool AlarmScheduler::repeats_on(quint8 repeat_days, int day_of_week) noexcept {
    if (day_of_week < 1 || day_of_week > 7) {
        return false;
    }
    const auto bit = static_cast<quint8>(1u << static_cast<unsigned>(day_of_week - 1));
    return (repeat_days & bit) != 0u;
}

QDateTime AlarmScheduler::next_occurrence(
    const QTime& time,
    quint8 repeat_days,
    const QDateTime& after
) {
    if (!time.isValid() || !after.isValid()) {
        return {};
    }

    repeat_days = static_cast<quint8>(repeat_days & kAllDays);
    for (int offset = 0; offset < kMaximumSearchDays; ++offset) {
        const QDate date = after.date().addDays(offset);
        if (repeat_days != 0u && !repeats_on(repeat_days, date.dayOfWeek())) {
            continue;
        }

        const QDateTime candidate(date, time, Qt::LocalTime);
        if (candidate.isValid() && candidate > after) {
            return candidate;
        }

        // A zero-day mask is a one-shot alarm. It is scheduled once, on the
        // next local-calendar day when today's selected time has passed.
        if (repeat_days == 0u) {
            const QDateTime tomorrow(date.addDays(1), time, Qt::LocalTime);
            return tomorrow.isValid() ? tomorrow : QDateTime{};
        }
    }
    return {};
}

bool AlarmScheduler::is_due(
    const AlarmEntry& alarm,
    const QDateTime& now
) noexcept {
    if (!alarm.enabled || !now.isValid()) {
        return false;
    }

    const QDateTime due_time = alarm.snooze_until.isValid()
        ? alarm.snooze_until
        : alarm.next_occurrence;
    return due_time.isValid() && due_time <= now;
}

void AlarmScheduler::schedule(AlarmEntry& alarm, const QDateTime& after) {
    alarm.snooze_until = {};
    alarm.next_occurrence = next_occurrence(
        alarm.time,
        alarm.repeat_days,
        after
    );
}

void AlarmScheduler::set_enabled(
    AlarmEntry& alarm,
    bool enabled,
    const QDateTime& now
) {
    alarm.enabled = enabled;
    alarm.snooze_until = {};
    if (enabled) {
        schedule(alarm, now);
    }
}

void AlarmScheduler::snooze(
    AlarmEntry& alarm,
    const QDateTime& now,
    int minutes
) {
    if (!alarm.enabled || !now.isValid() || minutes < 1 || minutes > 60) {
        return;
    }
    alarm.snooze_until = now.addSecs(static_cast<qint64>(minutes) * 60);
}

void AlarmScheduler::dismiss(AlarmEntry& alarm, const QDateTime& now) {
    alarm.snooze_until = {};
    if (alarm.repeat_days == 0u) {
        alarm.enabled = false;
        alarm.next_occurrence = {};
        return;
    }
    alarm.next_occurrence = next_occurrence(alarm.time, alarm.repeat_days, now);
}

QString AlarmScheduler::repeat_summary(quint8 repeat_days) {
    static const std::array<const char*, 7> labels{
        "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
    };

    repeat_days = static_cast<quint8>(repeat_days & kAllDays);
    if (repeat_days == 0u) {
        return QStringLiteral("Once");
    }
    if (repeat_days == kAllDays) {
        return QStringLiteral("Every day");
    }
    if (repeat_days == static_cast<quint8>(0x1Fu)) {
        return QStringLiteral("Weekdays");
    }
    if (repeat_days == static_cast<quint8>(0x60u)) {
        return QStringLiteral("Weekends");
    }

    QStringList selected;
    for (std::size_t index = 0; index < labels.size(); ++index) {
        const auto bit = static_cast<quint8>(1u << static_cast<unsigned>(index));
        if ((repeat_days & bit) != 0u) {
            selected.push_back(QString::fromLatin1(labels[index]));
        }
    }
    return selected.join(QStringLiteral(" · "));
}

} // namespace glassinecracks
