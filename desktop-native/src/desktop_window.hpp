#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"

#include <dak/continuum_state.h>
#include <QMainWindow>
#include <QString>
#include <cstdint>

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QResizeEvent;
class QScrollArea;
class QSpacerItem;
class QWidget;

class DesktopWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit DesktopWindow(
        ApplicationCatalog catalog,
        dak_global_state_store *continuumStore,
        QWidget *parent = nullptr);

    bool shellContractSatisfied() const;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void buildUi();
    void rebuildGrid();
    void rebuildPinnedApps();
    void updateGridColumns();
    void refreshHostContext();
    void showLauncher(const QString &initialQuery = QString());
    void showQuickSettings();
    void showNotifications();
    void showSystemCenter();
    void setWorkspace(const QString &workspaceId);
    void updateGreeting();
    void openApplication(const QString &id);
    void launchProcess(const ApplicationInfo &application);
    void showProcessOutput(const ApplicationInfo &application, class QProcess *process);
    void showApplicationInfo(const ApplicationInfo &application);
    QString statusText(const ApplicationInfo &application) const;
    QString workspaceName() const;

    ApplicationCatalog catalog_;
    ApplicationLauncher launcher_;
    dak_global_state_store *continuumStore_ = nullptr;
    QString activeWorkspace_ = QStringLiteral("home");
    int gridColumns_ = 3;

    QComboBox *workspaceSelector_ = nullptr;
    QComboBox *categorySelector_ = nullptr;
    QLineEdit *search_ = nullptr;
    QComboBox *workspaceSelector_ = nullptr;
    QComboBox *category_ = nullptr;
    QGridLayout *grid_ = nullptr;
    QWidget *gridHost_ = nullptr;
    QScrollArea *gridScroll_ = nullptr;
    QLabel *emptyState_ = nullptr;
    QLabel *clock_ = nullptr;
    QLabel *date_ = nullptr;
    QLabel *status_ = nullptr;
    QLabel *continuumStatus_ = nullptr;
    QLabel *workspaceHeading_ = nullptr;
    QLabel *workspaceDescription_ = nullptr;
    QLabel *appCount_ = nullptr;
    QLabel *hostContext_ = nullptr;
    QLabel *clock_ = nullptr;
    QLabel *status_ = nullptr;
};
