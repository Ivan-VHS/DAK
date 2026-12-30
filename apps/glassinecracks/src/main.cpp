#include "alarm_clock_window.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QIcon>

int main(int argc, char* argv[]) {
    QCoreApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("ivan-vhs.local"));
    QCoreApplication::setApplicationName(QStringLiteral("Glassinecracks"));

    QApplication application(argc, argv);
    application.setQuitOnLastWindowClosed(false);
    application.setApplicationDisplayName(QStringLiteral("Glassinecracks"));
    application.setWindowIcon(QIcon::fromTheme(QStringLiteral("alarm-clock")));

    glassinecracks::AlarmClockWindow window;
    window.show();
    return application.exec();
}
