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
#include "blackline_shell.hpp"

#include <dak/continuum_state.h>

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QLabel>
#include <QMessageBox>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>

#ifndef DAK_SOURCE_ROOT
#define DAK_SOURCE_ROOT "."
#endif

namespace {
QString discoverRoot(const QString &executablePath)
{
    QString envRoot = qEnvironmentVariable("DAK_ROOT");
    if (envRoot.isEmpty()) envRoot = qEnvironmentVariable("DUCKOS_ROOT"); // Compatibility with existing launch scripts.
    if (!envRoot.isEmpty() && QFileInfo(QDir(envRoot).filePath(QStringLiteral("mora/apps.json"))).isFile())
        return QFileInfo(envRoot).canonicalFilePath();

    QDir candidate = QFileInfo(executablePath).absoluteDir();
    for (int depth = 0; depth < 7; ++depth) {
        if (QFileInfo(candidate.filePath(QStringLiteral("mora/apps.json"))).isFile()
            && QFileInfo(candidate.filePath(QStringLiteral("catalogs/native-launchers.v1.json"))).isFile())
            return candidate.canonicalPath();
        if (!candidate.cdUp()) break;
    }
    const QString sourceRoot = QString::fromUtf8(DAK_SOURCE_ROOT);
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
    // Keep the platform family, but do not inherit unusually tiny theme defaults.
    interfaceFont.setPointSizeF(qMax(10.5, interfaceFont.pointSizeF()));
    interfaceFont.setStyleHint(QFont::SansSerif);
    app.setFont(interfaceFont);
    QSettings desktopSettings(QStringLiteral("Ivan-VHS"), QStringLiteral("DuckOS Native Desktop"));
    const bool reducedMotion = desktopSettings.value(
        QStringLiteral("appearance/reduced-motion"), false).toBool();
    QApplication::setEffectEnabled(Qt::UI_AnimateMenu, !reducedMotion);
    QApplication::setEffectEnabled(Qt::UI_AnimateCombo, !reducedMotion);
    QApplication::setEffectEnabled(Qt::UI_AnimateTooltip, !reducedMotion);
    QApplication::setEffectEnabled(Qt::UI_FadeTooltip, !reducedMotion);
    QApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QApplication::setApplicationName(QStringLiteral("DAK Desktop"));
    QApplication::setApplicationDisplayName(QStringLiteral("Mora · DAK Desktop"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Native Qt desktop shell for Duck. It does not embed a browser or WebView."));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption rootOption({QStringLiteral("r"), QStringLiteral("root")},
        QStringLiteral("Duck package root containing mora/, catalogs/ and federation/."), QStringLiteral("path"));
    QCommandLineOption validateOption(QStringLiteral("validate-catalog"), QStringLiteral("Load and validate the native app catalog, then exit."));
    QCommandLineOption smokeOption(QStringLiteral("smoke-test"), QStringLiteral("Create the native shell offscreen and verify its essential controls."));
    QCommandLineOption fullscreenOption(QStringLiteral("fullscreen"), QStringLiteral("Open the desktop full-screen."));
    QCommandLineOption classicOption(QStringLiteral("classic-desktop"), QStringLiteral("Open the earlier compact Mora desktop instead of the Blackline shell."));
    parser.addOption(rootOption);
    parser.addOption(validateOption);
    parser.addOption(smokeOption);
    parser.addOption(fullscreenOption);
    parser.addOption(classicOption);
    parser.process(app);

    const QString root = parser.isSet(rootOption)
        ? QFileInfo(parser.value(rootOption)).canonicalFilePath()
        : discoverRoot(QCoreApplication::applicationFilePath());
    if (root.isEmpty()) {
        const QString message = QStringLiteral("Не найден каталог DAK. Укажи --root PATH или установи приложение рядом с пакетом DAK.");
        if (parser.isSet(validateOption)) {
            QTextStream errorOutput(stderr);
            errorOutput << message << Qt::endl;
            return 2;
        }
        QMessageBox::critical(nullptr, QStringLiteral("DAK"), message);
        return 2;
    }

    MoraTheme::apply(app, root);

    ApplicationCatalog catalog;
    QString error;
    if (!ApplicationCatalog::load(root, &catalog, &error)) {
        if (parser.isSet(validateOption)) {
            QTextStream errorOutput(stderr);
            errorOutput << QStringLiteral("Catalog validation failed: ") << error << Qt::endl;
            return 2;
        }
        QMessageBox::critical(nullptr, QStringLiteral("DAK · Catalog error"), error);
        return 2;
    }
    if (parser.isSet(validateOption)) {
        QTextStream output(stdout);
        output << QStringLiteral("Duck native catalog: %1 apps, %2 built-in modules, %3 external launchers.")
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
        QMessageBox::critical(nullptr, QStringLiteral("DAK BLACKLINE"), QStringLiteral("Не удалось создать нативное пространство состояния."));
        return 3;
    }

    BlacklineShellWindow window(std::move(catalog), continuum);
    window.showMaximized();
    if (parser.isSet(fullscreenOption)) window.showFullScreen();
    if (parser.isSet(smokeOption)) {
        const bool chromeReady = window.findChild<QToolButton *>(QStringLiteral("startButton")) != nullptr
            && window.findChild<QWidget *>(QStringLiteral("desktopCanvas")) != nullptr
            && window.findChild<QWidget *>(QStringLiteral("desktopIconGrid")) != nullptr
            && window.findChild<QLabel *>(QStringLiteral("clock")) != nullptr
            && window.findChildren<QToolButton *>(QStringLiteral("workspaceButton")).size() == 4;
        if (!chromeReady) {
            QTextStream(stderr) << QStringLiteral("DAK desktop shell smoke: required shell controls are missing.") << Qt::endl;
            dak_global_state_destroy(continuum);
            return 4;
        }
        QTextStream(stdout) << QStringLiteral("DAK native desktop shell smoke: PASS") << Qt::endl;
        QTimer::singleShot(250, &app, &QApplication::quit);
    }
    const int exitCode = app.exec();
    dak_global_state_destroy(continuum);
    return exitCode;
}
