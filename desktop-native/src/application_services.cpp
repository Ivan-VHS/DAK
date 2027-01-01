/* Canonical application services translation unit: catalogue validation and safe process launching. */

#include "application_catalog.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QCryptographicHash>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSysInfo>
#include <QMap>
#include <QSet>
#include <QStandardPaths>

namespace {
bool safeRelativePackagePath(const QString &value)
{
    if (value.isEmpty() || value.startsWith(QLatin1Char('/'))
        || value.startsWith(QStringLiteral("//"))
        || value.contains(QLatin1Char('\\'))
        || value.contains(QLatin1Char(':'))
        || value.contains(QChar::Null)) return false;
    const QStringList parts = value.split(QLatin1Char('/'), Qt::KeepEmptyParts);
    if (parts.isEmpty()) return false;
    for (const QString &part : parts) {
        if (part.isEmpty() || part == QStringLiteral(".") || part == QStringLiteral("..")) return false;
    }
    return true;
}

bool validDigest(const QString &value)
{
    static const QRegularExpression pattern(QStringLiteral("^[0-9a-f]{64}$"));
    return pattern.match(value).hasMatch();
}

QString hostTarget()
{
#ifdef Q_OS_WIN
    const QString os = QStringLiteral("windows");
#elif defined(Q_OS_MACOS)
    const QString os = QStringLiteral("macos");
#else
    const QString os = QStringLiteral("linux");
#endif
    QString arch = QSysInfo::currentCpuArchitecture().toLower();
    if (arch == QStringLiteral("amd64") || arch == QStringLiteral("x64")) arch = QStringLiteral("x86_64");
    if (arch == QStringLiteral("arm64")) arch = QStringLiteral("aarch64");
    if (arch == QStringLiteral("i386") || arch == QStringLiteral("i686")) arch = QStringLiteral("x86");
    return os + QLatin1Char('-') + arch;
}

QString installedAppsRoot()
{
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString overrideRoot = env.value(QStringLiteral("DAK_APPLICATION_ROOT")).trimmed();
    if (!overrideRoot.isEmpty()) return QDir::cleanPath(overrideRoot);
#ifdef Q_OS_WIN
    const QString local = env.value(QStringLiteral("LOCALAPPDATA"));
    const QString base = local.isEmpty()
        ? QDir::home().filePath(QStringLiteral("AppData/Local"))
        : local;
    return QDir(base).filePath(QStringLiteral("DAK/Applications"));
#elif defined(Q_OS_MACOS)
    return QDir::home().filePath(QStringLiteral("Library/Application Support/DAK/Applications"));
#else
    QString dataHome = env.value(QStringLiteral("XDG_DATA_HOME"));
    if (dataHome.isEmpty() || !QDir::isAbsolutePath(dataHome))
        dataHome = QDir::home().filePath(QStringLiteral(".local/share"));
    return QDir(dataHome).filePath(QStringLiteral("DAK/applications"));
#endif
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

bool sha256FileMatches(const QString &path, const QString &expected, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Cannot read installed package file %1: %2").arg(path, file.errorString());
        return false;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!file.atEnd()) {
        const QByteArray block = file.read(1024 * 1024);
        if (block.isEmpty() && file.error() != QFileDevice::NoError) {
            if (error) *error = QStringLiteral("Failed while hashing %1: %2").arg(path, file.errorString());
            return false;
        }
        hash.addData(block);
    }
    if (QString::fromLatin1(hash.result().toHex()) != expected) {
        if (error) *error = QStringLiteral("SHA-256 mismatch for installed package file: %1").arg(path);
        return false;
    }
    return true;
}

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


QString nativeActionFor(const QString &id)
{
    static const QMap<QString, QString> actions{
        {QStringLiteral("dak-system"), QStringLiteral("dak-system-center")},
        {QStringLiteral("mora-office"), QStringLiteral("office-suite")},
        {QStringLiteral("sestem"), QStringLiteral("system-overview")},
        {QStringLiteral("kavun"), QStringLiteral("native-product")},
        {QStringLiteral("kabon"), QStringLiteral("native-product")},
        {QStringLiteral("gloverty"), QStringLiteral("native-product")},
        {QStringLiteral("illidia"), QStringLiteral("gaming-center")},
        {QStringLiteral("unify"), QStringLiteral("native-product")},
        {QStringLiteral("po"), QStringLiteral("native-product")},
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
        {QStringLiteral("mora-browser"), QStringLiteral("browser")},
        {QStringLiteral("workspace"), QStringLiteral("system-overview")},
        {QStringLiteral("setupup"), QStringLiteral("settings")},
        {QStringLiteral("settings"), QStringLiteral("settings")},
        {QStringLiteral("general-settings"), QStringLiteral("duck-system-panel")},
        {QStringLiteral("accounts"), QStringLiteral("duck-system-panel")},
        {QStringLiteral("rescue-scan"), QStringLiteral("duck-system-panel")},
        {QStringLiteral("emergency"), QStringLiteral("duck-system-panel")},
        {QStringLiteral("live-wallpapers"), QStringLiteral("duck-system-panel")},
        {QStringLiteral("personalization"), QStringLiteral("duck-system-panel")},
        {QStringLiteral("desktop"), QStringLiteral("file-manager")},
        {QStringLiteral("abriganza"), QStringLiteral("archive-inspector")},
        {QStringLiteral("provenance"), QStringLiteral("file-verifier")},
        {QStringLiteral("concrete-thump"), QStringLiteral("rhythm-profile")},
        {QStringLiteral("mora-commons"), QStringLiteral("app-catalog")},
        {QStringLiteral("security"), QStringLiteral("security-status")},
        {QStringLiteral("updates"), QStringLiteral("release-status")},
        {QStringLiteral("mora-boost"), QStringLiteral("performance-status")},
        {QStringLiteral("files"), QStringLiteral("file-manager")},
        {QStringLiteral("notes"), QStringLiteral("notes")},
        {QStringLiteral("calculator"), QStringLiteral("calculator")},
        {QStringLiteral("clock"), QStringLiteral("clock")},
        {QStringLiteral("hardware-monitor"), QStringLiteral("hardware-monitor")},
        {QStringLiteral("driver-manager"), QStringLiteral("driver-manager")},
        {QStringLiteral("gamepad-hardware"), QStringLiteral("gamepad-hardware")},
        {QStringLiteral("audio-routing"), QStringLiteral("audio-routing")},
        {QStringLiteral("ai-inference"), QStringLiteral("ai-inference")},
        {QStringLiteral("sovereign-monitor"), QStringLiteral("sovereign-monitor")},
        {QStringLiteral("sovereign-noi-studio"), QStringLiteral("sovereign-noi-studio")},
        {QStringLiteral("sovereign-manifest-keeper"), QStringLiteral("sovereign-manifest-keeper")},
        {QStringLiteral("sovereign-epoch-switcher"), QStringLiteral("sovereign-epoch-switcher")},
        {QStringLiteral("sovereign-power-architect"), QStringLiteral("sovereign-power-architect")},
        {QStringLiteral("sovereign-shield-commander"), QStringLiteral("sovereign-shield-commander")},
        {QStringLiteral("sovereign-driver-forge"), QStringLiteral("sovereign-driver-forge")},
        {QStringLiteral("sovereign-reaper-ide"), QStringLiteral("sovereign-reaper-ide")},
        {QStringLiteral("sovereign-inventory-scout"), QStringLiteral("sovereign-inventory-scout")},
        {QStringLiteral("sovereign-shell-of-sovereignty"), QStringLiteral("sovereign-shell-of-sovereignty")},
        {QStringLiteral("vm-center"), QStringLiteral("virtual-machine-center")}
    };
    return actions.value(id);
}

QString categoryFor(const QString &domain)
{
    if (domain.contains(QStringLiteral("web")) || domain.contains(QStringLiteral("browser"))) return QStringLiteral("Internet");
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
    QJsonObject mora, preinstalled, workbenches, launchers;
    if (!readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("mora/apps.json")), &mora, error)
        || !readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("catalogs/preinstalled-applications.v1.json")), &preinstalled, error)
        || !readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("federation/mora-workbenches.v1.json")), &workbenches, error)
        || !readObject(QDir(loaded.rootPath_).filePath(QStringLiteral("catalogs/native-launchers.v1.json")), &launchers, error)) {
        return false;
    }
    if (!loaded.addBuiltIns(mora, preinstalled, error) || !loaded.addWorkbenches(workbenches, launchers, error)) return false;
    if (!loaded.addInstalledPackages(error)) return false;
    const ApplicationInfo *primary = loaded.find(QStringLiteral("dak-system"));
    if (primary == nullptr || primary->nativeAction != QStringLiteral("dak-system-center")
        || !primary->launchable) {
        if (error) *error = QStringLiteral("DAK System must be the single native desktop composition root.");
        return false;
    }
    loaded.desktopApplications_.push_back(*primary);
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
        const QString declaredCategory = entry.value(QStringLiteral("category")).toString().trimmed();
        app.category = declaredCategory.isEmpty()
            ? categoryFor(spec.value(QStringLiteral("domain")).toString())
            : declaredCategory.left(1).toUpper() + declaredCategory.mid(1);
        const QJsonArray boundaries = spec.value(QStringLiteral("boundaries")).toArray();
        if (!boundaries.isEmpty()) app.description = boundaries.first().toString();
        if (app.description.isEmpty())
            app.description = entry.value(QStringLiteral("description")).toString().trimmed();
        if (app.description.isEmpty())
            app.description = QStringLiteral("Historical DuckOS app identity. Native feature port is tracked separately.");
        app.nativeAction = nativeActionFor(app.id);
        app.state = app.nativeAction.isEmpty() ? QStringLiteral("not-ported") : QStringLiteral("native");
        app.launchable = !app.nativeAction.isEmpty();

        if (app.id == QStringLiteral("mora-browser")) {
#ifdef Q_OS_WIN
            const QString browserFileName = QStringLiteral("dak-browser.exe");
#else
            const QString browserFileName = QStringLiteral("dak-browser");
#endif
            const QStringList browserCandidates{
                QDir(rootPath_).filePath(QStringLiteral("release/bin/") + browserFileName),
                QDir(rootPath_).filePath(QStringLiteral("usr/bin/") + browserFileName)
            };
            const QString canonicalRoot = QFileInfo(rootPath_).canonicalFilePath();
            bool browserReady = false;
            for (const QString &candidate : browserCandidates) {
                const QFileInfo browserInfo(candidate);
                const QString canonicalBrowser = browserInfo.canonicalFilePath();
                const QString relativeBrowser = canonicalRoot.isEmpty() || canonicalBrowser.isEmpty()
                    ? QString()
                    : QDir::fromNativeSeparators(QDir(canonicalRoot).relativeFilePath(canonicalBrowser));
                const bool insideRoot = !relativeBrowser.isEmpty()
                    && relativeBrowser != QStringLiteral("..")
                    && !relativeBrowser.startsWith(QStringLiteral("../"))
                    && !QDir::isAbsolutePath(relativeBrowser);
#ifdef Q_OS_WIN
                const bool executableReady = browserInfo.isFile();
#else
                const bool executableReady = browserInfo.isFile() && browserInfo.isExecutable();
#endif
                if (executableReady && !browserInfo.isSymLink() && insideRoot) {
                    browserReady = true;
                    break;
                }
            }
            if (browserReady) {
                app.state = QStringLiteral("native");
                app.launchable = true;
            } else {
                app.nativeAction.clear();
                app.state = QStringLiteral("needs-build");
                app.launchable = false;
                app.description += QStringLiteral(" · Build and install the native Qt WebEngine browser to enable launch.");
            }
        }

        applications_.push_back(std::move(app));
    }

    // Preserve every declared app identity even before its native port exists.
    // Catalog presence is descriptive only; unported entries remain non-launchable.
    for (auto it = specs.cbegin(); it != specs.cend(); ++it) {
        if (seen.contains(it.key())) continue;
        const QJsonObject &spec = it.value();
        ApplicationInfo app;
        app.id = it.key();
        app.name = spec.value(QStringLiteral("name")).toString().trimmed();
        if (app.id.isEmpty() || app.name.isEmpty()) continue;
        app.category = categoryFor(spec.value(QStringLiteral("domain")).toString());
        const QJsonArray boundaries = spec.value(QStringLiteral("boundaries")).toArray();
        if (!boundaries.isEmpty()) app.description = boundaries.first().toString();
        if (app.description.isEmpty())
            app.description = QStringLiteral("Product identity only; native feature port is not available.");
        app.nativeAction = nativeActionFor(app.id);
        app.state = app.nativeAction.isEmpty() ? QStringLiteral("not-ported") : QStringLiteral("native");
        app.launchable = !app.nativeAction.isEmpty();
        seen.insert(app.id);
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
    return true;
}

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
        if (app.launchKind != QStringLiteral("process") && app.launchKind != QStringLiteral("python-script") && app.launchKind != QStringLiteral("static-document")) {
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


bool ApplicationCatalog::addInstalledPackages(QString *error)
{
    const QString rootCandidate = installedAppsRoot();
    const QFileInfo rootInfo(rootCandidate);
    if (!rootInfo.exists()) return true;
    if (!rootInfo.isDir() || rootInfo.isSymLink()) {
        if (error) *error = QStringLiteral("DAK application data root must be a regular directory.");
        return false;
    }
    const QString appRoot = rootInfo.canonicalFilePath();
    if (appRoot.isEmpty()) {
        if (error) *error = QStringLiteral("DAK application data root cannot be canonicalized.");
        return false;
    }

    const QString registryPath = QDir(appRoot).filePath(QStringLiteral(".dak/installed-apps.v1.json"));
    const QFileInfo registryInfo(registryPath);
    if (!registryInfo.exists()) return true;
    if (!registryInfo.isFile() || registryInfo.isSymLink() || registryInfo.size() > 4 * 1024 * 1024) {
        if (error) *error = QStringLiteral("DAK installed-app registry is not a bounded regular file.");
        return false;
    }
    QJsonObject registry;
    if (!readObject(registryPath, &registry, error)) return false;
    if (registry.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.ivhs.app-install-state.v1")
        || !registry.value(QStringLiteral("packages")).isArray()) {
        if (error) *error = QStringLiteral("DAK installed-app registry has an unsupported schema.");
        return false;
    }

    const QString expectedTarget = hostTarget();
    const QJsonArray packages = registry.value(QStringLiteral("packages")).toArray();
    if (packages.size() > 256) {
        if (error) *error = QStringLiteral("DAK installed-app registry exceeds the app-count limit.");
        return false;
    }

    for (const QJsonValue &packageValue : packages) {
        if (!packageValue.isObject()) {
            if (error) *error = QStringLiteral("DAK installed-app registry contains a non-object package.");
            return false;
        }
        const QJsonObject package = packageValue.toObject();
        const QString id = package.value(QStringLiteral("package_id")).toString();
        const QString name = package.value(QStringLiteral("name")).toString();
        const QString currentVersion = package.value(QStringLiteral("current_version")).toString();
        if (id.isEmpty() || name.isEmpty() || currentVersion.isEmpty()) {
            if (error) *error = QStringLiteral("DAK installed-app registry contains an incomplete package record.");
            return false;
        }

        QJsonObject selectedVersion;
        const QJsonArray versions = package.value(QStringLiteral("versions")).toArray();
        for (const QJsonValue &versionValue : versions) {
            const QJsonObject version = versionValue.toObject();
            if (version.value(QStringLiteral("version")).toString() == currentVersion) {
                selectedVersion = version;
                break;
            }
        }
        if (selectedVersion.isEmpty()) {
            if (error) *error = QStringLiteral("Current version %1 for %2 is absent from its registry.").arg(currentVersion, id);
            return false;
        }
        if (selectedVersion.value(QStringLiteral("target")).toString() != expectedTarget) continue;

        const QString relativePackagePath = selectedVersion.value(QStringLiteral("path")).toString();
        if (!safeRelativePackagePath(relativePackagePath)) {
            if (error) *error = QStringLiteral("Installed package %1 has an unsafe registry path.").arg(id);
            return false;
        }
        const QString packagePath = QDir(appRoot).filePath(relativePackagePath);
        const QFileInfo packageInfo(packagePath);
        const QString packageRoot = packageInfo.canonicalFilePath();
        if (!packageInfo.isDir() || packageRoot.isEmpty() || !isInsideRoot(appRoot, packageRoot)) {
            if (error) *error = QStringLiteral("Installed package %1 resolves outside the DAK application root.").arg(id);
            return false;
        }

        const QString markerPath = QDir(packageRoot).filePath(QStringLiteral(".dak-app-package.json"));
        const QFileInfo markerInfo(markerPath);
        if (!markerInfo.isFile() || markerInfo.isSymLink() || markerInfo.size() > 4 * 1024 * 1024) {
            if (error) *error = QStringLiteral("Installed package %1 has an unsafe marker file.").arg(id);
            return false;
        }
        QJsonObject marker;
        if (!readObject(markerPath, &marker, error)) return false;
        const QString repository = marker.value(QStringLiteral("repository")).toString();
        const QString digest = marker.value(QStringLiteral("sha256")).toString();
        const QString markerTarget = marker.value(QStringLiteral("target")).toString();
        const QString markerEntrypoint = marker.value(QStringLiteral("entrypoint")).toString();
        const QString provenance = marker.value(QStringLiteral("provenance")).toString();
        const double releaseSequence = marker.value(QStringLiteral("release_sequence")).toDouble(-1.0);
        if (marker.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.ivhs.installed-package.v1")
            || marker.value(QStringLiteral("package_id")).toString() != id
            || marker.value(QStringLiteral("version")).toString() != currentVersion
            || repository.isEmpty() || !repository.startsWith(QStringLiteral("Ivan-VHS/"))
            || !validDigest(digest) || markerTarget != expectedTarget
            || provenance != QStringLiteral("github-artifact-attestation-verified")
            || releaseSequence <= 0.0
            || static_cast<quint64>(releaseSequence) != static_cast<quint64>(selectedVersion.value(QStringLiteral("release_sequence")).toDouble(-2.0))
            || digest != selectedVersion.value(QStringLiteral("sha256")).toString()
            || repository != selectedVersion.value(QStringLiteral("repository")).toString()) {
            if (error) *error = QStringLiteral("Installed package %1 failed identity, host or provenance validation.").arg(id);
            return false;
        }

        const QJsonObject files = marker.value(QStringLiteral("files")).toObject();
        const QJsonObject symlinks = marker.value(QStringLiteral("symlinks")).toObject();
        if (files.isEmpty() || files.size() > 100000 || symlinks.size() > 100000) {
            if (error) *error = QStringLiteral("Installed package %1 has an invalid file manifest.").arg(id);
            return false;
        }
        quint64 totalBytes = 0;
        for (auto it = files.constBegin(); it != files.constEnd(); ++it) {
            if (!safeRelativePackagePath(it.key()) || !validDigest(it.value().toString())) {
                if (error) *error = QStringLiteral("Installed package %1 has an invalid file hash entry.").arg(id);
                return false;
            }
            const QString filePath = QDir(packageRoot).filePath(it.key());
            const QFileInfo fileInfo(filePath);
            const QString canonicalFile = fileInfo.canonicalFilePath();
            if (!fileInfo.isFile() || fileInfo.isSymLink() || canonicalFile.isEmpty() || !isInsideRoot(packageRoot, canonicalFile)) {
                if (error) *error = QStringLiteral("Installed package %1 contains a missing or unsafe file: %2").arg(id, it.key());
                return false;
            }
            if (fileInfo.size() < 0 || static_cast<quint64>(fileInfo.size()) > 512ULL * 1024ULL * 1024ULL) {
                if (error) *error = QStringLiteral("Installed package %1 exceeds the per-file verification bound.").arg(id);
                return false;
            }
            totalBytes += static_cast<quint64>(fileInfo.size());
            if (totalBytes > 2ULL * 1024ULL * 1024ULL * 1024ULL) {
                if (error) *error = QStringLiteral("Installed package %1 exceeds the total verification bound.").arg(id);
                return false;
            }
            if (!sha256FileMatches(canonicalFile, it.value().toString(), error)) return false;
        }
        for (auto it = symlinks.constBegin(); it != symlinks.constEnd(); ++it) {
            const QString relativeTarget = it.value().toString();
            if (!safeRelativePackagePath(it.key()) || !safeRelativePackagePath(relativeTarget)) {
                if (error) *error = QStringLiteral("Installed package %1 has an invalid symlink manifest.").arg(id);
                return false;
            }
            const QString linkPath = QDir(packageRoot).filePath(it.key());
            const QFileInfo linkInfo(linkPath);
            const QString resolvedTarget = linkInfo.canonicalFilePath();
            if (!linkInfo.isSymLink() || resolvedTarget.isEmpty() || !isInsideRoot(packageRoot, resolvedTarget)) {
                if (error) *error = QStringLiteral("Installed package %1 contains a missing or external symlink: %2").arg(id, it.key());
                return false;
            }
            const QString expectedTargetPath = QDir(packageRoot).filePath(relativeTarget);
            const QString expectedResolvedTarget = QFileInfo(expectedTargetPath).canonicalFilePath();
            if (expectedResolvedTarget.isEmpty() || expectedResolvedTarget != resolvedTarget) {
                if (error) *error = QStringLiteral("Installed package %1 symlink target does not match its verified marker.").arg(id);
                return false;
            }
        }

        if (!safeRelativePackagePath(markerEntrypoint)
            || markerEntrypoint != selectedVersion.value(QStringLiteral("entrypoint")).toString()) {
            if (error) *error = QStringLiteral("Installed package %1 has an invalid launch entrypoint.").arg(id);
            return false;
        }
        const QString executablePath = QDir(packageRoot).filePath(markerEntrypoint);
        const QFileInfo executableInfo(executablePath);
        const QString canonicalExecutable = executableInfo.canonicalFilePath();
        if (!executableInfo.isFile() || canonicalExecutable.isEmpty()
            || !isInsideRoot(packageRoot, canonicalExecutable)) {
            if (error) *error = QStringLiteral("Installed package %1 has no safe executable entrypoint.").arg(id);
            return false;
        }
#ifndef Q_OS_WIN
        if (!executableInfo.isExecutable()) {
            if (error) *error = QStringLiteral("Installed package %1 entrypoint is not executable.").arg(id);
            return false;
        }
#endif

        const QJsonArray argumentArray = marker.value(QStringLiteral("arguments")).toArray();
        if (argumentArray.size() > 32) {
            if (error) *error = QStringLiteral("Installed package %1 has too many launch arguments.").arg(id);
            return false;
        }
        QStringList arguments;
        for (const QJsonValue &argument : argumentArray) {
            if (!argument.isString() || argument.toString().size() > 512) {
                if (error) *error = QStringLiteral("Installed package %1 has an invalid launch argument.").arg(id);
                return false;
            }
            arguments.push_back(argument.toString());
        }

        ApplicationInfo app;
        app.id = id;
        app.name = name;
        app.category = QStringLiteral("Applications");
        app.description = QStringLiteral("%1 · %2 · verified build from %3 · SHA-256 %4")
            .arg(currentVersion, expectedTarget, repository, digest.left(12));
        app.state = QStringLiteral("installed · verified");
        app.launchKind = QStringLiteral("process");
        app.target = markerEntrypoint;
        app.arguments = arguments;
        app.packageRoot = packageRoot;
        app.packageVersion = currentVersion;
        app.packageRepository = repository;
        app.packageTarget = expectedTarget;
        app.packageSha256 = digest;
        app.installedPackage = true;
        app.launchable = true;
        if (find(app.id) != nullptr) continue;
        applications_.push_back(std::move(app));
    }
    return true;
}

const QVector<ApplicationInfo> &ApplicationCatalog::applications() const noexcept { return applications_; }
const QVector<ApplicationInfo> &ApplicationCatalog::desktopApplications() const noexcept { return desktopApplications_; }
QString ApplicationCatalog::rootPath() const { return rootPath_; }
const ApplicationInfo *ApplicationCatalog::find(const QString &id) const noexcept
{
    for (const ApplicationInfo &app : applications_) if (app.id == id) return &app;
    return nullptr;
}
int ApplicationCatalog::launchableCount() const noexcept
{
    int count = 0;
    for (const ApplicationInfo &app : applications_) if (app.launchable && app.nativeAction.isEmpty()) ++count;
    return count;
}
int ApplicationCatalog::nativeCount() const noexcept
{
    int count = 0;
    for (const ApplicationInfo &app : applications_) if (!app.nativeAction.isEmpty()) ++count;
    return count;
}


#include "application_launcher.hpp"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace {
bool isInsidePackage(const QString &root, const QString &candidate)
{
    const QString canonicalRoot = QFileInfo(root).canonicalFilePath();
    const QString canonicalCandidate = QFileInfo(candidate).canonicalFilePath();
    if (canonicalRoot.isEmpty() || canonicalCandidate.isEmpty()) return false;
    const QString relative = QDir::fromNativeSeparators(
        QDir::cleanPath(QDir(canonicalRoot).relativeFilePath(canonicalCandidate)));
    return relative == QStringLiteral(".")
        || (relative != QStringLiteral("..") && !relative.startsWith(QStringLiteral("../"))
            && !QDir::isAbsolutePath(relative));
}
}

ApplicationLauncher::ApplicationLauncher(QString rootPath, QObject *parent)
    : QObject(parent), rootPath_(std::move(rootPath))
{
}

QString ApplicationLauncher::resolveTarget(const ApplicationInfo &application, QString *error) const
{
    if (!application.launchable || application.target.isEmpty()) {
        if (error) *error = QStringLiteral("%1 is not installed or is not permitted to launch.").arg(application.name);
        return {};
    }

    const QString packageRoot = application.packageRoot.isEmpty() ? rootPath_ : application.packageRoot;
    if (QDir::isAbsolutePath(application.target)
        || application.target.startsWith(QStringLiteral(".."))
        || application.target.contains(QStringLiteral("../"))
        || application.target.contains(QLatin1Char('\\'))) {
        if (error) *error = QStringLiteral("The configured executable path is not a safe package-relative path.");
        return {};
    }
    const QFileInfo info(QDir(packageRoot).filePath(application.target));
    const QString canonicalTarget = info.canonicalFilePath();
    if (!info.isFile() || canonicalTarget.isEmpty() || !isInsidePackage(packageRoot, canonicalTarget)) {
        if (error) *error = QStringLiteral("The configured executable is missing or resolves outside the DAK application package.");
        return {};
    }
#ifndef Q_OS_WIN
    if (application.launchKind != QStringLiteral("python-script") && !info.isExecutable()) {
        if (error) *error = QStringLiteral("The configured file is not executable: %1").arg(application.name);
        return {};
    }
#endif
    return canonicalTarget;
}

QProcess *ApplicationLauncher::start(const ApplicationInfo &application, QString *error)
{
    const QString target = resolveTarget(application, error);
    if (target.isEmpty()) return nullptr;

    auto *process = new QProcess(this);
    QString program = target;
    QStringList arguments = application.arguments;
    if (application.launchKind == QStringLiteral("python-script")) {
#ifdef Q_OS_WIN
        program = QStandardPaths::findExecutable(QStringLiteral("py"));
        if (program.isEmpty()) program = QStandardPaths::findExecutable(QStringLiteral("python"));
        if (program.isEmpty()) {
            if (error) *error = QStringLiteral("Python 3 is required to run OPlague on this host.");
            process->deleteLater();
            return nullptr;
        }
        arguments = application.pythonArguments;
        if (QFileInfo(program).fileName().compare(QStringLiteral("py.exe"), Qt::CaseInsensitive) == 0) arguments.push_back(QStringLiteral("-3"));
#else
        program = QStandardPaths::findExecutable(QStringLiteral("python3"));
        if (program.isEmpty()) {
            if (error) *error = QStringLiteral("Python 3 is required to run OPlague on this host.");
            process->deleteLater();
            return nullptr;
        }
        arguments = application.pythonArguments;
#endif
        arguments.push_back(target);
    }

    const QString packageRoot = application.packageRoot.isEmpty() ? rootPath_ : application.packageRoot;
    const QString workingDirectory = application.workingDirectory.isEmpty()
        ? packageRoot
        : QDir(packageRoot).filePath(application.workingDirectory);
    const QFileInfo workingInfo(workingDirectory);
    const QString canonicalWorking = workingInfo.canonicalFilePath();
    if (!workingInfo.isDir() || canonicalWorking.isEmpty() || !isInsidePackage(packageRoot, canonicalWorking)
        || (!application.installedPackage && canonicalWorking == QFileInfo(rootPath_).canonicalFilePath())) {
        if (error) *error = QStringLiteral("The configured working directory is outside the DAK application package.");
        process->deleteLater();
        return nullptr;
    }

    process->setProgram(program);
    process->setArguments(arguments);
    process->setWorkingDirectory(canonicalWorking);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->start();
    if (!process->waitForStarted(3000)) {
        if (error) *error = QStringLiteral("Could not start %1: %2").arg(application.name, process->errorString());
        process->deleteLater();
        return nullptr;
    }
    return process;
}
