#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

struct RepositoryEntry final {
    QString id;
    QString name;
    QString fullName;
    QString domain;
    QString role;
    QString description;
    QString defaultBranch;
    QString visibility;
    QString htmlUrl;
    QString cloneUrl;
};

class RepositoryCatalog final {
public:
    static bool parse(const QByteArray &json, QVector<RepositoryEntry> *entries, QString *error);
};
