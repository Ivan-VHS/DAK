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
class QToolButton;
class QWidget;
class MoraInnovationHub;

class DesktopWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit DesktopWindow(
        ApplicationCatalog catalog,
        dak_global_state_store *continuumStore,
        QWidget *parent = nullptr);

    void openControlCenter();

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
    void openInnovationHub();
    void rebuildGrid();
    void showCommandPalette();
    void refreshContinuumContext();
    void refreshClock();
    void refreshManagedWindows();
    void openApplication(const QString &id);
    void launchProcess(const ApplicationInfo &application);
    void showProcessOutput(const ApplicationInfo &application, class QProcess *process);
    void showApplicationInfo(const ApplicationInfo &application);
    QString statusText(const ApplicationInfo &application) const;
    DesktopViewState currentViewState() const;
    void commitViewState();
    void applyViewState(const DesktopViewState &state);
    void undoViewChange();
    void redoViewChange();
    void saveViewSnapshot();
    void restoreViewSnapshot();
    void previewIntent();
    void showPrivacyDeclarations();
    void refreshViewActions();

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
    MoraInnovationHub *innovationHub_ = nullptr; // Owned by this QMainWindow.
    uint32_t gridColumns_ = 4u;
    QString layoutLabel_ = QStringLiteral("DESKTOP");
    int currentWorkspace_ = 0;
    bool reducedMotion_ = false;
    bool ecoVisuals_ = false;
    dak_desktop_scene_metrics_v1 sceneMetrics_{};

    QWidget *desktopGridHost_ = nullptr;
    QGridLayout *desktopGrid_ = nullptr;
    QHBoxLayout *taskLayout_ = nullptr;
    QLabel *clock_ = nullptr;
    QLabel *date_ = nullptr;
    QLabel *status_ = nullptr;
    QLabel *continuumStatus_ = nullptr;
    QToolButton *startButton_ = nullptr;
    QToolButton *notificationButton_ = nullptr;
    QFrame *topBar_ = nullptr;
    QFrame *dock_ = nullptr;
    QToolButton *workspaceButtons_[4] = {nullptr, nullptr, nullptr, nullptr};

    QVector<ManagedWindow> managedWindows_;
    QVector<ShellNotification> notifications_;
    QPointer<QDialog> startPanel_;
    QPointer<QDialog> quickPanel_;
    QPointer<QDialog> notificationPanel_;
    QPointer<QDialog> calendarPanel_;
};
