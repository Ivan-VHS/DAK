#include "../src/alarm_scheduler.hpp"

#include <QCoreApplication>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int failures = 0;
int assertions = 0;

void check(bool condition, const std::string& description) {
    ++assertions;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << description << '\n';
    }
}

} // namespace

int main(int argc, char* argv[]) {
    QCoreApplication application(argc, argv);

    using glassinecracks::AlarmEntry;
    using glassinecracks::AlarmScheduler;

    const QDateTime monday(QDate(2026, 12, 28), QTime(6, 30), Qt::LocalTime);
    const QDateTime monday_alarm = AlarmScheduler::next_occurrence(
        QTime(7, 0), 0x7Fu, monday
    );
    check(monday_alarm.date() == monday.date(), "daily alarm can fire later today");
    check(monday_alarm.time() == QTime(7, 0), "daily alarm keeps selected local time");

    const QDateTime tomorrow_alarm = AlarmScheduler::next_occurrence(
        QTime(7, 0), 0x7Fu,
        QDateTime(QDate(2026, 12, 28), QTime(8, 0), Qt::LocalTime)
    );
    check(tomorrow_alarm.date() == QDate(2026, 12, 29),
          "daily alarm moves to tomorrow after today's time has passed");

    const quint8 wednesday = static_cast<quint8>(1u << 2u);
    const QDateTime next_wednesday = AlarmScheduler::next_occurrence(
        QTime(7, 0), wednesday, monday
    );
    check(next_wednesday.date() == QDate(2026, 12, 30),
          "weekday mask selects the next matching weekday");

    const QDateTime one_shot = AlarmScheduler::next_occurrence(
        QTime(7, 0), 0u,
        QDateTime(QDate(2026, 12, 28), QTime(8, 0), Qt::LocalTime)
    );
    check(one_shot.date() == QDate(2026, 12, 29),
          "one-shot alarm schedules the next valid local date");

    AlarmEntry alarm;
    alarm.id = QStringLiteral("wake-up");
    alarm.label = QStringLiteral("Wake up");
    alarm.time = QTime(7, 0);
    alarm.repeat_days = 0x7Fu;
    alarm.enabled = true;
    alarm.next_occurrence = monday.addSecs(30 * 60);

    check(!AlarmScheduler::is_due(alarm, monday),
          "alarm is not due before its occurrence");
    check(AlarmScheduler::is_due(alarm, monday.addSecs(31 * 60)),
          "alarm becomes due after its occurrence");

    AlarmScheduler::snooze(alarm, monday.addSecs(31 * 60), 5);
    check(!AlarmScheduler::is_due(alarm, monday.addSecs(32 * 60)),
          "snooze postpones the alarm");
    check(AlarmScheduler::is_due(alarm, monday.addSecs(36 * 60)),
          "snoozed alarm becomes due after five minutes");

    AlarmScheduler::dismiss(alarm, monday.addSecs(36 * 60));
    check(alarm.enabled, "recurring alarm remains enabled after dismiss");
    check(alarm.snooze_until.isNull(), "dismiss clears the snooze deadline");
    check(alarm.next_occurrence.date() == QDate(2026, 12, 29),
          "dismiss computes the next recurring day");

    AlarmEntry once;
    once.time = QTime(7, 0);
    once.repeat_days = 0u;
    once.enabled = true;
    AlarmScheduler::dismiss(once, monday.addSecs(60 * 60));
    check(!once.enabled, "dismissing a one-shot alarm disables it");
    check(!once.next_occurrence.isValid(),
          "dismissing a one-shot clears its next occurrence");

    AlarmEntry disabled;
    disabled.enabled = false;
    disabled.next_occurrence = monday;
    check(!AlarmScheduler::is_due(disabled, monday.addSecs(1)),
          "disabled alarms never fire");

    check(AlarmScheduler::repeat_summary(0u) == QStringLiteral("Once"),
          "empty repeat mask is displayed as one-shot");
    check(AlarmScheduler::repeat_summary(0x7Fu) == QStringLiteral("Every day"),
          "all days are summarized as every day");
    check(AlarmScheduler::repeat_summary(0x1Fu) == QStringLiteral("Weekdays"),
          "Monday to Friday are summarized as weekdays");
    check(AlarmScheduler::repeat_summary(0x60u) == QStringLiteral("Weekends"),
          "Saturday and Sunday are summarized as weekends");

    if (failures != 0) {
        std::cerr << failures << " of " << assertions
                  << " Glassinecracks alarm scheduler checks failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "Glassinecracks alarm scheduler: "
              << assertions << " checks passed.\n";
    return EXIT_SUCCESS;
}
