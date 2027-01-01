#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"
#include "chrono_synapse_desktop.hpp"

#include <dak/continuum_state.h>
#include <QMainWindow>
#include <QString>
#include <cstdint>

#include <optional>
#include <vector>

class QPushButton;

class QComboBox;
class QCheckBox;
class QGridLayout;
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
    QString layoutLabel_ = QStringLiteral("DESKTOP");
    QLineEdit *search_ = nullptr;
    QComboBox *category_ = nullptr;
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
