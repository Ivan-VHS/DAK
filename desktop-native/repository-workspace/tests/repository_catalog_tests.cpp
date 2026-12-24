#include "repository_catalog.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cstdio>

namespace {
int fail(const char *message)
{
    std::fprintf(stderr, "FAIL: %s\n", message);
    return 1;
}
QByteArray validCatalog()
{
    QJsonObject entry{
        {QStringLiteral("id"), QStringLiteral("sample")},
        {QStringLiteral("name"), QStringLiteral("Sample")},
        {QStringLiteral("full_name"), QStringLiteral("Ivan-VHS/Sample")},
        {QStringLiteral("domain"), QStringLiteral("Test domain")},
        {QStringLiteral("role"), QStringLiteral("Test")},
        {QStringLiteral("description"), QStringLiteral("Test repository entry.")},
        {QStringLiteral("default_branch"), QStringLiteral("main")},
        {QStringLiteral("visibility"), QStringLiteral("public")},
        {QStringLiteral("html_url"), QStringLiteral("https://github.com/Ivan-VHS/Sample")},
        {QStringLiteral("clone_url"), QStringLiteral("https://github.com/Ivan-VHS/Sample.git")}
    };
    return QJsonDocument(QJsonObject{
        {QStringLiteral("schema_version"), QStringLiteral("1.0.0")},
        {QStringLiteral("owner"), QStringLiteral("Ivan-VHS")},
        {QStringLiteral("catalog_kind"), QStringLiteral("local-repository-index")},
        {QStringLiteral("live_provider"), false},
        {QStringLiteral("repositories"), QJsonArray{entry}}
    }).toJson(QJsonDocument::Compact);
}
bool parseFails(const QByteArray &json)
{
    QVector<RepositoryEntry> entries;
    QString error;
    return !RepositoryCatalog::parse(json, &entries, &error) && entries.isEmpty() && !error.isEmpty();
}
}

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    QFile file(QStringLiteral(DAK_REPOSITORY_CATALOG_FILE));
    if (!file.open(QIODevice::ReadOnly)) return fail("cannot open checked-in catalog");
    QVector<RepositoryEntry> entries;
    QString error;
    if (!RepositoryCatalog::parse(file.readAll(), &entries, &error)) {
        std::fprintf(stderr, "Catalog parse error: %s\n", qPrintable(error));
        return fail("checked-in catalog rejected");
    }
    if (entries.size() != 9 || entries.first().fullName != QStringLiteral("Ivan-VHS/DAK"))
        return fail("unexpected checked-in repository identities");

    const QByteArray valid = validCatalog();
    QVector<RepositoryEntry> single;
    if (!RepositoryCatalog::parse(valid, &single, &error) || single.size() != 1)
        return fail("valid catalog rejected");
    if (!parseFails(QByteArray("{}"))) return fail("empty schema accepted");
    if (!parseFails(QByteArray(256 * 1024 + 1, ' '))) return fail("oversized catalog accepted");

    QJsonObject root = QJsonDocument::fromJson(valid).object();
    QJsonArray items = root.value(QStringLiteral("repositories")).toArray();
    QJsonObject unsafe = items.first().toObject();
    unsafe.insert(QStringLiteral("html_url"), QStringLiteral("http://github.com/Ivan-VHS/Sample"));
    items[0] = unsafe;
    root.insert(QStringLiteral("repositories"), items);
    if (!parseFails(QJsonDocument(root).toJson(QJsonDocument::Compact))) return fail("HTTP URL accepted");

    root = QJsonDocument::fromJson(valid).object();
    items = root.value(QStringLiteral("repositories")).toArray();
    items.append(items.first());
    root.insert(QStringLiteral("repositories"), items);
    if (!parseFails(QJsonDocument(root).toJson(QJsonDocument::Compact))) return fail("duplicate ID accepted");

    root = QJsonDocument::fromJson(valid).object();
    items = root.value(QStringLiteral("repositories")).toArray();
    unsafe = items.first().toObject();
    unsafe.insert(QStringLiteral("clone_url"), QStringLiteral("https://github.com/attacker/Sample.git"));
    items[0] = unsafe;
    root.insert(QStringLiteral("repositories"), items);
    if (!parseFails(QJsonDocument(root).toJson(QJsonDocument::Compact))) return fail("repository owner mismatch accepted");

    std::puts("PASS: schema, size, HTTPS, ownership and duplicate identity contracts");
    return 0;
}
