#pragma once
#include <QList>
#include <QString>

struct MoraWorkspaceProfile {
    QString id;
    QString name;
    QString description;
    QString appearanceProfileId;
    bool builtIn = false;
};

class MoraWorkspaceStore final {
public:
    static constexpr int MaxCustomWorkspaces = 12;
    static constexpr int MaxNameLength = 40;
    static constexpr int MaxDescriptionLength = 180;

    explicit MoraWorkspaceStore(QString storagePath = QString());
    bool load(QString *warning = nullptr);
    const QList<MoraWorkspaceProfile> &workspaces() const;
    MoraWorkspaceProfile activeWorkspace() const;
    bool hasSavedState() const;
    bool activate(const QString &id, QString *error = nullptr);
    bool create(const QString &name, const QString &description, const QString &profile,
                QString *createdId = nullptr, QString *error = nullptr);
    bool updateCustom(const QString &id, const QString &name, const QString &description,
                      const QString &profile, QString *error = nullptr);
    bool remove(const QString &id, QString *error = nullptr);

private:
    QList<MoraWorkspaceProfile> builtIns() const;
    bool save(QString *error = nullptr);
    bool containsId(const QString &id) const;
    bool duplicateName(const QString &name, const QString &exceptId = QString()) const;
    bool writable(QString *error) const;

    QString path_;
    QList<MoraWorkspaceProfile> workspaces_;
    QString activeId_ = QStringLiteral("dak");
    bool saved_ = false;
    bool healthy_ = true;
};
