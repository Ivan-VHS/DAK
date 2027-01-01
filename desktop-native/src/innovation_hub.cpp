#include "innovation_hub.hpp"

#include "chrono_vault.hpp"
#include "innovation_core.h"
#include "native_hardware.hpp"
#include "swarm_peer_service.hpp"
#include <dak/ventusample_adapter.h>

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QUuid>
#include <QFormLayout>
#include <QFrame>
#include <QFont>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QLocalSocket>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QStandardPaths>
#include <QScreen>
#include <QScroller>
#include <QSaveFile>
#include <QScrollArea>
#include <QSettings>
#include <QSpinBox>
#include <QTimer>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <cstdint>
#include <new>
#include <utility>
#include <functional>

namespace {
QString hubStyle()
{
    return QStringLiteral(
        "QDialog { background:#080808; color:#FFFFFF; }"
        "QWidget { color:#FFFFFF; }"
        "QFrame#hubCard { background:#141414; border:1px solid #424242; border-radius:14px; }"
        "QFrame#hubCard:hover { border-color:#A18D22; }"
        "QLabel#hero { color:#FFE600; font-size:22px; font-weight:800; }"
        "QLabel#cardTitle { color:#FFFFFF; font-size:14px; font-weight:800; }"
        "QLabel#muted { color:#BEBEBE; font-size:11px; }"
        "QLabel#status { color:#FFE16A; font-size:11px; }"
        "QPushButton { background:#252525; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:8px; padding:7px 10px; }"
        "QPushButton:hover { border-color:#FFE600; background:#303030; }"
        "QPushButton#primary { background:#FFE600; color:#080808; border:0; font-weight:800; }"
        "QComboBox,QSpinBox,QListWidget { background:#101010; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:7px; padding:6px; }"
        "QScrollArea { border:0; background:transparent; }"
        "QScrollBar:vertical { background:#101010; width:12px; margin:2px; }"
        "QScrollBar::handle:vertical { background:#555555; border-radius:5px; min-height:28px; }"
        "QScrollBar::handle:vertical:hover { background:#FFE600; }");
}

QFrame *makeCard(const QString &title, const QString &maturity, const QString &description)
{
    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("hubCard"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(15, 13, 15, 13);
    layout->setSpacing(8);
    auto *header = new QHBoxLayout;
    auto *name = new QLabel(title, card);
    name->setObjectName(QStringLiteral("cardTitle"));
    name->setWordWrap(true);
    auto *state = new QLabel(maturity, card);
    state->setStyleSheet(QStringLiteral("color:#FFE16A;font-size:10px;font-weight:700;"));
    state->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    header->addWidget(name, 1);
    header->addWidget(state);
    layout->addLayout(header);
    auto *body = new QLabel(description, card);
    body->setObjectName(QStringLiteral("muted"));
    body->setWordWrap(true);
    layout->addWidget(body);
    return card;
}

void setStatus(QLabel *label, const QString &text)
{
    if (!label) return;
    label->setObjectName(QStringLiteral("status"));
    label->setText(text);
    label->setWordWrap(true);
}

QString resultName(mora_innovation_result result)
{
    switch (result) {
    case MORA_INNOVATION_OK: return QStringLiteral("VALID");
    case MORA_INNOVATION_INVALID_ARGUMENT: return QStringLiteral("INVALID INPUT");
    case MORA_INNOVATION_LIMIT_EXCEEDED: return QStringLiteral("LIMIT EXCEEDED");
    case MORA_INNOVATION_POLICY_DENIED: return QStringLiteral("POLICY DENIED");
    case MORA_INNOVATION_EXPIRED: return QStringLiteral("EXPIRED");
    }
    return QStringLiteral("UNKNOWN");
}

QString clockText(qint64 milliseconds)
{
    const qint64 seconds = std::max<qint64>(0, milliseconds / 1000);
    return QStringLiteral("%1:%2").arg(seconds / 60, 2, 10, QLatin1Char('0'))
        .arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

bool writeAtomically(const QString &path, const QByteArray &bytes, QString *error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    if (file.write(bytes) != bytes.size()) {
        if (error) *error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}
}

MoraInnovationHub::MoraInnovationHub(QWidget *parent, dak_global_state_store *continuumStore, QString dakRoot)
    : QDialog(parent), continuumStore_(continuumStore), dakRoot_(std::move(dakRoot))
{
    setWindowTitle(QStringLiteral("Mora Innovation Hub · DAK"));
    resize(1240, 850);
    setMinimumSize(920, 640);
    setModal(false);
    setStyleSheet(hubStyle());
    focusTick_.setInterval(250);
    connect(&focusTick_, &QTimer::timeout, this, &MoraInnovationHub::updateFocusClock);
    swarmService_ = new SwarmPeerService(this);
    connect(swarmService_, &SwarmPeerService::statusChanged, this,
        [this](const QString &status) { setStatus(peerStatus_, status); });
    connect(swarmService_, &SwarmPeerService::handoffReceived, this, [this](const QJsonObject &message) {
        const QJsonObject profile = message.value(QStringLiteral("profile")).toObject();
        QMessageBox::information(this, QStringLiteral("Mora Swarm · Получен пакет"),
            QStringLiteral("Аутентифицированный узел передал только метаданные профиля:\n\n"
                "Sleep: %1\nInterface: %2\nFocus remaining: %3 sec\n\n"
                "Никакие файлы, пути или команды не передавались. Настройки не применены автоматически.")
                .arg(profile.value(QStringLiteral("sleep_profile")).toString(),
                     profile.value(QStringLiteral("chameleon_profile")).toString())
                .arg(profile.value(QStringLiteral("focus_remaining_seconds")).toInt()));
    });
    buildUi();
    refreshChronoList();
    refreshSpatialEndpoints();
    updateFocusClock();
}

void MoraInnovationHub::closeEvent(QCloseEvent *event)
{
    stopSandboxProcess();
    if (swarmService_) swarmService_->stopListening();
    if (swarmListenButton_) swarmListenButton_->setText(QStringLiteral("Открыть порт (mTLS)"));
    QDialog::closeEvent(event);
}

MoraInnovationHub::~MoraInnovationHub()
{
    stopSandboxProcess();
    if (swarmService_) swarmService_->stopListening();
}

void MoraInnovationHub::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(12);
    auto *top = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("MORA  /  INNOVATION HUB"), this);
    title->setObjectName(QStringLiteral("hero"));
    auto *close = new QPushButton(QStringLiteral("Закрыть"), this);
    connect(close, &QPushButton::clicked, this, [this] { close(); });
    top->addWidget(title, 1);
    top->addWidget(close);
    root->addLayout(top);
    auto *sub = new QLabel(QStringLiteral("10 experimental systems · native Qt · local-first · explicit capability boundaries"), this);
    sub->setObjectName(QStringLiteral("muted"));
    root->addWidget(sub);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *content = new QWidget(scroll);
    auto *grid = new QGridLayout(content);
    grid->setContentsMargins(3, 3, 8, 12);
    grid->setSpacing(12);

    // 01 — sleep-like presentation is local to this Hub window, not system suspend.
    auto *sleepCard = makeCard(QStringLiteral("01 · Тихий режим / морфология UI"), QStringLiteral("LOCAL UI"),
        QStringLiteral("Awake / Quiet / Deep Focus. Changes only this panel's visual quietness; it does not suspend DAK or alter power policy."));
    auto *sleepRow = new QHBoxLayout;
    sleepProfile_ = new QComboBox(sleepCard);
    sleepProfile_->addItems({QStringLiteral("Awake"), QStringLiteral("Quiet"), QStringLiteral("Deep Focus")});
    auto *sleepButton = new QPushButton(QStringLiteral("Применить"), sleepCard);
    sleepButton->setObjectName(QStringLiteral("primary"));
    sleepRow->addWidget(sleepProfile_, 1);
    sleepRow->addWidget(sleepButton);
    qobject_cast<QVBoxLayout *>(sleepCard->layout())->addLayout(sleepRow);
    connect(sleepButton, &QPushButton::clicked, this, [this] { applySleepProfile(sleepProfile_->currentIndex()); });
    grid->addWidget(sleepCard, 0, 0);

    // 02 — only explicit user-selected file snapshots; restore creates a recovery checkpoint first.
    auto *chronoCard = makeCard(QStringLiteral("02 · Chrono Vault / Time Travel"), QStringLiteral("LOCAL FILE VAULT"),
        QStringLiteral("Selected files only · maximum 8 MiB per snapshot · SHA-256 verification · atomic writes · backup before restore. No background file watching or sync."));
    auto *chronoControls = new QHBoxLayout;
    auto *chronoAdd = new QPushButton(QStringLiteral("Снимок…"), chronoCard);
    chronoAdd->setObjectName(QStringLiteral("primary"));
    auto *chronoRestore = new QPushButton(QStringLiteral("Восстановить"), chronoCard);
    auto *chronoRemove = new QPushButton(QStringLiteral("Удалить запись"), chronoCard);
    chronoControls->addWidget(chronoAdd);
    chronoControls->addWidget(chronoRestore);
    chronoControls->addWidget(chronoRemove);
    qobject_cast<QVBoxLayout *>(chronoCard->layout())->addLayout(chronoControls);
    chronoList_ = new QListWidget(chronoCard);
    chronoList_->setMinimumHeight(78);
    chronoList_->setMaximumHeight(125);
    qobject_cast<QVBoxLayout *>(chronoCard->layout())->addWidget(chronoList_);
    chronoStatus_ = new QLabel(chronoCard);
    chronoStatus_->setObjectName(QStringLiteral("muted"));
    qobject_cast<QVBoxLayout *>(chronoCard->layout())->addWidget(chronoStatus_);
    connect(chronoAdd, &QPushButton::clicked, this, &MoraInnovationHub::addChronoCheckpoint);
    connect(chronoRestore, &QPushButton::clicked, this, &MoraInnovationHub::restoreChronoCheckpoint);
    connect(chronoRemove, &QPushButton::clicked, this, &MoraInnovationHub::removeChronoCheckpoint);
    grid->addWidget(chronoCard, 0, 1);

    // 03 — a deterministic tile planner, not AI and not a compositor move operation.
    auto *tiler = makeCard(QStringLiteral("03 · Dynamic AI Window Collaborator"), QStringLiteral("LIVE WLROOTS + LOCAL MLP"),
        QStringLiteral("The DAK compositor analyses actual mapped-window geometry, predicts a layout with a local trainable model, and applies it to real scene nodes. User-selected feedback updates the local model."));
    auto *aiActions = new QHBoxLayout;
    auto *aiAuto = new QPushButton(QStringLiteral("AI · предсказать и применить"), tiler);
    aiAuto->setObjectName(QStringLiteral("primary"));
    aiLayout_ = new QComboBox(tiler);
    aiLayout_->addItem(QStringLiteral("Grid"), QStringLiteral("grid"));
    aiLayout_->addItem(QStringLiteral("Focus"), QStringLiteral("focus"));
    aiLayout_->addItem(QStringLiteral("Columns"), QStringLiteral("columns"));
    aiLayout_->addItem(QStringLiteral("Stack"), QStringLiteral("stack"));
    auto *aiLearn = new QPushButton(QStringLiteral("Обучить по выбору"), tiler);
    aiActions->addWidget(aiAuto, 1);
    aiActions->addWidget(aiLayout_);
    aiActions->addWidget(aiLearn);
    qobject_cast<QVBoxLayout *>(tiler->layout())->addLayout(aiActions);
    aiStatus_ = new QLabel(QStringLiteral("Compositor connection is checked when an action is requested."), tiler);
    aiStatus_->setObjectName(QStringLiteral("muted"));
    aiStatus_->setWordWrap(true);
    qobject_cast<QVBoxLayout *>(tiler->layout())->addWidget(aiStatus_);

    auto *previewRow = new QHBoxLayout;
    windowCount_ = new QSpinBox(tiler);
    windowCount_->setRange(1, static_cast<int>(MORA_INNOVATION_MAX_WINDOWS));
    windowCount_->setValue(4);
    auto *tileButton = new QPushButton(QStringLiteral("Локальный preview"), tiler);
    previewRow->addWidget(new QLabel(QStringLiteral("Окон:"), tiler));
    previewRow->addWidget(windowCount_);
    previewRow->addWidget(tileButton, 1);
    qobject_cast<QVBoxLayout *>(tiler->layout())->addLayout(previewRow);
    layoutStatus_ = new QLabel(QStringLiteral("Geometry preview is available when the compositor is offline."), tiler);
    layoutStatus_->setObjectName(QStringLiteral("muted"));
    qobject_cast<QVBoxLayout *>(tiler->layout())->addWidget(layoutStatus_);
    connect(aiAuto, &QPushButton::clicked, this, [this] { requestCompositorAi(false); });
    connect(aiLearn, &QPushButton::clicked, this, [this] { requestCompositorAi(true); });
    connect(tileButton, &QPushButton::clicked, this, &MoraInnovationHub::previewWindowLayout);
    grid->addWidget(tiler, 1, 0);

    // 04 — a local focus clock plus a transparent UI-density heuristic, not a human attention sensor.
    auto *focus = makeCard(QStringLiteral("04 · Cognitive Focus / Energy"), QStringLiteral("LOCAL HEURISTIC"),
        QStringLiteral("Focus timer and visible-window density heuristic. It does not infer a person's mental state or collect biometric data."));
    focusClockLabel_ = new QLabel(QStringLiteral("25:00"), focus);
    focusClockLabel_->setStyleSheet(QStringLiteral("font-size:29px;font-weight:800;color:#FFE600;"));
    qobject_cast<QVBoxLayout *>(focus->layout())->addWidget(focusClockLabel_);
    auto *focusButtons = new QHBoxLayout;
    auto *focusStart = new QPushButton(QStringLiteral("Старт / продолжить"), focus);
    auto *focusPause = new QPushButton(QStringLiteral("Пауза"), focus);
    auto *focusReset = new QPushButton(QStringLiteral("Сброс"), focus);
    focusButtons->addWidget(focusStart);
    focusButtons->addWidget(focusPause);
    focusButtons->addWidget(focusReset);
    qobject_cast<QVBoxLayout *>(focus->layout())->addLayout(focusButtons);
    attentionStatus_ = new QLabel(focus);
    attentionStatus_->setObjectName(QStringLiteral("muted"));
    qobject_cast<QVBoxLayout *>(focus->layout())->addWidget(attentionStatus_);
    connect(focusStart, &QPushButton::clicked, this, &MoraInnovationHub::startFocusClock);
    connect(focusPause, &QPushButton::clicked, this, &MoraInnovationHub::pauseFocusClock);
    connect(focusReset, &QPushButton::clicked, this, &MoraInnovationHub::resetFocusClock);
    grid->addWidget(focus, 1, 1);

    // 05 — coordinate validation only. No audio device is opened by DAK here.
    auto *spatial = makeCard(QStringLiteral("05 · Acoustic 3D Space"), QStringLiteral("VENTUSAMPLE DSP + WASAPI"),
        QStringLiteral("Offline binaural DSP in VentuSample (ITD/ILD, head-shadow FIR, distance). The DAK host routes the rendered stereo PCM to a user-selected active output; no background or real-time capture."));
    auto *spatialForm = new QGridLayout;
    audioEndpoint_ = new QComboBox(spatial);
    auto *endpointRefresh = new QPushButton(QStringLiteral("Обновить"), spatial);
    spatialForm->addWidget(new QLabel(QStringLiteral("Выход"), spatial), 0, 0);
    spatialForm->addWidget(audioEndpoint_, 0, 1);
    spatialForm->addWidget(endpointRefresh, 0, 2);
    const auto addCoordinate = [spatial, spatialForm](const QString &label, int row, QDoubleSpinBox **slot, double value, double low, double high, double step) {
        *slot = new QDoubleSpinBox(spatial);
        (*slot)->setRange(low, high);
        (*slot)->setSingleStep(step);
        (*slot)->setDecimals(2);
        (*slot)->setValue(value);
        spatialForm->addWidget(new QLabel(label, spatial), row, 0);
        spatialForm->addWidget(*slot, row, 1, 1, 2);
    };
    addCoordinate(QStringLiteral("X · left/right (m)"), 1, &spatialX_, 1.0, -10.0, 10.0, 0.1);
    addCoordinate(QStringLiteral("Y · elevation (m)"), 2, &spatialY_, 0.0, -10.0, 10.0, 0.1);
    addCoordinate(QStringLiteral("Z · front/back (m)"), 3, &spatialZ_, -1.0, -10.0, 10.0, 0.1);
    addCoordinate(QStringLiteral("Gain"), 4, &spatialGain_, 0.8, 0.0, 1.0, 0.05);
    qobject_cast<QVBoxLayout *>(spatial->layout())->addLayout(spatialForm);
    auto *spatialButton = new QPushButton(QStringLiteral("Сгенерировать и воспроизвести 2-секундный тест"), spatial);
    spatialButton->setObjectName(QStringLiteral("primary"));
    spatialStatus_ = new QLabel(spatial);
    spatialStatus_->setObjectName(QStringLiteral("muted"));
    qobject_cast<QVBoxLayout *>(spatial->layout())->addWidget(spatialButton);
    qobject_cast<QVBoxLayout *>(spatial->layout())->addWidget(spatialStatus_);
    connect(endpointRefresh, &QPushButton::clicked, this, &MoraInnovationHub::refreshSpatialEndpoints);
    connect(spatialButton, &QPushButton::clicked, this, &MoraInnovationHub::playSpatialPreview);
    grid->addWidget(spatial, 2, 0);

    // 06 — quota validation only; process isolation remains a kernel/service integration gate.
    auto *sandbox = makeCard(QStringLiteral("06 · Atomic Sandbox Containers"), QStringLiteral("BUBBLEWRAP · LINUX"),
        QStringLiteral("Runs a selected executable in Linux user/mount/PID/IPC/network/UTS namespaces with CPU-time, RAM, file-size and process ceilings. Workspace is read-only by default; no unsandboxed fallback."));
    auto *quotaForm = new QFormLayout;
    cpuQuota_ = new QSpinBox(sandbox); cpuQuota_->setRange(1, 400); cpuQuota_->setValue(100); cpuQuota_->setSuffix(QStringLiteral(" % policy"));
    memoryQuota_ = new QSpinBox(sandbox); memoryQuota_->setRange(64, 16384); memoryQuota_->setValue(512); memoryQuota_->setSuffix(QStringLiteral(" MiB"));
    storageQuota_ = new QSpinBox(sandbox); storageQuota_->setRange(64, 4096); storageQuota_->setValue(256); storageQuota_->setSuffix(QStringLiteral(" MiB file cap"));
    processQuota_ = new QSpinBox(sandbox); processQuota_->setRange(1, 256); processQuota_->setValue(32);
    sandboxCpuSeconds_ = new QSpinBox(sandbox); sandboxCpuSeconds_->setRange(1, 600); sandboxCpuSeconds_->setValue(60); sandboxCpuSeconds_->setSuffix(QStringLiteral(" sec"));
    quotaForm->addRow(QStringLiteral("CPU weight policy"), cpuQuota_);
    quotaForm->addRow(QStringLiteral("CPU-time ceiling"), sandboxCpuSeconds_);
    quotaForm->addRow(QStringLiteral("RAM ceiling"), memoryQuota_);
    quotaForm->addRow(QStringLiteral("File ceiling"), storageQuota_);
    quotaForm->addRow(QStringLiteral("Process ceiling"), processQuota_);
    qobject_cast<QVBoxLayout *>(sandbox->layout())->addLayout(quotaForm);

    auto *workspaceRow = new QHBoxLayout;
    sandboxWorkspace_ = new QLineEdit(sandbox);
    sandboxWorkspace_->setPlaceholderText(QStringLiteral("Рабочая папка (будет bind-mount внутрь sandbox)"));
    auto *workspaceBrowse = new QPushButton(QStringLiteral("Папка…"), sandbox);
    workspaceRow->addWidget(sandboxWorkspace_, 1);
    workspaceRow->addWidget(workspaceBrowse);
    qobject_cast<QVBoxLayout *>(sandbox->layout())->addLayout(workspaceRow);

    auto *programRow = new QHBoxLayout;
    sandboxProgram_ = new QLineEdit(QStringLiteral("python3"), sandbox);
    sandboxProgram_->setPlaceholderText(QStringLiteral("python3 или /workspace/tool"));
    sandboxArguments_ = new QLineEdit(sandbox);
    sandboxArguments_->setPlaceholderText(QStringLiteral("Аргументы процесса (без shell)"));
    auto *programBrowse = new QPushButton(QStringLiteral("Файл…"), sandbox);
    programRow->addWidget(sandboxProgram_, 1);
    programRow->addWidget(sandboxArguments_, 2);
    programRow->addWidget(programBrowse);
    qobject_cast<QVBoxLayout *>(sandbox->layout())->addLayout(programRow);

    sandboxReadOnly_ = new QCheckBox(QStringLiteral("Workspace read-only"), sandbox);
    sandboxReadOnly_->setChecked(true);
    qobject_cast<QVBoxLayout *>(sandbox->layout())->addWidget(sandboxReadOnly_);
    auto *sandboxButtons = new QHBoxLayout;
    sandboxRunButton_ = new QPushButton(QStringLiteral("Запустить изолированно"), sandbox);
    sandboxRunButton_->setObjectName(QStringLiteral("primary"));
    auto *sandboxStop = new QPushButton(QStringLiteral("Остановить"), sandbox);
    sandboxButtons->addWidget(sandboxRunButton_);
    sandboxButtons->addWidget(sandboxStop);
    qobject_cast<QVBoxLayout *>(sandbox->layout())->addLayout(sandboxButtons);
    sandboxOutput_ = new QPlainTextEdit(sandbox);
    sandboxOutput_->setReadOnly(true);
    sandboxOutput_->setMaximumBlockCount(400);
    sandboxOutput_->setMaximumHeight(90);
    sandboxOutput_->setPlaceholderText(QStringLiteral("Вывод изолированного процесса…"));
    qobject_cast<QVBoxLayout *>(sandbox->layout())->addWidget(sandboxOutput_);
    sandboxStatus_ = new QLabel(sandbox);
    sandboxStatus_->setObjectName(QStringLiteral("muted"));
    qobject_cast<QVBoxLayout *>(sandbox->layout())->addWidget(sandboxStatus_);
    connect(workspaceBrowse, &QPushButton::clicked, this, &MoraInnovationHub::chooseSandboxWorkspace);
    connect(programBrowse, &QPushButton::clicked, this, &MoraInnovationHub::chooseSandboxProgram);
    connect(sandboxRunButton_, &QPushButton::clicked, this, &MoraInnovationHub::runSandboxProcess);
    connect(sandboxStop, &QPushButton::clicked, this, &MoraInnovationHub::stopSandboxProcess);
    grid->addWidget(sandbox, 2, 1);

    // 07 — actual Qt kinetic scrolling plus a bounded fixed-point motion sample.
    auto *kinetic = makeCard(QStringLiteral("07 · Kinetic Gesture Memory"), QStringLiteral("LOCAL PHYSICS"),
        QStringLiteral("This Hub scroll surface supports kinetic interaction. The C11 core also simulates one bounded inertia step."));
    auto *kineticButton = new QPushButton(QStringLiteral("Вычислить шаг инерции"), kinetic);
    kineticStatus_ = new QLabel(kinetic);
    kineticStatus_->setObjectName(QStringLiteral("muted"));
    qobject_cast<QVBoxLayout *>(kinetic->layout())->addWidget(kineticButton);
    qobject_cast<QVBoxLayout *>(kinetic->layout())->addWidget(kineticStatus_);
    connect(kineticButton, &QPushButton::clicked, this, &MoraInnovationHub::previewKineticGesture);
    grid->addWidget(kinetic, 3, 0);

    // 08 — a validated, metadata-only envelope copied to the local clipboard; no model call.
    auto *context = makeCard(QStringLiteral("08 · Cross-App Context Assistant"), QStringLiteral("METADATA ONLY"),
        QStringLiteral("Creates a tiny context envelope from neutral app labels. No file contents, absolute paths, credentials or external AI request are included."));
    auto *contextButton = new QPushButton(QStringLiteral("Скопировать контекстный пакет"), context);
    contextButton->setObjectName(QStringLiteral("primary"));
    contextStatus_ = new QLabel(context);
    contextStatus_->setObjectName(QStringLiteral("muted"));
    qobject_cast<QVBoxLayout *>(context->layout())->addWidget(contextButton);
    qobject_cast<QVBoxLayout *>(context->layout())->addWidget(contextStatus_);
    connect(contextButton, &QPushButton::clicked, this, &MoraInnovationHub::copyContextEnvelope);
    grid->addWidget(context, 3, 1);

    // 09 — three fixed local density profiles retain DAK's semantic palette.
    auto *chameleon = makeCard(QStringLiteral("09 · Interface Chameleon"), QStringLiteral("LOCAL PRESENTATION"),
        QStringLiteral("Studio / Focus / Presentation adjusts the Hub's type scale. DAK black, white and yellow semantic colors remain unchanged."));
    chameleonProfile_ = new QComboBox(chameleon);
    chameleonProfile_->addItems({QStringLiteral("Studio"), QStringLiteral("Focus"), QStringLiteral("Presentation")});
    qobject_cast<QVBoxLayout *>(chameleon->layout())->addWidget(chameleonProfile_);
    connect(chameleonProfile_, qOverload<int>(&QComboBox::currentIndexChanged), this, &MoraInnovationHub::applyChameleonProfile);
    grid->addWidget(chameleon, 4, 0);

    // 10 — manual metadata export only. No discovery, pairing or network transport.
    auto *swarm = makeCard(QStringLiteral("10 · Swarm OS / Network Symbiosis"), QStringLiteral("MUTUAL TLS · MANUAL"),
        QStringLiteral("Manual TCP connect/listen only. TLS 1.2+, mutual certificate verification and exact SHA-256 peer pinning. One bounded metadata-only JSON handoff; no discovery, files, paths, commands or automatic sync."));
    const auto makeSwarmPathRow = [swarm](const QString &placeholder, QLineEdit **field,
        const QString &buttonText, std::function<void()> browseAction) {
        auto *row = new QHBoxLayout;
        *field = new QLineEdit(swarm);
        (*field)->setPlaceholderText(placeholder);
        auto *button = new QPushButton(buttonText, swarm);
        row->addWidget(*field, 1);
        row->addWidget(button);
        QObject::connect(button, &QPushButton::clicked, swarm, browseAction);
        qobject_cast<QVBoxLayout *>(swarm->layout())->addLayout(row);
    };
    makeSwarmPathRow(QStringLiteral("Локальный PEM-сертификат"), &swarmCertificatePath_,
        QStringLiteral("Сертификат…"), [this] { browseSwarmCertificate(); });
    makeSwarmPathRow(QStringLiteral("Локальный PEM private key · mode 0600"), &swarmPrivateKeyPath_,
        QStringLiteral("Ключ…"), [this] { browseSwarmPrivateKey(); });
    makeSwarmPathRow(QStringLiteral("Сертификат доверенного peer (pin)"), &swarmPeerCertificatePath_,
        QStringLiteral("Peer cert…"), [this] { browseSwarmPeerCertificate(); });

    auto *peerAddress = new QHBoxLayout;
    swarmHost_ = new QLineEdit(swarm);
    swarmHost_->setPlaceholderText(QStringLiteral("Адрес узла · DNS или IP из SAN сертификата"));
    swarmPort_ = new QSpinBox(swarm);
    swarmPort_->setRange(1, 65535);
    swarmPort_->setValue(47831);
    peerAddress->addWidget(swarmHost_, 1);
    peerAddress->addWidget(swarmPort_);
    qobject_cast<QVBoxLayout *>(swarm->layout())->addLayout(peerAddress);

    auto *swarmActions = new QHBoxLayout;
    swarmListenButton_ = new QPushButton(QStringLiteral("Открыть порт (mTLS)"), swarm);
    swarmListenButton_->setObjectName(QStringLiteral("primary"));
    auto *sendHandoff = new QPushButton(QStringLiteral("Отправить профиль"), swarm);
    auto *offlineHandoff = new QPushButton(QStringLiteral("Экспорт JSON…"), swarm);
    swarmActions->addWidget(swarmListenButton_);
    swarmActions->addWidget(sendHandoff);
    swarmActions->addWidget(offlineHandoff);
    qobject_cast<QVBoxLayout *>(swarm->layout())->addLayout(swarmActions);
    peerStatus_ = new QLabel(QStringLiteral("Сертификаты и fingerprint peer обмениваются вручную вне этого канала."), swarm);
    peerStatus_->setObjectName(QStringLiteral("muted"));
    peerStatus_->setWordWrap(true);
    qobject_cast<QVBoxLayout *>(swarm->layout())->addWidget(peerStatus_);
    connect(swarmListenButton_, &QPushButton::clicked, this, &MoraInnovationHub::toggleSwarmListener);
    connect(sendHandoff, &QPushButton::clicked, this, &MoraInnovationHub::sendSwarmHandoff);
    connect(offlineHandoff, &QPushButton::clicked, this, &MoraInnovationHub::exportOfflineHandoff);


    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    scroll->setWidget(content);
    QScroller::grabGesture(scroll->viewport(), QScroller::LeftMouseButtonGesture);
    root->addWidget(scroll, 1);

    QSettings settings;
    sleepProfile_->setCurrentIndex(std::clamp(settings.value(QStringLiteral("innovationHub/sleepProfile"), 0).toInt(), 0, 2));
    applySleepProfile(sleepProfile_->currentIndex());
    chameleonProfile_->setCurrentIndex(std::clamp(settings.value(QStringLiteral("innovationHub/chameleonProfile"), 0).toInt(), 0, 2));
    applyChameleonProfile(chameleonProfile_->currentIndex());
}

void MoraInnovationHub::applySleepProfile(int index)
{
    const int current = QSettings().value(QStringLiteral("innovationHub/sleepProfile"), 0).toInt();
    const auto result = mora_sleep_transition_validate(static_cast<mora_sleep_profile>(current),
        static_cast<mora_sleep_profile>(index), true);
    if (result != MORA_INNOVATION_OK) return;
    QSettings().setValue(QStringLiteral("innovationHub/sleepProfile"), index);
    setWindowOpacity(index == 0 ? 1.0 : (index == 1 ? 0.96 : 0.92));
}

void MoraInnovationHub::applyChameleonProfile(int index)
{
    if (mora_chameleon_profile_validate(static_cast<mora_chameleon_profile>(index)) != MORA_INNOVATION_OK) return;
    QSettings().setValue(QStringLiteral("innovationHub/chameleonProfile"), index);
    QFont adjusted = font();
    adjusted.setPointSize(index == 0 ? 10 : (index == 1 ? 11 : 13));
    setFont(adjusted);
    setStyleSheet(hubStyle());
}

void MoraInnovationHub::refreshChronoList()
{
    chronoList_->clear();
    QString error;
    const auto snapshots = ChronoVault::list(&error);
    if (!error.isEmpty()) {
        setStatus(chronoStatus_, QStringLiteral("Chrono Vault locked: %1").arg(error));
        return;
    }
    for (const auto &snapshot : snapshots) {
        const QString label = QStringLiteral("%1 · %2 · %3 bytes · SHA %4")
            .arg(snapshot.displayName,
                QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(snapshot.timestampMs)).toString(QStringLiteral("yyyy-MM-dd HH:mm")))
            .arg(static_cast<qulonglong>(snapshot.sizeBytes)).arg(snapshot.sha256.left(12));
        auto *item = new QListWidgetItem(label, chronoList_);
        item->setData(Qt::UserRole, snapshot.id);
    }
    setStatus(chronoStatus_, QStringLiteral("%1 / %2 local snapshots · 8 MiB each · no background watcher.")
        .arg(snapshots.size()).arg(ChronoVault::maximumSnapshots()));
}

void MoraInnovationHub::addChronoCheckpoint()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Выбери файл для снимка"), QString(), QStringLiteral("Все файлы (*)"));
    if (path.isEmpty()) return;
    ChronoVault::Snapshot snapshot;
    QString error;
    if (!ChronoVault::create(path, &snapshot, &error)) {
        QMessageBox::warning(this, QStringLiteral("Chrono Vault"), error);
        return;
    }
    refreshChronoList();
    setStatus(chronoStatus_, QStringLiteral("Снимок сохранён: %1 · SHA-256 verified.").arg(snapshot.displayName));
}

void MoraInnovationHub::restoreChronoCheckpoint()
{
    if (!chronoList_->currentItem()) {
        QMessageBox::information(this, QStringLiteral("Chrono Vault"), QStringLiteral("Сначала выбери снимок."));
        return;
    }
    const QString id = chronoList_->currentItem()->data(Qt::UserRole).toString();
    const auto snapshots = ChronoVault::list();
    const auto found = std::find_if(snapshots.cbegin(), snapshots.cend(), [&id](const auto &item) { return item.id == id; });
    if (found == snapshots.cend()) { refreshChronoList(); return; }
    const QString target = QFileDialog::getOpenFileName(this, QStringLiteral("Выбери исходный файл"),
        QFileInfo(found->originalPath).absolutePath(), QStringLiteral("Все файлы (*)"));
    if (target.isEmpty()) return;
    if (QMessageBox::question(this, QStringLiteral("Подтвердить восстановление"),
        QStringLiteral("Заменить «%1» выбранной версией? Текущая версия сначала сохранится отдельным снимком.")
            .arg(found->displayName), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    QString recoveryId, error;
    if (!ChronoVault::restore(id, target, &recoveryId, &error)) {
        QMessageBox::warning(this, QStringLiteral("Chrono Vault"),
            QStringLiteral("Восстановление остановлено. Резервный снимок (если создан): %1\n%2").arg(recoveryId, error));
        refreshChronoList();
        return;
    }
    refreshChronoList();
    setStatus(chronoStatus_, QStringLiteral("Restored. Previous version retained as recovery checkpoint %1.").arg(recoveryId));
}

void MoraInnovationHub::removeChronoCheckpoint()
{
    if (!chronoList_->currentItem()) return;
    const QString id = chronoList_->currentItem()->data(Qt::UserRole).toString();
    if (QMessageBox::question(this, QStringLiteral("Удалить снимок"),
        QStringLiteral("Удалить выбранный снимок из локального Chrono Vault? Исходный файл не изменится."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    QString error;
    if (!ChronoVault::remove(id, &error)) QMessageBox::warning(this, QStringLiteral("Chrono Vault"), error);
    refreshChronoList();
}

void MoraInnovationHub::previewWindowLayout()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen) { setStatus(layoutStatus_, QStringLiteral("Display provider unavailable.")); return; }
    const QRect area = screen->availableGeometry();
    if (area.width() <= 0 || area.height() <= 0) { setStatus(layoutStatus_, QStringLiteral("Display geometry invalid.")); return; }
    mora_tile_plan plan{};
    const auto result = mora_plan_window_tiles(static_cast<uint32_t>(area.width()), static_cast<uint32_t>(area.height()),
        static_cast<uint32_t>(windowCount_->value()), 12u, &plan);
    if (result != MORA_INNOVATION_OK) { setStatus(layoutStatus_, resultName(result)); return; }
    QStringList rows;
    for (uint32_t i = 0u; i < plan.count; ++i) {
        const auto &rect = plan.windows[i];
        rows.push_back(QStringLiteral("Window %1 · %2×%3 at %4,%5").arg(i + 1u)
            .arg(rect.width).arg(rect.height).arg(rect.x).arg(rect.y));
    }
    setStatus(layoutStatus_, rows.join(QStringLiteral("\n")) + QStringLiteral("\nGeometry preview only; no OS windows moved."));
}


void MoraInnovationHub::requestCompositorAi(bool learnFromSelection)
{
    const QString runtimeDirectory = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtimeDirectory.isEmpty() || !QFileInfo(runtimeDirectory).isDir()) {
        setStatus(aiStatus_, QStringLiteral("XDG_RUNTIME_DIR is unavailable. Start the DAK wlroots compositor in a user session."));
        return;
    }

    const QString socketPath = QDir(runtimeDirectory).filePath(QStringLiteral("dak-mora-ai.sock"));
    QLocalSocket socket;
    socket.connectToServer(socketPath, QIODevice::ReadWrite);
    if (!socket.waitForConnected(500)) {
        setStatus(aiStatus_, QStringLiteral("Mora compositor control socket is not available. AI preview requires the running DAK wlroots compositor."));
        return;
    }

    QString command = QStringLiteral("MORA/1 AUTO");
    if (learnFromSelection) {
        const QString layout = aiLayout_->currentData().toString();
        if (QMessageBox::question(this, QStringLiteral("Обучить Mora AI"),
            QStringLiteral("Использовать раскладку %1 как явный выбор пользователя? Модель обновит локальные веса и применит выбранную схему.")
                .arg(aiLayout_->currentText()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            socket.disconnectFromServer();
            return;
        }
        command = QStringLiteral("MORA/1 LEARN ") + layout;
    }

    const QByteArray payload = command.toUtf8() + '\n';
    if (socket.write(payload) != payload.size() || !socket.waitForBytesWritten(750)) {
        setStatus(aiStatus_, QStringLiteral("Could not send a bounded layout request to the compositor."));
        socket.abort();
        return;
    }

    QByteArray reply;
    while (reply.size() < 512 && !reply.contains('\n')) {
        if (socket.bytesAvailable() == 0 && !socket.waitForReadyRead(1200)) break;
        reply += socket.readAll();
    }
    socket.disconnectFromServer();
    if (reply.isEmpty() || !reply.contains('\n')) {
        setStatus(aiStatus_, QStringLiteral("Compositor AI request timed out or returned an incomplete reply."));
        return;
    }

    const QString response = QString::fromUtf8(reply.left(511)).trimmed();
    setStatus(aiStatus_, response.startsWith(QStringLiteral("OK "))
        ? response
        : QStringLiteral("Compositor refused the layout request: %1").arg(response));
}

void MoraInnovationHub::updateFocusClock()
{
    qint64 remaining = focusRemainingMs_;
    if (focusRunning_) remaining = std::max<qint64>(0, focusStartedWithMs_ - focusClock_.elapsed());
    focusClockLabel_->setText(clockText(remaining));
    if (focusRunning_ && remaining == 0) {
        focusRunning_ = false;
        focusTick_.stop();
        focusRemainingMs_ = 0;
    }
    uint32_t visible = 0u;
    for (QWidget *widget : QApplication::topLevelWidgets())
        if (widget && widget->isVisible() && visible < 1000u) ++visible;
    const uint32_t density = mora_attention_density(visible, 0u, 0u);
    setStatus(attentionStatus_, QStringLiteral("UI density heuristic: %1 / 100 · %2")
        .arg(density).arg(focusRunning_ ? QStringLiteral("focus active") : QStringLiteral("timer paused")));
}

void MoraInnovationHub::startFocusClock()
{
    if (focusRemainingMs_ <= 0) focusRemainingMs_ = 25 * 60 * 1000;
    if (focusRunning_) return;
    focusStartedWithMs_ = focusRemainingMs_;
    focusClock_.start();
    focusRunning_ = true;
    focusTick_.start();
    updateFocusClock();
}

void MoraInnovationHub::pauseFocusClock()
{
    if (!focusRunning_) return;
    focusRemainingMs_ = std::max<qint64>(0, focusStartedWithMs_ - focusClock_.elapsed());
    focusRunning_ = false;
    focusTick_.stop();
    updateFocusClock();
}

void MoraInnovationHub::resetFocusClock()
{
    focusTick_.stop();
    focusRunning_ = false;
    focusRemainingMs_ = 25 * 60 * 1000;
    focusStartedWithMs_ = focusRemainingMs_;
    updateFocusClock();
}

void MoraInnovationHub::validateSpatialScene()
{
    const std::array<mora_spatial_zone, 3> zones{{{1u,-500,0,250},{2u,500,0,250},{3u,0,650,-250}}};
    const auto result = mora_spatial_scene_validate(zones.data(), static_cast<uint32_t>(zones.size()));
    setStatus(spatialStatus_, result == MORA_INNOVATION_OK
        ? QStringLiteral("Scene valid: 3 unique normalized zones. Spatial audio provider: unavailable.")
        : resultName(result));
}


void MoraInnovationHub::refreshSpatialEndpoints()
{
    audioEndpoint_->clear();
    const auto endpoints = dak::hardware::list_audio_endpoints();
    for (const auto &endpoint : endpoints) {
        if (!endpoint.active) continue;
        const QString label = QString::fromStdString(endpoint.name);
        audioEndpoint_->addItem(endpoint.is_default ? label + QStringLiteral(" · по умолчанию") : label,
            QString::fromStdString(endpoint.id));
    }
    if (audioEndpoint_->count() == 0) {
        setStatus(spatialStatus_, QStringLiteral("Нет активных output endpoints. В текущей сборке аппаратный audio route доступен через Windows WASAPI."));
    } else {
        setStatus(spatialStatus_, QStringLiteral("%1 active output endpoint(s). Spatial DSP is offline; playback is one-shot and user-confirmed.")
            .arg(audioEndpoint_->count()));
    }
}

void MoraInnovationHub::playSpatialPreview()
{
    if (continuumStore_ == nullptr) {
        setStatus(spatialStatus_, QStringLiteral("DAK Continuum audio store is unavailable."));
        return;
    }
    const QString endpointName = audioEndpoint_->currentText();
    const QString endpointId = audioEndpoint_->currentData().toString();
    if (endpointId.isEmpty()) {
        setStatus(spatialStatus_, QStringLiteral("Choose an active audio output endpoint first."));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Spatial audio test"),
        QStringLiteral("Render a local binaural test tone and play it through “%1”?")
            .arg(endpointName), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;

    constexpr uint32_t sampleRate = 48000u;
    constexpr uint64_t frameCount = UINT64_C(96000);
    std::vector<float> mono(static_cast<std::size_t>(frameCount));
    for (uint64_t frame = 0u; frame < frameCount; ++frame) {
        const double time = static_cast<double>(frame) / static_cast<double>(sampleRate);
        const double fade = std::min(1.0, std::min(time / 0.04, (2.0 - time) / 0.08));
        const double sweep = 330.0 + 180.0 * (time / 2.0);
        mono[static_cast<std::size_t>(frame)] = static_cast<float>(
            0.22 * fade * (std::sin(2.0 * 3.141592653589793 * sweep * time) +
                           0.18 * std::sin(2.0 * 3.141592653589793 * sweep * 2.01 * time)));
    }

    dak_ventu_spatial_request_v1 request{};
    request.struct_size = static_cast<uint32_t>(sizeof(request));
    request.sample_rate_hz = sampleRate;
    request.frame_count = frameCount;
    request.x_m = static_cast<float>(spatialX_->value());
    request.y_m = static_cast<float>(spatialY_->value());
    request.z_m = static_cast<float>(spatialZ_->value());
    request.gain = static_cast<float>(spatialGain_->value());

    dak_ventu_preview_info_v1 info{};
    const uint64_t timestampNs = static_cast<uint64_t>(QDateTime::currentMSecsSinceEpoch()) * UINT64_C(1000000);
    const dak_continuum_result rendered = dak_ventu_spatial_render(
        continuumStore_, mono.data(), &request, timestampNs, &info);
    if (rendered != DAK_CONTINUUM_OK) {
        setStatus(spatialStatus_, QStringLiteral("VentuSample spatial render failed (%1).")
            .arg(static_cast<int>(rendered)));
        return;
    }

    const float *pinned = nullptr;
    uint64_t sampleCount = 0u;
    const dak_continuum_result pinnedResult =
        dak_ventu_preview_pin(info.token, info.generation, &pinned, &sampleCount);
    if (pinnedResult != DAK_CONTINUUM_OK || pinned == nullptr || sampleCount == 0u ||
        sampleCount > UINT64_C(3840000)) {
        (void)dak_ventu_preview_release(continuumStore_, info.token, info.generation, timestampNs + UINT64_C(1));
        setStatus(spatialStatus_, QStringLiteral("Rendered buffer could not be pinned safely."));
        return;
    }

    std::vector<float> stereo;
    try {
        stereo.assign(pinned, pinned + static_cast<std::size_t>(sampleCount));
    } catch (const std::bad_alloc &) {
        (void)dak_ventu_preview_release(continuumStore_, info.token, info.generation, timestampNs + UINT64_C(1));
        (void)dak_ventu_preview_unpin(info.token, info.generation);
        setStatus(spatialStatus_, QStringLiteral("Not enough memory to route the bounded audio buffer."));
        return;
    }
    (void)dak_ventu_preview_release(continuumStore_, info.token, info.generation, timestampNs + UINT64_C(1));
    (void)dak_ventu_preview_unpin(info.token, info.generation);

    const dak::hardware::OperationResult played = dak::hardware::route_audio_pcm_to_endpoint(
        endpointId.toStdString(), sampleRate, 2u, stereo, true);
    setStatus(spatialStatus_, played.succeeded
        ? QStringLiteral("Binaural PCM rendered and played through %1 · %2 frames.").arg(endpointName).arg(info.frame_count)
        : QStringLiteral("DSP render succeeded; output route failed: %1").arg(QString::fromStdString(played.message)));
}

void MoraInnovationHub::validateSandboxEnvelope()
{
    const mora_sandbox_request request{static_cast<uint32_t>(cpuQuota_->value()),
        static_cast<uint32_t>(memoryQuota_->value()), static_cast<uint32_t>(storageQuota_->value()),
        static_cast<uint32_t>(processQuota_->value())};
    const auto result = mora_sandbox_validate(&request);
    setStatus(sandboxStatus_, result == MORA_INNOVATION_OK
        ? QStringLiteral("Valid envelope · %1% CPU · %2 MiB RAM · %3 MiB disk · %4 processes. Dry-run only.")
            .arg(request.cpu_quota_percent).arg(request.memory_mib).arg(request.storage_mib).arg(request.process_limit)
        : QStringLiteral("Rejected: %1. No process was created.").arg(resultName(result)));
}


void MoraInnovationHub::chooseSandboxWorkspace()
{
    const QString selected = QFileDialog::getExistingDirectory(this,
        QStringLiteral("Выбери рабочую папку для sandbox"), sandboxWorkspace_->text());
    if (!selected.isEmpty()) sandboxWorkspace_->setText(selected);
}

void MoraInnovationHub::chooseSandboxProgram()
{
    const QString selected = QFileDialog::getOpenFileName(this,
        QStringLiteral("Выбери исполняемый файл внутри workspace"), sandboxWorkspace_->text());
    if (selected.isEmpty()) return;
    const QDir workspace(sandboxWorkspace_->text());
    const QString relative = workspace.relativeFilePath(selected);
    if (relative == QStringLiteral("..") || relative.startsWith(QStringLiteral("../"))) {
        setStatus(sandboxStatus_, QStringLiteral("Выбранный файл должен находиться внутри workspace или быть системной командой из /usr/bin."));
        return;
    }
    sandboxProgram_->setText(QStringLiteral("/workspace/") + relative);
}

void MoraInnovationHub::runSandboxProcess()
{
#ifndef Q_OS_LINUX
    setStatus(sandboxStatus_, QStringLiteral("Bubblewrap sandbox is currently implemented for Linux hosts only; this platform refuses an unsandboxed fallback."));
    return;
#else
    if (sandboxProcess_ && sandboxProcess_->state() != QProcess::NotRunning) {
        setStatus(sandboxStatus_, QStringLiteral("A sandbox process is already running."));
        return;
    }
    const QString script = QDir(dakRoot_).filePath(QStringLiteral("native/security/duck-sandbox.py"));
    if (dakRoot_.isEmpty() || !QFileInfo(script).isFile()) {
        setStatus(sandboxStatus_, QStringLiteral("DAK sandbox runner was not found at native/security/duck-sandbox.py."));
        return;
    }
    const QString python = QStandardPaths::findExecutable(QStringLiteral("python3"));
    const QString bwrap = QStandardPaths::findExecutable(QStringLiteral("bwrap"));
    if (python.isEmpty() || bwrap.isEmpty()) {
        setStatus(sandboxStatus_, QStringLiteral("python3 or bubblewrap (bwrap) is missing. No unsandboxed fallback is permitted."));
        return;
    }
    const QString workspace = QFileInfo(sandboxWorkspace_->text().trimmed()).canonicalFilePath();
    if (workspace.isEmpty() || !QFileInfo(workspace).isDir()) {
        setStatus(sandboxStatus_, QStringLiteral("Choose an existing workspace directory first."));
        return;
    }

    const QString program = sandboxProgram_->text().trimmed();
    const bool simpleCommand = !program.isEmpty() &&
        std::all_of(program.cbegin(), program.cend(), [](QChar ch) {
            return ch.isLetterOrNumber() || ch == QLatin1Char('_') ||
                ch == QLatin1Char('-') || ch == QLatin1Char('.') || ch == QLatin1Char('+');
        });
    const bool workspaceCommand = program.startsWith(QStringLiteral("/workspace/")) &&
        !program.contains(QStringLiteral("/../")) && !program.endsWith(QStringLiteral("/.."));
    const bool systemCommand = (program.startsWith(QStringLiteral("/usr/bin/")) ||
        program.startsWith(QStringLiteral("/bin/"))) &&
        !program.contains(QStringLiteral("/../")) && !program.endsWith(QStringLiteral("/.."));
    if (!simpleCommand && !workspaceCommand && !systemCommand) {
        setStatus(sandboxStatus_, QStringLiteral("Program must be a command name, /usr/bin/... or /bin/... binary, or a /workspace/... file. No shell syntax is accepted."));
        return;
    }
    const QStringList userArguments = QProcess::splitCommand(sandboxArguments_->text());
    if (userArguments.size() > 128 || sandboxArguments_->text().size() > 8192) {
        setStatus(sandboxStatus_, QStringLiteral("Too many or oversized process arguments."));
        return;
    }
    for (const QString &argument : userArguments) {
        if (argument.size() > 1024 || argument.contains(QChar::Null)) {
            setStatus(sandboxStatus_, QStringLiteral("A process argument exceeded the safe bound."));
            return;
        }
    }

    QStringList arguments{
        script,
        QStringLiteral("--workspace"), workspace,
        QStringLiteral("--wall-seconds"), QStringLiteral("300"),
        QStringLiteral("--cpu-seconds"), QString::number(sandboxCpuSeconds_->value()),
        QStringLiteral("--memory-mib"), QString::number(memoryQuota_->value()),
        QStringLiteral("--file-size-mib"), QString::number(storageQuota_->value()),
        QStringLiteral("--process-count"), QString::number(processQuota_->value()),
        QStringLiteral("--bwrap"), bwrap
    };
    if (sandboxReadOnly_->isChecked()) arguments.push_back(QStringLiteral("--read-only"));
    arguments.push_back(QStringLiteral("--"));
    arguments.push_back(program);
    arguments.append(userArguments);

    sandboxOutput_->clear();
    sandboxProcess_ = new QProcess(this);
    sandboxProcess_->setProgram(python);
    sandboxProcess_->setArguments(arguments);
    sandboxProcess_->setWorkingDirectory(workspace);
    sandboxProcess_->setProcessChannelMode(QProcess::SeparateChannels);
    connect(sandboxProcess_, &QProcess::readyReadStandardOutput, this, [this] {
        sandboxOutput_->appendPlainText(QString::fromLocal8Bit(sandboxProcess_->readAllStandardOutput()));
    });
    connect(sandboxProcess_, &QProcess::readyReadStandardError, this, [this] {
        sandboxOutput_->appendPlainText(QString::fromLocal8Bit(sandboxProcess_->readAllStandardError()));
    });
    connect(sandboxProcess_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        sandboxRunButton_->setEnabled(true);
        setStatus(sandboxStatus_, QStringLiteral("Sandbox finished · exit %1 · %2.")
            .arg(code).arg(status == QProcess::NormalExit ? QStringLiteral("normal") : QStringLiteral("crashed")));
    });
    connect(sandboxProcess_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            sandboxRunButton_->setEnabled(true);
            setStatus(sandboxStatus_, QStringLiteral("Sandbox runner failed to start; process was not run outside isolation."));
        }
    });
    sandboxRunButton_->setEnabled(false);
    setStatus(sandboxStatus_, QStringLiteral("Starting Bubblewrap: network namespace is isolated; RAM %1 MiB · file %2 MiB · process limit %3 · CPU time %4 s.")
        .arg(memoryQuota_->value()).arg(storageQuota_->value()).arg(processQuota_->value()).arg(sandboxCpuSeconds_->value()));
    sandboxProcess_->start();
    if (!sandboxProcess_->waitForStarted(3000)) {
        sandboxRunButton_->setEnabled(true);
        setStatus(sandboxStatus_, QStringLiteral("Bubblewrap process did not start; unsandboxed execution was not attempted."));
    }
#endif
}

void MoraInnovationHub::stopSandboxProcess()
{
    if (!sandboxProcess_ || sandboxProcess_->state() == QProcess::NotRunning) return;
    sandboxProcess_->terminate();
    if (!sandboxProcess_->waitForFinished(1200)) sandboxProcess_->kill();
    sandboxRunButton_->setEnabled(true);
    setStatus(sandboxStatus_, QStringLiteral("Sandbox process termination requested."));
}

void MoraInnovationHub::previewKineticGesture()
{
    int64_t position = 0, velocity = INT64_C(180000);
    const auto result = mora_kinetic_step(&position, &velocity, 16u, 3600u);
    setStatus(kineticStatus_, result == MORA_INNOVATION_OK
        ? QStringLiteral("16 ms step · Δx %1 milli-px · v' %2 milli-px/s.").arg(position).arg(velocity)
        : resultName(result));
}

void MoraInnovationHub::copyContextEnvelope()
{
    std::array<mora_context_item, 3> items{};
    const std::array<QString, 3> ids{{QStringLiteral("mora-files"),QStringLiteral("mora-notes"),QStringLiteral("mora-focus")}};
    const std::array<QString, 3> titles{{QStringLiteral("File workspace metadata"),QStringLiteral("Notes workspace metadata"),QStringLiteral("Focus session metadata")}};
    QJsonArray entries;
    for (size_t i = 0u; i < items.size(); ++i) {
        const QByteArray id = ids[i].toLatin1(), title = titles[i].toUtf8();
        std::copy(id.cbegin(), id.cend(), items[i].app_id);
        items[i].app_id[static_cast<size_t>(id.size())] = '\0';
        std::copy(title.cbegin(), title.cend(), items[i].title);
        items[i].title[static_cast<size_t>(title.size())] = '\0';
        items[i].metadata_bytes = 64u;
        QJsonObject entry;
        entry.insert(QStringLiteral("app_id"), ids[i]);
        entry.insert(QStringLiteral("title"), titles[i]);
        entry.insert(QStringLiteral("metadata_bytes"), 64);
        entries.append(entry);
    }
    const auto result = mora_context_validate(items.data(), static_cast<uint32_t>(items.size()));
    if (result != MORA_INNOVATION_OK || !QGuiApplication::clipboard()) {
        setStatus(contextStatus_, QStringLiteral("Context validation or clipboard provider failed: %1.").arg(resultName(result)));
        return;
    }
    QJsonObject root;
    root.insert(QStringLiteral("schema"), QStringLiteral("dak.mora.context.v1"));
    root.insert(QStringLiteral("created_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    root.insert(QStringLiteral("items"), entries);
    root.insert(QStringLiteral("file_contents_included"), false);
    root.insert(QStringLiteral("absolute_paths_included"), false);
    QGuiApplication::clipboard()->setText(QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented)));
    setStatus(contextStatus_, QStringLiteral("Metadata-only context copied to local clipboard. AI inference is not connected."));
}


void MoraInnovationHub::browseSwarmCertificate()
{
    const QString path = QFileDialog::getOpenFileName(this,
        QStringLiteral("Локальный TLS сертификат"), {}, QStringLiteral("PEM certificates (*.pem *.crt *.cer);;All files (*)"));
    if (!path.isEmpty()) swarmCertificatePath_->setText(path);
}

void MoraInnovationHub::browseSwarmPrivateKey()
{
    const QString path = QFileDialog::getOpenFileName(this,
        QStringLiteral("Локальный приватный TLS ключ"), {}, QStringLiteral("PEM private keys (*.pem *.key);;All files (*)"));
    if (!path.isEmpty()) swarmPrivateKeyPath_->setText(path);
}

void MoraInnovationHub::browseSwarmPeerCertificate()
{
    const QString path = QFileDialog::getOpenFileName(this,
        QStringLiteral("Сертификат закреплённого peer"), {}, QStringLiteral("PEM certificates (*.pem *.crt *.cer);;All files (*)"));
    if (!path.isEmpty()) swarmPeerCertificatePath_->setText(path);
}

void MoraInnovationHub::toggleSwarmListener()
{
    if (!swarmService_) return;
    if (swarmService_->isListening()) {
        swarmService_->stopListening();
        swarmListenButton_->setText(QStringLiteral("Открыть порт (mTLS)"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Запустить Swarm listener"),
        QStringLiteral("Открыть TCP-порт %1 на сетевых интерфейсах? Входящие соединения принимаются только с peer-сертификатом, совпадающим с закреплённым fingerprint.")
            .arg(swarmPort_->value()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;

    QString error;
    if (!swarmService_->startListening(swarmCertificatePath_->text().trimmed(),
        swarmPrivateKeyPath_->text().trimmed(), swarmPeerCertificatePath_->text().trimmed(),
        static_cast<quint16>(swarmPort_->value()), &error)) {
        setStatus(peerStatus_, QStringLiteral("Swarm listener не запущен: %1").arg(error));
        return;
    }
    swarmListenButton_->setText(QStringLiteral("Остановить listener"));
}

void MoraInnovationHub::sendSwarmHandoff()
{
    if (!swarmService_) return;
    const QString host = swarmHost_->text().trimmed();
    const quint16 port = static_cast<quint16>(swarmPort_->value());
    if (host.isEmpty()) {
        setStatus(peerStatus_, QStringLiteral("Укажи адрес peer вручную; автоматический поиск устройств отключён."));
        return;
    }

    QJsonObject profile;
    profile.insert(QStringLiteral("sleep_profile"), sleepProfile_->currentText());
    profile.insert(QStringLiteral("chameleon_profile"), chameleonProfile_->currentText());
    const qint64 focusLeft = std::max<qint64>(0,
        focusRunning_ ? focusStartedWithMs_ - focusClock_.elapsed() : focusRemainingMs_);
    profile.insert(QStringLiteral("focus_remaining_seconds"), static_cast<double>(focusLeft / 1000));

    QJsonObject message;
    message.insert(QStringLiteral("schema"), QStringLiteral("dak.mora.swarm.handoff.v1"));
    message.insert(QStringLiteral("message_id"), QUuid::createUuid().toString(QUuid::WithoutBraces));
    message.insert(QStringLiteral("created_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    message.insert(QStringLiteral("transport"), QStringLiteral("mutual-tls-one-shot"));
    message.insert(QStringLiteral("profile"), profile);

    if (!MoraSwarmPeerService::validateHandoff(message)) {
        setStatus(peerStatus_, QStringLiteral("Local handoff metadata failed its schema policy."));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Передать Mora-профиль"),
        QStringLiteral("Отправить только UI-профиль и оставшееся время focus на %1:%2 по mutual TLS? Файлы и пути не включаются.")
            .arg(host).arg(port),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;

    QString error;
    if (!swarmService_->sendHandoff(host, port,
        swarmCertificatePath_->text().trimmed(),
        swarmPrivateKeyPath_->text().trimmed(),
        swarmPeerCertificatePath_->text().trimmed(),
        message, &error)) {
        setStatus(peerStatus_, QStringLiteral("Swarm handoff не доставлен: %1").arg(error));
        return;
    }
    setStatus(peerStatus_, QStringLiteral("Peer подтвердил приём metadata-only handoff."));
}

void MoraInnovationHub::exportOfflineHandoff()
{
    const QString target = QFileDialog::getSaveFileName(this, QStringLiteral("Сохранить offline handoff"),
        QStringLiteral("mora-handoff.json"), QStringLiteral("JSON (*.json)"));
    if (target.isEmpty()) return;
    const qint64 focusLeft = std::max<qint64>(0, focusRunning_ ? focusStartedWithMs_ - focusClock_.elapsed() : focusRemainingMs_);
    QJsonObject profile;
    profile.insert(QStringLiteral("sleep_profile"), sleepProfile_->currentText());
    profile.insert(QStringLiteral("chameleon_profile"), chameleonProfile_->currentText());
    profile.insert(QStringLiteral("focus_remaining_seconds"), static_cast<double>(focusLeft / 1000));
    QJsonObject root;
    root.insert(QStringLiteral("schema"), QStringLiteral("dak.mora.offline-handoff.v1"));
    root.insert(QStringLiteral("created_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    root.insert(QStringLiteral("profile"), profile);
    root.insert(QStringLiteral("transport"), QStringLiteral("manual-file-transfer-only"));
    root.insert(QStringLiteral("peer_discovery"), false);
    root.insert(QStringLiteral("files_included"), false);
    root.insert(QStringLiteral("absolute_paths_included"), false);
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (bytes.size() > static_cast<qsizetype>(MORA_INNOVATION_MAX_CONTEXT_BYTES)) {
        setStatus(peerStatus_, QStringLiteral("Offline bundle exceeded the context limit; not saved."));
        return;
    }
    QString error;
    if (!writeAtomically(target, bytes, &error)) {
        QMessageBox::warning(this, QStringLiteral("Offline handoff"), error);
        return;
    }
    setStatus(peerStatus_, QStringLiteral("Offline bundle saved. No device discovery or network transfer occurred."));
}
