#pragma once

#include <QHash>
#include <QString>
#include <QStringList>

struct ReaperPolicyDecision {
    bool available = false;
    bool allowed = false;
    QString decision;
    QString message;
};

// Transitional bridge: Reaper owns policy; Qt owns host rendering and native OS calls.
// This bridge runs the trusted Reaper reference runtime with one fixed policy entry.
// It never executes command text or executable paths supplied by a user.
class ReaperPolicyBridge final {
public:
    explicit ReaperPolicyBridge(QString repositoryRoot = {});

    bool runtimeAvailable(QString* detail = nullptr);
    ReaperPolicyDecision authorizePage(const QString& page);
    ReaperPolicyDecision authorizeSessionAction(
        const QString& page,
        const QString& action,
        bool confirmed);
    ReaperPolicyDecision authorizeAppPanel(const QString& appId);
    ReaperPolicyDecision authorizeSystemSection(const QString& sectionId);
    ReaperPolicyDecision authorizeWorkbenchPanel(const QString& workbenchId);
    ReaperPolicyDecision authorizeWorkbenchLaunch(
        const QString& workbenchId,
        bool confirmed);

private:
    QString repositoryRoot_;
    QString reaperRoot_;
    QString policyFile_;
    QString python_;
    QStringList pythonPrefix_;
    QString configurationError_;
    bool attemptedConfiguration_ = false;
    QHash<QString, ReaperPolicyDecision> cache_;

    bool configure();
    ReaperPolicyDecision invoke(const QStringList& arguments);
};
