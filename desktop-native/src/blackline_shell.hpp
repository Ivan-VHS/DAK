#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"

#include <dak/continuum_state.h>
#include <QMainWindow>
#include <QResizeEvent>
#include <QString>

class QComboBox;
class QLineEdit;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QStackedWidget;
class QButtonGroup;
class QFrame;
class QProgressBar;
class QWidget;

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
    QWidget *buildHomePage();
    QWidget *buildApplicationsPage();
    QWidget *buildFilesPage();
    QWidget *buildTerminalPage();
    QWidget *buildSystemPage();
    QWidget *buildSettingsPage();
    QWidget *buildStorePage();
    QWidget *buildWorkspacesPage();
    QWidget *buildNotificationsPage();
    QWidget *buildControlPage();
    void rebuildApplicationCards();
    void navigateTo(int index);
    void applyProfile(const QString &profileId, bool persist = true);
    void refreshDynamicWallpaper();
    void refreshSystemFacts();
    void refreshNotifications();
    void postNotification(const QString &message);
    void runTerminalCommand();
    void openApplication(const QString &id);
    void launchProcess(const ApplicationInfo &application);
    QString systemStatusText() const;
    QString storageStatusText() const;

    ApplicationCatalog catalog_;
    ApplicationLauncher launcher_;
    dak_global_state_store *continuumStore_ = nullptr;
    QString activeProfileId_ = QStringLiteral("mora-home");
    QString activeWorkspace_ = QStringLiteral("DAK");
    QWidget *root_ = nullptr;
    QFrame *sidebar_ = nullptr;
    QFrame *dock_ = nullptr;
    int applicationColumns_ = 3;
    QStackedWidget *pages_ = nullptr;
    QButtonGroup *navigation_ = nullptr;
    QComboBox *profileSelector_ = nullptr;
    QLineEdit *applicationSearch_ = nullptr;
    QComboBox *applicationCategory_ = nullptr;
    QStackedWidget *applicationResults_ = nullptr;
    QListWidget *notificationList_ = nullptr;
    QPlainTextEdit *terminalOutput_ = nullptr;
    QLineEdit *terminalInput_ = nullptr;
    QLabel *clock_ = nullptr;
    QLabel *pageTitle_ = nullptr;
    QLabel *status_ = nullptr;
    QLabel *workspaceStatus_ = nullptr;
    QLabel *fileSelection_ = nullptr;
    QLabel *systemPulseSummary_ = nullptr;
    QLabel *systemPulseUpdated_ = nullptr;
    QLabel *sessionState_ = nullptr;
    QLabel *kernelState_ = nullptr;
    QLabel *applicationState_ = nullptr;
    QLabel *applicationInventory_ = nullptr;
    QLabel *continuumState_ = nullptr;
    QLabel *continuumValue_ = nullptr;
    QLabel *storageState_ = nullptr;
    QLabel *storageValue_ = nullptr;
    QLabel *networkState_ = nullptr;
    QLabel *computeState_ = nullptr;
    QLabel *securityState_ = nullptr;
    QProgressBar *storageProgress_ = nullptr;
};
