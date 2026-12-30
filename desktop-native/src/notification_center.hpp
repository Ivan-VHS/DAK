#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

namespace dak::notifications {

enum class Severity {
    Info,
    Success,
    Warning,
    Error
};

enum class Filter {
    All,
    Unread,
    Important
};

struct Entry {
    QString id;
    QString title;
    QString body;
    QString source;
    Severity severity = Severity::Info;
    QDateTime createdAtUtc;
    bool read = false;
};

class Model final {
public:
    static constexpr int kMaxEntries = 100;

    bool load(const QByteArray &payload);
    bool loadLegacy(const QStringList &history);
    QByteArray save() const;

    bool post(Entry entry);
    bool markRead(const QString &id);
    void markAllRead();
    void clear();

    int unreadCount() const;
    QVector<Entry> visible(Filter filter) const;
    const QVector<Entry> &entries() const noexcept;

    static QString severityLabel(Severity severity);
    static bool isValid(const Entry &entry);

private:
    QVector<Entry> entries_;
};

} // namespace dak::notifications
