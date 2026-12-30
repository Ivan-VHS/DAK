#pragma once

#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>

struct SystemAtlasEvidence {
    QString path;
    bool safePath = true;
    bool present = false;
};

struct SystemAtlasModule {
    QString id;
    QString name;
    QString responsibility;
    QString maturity;
    QVector<SystemAtlasEvidence> evidence;
};

struct SystemAtlasPeer {
    QString id;
    QString repository;
    QString domain;
    QString responsibility;
    QString sourcePath;
    bool safePath = true;
    bool materialized = false;
};

struct SystemAtlasSnapshot {
    QString error;
    QVector<SystemAtlasModule> modules;
    QVector<SystemAtlasPeer> peers;
    QStringList dependencyDirection;
    QVector<QPair<QString, QString>> forbiddenEdges;

    bool isValid() const;
    int evidencePresentCount() const;
    int evidenceTotalCount() const;
    int materializedPeerCount() const;
    QString report() const;
};

class SystemAtlas final {
public:
    // Read versioned architecture and federation manifests without executing
    // source code or changing the inspected checkout.
    static SystemAtlasSnapshot inspect(const QString &rootPath);
};
