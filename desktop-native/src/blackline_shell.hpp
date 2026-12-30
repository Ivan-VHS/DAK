#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"
#include "workspace_manager.hpp"

#include <dak/continuum_state.h>
#include <QHash>
#include <QMainWindow>
#include <QPointer>
#include <QResizeEvent>
#include <QString>

class QComboBox;
class QCheckBox;
class QPushButton;
class QSystemTrayIcon;
class QLineEdit;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QStackedWidget;
class QButtonGroup;
class QFrame;
class SystemAtlasWidget;
class QWidget;
class QShortcut;

class BlacklineShellWindow final : public QMainWindow {
public:
    explicit BlacklineShellWindow(
        ApplicationCatalog catalog,
        dak_global_state_store *continuumStore,
        QWidget *parent = nullptr);

    bool shellContractSatisfied() const;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void buildUi();
    QVector<CommandPaletteEntry> buildCommandPaletteEntries();
    void openCommandPalette();
    QWidget *buildHomePage();
    QWidget *buildApplicationsPage();
    QWidget *buildFilesPage();
    QWidget *buildTerminalPage();
    QWidget *buildSystemPage();
    QWidget *buildSettingsPage();
    QWidget *buildStorePage();
    QWidget *buildWorkspacesPage();
    QWidget *buildNotificationsPage();
    void refreshWorkspacesPage();
    void activateWorkspace(const QString &workspaceId);
    void createWorkspace();
    void editWorkspace(const QString &workspaceId);
    void removeWorkspace(const QString &workspaceId);
    void cycleWorkspace(int direction);
    QWidget *buildControlPage();
    QWidget *buildSystemAtlasPage();
    void rebuildApplicationCards();
    void navigateTo(int index);
    void applyProfile(const QString &profileId, bool persist = true);
    void refreshDynamicWallpaper();
    void refreshSystemFacts();
    void refreshNotifications();
    void refreshActivity();
    void trackProcess(const ApplicationInfo &application, QProcess *process);
    void requestStopActivity(quint64 activityId);
    void postNotification(const QString &message);
    void openCommandPalette();
    void runTerminalCommand();
    void openCommandPalette();
    void openApplication(const QString &id);
    void launchProcess(const ApplicationInfo &application);
    QString systemStatusText() const;
    QString storageStatusText() const;

    ApplicationCatalog catalog_;
    ApplicationLauncher launcher_;
    QVector<CommandPaletteEntry> commandEntries_;
    dak_global_state_store *continuumStore_ = nullptr;
    MoraWorkspaceStore workspaceStore_;
    QString workspaceStoreWarning_;
    QString activeProfileId_ = QStringLiteral("mora-home");
    QString activeWorkspace_ = QStringLiteral("DAK");
    QWidget *root_ = nullptr;
    QFrame *sidebar_ = nullptr;
    QFrame *dock_ = nullptr;
    int applicationColumns_ = 3;
    QStackedWidget *pages_ = nullptr;
    QShortcut *commandPaletteShortcut_ = nullptr;
    QButtonGroup *navigation_ = nullptr;
    QComboBox *profileSelector_ = nullptr;
    QPushButton *quickPanelButton_ = nullptr;
    QLineEdit *applicationSearch_ = nullptr;
    QComboBox *applicationCategory_ = nullptr;
    QStackedWidget *applicationResults_ = nullptr;
    QListWidget *notificationList_ = nullptr;
    QGridLayout *workspaceGrid_ = nullptr;
    QLabel *workspaceSummary_ = nullptr;
    QLabel *workspaceStoreNotice_ = nullptr;
    QPlainTextEdit *terminalOutput_ = nullptr;
    QLineEdit *terminalInput_ = nullptr;
    SystemAtlasWidget *systemAtlas_ = nullptr;
    QLabel *clock_ = nullptr;
    QLabel *pageTitle_ = nullptr;
    MoraPulseButton *pulseButton_ = nullptr;
    QLabel *workspaceStatus_ = nullptr;
    QLabel *activityBadge_ = nullptr;
    QLabel *homeActivitySummary_ = nullptr;
    QLabel *activitySummary_ = nullptr;
    QLabel *fileSelection_ = nullptr;
    LiveActivityModel activityModel_;
    QHash<quint64, QPointer<QProcess>> activityProcesses_;
};
