#include "repository_catalog.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QUrl>

#include <utility>

namespace {
constexpr qsizetype kMaxCatalogBytes = 256 * 1024;
constexpr qsizetype kMaxEntries = 128;
constexpr qsizetype kMaxTextLength = 512;

bool readRequiredText(const QJsonObject &object, const QString &key, QString *value)
{
    const QJsonValue item = object.value(key);
    if (!item.isString()) return false;
    const QString text = item.toString().trimmed();
    if (text.isEmpty() || text.size() > kMaxTextLength) return false;
    *value = text;
    return true;
}

bool validGitHubUrl(const QString &text, const QString &expectedPath, bool clone)
{
    const QUrl url(text, QUrl::StrictMode);
    if (!url.isValid() || url.scheme() != QStringLiteral("https")
        || url.host() != QStringLiteral("github.com") || url.port(-1) != -1
        || !url.userName().isEmpty() || !url.password().isEmpty()
        || !url.query().isEmpty() || !url.fragment().isEmpty()) return false;
    QString path = url.path();
    if (clone && path.endsWith(QStringLiteral(".git"))) path.chop(4);
    while (path.endsWith(QLatin1Char('/'))) path.chop(1);
    return path == expectedPath;
}

void setError(QString *error, const QString &message)
{
    if (error != nullptr) *error = message;
}
}

bool RepositoryCatalog::parse(const QByteArray &json, QVector<RepositoryEntry> *entries, QString *error)
{
    if (entries == nullptr) {
        setError(error, QStringLiteral("Output catalog pointer is null."));
        return false;
    }
    entries->clear();
    if (json.isEmpty() || json.size() > kMaxCatalogBytes) {
        setError(error, QStringLiteral("Catalog is empty or exceeds the 256 KiB limit."));
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError(error, QStringLiteral("Catalog JSON is invalid."));
        return false;
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("schema_version")).toString() != QStringLiteral("1.0.0")
        || root.value(QStringLiteral("owner")).toString() != QStringLiteral("Ivan-VHS")
        || root.value(QStringLiteral("catalog_kind")).toString() != QStringLiteral("local-repository-index")
        || root.value(QStringLiteral("live_provider")).toBool(true)) {
        setError(error, QStringLiteral("Catalog schema, owner or provider boundary is not supported."));
        return false;
    }

    const QJsonValue itemsValue = root.value(QStringLiteral("repositories"));
    if (!itemsValue.isArray()) {
        setError(error, QStringLiteral("Catalog repositories must be an array."));
        return false;
    }
    const QJsonArray items = itemsValue.toArray();
    if (items.isEmpty() || items.size() > kMaxEntries) {
        setError(error, QStringLiteral("Catalog must contain between 1 and 128 entries."));
        return false;
    }

    const QRegularExpression safeId(QStringLiteral("^[a-z0-9][a-z0-9-]{0,47}$"));
    const QRegularExpression safeName(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]{0,99}$"));
    const QRegularExpression safeBranch(QStringLiteral("^[A-Za-z0-9._/-]{1,100}$"));
    QSet<QString> seenIds;
    QVector<RepositoryEntry> parsed;
    parsed.reserve(items.size());

    for (qsizetype index = 0; index < items.size(); ++index) {
        if (!items.at(index).isObject()) {
            setError(error, QStringLiteral("Repository entry %1 is not an object.").arg(index));
            return false;
        }
        const QJsonObject object = items.at(index).toObject();
        RepositoryEntry entry;
        if (!readRequiredText(object, QStringLiteral("id"), &entry.id)
            || !safeId.match(entry.id).hasMatch()) {
            setError(error, QStringLiteral("Repository entry %1 has an invalid id.").arg(index));
            return false;
        }
        if (seenIds.contains(entry.id)) {
            setError(error, QStringLiteral("Duplicate repository id: %1.").arg(entry.id));
            return false;
        }
        seenIds.insert(entry.id);

        if (!readRequiredText(object, QStringLiteral("name"), &entry.name)
            || !safeName.match(entry.name).hasMatch()
            || !readRequiredText(object, QStringLiteral("full_name"), &entry.fullName)
            || !readRequiredText(object, QStringLiteral("domain"), &entry.domain)
            || !readRequiredText(object, QStringLiteral("role"), &entry.role)
            || !readRequiredText(object, QStringLiteral("description"), &entry.description)
            || !readRequiredText(object, QStringLiteral("default_branch"), &entry.defaultBranch)
            || !safeBranch.match(entry.defaultBranch).hasMatch()
            || !readRequiredText(object, QStringLiteral("visibility"), &entry.visibility)
            || !readRequiredText(object, QStringLiteral("html_url"), &entry.htmlUrl)
            || !readRequiredText(object, QStringLiteral("clone_url"), &entry.cloneUrl)) {
            setError(error, QStringLiteral("Repository entry %1 has missing or invalid metadata.").arg(index));
            return false;
        }

        if (entry.fullName != QStringLiteral("Ivan-VHS/") + entry.name
            || (entry.visibility != QStringLiteral("public")
                && entry.visibility != QStringLiteral("private"))) {
            setError(error, QStringLiteral("Repository entry %1 has inconsistent identity or visibility.").arg(index));
            return false;
        }
        const QString expectedPath = QStringLiteral("/Ivan-VHS/") + entry.name;
        if (!validGitHubUrl(entry.htmlUrl, expectedPath, false)
            || !validGitHubUrl(entry.cloneUrl, expectedPath, true)) {
            setError(error, QStringLiteral("Repository entry %1 has an unsafe GitHub URL.").arg(index));
            return false;
        }
        parsed.push_back(std::move(entry));
    }

    *entries = std::move(parsed);
    if (error != nullptr) error->clear();
    return true;
}
