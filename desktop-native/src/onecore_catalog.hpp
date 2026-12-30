#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

struct OneCoreCatalogSource final {
    QString id;
    QString label;
    QString unit;
    QString owner;
    QString maturity;
    QString sourcePath;
    QString canonicalSourcePath;
    QString referenceUrl;
    QString notes;
    QStringList relatedSources;
    qint64 declaredCount = 0;
    bool sourceSafe = false;
    bool sourcePresent = false;
};

struct OneCoreCatalogGroup final {
    QString id;
    QString label;
    QString description;
    QVector<OneCoreCatalogSource> catalogues;
};

struct OneCoreCatalogSnapshot final {
    QString applicationId;
    QString applicationName;
    QString description;
    QString error;
    int rootEntryCount = 0;
    QVector<OneCoreCatalogGroup> groups;

    bool isValid() const noexcept;
    int catalogueCount() const noexcept;
    int sourcePresentCount() const noexcept;
    int sourceMissingCount() const noexcept;
    const OneCoreCatalogSource *find(const QString &catalogueId) const noexcept;
};

class OneCoreCatalog final {
public:
    static bool load(const QString &repositoryRoot,
                     OneCoreCatalogSnapshot *snapshot,
                     QString *error);

    static bool isSafeRepositoryPath(const QString &relativePath);
};
