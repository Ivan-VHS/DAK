#pragma once

#include <QString>
#include <QVector>

struct GameCatalogEntry final {
    QString id;
    QString name;
    QString genre;
    QString collection;
    QString status;
    QString statusLabel;
    QString summary;
    QString sourceUrl;
    QString trackingUrl;
    bool launchable = false;
};

class GameCatalog final {
public:
    static bool load(const QString &filePath, GameCatalog *catalog, QString *error);

    const QVector<GameCatalogEntry> &games() const noexcept;
    const GameCatalogEntry *find(const QString &id) const noexcept;

private:
    QVector<GameCatalogEntry> games_;
};
