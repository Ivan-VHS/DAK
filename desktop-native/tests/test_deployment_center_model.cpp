#include "deployment_center_model.hpp"

#include <QCoreApplication>
#include <QByteArray>
#include <QStringList>

#include <cassert>
#include <iostream>

namespace {

void testEfiInventoryParsing()
{
    const QString output = QStringLiteral(
        "BootCurrent: 0001\n"
        "Timeout: 1 seconds\n"
        "BootOrder: 0001,0002,000A\n"
        "Boot0001* Windows Boot Manager\tHD(1,GPT,abc)\n"
        "Boot0002  Duck OS\tHD(2,GPT,def)\n"
        "Boot000A* Ubuntu\tHD(3,GPT,ghi)\n");

    const auto inventory = dak::deployment::parseEfiBootManagerOutput(output);
    assert(inventory.supported);
    assert(inventory.uefi);
    assert(inventory.validOutput);
    assert(inventory.bootCurrent == QStringLiteral("0001"));
    assert(inventory.bootOrder.size() == 3);
    assert(inventory.entries.size() == 3);
    assert(inventory.entries.at(0).active);
    assert(!inventory.entries.at(1).active);
    assert(inventory.entries.at(1).label == QStringLiteral("Duck OS"));
    assert(dak::deployment::canSelectNextBoot(inventory, QStringLiteral("0002")));
}

void testEfiInventoryRejectsMalformedAndDuplicateEntries()
{
    const QString output = QStringLiteral(
        "BootCurrent: 000Z\n"
        "BootNext: 0x0002\n"
        "BootOrder: 0001,0001,XYZ\n"
        "Boot0001* Windows Boot Manager\n"
        "Boot0001  Malicious duplicate\n"
        "BootZZZZ* Invalid\n"
        "Boot0002*\n");

    const auto inventory = dak::deployment::parseEfiBootManagerOutput(output);
    assert(inventory.validOutput);
    assert(inventory.bootCurrent.isEmpty());
    assert(inventory.bootNext.isEmpty());
    assert(inventory.bootOrder == QStringList{QStringLiteral("0001")});
    assert(inventory.entries.size() == 1);
    assert(inventory.entries.first().label == QStringLiteral("Windows Boot Manager"));
    assert(!dak::deployment::canSelectNextBoot(inventory, QStringLiteral("0002")));
}

void testEfiInventoryFailsClosed()
{
    const auto missingTool = dak::deployment::parseEfiBootManagerOutput(
        QStringLiteral("Boot0001* Duck\n"), false, true);
    assert(!missingTool.supported);
    assert(!missingTool.validOutput);
    assert(!missingTool.error.isEmpty());

    const auto bios = dak::deployment::parseEfiBootManagerOutput(
        QStringLiteral("Boot0001* Duck\n"), true, false);
    assert(bios.supported);
    assert(!bios.uefi);
    assert(!dak::deployment::canSelectNextBoot(bios, QStringLiteral("0001")));

    const auto empty = dak::deployment::parseEfiBootManagerOutput(QString());
    assert(!empty.validOutput);
    assert(!dak::deployment::canSelectNextBoot(empty, QStringLiteral("0001")));

    const auto oversized = dak::deployment::parseEfiBootManagerOutput(
        QString(1024 * 1024 + 1, QLatin1Char('x')));
    assert(!oversized.validOutput);
    assert(oversized.error.contains(QStringLiteral("one-megabyte")));
}

void testBootNextArgumentsAreStrict()
{
    const QStringList arguments =
        dak::deployment::argumentsForNextBoot(QStringLiteral("00aF"));
    assert(arguments == QStringList({
        QStringLiteral("--bootnext"),
        QStringLiteral("00AF")
    }));

    assert(dak::deployment::argumentsForNextBoot(QStringLiteral("0x0001")).isEmpty());
    assert(dak::deployment::argumentsForNextBoot(QStringLiteral("0001;rm")).isEmpty());
    assert(dak::deployment::argumentsForNextBoot(QStringLiteral("../01")).isEmpty());
    assert(dak::deployment::argumentsForNextBoot(QString()).isEmpty());
    assert(dak::deployment::isValidEfiBootId(QStringLiteral("BEEF")));
    assert(!dak::deployment::isValidEfiBootId(QStringLiteral("BEE")));
}

void testBootNextRequiresTheLatestInventory()
{
    auto inventory = dak::deployment::parseEfiBootManagerOutput(
        QStringLiteral("Boot0001* Windows\nBoot0002 Duck OS\n"));

    assert(dak::deployment::canSelectNextBoot(inventory, QStringLiteral("0002")));
    assert(!dak::deployment::canSelectNextBoot(inventory, QStringLiteral("0003")));

    inventory.entries.clear();
    inventory.validOutput = false;
    assert(!dak::deployment::canSelectNextBoot(inventory, QStringLiteral("0002")));
}

void testPackageCatalogParsing()
{
    const QByteArray json = R"json({
      "schema_version": 1,
      "packages": [
        {
          "id": "mora-native",
          "name": "Mora Native Desktop",
          "type": "application",
          "description": "Native Qt desktop",
          "build": {
            "system": "cmake",
            "source_dir": ".",
            "target": "dak_mora_native"
          }
        },
        {
          "id": "component-core",
          "name": "Core Component",
          "type": "component",
          "description": "Metadata only",
          "installable": false
        }
      ]
    })json";

    QString error;
    const auto packages = dak::deployment::parsePackageCatalog(json, &error);
    assert(error.isEmpty());
    assert(packages.size() == 2);
    assert(packages.at(0).id == QStringLiteral("mora-native"));
    assert(packages.at(0).buildSystem == QStringLiteral("cmake"));
    assert(packages.at(0).buildTarget == QStringLiteral("dak_mora_native"));
    assert(packages.at(0).sourceDirectory == QStringLiteral("."));
    assert(!packages.at(0).hasPublishedArtifact);
    assert(!packages.at(0).declaredInstallable);
    assert(!packages.at(1).declaredInstallable);
}

void testPackageCatalogRejectsUnsafeAndAmbiguousInput()
{
    QString error;
    const auto malformed = dak::deployment::parsePackageCatalog(
        QByteArrayLiteral("{not json"), &error);
    assert(malformed.isEmpty());
    assert(!error.isEmpty());

    const auto wrongVersion = dak::deployment::parsePackageCatalog(
        QByteArrayLiteral(R"({"schema_version":2,"packages":[]})"), &error);
    assert(wrongVersion.isEmpty());
    assert(!error.isEmpty());

    const auto duplicateIds = dak::deployment::parsePackageCatalog(
        QByteArrayLiteral(R"({
          "schema_version":1,
          "packages":[
            {"id":"same","name":"One","type":"component"},
            {"id":"same","name":"Two","type":"component"}
          ]
        })"), &error);
    assert(duplicateIds.isEmpty());
    assert(error.contains(QStringLiteral("duplicate")));

    const auto invalidId = dak::deployment::parsePackageCatalog(
        QByteArrayLiteral(R"({
          "schema_version":1,
          "packages":[{"id":"../evil","name":"Bad","type":"component"}]
        })"), &error);
    assert(invalidId.isEmpty());
    assert(error.contains(QStringLiteral("identity")));

    const auto traversal = dak::deployment::parsePackageCatalog(
        QByteArrayLiteral(R"({
          "schema_version":1,
          "packages":[{
            "id":"bad-path",
            "name":"Bad path",
            "type":"component",
            "build":{"system":"cmake","source_dir":"../../host","target":"bad"}
          }]
        })"), &error);
    assert(traversal.isEmpty());
    assert(error.contains(QStringLiteral("unsafe source path")));
}

void testCatalogBoundsAndPathPolicy()
{
    QString error;
    assert(dak::deployment::parsePackageCatalog(QByteArray(), &error).isEmpty());
    assert(!error.isEmpty());

    const QByteArray oversized(2 * 1024 * 1024 + 1, 'x');
    assert(dak::deployment::parsePackageCatalog(oversized, &error).isEmpty());
    assert(error.contains(QStringLiteral("two megabytes")));

    assert(dak::deployment::isSafeRepositoryRelativePath(QStringLiteral(".")));
    assert(dak::deployment::isSafeRepositoryRelativePath(QStringLiteral("src/native")));
    assert(!dak::deployment::isSafeRepositoryRelativePath(QStringLiteral("../outside")));
    assert(!dak::deployment::isSafeRepositoryRelativePath(QStringLiteral("src/../../outside")));
    assert(!dak::deployment::isSafeRepositoryRelativePath(QStringLiteral("/etc/passwd")));
    assert(!dak::deployment::isSafeRepositoryRelativePath(QStringLiteral("C:/Windows")));
    assert(!dak::deployment::isSafeRepositoryRelativePath(QString()));
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    testEfiInventoryParsing();
    testEfiInventoryRejectsMalformedAndDuplicateEntries();
    testEfiInventoryFailsClosed();
    testBootNextArgumentsAreStrict();
    testBootNextRequiresTheLatestInventory();
    testPackageCatalogParsing();
    testPackageCatalogRejectsUnsafeAndAmbiguousInput();
    testCatalogBoundsAndPathPolicy();

    std::cout << "Duck deployment center model tests: PASS\n";
    return 0;
}
