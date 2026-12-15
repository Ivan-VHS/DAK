#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef WINVER
#define WINVER 0x0A00
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#endif

#include "application_catalog.hpp"
#include "desktop_window.hpp"

#include <dak/continuum_state.h>

#include <QApplication>
#include <QFont>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QTimer>
#include <QTextStream>

#ifndef DUCKOS_SOURCE_ROOT
#define DUCKOS_SOURCE_ROOT "."
#endif

namespace {
QString discoverRoot(const QString &executablePath)
{
    const QString envRoot = qEnvironmentVariable("DUCKOS_ROOT");
    if (!envRoot.isEmpty() && QFileInfo(QDir(envRoot).filePath(QStringLiteral("mora/apps.json"))).isFile())
        return QFileInfo(envRoot).canonicalFilePath();

    QDir candidate = QFileInfo(executablePath).absoluteDir();
    for (int depth = 0; depth < 7; ++depth) {
        if (QFileInfo(candidate.filePath(QStringLiteral("mora/apps.json"))).isFile()
            && QFileInfo(candidate.filePath(QStringLiteral("catalogs/native-launchers.v1.json"))).isFile())
            return candidate.canonicalPath();
        if (!candidate.cdUp()) break;
    }
    const QString sourceRoot = QString::fromUtf8(DUCKOS_SOURCE_ROOT);
    if (QFileInfo(QDir(sourceRoot).filePath(QStringLiteral("mora/apps.json"))).isFile())
        return QFileInfo(sourceRoot).canonicalFilePath();
    return {};
}
}

int main(int argc, char *argv[])
{
#ifdef _WIN32
    // Establish Per-Monitor-V2 awareness before Qt creates QApplication or
    // any native HWND. Access denied can mean an executable manifest already
    // selected the process context; the live-window test verifies the result.
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)
        && GetLastError() != ERROR_ACCESS_DENIED) {
        return 10;
    }
#endif

    QApplication app(argc, argv);
    QFont interfaceFont = app.font();
    interfaceFont.setPointSize(10);
    app.setFont(interfaceFont);
    QApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QApplication::setApplicationName(QStringLiteral("Mora Native Desktop"));
    QApplication::setApplicationDisplayName(QStringLiteral("Mora · DAK Native Desktop"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Native Qt desktop shell for DAK. It does not embed a browser or WebView."));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption rootOption({QStringLiteral("r"), QStringLiteral("root")},
        QStringLiteral("DAK package root containing mora/, catalogs/ and federation/."), QStringLiteral("path"));
    QCommandLineOption validateOption(QStringLiteral("validate-catalog"), QStringLiteral("Load and validate the native app catalog, then exit."));
    QCommandLineOption smokeOption(QStringLiteral("smoke-test"), QStringLiteral("Create the native shell offscreen and exit."));
    QCommandLineOption verifyShellOption(QStringLiteral("verify-shell"), QStringLiteral("Verify the required native MORA desktop regions and navigation."));
    QCommandLineOption fullscreenOption(QStringLiteral("fullscreen"), QStringLiteral("Open the desktop full-screen."));
    parser.addOption(rootOption);
    parser.addOption(validateOption);
    parser.addOption(smokeOption);
    parser.addOption(verifyShellOption);
    parser.addOption(fullscreenOption);
    parser.process(app);

    const QString root = parser.isSet(rootOption)
        ? QFileInfo(parser.value(rootOption)).canonicalFilePath()
        : discoverRoot(QCoreApplication::applicationFilePath());
    if (root.isEmpty()) {
        QMessageBox::critical(nullptr, QStringLiteral("DAK"),
            QStringLiteral("Не найден каталог DAK. Укажи --root PATH или установи приложение рядом с пакетом DAK."));
        return 2;
    }

    ApplicationCatalog catalog;
    QString error;
    if (!ApplicationCatalog::load(root, &catalog, &error)) {
        QMessageBox::critical(nullptr, QStringLiteral("DAK · Catalog error"), error);
        return 2;
    }
    if (parser.isSet(validateOption)) {
        QTextStream output(stdout);
        output << QStringLiteral("DAK native catalog: %1 apps, %2 built-in modules, %3 external launchers.")
            .arg(catalog.applications().size()).arg(catalog.nativeCount()).arg(catalog.launchableCount()) << Qt::endl;
        for (const ApplicationInfo &entry : catalog.applications()) {
            if (entry.launchKind == QStringLiteral("process") || entry.launchKind == QStringLiteral("python-script")) {
                output << entry.id << " = " << (entry.launchable ? QStringLiteral("READY") : QStringLiteral("NOT_READY"))
                       << " (" << entry.target << ")" << Qt::endl;
            }
        }
        return 0;
    }

    dak_global_state_store *continuum = dak_global_state_create(1u);
    if (continuum == nullptr) {
        QMessageBox::critical(nullptr, QStringLiteral("Mora"), QStringLiteral("Не удалось создать нативное пространство состояния."));
        return 3;
    }

    DesktopWindow window(std::move(catalog), continuum);
    if (parser.isSet(verifyShellOption)) {
        const bool valid = window.shellContractSatisfied();
        if (!valid) {
            QTextStream(stderr) << QStringLiteral("DAK native MORA shell: FAILED") << Qt::endl;
            dak_global_state_destroy(continuum);
            return 4;
        }
        QTextStream(stdout) << QStringLiteral("DAK native MORA shell: PASS") << Qt::endl;
        dak_global_state_destroy(continuum);
        return 0;
    }

    window.showMaximized();
    if (parser.isSet(fullscreenOption)) window.showFullScreen();
    if (parser.isSet(smokeOption)) QTimer::singleShot(250, &app, &QApplication::quit);
    const int exitCode = app.exec();
    dak_global_state_destroy(continuum);
    return exitCode;
}
