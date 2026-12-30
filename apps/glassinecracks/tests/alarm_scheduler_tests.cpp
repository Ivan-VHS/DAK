#include "../src/alarm_scheduler.hpp"

#include <QCoreApplication>

#include <cassert>
#include <iostream>

using glassinecracks::AlarmEntry;
using glassinecracks::AlarmScheduler;

int main(int argc, char* argv[]) {
    QCoreApplication application(argc, argv);

    const QDateTime monday(QDate(2026, 12, 28), QTime(6, 30), Qt::LocalTime);
    const QDateTime monday_alarm = AlarmScheduler::next_occurrence(
        QTime(7, 0), 0x7Fu, monday
    );
    assert(monday_alarm.date() == monday.date());
    assert(monday_alarm.time() == QTime(7, 0));

    const QDateTime tomorrow_alarm = AlarmScheduler::next_occurrence(
        QTime(7, 0), 0x7Fu,
        QDateTime(QDate(2026, 12, 28), QTime(8, 0), Qt::LocalTime)
    );
    assert(tomorrow_alarm.date() == QDate(2026, 12, 29));

    const quint8 wednesday = static_cast<quint8>(1u << 2u);
    const QDateTime next_wednesday = AlarmScheduler::next_occurrence(
        QTime(7, 0), wednesday, monday
    );
    assert(next_wednesday.date() == QDate(2026, 12, 30));

    const QDateTime one_shot = AlarmScheduler::next_occurrence(
        QTime(7, 0), 0u,
        QDateTime(QDate(2026, 12, 28), QTime(8, 0), Qt::LocalTime)
    );
    assert(one_shot.date() == QDate(2026, 12, 29));

    AlarmEntry alarm;
    alarm.id = QStringLiteral("wake-up");
    alarm.label = QStringLiteral("Wake up");
    alarm.time = QTime(7, 0);
    alarm.repeat_days = 0x7Fu;
    alarm.enabled = true;
    alarm.next_occurrence = monday.addSecs(30 * 60);

    assert(!AlarmScheduler::is_due(alarm, monday));
    assert(AlarmScheduler::is_due(alarm, monday.addSecs(31 * 60)));

    AlarmScheduler::snooze(alarm, monday.addSecs(31 * 60), 5);
    assert(!AlarmScheduler::is_due(alarm, monday.addSecs(32 * 60)));
    assert(AlarmScheduler::is_due(alarm, monday.addSecs(36 * 60)));

    AlarmScheduler::dismiss(alarm, monday.addSecs(36 * 60));
    assert(alarm.enabled);
    assert(alarm.snooze_until.isNull());
    assert(alarm.next_occurrence.date() == QDate(2026, 12, 29));

    AlarmEntry once;
    once.time = QTime(7, 0);
    once.repeat_days = 0u;
    once.enabled = true;
    AlarmScheduler::dismiss(once, monday.addSecs(60 * 60));
    assert(!once.enabled);
    assert(!once.next_occurrence.isValid());

    AlarmEntry disabled;
    disabled.enabled = false;
    disabled.next_occurrence = monday;
    assert(!AlarmScheduler::is_due(disabled, monday.addSecs(1)));

    assert(AlarmScheduler::repeat_summary(0u) == QStringLiteral("Once"));
    assert(AlarmScheduler::repeat_summary(0x7Fu) == QStringLiteral("Every day"));
    assert(AlarmScheduler::repeat_summary(0x1Fu) == QStringLiteral("Weekdays"));
    assert(AlarmScheduler::repeat_summary(0x60u) == QStringLiteral("Weekends"));

    std::cout << "Glassinecracks alarm scheduler: 18 assertions passed.\n";
    return 0;
}
