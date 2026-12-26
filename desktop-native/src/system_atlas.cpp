#include "system_atlas.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

namespace {

constexpr qint64 kMaximumManifestBytes = 2 * 1024 * 1024;

bool readJsonObject(const QString &path, QJsonObject *object, QString *error)
{
    if (object == nullptr || error == nullptr) return false;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("Cannot read %1: %2").arg(path, file.errorString());
        return false;
    }
    if (file.size() < 0 || file.size() > kMaximumManifestBytes) {
        *error = QStringLiteral("Manifest size is outside the 0..2 MiB limit: %1").arg(path);
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *error = QStringLiteral("Invalid JSON object in %1: %2")
            .arg(path, parseError.errorString());
        return false;
    }

    *object = document.object();
    return true;
}

bool isSafeRelativePath(const QString &path)
{
    const QString normalized = QDir::fromNativeSeparators(path.trimmed());
    if (normalized.isEmpty() || QDir::isAbsolutePath(normalized)) return false;

    const QStringList segments = normalized.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &segment : segments) {
        if (segment == QStringLiteral("..")) return false;
    }

    const QString cleaned = QDir::cleanPath(normalized);
    return cleaned != QStringLiteral(".")
        && cleaned != QStringLiteral("..")
        && !cleaned.startsWith(QStringLiteral("../"));
}

bool pathExistsInsideRoot(const QString &canonicalRoot, const QString &relativePath)
{
    if (!isSafeRelativePath(relativePath)) return false;

    const QString cleaned = QDir::cleanPath(QDir::fromNativeSeparators(relativePath));
    const QFileInfo candidate(QDir(canonicalRoot).filePath(cleaned));
    if (!candidate.exists()) return false;

    const QString canonicalCandidate = QDir::cleanPath(candidate.canonicalFilePath());
    if (canonicalCandidate.isEmpty()) return false;

    const QString root = QDir::cleanPath(QDir::fromNativeSeparators(canonicalRoot));
    const QString candidatePath = QDir::cleanPath(QDir::fromNativeSeparators(canonicalCandidate));
    const QString rootPrefix = root.endsWith(QLatin1Char('/'))
        ? root : root + QLatin1Char('/');
#ifdef Q_OS_WIN
    return candidatePath.compare(root, Qt::CaseInsensitive) == 0
        || candidatePath.startsWith(rootPrefix, Qt::CaseInsensitive);
#else
    return candidatePath == root || candidatePath.startsWith(rootPrefix);
#endif
}

QString stringValue(const QJsonObject &object, const QString &key)
{
    const QJsonValue value = object.value(key);
    return value.isString() ? value.toString().trimmed() : QString();
}

} // namespace

bool SystemAtlasSnapshot::isValid() const
{
    return error.isEmpty() && !modules.isEmpty();
}

int SystemAtlasSnapshot::evidencePresentCount() const
{
    int count = 0;
    for (const SystemAtlasModule &module : modules) {
        for (const SystemAtlasEvidence &entry : module.evidence) {
            if (entry.present) ++count;
        }
    }
    return count;
}

int SystemAtlasSnapshot::evidenceTotalCount() const
{
    int count = 0;
    for (const SystemAtlasModule &module : modules) {
        count += module.evidence.size();
    }
    return count;
}

int SystemAtlasSnapshot::materializedPeerCount() const
{
    int count = 0;
    for (const SystemAtlasPeer &peer : peers) {
        if (peer.safePath && peer.materialized) ++count;
    }
    return count;
}

QString SystemAtlasSnapshot::report() const
{
    QStringList lines;
    lines << QStringLiteral("DAK SYSTEM ATLAS / v1")
          << QStringLiteral("Mode: read-only local artifact inventory")
          << QStringLiteral("Evidence paths: %1/%2 present")
                .arg(evidencePresentCount()).arg(evidenceTotalCount())
          << QStringLiteral("Source snapshots: %1/%2 materialized")
                .arg(materializedPeerCount()).arg(peers.size());

    if (!error.isEmpty()) lines << QStringLiteral("Error: %1").arg(error);

    lines << QString() << QStringLiteral("SYSTEM COMPOSITION");
    for (const SystemAtlasModule &module : modules) {
        int present = 0;
        QStringList missing;
        for (const SystemAtlasEvidence &entry : module.evidence) {
            if (entry.present) {
                ++present;
            } else {
                missing.append(entry.safePath
                    ? QStringLiteral("missing: %1").arg(entry.path)
                    : QStringLiteral("unsafe path rejected: %1").arg(entry.path));
            }
        }
        lines << QStringLiteral("%1 · %2 · maturity=%3 · evidence=%4/%5")
            .arg(module.id, module.name, module.maturity)
            .arg(present).arg(module.evidence.size());
        for (const QString &entry : missing) lines << QStringLiteral("  %1").arg(entry);
    }

    lines << QString() << QStringLiteral("FEDERATED SOURCE PORTFOLIO");
    for (const SystemAtlasPeer &peer : peers) {
        const QString state = !peer.safePath ? QStringLiteral("unsafe path rejected")
            : (peer.materialized ? QStringLiteral("materialized") : QStringLiteral("not materialized"));
        lines << QStringLiteral("%1 · %2 · %3 · %4")
            .arg(peer.repository, peer.domain, state, peer.sourcePath);
    }

    if (!dependencyDirection.isEmpty()) {
        lines << QString() << QStringLiteral("DECLARED DEPENDENCY DIRECTION")
              << dependencyDirection.join(QStringLiteral(" -> "));
    }
    if (!forbiddenEdges.isEmpty()) {
        lines << QString() << QStringLiteral("FORBIDDEN DEPENDENCY EDGES");
        for (const auto &edge : forbiddenEdges) {
            lines << QStringLiteral("%1 -> %2").arg(edge.first, edge.second);
        }
    }

    lines << QString()
          << QStringLiteral("Boundary: source presence and manifest maturity are not proof of successful build, native boot, service health or runtime integration.")
          << QStringLiteral("No inspected source was built, imported for execution, or launched.");
    return lines.join(QLatin1Char('\n'));
}

SystemAtlasSnapshot SystemAtlas::inspect(const QString &rootPath)
{
    SystemAtlasSnapshot snapshot;
    const QFileInfo rootInfo(rootPath);
    const QString canonicalRoot = rootInfo.canonicalFilePath();
    if (!rootInfo.isDir() || canonicalRoot.isEmpty()) {
        snapshot.error = QStringLiteral("The DAK package root is not an accessible directory.");
        return snapshot;
    }

    QJsonObject systemsManifest;
    QString error;
    const QString systemsPath = QDir(canonicalRoot).filePath(
        QStringLiteral(".architecture/repository-systems.v1.json"));
    if (!readJsonObject(systemsPath, &systemsManifest, &error)) {
        snapshot.error = error;
        return snapshot;
    }
    if (stringValue(systemsManifest, QStringLiteral("schema"))
        != QStringLiteral("ivhs.repository-systems.v1")
        || !systemsManifest.value(QStringLiteral("systems")).isArray()) {
        snapshot.error = QStringLiteral("Unsupported repository-systems manifest schema.");
        return snapshot;
    }

    const QJsonArray systems = systemsManifest.value(QStringLiteral("systems")).toArray();
    for (const QJsonValue &value : systems) {
        if (!value.isObject()) continue;
        const QJsonObject item = value.toObject();
        SystemAtlasModule module;
        module.id = stringValue(item, QStringLiteral("id"));
        module.name = stringValue(item, QStringLiteral("name"));
        module.responsibility = stringValue(item, QStringLiteral("responsibility"));
        module.maturity = stringValue(item, QStringLiteral("maturity"));
        const QJsonValue evidenceValue = item.value(QStringLiteral("evidence_paths"));
        if (module.id.isEmpty() || module.name.isEmpty() || !evidenceValue.isArray()) continue;

        for (const QJsonValue &pathValue : evidenceValue.toArray()) {
            if (!pathValue.isString()) continue;
            SystemAtlasEvidence evidence;
            evidence.path = pathValue.toString().trimmed();
            evidence.safePath = isSafeRelativePath(evidence.path);
            evidence.present = evidence.safePath
                && pathExistsInsideRoot(canonicalRoot, evidence.path);
            module.evidence.append(evidence);
        }
        snapshot.modules.append(module);
    }

    if (snapshot.modules.isEmpty()) {
        snapshot.error = QStringLiteral("The composition manifest contains no usable system entries.");
        return snapshot;
    }

    QJsonObject boundaryManifest;
    const QString boundaryPath = QDir(canonicalRoot).filePath(
        QStringLiteral(".architecture/module-boundaries.v1.json"));
    if (readJsonObject(boundaryPath, &boundaryManifest, &error)) {
        const QJsonArray direction = boundaryManifest.value(QStringLiteral("dependency_direction")).toArray();
        for (const QJsonValue &entry : direction) {
            if (entry.isString()) snapshot.dependencyDirection.append(entry.toString());
        }
        const QJsonArray forbidden = boundaryManifest.value(QStringLiteral("forbidden_edges")).toArray();
        for (const QJsonValue &entry : forbidden) {
            if (!entry.isArray()) continue;
            const QJsonArray edge = entry.toArray();
            if (edge.size() == 2 && edge.at(0).isString() && edge.at(1).isString()) {
                snapshot.forbiddenEdges.append(qMakePair(edge.at(0).toString(), edge.at(1).toString()));
            }
        }
    }

    QJsonObject portfolioManifest;
    const QString portfolioPath = QDir(canonicalRoot).filePath(
        QStringLiteral("federation/repositories.v4.json"));
    if (!readJsonObject(portfolioPath, &portfolioManifest, &error)) {
        snapshot.error = error;
        return snapshot;
    }
    if (stringValue(portfolioManifest, QStringLiteral("schema"))
        != QStringLiteral("dak.source-portfolio.v4")
        || !portfolioManifest.value(QStringLiteral("repositories")).isArray()) {
        snapshot.error = QStringLiteral("Unsupported source-portfolio manifest schema.");
        return snapshot;
    }

    const QJsonArray repositories = portfolioManifest.value(QStringLiteral("repositories")).toArray();
    for (const QJsonValue &value : repositories) {
        if (!value.isObject()) continue;
        const QJsonObject item = value.toObject();
        SystemAtlasPeer peer;
        peer.id = stringValue(item, QStringLiteral("id"));
        peer.repository = stringValue(item, QStringLiteral("repository"));
        peer.domain = stringValue(item, QStringLiteral("domain"));
        peer.responsibility = stringValue(item, QStringLiteral("responsibility"));
        peer.sourcePath = stringValue(item, QStringLiteral("path"));
        if (peer.id.isEmpty() || peer.repository.isEmpty() || peer.sourcePath.isEmpty()) continue;
        peer.safePath = isSafeRelativePath(peer.sourcePath);
        peer.materialized = peer.safePath
            && pathExistsInsideRoot(canonicalRoot, peer.sourcePath)
            && QFileInfo(QDir(canonicalRoot).filePath(peer.sourcePath)).isDir();
        snapshot.peers.append(peer);
    }

    return snapshot;
}
