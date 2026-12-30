#include "rcc_usage_journal.h"

#include <QDateTime>
#include <QMap>
#include <QStringList>
#include <QMutexLocker>
#include <QSettings>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>
#include <utility>

namespace {
constexpr int kMaximumEvents = 512;
constexpr qint64 kRetentionMs = 30LL * 24LL * 60LL * 60LL * 1000LL;
const QString kSettingsGroup = QStringLiteral("RCC/UsageJournal");
}

RccUsageJournal &RccUsageJournal::instance()
{
    static RccUsageJournal journal;
    return journal;
}

RccUsageJournal::RccUsageJournal()
{
    load();
}

bool RccUsageJournal::validSurfaceId(const QString &surfaceId)
{
    if (surfaceId.isEmpty() || surfaceId.size() > 96) return false;
    for (const QChar character : surfaceId) {
        const ushort value = character.unicode();
        const bool allowed =
            (value >= 'a' && value <= 'z') ||
            (value >= 'A' && value <= 'Z') ||
            (value >= '0' && value <= '9') ||
            value == '.' || value == '_' || value == '-';
        if (!allowed) return false;
    }
    return true;
}

bool RccUsageJournal::validEventId(const QString &eventId)
{
    static const QStringList allowed{
        QStringLiteral("window.open"),
        QStringLiteral("surface.missing"),
        QStringLiteral("surface.partial"),
        QStringLiteral("action.failed"),
        QStringLiteral("action.completed")
    };
    return allowed.contains(eventId);
}

void RccUsageJournal::load()
{
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("Duck Mora"));
    settings.beginGroup(kSettingsGroup);
    enabled_ = settings.value(QStringLiteral("enabled"), false).toBool();

    const QVariantList rows = settings.value(QStringLiteral("events")).toList();
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qsizetype firstRow = std::max<qsizetype>(
        0, rows.size() - static_cast<qsizetype>(kMaximumEvents));
    events_.reserve(rows.size() - firstRow);
    for (qsizetype index = firstRow; index < rows.size(); ++index) {
        const QVariantMap item = rows.at(index).toMap();
        Event event;
        event.timestampMs = item.value(QStringLiteral("time")).toLongLong();
        event.surfaceId = item.value(QStringLiteral("surface")).toString();
        event.eventId = item.value(QStringLiteral("event")).toString();
        if (event.timestampMs <= 0 || event.timestampMs > now + 5LL * 60LL * 1000LL ||
            !validSurfaceId(event.surfaceId) || !validEventId(event.eventId)) {
            continue;
        }
        events_.push_back(std::move(event));
    }
    settings.endGroup();
    pruneLocked(now);
    if (events_.size() != rows.size()) saveLocked();
}

bool RccUsageJournal::enabled() const
{
    QMutexLocker locker(&mutex_);
    return enabled_;
}

void RccUsageJournal::setEnabled(bool enabled)
{
    QMutexLocker locker(&mutex_);
    if (enabled_ == enabled) return;
    enabled_ = enabled;
    saveLocked();
}

void RccUsageJournal::record(const QString &surfaceId, const QString &eventId)
{
    if (!validSurfaceId(surfaceId) || !validEventId(eventId)) return;

    QMutexLocker locker(&mutex_);
    if (!enabled_) return;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    pruneLocked(now);
    events_.push_back(Event{now, surfaceId, eventId});
    if (events_.size() > kMaximumEvents) {
        events_.remove(0, events_.size() - kMaximumEvents);
    }
    saveLocked();
}

void RccUsageJournal::pruneLocked(qint64 nowMs)
{
    const qint64 cutoff = nowMs - kRetentionMs;
    events_.erase(
        std::remove_if(events_.begin(), events_.end(),
            [cutoff](const Event &event) { return event.timestampMs < cutoff; }),
        events_.end());
    if (events_.size() > kMaximumEvents) {
        events_.remove(0, events_.size() - kMaximumEvents);
    }
}

void RccUsageJournal::saveLocked() const
{
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("Duck Mora"));
    settings.beginGroup(kSettingsGroup);
    settings.setValue(QStringLiteral("enabled"), enabled_);

    QVariantList rows;
    rows.reserve(events_.size());
    for (const Event &event : events_) {
        QVariantMap item;
        item.insert(QStringLiteral("time"), event.timestampMs);
        item.insert(QStringLiteral("surface"), event.surfaceId);
        item.insert(QStringLiteral("event"), event.eventId);
        rows.push_back(item);
    }
    settings.setValue(QStringLiteral("events"), rows);
    settings.endGroup();
    settings.sync();
}

QVector<RccUsageAggregate> RccUsageJournal::aggregate() const
{
    QMutexLocker locker(&mutex_);
    QMap<QString, RccUsageAggregate> bySurface;
    for (const Event &event : events_) {
        auto it = bySurface.find(event.surfaceId);
        if (it == bySurface.end()) {
            RccUsageAggregate aggregate;
            aggregate.surfaceId = event.surfaceId;
            it = bySurface.insert(event.surfaceId, aggregate);
        }
        it->lastSeenMs = std::max(it->lastSeenMs, event.timestampMs);
        if (event.eventId == QStringLiteral("window.open")) ++it->opens;
        else if (event.eventId == QStringLiteral("surface.missing")) ++it->missingSurfaces;
        else if (event.eventId == QStringLiteral("surface.partial")) ++it->partialSurfaces;
        else if (event.eventId == QStringLiteral("action.failed")) ++it->failedActions;
        else if (event.eventId == QStringLiteral("action.completed")) ++it->completedActions;
    }

    QVector<RccUsageAggregate> result;
    result.reserve(bySurface.size());
    for (auto it = bySurface.cbegin(); it != bySurface.cend(); ++it) {
        result.push_back(it.value());
    }
    std::sort(result.begin(), result.end(),
        [](const RccUsageAggregate &left, const RccUsageAggregate &right) {
            if (left.lastSeenMs != right.lastSeenMs) return left.lastSeenMs > right.lastSeenMs;
            return left.surfaceId < right.surfaceId;
        });
    return result;
}

int RccUsageJournal::storedEventCount() const
{
    QMutexLocker locker(&mutex_);
    return events_.size();
}

void RccUsageJournal::clear()
{
    QMutexLocker locker(&mutex_);
    events_.clear();
    saveLocked();
}
