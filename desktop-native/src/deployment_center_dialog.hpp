#pragma once

#include "deployment_center_model.hpp"

#include <QDialog>
#include <QPointer>
#include <QString>
#include <QStringList>

class QComboBox;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
class QPushButton;
class QProcess;
class QTabWidget;
class QWidget;

class DeploymentCenterDialog final : public QDialog {
    Q_OBJECT

public:
    explicit DeploymentCenterDialog(const QString &repositoryRoot, QWidget *parent = nullptr);

    static void open(const QString &repositoryRoot, QWidget *parent = nullptr);

private:
    QWidget *buildOverviewPage();
    QWidget *buildInstallerPage();
    QWidget *buildBootPage();
    QWidget *buildPackagesPage();

    void refreshOverview();
    void refreshBootInventory();
    void refreshPackageCatalog();
    void refreshInstalledPackages();
    void installPackageArchive();
    void verifySelectedPackage();
    void removeSelectedPackage();
    void runPackageManager(const QStringList &arguments, const QString &actionLabel);
    void updatePackageControls();
    QString findPackageManagerScript() const;
    void launchInstaller();
    void openInstallationGuide();
    void scheduleNextBoot();
    void updateBootControls();
    void showMessage(const QString &title, const QString &message, bool isError = false);

    QString repositoryRoot_;
    dak::deployment::BootInventory bootInventory_;
    QVector<dak::deployment::PackageInfo> packages_;
    QPointer<QProcess> bootProcess_;
    QPointer<QProcess> packageProcess_;
    QString packageStoreRoot_;
    QString packageManagerScript_;
    QString pythonInterpreter_;

    QLabel *runtimeLabel_ = nullptr;
    QLabel *bootloaderLabel_ = nullptr;
    QLabel *installerLabel_ = nullptr;
    QLabel *kernelBoundaryLabel_ = nullptr;
    QLabel *bootSummaryLabel_ = nullptr;
    QLabel *bootCurrentLabel_ = nullptr;
    QLabel *bootNextLabel_ = nullptr;
    QLabel *bootFeedbackLabel_ = nullptr;
    QComboBox *bootEntryCombo_ = nullptr;
    QPushButton *refreshBootButton_ = nullptr;
    QPushButton *scheduleBootButton_ = nullptr;
    QListWidget *packageList_ = nullptr;
    QPlainTextEdit *packageDetails_ = nullptr;
    QLabel *packageStatusLabel_ = nullptr;
    QLabel *packageStoreStatusLabel_ = nullptr;
    QLabel *packageStoreRootLabel_ = nullptr;
    QListWidget *installedPackageList_ = nullptr;
    QPushButton *installPackageButton_ = nullptr;
    QPushButton *refreshInstalledPackagesButton_ = nullptr;
    QPushButton *verifyPackageButton_ = nullptr;
    QPushButton *removePackageButton_ = nullptr;
    QLabel *installerStatusLabel_ = nullptr;
    QTabWidget *tabs_ = nullptr;
};
