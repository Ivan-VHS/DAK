#include "application_catalog.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QMap>
#include <QSet>
#include <QStandardPaths>

namespace {
bool readObject(const QString &path, QJsonObject *object, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Cannot open %1: %2").arg(path, file.errorString());
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) *error = QStringLiteral("Invalid JSON in %1: %2").arg(path, parseError.errorString());
        return false;
    }
    *object = document.object();
    return true;
}

bool isInsideRoot(const QString &root, const QString &candidate)
{
    const QString canonicalRoot = QFileInfo(root).canonicalFilePath();
    const QString canonicalCandidate = QFileInfo(candidate).canonicalFilePath();
    if (canonicalRoot.isEmpty() || canonicalCandidate.isEmpty()) return false;
    const QString relative = QDir::fromNativeSeparators(
        QDir::cleanPath(QDir(canonicalRoot).relativeFilePath(canonicalCandidate)));
    return relative == QStringLiteral(".")
        || (relative != QStringLiteral("..")
            && !relative.startsWith(QStringLiteral("../"))
            && !QDir::isAbsolutePath(relative));
}

QString nativeActionFor(const QString &id)
{
    static const QMap<QString, QString> actions{
        {QStringLiteral("sestem"), QStringLiteral("system-monitor")},
        {QStringLiteral("kavun"), QStringLiteral("gallery")},
        {QStringLiteral("kabon"), QStringLiteral("local-collection")},
        {QStringLiteral("gloverty"), QStringLiteral("local-collection")},
        {QStringLiteral("illidia"), QStringLiteral("gaming-center")},
        {QStringLiteral("unify"), QStringLiteral("local-collection")},
        {QStringLiteral("orriganize"), QStringLiteral("local-collection")},
        {QStringLiteral("olaab"), QStringLiteral("local-collection")},
        {QStringLiteral("seu-beu"), QStringLiteral("local-collection")},
        {QStringLiteral("red-sparrow"), QStringLiteral("local-collection")},
        {QStringLiteral("exedotexe"), QStringLiteral("executable-inspector")},
        {QStringLiteral("runtime"), QStringLiteral("executable-inspector")},
        {QStringLiteral("love-il"), QStringLiteral("local-collection")},
        {QStringLiteral("poi"), QStringLiteral("local-collection")},
        {QStringLiteral("poi-2"), QStringLiteral("local-collection")},
        {QStringLiteral("po-2"), QStringLiteral("local-collection")},
        {QStringLiteral("gamecharager"), QStringLiteral("local-collection")},
        {QStringLiteral("workspace"), QStringLiteral("control-center")},
        {QStringLiteral("setupup"), QStringLiteral("settings-v2")},
        {QStringLiteral("desktop"), QStringLiteral("file-manager")},
        {QStringLiteral("abriganza"), QStringLiteral("archive-inspector")},
        {QStringLiteral("provenance"), QStringLiteral("file-verifier")},
        {QStringLiteral("concrete-thump"), QStringLiteral("rhythm-profile")},
        {QStringLiteral("mora-commons"), QStringLiteral("app-catalog-v2")},
        {QStringLiteral("security"), QStringLiteral("security-status")},
        {QStringLiteral("updates"), QStringLiteral("release-status")},
        {QStringLiteral("mora-boost"), QStringLiteral("gaming-center")},
        {QStringLiteral("files"), QStringLiteral("file-manager")},
        {QStringLiteral("notes"), QStringLiteral("notes")},
        {QStringLiteral("calculator"), QStringLiteral("calculator")},
        {QStringLiteral("clock"), QStringLiteral("clock")},
        {QStringLiteral("hardware-monitor"), QStringLiteral("hardware-monitor")},
        {QStringLiteral("driver-manager"), QStringLiteral("driver-manager")},
        {QStringLiteral("gamepad-hardware"), QStringLiteral("gamepad-hardware")},
        {QStringLiteral("audio-routing"), QStringLiteral("audio-routing")},
        {QStringLiteral("dak-store"), QStringLiteral("app-catalog-v2")},
        {QStringLiteral("dak-settings"), QStringLiteral("settings-v2")},
        {QStringLiteral("reaper-terminal"), QStringLiteral("terminal")},
        {QStringLiteral("workspaces"), QStringLiteral("workspaces")},
        {QStringLiteral("expedition"), QStringLiteral("file-manager")},
        {QStringLiteral("system-monitor"), QStringLiteral("system-monitor")},
        {QStringLiteral("vhs-planet"), QStringLiteral("media-studio")},
        {QStringLiteral("dak-cloud"), QStringLiteral("cloud-backup")},
        {QStringLiteral("ai-inference"), QStringLiteral("ai-inference")}
    };
    return actions.value(id);
}

QString categoryFor(const QString &domain)
{
    if (domain.contains(QStringLiteral("audio")) || domain.contains(QStringLiteral("media"))) return QStringLiteral("Multimedia");
    if (domain.contains(QStringLiteral("game"))) return QStringLiteral("Games");
    if (domain.contains(QStringLiteral("system")) || domain.contains(QStringLiteral("setup"))) return QStringLiteral("System");
    if (domain.contains(QStringLiteral("archive")) || domain.contains(QStringLiteral("executable"))) return QStringLiteral("Tools");
    if (domain.contains(QStringLiteral("project")) || domain.contains(QStringLiteral("task")) || domain.contains(QStringLiteral("journal"))) return QStringLiteral("Productivity");
    return QStringLiteral("Applications");
}

QStringList stringArray(const QJsonValue &value)
{
    QStringList result;
    if (!value.isArray()) return result;
    for (const QJsonValue &entry : value.toArray()) if (entry.isString()) result.push_back(entry.toString());
    return result;
}

QString platformKey()
{
#ifdef Q_OS_WIN
    return QStringLiteral("windows");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("macos");
#else
    return QStringLiteral("unix");
#endif
}
}

bool ApplicationCatalog::load(const QString &rootPath, ApplicationCatalog *catalog, QString *error)
{
    if (!catalog) {
        if (error) *error = QStringLiteral("Catalog output pointer is null.");
        return false;
    }
    const QFileInfo rootInfo(rootPath);
    if (!rootInfo.exists() || !rootInfo.isDir()) {
        if (error) *error = QStringLiteral("DuckOS root directory does not exist: %1").arg(rootPath);
        return false;
    }

    ApplicationCatalog loaded;
    loaded.rootPath_ = rootInfo.canonicalFilePath();
    QJsonObject mora, preinstalled, workbenches, launchers, externalWorkbenches;
    if (!readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("mora/apps.json")), &mora, error)
        || !readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("catalogs/preinstalled-applications.v1.json")), &preinstalled, error)
        || !readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("federation/mora-workbenches.v1.json")), &workbenches, error)
        || !readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("catalogs/native-launchers.v1.json")), &launchers, error)
        || !readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("federation/mora-external-workbenches.v1.json")), &externalWorkbenches, error)) {
        return false;
    }
    if (!loaded.addBuiltIns(mora, preinstalled, error)
        || !loaded.addWorkbenches(workbenches, launchers, error)
        || !loaded.addExternalWorkbenches(externalWorkbenches, error)) return false;
    *catalog = std::move(loaded);
    return true;
}

bool ApplicationCatalog::addBuiltIns(const QJsonObject &mora, const QJsonObject &preinstalled, QString *error)
{
    const QJsonArray builtIns = mora.value(QStringLiteral("built_in_apps")).toArray();
    if (builtIns.isEmpty()) {
        if (error) *error = QStringLiteral("Mora app registry contains no built-in applications.");
        return false;
    }

    QMap<QString, QJsonObject> specs;
    for (const QJsonValue &value : preinstalled.value(QStringLiteral("applications")).toArray()) {
        const QJsonObject app = value.toObject();
        QString id = app.value(QStringLiteral("id")).toString();
        if (id == QStringLiteral("ka-bon")) id = QStringLiteral("kabon");
        if (!id.isEmpty()) specs.insert(id, app);
    }

    QSet<QString> seen;
    for (const QJsonValue &value : builtIns) {
        const QJsonObject entry = value.toObject();
        ApplicationInfo app;
        app.id = entry.value(QStringLiteral("id")).toString().trimmed();
        app.name = entry.value(QStringLiteral("name")).toString().trimmed();
        if (app.id.isEmpty() || app.name.isEmpty() || seen.contains(app.id)) continue;
        seen.insert(app.id);
        const QJsonObject spec = specs.value(app.id);
        app.category = categoryFor(spec.value(QStringLiteral("domain")).toString());
        const QJsonArray boundaries = spec.value(QStringLiteral("boundaries")).toArray();
        if (!boundaries.isEmpty()) app.description = boundaries.first().toString();
        if (app.description.isEmpty()) app.description = QStringLiteral("Historical DuckOS app identity. Native feature port is tracked separately.");
        app.nativeAction = nativeActionFor(app.id);
        app.state = app.nativeAction.isEmpty() ? QStringLiteral("not-ported") : QStringLiteral("native");
        app.launchable = !app.nativeAction.isEmpty();
        applications_.push_back(std::move(app));
    }

    // Keep host hardware panels separate from Mora's browser/PWA registry.
    const QJsonArray nativeHostApps = mora.value(QStringLiteral("native_host_apps")).toArray();
    for (const QJsonValue &value : nativeHostApps) {
        const QJsonObject entry = value.toObject();
        ApplicationInfo app;
        app.id = entry.value(QStringLiteral("id")).toString().trimmed();
        app.name = entry.value(QStringLiteral("name")).toString().trimmed();
        if (app.id.isEmpty() || app.name.isEmpty() || seen.contains(app.id)) continue;
        app.category = entry.value(QStringLiteral("category")).toString(QStringLiteral("System"));
        app.description = entry.value(QStringLiteral("description")).toString(
            QStringLiteral("Native host hardware service; kernel authority is not implied."));
        app.nativeAction = nativeActionFor(app.id);
        if (app.nativeAction.isEmpty()) {
            if (error) *error = QStringLiteral("Native host app %1 has no native action mapping.").arg(app.id);
            return false;
        }
        app.state = QStringLiteral("native");
        app.launchable = true;
        seen.insert(app.id);
        applications_.push_back(std::move(app));
    }

    const auto addUtility = [this, &seen](const QString &id, const QString &name, const QString &action, const QString &category) {
        if (seen.contains(id)) return;
        ApplicationInfo app;
        app.id = id;
        app.name = name;
        app.category = category;
        app.description = QStringLiteral("Native Qt desktop utility; no browser engine is involved.");
        app.nativeAction = action;
        app.state = QStringLiteral("native");
        app.launchable = true;
        applications_.push_back(std::move(app));
        seen.insert(id);
    };
    addUtility(QStringLiteral("files"), QStringLiteral("Files"), QStringLiteral("file-manager"), QStringLiteral("System"));
    addUtility(QStringLiteral("notes"), QStringLiteral("Notes"), QStringLiteral("notes"), QStringLiteral("Productivity"));
    addUtility(QStringLiteral("calculator"), QStringLiteral("Calculator"), QStringLiteral("calculator"), QStringLiteral("Utilities"));
    addUtility(QStringLiteral("clock"), QStringLiteral("Clock"), QStringLiteral("clock"), QStringLiteral("Utilities"));

    const QJsonArray browserWorkbenches = mora.value(QStringLiteral("browser_workbenches")).toArray();
    for (const QJsonValue &value : browserWorkbenches) {
        const QJsonObject entry = value.toObject();
        ApplicationInfo app;
        app.id = entry.value(QStringLiteral("id")).toString().trimmed();
        app.name = entry.value(QStringLiteral("name")).toString().trimmed();
        const QString relativeTarget = entry.value(QStringLiteral("path")).toString().trimmed();
        const QString runtime = entry.value(QStringLiteral("runtime")).toString();
        if (app.id.isEmpty() || app.name.isEmpty() || seen.contains(app.id)) {
            if (error) *error = QStringLiteral("Browser workbench has a missing or duplicate identity.");
            return false;
        }
        if (runtime != QStringLiteral("browser-pwa")
            || entry.value(QStringLiteral("external_launch")).toString() != QStringLiteral("user_initiated_browser")
            || entry.value(QStringLiteral("auto_execute")).toBool(true)) {
            if (error) *error = QStringLiteral("Browser workbench %1 violates the user-initiated PWA launch policy.").arg(app.id);
            return false;
        }
        const bool relativeSafe = !relativeTarget.isEmpty()
            && !relativeTarget.startsWith(QLatin1Char('/'))
            && !relativeTarget.startsWith(QStringLiteral(".."))
            && !QDir::isAbsolutePath(relativeTarget);
        const QString absoluteTarget = QDir(rootPath_).filePath(relativeTarget);
        const QFileInfo targetInfo(absoluteTarget);
        const bool targetSafe = relativeSafe && targetInfo.isFile()
            && targetInfo.suffix().compare(QStringLiteral("html"), Qt::CaseInsensitive) == 0
            && isInsideRoot(rootPath_, absoluteTarget);
        app.category = entry.value(QStringLiteral("category")).toString(QStringLiteral("Applications"));
        app.description = entry.value(QStringLiteral("description")).toString();
        app.target = relativeTarget;
        app.launchKind = QStringLiteral("browser-pwa");
        app.state = targetSafe ? QStringLiteral("browser-pwa") : QStringLiteral("needs-install");
        app.launchable = targetSafe;
        if (!targetSafe) app.description += QStringLiteral(" · Local PWA entry point is missing or outside the DAK package.");
        seen.insert(app.id);
        applications_.push_back(std::move(app));
    }
    return true;


bool ApplicationCatalog::addWorkbenches(const QJsonObject &workbenches, const QJsonObject &launchers, QString *error)
{
    const QJsonObject policy = launchers.value(QStringLiteral("execution_policy")).toObject();
    if (policy.value(QStringLiteral("shell_interpreter")).toBool(true)
        || !policy.value(QStringLiteral("require_user_initiated_launch")).toBool(false)
        || !policy.value(QStringLiteral("fixed_manifest_arguments")).toBool(false)
        || !policy.value(QStringLiteral("executable_must_resolve_inside_package")).toBool(false)
        || !policy.value(QStringLiteral("working_directory_must_resolve_inside_package")).toBool(false)
        || policy.value(QStringLiteral("elevated_execution")).toBool(true)
        || policy.value(QStringLiteral("driver_installation")).toBool(true)) {
        if (error) *error = QStringLiteral("Native launcher policy violates the DuckOS no-shell, user-approval or package-boundary contract.");
        return false;
    }

    const QJsonArray workbenchEntries = workbenches.value(QStringLiteral("workbenches")).toArray();
    const QJsonArray launchEntries = launchers.value(QStringLiteral("applications")).toArray();
    if (workbenchEntries.isEmpty() || launchEntries.isEmpty()) {
        if (error) *error = QStringLiteral("Native workbench or launcher manifest is empty.");
        return false;
    }
    QMap<QString, QJsonObject> launchById;
    for (const QJsonValue &value : launchEntries) {
        const QJsonObject item = value.toObject();
        const QString id = item.value(QStringLiteral("id")).toString();
        if (!id.isEmpty()) launchById.insert(id, item);
    }

    for (const QJsonValue &value : workbenchEntries) {
        const QJsonObject entry = value.toObject();
        ApplicationInfo app;
        app.id = entry.value(QStringLiteral("id")).toString();
        app.name = entry.value(QStringLiteral("name")).toString();
        app.category = entry.value(QStringLiteral("category")).toString(
            categoryFor(entry.value(QStringLiteral("domain")).toString()));
        app.description = entry.value(QStringLiteral("runtime_boundary")).toString();
        app.launchKind = QStringLiteral("process");

        const QJsonObject launcher = launchById.value(app.id);
        const QJsonObject platform = launcher.value(QStringLiteral("platforms")).toObject().value(platformKey()).toObject();
        const QString relativeTarget = platform.value(QStringLiteral("program")).toString();
        app.arguments = stringArray(platform.value(QStringLiteral("arguments")));
        app.pythonArguments = stringArray(platform.value(QStringLiteral("python_arguments")));
        app.workingDirectory = platform.value(QStringLiteral("working_directory")).toString();
        app.launchKind = launcher.value(QStringLiteral("kind")).toString(QStringLiteral("process"));
        app.target = relativeTarget;
        if (app.launchKind != QStringLiteral("process") && app.launchKind != QStringLiteral("python-script")) {
            if (error) *error = QStringLiteral("Unsupported native launcher kind for %1.").arg(app.id);
            return false;
        }

        if (!launcher.isEmpty() && !relativeTarget.isEmpty()) {
            const QString absoluteTarget = QDir(rootPath_).filePath(relativeTarget);
            const QFileInfo targetInfo(absoluteTarget);
            const QString workingDirectory = app.workingDirectory.isEmpty() ? rootPath_ : QDir(rootPath_).filePath(app.workingDirectory);
            const QFileInfo workingInfo(workingDirectory);
            const bool relativeSafe = !relativeTarget.startsWith(QLatin1Char('/'))
                && !relativeTarget.startsWith(QStringLiteral(".."));
            const bool targetSafe = relativeSafe && isInsideRoot(rootPath_, absoluteTarget) && targetInfo.isFile();
            const bool workingSafe = isInsideRoot(rootPath_, workingDirectory) && workingInfo.isDir();
            bool runtimeReady = true;
            if (app.launchKind == QStringLiteral("python-script")) {
#ifdef Q_OS_WIN
                runtimeReady = !QStandardPaths::findExecutable(QStringLiteral("py")).isEmpty()
                    || !QStandardPaths::findExecutable(QStringLiteral("python")).isEmpty();
#else
                runtimeReady = !QStandardPaths::findExecutable(QStringLiteral("python3")).isEmpty();
#endif
            }
            app.launchable = targetSafe && workingSafe && runtimeReady;
        }

        app.state = app.launchable ? QStringLiteral("ready") : QStringLiteral("needs-build");
        app.description += app.launchable
            ? QStringLiteral(" · Native process is present on this host.")
            : QStringLiteral(" · Build or runtime is missing on this host.");
        if (app.id.isEmpty() || app.name.isEmpty()) {
            if (error) *error = QStringLiteral("A native workbench entry is missing its id or name.");
            return false;
        }
        applications_.push_back(std::move(app));
    }
    return true;
}


bool ApplicationCatalog::addExternalWorkbenches(const QJsonObject &externalWorkbenches, QString *error)
{
    if (externalWorkbenches.value(QStringLiteral("schema")).toString()
            != QStringLiteral("mora.external-workbenches.v1")
        || externalWorkbenches.value(QStringLiteral("version")).toInt() != 1) {
        if (error) *error = QStringLiteral("Unsupported Mora external workbench registry schema/version.");
        return false;
    }

    const QJsonObject policy = externalWorkbenches.value(QStringLiteral("policy")).toObject();
    if (policy.value(QStringLiteral("source_of_truth")).toString() != QStringLiteral("upstream_repository")
        || policy.value(QStringLiteral("remote_content_loading")).toBool(true)
        || policy.value(QStringLiteral("browser_surface")).toString() != QStringLiteral("panel_only")
        || policy.value(QStringLiteral("external_process_launch")).toBool(true)
        || policy.value(QStringLiteral("auto_execute")).toBool(true)
        || !policy.value(QStringLiteral("local_checkout_required_for_future_native_adapter")).toBool(false)) {
        if (error) *error = QStringLiteral("External workbench policy must remain upstream-owned, offline and panel-only.");
        return false;
    }

    const QJsonArray entries = externalWorkbenches.value(QStringLiteral("workbenches")).toArray();
    if (entries.isEmpty()) {
        if (error) *error = QStringLiteral("Mora external workbench registry contains no peers.");
        return false;
    }

    QSet<QString> seen;
    for (const QJsonValue &value : entries) {
        const QJsonObject entry = value.toObject();
        const QString id = entry.value(QStringLiteral("id")).toString().trimmed();
        const QString name = entry.value(QStringLiteral("name")).toString().trimmed();
        const QString project = entry.value(QStringLiteral("project")).toString().trimmed();
        const QString repository = entry.value(QStringLiteral("repository")).toString().trimmed();
        const QString mode = entry.value(QStringLiteral("integration_mode")).toString();
        const QString maturity = entry.value(QStringLiteral("maturity")).toString();
        if (id.isEmpty() || name.isEmpty() || project.isEmpty()
            || repository != QStringLiteral("https://github.com/") + project
            || !project.startsWith(QStringLiteral("Ivan-VHS/"))
            || seen.contains(id)) {
            if (error) *error = QStringLiteral("External workbench identity is incomplete, duplicated or inconsistent: %1").arg(id);
            return false;
        }
        seen.insert(id);

        // Four core peers are already represented by the native launcher contract.
        // Only panel-only peers are added here to avoid duplicate launcher cards.
        if (mode != QStringLiteral("panel_only")) continue;
        if (maturity != QStringLiteral("specified_not_activated")
            || entry.value(QStringLiteral("contract_path")).toString().isEmpty()) {
            if (error) *error = QStringLiteral("Panel-only workbench %1 must remain specified and not activated.").arg(id);
            return false;
        }

        ApplicationInfo app;
        app.id = QStringLiteral("external-") + id;
        app.name = name;
        app.sourceRepository = repository;
        app.nativeAction.clear();
        app.launchable = false;
        app.state = QStringLiteral("panel-only");
        if (id == QStringLiteral("kaskad")) {
            app.category = QStringLiteral("Research");
            app.description = QStringLiteral("Offline research atlas. Open-source records remain authoritative; this descriptor is not an activated runtime panel.");
        } else if (id == QStringLiteral("ynifed")) {
            app.category = QStringLiteral("Productivity");
            app.description = QStringLiteral("Decision archive descriptor. Local snapshots and transitions remain upstream-owned; no remote content or background polling.");
        } else if (id == QStringLiteral("memento")) {
            app.category = QStringLiteral("Productivity");
            app.description = QStringLiteral("Local-first RIFT workspace descriptor. The panel is not activated and does not modify persisted records.");
        } else if (id == QStringLiteral("sam")) {
            app.category = QStringLiteral("Developer Tools");
            app.description = QStringLiteral("Read-only merge-queue governance descriptor. No GitHub API mutation, credential use or automatic merge.");
        } else if (id == QStringLiteral("kungen")) {
            app.category = QStringLiteral("Education");
            app.description = QStringLiteral("Offline educational handbook descriptor. Curriculum sources remain authoritative; no external process launch.");
        } else {
            app.category = QStringLiteral("External Workbenches");
            app.description = QStringLiteral("External workbench is catalogued but not activated. A local reviewed adapter is required before use.");
        }
        applications_.push_back(std::move(app));
    }
    return true;
}

const QVector<ApplicationInfo> &ApplicationCatalog::applications() const noexcept { return applications_; }
QString ApplicationCatalog::rootPath() const { return rootPath_; }
const ApplicationInfo *ApplicationCatalog::find(const QString &id) const noexcept
{
    for (const ApplicationInfo &app : applications_) if (app.id == id) return &app;
    return nullptr;
}
int ApplicationCatalog::launchableCount() const noexcept
{
    int count = 0;
    for (const ApplicationInfo &app : applications_) {
        if (app.launchable && app.nativeAction.isEmpty()
            && app.launchKind != QStringLiteral("browser-pwa")) ++count;
    }
    return count;
}
int ApplicationCatalog::browserPwaCount() const noexcept
{
    int count = 0;
    for (const ApplicationInfo &app : applications_) {
        if (app.launchKind == QStringLiteral("browser-pwa")) ++count;
    }
    return count;
}
int ApplicationCatalog::nativeCount() const noexcept
{
    int count = 0;
    for (const ApplicationInfo &app : applications_) if (!app.nativeAction.isEmpty()) ++count;
    return count;
}
