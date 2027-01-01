#include "onecore_catalog.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QTemporaryDir>

#include <iostream>

#ifndef DAK_SOURCE_ROOT
#define DAK_SOURCE_ROOT "."
#endif

namespace {
bool writeManifest(const QString &root, const QJsonObject &object)
{
    const QString directory = QDir(root).filePath(QStringLiteral("system/onecore"));
    if (!QDir().mkpath(directory)) return false;

    QFile file(QDir(directory).filePath(QStringLiteral("catalogs.v1.json")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    return file.write(QJsonDocument(object).toJson(QJsonDocument::Indented)) >= 0;
}

bool loadFixture(const QString &root, OneCoreCatalogSnapshot *snapshot, QString *error)
{
    return OneCoreCatalog::load(root, snapshot, error);
}
} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    Q_UNUSED(app);

    OneCoreCatalogSnapshot snapshot;
    QString error;
    if (!OneCoreCatalog::load(QString::fromUtf8(DAK_SOURCE_ROOT), &snapshot, &error)) {
        std::cerr << error.toStdString() << '\n';
        return 1;
    }
    if (!snapshot.isValid() || snapshot.rootEntryCount != 1
        || snapshot.applicationId != QStringLiteral("dak.onecore")
        || snapshot.catalogueCount() != 16 || snapshot.groups.size() != 7
        || snapshot.sourcePresentCount() != 16) {
        std::cerr << "Expected one root entry, seven groups and sixteen present catalogue sources.\n";
        return 2;
    }

    const OneCoreCatalogSource *target = snapshot.find(
        QStringLiteral("duck-program-delivery-target-56783"));
    const OneCoreCatalogSource *portfolio = snapshot.find(
        QStringLiteral("portfolio-program-map-1000"));
    const OneCoreCatalogSource *reaper = snapshot.find(
        QStringLiteral("reaper-function-categories-666"));
    const OneCoreCatalogSource *dakPrograms = snapshot.find(
        QStringLiteral("dak-system-programs-563"));
    const OneCoreCatalogSource *pytylikiTools = snapshot.find(
        QStringLiteral("pytyliki-native-system-tools-563"));
    if (target == nullptr || target->maturity != QStringLiteral(
            "target-only; zero-linked-and-zero-installed-at-source-snapshot")
        || portfolio == nullptr || portfolio->maturity != QStringLiteral("adoption-map-only")
        || reaper == nullptr || reaper->owner != QStringLiteral("Ivan-VHS / Reaper")
        || dakPrograms == nullptr || pytylikiTools == nullptr
        || dakPrograms->owner == pytylikiTools->owner) {
        std::cerr << "Federated ownership and maturity boundaries were not preserved.\n";
        return 3;
    }

    if (!OneCoreCatalog::isSafeRepositoryPath(QStringLiteral("docs/README.md"))
        || OneCoreCatalog::isSafeRepositoryPath(QStringLiteral("../outside"))
        || OneCoreCatalog::isSafeRepositoryPath(QStringLiteral("docs/../outside"))
        || OneCoreCatalog::isSafeRepositoryPath(QStringLiteral("/etc/passwd"))
        || OneCoreCatalog::isSafeRepositoryPath(QStringLiteral("C:/Windows/system.ini"))
        || OneCoreCatalog::isSafeRepositoryPath(QStringLiteral("docs//README.md"))) {
        std::cerr << "Repository path safety checks failed.\n";
        return 4;
    }

    QTemporaryDir fixture;
    if (!fixture.isValid()) return 5;
    const QString fixtureRoot = fixture.path();
    const QString originalPath = QDir(QString::fromUtf8(DAK_SOURCE_ROOT))
        .filePath(QStringLiteral("system/onecore/catalogs.v1.json"));
    QFile original(originalPath);
    if (!original.open(QIODevice::ReadOnly)) return 6;

    QJsonParseError parseError;
    QJsonDocument originalDocument = QJsonDocument::fromJson(original.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !originalDocument.isObject()) return 7;
    const QJsonObject base = originalDocument.object();

    QJsonObject badRoot = base;
    QJsonObject applicationObject = badRoot.value(QStringLiteral("application")).toObject();
    applicationObject.insert(QStringLiteral("root_entry_count"), 2);
    badRoot.insert(QStringLiteral("application"), applicationObject);
    if (!writeManifest(fixtureRoot, badRoot)) return 8;
    OneCoreCatalogSnapshot invalidRoot;
    if (loadFixture(fixtureRoot, &invalidRoot, &error) || error.isEmpty()) {
        std::cerr << "A second root entry must be rejected.\n";
        return 9;
    }

    QJsonObject badPath = base;
    QJsonArray groups = badPath.value(QStringLiteral("groups")).toArray();
    QJsonObject firstGroup = groups.at(0).toObject();
    QJsonArray catalogues = firstGroup.value(QStringLiteral("catalogues")).toArray();
    QJsonObject firstCatalogue = catalogues.at(0).toObject();
    firstCatalogue.insert(QStringLiteral("canonical_source"), QStringLiteral("../outside"));
    catalogues.replace(0, firstCatalogue);
    firstGroup.insert(QStringLiteral("catalogues"), catalogues);
    groups.replace(0, firstGroup);
    badPath.insert(QStringLiteral("groups"), groups);
    if (!writeManifest(fixtureRoot, badPath)) return 10;
    OneCoreCatalogSnapshot invalidPath;
    if (loadFixture(fixtureRoot, &invalidPath, &error) || error.isEmpty()) {
        std::cerr << "A parent-traversal source path must be rejected.\n";
        return 11;
    }

    QJsonObject badDuplicate = base;
    groups = badDuplicate.value(QStringLiteral("groups")).toArray();
    firstGroup = groups.at(0).toObject();
    catalogues = firstGroup.value(QStringLiteral("catalogues")).toArray();
    QJsonObject duplicateCatalogue = catalogues.at(0).toObject();
    duplicateCatalogue.insert(QStringLiteral("id"), catalogues.at(1).toObject()
        .value(QStringLiteral("id")).toString());
    catalogues.replace(0, duplicateCatalogue);
    firstGroup.insert(QStringLiteral("catalogues"), catalogues);
    groups.replace(0, firstGroup);
    badDuplicate.insert(QStringLiteral("groups"), groups);
    if (!writeManifest(fixtureRoot, badDuplicate)) return 12;
    OneCoreCatalogSnapshot duplicate;
    if (loadFixture(fixtureRoot, &duplicate, &error) || error.isEmpty()) {
        std::cerr << "Duplicate catalogue IDs must be rejected.\n";
        return 13;
    }

#ifdef Q_OS_UNIX
    QTemporaryDir externalSourceRoot;
    if (externalSourceRoot.isValid()) {
        const QString externalSourcePath = QDir(externalSourceRoot.path())
            .filePath(QStringLiteral("outside.rpr"));
        QFile externalSource(externalSourcePath);
        if (externalSource.open(QIODevice::WriteOnly)
            && externalSource.write("external") == 8) {
            externalSource.close();
            const QString symlinkPath = QDir(fixtureRoot)
                .filePath(QStringLiteral("system/onecore/escape.rpr"));
            if (QFile::link(externalSourcePath, symlinkPath)) {
                QJsonObject badSymlink = base;
                groups = badSymlink.value(QStringLiteral("groups")).toArray();
                firstGroup = groups.at(0).toObject();
                catalogues = firstGroup.value(QStringLiteral("catalogues")).toArray();
                firstCatalogue = catalogues.at(0).toObject();
                firstCatalogue.insert(QStringLiteral("canonical_source"),
                                      QStringLiteral("system/onecore/escape.rpr"));
                catalogues.replace(0, firstCatalogue);
                firstGroup.insert(QStringLiteral("catalogues"), catalogues);
                groups.replace(0, firstGroup);
                badSymlink.insert(QStringLiteral("groups"), groups);
                if (!writeManifest(fixtureRoot, badSymlink)) return 14;
                OneCoreCatalogSnapshot symlinkEscape;
                if (loadFixture(fixtureRoot, &symlinkEscape, &error) || error.isEmpty()) {
                    std::cerr << "A source symlink escaping the repository must be rejected.\n";
                    return 15;
                }
            }
        }
    }
#endif

    std::cout << "DAK_ONECORE_CATALOG_FEDERATION:PASS\n";
    return 0;
}
