#include "file_workbench.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <QFile>
#include <QTemporaryDir>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <cassert>
#include <iostream>

static bool writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Q_UNUSED(app);

    QTemporaryDir temporary;
    assert(temporary.isValid());
    const QString root = temporary.path();
    const QString first = QDir(root).filePath(QStringLiteral("take one.wav"));
    const QString second = QDir(root).filePath(QStringLiteral("take two.wav"));
    assert(writeFile(first, "audio-a"));
    assert(writeFile(second, "audio-b"));
    const QString larger = QDir(root).filePath(QStringLiteral("larger.wav"));
    const QString hidden = QDir(root).filePath(QStringLiteral(".hidden.wav"));
    assert(writeFile(larger, QByteArray(32, 'x')));
    assert(writeFile(hidden, "hidden"));
#ifdef Q_OS_WIN
    assert(SetFileAttributesW(reinterpret_cast<LPCWSTR>(hidden.utf16()), FILE_ATTRIBUTE_HIDDEN) != 0);
#endif

    QString listingError;
    const QStringList visible = DakFileWorkbench::listDirectoryEntries(
        root, false, QStringLiteral("Имя"), false, &listingError);
    assert(listingError.isEmpty());
    assert(visible.size() == 3);
    assert(!visible.contains(hidden));
    const QStringList withHidden = DakFileWorkbench::listDirectoryEntries(
        root, true, QStringLiteral("Имя"), false, &listingError);
    assert(listingError.isEmpty());
    assert(withHidden.size() == 4);
    assert(withHidden.contains(hidden));
    const QStringList reverse = DakFileWorkbench::listDirectoryEntries(
        root, false, QStringLiteral("Имя"), true, &listingError);
    assert(QFileInfo(reverse.first()).fileName() > QFileInfo(reverse.last()).fileName());
    const QStringList largestFirst = DakFileWorkbench::listDirectoryEntries(
        root, false, QStringLiteral("Размер"), true, &listingError);
    assert(QFileInfo(largestFirst.first()).size() == 32 ||
           QFileInfo(largestFirst.last()).size() == 32);

    auto plan = DakFileWorkbench::buildRenamePlan(root, {first, second},
        QStringLiteral("session-"), QStringLiteral("-final"));
    assert(plan.isValid());
    assert(plan.entries.size() == 2);
    assert(QFileInfo(plan.entries[0].targetPath).fileName() == QStringLiteral("session-take one-final.wav"));
    const auto unchanged = DakFileWorkbench::buildRenamePlan(root, {first}, QString(), QString());
    assert(!unchanged.isValid());
    assert(!unchanged.conflicts.isEmpty());

    const QString conflict = QDir(root).filePath(QStringLiteral("session-take one-final.wav"));
    assert(writeFile(conflict, "keep-existing"));
    auto blocked = DakFileWorkbench::buildRenamePlan(root, {first, second},
        QStringLiteral("session-"), QStringLiteral("-final"));
    assert(!blocked.isValid());
    assert(!blocked.conflicts.isEmpty());
    assert(QFileInfo::exists(first));
    assert(QFileInfo::exists(conflict));

    QFile::remove(conflict);
    auto stale = DakFileWorkbench::buildRenamePlan(root, {first}, QStringLiteral("renamed-"), QString());
    assert(stale.isValid());
    assert(writeFile(first, "changed-after-preview"));
    QString error;
    assert(!DakFileWorkbench::applyRenamePlan(stale, QDir(root).filePath("journal"), &error));
    assert(!error.isEmpty());
    assert(QFileInfo::exists(first));
    QFile::remove(first);
    QFile::remove(larger);
    QFile::remove(hidden);

    DakFileWorkbench::RenamePlan forged;
    QFileInfo secondInfo(second);
    forged.entries.push_back({second, QDir(root).filePath(QStringLiteral("../outside.wav")),
                              secondInfo.size(), secondInfo.lastModified().toMSecsSinceEpoch()});
    assert(!DakFileWorkbench::applyRenamePlan(forged, QDir(root).filePath("journal"), &error));
    assert(QFileInfo::exists(second));

    auto valid = DakFileWorkbench::buildRenamePlan(root, {second}, QStringLiteral("renamed-"), QString());
    assert(valid.isValid());
    assert(DakFileWorkbench::applyRenamePlan(valid, QDir(root).filePath("journal"), &error));
    assert(QFileInfo::exists(QDir(root).filePath("renamed-take two.wav")));
    assert(!QFileInfo::exists(second));

    QDir journalDir(QDir(root).filePath("journal"));
    const QStringList journals = journalDir.entryList({QStringLiteral("*.json")}, QDir::Files);
    assert(journals.size() == 1);
    std::cout << "DAK_FILE_WORKBENCH:PASS\n";
    return 0;
}
