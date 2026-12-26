#include "system_atlas.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include <iostream>

namespace {

bool writeFile(const QString &path, const QByteArray &content)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) return false;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    return file.write(content) == content.size();
}

QByteArray jsonBytes(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

bool prepareRoot(const QString &root)
{
    QJsonObject system;
    system.insert(QStringLiteral("id"), QStringLiteral("DAK-01"));
    system.insert(QStringLiteral("name"), QStringLiteral("Boot & Platform"));
    system.insert(QStringLiteral("responsibility"), QStringLiteral("Boot handoff."));
    system.insert(QStringLiteral("maturity"), QStringLiteral("partial"));
    system.insert(QStringLiteral("evidence_paths"),
        QJsonArray{QStringLiteral("boot/"), QStringLiteral("missing/")});

    QJsonObject systems;
    systems.insert(QStringLiteral("schema"), QStringLiteral("ivhs.repository-systems.v1"));
    systems.insert(QStringLiteral("version"), QStringLiteral("1.0.0"));
    systems.insert(QStringLiteral("systems"), QJsonArray{system});

    QJsonObject boundaries;
    boundaries.insert(QStringLiteral("schema"), QStringLiteral("dak.module-boundaries.v1"));
    boundaries.insert(QStringLiteral("dependency_direction"),
        QJsonArray{QStringLiteral("contracts"), QStringLiteral("policy")});
    boundaries.insert(QStringLiteral("forbidden_edges"),
        QJsonArray{QJsonArray{QStringLiteral("desktop"), QStringLiteral("kernel")}});

    QJsonObject reaper;
    reaper.insert(QStringLiteral("id"), QStringLiteral("reaper"));
    reaper.insert(QStringLiteral("repository"), QStringLiteral("Ivan-VHS/Reaper"));
    reaper.insert(QStringLiteral("domain"), QStringLiteral("language-and-toolchain"));
    reaper.insert(QStringLiteral("responsibility"), QStringLiteral("Language toolchain."));
    reaper.insert(QStringLiteral("path"), QStringLiteral("source-portfolio/Reaper"));

    QJsonObject missing;
    missing.insert(QStringLiteral("id"), QStringLiteral("pytyliki"));
    missing.insert(QStringLiteral("repository"), QStringLiteral("Ivan-VHS/Pytyliki"));
    missing.insert(QStringLiteral("domain"), QStringLiteral("processor-systems"));
    missing.insert(QStringLiteral("responsibility"), QStringLiteral("Hardware evidence."));
    missing.insert(QStringLiteral("path"), QStringLiteral("../outside"));

    QJsonObject portfolio;
    portfolio.insert(QStringLiteral("schema"), QStringLiteral("dak.source-portfolio.v4"));
    portfolio.insert(QStringLiteral("version"), 4);
    portfolio.insert(QStringLiteral("repositories"), QJsonArray{reaper, missing});

    return QDir().mkpath(QDir(root).filePath(QStringLiteral("boot")))
        && QDir().mkpath(QDir(root).filePath(QStringLiteral("source-portfolio/Reaper")))
        && writeFile(QDir(root).filePath(QStringLiteral(".architecture/repository-systems.v1.json")), jsonBytes(systems))
        && writeFile(QDir(root).filePath(QStringLiteral(".architecture/module-boundaries.v1.json")), jsonBytes(boundaries))
        && writeFile(QDir(root).filePath(QStringLiteral("federation/repositories.v4.json")), jsonBytes(portfolio));
}

} // namespace

int main()
{
    QTemporaryDir root;
    if (!root.isValid() || !prepareRoot(root.path())) {
        std::cerr << "Could not prepare the System Atlas fixture.\n";
        return 1;
    }

    const SystemAtlasSnapshot snapshot = SystemAtlas::inspect(root.path());
    if (!snapshot.isValid()) {
        std::cerr << "Unexpected atlas error: " << snapshot.error.toStdString() << '\n';
        return 2;
    }
    if (snapshot.modules.size() != 1 || snapshot.evidencePresentCount() != 1
        || snapshot.evidenceTotalCount() != 2) {
        std::cerr << "Evidence accounting is incorrect.\n";
        return 3;
    }
    if (snapshot.peers.size() != 2 || snapshot.materializedPeerCount() != 1
        || snapshot.peers.at(1).safePath) {
        std::cerr << "Federated source inventory or traversal rejection failed.\n";
        return 4;
    }
    if (snapshot.dependencyDirection.size() != 2 || snapshot.forbiddenEdges.size() != 1) {
        std::cerr << "Architecture boundary metadata was not loaded.\n";
        return 5;
    }
    const QString report = snapshot.report();
    if (!report.contains(QStringLiteral("1/2"))
        || !report.contains(QStringLiteral("unsafe path rejected"))
        || !report.contains(QStringLiteral("not proof of successful build"))) {
        std::cerr << "The diagnostic report omits required evidence boundaries.\n";
        return 6;
    }

    const QString systemsPath = QDir(root.path()).filePath(
        QStringLiteral(".architecture/repository-systems.v1.json"));
    if (!writeFile(systemsPath, QByteArray("{invalid"))) return 7;
    const SystemAtlasSnapshot malformed = SystemAtlas::inspect(root.path());
    if (malformed.isValid() || malformed.error.isEmpty()) {
        std::cerr << "Malformed manifests must fail closed.\n";
        return 8;
    }

    std::cout << "MORA_SYSTEM_ATLAS_V1:PASS\n";
    return 0;
}
