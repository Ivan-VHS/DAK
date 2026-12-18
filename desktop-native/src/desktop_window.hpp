#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"

#include <dak/continuum_state.h>
#include <QMainWindow>
#include <QProcess>

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QWidget;

class DesktopWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit DesktopWindow(
        ApplicationCatalog catalog,
        dak_global_state_store *continuumStore,
        QWidget *parent = nullptr);

    bool shellContractSatisfied() const;

private:
    void buildUi();
    void rebuildPinnedApps();
    void refreshContinuumContext();
    void showLauncher(const QString &initialQuery = QString());
    void showQuickSettings();
    void showNotifications();
    void setWorkspace(const QString &workspaceId);
    void updateGreeting();
    void openApplication(const QString &id);
    void launchProcess(const ApplicationInfo &application);
    void showProcessOutput(const ApplicationInfo &application, QProcess *process);
    void showApplicationInfo(const ApplicationInfo &application);
    QString statusText(const ApplicationInfo &application) const;
    QString workspaceName() const;

    ApplicationCatalog catalog_;
    ApplicationLauncher launcher_;
    dak_global_state_store *continuumStore_ = nullptr;
    QString activeWorkspace_ = QStringLiteral("home");

    QGridLayout *pinnedGrid_ = nullptr;
    QComboBox *workspaceSelector_ = nullptr;
    QLabel *clock_ = nullptr;
    QLabel *status_ = nullptr;
    QLabel *continuumStatus_ = nullptr;
    QLabel *workspaceHeading_ = nullptr;
};
