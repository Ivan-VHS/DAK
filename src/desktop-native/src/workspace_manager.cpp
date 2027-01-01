#include "workspace_manager.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QUuid>
#include <utility>

namespace {
constexpr auto kSchema = "mora.workspace-store.v1";
constexpr qint64 kMaximumStoreBytes = 64 * 1024;
const QStringList kProfiles = {
    QStringLiteral("mora-home"), QStringLiteral("nxe-noir"), QStringLiteral("vhs-signal"),
    QStringLiteral("cinematic"), QStringLiteral("tech-grid"), QStringLiteral("minimal-mono"),
    QStringLiteral("studio"), QStringLiteral("illidia-gaming"), QStringLiteral("dev-console"),
    QStringLiteral("control-center")
};
void fail(QString *error, const QString &message) {
    if (error != nullptr) *error = message;
}
bool normalize(const QString &source, int limit, bool name, QString *target, QString *error) {
    const QString value = source.simplified();
    if ((name && value.isEmpty()) || value.size() > limit) {
        fail(error, name ? QStringLiteral("Название обязательно и не должно превышать 40 символов.")
                         : QStringLiteral("Описание не должно превышать 180 символов."));
        return false;
    }
    for (const QChar c : value) {
        if (c.isControl() || (name && (c == QLatin1Char('/') || c == QLatin1Char('\\')))) {
            fail(error, QStringLiteral("Поле содержит недопустимый символ."));
            return false;
        }
    }
    if (target != nullptr) *target = value;
    return true;
}
bool validFields(const QString &rawName, const QString &rawDescription, const QString &profile,
                 QString *name, QString *description, QString *error) {
    if (!normalize(rawName, MoraWorkspaceStore::MaxNameLength, true, name, error)) return false;
    if (!normalize(rawDescription, MoraWorkspaceStore::MaxDescriptionLength, false, description, error)) return false;
    if (!kProfiles.contains(profile, Qt::CaseSensitive)) {
        fail(error, QStringLiteral("Неизвестный профиль оформления."));
        return false;
    }
    return true;
}
}

MoraWorkspaceStore::MoraWorkspaceStore(QString storagePath) : path_(std::move(storagePath)) {
    if (path_.isEmpty()) {
        QString base = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        if (base.isEmpty()) base = QDir::home().filePath(QStringLiteral(".config/DAK"));
        path_ = QDir(base).filePath(QStringLiteral("mora/workspaces.v1.json"));
    }
    workspaces_ = builtIns();
}

QList<MoraWorkspaceProfile> MoraWorkspaceStore::builtIns() const {
    return {
        {QStringLiteral("dak"), QStringLiteral("DAK"), QStringLiteral("Система, файлы и повседневные инструменты."), QStringLiteral("mora-home"), true},
        {QStringLiteral("dev"), QStringLiteral("DEV"), QStringLiteral("Разработка, репозитории и диагностика."), QStringLiteral("dev-console"), true},
        {QStringLiteral("audio"), QStringLiteral("AUDIO"), QStringLiteral("Творческая среда и аудио-инструменты."), QStringLiteral("studio"), true},
        {QStringLiteral("games"), QStringLiteral("GAMES"), QStringLiteral("Игровая библиотека и игровая подготовка."), QStringLiteral("illidia-gaming"), true}
    };
}

bool MoraWorkspaceStore::load(QString *warning) {
    if (warning != nullptr) warning->clear();
    workspaces_ = builtIns();
    activeId_ = QStringLiteral("dak");
    saved_ = QFileInfo::exists(path_);
    healthy_ = true;
    if (!saved_) return true;

    const auto damaged = [this, warning](const QString &message) {
        workspaces_ = builtIns();
        activeId_ = QStringLiteral("dak");
        healthy_ = false;
        fail(warning, message);
        return false;
    };
    QFile file(path_);
    if (!file.open(QIODevice::ReadOnly))
        return damaged(QStringLiteral("Не удалось прочитать хранилище: %1").arg(file.errorString()));
    if (file.size() < 0 || file.size() > kMaximumStoreBytes)
        return damaged(QStringLiteral("Файл рабочих пространств превышает лимит 64 КиБ."));
    const QByteArray bytes = file.readAll();
    file.close();

    QJsonParseError parse;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parse);
    if (parse.error != QJsonParseError::NoError || !doc.isObject())
        return damaged(QStringLiteral("Файл пространств повреждён: %1").arg(parse.errorString()));
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("schema")).toString() != QString::fromLatin1(kSchema)
        || root.value(QStringLiteral("version")).toInt(-1) != 1
        || !root.value(QStringLiteral("custom_workspaces")).isArray())
        return damaged(QStringLiteral("Неподдерживаемая версия хранилища Mora Spaces."));

    const QJsonArray custom = root.value(QStringLiteral("custom_workspaces")).toArray();
    if (custom.size() > MaxCustomWorkspaces)
        return damaged(QStringLiteral("В хранилище превышен лимит пользовательских пространств."));

    const QRegularExpression idPattern(QStringLiteral("^custom-[a-f0-9]{16}$"));
    for (const QJsonValue &entry : custom) {
        if (!entry.isObject()) return damaged(QStringLiteral("Неверная запись в списке пространств."));
        const QJsonObject object = entry.toObject();
        MoraWorkspaceProfile item;
        item.id = object.value(QStringLiteral("id")).toString();
        item.builtIn = false;
        QString name;
        QString description;
        QString fieldError;
        if (!idPattern.match(item.id).hasMatch()
            || !validFields(object.value(QStringLiteral("name")).toString(),
                            object.value(QStringLiteral("description")).toString(),
                            object.value(QStringLiteral("appearance_profile")).toString(),
                            &name, &description, &fieldError))
            return damaged(fieldError.isEmpty() ? QStringLiteral("Неверный идентификатор пространства.") : fieldError);
        if (containsId(item.id) || duplicateName(name))
            return damaged(QStringLiteral("Найден повторяющийся идентификатор или название пространства."));
        item.name = name;
        item.description = description;
        item.appearanceProfileId = object.value(QStringLiteral("appearance_profile")).toString();
        workspaces_.append(item);
    }
    const QString active = root.value(QStringLiteral("active_workspace_id")).toString();
    if (!active.isEmpty() && !containsId(active))
        return damaged(QStringLiteral("Активное пространство не найдено в сохранённом списке."));
    activeId_ = active.isEmpty() ? QStringLiteral("dak") : active;
    return true;
}

const QList<MoraWorkspaceProfile> &MoraWorkspaceStore::workspaces() const { return workspaces_; }
MoraWorkspaceProfile MoraWorkspaceStore::activeWorkspace() const {
    for (const auto &item : workspaces_) if (item.id == activeId_) return item;
    return workspaces_.isEmpty() ? MoraWorkspaceProfile{} : workspaces_.first();
}
bool MoraWorkspaceStore::hasSavedState() const { return saved_; }

bool MoraWorkspaceStore::containsId(const QString &id) const {
    for (const auto &item : workspaces_) if (item.id == id) return true;
    return false;
}
bool MoraWorkspaceStore::duplicateName(const QString &name, const QString &exceptId) const {
    for (const auto &item : workspaces_)
        if (item.id != exceptId && item.name.toCaseFolded() == name.toCaseFolded()) return true;
    return false;
}
bool MoraWorkspaceStore::writable(QString *error) const {
    if (healthy_) return true;
    fail(error, QStringLiteral("Хранилище повреждено; изменения заблокированы, исходный файл сохранён."));
    return false;
}

bool MoraWorkspaceStore::save(QString *error) {
    if (!writable(error)) return false;
    QJsonArray custom;
    for (const auto &item : workspaces_) {
        if (item.builtIn) continue;
        custom.append(QJsonObject{
            {QStringLiteral("id"), item.id},
            {QStringLiteral("name"), item.name},
            {QStringLiteral("description"), item.description},
            {QStringLiteral("appearance_profile"), item.appearanceProfileId}
        });
    }
    const QJsonObject root{
        {QStringLiteral("schema"), QString::fromLatin1(kSchema)},
        {QStringLiteral("version"), 1},
        {QStringLiteral("active_workspace_id"), activeId_},
        {QStringLiteral("custom_workspaces"), custom}
    };
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (!QDir().mkpath(QFileInfo(path_).absolutePath())) {
        fail(error, QStringLiteral("Не удалось создать каталог хранилища."));
        return false;
    }
    QSaveFile file(path_);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != static_cast<qint64>(bytes.size()) || !file.commit()) {
        const QString reason = file.errorString();
        file.cancelWriting();
        fail(error, QStringLiteral("Атомарное сохранение не удалось: %1").arg(reason));
        return false;
    }
    saved_ = true;
    return true;
}

bool MoraWorkspaceStore::activate(const QString &id, QString *error) {
    if (!containsId(id)) { fail(error, QStringLiteral("Рабочее пространство не найдено.")); return false; }
    if (id == activeId_) return true;
    const QString previous = activeId_;
    activeId_ = id;
    if (!save(error)) { activeId_ = previous; return false; }
    return true;
}

bool MoraWorkspaceStore::create(const QString &rawName, const QString &rawDescription, const QString &profile,
                                QString *createdId, QString *error) {
    if (createdId != nullptr) createdId->clear();
    if (!writable(error)) return false;
    QString name, description;
    if (!validFields(rawName, rawDescription, profile, &name, &description, error)) return false;
    if (duplicateName(name)) { fail(error, QStringLiteral("Пространство с таким названием уже существует.")); return false; }
    int customCount = 0;
    for (const auto &item : workspaces_) if (!item.builtIn) ++customCount;
    if (customCount >= MaxCustomWorkspaces) { fail(error, QStringLiteral("Достигнут лимит в 12 пользовательских пространств.")); return false; }

    MoraWorkspaceProfile item;
    item.id = QStringLiteral("custom-") + QUuid::createUuid().toString(QUuid::WithoutBraces).remove(QLatin1Char('-')).left(16);
    item.name = name;
    item.description = description;
    item.appearanceProfileId = profile;
    workspaces_.append(item);
    if (!save(error)) { workspaces_.removeLast(); return false; }
    if (createdId != nullptr) *createdId = item.id;
    return true;
}

bool MoraWorkspaceStore::updateCustom(const QString &id, const QString &rawName, const QString &rawDescription,
                                      const QString &profile, QString *error) {
    if (!writable(error)) return false;
    int index = -1;
    for (int i = 0; i < workspaces_.size(); ++i) {
        if (workspaces_.at(i).id != id) continue;
        if (workspaces_.at(i).builtIn) { fail(error, QStringLiteral("Встроенные пространства защищены.")); return false; }
        index = i;
        break;
    }
    if (index < 0) { fail(error, QStringLiteral("Пользовательское пространство не найдено.")); return false; }
    QString name, description;
    if (!validFields(rawName, rawDescription, profile, &name, &description, error)) return false;
    if (duplicateName(name, id)) { fail(error, QStringLiteral("Пространство с таким названием уже существует.")); return false; }
    const MoraWorkspaceProfile previous = workspaces_.at(index);
    workspaces_[index].name = name;
    workspaces_[index].description = description;
    workspaces_[index].appearanceProfileId = profile;
    if (!save(error)) { workspaces_[index] = previous; return false; }
    return true;
}

bool MoraWorkspaceStore::remove(const QString &id, QString *error) {
    if (!writable(error)) return false;
    int index = -1;
    for (int i = 0; i < workspaces_.size(); ++i) {
        if (workspaces_.at(i).id != id) continue;
        if (workspaces_.at(i).builtIn) { fail(error, QStringLiteral("Встроенные пространства нельзя удалить.")); return false; }
        index = i;
        break;
    }
    if (index < 0) { fail(error, QStringLiteral("Пользовательское пространство не найдено.")); return false; }
    const auto previousItems = workspaces_;
    const QString previousActive = activeId_;
    workspaces_.removeAt(index);
    if (activeId_ == id) activeId_ = QStringLiteral("dak");
    if (!save(error)) { workspaces_ = previousItems; activeId_ = previousActive; return false; }
    return true;
}
