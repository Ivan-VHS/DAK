#ifndef DAK_MORA_RCC_USAGE_JOURNAL_H
#define DAK_MORA_RCC_USAGE_JOURNAL_H

#include <QMutex>
#include <QString>
#include <QVector>

#include <QtGlobal>

struct RccUsageAggregate {
    QString surfaceId;
    int opens = 0;
    int missingSurfaces = 0;
    int partialSurfaces = 0;
    int failedActions = 0;
    int completedActions = 0;
    qint64 lastSeenMs = 0;
};

class RccUsageJournal final {
public:
    static RccUsageJournal &instance();

    bool enabled() const;
    void setEnabled(bool enabled);

    // Only fixed event identifiers and catalog surface IDs are accepted.
    // Text input, keystrokes, document contents, audio samples and file paths
    // are deliberately outside this journal's schema.
    void record(const QString &surfaceId, const QString &eventId);

    QVector<RccUsageAggregate> aggregate() const;
    int storedEventCount() const;
    void clear();

private:
    struct Event {
        qint64 timestampMs = 0;
        QString surfaceId;
        QString eventId;
    };

    RccUsageJournal();
    void load();
    void pruneLocked(qint64 nowMs);
    void saveLocked() const;
    static bool validSurfaceId(const QString &surfaceId);
    static bool validEventId(const QString &eventId);

    mutable QMutex mutex_;
    QVector<Event> events_;
    bool enabled_ = false;
};

#endif
