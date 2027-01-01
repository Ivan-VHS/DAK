#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"
#include "chrono_synapse_desktop.hpp"

#include <dak/continuum_state.h>
#include <QMainWindow>
#include <QString>
#include <cstdint>

class QAbstractButton;
class QButtonGroup;
class QComboBox;
class QCheckBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QResizeEvent;
class QVBoxLayout;
class QWidget;
class MoraInnovationHub;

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
    struct DesktopViewState {
        QString searchText;
        QString category;
        friend bool operator==(const DesktopViewState &, const DesktopViewState &) = default;
    };

    void buildUi();
    void openInnovationHub();
    void rebuildGrid();
    void showCommandPalette();
    void refreshContinuumContext();
    void applyLayoutProfile();
    void setWorkspace(const QString &workspaceId);
    void setFocusMode(bool enabled);
    void updateWorkspaceSummary(int visibleApplications);
    void resizeEvent(QResizeEvent *event) override;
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

    ApplicationCatalog catalog_;
    ApplicationLauncher launcher_;
    dak_global_state_store *continuumStore_ = nullptr;
    MoraInnovationHub *innovationHub_ = nullptr; // Owned by this QMainWindow.
    uint32_t gridColumns_ = 4u;
    uint32_t continuumGridColumns_ = 4u;
    uint32_t accessibilityScaleMilli_ = 1000u;
    QString activeWorkspace_ = QStringLiteral("home");
    bool focusMode_ = false;
    bool contextRailAvailable_ = false;
    QString layoutProfileLabel_ = QStringLiteral("WIDE");
    QString layoutLabel_ = QStringLiteral("DESKTOP");
    QVBoxLayout *rootLayout_ = nullptr;
    QWidget *workspaceBar_ = nullptr;
    QWidget *contextPanel_ = nullptr;
    QWidget *dockHost_ = nullptr;
    QButtonGroup *workspaceGroup_ = nullptr;
    QLabel *headline_ = nullptr;
    QLabel *subtitle_ = nullptr;
    QLabel *contextTitle_ = nullptr;
    QLabel *contextSummary_ = nullptr;
    QLabel *contextBody_ = nullptr;
    QPushButton *focusButton_ = nullptr;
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
    QPushButton *undoViewButton_ = nullptr;
    QPushButton *redoViewButton_ = nullptr;
    QPushButton *restoreViewButton_ = nullptr;
    DesktopViewState lastViewState_;
    std::vector<DesktopViewState> undoViewStates_;
    std::vector<DesktopViewState> redoViewStates_;
    std::optional<DesktopViewState> savedViewSnapshot_;
    bool applyingViewState_ = false;
    bool viewStateInitialized_ = false;
};
