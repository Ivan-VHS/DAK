#include "onecore_catalog.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>
#include <QUrl>

#include <cmath>

namespace {
constexpr qint64 kMaximumManifestBytes = 256 * 1024;
constexpr int kMaximumGroups = 16;
constexpr int kMaximumCatalogues = 64;
constexpr qint64 kMaximumDeclaredCount = 1000000;

QString stringValue(const QJsonObject &object, const QString &key)
{
    const QJsonValue value = object.value(key);
    return value.isString() ? value.toString().trimmed() : QString();
}

bool requiredString(const QJsonObject &object, const QString &key,
                    QString *output, QString *error)
{
    *output = stringValue(object, key);
    if (output->isEmpty()) {
        *error = QStringLiteral("Required field '%1' is missing or empty.").arg(key);
        return false;
    }
    return true;
}

bool pathIsInsideRoot(const QString &canonicalRoot,
                      const QString &canonicalCandidate)
{
    if (canonicalRoot.isEmpty() || canonicalCandidate.isEmpty()) return false;

    const QString root = QDir::cleanPath(QDir::fromNativeSeparators(canonicalRoot));
    const QString candidate = QDir::cleanPath(QDir::fromNativeSeparators(canonicalCandidate));
    const QString prefix = root.endsWith(QLatin1Char('/'))
        ? root : root + QLatin1Char('/');

#ifdef Q_OS_WIN
    return candidate.compare(root, Qt::CaseInsensitive) == 0
        || candidate.startsWith(prefix, Qt::CaseInsensitive);
#else
    return candidate == root || candidate.startsWith(prefix);
#endif
}

bool validReferenceUrl(const QString &text)
{
    if (text.isEmpty()) return true;

    const QUrl url(text);
    if (!url.isValid() || url.scheme() != QStringLiteral("https")
        || url.host().isEmpty() || url.userInfo().size() > 0) {
        return false;
    }

    const QString host = url.host().toLower();
    return host == QStringLiteral("github.com");
}

bool readManifest(const QString &path, QJsonObject *object, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("Cannot open OneCore catalogue manifest: %1")
            .arg(file.errorString());
        return false;
    }
    if (file.size() <= 0 || file.size() > kMaximumManifestBytes) {
        *error = QStringLiteral("OneCore manifest size is outside the allowed range.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *error = QStringLiteral("OneCore manifest is not a valid JSON object: %1")
            .arg(parseError.errorString());
        return false;
    }

    *object = document.object();
    return true;
}
} // namespace

bool OneCoreCatalogSnapshot::isValid() const noexcept
{
    return error.isEmpty() && rootEntryCount == 1
        && !applicationId.isEmpty() && !applicationName.isEmpty()
        && !groups.isEmpty() && catalogueCount() > 0;
}

int OneCoreCatalogSnapshot::catalogueCount() const noexcept
{
    int count = 0;
    for (const OneCoreCatalogGroup &group : groups) {
        count += static_cast<int>(group.catalogues.size());
    }
    return count;
}

int OneCoreCatalogSnapshot::sourcePresentCount() const noexcept
{
    int count = 0;
    for (const OneCoreCatalogGroup &group : groups) {
        for (const OneCoreCatalogSource &catalogue : group.catalogues) {
            if (catalogue.sourcePresent) ++count;
        }
    }
    return count;
}

int OneCoreCatalogSnapshot::sourceMissingCount() const noexcept
{
    return catalogueCount() - sourcePresentCount();
}

const OneCoreCatalogSource *OneCoreCatalogSnapshot::find(
    const QString &catalogueId) const noexcept
{
    for (const OneCoreCatalogGroup &group : groups) {
        for (const OneCoreCatalogSource &catalogue : group.catalogues) {
            if (catalogue.id == catalogueId) return &catalogue;
        }
    }
    return nullptr;
}

bool OneCoreCatalog::isSafeRepositoryPath(const QString &relativePath)
{
    if (relativePath.trimmed().isEmpty()
        || relativePath.contains(QLatin1Char('\\'))
        || relativePath.contains(QChar::Null)
        || relativePath.contains(QLatin1Char(':'))
        || QDir::isAbsolutePath(relativePath)
        || relativePath.startsWith(QLatin1Char('/'))) {
        return false;
    }

    const QStringList segments = relativePath.split(QLatin1Char('/'), Qt::KeepEmptyParts);
    if (segments.isEmpty()) return false;
    for (const QString &segment : segments) {
        if (segment.isEmpty() || segment == QStringLiteral(".")
            || segment == QStringLiteral("..")) {
            return false;
        }
    }

    const QString cleaned = QDir::cleanPath(relativePath);
    return cleaned != QStringLiteral(".") && cleaned != QStringLiteral("..")
        && !cleaned.startsWith(QStringLiteral("../"));
}

bool OneCoreCatalog::load(const QString &repositoryRoot,
                          OneCoreCatalogSnapshot *snapshot,
                          QString *error)
{
    if (snapshot == nullptr || error == nullptr) return false;
    *snapshot = OneCoreCatalogSnapshot{};
    error->clear();

    const QFileInfo rootInfo(repositoryRoot);
    const QString canonicalRoot = rootInfo.canonicalFilePath();
    if (!rootInfo.isDir() || canonicalRoot.isEmpty()) {
        *error = QStringLiteral("DAK repository root is not an accessible directory.");
        snapshot->error = *error;
        return false;
    }

    const QString manifestRelative = QStringLiteral("system/onecore/catalogs.v1.json");
    const QString manifestPath = QDir(canonicalRoot).filePath(manifestRelative);
    const QFileInfo manifestInfo(manifestPath);
    if (!isSafeRepositoryPath(manifestRelative)) {
        *error = QStringLiteral("Internal OneCore manifest path is unsafe.");
        snapshot->error = *error;
        return false;
    }
    if (!manifestInfo.isFile()
        || !pathIsInsideRoot(canonicalRoot, manifestInfo.canonicalFilePath())) {
        *error = QStringLiteral("OneCore manifest must be a regular file inside the repository.");
        snapshot->error = *error;
        return false;
    }

    QJsonObject document;
    if (!readManifest(manifestPath, &document, error)) {
        snapshot->error = *error;
        return false;
    }

    if (stringValue(document, QStringLiteral("schema"))
            != QStringLiteral("dak.onecore.catalog-federation.v1")
        || document.value(QStringLiteral("version")).toInt(-1) != 1) {
        *error = QStringLiteral("Unsupported OneCore catalogue schema or version.");
        snapshot->error = *error;
        return false;
    }

    const QJsonObject application = document.value(QStringLiteral("application")).toObject();
    if (!requiredString(application, QStringLiteral("id"),
                        &snapshot->applicationId, error)
        || !requiredString(application, QStringLiteral("name"),
                           &snapshot->applicationName, error)
        || !requiredString(application, QStringLiteral("entrypoint"),
                           &snapshot->entrypoint, error)) {
        snapshot->error = *error;
        return false;
    }

    const QJsonValue rootCountValue = application.value(QStringLiteral("root_entry_count"));
    if (!rootCountValue.isDouble()
        || std::floor(rootCountValue.toDouble()) != rootCountValue.toDouble()
        || rootCountValue.toInt(-1) != 1
        || document.value(QStringLiteral("counting_policy")).toObject()
               .value(QStringLiteral("catalogue_counts_are_not_additive")).toBool(false) != true) {
        *error = QStringLiteral("OneCore must expose exactly one root entry and non-additive catalogue counts.");
        snapshot->error = *error;
        return false;
    }
    snapshot->rootEntryCount = 1;

    const QJsonValue groupsValue = document.value(QStringLiteral("groups"));
    if (!groupsValue.isArray()) {
        *error = QStringLiteral("OneCore groups must be a JSON array.");
        snapshot->error = *error;
        return false;
    }

    const QJsonArray groups = groupsValue.toArray();
    if (groups.isEmpty() || groups.size() > kMaximumGroups) {
        *error = QStringLiteral("OneCore group count is outside the supported range.");
        snapshot->error = *error;
        return false;
    }

    QSet<QString> groupIds;
    QSet<QString> catalogueIds;
    int totalCatalogues = 0;

    for (const QJsonValue &groupValue : groups) {
        if (!groupValue.isObject()) {
            *error = QStringLiteral("OneCore group entry must be an object.");
            snapshot->error = *error;
            return false;
        }

        const QJsonObject groupObject = groupValue.toObject();
        OneCoreCatalogGroup group;
        if (!requiredString(groupObject, QStringLiteral("id"), &group.id, error)
            || !requiredString(groupObject, QStringLiteral("label"), &group.label, error)
            || !requiredString(groupObject, QStringLiteral("description"),
                               &group.description, error)) {
            snapshot->error = *error;
            return false;
        }
        if (groupIds.contains(group.id)) {
            *error = QStringLiteral("Duplicate OneCore group ID: %1").arg(group.id);
            snapshot->error = *error;
            return false;
        }
        groupIds.insert(group.id);

        const QJsonValue cataloguesValue = groupObject.value(QStringLiteral("catalogues"));
        if (!cataloguesValue.isArray() || cataloguesValue.toArray().isEmpty()) {
            *error = QStringLiteral("Every OneCore group must contain at least one catalogue.");
            snapshot->error = *error;
            return false;
        }

        const QJsonArray catalogues = cataloguesValue.toArray();
        totalCatalogues += catalogues.size();
        if (totalCatalogues > kMaximumCatalogues) {
            *error = QStringLiteral("OneCore catalogue count exceeds its configured limit.");
            snapshot->error = *error;
            return false;
        }

        for (const QJsonValue &catalogueValue : catalogues) {
            if (!catalogueValue.isObject()) {
                *error = QStringLiteral("OneCore catalogue descriptor must be an object.");
                snapshot->error = *error;
                return false;
            }

            const QJsonObject item = catalogueValue.toObject();
            OneCoreCatalogSource catalogue;
            if (!requiredString(item, QStringLiteral("id"), &catalogue.id, error)
                || !requiredString(item, QStringLiteral("label"), &catalogue.label, error)
                || !requiredString(item, QStringLiteral("unit"), &catalogue.unit, error)
                || !requiredString(item, QStringLiteral("owner"), &catalogue.owner, error)
                || !requiredString(item, QStringLiteral("maturity"), &catalogue.maturity, error)
                || !requiredString(item, QStringLiteral("canonical_source"),
                                   &catalogue.sourcePath, error)) {
                snapshot->error = *error;
                return false;
            }

            if (catalogueIds.contains(catalogue.id)) {
                *error = QStringLiteral("Duplicate OneCore catalogue ID: %1").arg(catalogue.id);
                snapshot->error = *error;
                return false;
            }
            catalogueIds.insert(catalogue.id);

            const QJsonValue countValue = item.value(QStringLiteral("declared_count"));
            if (!countValue.isDouble()
                || std::floor(countValue.toDouble()) != countValue.toDouble()
                || countValue.toDouble() < 1
                || countValue.toDouble() > static_cast<double>(kMaximumDeclaredCount)) {
                *error = QStringLiteral("Invalid declared_count for catalogue %1.").arg(catalogue.id);
                snapshot->error = *error;
                return false;
            }
            catalogue.declaredCount = static_cast<qint64>(countValue.toDouble());

            if (!isSafeRepositoryPath(catalogue.sourcePath)) {
                *error = QStringLiteral("Unsafe canonical source path in catalogue %1.")
                    .arg(catalogue.id);
                snapshot->error = *error;
                return false;
            }
            catalogue.sourceSafe = true;

            const QFileInfo sourceInfo(QDir(canonicalRoot).filePath(catalogue.sourcePath));
            if (sourceInfo.exists()) {
                const QString canonicalSource = sourceInfo.canonicalFilePath();
                if (!sourceInfo.isFile() || !pathIsInsideRoot(canonicalRoot, canonicalSource)) {
                    *error = QStringLiteral("Canonical source escapes the repository or is not a file: %1")
                        .arg(catalogue.sourcePath);
                    snapshot->error = *error;
                    return false;
                }
                catalogue.canonicalSourcePath = canonicalSource;
                catalogue.sourcePresent = true;
            }

            const QJsonValue relatedValue = item.value(QStringLiteral("related_sources"));
            if (!relatedValue.isArray()) {
                *error = QStringLiteral("related_sources must be an array for catalogue %1.")
                    .arg(catalogue.id);
                snapshot->error = *error;
                return false;
            }
            for (const QJsonValue &related : relatedValue.toArray()) {
                if (!related.isString()
                    || !isSafeRepositoryPath(related.toString().trimmed())) {
                    *error = QStringLiteral("Unsafe related source path in catalogue %1.")
                        .arg(catalogue.id);
                    snapshot->error = *error;
                    return false;
                }
                catalogue.relatedSources.append(related.toString().trimmed());
            }

            catalogue.referenceUrl = stringValue(item, QStringLiteral("reference_url"));
            if (!validReferenceUrl(catalogue.referenceUrl)) {
                *error = QStringLiteral("Only valid HTTPS GitHub references are allowed for catalogue %1.")
                    .arg(catalogue.id);
                snapshot->error = *error;
                return false;
            }
            catalogue.notes = stringValue(item, QStringLiteral("notes"));
            group.catalogues.append(catalogue);
        }

        snapshot->groups.append(group);
    }

    if (!snapshot->isValid()) {
        *error = QStringLiteral("OneCore catalogue snapshot is empty or incomplete.");
        snapshot->error = *error;
        return false;
    }

    return true;
}
