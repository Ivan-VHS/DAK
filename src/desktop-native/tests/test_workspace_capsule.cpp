#include "workspace_capsule.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTextStream>

namespace {

void check(bool condition, const char *message)
{
    if (!condition) {
        QTextStream(stderr) << "FAILED: " << message << Qt::endl;
        qFatal("Workspace Capsule contract test failed");
    }
}

QByteArray serialized(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

QJsonObject validRoot()
{
    mora_workspace_capsule::WorkspaceSettings settings;
    settings.workspace = QStringLiteral("DEV");
    settings.profile = QStringLiteral("dev-console");
    settings.wallpaper = QStringLiteral("midnight");
    settings.scale = QStringLiteral("125%");
    settings.highContrast = true;
    settings.reducedMotion = false;
    return mora_workspace_capsule::createDocument(settings).object();
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    using mora_workspace_capsule::WorkspaceSettings;

    WorkspaceSettings original;
    original.workspace = QStringLiteral("AUDIO");
    original.profile = QStringLiteral("studio");
    original.wallpaper = QStringLiteral("amber");
    original.scale = QStringLiteral("110%");
    original.highContrast = true;
    original.reducedMotion = true;

    const QByteArray encoded = mora_workspace_capsule::createDocument(original).toJson();
    WorkspaceSettings parsed;
    QString error;
    check(mora_workspace_capsule::parseDocument(encoded, &parsed, &error), "valid profile parses");
    check(parsed.workspace == original.workspace && parsed.profile == original.profile,
          "workspace and design profile round-trip");
    check(parsed.wallpaper == original.wallpaper && parsed.scale == original.scale,
          "appearance choices round-trip");
    check(parsed.highContrast == original.highContrast && parsed.reducedMotion == original.reducedMotion,
          "accessibility choices round-trip");

    QTemporaryDir temporary;
    check(temporary.isValid(), "temporary directory is available");
    const QString path = temporary.filePath(QStringLiteral("portable.mora-profile.json"));
    check(mora_workspace_capsule::saveFile(path, original, &error), "profile saves atomically");
    WorkspaceSettings loaded;
    check(mora_workspace_capsule::loadFile(path, &loaded, &error), "saved profile loads");
    check(loaded.profile == original.profile && loaded.workspace == original.workspace,
          "file round-trip preserves profile");

    QJsonObject invalid = validRoot();
    invalid.insert(QStringLiteral("schema"), QStringLiteral("unknown.schema"));
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "unknown schema is rejected");

    invalid = validRoot();
    invalid.insert(QStringLiteral("product"), QStringLiteral("OTHER"));
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "foreign product is rejected");

    invalid = validRoot();
    invalid.insert(QStringLiteral("version"), 1.5);
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "fractional schema version is rejected");

    invalid = validRoot();
    invalid.insert(QStringLiteral("extra"), QStringLiteral("unexpected"));
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "unknown root field is rejected");

    invalid = validRoot();
    QJsonObject payload = invalid.value(QStringLiteral("settings")).toObject();
    payload.insert(QStringLiteral("wallpaper"), QStringLiteral("execute"));
    invalid.insert(QStringLiteral("settings"), payload);
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "unknown wallpaper is rejected");

    invalid = validRoot();
    payload = invalid.value(QStringLiteral("settings")).toObject();
    payload.insert(QStringLiteral("high_contrast"), QStringLiteral("true"));
    invalid.insert(QStringLiteral("settings"), payload);
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "incorrect flag type is rejected");

    invalid = validRoot();
    payload = invalid.value(QStringLiteral("settings")).toObject();
    payload.insert(QStringLiteral("workspace"), QStringLiteral("../../outside"));
    invalid.insert(QStringLiteral("settings"), payload);
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "unknown workspace is rejected");

    invalid = validRoot();
    invalid.insert(QStringLiteral("created_at"), QStringLiteral("yesterday"));
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "invalid creation timestamp is rejected");

    invalid = validRoot();
    invalid.insert(QStringLiteral("created_at"), QStringLiteral("2026-12-26T00:00:00.000+03:00"));
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "non-UTC creation timestamp is rejected");

    invalid = validRoot();
    payload = invalid.value(QStringLiteral("settings")).toObject();
    payload.insert(QStringLiteral("profile"), QStringLiteral("../outside"));
    invalid.insert(QStringLiteral("settings"), payload);
    check(!mora_workspace_capsule::parseDocument(serialized(invalid), &parsed, &error),
          "unsafe design profile identifier is rejected");

    check(!mora_workspace_capsule::parseDocument(QByteArray(16 * 1024 + 1, ' '), &parsed, &error),
          "oversized profile is rejected before parsing");

    const QString oversizedPath = temporary.filePath(QStringLiteral("oversized.json"));
    QFile oversized(oversizedPath);
    check(oversized.open(QIODevice::WriteOnly), "oversized fixture can be written");
    check(oversized.write(QByteArray(16 * 1024 + 1, ' ')) == 16 * 1024 + 1,
          "oversized fixture is complete");
    oversized.close();
    check(!mora_workspace_capsule::loadFile(oversizedPath, &loaded, &error),
          "oversized file is rejected before read");

    QTextStream(stdout) << "Mora Workspace Capsule: all contract checks passed." << Qt::endl;
    return 0;
}
