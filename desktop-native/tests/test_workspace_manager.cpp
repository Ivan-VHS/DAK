#include "workspace_manager.hpp"
#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>

static bool writeFile(const QString &path, const QByteArray &bytes) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(bytes) == bytes.size();
}
static QByteArray readFile(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir temp;
    assert(temp.isValid());
    const QString path = temp.filePath(QStringLiteral("mora/workspaces.v1.json"));
    MoraWorkspaceStore store(path);
    QString warning, error, id;
    assert(store.load(&warning));
    assert(store.workspaces().size() == 4 && store.activeWorkspace().id == QStringLiteral("dak"));
    assert(!store.create(QString(), QString(), QStringLiteral("mora-home"), &id, &error));
    error.clear();
    assert(!store.create(QStringLiteral("DAK"), QString(), QStringLiteral("mora-home"), &id, &error));
    error.clear();
    assert(!store.create(QStringLiteral("Unsafe/Name"), QString(), QStringLiteral("mora-home"), &id, &error));
    error.clear();
    assert(!store.create(QStringLiteral("Unknown"), QString(), QStringLiteral("invalid"), &id, &error));
    error.clear();
    assert(store.create(QStringLiteral("Research"), QStringLiteral("Planning"), QStringLiteral("minimal-mono"), &id, &error));
    assert(store.activate(id, &error));
    MoraWorkspaceStore loaded(path);
    assert(loaded.load(&warning));
    assert(loaded.activeWorkspace().name == QStringLiteral("Research"));
    assert(loaded.updateCustom(id, QStringLiteral("Planning"), QStringLiteral("Release notes"), QStringLiteral("control-center"), &error));
    assert(loaded.activeWorkspace().appearanceProfileId == QStringLiteral("control-center"));
    assert(!loaded.remove(QStringLiteral("dak"), &error));
    error.clear();
    assert(loaded.remove(id, &error));
    assert(loaded.activeWorkspace().id == QStringLiteral("dak"));

    MoraWorkspaceStore bounded(temp.filePath(QStringLiteral("bounded.json")));
    assert(bounded.load(&warning));
    for (int i = 0; i < MoraWorkspaceStore::MaxCustomWorkspaces; ++i)
        assert(bounded.create(QStringLiteral("Space %1").arg(i), QString(), QStringLiteral("mora-home"), nullptr, &error));
    assert(!bounded.create(QStringLiteral("Overflow"), QString(), QStringLiteral("mora-home"), nullptr, &error));

    const QString brokenPath = temp.filePath(QStringLiteral("broken.json"));
    const QByteArray broken("{not-json");
    assert(writeFile(brokenPath, broken));
    MoraWorkspaceStore brokenStore(brokenPath);
    assert(!brokenStore.load(&warning));
    assert(!warning.isEmpty());
    assert(!brokenStore.create(QStringLiteral("No overwrite"), QString(), QStringLiteral("mora-home"), nullptr, &error));
    assert(readFile(brokenPath) == broken);

    const QString oversizedPath = temp.filePath(QStringLiteral("oversized.json"));
    const QByteArray oversized(64 * 1024 + 1, 'x');
    assert(writeFile(oversizedPath, oversized));
    MoraWorkspaceStore oversizedStore(oversizedPath);
    assert(!oversizedStore.load(&warning));
    assert(!warning.isEmpty());
    assert(readFile(oversizedPath) == oversized);

    std::puts("MORA_WORKSPACE_MANAGER:PASS");
    return 0;
}
