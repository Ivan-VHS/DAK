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
class QResizeEvent;
class QScrollArea;
class QWidget;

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
    void buildUi();
    void rebuildGrid();
    void updateGridColumns();
    void refreshContinuumContext();
    void openApplication(const QString &id);
    void launchProcess(const ApplicationInfo &application);
    void showProcessOutput(const ApplicationInfo &application, QProcess *process);
    void showApplicationInfo(const ApplicationInfo &application);
    QString statusText(const ApplicationInfo &application) const;

    ApplicationCatalog catalog_;
    ApplicationLauncher launcher_;
    dak_global_state_store *continuumStore_ = nullptr;
    uint32_t gridColumns_ = 4u;
    uint32_t gridPolicyColumns_ = 4u;
    QString layoutLabel_ = QStringLiteral("DESKTOP");
    QLineEdit *search_ = nullptr;
    QComboBox *category_ = nullptr;
    QGridLayout *grid_ = nullptr;
    QWidget *gridHost_ = nullptr;
    QScrollArea *gridScroll_ = nullptr;
    QLabel *emptyState_ = nullptr;
    QLabel *clock_ = nullptr;
    QLabel *status_ = nullptr;
    QLabel *continuumStatus_ = nullptr;
};
