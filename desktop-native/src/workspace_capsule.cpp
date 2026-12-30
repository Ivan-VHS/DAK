#include "workspace_capsule.hpp"

#include <QDateTime>
#include <QFileDevice>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>

#include <cstddef>

namespace mora_workspace_capsule {
namespace {

bool fail(QString *error, const QString &message)
{
    if (error != nullptr) {
        *error = message;
    }
    return false;
}

bool containsOnlyKeys(const QJsonObject &object, const QSet<QString> &allowed)
{
    if (object.size() != allowed.size()) {
        return false;
    }
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (!allowed.contains(it.key())) {
            return false;
        }
    }
    return true;
}

bool isAllowedValue(const QString &value, const char *const *values, std::size_t count)
{
    for (std::size_t index = 0; index < count; ++index) {
        if (value == QLatin1String(values[index])) {
            return true;
        }
    }
    return false;
}

bool validProfileId(const QString &value)
{
    if (value.isEmpty() || value.size() > 48 || value.front() < QLatin1Char('a')
        || value.front() > QLatin1Char('z')) {
        return false;
    }
    for (const QChar character : value) {
        const bool letter = character >= QLatin1Char('a') && character <= QLatin1Char('z');
        const bool digit = character >= QLatin1Char('0') && character <= QLatin1Char('9');
        if (!letter && !digit && character != QLatin1Char('-')) {
            return false;
        }
    }
    return true;
}

bool validSettings(const WorkspaceSettings &settings)
{
    static const char *const workspaces[] = {"DAK", "DEV", "AUDIO", "GAMES"};
    static const char *const wallpapers[] = {"profile", "carbon", "midnight", "amber", "dynamic"};
    static const char *const scales[] = {"90%", "100%", "110%", "125%", "150%"};

    return isAllowedValue(settings.workspace, workspaces, sizeof(workspaces) / sizeof(workspaces[0]))
        && validProfileId(settings.profile)
        && isAllowedValue(settings.wallpaper, wallpapers, sizeof(wallpapers) / sizeof(wallpapers[0]))
        && isAllowedValue(settings.scale, scales, sizeof(scales) / sizeof(scales[0]));
}

bool validTimestamp(const QString &value)
{
    if (value.isEmpty() || value.size() > 40) {
        return false;
    }
    QDateTime parsed = QDateTime::fromString(value, Qt::ISODateWithMs);
    if (!parsed.isValid()) {
        parsed = QDateTime::fromString(value, Qt::ISODate);
    }
    return parsed.isValid() && parsed.timeSpec() != Qt::LocalTime && parsed.offsetFromUtc() == 0;
}

} // namespace

QJsonDocument createDocument(const WorkspaceSettings &settings)
{
    QJsonObject payload;
    payload.insert(QStringLiteral("workspace"), settings.workspace);
    payload.insert(QStringLiteral("profile"), settings.profile);
    payload.insert(QStringLiteral("wallpaper"), settings.wallpaper);
    payload.insert(QStringLiteral("scale"), settings.scale);
    payload.insert(QStringLiteral("high_contrast"), settings.highContrast);
    payload.insert(QStringLiteral("reduced_motion"), settings.reducedMotion);

    QJsonObject root;
    root.insert(QStringLiteral("schema"), QStringLiteral("dak.mora.workspace-capsule.v1"));
    root.insert(QStringLiteral("version"), kSchemaVersion);
    root.insert(QStringLiteral("product"), QStringLiteral("DAK"));
    root.insert(QStringLiteral("created_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    root.insert(QStringLiteral("settings"), payload);
    return QJsonDocument(root);
}

bool parseDocument(const QByteArray &json, WorkspaceSettings *settings, QString *error)
{
    if (settings == nullptr) {
        return fail(error, QStringLiteral("Не задан получатель профиля."));
    }
    if (json.isEmpty() || json.size() > kMaximumFileBytes) {
        return fail(error, QStringLiteral("Файл профиля пуст или превышает лимит 16 КиБ."));
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return fail(error, QStringLiteral("Некорректный JSON профиля: %1").arg(parseError.errorString()));
    }

    const QJsonObject root = document.object();
    const QSet<QString> rootKeys = {
        QStringLiteral("schema"), QStringLiteral("version"), QStringLiteral("product"),
        QStringLiteral("created_at"), QStringLiteral("settings")
    };
    if (!containsOnlyKeys(root, rootKeys)) {
        return fail(error, QStringLiteral("Профиль содержит неизвестные или отсутствующие поля."));
    }
    if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.mora.workspace-capsule.v1")
        || !root.value(QStringLiteral("version")).isDouble()
        || root.value(QStringLiteral("version")).toDouble(-1.0) != static_cast<double>(kSchemaVersion)
        || root.value(QStringLiteral("product")).toString() != QStringLiteral("DAK")) {
        return fail(error, QStringLiteral("Неподдерживаемая схема или продукт профиля."));
    }
    if (!root.value(QStringLiteral("created_at")).isString()
        || !validTimestamp(root.value(QStringLiteral("created_at")).toString())) {
        return fail(error, QStringLiteral("В профиле отсутствует корректная временная метка UTC."));
    }
    if (!root.value(QStringLiteral("settings")).isObject()) {
        return fail(error, QStringLiteral("Раздел settings должен быть JSON-объектом."));
    }

    const QJsonObject payload = root.value(QStringLiteral("settings")).toObject();
    const QSet<QString> settingKeys = {
        QStringLiteral("workspace"), QStringLiteral("profile"), QStringLiteral("wallpaper"),
        QStringLiteral("scale"), QStringLiteral("high_contrast"), QStringLiteral("reduced_motion")
    };
    if (!containsOnlyKeys(payload, settingKeys)) {
        return fail(error, QStringLiteral("Набор настроек профиля не соответствует схеме."));
    }
    for (const QString &key : {QStringLiteral("workspace"), QStringLiteral("profile"),
             QStringLiteral("wallpaper"), QStringLiteral("scale")}) {
        if (!payload.value(key).isString()) {
            return fail(error, QStringLiteral("Поле %1 должно быть строкой.").arg(key));
        }
    }
    if (!payload.value(QStringLiteral("high_contrast")).isBool()
        || !payload.value(QStringLiteral("reduced_motion")).isBool()) {
        return fail(error, QStringLiteral("Флаги доступности должны иметь логический тип."));
    }

    WorkspaceSettings parsed;
    parsed.workspace = payload.value(QStringLiteral("workspace")).toString();
    parsed.profile = payload.value(QStringLiteral("profile")).toString();
    parsed.wallpaper = payload.value(QStringLiteral("wallpaper")).toString();
    parsed.scale = payload.value(QStringLiteral("scale")).toString();
    parsed.highContrast = payload.value(QStringLiteral("high_contrast")).toBool();
    parsed.reducedMotion = payload.value(QStringLiteral("reduced_motion")).toBool();
    if (!validSettings(parsed)) {
        return fail(error, QStringLiteral("Профиль содержит неподдерживаемое рабочее пространство, тему или масштаб."));
    }

    *settings = parsed;
    if (error != nullptr) {
        error->clear();
    }
    return true;
}

bool saveFile(const QString &path, const WorkspaceSettings &settings, QString *error)
{
    if (path.trimmed().isEmpty() || !validSettings(settings)) {
        return fail(error, QStringLiteral("Путь или параметры профиля недопустимы."));
    }
    const QByteArray json = createDocument(settings).toJson(QJsonDocument::Indented);
    if (json.isEmpty() || json.size() > kMaximumFileBytes) {
        return fail(error, QStringLiteral("Размер сформированного профиля превышает лимит."));
    }

    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        return fail(error, QStringLiteral("Не удалось открыть файл для атомарной записи: %1").arg(file.errorString()));
    }
    if (file.write(json) != json.size()) {
        file.cancelWriting();
        return fail(error, QStringLiteral("Не удалось полностью записать профиль: %1").arg(file.errorString()));
    }
    if (!file.commit()) {
        return fail(error, QStringLiteral("Не удалось завершить атомарную запись: %1").arg(file.errorString()));
    }
    if (error != nullptr) {
        error->clear();
    }
    return true;
}

bool loadFile(const QString &path, WorkspaceSettings *settings, QString *error)
{
    if (path.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("Не задан путь к файлу профиля."));
    }
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile() || info.size() <= 0 || info.size() > kMaximumFileBytes) {
        return fail(error, QStringLiteral("Файл профиля отсутствует, пуст или превышает лимит 16 КиБ."));
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return fail(error, QStringLiteral("Не удалось прочитать профиль: %1").arg(file.errorString()));
    }
    const QByteArray contents = file.read(kMaximumFileBytes + 1);
    if (file.error() != QFileDevice::NoError || contents.size() > kMaximumFileBytes) {
        return fail(error, QStringLiteral("Не удалось безопасно прочитать профиль."));
    }
    return parseDocument(contents, settings, error);
}

} // namespace mora_workspace_capsule
