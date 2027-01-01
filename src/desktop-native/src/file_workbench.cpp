#include "file_workbench.hpp"

#include <QCryptographicHash>
#include <QAbstractItemView>
#include <QFormLayout>
#include <algorithm>
#include <functional>
#include <memory>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QApplication>
#include <QAction>
#include <QClipboard>
#include <QMenu>
#include <QKeySequence>
#include <QMenuBar>
#include <QUuid>
#include <QMap>

namespace DakFileWorkbench {
namespace {

constexpr qint64 kMaximumHashBytes = 2LL * 1024LL * 1024LL * 1024LL;
constexpr int kMaximumDirectoryEntries = 10000;
constexpr int kMaximumHashCandidates = 5000;

bool writeJournal(const QString &path, const QJsonObject &record, QString *error)
{
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        if (error) *error = QStringLiteral("Cannot open operation journal: %1").arg(output.errorString());
        return false;
    }
    const QByteArray payload = QJsonDocument(record).toJson(QJsonDocument::Indented);
    if (output.write(payload) != payload.size() || !output.commit()) {
        if (error) *error = QStringLiteral("Cannot commit operation journal: %1").arg(output.errorString());
        return false;
    }
    return true;
}

bool hashFile(const QString &path, QString *digest, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("%1: %2").arg(path, file.errorString());
        return false;
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!file.atEnd()) {
        const QByteArray chunk = file.read(1024 * 1024);
        if (chunk.isEmpty() && file.error() != QFileDevice::NoError) {
            if (error) *error = QStringLiteral("%1: %2").arg(path, file.errorString());
            return false;
        }
        hash.addData(chunk);
    }
    *digest = QString::fromLatin1(hash.result().toHex());
    return true;
}

QString fileType(const QFileInfo &info)
{
    return info.suffix().isEmpty()
        ? QStringLiteral("unknown")
        : info.suffix().toLower();
}

QString journalRoot()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
        .filePath(QStringLiteral("file-workbench/operations"));
}

QStringList selectedPaths(QTableWidget *table)
{
    QStringList paths;
    QSet<QString> seen;
    for (const QModelIndex &index : table->selectionModel()->selectedRows()) {
        const QString path = table->item(index.row(), 0)->data(Qt::UserRole).toString();
        if (!path.isEmpty() && !seen.contains(path)) {
            paths.push_back(path);
            seen.insert(path);
        }
    }
    return paths;
}

QStringList listDirectoryEntriesInternal(const QString &directory,
                                         bool showHiddenFiles,
                                         const QString &sortBy,
                                         bool descending,
                                         QString *error)
{
    if (error) error->clear();
    const QFileInfo root(directory);
    if (!root.exists() || !root.isDir()) {
        if (error) *error = QStringLiteral("Select an existing folder first.");
        return {};
    }

    QDir::Filters filters = QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks;
    if (showHiddenFiles) filters |= QDir::Hidden | QDir::System;

    QDir::SortFlags sort = QDir::IgnoreCase;
    if (sortBy == QStringLiteral("Дата изменения")) sort |= QDir::Time;
    else if (sortBy == QStringLiteral("Размер")) sort |= QDir::Size;
    else if (sortBy == QStringLiteral("Тип")) sort |= QDir::Type;
    else sort |= QDir::Name;
    if (descending) sort |= QDir::Reversed;

    const QFileInfoList entries = QDir(directory).entryInfoList(filters, sort);
    if (entries.size() > kMaximumDirectoryEntries) {
        if (error) *error = QStringLiteral("Folder has more than %1 files. Narrow the selection before inspection.")
            .arg(kMaximumDirectoryEntries);
        return {};
    }

    QStringList paths;
    paths.reserve(entries.size());
    for (const QFileInfo &info : entries) paths.push_back(info.absoluteFilePath());
    return paths;
}

void populateTable(QTableWidget *table, const QString &directory, QString *error)
{
    table->setRowCount(0);
    QSettings preferences(QStringLiteral("Ivan-VHS"), QStringLiteral("DAK Mora"));
    const QString storedProfile = preferences.value(QStringLiteral("SettingsCenter/activeProfile"),
        QStringLiteral("work")).toString();
    const QStringList knownProfiles = { "home", "work", "development", "audio", "games", "travel", "presentation" };
    const QString profile = knownProfiles.contains(storedProfile) ? storedProfile : QStringLiteral("work");
    const QString prefix = QStringLiteral("SettingsCenter/profiles/") + profile + QLatin1Char('/');
    const QString viewMode = preferences.value(prefix + QStringLiteral("storage.folderView"),
        QStringLiteral("Подробности")).toString();
    const QString sortBy = preferences.value(prefix + QStringLiteral("storage.folderSort"),
        QStringLiteral("Имя")).toString();
    const bool descending = preferences.value(prefix + QStringLiteral("storage.folderSortDirection"),
        QStringLiteral("По возрастанию")).toString() == QStringLiteral("По убыванию");
    const bool showHidden = preferences.value(prefix + QStringLiteral("storage.showHiddenFiles"), false).toBool();

    QString listingError;
    const QStringList paths = listDirectoryEntriesInternal(directory, showHidden, sortBy, descending, &listingError);
    if (!listingError.isEmpty()) {
        if (error) *error = listingError;
        return;
    }

    const bool details = viewMode != QStringLiteral("Список");
    for (int column = 1; column < table->columnCount(); ++column) table->setColumnHidden(column, !details);

    for (const QString &path : paths) {
        const QFileInfo info(path);
        const int row = table->rowCount();
        table->insertRow(row);
        auto *name = new QTableWidgetItem(info.fileName());
        name->setData(Qt::UserRole, info.absoluteFilePath());
        table->setItem(row, 0, name);
        table->setItem(row, 1, new QTableWidgetItem(fileType(info)));
        table->setItem(row, 2, new QTableWidgetItem(QString::number(info.size())));
        table->setItem(row, 3, new QTableWidgetItem(info.lastModified().toString(Qt::ISODate)));
        table->setItem(row, 4, new QTableWidgetItem(QString()));
    }
}

void showRenamePreview(const QString &directory, const QStringList &paths, QWidget *parent,
                       const std::function<void()> &onApplied)
{
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Batch rename · Preview"));
    dialog->resize(760, 520);

    auto *layout = new QVBoxLayout(dialog);
    auto *form = new QFormLayout;
    auto *prefix = new QLineEdit(dialog);
    auto *suffix = new QLineEdit(dialog);
    prefix->setPlaceholderText(QStringLiteral("Optional prefix"));
    suffix->setPlaceholderText(QStringLiteral("Optional suffix (before extension)"));
    form->addRow(QStringLiteral("Prefix"), prefix);
    form->addRow(QStringLiteral("Suffix"), suffix);
    layout->addLayout(form);

    auto *summary = new QLabel(dialog);
    summary->setWordWrap(true);
    auto *preview = new QTableWidget(0, 3, dialog);
    preview->setHorizontalHeaderLabels({QStringLiteral("Current name"),
                                         QStringLiteral("Proposed name"),
                                         QStringLiteral("Status")});
    preview->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    preview->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    preview->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    preview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(summary);
    layout->addWidget(preview);

    auto *buttons = new QHBoxLayout;
    auto *apply = new QPushButton(QStringLiteral("Confirm and rename"), dialog);
    auto *cancel = new QPushButton(QStringLiteral("Cancel"), dialog);
    buttons->addStretch();
    buttons->addWidget(apply);
    buttons->addWidget(cancel);
    layout->addLayout(buttons);

    auto currentPlan = std::make_shared<RenamePlan>();
    const auto rebuild = [=] {
        *currentPlan = buildRenamePlan(directory, paths, prefix->text(), suffix->text());
        preview->setRowCount(0);
        for (const RenameEntry &entry : currentPlan->entries) {
            const int row = preview->rowCount();
            preview->insertRow(row);
            preview->setItem(row, 0, new QTableWidgetItem(QFileInfo(entry.sourcePath).fileName()));
            preview->setItem(row, 1, new QTableWidgetItem(QFileInfo(entry.targetPath).fileName()));
            preview->setItem(row, 2, new QTableWidgetItem(QStringLiteral("Ready")));
        }
        for (const QString &conflict : currentPlan->conflicts) {
            const int row = preview->rowCount();
            preview->insertRow(row);
            preview->setItem(row, 0, new QTableWidgetItem(QString()));
            preview->setItem(row, 1, new QTableWidgetItem(QString()));
            preview->setItem(row, 2, new QTableWidgetItem(conflict));
        }
        summary->setText(currentPlan->isValid()
            ? QStringLiteral("%1 changes ready. No writes have occurred.")
                .arg(currentPlan->entries.size())
            : QStringLiteral("Plan blocked: %1 issue(s). No writes have occurred.")
                .arg(currentPlan->conflicts.size()));
        apply->setEnabled(currentPlan->isValid());
    };
    QObject::connect(prefix, &QLineEdit::textChanged, dialog, [rebuild] { rebuild(); });
    QObject::connect(suffix, &QLineEdit::textChanged, dialog, [rebuild] { rebuild(); });
    QObject::connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);
    QObject::connect(apply, &QPushButton::clicked, dialog, [=] {
        if (!currentPlan->isValid()) return;
        const auto answer = QMessageBox::question(
            dialog, QStringLiteral("Confirm rename"),
            QStringLiteral("Rename %1 files? The original files will not be overwritten.")
                .arg(currentPlan->entries.size()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;

        QString error;
        if (!applyRenamePlan(*currentPlan, journalRoot(), &error)) {
            QMessageBox::warning(dialog, QStringLiteral("Rename not completed"), error);
            rebuild();
            return;
        }
        QMessageBox::information(dialog, QStringLiteral("Rename complete"),
            QStringLiteral("Renamed %1 files. A local operation journal was saved.")
                .arg(currentPlan->entries.size()));
        dialog->accept();
        onApplied();
    });
    rebuild();
    dialog->show();
}

} // namespace

QStringList listDirectoryEntries(const QString &directory,
                                 bool showHiddenFiles,
                                 const QString &sortBy,
                                 bool descending,
                                 QString *error)
{
    return listDirectoryEntriesInternal(directory, showHiddenFiles, sortBy, descending, error);
}

RenamePlan buildRenamePlan(const QString &directory, const QStringList &sourcePaths,
                           const QString &prefix, const QString &suffix)
{
    RenamePlan plan;
    const QFileInfo root(directory);
    const QString canonicalRoot = root.canonicalFilePath();
    if (!root.exists() || !root.isDir() || canonicalRoot.isEmpty()) {
        plan.conflicts.push_back(QStringLiteral("The selected folder is unavailable."));
        return plan;
    }
    if (sourcePaths.isEmpty()) {
        plan.conflicts.push_back(QStringLiteral("Select at least one file."));
        return plan;
    }

    QSet<QString> sources;
    QSet<QString> destinations;
    for (const QString &path : sourcePaths) sources.insert(QFileInfo(path).absoluteFilePath());

    for (const QString &path : sourcePaths) {
        const QFileInfo source(path);
        if (!source.exists() || !source.isFile() || source.isSymLink()
            || QFileInfo(source.absolutePath()).canonicalFilePath() != canonicalRoot) {
            plan.conflicts.push_back(QStringLiteral("Only existing, regular files directly inside the selected folder can be renamed: %1")
                .arg(source.fileName()));
            continue;
        }

        const QString originalName = source.fileName();
        const QString completeBaseName = source.completeBaseName();
        const QString completeSuffix = source.completeSuffix();
        const QString proposedName = prefix + completeBaseName + suffix
            + (completeSuffix.isEmpty() ? QString() : QStringLiteral(".") + completeSuffix);
        bool invalidCharacter = proposedName.endsWith(QLatin1Char(' ')) || proposedName.endsWith(QLatin1Char('.'));
        for (const QChar character : proposedName) {
            if (character < QChar(0x20) || QStringLiteral("<>:\"|?*").contains(character)) {
                invalidCharacter = true;
                break;
            }
        }
        const QString reservedStem = proposedName.section(QLatin1Char('.'), 0, 0).toUpper();
        const bool reservedName = reservedStem == QStringLiteral("CON")
            || reservedStem == QStringLiteral("PRN") || reservedStem == QStringLiteral("AUX")
            || reservedStem == QStringLiteral("NUL") || reservedStem == QStringLiteral("COM1")
            || reservedStem == QStringLiteral("COM2") || reservedStem == QStringLiteral("COM3")
            || reservedStem == QStringLiteral("COM4") || reservedStem == QStringLiteral("COM5")
            || reservedStem == QStringLiteral("COM6") || reservedStem == QStringLiteral("COM7")
            || reservedStem == QStringLiteral("COM8") || reservedStem == QStringLiteral("COM9")
            || reservedStem == QStringLiteral("LPT1") || reservedStem == QStringLiteral("LPT2")
            || reservedStem == QStringLiteral("LPT3") || reservedStem == QStringLiteral("LPT4")
            || reservedStem == QStringLiteral("LPT5") || reservedStem == QStringLiteral("LPT6")
            || reservedStem == QStringLiteral("LPT7") || reservedStem == QStringLiteral("LPT8")
            || reservedStem == QStringLiteral("LPT9");
        if (proposedName.isEmpty() || proposedName == QStringLiteral(".")
            || proposedName == QStringLiteral("..") || invalidCharacter || reservedName
            || proposedName.contains(QLatin1Char('/'))
            || proposedName.contains(QLatin1Char('\\'))
            || proposedName != QFileInfo(proposedName).fileName()) {
            plan.conflicts.push_back(QStringLiteral("Invalid target name for %1.").arg(originalName));
            continue;
        }
        if (proposedName == originalName) continue;

        const QString targetPath = QDir(canonicalRoot).filePath(proposedName);
        const QString foldedTarget = proposedName.toCaseFolded();
        if (destinations.contains(foldedTarget)) {
            plan.conflicts.push_back(QStringLiteral("Two files resolve to the same target name: %1").arg(proposedName));
            continue;
        }
        destinations.insert(foldedTarget);

        if (QFileInfo::exists(targetPath) || sources.contains(QFileInfo(targetPath).absoluteFilePath())) {
            plan.conflicts.push_back(QStringLiteral("Target already exists or is part of a rename cycle: %1").arg(proposedName));
            continue;
        }
        plan.entries.push_back({source.absoluteFilePath(), targetPath,
                                source.size(), source.lastModified().toMSecsSinceEpoch()});
    }

    if (!plan.conflicts.isEmpty()) {
        plan.entries.clear();
    } else if (plan.entries.isEmpty()) {
        plan.conflicts.push_back(QStringLiteral("The selected files already have these names; there is nothing to rename."));
    }
    return plan;
}

bool applyRenamePlan(const RenamePlan &plan, const QString &journalDirectory, QString *error)
{
    if (!plan.isValid()) {
        if (error) *error = QStringLiteral("The rename plan is empty or contains conflicts.");
        return false;
    }
    for (const RenameEntry &entry : plan.entries) {
        const QFileInfo source(entry.sourcePath);
        const QFileInfo target(entry.targetPath);
        const QString sourceParent = QFileInfo(source.absolutePath()).canonicalFilePath();
        const QString targetParent = QFileInfo(target.absolutePath()).canonicalFilePath();
        const QString targetName = target.fileName();
        const bool sameSelectedDirectory = !sourceParent.isEmpty()
            && sourceParent == targetParent
            && source.absolutePath() == target.absolutePath();
        const bool safeTargetName = !targetName.isEmpty()
            && targetName != QStringLiteral(".")
            && targetName != QStringLiteral("..")
            && !targetName.contains(QLatin1Char('/'))
            && !targetName.contains(QLatin1Char('\\'));
        if (!QDir::isAbsolutePath(entry.sourcePath)
            || !QDir::isAbsolutePath(entry.targetPath)
            || !sameSelectedDirectory || !safeTargetName
            || !source.exists() || !source.isFile() || source.isSymLink()
            || source.size() != entry.expectedSize
            || source.lastModified().toMSecsSinceEpoch() != entry.expectedModifiedMs
            || QFileInfo::exists(entry.targetPath)) {
            if (error) *error = QStringLiteral("Rename plan is invalid or file state changed after preview: %1")
                .arg(source.fileName());
            return false;
        }
    }

    if (!QDir().mkpath(journalDirectory)) {
        if (error) *error = QStringLiteral("Cannot create local operation-journal directory.");
        return false;
    }
    const QString operationId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString journalPath = QDir(journalDirectory).filePath(operationId + QStringLiteral(".json"));
    QJsonArray operations;
    for (const RenameEntry &entry : plan.entries) {
        QJsonObject item;
        item.insert(QStringLiteral("source"), entry.sourcePath);
        item.insert(QStringLiteral("target"), entry.targetPath);
        item.insert(QStringLiteral("expected_size"), entry.expectedSize);
        item.insert(QStringLiteral("expected_modified_ms"), entry.expectedModifiedMs);
        operations.append(item);
    }
    QJsonObject journal;
    journal.insert(QStringLiteral("schema"), QStringLiteral("dak.file-operation.v1"));
    journal.insert(QStringLiteral("operation_id"), operationId);
    journal.insert(QStringLiteral("created_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    journal.insert(QStringLiteral("operation"), QStringLiteral("rename"));
    journal.insert(QStringLiteral("status"), QStringLiteral("prepared"));
    journal.insert(QStringLiteral("operations"), operations);
    if (!writeJournal(journalPath, journal, error)) return false;

    QStringList renamedTargets;
    for (const RenameEntry &entry : plan.entries) {
        const QFileInfo currentSource(entry.sourcePath);
        const bool sourceChanged = !currentSource.exists() || !currentSource.isFile()
            || currentSource.isSymLink() || currentSource.size() != entry.expectedSize
            || currentSource.lastModified().toMSecsSinceEpoch() != entry.expectedModifiedMs;
        if (sourceChanged || QFileInfo::exists(entry.targetPath)
            || !QFile::rename(entry.sourcePath, entry.targetPath)) {
            bool rollbackComplete = true;
            for (auto it = renamedTargets.crbegin(); it != renamedTargets.crend(); ++it) {
                const auto match = std::find_if(plan.entries.cbegin(), plan.entries.cend(),
                    [&it](const RenameEntry &candidate) { return candidate.targetPath == *it; });
                if (match == plan.entries.cend() || QFileInfo::exists(match->sourcePath)
                    || !QFile::rename(match->targetPath, match->sourcePath)) {
                    rollbackComplete = false;
                }
            }
            journal.insert(QStringLiteral("status"), rollbackComplete
                ? QStringLiteral("rolled_back") : QStringLiteral("rollback_incomplete"));
            QString journalError;
            writeJournal(journalPath, journal, &journalError);
            if (error) {
                *error = QStringLiteral("Rename failed at %1. %2. Journal: %3")
                    .arg(QFileInfo(entry.sourcePath).fileName(),
                         rollbackComplete ? QStringLiteral("Completed steps were rolled back.")
                                          : QStringLiteral("Rollback was incomplete; inspect the operation journal."),
                         journalPath);
                if (!journalError.isEmpty()) *error += QStringLiteral(" Journal update: ") + journalError;
            }
            return false;
        }
        renamedTargets.push_back(entry.targetPath);
    }

    journal.insert(QStringLiteral("status"), QStringLiteral("completed"));
    if (!writeJournal(journalPath, journal, error)) {
        if (error) *error = QStringLiteral("Files were renamed, but the final journal status could not be committed. The prepared journal remains at %1. %2")
            .arg(journalPath, *error);
        return false;
    }
    return true;
}

void show(QWidget *parent)
{
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("DAK Files · Native Workbench"));
    dialog->resize(980, 640);
    auto *layout = new QVBoxLayout(dialog);

    auto *pathRow = new QHBoxLayout;
    auto *directory = new QLineEdit(QDir::homePath(), dialog);
    auto *choose = new QPushButton(QStringLiteral("Choose folder"), dialog);
    auto *refresh = new QPushButton(QStringLiteral("Refresh"), dialog);
    pathRow->addWidget(directory, 1);
    pathRow->addWidget(choose);
    pathRow->addWidget(refresh);
    layout->addLayout(pathRow);

    auto *table = new QTableWidget(0, 5, dialog);
    table->setHorizontalHeaderLabels({QStringLiteral("Name"), QStringLiteral("Type"),
                                       QStringLiteral("Bytes"), QStringLiteral("Modified"),
                                       QStringLiteral("SHA-256")});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(table);

    auto *actions = new QHBoxLayout;
    auto *inspect = new QPushButton(QStringLiteral("Inspect / hash selected"), dialog);
    auto *duplicates = new QPushButton(QStringLiteral("Find exact duplicates"), dialog);
    auto *rename = new QPushButton(QStringLiteral("Rename preview"), dialog);
    actions->addWidget(inspect);
    actions->addWidget(duplicates);
    actions->addWidget(rename);
    actions->addStretch();
    layout->addLayout(actions);

    const auto refreshTable = [=] {
        QString error;
        populateTable(table, directory->text(), &error);
        if (!error.isEmpty()) QMessageBox::information(dialog, QStringLiteral("Folder inventory"), error);
    };
    QObject::connect(choose, &QPushButton::clicked, dialog, [=] {
        const QString selected = QFileDialog::getExistingDirectory(dialog,
            QStringLiteral("Choose a local folder"), directory->text());
        if (!selected.isEmpty()) {
            directory->setText(selected);
            refreshTable();
        }
    });
    QObject::connect(refresh, &QPushButton::clicked, dialog, refreshTable);
    QObject::connect(directory, &QLineEdit::editingFinished, dialog, refreshTable);

    QObject::connect(inspect, &QPushButton::clicked, dialog, [=] {
        const QStringList paths = selectedPaths(table);
        if (paths.size() != 1) {
            QMessageBox::information(dialog, QStringLiteral("Inspect file"),
                QStringLiteral("Select exactly one file to inspect and hash."));
            return;
        }
        QString digest;
        QString error;
        if (!hashFile(paths.first(), &digest, &error)) {
            QMessageBox::warning(dialog, QStringLiteral("File inspection failed"), error);
            return;
        }
        const QFileInfo info(paths.first());
        for (int row = 0; row < table->rowCount(); ++row) {
            if (table->item(row, 0)->data(Qt::UserRole).toString() == paths.first()) {
                table->item(row, 4)->setText(digest);
                break;
            }
        }
        QMessageBox::information(dialog, QStringLiteral("File Inspector"),
            QStringLiteral("Name: %1\nType by extension: %2\nSize: %3 bytes\nModified: %4\nSHA-256: %5\n\nThe file was read only; its contents were not executed.")
                .arg(info.fileName(), fileType(info)).arg(info.size())
                .arg(info.lastModified().toString(Qt::ISODate), digest));
    });

    QObject::connect(duplicates, &QPushButton::clicked, dialog, [=] {
        const QString folder = directory->text();
        const QFileInfoList infos = QDir(folder).entryInfoList(
            QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name);
        if (infos.size() > kMaximumDirectoryEntries) {
            QMessageBox::warning(dialog, QStringLiteral("Duplicate Finder"),
                QStringLiteral("Folder exceeds the %1-file inspection limit.").arg(kMaximumDirectoryEntries));
            return;
        }
        QMap<qint64, QStringList> bySize;
        qint64 totalBytes = 0;
        int candidates = 0;
        for (const QFileInfo &info : infos) bySize[info.size()].push_back(info.absoluteFilePath());
        for (auto it = bySize.cbegin(); it != bySize.cend(); ++it) {
            if (it.value().size() > 1) {
                candidates += it.value().size();
                if (it.key() > 0 && it.key() > kMaximumHashBytes / it.value().size()) {
                    totalBytes = kMaximumHashBytes + 1;
                } else if (totalBytes <= kMaximumHashBytes) {
                    totalBytes += it.key() * it.value().size();
                }
            }
        }
        if (candidates > kMaximumHashCandidates || totalBytes > kMaximumHashBytes) {
            QMessageBox::warning(dialog, QStringLiteral("Duplicate Finder"),
                QStringLiteral("Candidate scan exceeds the safe limit (%1 files / %2 GiB). Narrow the folder first.")
                    .arg(kMaximumHashCandidates).arg(kMaximumHashBytes / (1024LL*1024LL*1024LL)));
            return;
        }
        QMap<QString, QStringList> byDigest;
        QProgressDialog progress(QStringLiteral("Hashing equal-size candidates…"),
            QStringLiteral("Cancel"), 0, candidates, dialog);
        progress.setWindowModality(Qt::WindowModal);
        int done = 0;
        for (auto it = bySize.cbegin(); it != bySize.cend(); ++it) {
            if (it.value().size() < 2) continue;
            for (const QString &path : it.value()) {
                if (progress.wasCanceled()) return;
                QString digest;
                QString error;
                if (!hashFile(path, &digest, &error)) {
                    QMessageBox::warning(dialog, QStringLiteral("Duplicate Finder"), error);
                    return;
                }
                byDigest[digest].push_back(path);
                progress.setValue(++done);
                QApplication::processEvents();
            }
        }
        QStringList report;
        for (auto it = byDigest.cbegin(); it != byDigest.cend(); ++it) {
            if (it.value().size() < 2) continue;
            report.push_back(QStringLiteral("%1\n%2")
                .arg(it.key(), it.value().join(QStringLiteral("\n"))));
        }
        QMessageBox::information(dialog, QStringLiteral("Exact duplicate groups"),
            report.isEmpty() ? QStringLiteral("No byte-identical files were found.")
                             : report.join(QStringLiteral("\n\n")));
    });

    QObject::connect(rename, &QPushButton::clicked, dialog, [=] {
        const QStringList paths = selectedPaths(table);
        if (paths.isEmpty()) {
            QMessageBox::information(dialog, QStringLiteral("Batch rename"),
                QStringLiteral("Select one or more files first."));
            return;
        }
        showRenamePreview(directory->text(), paths, dialog, refreshTable);
    });

    auto *menuBar = new QMenuBar(dialog);
    layout->setMenuBar(menuBar);

    auto *fileMenu = menuBar->addMenu(QStringLiteral("Файл"));
    auto *chooseFolderAction = fileMenu->addAction(QStringLiteral("Выбрать папку…"));
    chooseFolderAction->setShortcut(QKeySequence::Open);
    auto *refreshAction = fileMenu->addAction(QStringLiteral("Обновить список"));
    refreshAction->setShortcut(QKeySequence::Refresh);
    fileMenu->addSeparator();
    auto *closeAction = fileMenu->addAction(QStringLiteral("Закрыть"));

    auto *editMenu = menuBar->addMenu(QStringLiteral("Изменить"));
    auto *copyPathsAction = editMenu->addAction(QStringLiteral("Копировать пути выбранных файлов"));
    copyPathsAction->setShortcut(QKeySequence::Copy);
    auto *selectAllAction = editMenu->addAction(QStringLiteral("Выделить всё"));
    selectAllAction->setShortcut(QKeySequence::SelectAll);

    auto *viewMenu = menuBar->addMenu(QStringLiteral("Вид и навигация"));
    auto *focusPathAction = viewMenu->addAction(QStringLiteral("Перейти к пути папки"));
    auto *viewRefreshAction = viewMenu->addAction(QStringLiteral("Перечитать содержимое папки"));

    auto *processMenu = menuBar->addMenu(QStringLiteral("Процесс и выполнение"));
    auto *inspectAction = processMenu->addAction(QStringLiteral("Проверить и вычислить SHA-256"));
    auto *duplicatesAction = processMenu->addAction(QStringLiteral("Найти точные дубликаты"));
    auto *renameAction = processMenu->addAction(QStringLiteral("Пакетное переименование…"));

    auto *analysisMenu = menuBar->addMenu(QStringLiteral("Диагностика и анализ"));
    auto *inventoryAction = analysisMenu->addAction(QStringLiteral("Сводка текущей папки"));
    auto *hashAction = analysisMenu->addAction(QStringLiteral("Хеш выбранного файла"));

    auto *helpMenu = menuBar->addMenu(QStringLiteral("Справка и система"));
    auto *aboutAction = helpMenu->addAction(QStringLiteral("О файловом рабочем месте"));

    QObject::connect(chooseFolderAction, &QAction::triggered, choose, &QPushButton::click);
    QObject::connect(refreshAction, &QAction::triggered, refresh, &QPushButton::click);
    QObject::connect(closeAction, &QAction::triggered, dialog, &QDialog::close);
    QObject::connect(copyPathsAction, &QAction::triggered, dialog, [=] {
        const QStringList paths = selectedPaths(table);
        if (paths.isEmpty()) {
            QMessageBox::information(dialog, QStringLiteral("Копирование путей"),
                QStringLiteral("Сначала выберите один или несколько файлов."));
            return;
        }
        QApplication::clipboard()->setText(paths.join(QLatin1Char('\n')));
    });
    QObject::connect(selectAllAction, &QAction::triggered, table, &QTableWidget::selectAll);
    QObject::connect(focusPathAction, &QAction::triggered, directory, [=] {
        directory->setFocus();
        directory->selectAll();
    });
    QObject::connect(viewRefreshAction, &QAction::triggered, dialog, refreshTable);
    QObject::connect(inspectAction, &QAction::triggered, inspect, &QPushButton::click);
    QObject::connect(duplicatesAction, &QAction::triggered, duplicates, &QPushButton::click);
    QObject::connect(renameAction, &QAction::triggered, rename, &QPushButton::click);
    QObject::connect(hashAction, &QAction::triggered, inspect, &QPushButton::click);
    QObject::connect(inventoryAction, &QAction::triggered, dialog, [=] {
        QMessageBox::information(dialog, QStringLiteral("Сводка папки"),
            QStringLiteral("Папка: %1\nЭлементов в списке: %2\nВыбрано: %3\n\nСодержимое перечислено локально; файлы не запускаются и не изменяются.")
                .arg(QDir::cleanPath(directory->text()))
                .arg(table->rowCount())
                .arg(selectedPaths(table).size()));
    });
    QObject::connect(aboutAction, &QAction::triggered, dialog, [=] {
        QMessageBox::about(dialog, QStringLiteral("DAK Files"),
            QStringLiteral("Локальное файловое рабочее место: просмотр, SHA-256, поиск точных дубликатов и безопасный предварительный просмотр переименования."));
    });

    refreshTable();
    dialog->show();
}

} // namespace DakFileWorkbench
