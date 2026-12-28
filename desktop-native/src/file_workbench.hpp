#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

class QWidget;

namespace DakFileWorkbench {

struct RenameEntry {
    QString sourcePath;
    QString targetPath;
    qint64 expectedSize = 0;
    qint64 expectedModifiedMs = 0;
};

struct RenamePlan {
    QVector<RenameEntry> entries;
    QStringList conflicts;

    bool isValid() const noexcept { return conflicts.isEmpty() && !entries.isEmpty(); }
};

QStringList listDirectoryEntries(const QString &directory,
                                 bool showHiddenFiles,
                                 const QString &sortBy,
                                 bool descending,
                                 QString *error = nullptr);

RenamePlan buildRenamePlan(const QString &directory,
                           const QStringList &sourcePaths,
                           const QString &prefix,
                           const QString &suffix);

bool applyRenamePlan(const RenamePlan &plan,
                     const QString &journalDirectory,
                     QString *error = nullptr);

void show(QWidget *parent);

} // namespace DakFileWorkbench
