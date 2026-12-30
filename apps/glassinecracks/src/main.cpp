#include "browser_window.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QStandardPaths>

int main(int argc, char* argv[]) {
    QCoreApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("ivan-vhs.local"));
    QCoreApplication::setApplicationName(QStringLiteral("Glassinecracks"));

    QApplication application(argc, argv);
    QStandardPaths::setTestModeEnabled(false);

    glassinecracks::BrowserWindow window;
    window.show();
    return application.exec();
}
