#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"
#include "desktop_scene.h"

#include <dak/continuum_state.h>
#include <QDateTime>
#include <cstdint>
#include <QMainWindow>
#include <QPointer>
#include <QProcess>
#include <QRect>
#include <QSettings>
#include <QVector>

class QCheckBox;
class QComboBox;
class QDialog;
class QFrame;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QResizeEvent;
class QScrollArea;
class QSpacerItem;
class QWidget;
class MoraInnovationHub;

class DesktopWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit DesktopWindow(
        ApplicationCatalog catalog,
        dak_global_state_store *continuumStore,
        QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    struct ShellNotification {
        QString title;
        QString body;
        QDateTime createdAt;
        bool read = false;
    };

    struct ManagedWindow {
        QPointer<QWidget> window;
        QPointer<QToolButton> taskButton;
    };

    void buildUi();
    void rebuildGrid();
    void updateGridColumns();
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
    uint32_t gridColumns_ = 4u;
    uint32_t gridPolicyColumns_ = 4u;
    QString layoutLabel_ = QStringLiteral("DESKTOP");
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
};
