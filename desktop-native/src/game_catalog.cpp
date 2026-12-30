#include "game_catalog.hpp"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>
#include <QUrl>

#include <utility>

namespace {
constexpr qint64 kMaximumCatalogueBytes = 256 * 1024;
constexpr int kMaximumGames = 100;

bool validNativeCatalogEntry(const QString &id, const QString &status, bool launchable)
{
    if (launchable || id.isEmpty() || id.size() > 64
        || status.isEmpty() || status.size() > 32
        || id.startsWith(QLatin1Char('-')) || id.endsWith(QLatin1Char('-'))
        || id.contains(QStringLiteral("--"))) {
        return false;
    }

    for (const QChar character : id) {
        const ushort code = character.unicode();
        const bool lower = code >= static_cast<ushort>('a') && code <= static_cast<ushort>('z');
        const bool digit = code >= static_cast<ushort>('0') && code <= static_cast<ushort>('9');
        if (!lower && !digit && code != static_cast<ushort>('-')) return false;
    }

    static const QSet<QString> allowedMaturityStates{
        QStringLiteral("planned"),
        QStringLiteral("in_review"),
        QStringLiteral("external_pending")
    };
    return allowedMaturityStates.contains(status);
}

bool readText(
    const QJsonObject &object,
    const QString &key,
    int maximumLength,
    QString *value)
{
    const QJsonValue field = object.value(key);
    if (!field.isString()) return false;

    const QString candidate = field.toString().trimmed();
    if (candidate.isEmpty() || candidate.size() > maximumLength) return false;

    *value = candidate;
    return true;
}

bool isTrustedGitHubUrl(const QString &value)
{
    if (value.isEmpty()) return true;

    const QUrl url(value);
    return url.isValid()
        && url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) == 0
        && url.host().compare(QStringLiteral("github.com"), Qt::CaseInsensitive) == 0
        && url.userInfo().isEmpty()
        && url.port(-1) == -1
        && url.path().startsWith(QLatin1Char('/'))
        && !url.path().contains(QStringLiteral("/../"));
}

bool readOptionalUrl(
    const QJsonObject &object,
    const QString &key,
    QString *value)
{
    const QJsonValue field = object.value(key);
    if (field.isNull()) {
        value->clear();
        return true;
    }
    if (!field.isString()) return false;

    const QString candidate = field.toString().trimmed();
    if (candidate.isEmpty() || candidate.size() > 512 || !isTrustedGitHubUrl(candidate)) {
        return false;
    }

    *value = candidate;
    return true;
}
}

bool GameCatalog::load(const QString &filePath, GameCatalog *catalog, QString *error)
{
    if (catalog == nullptr || error == nullptr) return false;
    error->clear();

    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile() || info.size() < 1 || info.size() > kMaximumCatalogueBytes) {
        *error = QStringLiteral("Game catalogue is missing, not a regular file, empty or larger than 256 KiB.");
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("Cannot open game catalogue: %1").arg(file.errorString());
        return false;
    }

    const QByteArray payload = file.read(kMaximumCatalogueBytes + 1);
    if (file.error() != QFileDevice::NoError || payload.size() > kMaximumCatalogueBytes) {
        *error = QStringLiteral("Game catalogue could not be read within the 256 KiB limit.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *error = QStringLiteral("Game catalogue JSON is invalid: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.game-catalog.v1")
        || root.value(QStringLiteral("version")).toInt(-1) != 1) {
        *error = QStringLiteral("Unsupported game catalogue schema or version.");
        return false;
    }

    const QJsonValue gamesValue = root.value(QStringLiteral("games"));
    if (!gamesValue.isArray() || gamesValue.toArray().isEmpty()
        || gamesValue.toArray().size() > kMaximumGames) {
        *error = QStringLiteral("Game catalogue must contain between 1 and 100 entries.");
        return false;
    }

    QVector<GameCatalogEntry> parsedGames;
    QSet<QString> seenIds;
    const QJsonArray rows = gamesValue.toArray();
    parsedGames.reserve(rows.size());

    for (qsizetype index = 0; index < rows.size(); ++index) {
        if (!rows.at(index).isObject()) {
            *error = QStringLiteral("Game catalogue entry %1 is not an object.").arg(index);
            return false;
        }

        const QJsonObject row = rows.at(index).toObject();
        GameCatalogEntry entry;
        if (!readText(row, QStringLiteral("id"), 64, &entry.id)
            || !readText(row, QStringLiteral("name"), 80, &entry.name)
            || !readText(row, QStringLiteral("genre"), 100, &entry.genre)
            || !readText(row, QStringLiteral("collection"), 100, &entry.collection)
            || !readText(row, QStringLiteral("status"), 32, &entry.status)
            || !readText(row, QStringLiteral("status_label"), 80, &entry.statusLabel)
            || !readText(row, QStringLiteral("summary"), 600, &entry.summary)) {
            *error = QStringLiteral("Game catalogue entry %1 has missing or oversized text fields.").arg(index);
            return false;
        }

        const QJsonValue launchableValue = row.value(QStringLiteral("launchable"));
        if (!launchableValue.isBool() || launchableValue.toBool()) {
            *error = QStringLiteral("Game catalogue entry %1 claims an unverified launch capability.").arg(index);
            return false;
        }
        entry.launchable = false;

        if (!readOptionalUrl(row, QStringLiteral("source_url"), &entry.sourceUrl)
            || !readOptionalUrl(row, QStringLiteral("tracking_url"), &entry.trackingUrl)) {
            *error = QStringLiteral("Game catalogue entry %1 contains an unsafe external URL.").arg(index);
            return false;
        }

        if (!validNativeCatalogEntry(entry.id, entry.status, entry.launchable)) {
            *error = QStringLiteral("Game catalogue entry %1 violates the native catalog contract.").arg(index);
            return false;
        }

        if (seenIds.contains(entry.id)) {
            *error = QStringLiteral("Game catalogue contains duplicate id '%1'.").arg(entry.id);
            return false;
        }
        seenIds.insert(entry.id);
        parsedGames.push_back(std::move(entry));
    }

    catalog->games_ = std::move(parsedGames);
    return true;
}

const QVector<GameCatalogEntry> &GameCatalog::games() const noexcept
{
    return games_;
}

const GameCatalogEntry *GameCatalog::find(const QString &id) const noexcept
{
    for (const GameCatalogEntry &entry : games_) {
        if (entry.id == id) return &entry;
    }
    return nullptr;
}
