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
#include "native_surface_theme.hpp"
#include "native_session_contract.h"

#include <dak/continuum_state.h>

#include <QApplication>
#include <QByteArray>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QLabel>
#include <QMessageBox>
#include <QTextStream>
#include <QMainWindow>
#include <memory>

#include <cstdio>
#include <cstdlib>
#include <cstring>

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

bool hasArgument(int argc, char *argv[], const char *expected)
{
    for (int index = 1; index < argc; ++index) {
        if (std::strcmp(argv[index], expected) == 0) return true;
    }
    return false;
}

uint32_t providerOwner(const char *environmentName)
{
    const char *value = std::getenv(environmentName);
    if (value != nullptr && std::strcmp(value, "duck") == 0)
        return static_cast<uint32_t>(DAK_SESSION_PROVIDER_DAK);
    if (value != nullptr && std::strcmp(value, "host") == 0)
        return static_cast<uint32_t>(DAK_SESSION_PROVIDER_HOST);
    return static_cast<uint32_t>(DAK_SESSION_PROVIDER_UNSPECIFIED);
}

dak_native_session_status validateDuckSessionHandoff()
{
    const char *mode = std::getenv("DAK_SESSION_MODE");
    if (mode == nullptr || std::strcmp(mode, "duck-native") != 0)
        return DAK_NATIVE_SESSION_BAD_MODE;

    uint32_t flags = 0U;
    if (std::getenv("DISPLAY") != nullptr || std::getenv("WAYLAND_SOCKET") != nullptr)
        flags |= DAK_NATIVE_SESSION_FLAG_HOST_DISPLAY_VISIBLE;
    const char *allowFallback = std::getenv("DAK_SESSION_ALLOW_HOST_FALLBACK");
    if (allowFallback != nullptr && std::strcmp(allowFallback, "0") != 0)
        flags |= DAK_NATIVE_SESSION_FLAG_HOST_FALLBACK_ALLOWED;

    dak_native_session_config config = {
        static_cast<uint32_t>(sizeof(dak_native_session_config)),
        DAK_NATIVE_SESSION_ABI_VERSION,
        DAK_NATIVE_SESSION_MODE_DUCK_NATIVE,
        providerOwner("DAK_DISPLAY_OWNER"),
        providerOwner("DAK_INPUT_OWNER"),
        providerOwner("DAK_COMPOSITOR_OWNER"),
        flags,
        std::getenv("XDG_RUNTIME_DIR"),
        std::getenv("WAYLAND_DISPLAY")
    };
    return dak_native_session_validate(&config);
}

bool configureDuckSessionQtPlatform()
{
    if (!qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("wayland"))) {
        std::fprintf(stderr, "Mora: could not select the required Qt Wayland platform plugin.\n");
        return false;
    }
    if (!qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", QByteArrayLiteral("1")) ||
        !qputenv("XDG_SESSION_TYPE", QByteArrayLiteral("wayland"))) {
        std::fprintf(stderr, "Mora: could not configure the Duck Wayland session environment.\n");
        return false;
    }
    return true;
}
}

int main(int argc, char *argv[])
{
    const bool duckNativeSession = hasArgument(argc, argv, "--duck-native-session");
    const bool duckSessionCheck = hasArgument(argc, argv, "--duck-session-check");

    if (duckNativeSession || duckSessionCheck) {
        const dak_native_session_status status = validateDuckSessionHandoff();
        if (status != DAK_NATIVE_SESSION_OK) {
            std::fprintf(stderr, "Mora Duck session handoff rejected (%s).\n",
                         dak_native_session_status_name(status));
            return 11;
        }
        if (duckSessionCheck) {
            std::puts("Mora Duck native session handoff is valid.");
            return 0;
        }
        if (!configureDuckSessionQtPlatform()) return 12;
    }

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
    if (duckNativeSession && QApplication::platformName() != QStringLiteral("wayland")) {
        std::fprintf(stderr,
                     "Mora: Duck native session requires Qt's Wayland platform; host fallback is disabled.\n");
        return 13;
    }

    dak::ui::applyNativeSurfaceTheme(app);
    QApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QApplication::setApplicationName(QStringLiteral("Mora"));
    QApplication::setApplicationDisplayName(QStringLiteral("Mora · Duck Native Desktop"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral(
        "Mora desktop shell. --duck-native-session connects to the Duck-owned Wayland session."));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption rootOption({QStringLiteral("r"), QStringLiteral("root")},
        QStringLiteral("Duck package root containing mora/, catalogs/ and federation."),
        QStringLiteral("path"));
    QCommandLineOption validateOption(QStringLiteral("validate-catalog"),
        QStringLiteral("Load and validate the native app catalog, then exit."));
    QCommandLineOption smokeOption(QStringLiteral("smoke-test"),
        QStringLiteral("Create the native shell offscreen and exit."));
    QCommandLineOption fullscreenOption(QStringLiteral("fullscreen"),
        QStringLiteral("Open the desktop full-screen."));
    QCommandLineOption classicOption(QStringLiteral("classic-desktop"),
        QStringLiteral("Open the earlier compact Mora desktop instead of the Blackline shell."));
    QCommandLineOption duckNativeOption(QStringLiteral("duck-native-session"),
        QStringLiteral("Join the Duck-owned Wayland session; never fall back to the host window system."));
    QCommandLineOption duckSessionCheckOption(QStringLiteral("duck-session-check"),
        QStringLiteral("Validate the Duck native session handoff and exit."));
    parser.addOption(rootOption);
    parser.addOption(validateOption);
    parser.addOption(smokeOption);
    parser.addOption(controlCenterSmokeOption);
    parser.addOption(fullscreenOption);
    parser.addOption(classicOption);
    parser.addOption(duckNativeOption);
    parser.addOption(duckSessionCheckOption);
    parser.process(app);

    const QString root = parser.isSet(rootOption)
        ? QFileInfo(parser.value(rootOption)).canonicalFilePath()
        : discoverRoot(QCoreApplication::applicationFilePath());
    if (root.isEmpty()) {
        QMessageBox::critical(nullptr, QStringLiteral("Duck"),
            QStringLiteral("Не найден каталог Duck. Укажи --root PATH или установи приложение рядом с системным пакетом."));
        return 2;
    }

    MoraTheme::apply(app, root);

    ApplicationCatalog catalog;
    QString error;
    if (!ApplicationCatalog::load(root, &catalog, &error)) {
        QMessageBox::critical(nullptr, QStringLiteral("Mora · Catalog error"), error);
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

    std::unique_ptr<QMainWindow> window;
    bool shellContractSatisfied = false;
    if (parser.isSet(classicOption)) {
        auto classic = std::make_unique<DesktopWindow>(std::move(catalog), continuum);
        shellContractSatisfied = classic->shellContractSatisfied();
        window = std::move(classic);
    } else {
        auto blackline = std::make_unique<BlacklineShellWindow>(std::move(catalog), continuum);
        shellContractSatisfied = blackline->shellContractSatisfied();
        window = std::move(blackline);
    }
    if (parser.isSet(smokeOption) && !shellContractSatisfied) {
        dak_global_state_destroy(continuum);
        return 4;
    }
    if (duckNativeSession) {
        window->setWindowTitle(QStringLiteral("Mora"));
        window->showFullScreen();
    } else {
        window->showMaximized();
        if (parser.isSet(fullscreenOption)) window->showFullScreen();
    }
    if (parser.isSet(smokeOption)) QTimer::singleShot(250, &app, &QApplication::quit);
    const int exitCode = app.exec();
    dak_global_state_destroy(continuum);
    return exitCode;
}
