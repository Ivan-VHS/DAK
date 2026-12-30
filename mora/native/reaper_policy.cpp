#include "reaper_policy.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <utility>

namespace {

bool hasReaperPackage(const QString& root)
{
    return QFileInfo(QDir(root).filePath(QStringLiteral("reaper/__main__.py"))).isFile();
}

QStringList ancestorCandidates(const QString& seed)
{
    QStringList candidates;
    QDir current(seed);
    if (!current.exists()) return candidates;

    for (int depth = 0; depth < 12; ++depth) {
        const QString candidate = current.canonicalPath();
        if (!candidate.isEmpty() && !candidates.contains(candidate)) {
            candidates.push_back(candidate);
        }
        if (!current.cdUp()) break;
    }
    return candidates;
}

} // namespace

ReaperPolicyBridge::ReaperPolicyBridge(QString repositoryRoot)
    : repositoryRoot_(std::move(repositoryRoot))
{
}

bool ReaperPolicyBridge::configure()
{
    if (attemptedConfiguration_) return !policyFile_.isEmpty() && !python_.isEmpty();
    attemptedConfiguration_ = true;

    QStringList roots;
    if (!repositoryRoot_.isEmpty()) roots.append(ancestorCandidates(repositoryRoot_));

    const QString environmentRoot = qEnvironmentVariable("DAK_ROOT");
    if (!environmentRoot.isEmpty()) roots.append(ancestorCandidates(environmentRoot));

#ifdef DAK_MORA_ROOT_PATH
    roots.append(ancestorCandidates(QString::fromUtf8(DAK_MORA_ROOT_PATH)));
#endif
    roots.append(ancestorCandidates(QCoreApplication::applicationDirPath()));
    roots.append(ancestorCandidates(QDir::currentPath()));

    for (const QString& root : roots) {
        const QString candidatePolicy = QDir(root).filePath(
            QStringLiteral("mora/native/mora_host_policy.rpr"));
        const QString candidateReaper = QDir(root).filePath(QStringLiteral("source-portfolio/Reaper"));
        if (QFileInfo(candidatePolicy).isFile() && hasReaperPackage(candidateReaper)) {
            repositoryRoot_ = root;
            policyFile_ = QFileInfo(candidatePolicy).canonicalFilePath();
            reaperRoot_ = QFileInfo(candidateReaper).canonicalFilePath();
            break;
        }
    }

    // Installed layout: <prefix>/bin/dak_mora_native and
    // <prefix>/share/duck/{mora/native/mora_host_policy.rpr,reaper/reaper/__main__.py}.
    if (policyFile_.isEmpty()) {
        const QString shareRoot = QDir(QCoreApplication::applicationDirPath())
            .filePath(QStringLiteral("../share/duck"));
        const QString candidatePolicy = QDir(shareRoot).filePath(
            QStringLiteral("mora/native/mora_host_policy.rpr"));
        const QString candidateReaper = QDir(shareRoot).filePath(QStringLiteral("reaper"));
        if (QFileInfo(candidatePolicy).isFile() && hasReaperPackage(candidateReaper)) {
            policyFile_ = QFileInfo(candidatePolicy).canonicalFilePath();
            reaperRoot_ = QFileInfo(candidateReaper).canonicalFilePath();
        }
    }

#ifdef DAK_MORA_POLICY_PATH
    if (policyFile_.isEmpty()) {
        const QString candidatePolicy = QString::fromUtf8(DAK_MORA_POLICY_PATH);
        if (QFileInfo(candidatePolicy).isFile()) {
            policyFile_ = QFileInfo(candidatePolicy).canonicalFilePath();
            QDir root(QFileInfo(candidatePolicy).absolutePath());
            root.cdUp();
            root.cdUp();
            reaperRoot_ = QDir(root.absolutePath()).filePath(QStringLiteral("source-portfolio/Reaper"));
        }
    }
#endif

    if (policyFile_.isEmpty() || !hasReaperPackage(reaperRoot_)) {
        configurationError_ = QStringLiteral(
            "Reaper policy runtime is not installed. Expected the Mora policy module and "
            "the Reaper package under source-portfolio/Reaper or share/duck/reaper.");
        return false;
    }

    // Prefer a project-local virtual environment, then system Python 3.
#if defined(Q_OS_WIN)
    const QStringList localCandidates{
        QDir(reaperRoot_).filePath(QStringLiteral(".venv/Scripts/python.exe")),
        QDir(reaperRoot_).filePath(QStringLiteral(".venv/Scripts/python3.exe"))
    };
#else
    const QStringList localCandidates{
        QDir(reaperRoot_).filePath(QStringLiteral(".venv/bin/python3")),
        QDir(reaperRoot_).filePath(QStringLiteral(".venv/bin/python"))
    };
#endif
    for (const QString& candidate : localCandidates) {
        const QFileInfo info(candidate);
        if (info.isFile() && info.isExecutable()) {
            python_ = info.canonicalFilePath();
            break;
        }
    }

    if (python_.isEmpty()) {
        python_ = QStandardPaths::findExecutable(QStringLiteral("python3"));
    }
    if (python_.isEmpty()) {
        python_ = QStandardPaths::findExecutable(QStringLiteral("python"));
    }
#if defined(Q_OS_WIN)
    if (python_.isEmpty()) {
        python_ = QStandardPaths::findExecutable(QStringLiteral("py"));
        if (!python_.isEmpty()) pythonPrefix_.push_back(QStringLiteral("-3"));
    }
#endif

    if (python_.isEmpty()) {
        configurationError_ = QStringLiteral("Python 3.10+ was not found; Reaper policy execution is unavailable.");
        return false;
    }

    configurationError_.clear();
    return true;
}

bool ReaperPolicyBridge::runtimeAvailable(QString* detail)
{
    const bool ready = configure();
    if (detail) *detail = ready ? QStringLiteral("Reaper policy runtime ready") : configurationError_;
    return ready;
}

ReaperPolicyDecision ReaperPolicyBridge::invoke(const QStringList& arguments)
{
    ReaperPolicyDecision unavailable;
    unavailable.decision = QStringLiteral("deny-policy-runtime-unavailable");

    if (!configure()) {
        unavailable.message = configurationError_;
        return unavailable;
    }

    const QString cacheKey = arguments.join(QChar(0x1f));
    const auto cached = cache_.constFind(cacheKey);
    if (cached != cache_.cend()) return cached.value();

    QJsonArray programArguments;
    for (const QString& argument : arguments) programArguments.append(argument);
    const QString argumentsJson = QString::fromUtf8(
        QJsonDocument(programArguments).toJson(QJsonDocument::Compact));

    QStringList processArguments = pythonPrefix_;
    processArguments
        << QStringLiteral("-m")
        << QStringLiteral("reaper")
        << policyFile_
        << QStringLiteral("--json")
        << QStringLiteral("--program-args-json")
        << argumentsJson
        << QStringLiteral("--steps") << QStringLiteral("20000")
        << QStringLiteral("--items") << QStringLiteral("128")
        << QStringLiteral("--text-length") << QStringLiteral("4096");

    QProcess process;
    process.setProgram(python_);
    process.setArguments(processArguments);
    process.setWorkingDirectory(reaperRoot_);
    process.setProcessChannelMode(QProcess::SeparateChannels);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("PYTHONUTF8"), QStringLiteral("1"));
    process.setProcessEnvironment(environment);
    process.start();

    if (!process.waitForStarted(4000)) {
        unavailable.message = QStringLiteral("Could not start the Reaper policy runtime: %1")
            .arg(process.errorString());
        return unavailable;
    }
    if (!process.waitForFinished(15000)) {
        process.kill();
        process.waitForFinished(2000);
        unavailable.message = QStringLiteral("Reaper policy evaluation timed out; the action was denied.");
        return unavailable;
    }

    const QByteArray standardOutput = process.readAllStandardOutput();
    const QByteArray standardError = process.readAllStandardError();
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        const QString detail = QString::fromUtf8(standardError).trimmed();
        unavailable.message = detail.isEmpty()
            ? QStringLiteral("Reaper policy process exited unsuccessfully; the action was denied.")
            : QStringLiteral("Reaper policy failed: %1").arg(detail.left(1200));
        return unavailable;
    }

    QJsonParseError reportError{};
    const QJsonDocument report = QJsonDocument::fromJson(standardOutput, &reportError);
    if (reportError.error != QJsonParseError::NoError || !report.isObject()
        || !report.object().value(QStringLiteral("ok")).toBool()) {
        unavailable.message = QStringLiteral("Reaper returned an invalid or unsuccessful policy report.");
        return unavailable;
    }

    const QJsonArray output = report.object().value(QStringLiteral("output")).toArray();
    if (output.size() != 1 || !output.at(0).isString()) {
        unavailable.message = QStringLiteral("Reaper returned an unexpected policy output shape.");
        return unavailable;
    }

    QJsonParseError decisionError{};
    const QJsonDocument decisionDocument = QJsonDocument::fromJson(
        output.at(0).toString().toUtf8(), &decisionError);
    if (decisionError.error != QJsonParseError::NoError || !decisionDocument.isObject()) {
        unavailable.message = QStringLiteral("Reaper policy output is not a valid decision object.");
        return unavailable;
    }

    const QJsonObject decisionObject = decisionDocument.object();
    if (!decisionObject.value(QStringLiteral("allowed")).isBool()
        || !decisionObject.value(QStringLiteral("decision")).isString()) {
        unavailable.message = QStringLiteral("Reaper policy decision is missing required fields.");
        return unavailable;
    }

    ReaperPolicyDecision result;
    result.available = true;
    result.allowed = decisionObject.value(QStringLiteral("allowed")).toBool();
    result.decision = decisionObject.value(QStringLiteral("decision")).toString();
    result.message = result.allowed
        ? QStringLiteral("Reaper policy approved: %1").arg(result.decision)
        : QStringLiteral("Reaper policy denied: %1").arg(result.decision);
    cache_.insert(cacheKey, result);
    return result;
}

ReaperPolicyDecision ReaperPolicyBridge::authorizePage(const QString& page)
{
    return invoke({QStringLiteral("page"), page});
}

ReaperPolicyDecision ReaperPolicyBridge::authorizeSessionAction(
    const QString& page,
    const QString& action,
    bool confirmed)
{
    return invoke({
        QStringLiteral("session-action"), page, action,
        confirmed ? QStringLiteral("true") : QStringLiteral("false")
    });
}

ReaperPolicyDecision ReaperPolicyBridge::authorizeAppPanel(const QString& appId)
{
    return invoke({QStringLiteral("app-panel"), appId});
}

ReaperPolicyDecision ReaperPolicyBridge::authorizeSystemSection(const QString& sectionId)
{
    return invoke({QStringLiteral("system-section"), sectionId, QStringLiteral("inspect")});
}

ReaperPolicyDecision ReaperPolicyBridge::authorizeWorkbenchPanel(const QString& workbenchId)
{
    return invoke({QStringLiteral("workbench-panel"), workbenchId});
}

ReaperPolicyDecision ReaperPolicyBridge::authorizeWorkbenchLaunch(
    const QString& workbenchId,
    bool confirmed)
{
    return invoke({
        QStringLiteral("workbench-launch"), workbenchId,
        confirmed ? QStringLiteral("true") : QStringLiteral("false")
    });
}
