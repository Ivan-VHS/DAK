#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

namespace dak::deployment {

struct BootEntry {
    QString id;
    QString label;
    bool active = false;
};

struct BootInventory {
    bool supported = false;
    bool uefi = false;
    bool validOutput = false;
    QString bootCurrent;
    QString bootNext;
    QStringList bootOrder;
    QString error;
    QVector<BootEntry> entries;
};

struct PackageInfo {
    QString id;
    QString name;
    QString type;
    QString description;
    QString buildSystem;
    QString buildTarget;
    QString sourceDirectory;
    bool declaredInstallable = false;
    bool hasPublishedArtifact = false;
};

BootInventory parseEfiBootManagerOutput(
    const QString &output,
    bool commandAvailable = true,
    bool uefiSession = true);

bool isValidEfiBootId(const QString &id);
bool canSelectNextBoot(const BootInventory &inventory, const QString &id);
QStringList argumentsForNextBoot(const QString &id);

bool isSafeRepositoryRelativePath(const QString &path);
QVector<PackageInfo> parsePackageCatalog(const QByteArray &json, QString *error = nullptr);
QString findInstallerLauncher(const QString &repositoryRoot);

} // namespace dak::deployment
