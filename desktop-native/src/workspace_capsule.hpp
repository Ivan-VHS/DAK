#pragma once

#include <QByteArray>
#include <QJsonDocument>
#include <QString>

namespace mora_workspace_capsule {

constexpr qint64 kMaximumFileBytes = 16 * 1024;
constexpr int kSchemaVersion = 1;

struct WorkspaceSettings {
    QString workspace;
    QString profile;
    QString wallpaper;
    QString scale;
    bool highContrast = false;
    bool reducedMotion = true;
};

QJsonDocument createDocument(const WorkspaceSettings &settings);
bool parseDocument(const QByteArray &json, WorkspaceSettings *settings, QString *error = nullptr);
bool saveFile(const QString &path, const WorkspaceSettings &settings, QString *error = nullptr);
bool loadFile(const QString &path, WorkspaceSettings *settings, QString *error = nullptr);

} // namespace mora_workspace_capsule
