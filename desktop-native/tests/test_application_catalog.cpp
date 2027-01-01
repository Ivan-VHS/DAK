#include "application_catalog.hpp"
#include "application_launcher.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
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
                              QStringLiteral("ventusample-workbench"), QStringLiteral("system-tools"),
                              QStringLiteral("files"),
                              QStringLiteral("notes"), QStringLiteral("calculator")}) {
        if (!catalog.find(id)) {
            std::cerr << "Missing app registry entry: " << id.toStdString() << '\n';
            return 3;
        }
    }
    const ApplicationInfo *office = catalog.find(QStringLiteral("mora-office"));
    if (!office || !office->launchable || office->nativeAction != QStringLiteral("office-suite")) {
        std::cerr << "Mora Office must resolve to its native workbench route.\\n";
        return 17;
    }

    const ApplicationInfo *browser = catalog.find(QStringLiteral("mora-browser"));
    if (!browser) {
        std::cerr << "Mora Browser is missing from the application catalogue.\n";
        return 12;
    }
#ifdef Q_OS_WIN
    const QString browserFileName = QStringLiteral("dak-browser.exe");
#else
    const QString browserFileName = QStringLiteral("dak-browser");
#endif
    const QStringList browserPaths{
        QDir(root).filePath(QStringLiteral("release/bin/") + browserFileName),
        QDir(root).filePath(QStringLiteral("usr/bin/") + browserFileName)
    };
    bool browserReady = false;
    for (const QString &browserPath : browserPaths) {
        const QFileInfo browserInfo(browserPath);
#ifdef Q_OS_WIN
        const bool executable = browserInfo.isFile();
#else
        const bool executable = browserInfo.isFile() && browserInfo.isExecutable();
#endif
        if (executable && !browserInfo.isSymLink()) {
            browserReady = true;
            break;
        }
    }
    if (browserReady && (!browser->launchable || browser->nativeAction != QStringLiteral("browser"))) {
        std::cerr << "Built Mora Browser must be a launchable native application.\n";
        return 13;
    }
    if (!browserReady && (browser->launchable || !browser->nativeAction.isEmpty()
        || browser->state != QStringLiteral("needs-build"))) {
        std::cerr << "Unbuilt Mora Browser must remain visibly unavailable.\n";
        return 14;
    }

    if (catalog.nativeCount() < 30) {
        std::cerr << "Expected native built-in and local-collection apps to be registered.\n";
        return 4;
    }
    for (const QString &id : {QStringLiteral("general-settings"), QStringLiteral("accounts"),
                              QStringLiteral("rescue-scan"), QStringLiteral("emergency"),
                              QStringLiteral("live-wallpapers"), QStringLiteral("personalization")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != QStringLiteral("duck-system-panel")) {
            std::cerr << "Missing Duck system app native route: " << id.toStdString() << '\n';
            return 12;
        }
    }
    const ApplicationInfo *settingsApp = catalog.find(QStringLiteral("settings"));
    if (!settingsApp || !settingsApp->launchable || settingsApp->nativeAction != QStringLiteral("settings")) return 13;

    for (const QString &id : {QStringLiteral("hardware-monitor"),
                              QStringLiteral("driver-manager"),
                              QStringLiteral("gamepad-hardware"),
                              QStringLiteral("audio-routing"),
                              QStringLiteral("ai-inference"),
                              QStringLiteral("virtualization-lab")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != id) return 10;
    }
    for (const QString &id : {QStringLiteral("sovereign-monitor"),
                              QStringLiteral("sovereign-noi-studio"),
                              QStringLiteral("sovereign-manifest-keeper"),
                              QStringLiteral("sovereign-epoch-switcher"),
                              QStringLiteral("sovereign-power-architect"),
                              QStringLiteral("sovereign-shield-commander"),
                              QStringLiteral("sovereign-driver-forge"),
                              QStringLiteral("sovereign-reaper-ide"),
                              QStringLiteral("sovereign-inventory-scout"),
                              QStringLiteral("sovereign-shell-of-sovereignty")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != id) {
            std::cerr << "Missing native Sovereign app route: " << id.toStdString() << '\n';
            return 12;
        }
    }

    for (const QString &id : {QStringLiteral("kavun"), QStringLiteral("kabon"),
                              QStringLiteral("gloverty"), QStringLiteral("unify"),
                              QStringLiteral("po")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != QStringLiteral("native-product")) {
            std::cerr << "Missing native specialist panel: " << id.toStdString() << '\n';
            return 7;
        }
    }
    const ApplicationInfo *illidia = catalog.find(QStringLiteral("illidia"));
    if (!illidia || !illidia->launchable
        || illidia->nativeAction != QStringLiteral("gaming-center")) {
        std::cerr << "Illidia must use the native gaming catalogue, not a generic collection.\n";
        return 17;
    }


    const QMap<QString, QString> expectedActions{
        {QStringLiteral("dak-store"), QStringLiteral("app-catalog-v2")},
        {QStringLiteral("dak-settings"), QStringLiteral("settings-v2")},
        {QStringLiteral("mora-commons"), QStringLiteral("app-catalog-v2")},
        {QStringLiteral("reaper-terminal"), QStringLiteral("terminal")},
        {QStringLiteral("workspaces"), QStringLiteral("workspaces")},
        {QStringLiteral("workspace"), QStringLiteral("control-center")},
        {QStringLiteral("expedition"), QStringLiteral("file-manager")},
        {QStringLiteral("sestem"), QStringLiteral("system-monitor")},
        {QStringLiteral("system-monitor"), QStringLiteral("system-monitor")},
        {QStringLiteral("kavun"), QStringLiteral("gallery")},
        {QStringLiteral("vhs-planet"), QStringLiteral("media-studio")},
        {QStringLiteral("dak-cloud"), QStringLiteral("cloud-backup")},
        {QStringLiteral("setupup"), QStringLiteral("settings-v2")}
    };
    for (auto iterator = expectedActions.constBegin(); iterator != expectedActions.constEnd(); ++iterator) {
        const ApplicationInfo *entry = catalog.find(iterator.key());
        if (!entry || !entry->launchable || entry->nativeAction != iterator.value()) {
            std::cerr << "Missing Mora v3 native action mapping: " << iterator.key().toStdString() << '\n';
            return 12;
        }
    }

    for (const QString &id : {QStringLiteral("exedotexe"), QStringLiteral("runtime")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != QStringLiteral("executable-inspector")) {
            std::cerr << "Missing read-only executable inspector port: " << id.toStdString() << '\n';
            return 9;
        }
    }


    const ApplicationInfo *systemCenter = catalog.find(QStringLiteral("system-tools"));
    if (systemCenter == nullptr || !systemCenter->launchable ||
        systemCenter->nativeAction != QStringLiteral("system-center")) {
        std::cerr << "DAK System Center is not registered as one native Mora application.\n";
        return 12;
    }

    const QString manifestPath = QDir(root).filePath(
        QStringLiteral("system/system-center/manifest.v1.json"));
    QFile manifestFile(manifestPath);
    if (!manifestFile.open(QIODevice::ReadOnly) || manifestFile.size() > 64 * 1024) {
        std::cerr << "DAK System Center manifest is missing or exceeds its size limit.\\n";
        return 13;
    }
    QJsonParseError manifestError;
    const QJsonDocument manifestDocument = QJsonDocument::fromJson(
        manifestFile.readAll(), &manifestError);
    if (manifestError.error != QJsonParseError::NoError || !manifestDocument.isObject()) {
        std::cerr << "DAK System Center manifest is not valid JSON.\\n";
        return 14;
    }
    const QJsonObject manifestObject = manifestDocument.object();
    const QJsonArray moduleEntries = manifestObject.value(QStringLiteral("modules")).toArray();
    if (manifestObject.value(QStringLiteral("schema")).toString()
            != QStringLiteral("dak.system-center.v2")
        || manifestObject.value(QStringLiteral("application")).toObject()
               .value(QStringLiteral("id")).toString() != QStringLiteral("system-tools")
        || moduleEntries.size() != 1) {
        std::cerr << "Duck OneCore must be the only top-level System Center entry.\n";
        return 15;
    }

    const QJsonObject rootModule = moduleEntries.first().toObject();
    const QJsonArray domains = rootModule.value(QStringLiteral("domains")).toArray();
    if (rootModule.value(QStringLiteral("id")).toString() != QStringLiteral("onecore")
        || rootModule.value(QStringLiteral("root_entry_count")).toInt(-1) != 1
        || rootModule.value(QStringLiteral("catalog_manifest")).toString()
            != QStringLiteral("system/onecore/catalogs.v1.json")
        || domains.size() != 10) {
        std::cerr << "The OneCore root or its nested native domains are incomplete.\n";
        return 16;
    }

    QSet<QString> domainIds;
    for (const QJsonValue &value : domains) {
        const QJsonObject domain = value.toObject();
        const QString id = domain.value(QStringLiteral("id")).toString();
        if (id.isEmpty()
            || domainIds.contains(id)
            || domain.value(QStringLiteral("label")).toString().isEmpty()
            || domain.value(QStringLiteral("section")).toString().isEmpty()
            || domain.value(QStringLiteral("backend")).toString().isEmpty()
            || domain.value(QStringLiteral("status")).toString().isEmpty()) {
            std::cerr << "OneCore contains an incomplete or duplicate nested domain.\n";
            return 17;
        }
        domainIds.insert(id);
    }

    const QString federationPath = QDir(root).filePath(
        QStringLiteral("system/onecore/catalogs.v1.json"));
    QFile federationFile(federationPath);
    if (!federationFile.open(QIODevice::ReadOnly) || federationFile.size() > 256 * 1024) {
        std::cerr << "OneCore catalogue federation manifest is missing or exceeds its size limit.\n";
        return 18;
    }
    QJsonParseError federationError;
    const QJsonDocument federationDocument = QJsonDocument::fromJson(
        federationFile.readAll(), &federationError);
    if (federationError.error != QJsonParseError::NoError || !federationDocument.isObject()) {
        std::cerr << "OneCore catalogue federation manifest is not valid JSON.\n";
        return 19;
    }
    const QJsonObject federationObject = federationDocument.object();
    const QJsonObject federationApplication = federationObject.value(
        QStringLiteral("application")).toObject();
    const QJsonArray federationGroups = federationObject.value(
        QStringLiteral("groups")).toArray();
    int catalogueCount = 0;
    for (const QJsonValue &groupValue : federationGroups) {
        catalogueCount += groupValue.toObject()
            .value(QStringLiteral("catalogues")).toArray().size();
    }
    if (federationObject.value(QStringLiteral("schema")).toString()
            != QStringLiteral("dak.onecore.catalog-federation.v1")
        || federationApplication.value(QStringLiteral("id")).toString()
            != QStringLiteral("dak.onecore")
        || federationApplication.value(QStringLiteral("root_entry_count")).toInt(-1) != 1
        || federationGroups.size() != 7 || catalogueCount != 16) {
        std::cerr << "OneCore catalogue federation must contain one root, seven groups and sixteen catalogues.\n";
        return 20;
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

    for (const QString &id : {QStringLiteral("cockos"), QStringLiteral("mora-ai")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || entry->launchable || entry->state != QStringLiteral("not-ported")) {
            std::cerr << "App without a verified native execution target must remain not ported: " << id.toStdString() << '\n';
            return 8;
        }
    }
    const ApplicationInfo *po = catalog.find(QStringLiteral("po"));
    if (!po || !po->launchable || po->nativeAction != QStringLiteral("native-product")) {
        std::cerr << "Po must route to its native command/permission workspace.\n";
        return 18;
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
