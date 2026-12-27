#include "control_center_dialog.hpp"

#include <QApplication>
#include <QDir>
#include <iostream>

#ifndef VENTUSAMPLE_TEST_ROOT
#error "VENTUSAMPLE_TEST_ROOT must point to the source checkout."
#endif

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    const QString sourceRoot = QDir(QStringLiteral(VENTUSAMPLE_TEST_ROOT)).canonicalPath();
    if (sourceRoot.isEmpty()) {
        std::cerr << "Control Center test source root is unavailable.\n";
        return 1;
    }

    const QString discoveredRoot = ControlCenterDialog::discoverRepositoryRoot();
    if (discoveredRoot.isEmpty()) {
        std::cerr << "Control Center could not discover the repository root.\n";
        return 1;
    }

    ControlCenterDialog dialog(sourceRoot);
    if (!dialog.isValid()) {
        std::cerr << "Control Center rejected the catalogue: "
                  << dialog.errorString().toStdString() << '\n';
        return 1;
    }
    if (dialog.componentCount() <= 0) {
        std::cerr << "Control Center catalogue has no components.\n";
        return 1;
    }

    ControlCenterDialog bundledDialog(QString(), nullptr);
    if (!bundledDialog.isValid() || bundledDialog.hasLocalRepository() ||
        bundledDialog.componentCount() != dialog.componentCount()) {
        std::cerr << "Embedded portable Control Center catalogue failed: "
                  << bundledDialog.errorString().toStdString() << '\n';
        return 1;
    }

    dialog.show();
    app.processEvents();
    if (!dialog.isVisible()) {
        std::cerr << "Control Center did not become visible.\n";
        return 1;
    }

    std::cout << "VentuSample native Control Center: PASS ("
              << dialog.componentCount() << " components)\n";
    return 0;
}
