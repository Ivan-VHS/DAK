#pragma once

#include <QDateTime>
#include <QTime>
#include <QString>
#include <QtGlobal>

namespace glassinecracks {

struct AlarmEntry final {
    QString id;
    QString label;
    QTime time;
    quint8 repeat_days{0x7Fu};
    bool enabled{true};
    QDateTime next_occurrence;
    QDateTime snooze_until;
};

class AlarmScheduler final {
public:
    [[nodiscard]] static QDateTime next_occurrence(
        const QTime& time,
        quint8 repeat_days,
        const QDateTime& after
    );

    [[nodiscard]] static bool is_due(
        const AlarmEntry& alarm,
        const QDateTime& now
    ) noexcept;

    static void schedule(AlarmEntry& alarm, const QDateTime& after);
    static void set_enabled(AlarmEntry& alarm, bool enabled, const QDateTime& now);
    static void snooze(AlarmEntry& alarm, const QDateTime& now, int minutes = 5);
    static void dismiss(AlarmEntry& alarm, const QDateTime& now);

    [[nodiscard]] static QString repeat_summary(quint8 repeat_days);

private:
    [[nodiscard]] static bool repeats_on(quint8 repeat_days, int day_of_week) noexcept;
};

} // namespace glassinecracks
