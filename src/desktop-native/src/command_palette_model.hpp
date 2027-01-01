#pragma once

#include <QString>
#include <QVector>

struct CommandPaletteEntry {
    QString id;
    QString title;
    QString description;
    QString keywords;
    QString category;
    QString action;
    QString target;
};

struct CommandPaletteMatch {
    CommandPaletteEntry entry;
    int score = 0;
};

// Search is deterministic and local. Every query token must match at least one
// entry field; title matches rank above aliases, category and description.
QVector<CommandPaletteMatch> searchCommandPalette(
    const QVector<CommandPaletteEntry> &entries,
    const QString &query,
    int limit = 9);
