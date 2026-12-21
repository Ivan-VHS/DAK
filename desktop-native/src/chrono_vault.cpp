#include "chrono_vault.hpp"

#include "innovation_core.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVariant>
#include <QUuid>

#include <algorithm>
#include <cstdint>

namespace {
constexpr qint64 kMaximumFileBytes = static_cast<qint64>(MORA_INNOVATION_MAX_CHRONO_FILE_BYTES);
constexpr qint64 kMaximumManifestBytes = 128 * 1024;

QString digest(const QByteArray &bytes)
{
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
}

bool writeAtomically(const QString &path, const QByteArray &bytes, QString *error)
{
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        if (error) *error = output.errorString();
        return false;
    }
    if (output.write(bytes) != bytes.size()) {
        if (error) *error = output.errorString();
        output.cancelWriting();
        return false;
    }
    if (!output.commit()) {
        if (error) *error = output.errorString();
        return false;
    }
    return true;
}

bool readBoundedFile(const QString &path, QByteArray *bytes, QString *error)
{
    const QFileInfo info(path);
    if (!bytes || !info.exists() || !info.isFile() || info.isSymLink()) {
        if (error) *error = QStringLiteral("Expected an existing regular file; symbolic links are not accepted.");
        return false;
    }
    if (info.size() < 0 || info.size() > kMaximumFileBytes) {
        if (error) *error = QStringLiteral("Chrono Vault file limit is 8 MiB.");
        return false;
    }
    QFile input(path);
    if (!input.open(QIODevice::ReadOnly)) {
        if (error) *error = input.errorString();
        return false;
    }
    const QByteArray content = input.read(kMaximumFileBytes + 1);
    if (input.error() != QFileDevice::NoError || content.size() != info.size()
        || content.size() > kMaximumFileBytes) {
        if (error) *error = QStringLiteral("File changed during the bounded read.");
        return false;
    }
    *bytes = content;
    return true;
}

QJsonObject toJson(const ChronoVault::Snapshot &snapshot)
{
    QJsonObject entry;
    entry.insert(QStringLiteral("id"), snapshot.id);
    entry.insert(QStringLiteral("original_path"), snapshot.originalPath);
    entry.insert(QStringLiteral("stored_file"), snapshot.storedFile);
    entry.insert(QStringLiteral("display_name"), snapshot.displayName);
    entry.insert(QStringLiteral("sha256"), snapshot.sha256);
    entry.insert(QStringLiteral("timestamp_ms"), static_cast<qint64>(snapshot.timestampMs));
    entry.insert(QStringLiteral("size_bytes"), static_cast<qint64>(snapshot.sizeBytes));
    return entry;
}

bool validSnapshot(const ChronoVault::Snapshot &snapshot)
{
    const QUuid uuid(snapshot.id);
    if (uuid.isNull() || snapshot.storedFile != snapshot.id + QStringLiteral(".snapshot")
        || snapshot.sha256.size() != 64 || snapshot.displayName.isEmpty()
        || !QFileInfo(snapshot.originalPath).isAbsolute()) return false;

    mora_chrono_descriptor descriptor{};
    descriptor.id = 1u;
    descriptor.timestamp_ms = snapshot.timestampMs;
    descriptor.size_bytes = snapshot.sizeBytes;
    const QByteArray name = snapshot.displayName.toUtf8();
    const QByteArray hash = snapshot.sha256.toLatin1();
    if (name.size() >= static_cast<qsizetype>(sizeof(descriptor.display_name))) return false;
    std::copy(name.cbegin(), name.cend(), descriptor.display_name);
    descriptor.display_name[static_cast<size_t>(name.size())] = '\0';
    std::copy(hash.cbegin(), hash.cend(), descriptor.sha256_hex);
    descriptor.sha256_hex[64] = '\0';
    return mora_chrono_validate(&descriptor, MORA_INNOVATION_MAX_CHRONO_FILE_BYTES) == MORA_INNOVATION_OK;
}

bool writeManifest(const QVector<ChronoVault::Snapshot> &snapshots, QString *error)
{
    QJsonArray entries;
    for (const auto &snapshot : snapshots) entries.append(toJson(snapshot));
    QJsonObject root;
    root.insert(QStringLiteral("schema"), QStringLiteral("dak.mora.chrono-vault.v1"));
    root.insert(QStringLiteral("snapshots"), entries);
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (bytes.size() > kMaximumManifestBytes) {
        if (error) *error = QStringLiteral("Chrono Vault manifest exceeds 128 KiB.");
        return false;
    }
    const QString folder = ChronoVault::storageRoot(error);
    return !folder.isEmpty() && writeAtomically(QDir(folder).filePath(QStringLiteral("manifest.json")), bytes, error);
}
}

QString ChronoVault::storageRoot(QString *error)
{
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (appData.isEmpty()) {
        if (error) *error = QStringLiteral("User-local application data directory is unavailable.");
        return {};
    }
    const QString path = QDir(appData).filePath(QStringLiteral("chrono-vault"));
    if (!QDir().mkpath(path)) {
        if (error) *error = QStringLiteral("Cannot create the Chrono Vault directory.");
        return {};
    }
    const QFileInfo info(path);
    if (!info.isDir() || info.isSymLink()) {
        if (error) *error = QStringLiteral("Chrono Vault directory failed its filesystem checks.");
        return {};
    }
    return info.canonicalFilePath();
}

QVector<ChronoVault::Snapshot> ChronoVault::list(QString *error)
{
    QVector<Snapshot> result;
    const QString folder = storageRoot(error);
    if (folder.isEmpty()) return result;
    QFile manifest(QDir(folder).filePath(QStringLiteral("manifest.json")));
    if (!manifest.exists()) return result;
    if (!manifest.open(QIODevice::ReadOnly) || manifest.size() < 0 || manifest.size() > kMaximumManifestBytes) {
        if (error) *error = manifest.error() == QFileDevice::NoError
            ? QStringLiteral("Chrono Vault manifest exceeds 128 KiB.") : manifest.errorString();
        return {};
    }
    const QJsonDocument document = QJsonDocument::fromJson(manifest.readAll());
    if (!document.isObject()) {
        if (error) *error = QStringLiteral("Chrono Vault manifest is malformed.");
        return {};
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.mora.chrono-vault.v1")
        || !root.value(QStringLiteral("snapshots")).isArray()) {
        if (error) *error = QStringLiteral("Unsupported Chrono Vault manifest version.");
        return {};
    }
    const QJsonArray entries = root.value(QStringLiteral("snapshots")).toArray();
    if (entries.size() > maximumSnapshots()) {
        if (error) *error = QStringLiteral("Manifest contains more than 64 snapshots; operations stopped.");
        return {};
    }
    for (const QJsonValue &value : entries) {
        if (!value.isObject()) {
            if (error) *error = QStringLiteral("Invalid snapshot entry in manifest.");
            return {};
        }
        const QJsonObject entry = value.toObject();
        Snapshot snapshot;
        snapshot.id = entry.value(QStringLiteral("id")).toString();
        snapshot.originalPath = entry.value(QStringLiteral("original_path")).toString();
        snapshot.storedFile = entry.value(QStringLiteral("stored_file")).toString();
        snapshot.displayName = entry.value(QStringLiteral("display_name")).toString();
        snapshot.sha256 = entry.value(QStringLiteral("sha256")).toString();
        snapshot.timestampMs = entry.value(QStringLiteral("timestamp_ms")).toVariant().toULongLong();
        snapshot.sizeBytes = entry.value(QStringLiteral("size_bytes")).toVariant().toULongLong();
        if (!validSnapshot(snapshot)) {
            if (error) *error = QStringLiteral("Snapshot metadata failed validation; no write was attempted.");
            return {};
        }
        result.push_back(snapshot);
    }
    return result;
}

bool ChronoVault::create(const QString &sourcePath, Snapshot *created, QString *error)
{
    if (!created) {
        if (error) *error = QStringLiteral("Missing snapshot output.");
        return false;
    }
    QString readError;
    QVector<Snapshot> snapshots = list(&readError);
    if (!readError.isEmpty()) {
        if (error) *error = readError;
        return false;
    }
    if (snapshots.size() >= maximumSnapshots()) {
        if (error) *error = QStringLiteral("Chrono Vault limit reached: 64 snapshots. Remove old entries first.");
        return false;
    }
    const QFileInfo sourceInfo(sourcePath);
    const QString canonicalPath = sourceInfo.canonicalFilePath();
    if (canonicalPath.isEmpty() || sourceInfo.isSymLink()) {
        if (error) *error = QStringLiteral("Select an existing regular file, not a symbolic link.");
        return false;
    }
    QByteArray bytes;
    if (!readBoundedFile(canonicalPath, &bytes, error)) return false;
    const QString folder = storageRoot(error);
    if (folder.isEmpty()) return false;

    Snapshot snapshot;
    snapshot.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    snapshot.originalPath = canonicalPath;
    snapshot.storedFile = snapshot.id + QStringLiteral(".snapshot");
    snapshot.displayName = sourceInfo.fileName();
    snapshot.timestampMs = static_cast<quint64>(QDateTime::currentMSecsSinceEpoch());
    snapshot.sizeBytes = static_cast<quint64>(bytes.size());
    snapshot.sha256 = digest(bytes);
    if (!validSnapshot(snapshot)) {
        if (error) *error = QStringLiteral("Snapshot metadata failed the native Chrono contract.");
        return false;
    }
    if (!writeAtomically(QDir(folder).filePath(snapshot.storedFile), bytes, error)) return false;
    snapshots.push_back(snapshot);
    if (!writeManifest(snapshots, error)) {
        QFile::remove(QDir(folder).filePath(snapshot.storedFile));
        return false;
    }
    *created = snapshot;
    return true;
}

bool ChronoVault::restore(const QString &snapshotId, const QString &destinationPath,
    QString *recoveryId, QString *error)
{
    QString readError;
    const QVector<Snapshot> snapshots = list(&readError);
    if (!readError.isEmpty()) {
        if (error) *error = readError;
        return false;
    }
    const auto found = std::find_if(snapshots.cbegin(), snapshots.cend(), [&snapshotId](const Snapshot &item) {
        return item.id == snapshotId;
    });
    if (found == snapshots.cend()) {
        if (error) *error = QStringLiteral("Snapshot does not exist.");
        return false;
    }
    const Snapshot snapshot = *found;
    const QFileInfo targetInfo(destinationPath);
    if (!targetInfo.exists() || !targetInfo.isFile() || targetInfo.isSymLink()
        || targetInfo.canonicalFilePath() != snapshot.originalPath) {
        if (error) *error = QStringLiteral("Destination must be the exact original regular file selected by the user.");
        return false;
    }
    const QString folder = storageRoot(error);
    if (folder.isEmpty()) return false;
    const QString snapshotPath = QDir(folder).filePath(snapshot.storedFile);
    const QFileInfo storedInfo(snapshotPath);
    if (!storedInfo.exists() || !storedInfo.isFile() || storedInfo.isSymLink()
        || storedInfo.absolutePath() != QDir(folder).absolutePath()) {
        if (error) *error = QStringLiteral("Stored snapshot path is missing or invalid.");
        return false;
    }
    QByteArray restored;
    if (!readBoundedFile(snapshotPath, &restored, error)) return false;
    if (static_cast<quint64>(restored.size()) != snapshot.sizeBytes || digest(restored) != snapshot.sha256) {
        if (error) *error = QStringLiteral("Snapshot digest/size mismatch; restore refused.");
        return false;
    }
    Snapshot recovery;
    if (!create(destinationPath, &recovery, error)) return false;
    if (!writeAtomically(targetInfo.canonicalFilePath(), restored, error)) {
        if (recoveryId) *recoveryId = recovery.id;
        return false;
    }
    if (recoveryId) *recoveryId = recovery.id;
    return true;
}

bool ChronoVault::remove(const QString &snapshotId, QString *error)
{
    QString readError;
    QVector<Snapshot> snapshots = list(&readError);
    if (!readError.isEmpty()) {
        if (error) *error = readError;
        return false;
    }
    const auto found = std::find_if(snapshots.cbegin(), snapshots.cend(), [&snapshotId](const Snapshot &item) {
        return item.id == snapshotId;
    });
    if (found == snapshots.cend()) {
        if (error) *error = QStringLiteral("Snapshot does not exist.");
        return false;
    }
    const Snapshot snapshot = *found;
    snapshots.erase(std::remove_if(snapshots.begin(), snapshots.end(), [&snapshotId](const Snapshot &item) {
        return item.id == snapshotId;
    }), snapshots.end());
    if (!writeManifest(snapshots, error)) return false;
    const QString folder = storageRoot(error);
    if (folder.isEmpty()) return false;
    if (!QFile::remove(QDir(folder).filePath(snapshot.storedFile))) {
        if (error) *error = QStringLiteral("Manifest entry removed; an orphaned snapshot file could not be deleted.");
        return false;
    }
    return true;
}
