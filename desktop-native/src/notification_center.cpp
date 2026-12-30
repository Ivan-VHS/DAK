#include "notification_center.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSet>
#include <utility>
#include <QUuid>

namespace dak::notifications {
namespace {

QString severityName(Severity severity)
{
    switch (severity) {
    case Severity::Info: return QStringLiteral("info");
    case Severity::Success: return QStringLiteral("success");
    case Severity::Warning: return QStringLiteral("warning");
    case Severity::Error: return QStringLiteral("error");
    }
    return {};
}

bool parseSeverity(const QString &name, Severity *severity)
{
    if (severity == nullptr) return false;
    if (name == QStringLiteral("info")) *severity = Severity::Info;
    else if (name == QStringLiteral("success")) *severity = Severity::Success;
    else if (name == QStringLiteral("warning")) *severity = Severity::Warning;
    else if (name == QStringLiteral("error")) *severity = Severity::Error;
    else return false;
    return true;
}

QDateTime parseTimestamp(const QString &value)
{
    QDateTime timestamp = QDateTime::fromString(value, Qt::ISODateWithMs);
    if (!timestamp.isValid()) timestamp = QDateTime::fromString(value, Qt::ISODate);
    return timestamp.isValid() ? timestamp.toUTC() : QDateTime{};
}

} // namespace

bool Model::load(const QByteArray &payload)
{
    if (payload.size() > 65536) return false;

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) return false;

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.notification-center.v1")
        || root.value(QStringLiteral("version")).toInt(-1) != 1
        || !root.value(QStringLiteral("entries")).isArray()) {
        return false;
    }

    const QJsonArray rows = root.value(QStringLiteral("entries")).toArray();
    if (rows.size() > kMaxEntries) return false;

    QVector<Entry> candidate;
    QSet<QString> ids;
    candidate.reserve(rows.size());

    for (const QJsonValue &value : rows) {
        if (!value.isObject()) return false;
        const QJsonObject row = value.toObject();
        if (!row.value(QStringLiteral("id")).isString()
            || !row.value(QStringLiteral("title")).isString()
            || !row.value(QStringLiteral("body")).isString()
            || !row.value(QStringLiteral("source")).isString()
            || !row.value(QStringLiteral("severity")).isString()
            || !row.value(QStringLiteral("created_at")).isString()
            || !row.value(QStringLiteral("read")).isBool()) {
            return false;
        }

        Entry entry;
        entry.id = row.value(QStringLiteral("id")).toString();
        entry.title = row.value(QStringLiteral("title")).toString();
        entry.body = row.value(QStringLiteral("body")).toString();
        entry.source = row.value(QStringLiteral("source")).toString();
        entry.createdAtUtc = parseTimestamp(row.value(QStringLiteral("created_at")).toString());
        entry.read = row.value(QStringLiteral("read")).toBool();

        if (!parseSeverity(row.value(QStringLiteral("severity")).toString(), &entry.severity)
            || !isValid(entry) || ids.contains(entry.id)) {
            return false;
        }
        ids.insert(entry.id);
        candidate.append(std::move(entry));
    }

    entries_ = std::move(candidate);
    return true;
}

bool Model::loadLegacy(const QStringList &history)
{
    QVector<Entry> candidate;

    for (const QString &raw : history) {
        if (candidate.size() >= kMaxEntries) break;
        QString line = raw.left(400).trimmed();
        if (line.isEmpty()) continue;

        QDateTime timestamp;
        const qsizetype separator = line.indexOf(QStringLiteral(" · "));
        if (separator >= 0) {
            timestamp = QDateTime::fromString(line.left(separator), QStringLiteral("dd.MM.yyyy HH:mm:ss"));
            line = line.mid(separator + 3).trimmed();
        }
        if (line.isEmpty()) continue;
        if (!timestamp.isValid()) timestamp = QDateTime::currentDateTime();
        
        Entry entry;
        entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        entry.title = QStringLiteral("Событие");
        entry.body = line.left(240);
        entry.source = QStringLiteral("Mora Shell");
        entry.severity = Severity::Info;
        entry.createdAtUtc = timestamp.toUTC();
        entry.read = true;
        candidate.append(std::move(entry));
    }

    entries_ = std::move(candidate);
    return true;
}

QByteArray Model::save() const
{
    QJsonArray rows;
    for (const Entry &entry : entries_) {
        QJsonObject row;
        row.insert(QStringLiteral("id"), entry.id);
        row.insert(QStringLiteral("title"), entry.title);
        row.insert(QStringLiteral("body"), entry.body);
        row.insert(QStringLiteral("source"), entry.source);
        row.insert(QStringLiteral("severity"), severityName(entry.severity));
        row.insert(QStringLiteral("created_at"), entry.createdAtUtc.toUTC().toString(Qt::ISODateWithMs));
        row.insert(QStringLiteral("read"), entry.read);
        rows.append(row);
    }

    QJsonObject root;
    root.insert(QStringLiteral("schema"), QStringLiteral("dak.notification-center.v1"));
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("entries"), rows);
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

bool Model::post(Entry entry)
{
    entry.id = entry.id.trimmed();
    if (entry.id.isEmpty()) {
        entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    }
    entry.title = entry.title.trimmed();
    entry.body = entry.body.trimmed();
    entry.source = entry.source.trimmed();
    if (entry.createdAtUtc.isValid()) entry.createdAtUtc = entry.createdAtUtc.toUTC();

    if (!entry.createdAtUtc.isValid()) entry.createdAtUtc = QDateTime::currentDateTimeUtc();
    if (!isValid(entry)) return false;

    for (const Entry &existing : entries_) {
        if (existing.id == entry.id) return false;
    }

    entries_.prepend(std::move(entry));
    while (entries_.size() > kMaxEntries) entries_.removeLast();
    return true;
}

bool Model::markRead(const QString &id)
{
    if (id.isEmpty()) return false;
    for (Entry &entry : entries_) {
        if (entry.id == id) {
            if (entry.read) return false;
            entry.read = true;
            return true;
        }
    }
    return false;
}

void Model::markAllRead()
{
    for (Entry &entry : entries_) entry.read = true;
}

void Model::clear()
{
    entries_.clear();
}

int Model::unreadCount() const
{
    int count = 0;
    for (const Entry &entry : entries_) {
        if (!entry.read) ++count;
    }
    return count;
}

QVector<Entry> Model::visible(Filter filter) const
{
    QVector<Entry> result;
    result.reserve(entries_.size());
    for (const Entry &entry : entries_) {
        if (filter == Filter::Unread && entry.read) continue;
        if (filter == Filter::Important
            && entry.severity != Severity::Warning
            && entry.severity != Severity::Error) {
            continue;
        }
        result.append(entry);
    }
    return result;
}

const QVector<Entry> &Model::entries() const noexcept
{
    return entries_;
}

QString Model::severityLabel(Severity severity)
{
    switch (severity) {
    case Severity::Info: return QStringLiteral("ИНФО");
    case Severity::Success: return QStringLiteral("ГОТОВО");
    case Severity::Warning: return QStringLiteral("ВНИМАНИЕ");
    case Severity::Error: return QStringLiteral("ОШИБКА");
    }
    return QStringLiteral("СОБЫТИЕ");
}

bool Model::isValid(const Entry &entry)
{
    static const QRegularExpression idPattern(QStringLiteral("^[A-Za-z0-9_-]{1,64}$"));
    const bool knownSeverity = severityName(entry.severity).size() > 0;
    return idPattern.match(entry.id).hasMatch()
        && !entry.title.isEmpty() && entry.title.size() <= 80
        && !entry.body.isEmpty() && entry.body.size() <= 240
        && !entry.source.isEmpty() && entry.source.size() <= 64
        && knownSeverity
        && entry.createdAtUtc.isValid();
}

} // namespace dak::notifications
