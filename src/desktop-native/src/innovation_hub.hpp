#pragma once

#include <QDialog>
#include <QString>
#include <dak/continuum_state.h>
#include <QElapsedTimer>
#include <QTimer>

class QComboBox;
class QLabel;
class QListWidget;
class QSpinBox;
class QDoubleSpinBox;
class QCheckBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QProcess;
class QCloseEvent;
class SwarmPeerService;

class MoraInnovationHub final : public QDialog {
    Q_OBJECT
public:
    explicit MoraInnovationHub(QWidget *parent = nullptr, dak_global_state_store *continuumStore = nullptr, QString dakRoot = {});
    ~MoraInnovationHub() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildUi();
    void applySleepProfile(int index);
    void applyChameleonProfile(int index);
    void refreshChronoList();
    void addChronoCheckpoint();
    void restoreChronoCheckpoint();
    void removeChronoCheckpoint();
    void previewWindowLayout();
    void requestCompositorAi(bool learnFromSelection);
    void updateFocusClock();
    void startFocusClock();
    void pauseFocusClock();
    void resetFocusClock();
    void validateSpatialScene();
    void refreshSpatialEndpoints();
    void playSpatialPreview();
    void validateSandboxEnvelope();
    void chooseSandboxWorkspace();
    void chooseSandboxProgram();
    void runSandboxProcess();
    void stopSandboxProcess();
    void previewKineticGesture();
    void copyContextEnvelope();
    void exportOfflineHandoff();
    void browseSwarmCertificate();
    void browseSwarmPrivateKey();
    void browseSwarmPeerCertificate();
    void toggleSwarmListener();
    void sendSwarmHandoff();

    QListWidget *chronoList_ = nullptr;
    QLabel *chronoStatus_ = nullptr;
    QLabel *layoutStatus_ = nullptr;
    QComboBox *aiLayout_ = nullptr;
    QLabel *aiStatus_ = nullptr;
    QLabel *focusClockLabel_ = nullptr;
    QLabel *attentionStatus_ = nullptr;
    QLabel *spatialStatus_ = nullptr;
    QComboBox *audioEndpoint_ = nullptr;
    QDoubleSpinBox *spatialX_ = nullptr;
    QDoubleSpinBox *spatialY_ = nullptr;
    QDoubleSpinBox *spatialZ_ = nullptr;
    QDoubleSpinBox *spatialGain_ = nullptr;
    QLabel *sandboxStatus_ = nullptr;
    QLineEdit *sandboxWorkspace_ = nullptr;
    QLineEdit *sandboxProgram_ = nullptr;
    QLineEdit *sandboxArguments_ = nullptr;
    QCheckBox *sandboxReadOnly_ = nullptr;
    QPlainTextEdit *sandboxOutput_ = nullptr;
    QPushButton *sandboxRunButton_ = nullptr;
    QProcess *sandboxProcess_ = nullptr;
    QLabel *kineticStatus_ = nullptr;
    QLabel *contextStatus_ = nullptr;
    QLabel *peerStatus_ = nullptr;
    QLineEdit *swarmCertificatePath_ = nullptr;
    QLineEdit *swarmPrivateKeyPath_ = nullptr;
    QLineEdit *swarmPeerCertificatePath_ = nullptr;
    QLineEdit *swarmHost_ = nullptr;
    QSpinBox *swarmPort_ = nullptr;
    QPushButton *swarmListenButton_ = nullptr;
    SwarmPeerService *swarmService_ = nullptr;
    QComboBox *sleepProfile_ = nullptr;
    QComboBox *chameleonProfile_ = nullptr;
    QSpinBox *windowCount_ = nullptr;
    QSpinBox *cpuQuota_ = nullptr;
    QSpinBox *sandboxCpuSeconds_ = nullptr;
    QSpinBox *memoryQuota_ = nullptr;
    QSpinBox *storageQuota_ = nullptr;
    QSpinBox *processQuota_ = nullptr;
    QTimer focusTick_;
    QElapsedTimer focusClock_;
    qint64 focusRemainingMs_ = 25 * 60 * 1000;
    qint64 focusStartedWithMs_ = 25 * 60 * 1000;
    bool focusRunning_ = false;
    dak_global_state_store *continuumStore_ = nullptr;
    QString dakRoot_;
};
