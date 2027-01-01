#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"
#include "chrono_synapse_desktop.hpp"

#include <dak/continuum_state.h>
#include <QDateTime>
#include <cstdint>
#include <QMainWindow>
#include <QString>
#include <cstdint>

#include <optional>
#include <vector>

class QPushButton;

class QComboBox;
class QCheckBox;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QResizeEvent;
class QScrollArea;
class QWidget;
class QResizeEvent;

class DesktopWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit DesktopWindow(
        ApplicationCatalog catalog,
        dak_global_state_store *continuumStore,
        QWidget *parent = nullptr);

    void openControlCenter();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    struct DesktopViewState {
        QString searchText;
        QString category;
        friend bool operator==(const DesktopViewState &, const DesktopViewState &) = default;
    };

    void buildUi();
    void openInnovationHub();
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

    void showStartMenu();
    void showQuickSettings();
    void showNotifications();
    void showCalendar();
    void showSystemOverview();
    void switchWorkspace(int workspace);
    void arrangeManagedWindows(bool cascade);
    void minimizeManagedWindows();
    void restoreManagedWindows();
    void pushNotification(const QString &title, const QString &body);
    void persistNotifications();
    void placeAndShowPanel(QDialog *panel, QWidget *anchor, int durationMs);
    void animateWindowGeometry(QWidget *window, const QRect &target, int durationMs);
    void closePanel(QPointer<QDialog> &panel);
    void updateWorkspaceButtons();

    ApplicationCatalog catalog_;
    ApplicationLauncher launcher_;
    dak_global_state_store *continuumStore_ = nullptr;
    QString activeWorkspace_ = QStringLiteral("home");
    int gridColumns_ = 3;

    QComboBox *workspaceSelector_ = nullptr;
    QLineEdit *search_ = nullptr;
    QComboBox *category_ = nullptr;
    QComboBox *theme_ = nullptr;
    void applyTheme();
    QGridLayout *grid_ = nullptr;
    QGridLayout *pinnedGrid_ = nullptr;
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
