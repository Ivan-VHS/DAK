#include "notification_center.hpp"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <utility>

using dak::notifications::Entry;
using dak::notifications::Filter;
using dak::notifications::Model;
using dak::notifications::Severity;

static Entry event(const QString &id, Severity severity, bool read = false)
{
    Entry value;
    value.id = id;
    value.title = QStringLiteral("Событие");
    value.body = QStringLiteral("Проверочное сообщение");
    value.source = QStringLiteral("Mora");
    value.severity = severity;
    value.createdAtUtc = QDateTime::fromString(
        QStringLiteral("2026-12-27T00:00:00.000Z"), Qt::ISODateWithMs);
    value.read = read;
    return value;
}

int main()
{
    Model model;
    assert(model.unreadCount() == 0);
    assert(model.post(event(QStringLiteral("info-1"), Severity::Info)));
    assert(model.post(event(QStringLiteral("warn-1"), Severity::Warning)));
    assert(model.unreadCount() == 2);
    assert(model.visible(Filter::All).size() == 2);
    assert(model.visible(Filter::Unread).size() == 2);
    assert(model.visible(Filter::Important).size() == 1);

    assert(model.markRead(QStringLiteral("warn-1")));
    assert(!model.markRead(QStringLiteral("warn-1")));
    assert(model.unreadCount() == 1);

    Model restored;
    assert(restored.load(model.save()));
    assert(restored.entries().size() == 2);
    assert(restored.unreadCount() == 1);

    const QByteArray invalid = R"({"schema":"wrong","version":1,"entries":[]})";
    assert(!restored.load(invalid));
    assert(restored.entries().size() == 2);

    const QByteArray duplicateIds = R"({"schema":"dak.notification-center.v1","version":1,"entries":[
        {"id":"same","title":"First","body":"Body","source":"Mora","severity":"info","created_at":"2026-12-27T00:00:00.000Z","read":false},
        {"id":"same","title":"Second","body":"Body","source":"Mora","severity":"info","created_at":"2026-12-27T00:00:00.000Z","read":false}
    ]})";
    assert(!restored.load(duplicateIds));
    assert(restored.entries().size() == 2);
    assert(!restored.load(QByteArray(65537, ' ')));
    assert(restored.entries().size() == 2);

    assert(!model.post(event(QStringLiteral("info-1"), Severity::Info)));
    Entry generatedId = event(QString(), Severity::Success);
    assert(model.post(generatedId));
    assert(!model.entries().front().id.isEmpty());
    Entry oversized = event(QStringLiteral("too-long"), Severity::Info);
    oversized.body = QString(241, QLatin1Char('x'));
    assert(!model.post(oversized));

    QStringList legacy;
    legacy << QStringLiteral("27.12.2026 00:15:00 · Старое событие");
    Model migrated;
    assert(migrated.loadLegacy(legacy));
    assert(migrated.entries().size() == 1);
    assert(migrated.entries().front().read);
    assert(migrated.entries().front().body == QStringLiteral("Старое событие"));
    assert(migrated.unreadCount() == 0);

    Model bounded;
    for (int index = 0; index < 110; ++index) {
        Entry value = event(QStringLiteral("event-%1").arg(index), Severity::Info);
        assert(bounded.post(std::move(value)));
    }
    assert(bounded.entries().size() == Model::kMaxEntries);
    assert(bounded.entries().front().id == QStringLiteral("event-109"));
    assert(bounded.entries().back().id == QStringLiteral("event-10"));

    bounded.markAllRead();
    assert(bounded.unreadCount() == 0);
    bounded.clear();
    assert(bounded.entries().isEmpty());
    return 0;
}
