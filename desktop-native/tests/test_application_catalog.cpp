#include "application_catalog.hpp"
#include "application_launcher.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSysInfo>
#include <QTemporaryDir>
#include <iostream>

#ifndef DAK_SOURCE_ROOT
#define DAK_SOURCE_ROOT "."
#endif

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    Q_UNUSED(app);

    const QString root = QString::fromUtf8(DAK_SOURCE_ROOT);
    ApplicationCatalog catalog;
    QString error;
    if (!ApplicationCatalog::load(root, &catalog, &error)) {
        std::cerr << error.toStdString() << '\n';
        return 1;
    }
    if (catalog.desktopApplications().size() != 1
        || catalog.desktopApplications().first().id != QStringLiteral("dak-system")) {
        std::cerr << "Expected exactly one top-level desktop application: DAK System.\\n";
        return 20;
    }
    const ApplicationInfo *system = catalog.find(QStringLiteral("dak-system"));
    if (!system || !system->launchable || system->nativeAction != QStringLiteral("dak-system-center")) {
        std::cerr << "DAK System composition root is not launchable.\\n";
        return 21;
    }
    if (catalog.applications().size() < 30) {
        std::cerr << "Expected the full Mora historical app registry.\n";
        return 2;
    }
    for (const QString &id : {QStringLiteral("cockos"), QStringLiteral("kabon"),
                              QStringLiteral("orriganize"), QStringLiteral("red-sparrow"),
                              QStringLiteral("mora-ai"), QStringLiteral("reaper-workbench"),
                              QStringLiteral("pytyliki-workbench"), QStringLiteral("oplague-workbench"),
                              QStringLiteral("ventusample-workbench"), QStringLiteral("kaskad-research-workbench"), QStringLiteral("files"),
                              QStringLiteral("notes"), QStringLiteral("calculator")}) {
        if (!catalog.find(id)) {
            std::cerr << "Missing app registry entry: " << id.toStdString() << '\n';
            return 3;
        }
    }
    const ApplicationInfo *kaskad = catalog.find(QStringLiteral("kaskad-research-workbench"));
    if (!kaskad || !kaskad->launchable
        || kaskad->launchKind != QStringLiteral("static-document")
        || kaskad->target != QStringLiteral("projects/kaskad/site/index.html")) {
        std::cerr << "Kaskad must be available as a package-contained read-only research portal.\\n";
        return 12;
    }

    if (catalog.nativeCount() < 30) {
        std::cerr << "Expected native built-in and local-collection apps to be registered.\n";
        return 4;
    }
    const ApplicationInfo *reaperStudio = catalog.find(QStringLiteral("reaper-workbench"));
    if (!reaperStudio
        || reaperStudio->launchKind != QStringLiteral("python-script")
        || reaperStudio->target != QStringLiteral("projects/reaper/reaper_desktop.py")
        || reaperStudio->workingDirectory != QStringLiteral("projects/reaper")
        || !reaperStudio->pythonArguments.isEmpty()) {
        std::cerr << "Reaper must resolve to the Studio entry point, not the C17 capability CLI.\\n";
        return 12;
    }
    if (reaperStudio->launchable) {
        ApplicationLauncher reaperLauncher(root);
        if (reaperLauncher.resolveTarget(*reaperStudio, &error).isEmpty()) {
            std::cerr << "Reaper Studio entry point failed package-boundary validation: "
                      << error.toStdString() << '\n';
            return 13;
        }
    }

    for (const QString &id : {QStringLiteral("hardware-monitor"),
                              QStringLiteral("driver-manager"),
                              QStringLiteral("gamepad-hardware"),
                              QStringLiteral("audio-routing"),
                              QStringLiteral("ai-inference"),
                              QStringLiteral("virtualization-lab")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != id) return 10;
    }

    const ApplicationInfo *vmCenter = catalog.find(QStringLiteral("vm-center"));
    if (!vmCenter || !vmCenter->launchable
        || vmCenter->nativeAction != QStringLiteral("virtual-machine-center")) {
        std::cerr << "Virtual Machine Center is not registered as a native host app.\n";
        return 12;
    }
    for (const QString &id : {QStringLiteral("kavun"), QStringLiteral("kabon"),
                              QStringLiteral("gloverty"), QStringLiteral("illidia"),
                              QStringLiteral("unify"), QStringLiteral("olaab"),
                              QStringLiteral("seu-beu"), QStringLiteral("love-il"),
                              QStringLiteral("poi"), QStringLiteral("poi-2"),
                              QStringLiteral("po-2"), QStringLiteral("gamecharager"),
                              QStringLiteral("red-sparrow")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != QStringLiteral("local-collection")) {
            std::cerr << "Missing native local collection port: " << id.toStdString() << '\n';
            return 7;
        }
    }

    for (const QString &id : {QStringLiteral("exedotexe"), QStringLiteral("runtime")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != QStringLiteral("executable-inspector")) {
            std::cerr << "Missing read-only executable inspector port: " << id.toStdString() << '\n';
            return 9;
        }
    }

    const ApplicationInfo *potreby = catalog.find(QStringLiteral("potreby"));
    if (!potreby || potreby->category != QStringLiteral("Games")
        || (potreby->state != QStringLiteral("needs-build") && potreby->state != QStringLiteral("ready"))) {
        std::cerr << "Potreby must be registered as a package-bounded game workbench.\\n";
        return 12;
    }

    QTemporaryDir packageRoot;
    if (!packageRoot.isValid()) return 5;
    const QString safeFolder = QDir(packageRoot.path()).filePath(QStringLiteral("release/bin"));
    if (!QDir().mkpath(safeFolder)) return 6;
    QFile safeFile(QDir(safeFolder).filePath(QStringLiteral("sample.exe")));
    if (!safeFile.open(QIODevice::WriteOnly) || safeFile.write("stub") != 4) return 7;
    safeFile.close();
    ApplicationInfo safe;
    safe.id = QStringLiteral("safe");
    safe.name = QStringLiteral("Safe launcher");
    safe.target = QStringLiteral("release/bin/sample.exe");
    safe.launchKind = QStringLiteral("python-script");
    safe.launchable = true;
    ApplicationLauncher safeLauncher(packageRoot.path());
    if (safeLauncher.resolveTarget(safe, &error).isEmpty()) {
        std::cerr << "Package-contained path was incorrectly rejected: " << error.toStdString() << '\n';
        return 10;
    }

    QTemporaryDir unsafeRoot;
    if (!unsafeRoot.isValid()) return 11;
    ApplicationInfo bad;
    bad.id = QStringLiteral("bad");
    bad.name = QStringLiteral("Bad launcher");
    bad.target = QStringLiteral("../outside");
    bad.launchable = true;
    ApplicationLauncher launcher(unsafeRoot.path());
    if (!launcher.resolveTarget(bad, &error).isEmpty()) {
        std::cerr << "Path traversal was not rejected.\n";
        return 6;
    }

    for (const QString &id : {QStringLiteral("cockos"), QStringLiteral("po"), QStringLiteral("mora-ai")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || entry->launchable || entry->state != QStringLiteral("not-ported")) {
            std::cerr << "Large legacy app must remain explicitly not ported: " << id.toStdString() << '\n';
            return 8;
        }
    }

    // DAK user-space app registry is discovered dynamically and only after
    // checking publisher provenance, host target, marker and all installed hashes.
    QTemporaryDir installedRoot;
    if (!installedRoot.isValid()) return 12;
#ifdef Q_OS_WIN
    const QString testOs = QStringLiteral("windows");
#elif defined(Q_OS_MACOS)
    const QString testOs = QStringLiteral("macos");
#else
    const QString testOs = QStringLiteral("linux");
#endif
    QString testArch = QSysInfo::currentCpuArchitecture().toLower();
    if (testArch == QStringLiteral("amd64") || testArch == QStringLiteral("x64")) testArch = QStringLiteral("x86_64");
    if (testArch == QStringLiteral("arm64")) testArch = QStringLiteral("aarch64");
    if (testArch == QStringLiteral("i386") || testArch == QStringLiteral("i686")) testArch = QStringLiteral("x86");
    const QString testTarget = testOs + QLatin1Char('-') + testArch;

    const QString appId = QStringLiteral("sample-app");
    const QString version = QStringLiteral("1.0.0");
    const QString packageRelative = QStringLiteral("apps/sample-app/versions/1.0.0");
    const QString packageRoot = QDir(installedRoot.path()).filePath(packageRelative);
    const QString packageBin = QDir(packageRoot).filePath(QStringLiteral("bin"));
    if (!QDir().mkpath(packageBin)) return 13;
    const QString appBinaryPath = QDir(packageBin).filePath(QStringLiteral("sample-app"));
    QFile appBinary(appBinaryPath);
    if (!appBinary.open(QIODevice::WriteOnly) || appBinary.write("verified-app") != 12) return 14;
    appBinary.close();
#ifndef Q_OS_WIN
    if (!appBinary.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner)) return 15;
#endif
    QFile hashInput(appBinaryPath);
    if (!hashInput.open(QIODevice::ReadOnly)) return 16;
    const QString appDigest = QString::fromLatin1(QCryptographicHash::hash(hashInput.readAll(), QCryptographicHash::Sha256).toHex());
    hashInput.close();

    QJsonObject files;
    files.insert(QStringLiteral("bin/sample-app"), appDigest);
    QJsonObject symlinks;
    QJsonObject marker;
    marker.insert(QStringLiteral("schema"), QStringLiteral("dak.ivhs.installed-package.v1"));
    marker.insert(QStringLiteral("package_id"), appId);
    marker.insert(QStringLiteral("name"), QStringLiteral("Sample IVHS App"));
    marker.insert(QStringLiteral("version"), version);
    marker.insert(QStringLiteral("repository"), QStringLiteral("Ivan-VHS/Reaper"));
    marker.insert(QStringLiteral("target"), testTarget);
    marker.insert(QStringLiteral("sha256"), QString(64, QLatin1Char('a')));
    marker.insert(QStringLiteral("release_sequence"), 1);
    marker.insert(QStringLiteral("security_epoch"), 1);
    marker.insert(QStringLiteral("entrypoint"), QStringLiteral("bin/sample-app"));
    marker.insert(QStringLiteral("arguments"), QJsonArray{});
    marker.insert(QStringLiteral("files"), files);
    marker.insert(QStringLiteral("symlinks"), symlinks);
    marker.insert(QStringLiteral("provenance"), QStringLiteral("github-artifact-attestation-verified"));
    marker.insert(QStringLiteral("installed_at"), 1);
    QFile markerFile(QDir(packageRoot).filePath(QStringLiteral(".dak-app-package.json")));
    if (!markerFile.open(QIODevice::WriteOnly)
        || markerFile.write(QJsonDocument(marker).toJson(QJsonDocument::Indented)) <= 0) return 17;
    markerFile.close();

    QJsonObject versionRecord;
    versionRecord.insert(QStringLiteral("version"), version);
    versionRecord.insert(QStringLiteral("target"), testTarget);
    versionRecord.insert(QStringLiteral("repository"), QStringLiteral("Ivan-VHS/Reaper"));
    versionRecord.insert(QStringLiteral("sha256"), QString(64, QLatin1Char('a')));
    versionRecord.insert(QStringLiteral("release_sequence"), 1);
    versionRecord.insert(QStringLiteral("path"), packageRelative);
    versionRecord.insert(QStringLiteral("entrypoint"), QStringLiteral("bin/sample-app"));
    versionRecord.insert(QStringLiteral("arguments"), QJsonArray{});
    QJsonArray versions;
    versions.push_back(versionRecord);
    QJsonObject packageRecord;
    packageRecord.insert(QStringLiteral("package_id"), appId);
    packageRecord.insert(QStringLiteral("name"), QStringLiteral("Sample IVHS App"));
    packageRecord.insert(QStringLiteral("current_version"), version);
    packageRecord.insert(QStringLiteral("current_sequence"), 1);
    packageRecord.insert(QStringLiteral("minimum_security_epoch"), 1);
    packageRecord.insert(QStringLiteral("versions"), versions);
    packageRecord.insert(QStringLiteral("history"), QJsonArray{});
    QJsonObject registry;
    registry.insert(QStringLiteral("schema"), QStringLiteral("dak.ivhs.app-install-state.v1"));
    registry.insert(QStringLiteral("packages"), QJsonArray{packageRecord});
    const QString registryDirectory = QDir(installedRoot.path()).filePath(QStringLiteral(".dak"));
    if (!QDir().mkpath(registryDirectory)) return 18;
    QFile registryFile(QDir(registryDirectory).filePath(QStringLiteral("installed-apps.v1.json")));
    if (!registryFile.open(QIODevice::WriteOnly)
        || registryFile.write(QJsonDocument(registry).toJson(QJsonDocument::Indented)) <= 0) return 19;
    registryFile.close();

    qputenv("DAK_APPLICATION_ROOT", installedRoot.path().toUtf8());
    ApplicationCatalog installedCatalog;
    if (!ApplicationCatalog::load(root, &installedCatalog, &error)) {
        std::cerr << "Verified application discovery failed: " << error.toStdString() << '\n';
        return 20;
    }
    const ApplicationInfo *installed = installedCatalog.find(appId);
    if (!installed || !installed->installedPackage || !installed->launchable
        || installed->packageVersion != version || installed->packageRepository != QStringLiteral("Ivan-VHS/Reaper")
        || installed->packageTarget != testTarget || installed->packageRoot != QFileInfo(packageRoot).canonicalFilePath()) {
        std::cerr << "MORA did not register the verified DAK app package.\n";
        return 21;
    }
    ApplicationLauncher installedLauncher(root);
    if (installedLauncher.resolveTarget(*installed, &error).isEmpty()) {
        std::cerr << "MORA could not resolve a DAK user-space package: " << error.toStdString() << '\n';
        return 22;
    }

    QFile altered(appBinaryPath);
    if (!altered.open(QIODevice::WriteOnly | QIODevice::Truncate) || altered.write("tampered-app") <= 0) return 23;
    altered.close();
    ApplicationCatalog tamperedCatalog;
    if (ApplicationCatalog::load(root, &tamperedCatalog, &error)) {
        std::cerr << "MORA accepted an installed application after its file hash changed.\n";
        return 24;
    }
    qunsetenv("DAK_APPLICATION_ROOT");

    std::cout << "Native app catalog passed: " << catalog.applications().size()
              << " entries, " << catalog.nativeCount() << " built-in modules, "
              << catalog.launchableCount() << " host launchers.\n";
    return 0;
}
