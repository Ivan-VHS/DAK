#include "game_catalog.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include <iostream>

#ifndef DUCKOS_SOURCE_ROOT
#define DUCKOS_SOURCE_ROOT "."
#endif

namespace {
QJsonObject validEntry()
{
    return {
        {QStringLiteral("id"), QStringLiteral("sample-game")},
        {QStringLiteral("name"), QStringLiteral("Sample Game")},
        {QStringLiteral("genre"), QStringLiteral("Arcade")},
        {QStringLiteral("collection"), QStringLiteral("Test")},
        {QStringLiteral("status"), QStringLiteral("planned")},
        {QStringLiteral("status_label"), QStringLiteral("Concept")},
        {QStringLiteral("summary"), QStringLiteral("A bounded test fixture.")},
        {QStringLiteral("source_url"), QJsonValue(QJsonValue::Null)},
        {QStringLiteral("tracking_url"), QJsonValue(QJsonValue::Null)},
        {QStringLiteral("launchable"), false}
    };
}

QByteArray documentFor(const QJsonArray &games)
{
    return QJsonDocument(QJsonObject{
        {QStringLiteral("schema"), QStringLiteral("dak.game-catalog.v1")},
        {QStringLiteral("version"), 1},
        {QStringLiteral("games"), games}
    }).toJson(QJsonDocument::Compact);
}

bool writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    return file.write(content) == content.size();
}
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    Q_UNUSED(app);

    const QString root = QString::fromUtf8(DUCKOS_SOURCE_ROOT);
    GameCatalog catalogue;
    QString error;
    if (!GameCatalog::load(root + QStringLiteral("/../config/catalogs/games.v1.json"), &catalogue, &error)) {
        std::cerr << error.toStdString() << '\n';
        return 1;
    }
    if (catalogue.games().size() != 5
        || catalogue.find(QStringLiteral("crown-four")) == nullptr
        || catalogue.find(QStringLiteral("triad-shift")) == nullptr
        || catalogue.find(QStringLiteral("potreby")) == nullptr
        || catalogue.find(QStringLiteral("aether-relay")) == nullptr
        || catalogue.find(QStringLiteral("rift-warden")) == nullptr
        || catalogue.find(QStringLiteral("pendulum-latch-dx")) != nullptr
        || catalogue.find(QStringLiteral("phase-shift-dx")) != nullptr
        || catalogue.find(QStringLiteral("pulse-vault-dx")) != nullptr
        || catalogue.find(QStringLiteral("orbital-breach")) != nullptr
        || catalogue.find(QStringLiteral("ponble")) != nullptr) {
        std::cerr << "Expected Potreby plus exactly two fused built-in games.\\n";
        return 2;
    }
    for (const GameCatalogEntry &entry : catalogue.games()) {
        if (entry.launchable) {
            std::cerr << "An unverified game was marked launchable: " << entry.id.toStdString() << '\n';
            return 3;
        }
    }

    QTemporaryDir temporary;
    if (!temporary.isValid()) return 4;

    const QString fixture = temporary.filePath(QStringLiteral("catalog.json"));
    if (!writeFile(fixture, documentFor(QJsonArray{validEntry()}))) return 5;
    GameCatalog parsed;
    if (!GameCatalog::load(fixture, &parsed, &error) || parsed.games().size() != 1) {
        std::cerr << "Valid fixture failed: " << error.toStdString() << '\n';
        return 6;
    }

    QJsonObject duplicate = validEntry();
    duplicate.insert(QStringLiteral("id"), QStringLiteral("sample-game"));
    if (!writeFile(fixture, documentFor(QJsonArray{validEntry(), duplicate}))) return 7;
    if (GameCatalog::load(fixture, &parsed, &error)) {
        std::cerr << "Duplicate ids were accepted.\n";
        return 8;
    }

    QJsonObject unsafeUrl = validEntry();
    unsafeUrl.insert(QStringLiteral("source_url"), QStringLiteral("javascript:alert(1)"));
    if (!writeFile(fixture, documentFor(QJsonArray{unsafeUrl}))) return 9;
    if (GameCatalog::load(fixture, &parsed, &error)) {
        std::cerr << "Unsafe external URL was accepted.\n";
        return 10;
    }

    QJsonObject launchable = validEntry();
    launchable.insert(QStringLiteral("launchable"), true);
    if (!writeFile(fixture, documentFor(QJsonArray{launchable}))) return 11;
    if (GameCatalog::load(fixture, &parsed, &error)) {
        std::cerr << "Unverified launch claim was accepted.\n";
        return 12;
    }

    QJsonObject unknownStatus = validEntry();
    unknownStatus.insert(QStringLiteral("status"), QStringLiteral("ready"));
    if (!writeFile(fixture, documentFor(QJsonArray{unknownStatus}))) return 13;
    if (GameCatalog::load(fixture, &parsed, &error)) {
        std::cerr << "Unknown maturity state was accepted.\n";
        return 14;
    }

    if (!writeFile(fixture, QByteArray(256 * 1024 + 1, 'x'))) return 15;
    if (GameCatalog::load(fixture, &parsed, &error)) {
        std::cerr << "Oversized catalogue was accepted.\n";
        return 16;
    }

    std::cout << "Native game catalogue passed: " << catalogue.games().size()
              << " entries; unsafe states and URLs rejected.\n";
    return 0;
}
