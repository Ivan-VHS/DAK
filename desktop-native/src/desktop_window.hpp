#pragma once

#include "application_catalog.hpp"
#include "application_launcher.hpp"
#include "chrono_synapse_desktop.hpp"

#include <dak/continuum_state.h>
#include <QMainWindow>
#include <QProcess>

#include <optional>
#include <vector>

class QPushButton;

class QComboBox;
class QCheckBox;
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

private:
    struct DesktopViewState {
        QString searchText;
        QString category;
        friend bool operator==(const DesktopViewState &, const DesktopViewState &) = default;
    };

    void buildUi();
    void rebuildGrid();
    void showCommandPalette();
    void refreshContinuumContext();
    void openApplication(const QString &id);
    void launchProcess(const ApplicationInfo &application);
    void showProcessOutput(const ApplicationInfo &application, QProcess *process);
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
    uint32_t gridColumns_ = 4u;
    QString layoutLabel_ = QStringLiteral("DESKTOP");
    QString accentColor_ = QStringLiteral("#ffd400");
    QLineEdit *search_ = nullptr;
    QComboBox *category_ = nullptr;
    QComboBox *theme_ = nullptr;
    void applyTheme();
    QGridLayout *grid_ = nullptr;
    QWidget *gridHost_ = nullptr;
    QLabel *clock_ = nullptr;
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
