#include "application_catalog.hpp"
#include "application_launcher.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMap>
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
                              QStringLiteral("ventusample-workbench"), QStringLiteral("files"),
                              QStringLiteral("notes"), QStringLiteral("calculator"),
                              QStringLiteral("dak-store"), QStringLiteral("reaper-terminal"),
                              QStringLiteral("workspaces"), QStringLiteral("expedition"),
                              QStringLiteral("system-monitor"), QStringLiteral("vhs-planet"),
                              QStringLiteral("dak-cloud"), QStringLiteral("dak-settings")}) {
        if (!catalog.find(id)) {
            std::cerr << "Missing app registry entry: " << id.toStdString() << '\n';
            return 3;
        }
    }
    const ApplicationInfo *everyday = catalog.find(QStringLiteral("duck-everyday"));
    if (!everyday || !everyday->launchable
        || everyday->launchKind != QStringLiteral("browser-pwa")
        || everyday->target != QStringLiteral("projects/duck-everyday/index.html")
        || !everyday->nativeAction.isEmpty()
        || !QFileInfo(QDir(root).filePath(everyday->target)).isFile()) {
        std::cerr << "Duck Everyday must resolve as a package-contained, user-launched browser PWA.\n";
        return 12;
    }
    if (catalog.browserPwaCount() != 1 || catalog.launchableCount() != 4) {
        std::cerr << "Browser PWA count must stay separate from the four process launchers.\n";
        return 13;
    }
    if (catalog.nativeCount() < 30) {
        std::cerr << "Expected native built-in and local-collection apps to be registered.\n";
        return 4;
    }

    for (const QString &id : {QStringLiteral("external-kaskad"),
                              QStringLiteral("external-ynifed"),
                              QStringLiteral("external-memento"),
                              QStringLiteral("external-sam"),
                              QStringLiteral("external-kungen")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || entry->state != QStringLiteral("panel-only")
            || entry->launchable || !entry->nativeAction.isEmpty()
            || !entry->sourceRepository.startsWith(QStringLiteral("https://github.com/Ivan-VHS/"))) {
            std::cerr << "External workbench must remain catalogued, offline and non-launchable: "
                      << id.toStdString() << '\n';
            return 12;
        }
    }
    for (const QString &id : {QStringLiteral("hardware-monitor"),
                              QStringLiteral("driver-manager"),
                              QStringLiteral("gamepad-hardware"),
                              QStringLiteral("audio-routing"),
                              QStringLiteral("ai-inference"), QStringLiteral("application-forge")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || !entry->launchable || entry->nativeAction != id) return 10;
    }
    for (const QString &id : {QStringLiteral("kabon"),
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
        std::cerr << "Package-contained path was incorrectly rejected: " << error.toStdString() << '\\n';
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

    for (const QString &id : {QStringLiteral("cockos"), QStringLiteral("po"), QStringLiteral("mora-ai"), QStringLiteral("moi")}) {
        const ApplicationInfo *entry = catalog.find(id);
        if (!entry || entry->launchable || entry->state != QStringLiteral("not-ported")) {
            std::cerr << "Large legacy app must remain explicitly not ported: " << id.toStdString() << '\n';
            return 8;
        }
    }

    std::cout << "Native app catalog passed: " << catalog.applications().size()
              << " entries, " << catalog.nativeCount() << " built-in modules, "
              << catalog.launchableCount() << " host launchers.\n";
    return 0;
}
