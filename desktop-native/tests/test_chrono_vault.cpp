#include "chrono_vault.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUuid>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>

static bool writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(bytes) == bytes.size();
}

static QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

int main(int argc, char **argv)
{
#ifdef NDEBUG
#undef NDEBUG
#endif
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("DAK"));
    QCoreApplication::setApplicationName(QStringLiteral("MoraChronoVaultContractTests-") + QUuid::createUuid().toString(QUuid::WithoutBraces));
    QStandardPaths::setTestModeEnabled(true);

    QString error;
    const QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir(dataRoot).removeRecursively();

    QTemporaryDir temporary;
    assert(temporary.isValid());
    const QString source = temporary.filePath(QStringLiteral("draft.txt"));
    const QString decoy = temporary.filePath(QStringLiteral("other.txt"));
    const QByteArray original("first version\n");
    const QByteArray changed("edited version\n");
    assert(writeFile(source, original));
    assert(writeFile(decoy, QByteArray("decoy\n")));

    ChronoVault::Snapshot first;
    assert(ChronoVault::create(source, &first, &error));
    assert(error.isEmpty());
    assert(ChronoVault::list(&error).size() == 1);

    assert(writeFile(source, changed));
    QString recoveryId;
    assert(!ChronoVault::restore(first.id, decoy, &recoveryId, &error));
    assert(readFile(decoy) == QByteArray("decoy\n"));

    error.clear();
    assert(ChronoVault::restore(first.id, source, &recoveryId, &error));
    assert(error.isEmpty());
    assert(!recoveryId.isEmpty());
    assert(readFile(source) == original);

    const auto afterRestore = ChronoVault::list(&error);
    assert(error.isEmpty());
    assert(afterRestore.size() == 2);
    bool hasRecovery = false;
    for (const auto &item : afterRestore) if (item.id == recoveryId) hasRecovery = true;
    assert(hasRecovery);

    assert(ChronoVault::remove(first.id, &error));
    assert(ChronoVault::list(&error).size() == 1);
    assert(ChronoVault::remove(recoveryId, &error));
    assert(ChronoVault::list(&error).isEmpty());

    const QString oversized = temporary.filePath(QStringLiteral("too-large.bin"));
    assert(writeFile(oversized, QByteArray(8 * 1024 * 1024 + 1, 'x')));
    ChronoVault::Snapshot rejected;
    error.clear();
    assert(!ChronoVault::create(oversized, &rejected, &error));
    assert(!error.isEmpty());

    std::puts("MORA_CHRONO_VAULT:PASS");
    return 0;
}
