#include "rcc_usage_journal.h"

#include <QCoreApplication>
#include <QSettings>
#include <QTemporaryDir>

#include <cassert>
#include <iostream>

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    QTemporaryDir temporary;
    assert(temporary.isValid());

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temporary.path());
    QCoreApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QCoreApplication::setApplicationName(QStringLiteral("Duck Mora"));

    RccUsageJournal &journal = RccUsageJournal::instance();
    journal.setEnabled(true);
    journal.clear();

    journal.record(QStringLiteral("cockos"), QStringLiteral("window.open"));
    journal.record(QStringLiteral("cockos"), QStringLiteral("window.open"));
    journal.record(QStringLiteral("cockos"), QStringLiteral("surface.missing"));
    journal.record(QStringLiteral("audio-routing"), QStringLiteral("action.failed"));
    journal.record(QStringLiteral("../outside"), QStringLiteral("window.open"));
    journal.record(QStringLiteral("cockos"), QStringLiteral("shell.command"));

    const QVector<RccUsageAggregate> beforePause = journal.aggregate();
    assert(beforePause.size() == 2);
    assert(beforePause[0].surfaceId == QStringLiteral("cockos"));
    assert(beforePause[0].opens == 2);
    assert(beforePause[0].missingSurfaces == 1);
    assert(beforePause[1].surfaceId == QStringLiteral("audio-routing"));
    assert(beforePause[1].failedActions == 1);
    assert(journal.storedEventCount() == 4);

    journal.setEnabled(false);
    journal.record(QStringLiteral("cockos"), QStringLiteral("window.open"));
    assert(journal.storedEventCount() == 4);

    journal.setEnabled(true);
    journal.clear();
    assert(journal.aggregate().isEmpty());
    assert(journal.storedEventCount() == 0);

    std::cout << "Duck RCC usage journal tests passed.\n";
    return 0;
}
