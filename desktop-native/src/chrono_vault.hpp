#pragma once

#include <QString>
#include <QVector>

class ChronoVault final {
public:
    struct Snapshot {
        QString id;
        QString originalPath;
        QString storedFile;
        QString displayName;
        QString sha256;
        quint64 timestampMs = 0;
        quint64 sizeBytes = 0;
    };

    static constexpr int maximumSnapshots() { return 64; }
    static QString storageRoot(QString *error = nullptr);
    static QVector<Snapshot> list(QString *error = nullptr);
    static bool create(const QString &sourcePath, Snapshot *created, QString *error = nullptr);
    static bool restore(const QString &snapshotId, const QString &destinationPath,
        QString *recoveryId, QString *error = nullptr);
    static bool remove(const QString &snapshotId, QString *error = nullptr);
};
