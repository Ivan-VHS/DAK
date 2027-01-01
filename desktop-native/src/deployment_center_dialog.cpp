#include "deployment_center_dialog.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimer>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QGraphicsDropShadowEffect>
#include <QUrl>

#include <algorithm>

namespace {

class GlassPanel final : public QFrame {
public:
    explicit GlassPanel(QWidget *parent = nullptr)
        : QFrame(parent)
    {
        setObjectName(QStringLiteral("glassPanel"));
        setFrameShape(QFrame::NoFrame);
        setAttribute(Qt::WA_TranslucentBackground);
        setAutoFillBackground(false);
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF bounds = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
        QPainterPath shape;
        shape.addRoundedRect(bounds, 18.0, 18.0);

        QLinearGradient material(bounds.topLeft(), bounds.bottomRight());
        material.setColorAt(0.0, QColor(255, 255, 255, 34));
        material.setColorAt(0.35, QColor(255, 255, 255, 17));
        material.setColorAt(1.0, QColor(255, 255, 255, 9));
        painter.fillPath(shape, material);

        QLinearGradient edge(bounds.topLeft(), bounds.bottomLeft());
        edge.setColorAt(0.0, QColor(255, 255, 255, 96));
        edge.setColorAt(0.35, QColor(255, 255, 255, 30));
        edge.setColorAt(1.0, QColor(255, 255, 255, 17));
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QBrush(edge), 1.0));
        painter.drawPath(shape);

        painter.save();
        painter.setClipPath(shape);
        QLinearGradient reflection(bounds.topLeft(), QPointF(bounds.left() + 160.0, bounds.top() + 100.0));
        reflection.setColorAt(0.0, QColor(255, 255, 255, 21));
        reflection.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter.fillRect(QRectF(bounds.left(), bounds.top(), bounds.width(), 92.0), reflection);
        painter.restore();
    }
};

void addDepth(QWidget *widget, int blur = 28, int yOffset = 12)
{
    auto *shadow = new QGraphicsDropShadowEffect(widget);
    shadow->setBlurRadius(blur);
    shadow->setOffset(0, yOffset);
    shadow->setColor(QColor(0, 0, 0, 150));
    widget->setGraphicsEffect(shadow);
}

QLabel *makeEyebrow(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("deploymentEyebrow"));
    label->setWordWrap(true);
    return label;
}

QLabel *makeHeading(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("deploymentHeading"));
    label->setWordWrap(true);
    return label;
}

QLabel *makeBody(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("deploymentBody"));
    label->setWordWrap(true);
    return label;
}

QPushButton *makeButton(const QString &text, QWidget *parent, bool primary = false)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(primary
        ? QStringLiteral("deploymentPrimary")
        : QStringLiteral("deploymentSecondary"));
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(42);
    return button;
}

GlassPanel *makePanel(QWidget *parent, QVBoxLayout **layoutOut = nullptr)
{
    auto *panel = new GlassPanel(parent);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(9);
    addDepth(panel);
    if (layoutOut != nullptr) {
        *layoutOut = layout;
    }
    return panel;
}

QString humanBytes(quint64 bytes)
{
    constexpr quint64 kib = 1024;
    constexpr quint64 mib = kib * 1024;
    constexpr quint64 gib = mib * 1024;

    if (bytes >= gib) {
        return QStringLiteral("%1 GiB").arg(
            static_cast<double>(bytes) / static_cast<double>(gib), 0, 'f', 1);
    }
    if (bytes >= mib) {
        return QStringLiteral("%1 MiB").arg(
            static_cast<double>(bytes) / static_cast<double>(mib), 0, 'f', 1);
    }
    if (bytes >= kib) {
        return QStringLiteral("%1 KiB").arg(
            static_cast<double>(bytes) / static_cast<double>(kib), 0, 'f', 1);
    }
    return QStringLiteral("%1 B").arg(bytes);
}

bool runReadOnlyCommand(
    const QString &program,
    const QStringList &arguments,
    int timeoutMs,
    QString *output,
    QString *error)
{
    QProcess process;
    process.setProgram(program);
    process.setArguments(arguments);
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start();

    if (!process.waitForStarted(2500)) {
        if (error != nullptr) {
            *error = process.errorString();
        }
        return false;
    }
    if (!process.waitForFinished(timeoutMs)) {
        process.terminate();
        if (!process.waitForFinished(500)) {
            process.kill();
            process.waitForFinished(500);
        }
        if (error != nullptr) {
            *error = QStringLiteral("The command timed out and was stopped.");
        }
        return false;
    }

    if (output != nullptr) {
        *output = QString::fromLocal8Bit(process.readAllStandardOutput());
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        if (error != nullptr) {
            *error = QStringLiteral("The command returned exit code %1.")
                .arg(process.exitCode());
        }
        return false;
    }
    return true;
}

QString trustedSystemExecutable(const QString &name)
{
#if defined(Q_OS_LINUX)
    const QStringList systemDirectories{
        QStringLiteral("/usr/bin"),
        QStringLiteral("/usr/sbin"),
        QStringLiteral("/bin"),
        QStringLiteral("/sbin")
    };
    for (const QString &directory : systemDirectories) {
        const QFileInfo candidate(QDir(directory).filePath(name));
        if (!candidate.exists() || !candidate.isFile() || !candidate.isExecutable()) {
            continue;
        }

        const QString canonicalPath = candidate.canonicalFilePath();
        if (canonicalPath.isEmpty()) {
            continue;
        }
        const QFileInfo executable(canonicalPath);
        if (!executable.exists() || !executable.isFile()
            || !executable.isExecutable() || executable.ownerId() != 0) {
            continue;
        }

        const QFile::Permissions permissions = executable.permissions();
        if (permissions.testFlag(QFile::WriteGroup)
            || permissions.testFlag(QFile::WriteOther)) {
            continue;
        }

        const QString canonicalDirectory = QFileInfo(canonicalPath).absolutePath();
        if (!systemDirectories.contains(canonicalDirectory)) {
            continue;
        }
        return canonicalPath;
    }
#else
    Q_UNUSED(name);
#endif
    return {};
}

QString readinessValue(bool ready, const QString &yes, const QString &no)
{
    return ready ? yes : no;
}

} // namespace

DeploymentCenterDialog::DeploymentCenterDialog(
    const QString &repositoryRoot,
    QWidget *parent)
    : QDialog(parent),
      repositoryRoot_(QFileInfo(repositoryRoot).canonicalFilePath())
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(QStringLiteral("Duck · Deployment Center"));
    setMinimumSize(900, 660);
    resize(1220, 850);
    setModal(false);
    setObjectName(QStringLiteral("deploymentCenterDialog"));
    setStyleSheet(QStringLiteral(R"(
        QDialog#deploymentCenterDialog {
            color: #F8F8F5;
            background: qlineargradient(x1:0,y1:0,x2:1,y2:1,
                stop:0 #080B10, stop:0.48 #111923, stop:1 #08090D);
        }
        QWidget { color: #F4F5F6; font-family: "Segoe UI", "Noto Sans", sans-serif; }
        QTabWidget::pane {
            border: 1px solid rgba(255,255,255,32);
            border-radius: 16px;
            background: rgba(9,13,19,174);
            top: -1px;
        }
        QTabBar::tab {
            color: rgba(255,255,255,170);
            background: rgba(255,255,255,13);
            border: 1px solid rgba(255,255,255,24);
            border-radius: 11px;
            padding: 11px 17px;
            margin: 5px 5px 10px 0;
            min-width: 112px;
            font-weight: 700;
        }
        QTabBar::tab:selected {
            color: #151515;
            background: #FFD900;
            border-color: #FFE86B;
        }
        QTabBar::tab:hover:!selected { background: rgba(255,255,255,31); }
        QLabel#deploymentEyebrow {
            color: #FFE16A;
            font-size: 9pt;
            font-weight: 800;
            letter-spacing: 2px;
        }
        QLabel#deploymentHeading {
            color: #FFFFFF;
            font-size: 15pt;
            font-weight: 800;
        }
        QLabel#deploymentBody {
            color: rgba(245,247,250,205);
            font-size: 10pt;
            line-height: 1.35;
        }
        QLabel#deploymentValue {
            color: #FFFFFF;
            font-size: 11pt;
            font-weight: 750;
        }
        QLabel#deploymentMuted {
            color: rgba(232,237,243,142);
            font-size: 9pt;
        }
        QLabel#deploymentWarning {
            color: #FFE16A;
            background: rgba(255,217,0,22);
            border: 1px solid rgba(255,217,0,82);
            border-radius: 10px;
            padding: 12px;
        }
        QFrame#deploymentHero {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:1,
                stop:0 rgba(255,255,255,32),
                stop:0.55 rgba(255,255,255,13),
                stop:1 rgba(255,255,255,7));
            border: 1px solid rgba(255,255,255,70);
            border-radius: 21px;
        }
        QComboBox, QListWidget, QPlainTextEdit {
            color: #F4F5F6;
            background: rgba(7,10,15,198);
            border: 1px solid rgba(255,255,255,48);
            border-radius: 10px;
            padding: 9px;
            selection-background-color: rgba(255,217,0,190);
            selection-color: #111111;
        }
        QComboBox { min-height: 25px; }
        QComboBox QAbstractItemView {
            color: #F4F5F6;
            background: #121923;
            border: 1px solid rgba(255,217,0,100);
            selection-background-color: #806D00;
        }
        QListWidget::item { padding: 10px; border-bottom: 1px solid rgba(255,255,255,18); }
        QListWidget::item:selected { background: rgba(255,217,0,38); border-radius: 7px; }
        QPlainTextEdit { selection-background-color: #FFD900; }
        QPushButton#deploymentPrimary {
            color: #111111;
            background: qlineargradient(x1:0,y1:0,x2:0,y2:1,
                stop:0 #FFE66B, stop:1 #E8C900);
            border: 1px solid #FFF09A;
            border-radius: 11px;
            padding: 9px 17px;
            font-weight: 850;
        }
        QPushButton#deploymentPrimary:hover { background: #FFF09A; }
        QPushButton#deploymentPrimary:disabled {
            color: #747474;
            background: #4A4A43;
            border-color: #66665B;
        }
        QPushButton#deploymentSecondary {
            color: #FFFFFF;
            background: rgba(255,255,255,14);
            border: 1px solid rgba(255,255,255,55);
            border-radius: 11px;
            padding: 9px 17px;
            font-weight: 700;
        }
        QPushButton#deploymentSecondary:hover {
            background: rgba(255,255,255,29);
            border-color: rgba(255,217,0,155);
        }
        QScrollArea { border: 0; background: transparent; }
        QScrollArea QWidget { background: transparent; }
    )"));

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(22, 20, 22, 22);
    outer->setSpacing(15);

    auto *hero = new QFrame(this);
    hero->setObjectName(QStringLiteral("deploymentHero"));
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(23, 18, 23, 18);
    heroLayout->setSpacing(18);

    auto *brandColumn = new QVBoxLayout;
    brandColumn->setSpacing(4);
    brandColumn->addWidget(makeEyebrow(QStringLiteral("DUCK OS  /  SYSTEM CONTROL"), hero));
    auto *title = new QLabel(QStringLiteral("Deployment Center"), hero);
    title->setStyleSheet(QStringLiteral("font-size:27pt;font-weight:900;color:#FFFFFF;"));
    brandColumn->addWidget(title);
    brandColumn->addWidget(makeBody(
        QStringLiteral("Install · Startup · Packages · Recovery"), hero));
    heroLayout->addLayout(brandColumn, 1);

    auto *rightColumn = new QVBoxLayout;
    auto *badge = new QLabel(QStringLiteral("MORA  /  NATIVE PANEL"), hero);
    badge->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    badge->setStyleSheet(QStringLiteral(
        "color:#FFE16A;font-size:9pt;font-weight:850;letter-spacing:2px;"));
    auto *date = new QLabel(QDateTime::currentDateTime().toString(
        QStringLiteral("ddd  ·  dd MMM yyyy  ·  HH:mm")), hero);
    date->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    date->setObjectName(QStringLiteral("deploymentMuted"));
    rightColumn->addWidget(badge);
    rightColumn->addWidget(date);
    heroLayout->addLayout(rightColumn);
    addDepth(hero, 36, 15);
    outer->addWidget(hero);

    tabs_ = new QTabWidget(this);
    tabs_->addTab(buildOverviewPage(), QStringLiteral("OVERVIEW"));
    tabs_->addTab(buildInstallerPage(), QStringLiteral("INSTALL & REPAIR"));
    tabs_->addTab(buildBootPage(), QStringLiteral("STARTUP"));
    tabs_->addTab(buildPackagesPage(), QStringLiteral("PACKAGES"));
    outer->addWidget(tabs_, 1);

    auto *footer = new QHBoxLayout;
    footer->addWidget(makeEyebrow(QStringLiteral("NATIVE QT 6  ·  LOCAL SYSTEM DATA"), this));
    footer->addStretch(1);
    auto *closeButton = makeButton(QStringLiteral("CLOSE"), this);
    closeButton->setMaximumWidth(120);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::close);
    footer->addWidget(closeButton);
    outer->addLayout(footer);

    refreshOverview();
    refreshPackageCatalog();
    const QString applicationData = QStandardPaths::writableLocation(
        QStandardPaths::AppLocalDataLocation);
    const QString dataRoot = applicationData.isEmpty()
        ? QDir::home().filePath(QStringLiteral(".local/share/DuckOS"))
        : applicationData;
    packageStoreRoot_ = QDir(dataRoot).filePath(QStringLiteral("package-root"));
    if (packageStoreRootLabel_ != nullptr) {
        packageStoreRootLabel_->setText(
            QStringLiteral("User package root: %1").arg(packageStoreRoot_));
    }
    packageManagerScript_ = findPackageManagerScript();
    pythonInterpreter_ = QStandardPaths::findExecutable(QStringLiteral("python3"));
    if (pythonInterpreter_.isEmpty()) {
        pythonInterpreter_ = QStandardPaths::findExecutable(QStringLiteral("python"));
    }
    refreshInstalledPackages();
    updatePackageControls();
    updateBootControls();
    QTimer::singleShot(0, this, [this] { refreshBootInventory(); });
}

void DeploymentCenterDialog::open(const QString &repositoryRoot, QWidget *parent)
{
    auto *dialog = new DeploymentCenterDialog(repositoryRoot, parent);
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

QWidget *DeploymentCenterDialog::buildOverviewPage()
{
    auto *page = new QWidget(tabs_);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(12, 15, 12, 14);
    layout->setSpacing(13);

    auto *summary = makeBody(
        QStringLiteral("One place to inspect the boot chain, open the existing installer, "
                       "choose the next UEFI boot entry and review locally declared packages."),
        page);
    layout->addWidget(summary);

    auto *gridHost = new QWidget(page);
    auto *grid = new QGridLayout(gridHost);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(12);

    const auto addStatusCard = [grid](int row, int column, const QString &heading,
                                      QLabel **valueTarget, const QString &initial,
                                      const QString &detail) {
        QVBoxLayout *cardLayout = nullptr;
        auto *card = makePanel(grid->parentWidget(), &cardLayout);
        cardLayout->addWidget(makeEyebrow(heading, card));
        auto *value = makeHeading(initial, card);
        value->setObjectName(QStringLiteral("deploymentValue"));
        cardLayout->addWidget(value);
        cardLayout->addWidget(makeBody(detail, card));
        if (valueTarget != nullptr) {
            *valueTarget = value;
        }
        grid->addWidget(card, row, column);
    };

    addStatusCard(0, 0, QStringLiteral("BOOT IMAGE"),
        &bootloaderLabel_, QStringLiteral("Checking repository"),
        QStringLiteral("Pinned Limine toolchain and x86_64 image builder."));
    addStatusCard(0, 1, QStringLiteral("INSTALLER"),
        &installerLabel_, QStringLiteral("Checking installer"),
        QStringLiteral("Live installer, reviewed storage plan and backup workflow."));
    addStatusCard(1, 0, QStringLiteral("CURRENT SESSION"),
        &runtimeLabel_, QStringLiteral("Host session"),
        QStringLiteral("The Qt shell reports the host environment; it does not infer that the DAK kernel is running."));
    addStatusCard(1, 1, QStringLiteral("KERNEL BOUNDARY"),
        &kernelBoundaryLabel_, QStringLiteral("Stage 1 · experimental"),
        QStringLiteral("The current Stage 1 path does not yet launch initramfs /init or a kernel-owned Mora session."));
    layout->addWidget(gridHost);

    QVBoxLayout *warningLayout = nullptr;
    auto *warning = makePanel(page, &warningLayout);
    warningLayout->addWidget(makeEyebrow(QStringLiteral("IMPORTANT MATURITY BOUNDARY"), warning));
    warningLayout->addWidget(new QLabel(
        QStringLiteral("An ISO that boots to the Stage 1 marker is not yet a daily-use desktop OS. "
                       "The current kernel validates the newc initramfs but does not unpack it, "
                       "mount a VFS, create PID 1, schedule user processes or launch the desktop. "
                       "The Live installer is a separate user-space installation path."),
        warning));
    layout->addWidget(warning);
    layout->addStretch(1);
    return page;
}

QWidget *DeploymentCenterDialog::buildInstallerPage()
{
    auto *page = new QWidget(tabs_);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(12, 15, 12, 14);
    layout->setSpacing(13);

    QVBoxLayout *installerLayout = nullptr;
    auto *installerCard = makePanel(page, &installerLayout);
    installerLayout->addWidget(makeEyebrow(QStringLiteral("EXISTING LIVE INSTALLER"), installerCard));
    installerLayout->addWidget(makeHeading(QStringLiteral("Install alongside an existing OS"), installerCard));
    installerLayout->addWidget(makeBody(
        QStringLiteral("The current installer already inventories disks, plans an add-only GPT installation, "
                       "requires a separate backup drive, revalidates disk identity before writing and keeps "
                       "existing Windows/Linux boot entries. Launching it opens the reviewed installer flow; "
                       "this panel does not write to disks itself."), installerCard));

    installerStatusLabel_ = makeBody(QStringLiteral("Checking available installer entry point…"), installerCard);
    installerStatusLabel_->setObjectName(QStringLiteral("deploymentMuted"));
    installerLayout->addWidget(installerStatusLabel_);

    auto *actions = new QHBoxLayout;
    auto *launch = makeButton(QStringLiteral("OPEN DUCK INSTALLER"), installerCard, true);
    connect(launch, &QPushButton::clicked, this, [this] { launchInstaller(); });
    auto *guide = makeButton(QStringLiteral("INSTALLATION GUIDE"), installerCard);
    connect(guide, &QPushButton::clicked, this, [this] { openInstallationGuide(); });
    actions->addWidget(launch);
    actions->addWidget(guide);
    actions->addStretch(1);
    installerLayout->addLayout(actions);
    layout->addWidget(installerCard);

    QVBoxLayout *usbLayout = nullptr;
    auto *usbCard = makePanel(page, &usbLayout);
    usbLayout->addWidget(makeEyebrow(QStringLiteral("USB / LIVE MEDIA"), usbCard));
    usbLayout->addWidget(makeHeading(QStringLiteral("Build and verify the installation medium"), usbCard));
    usbLayout->addWidget(makeBody(
        QStringLiteral("The repository provides boot/build-iso.sh for the experimental BIOS/UEFI image "
                       "and boot/test-qemu.sh for the documented QEMU smoke path. Build the ISO on a "
                       "supported Linux development host, verify its checksum, then use a trusted USB "
                       "writer and select the correct removable device explicitly. The desktop does not "
                       "auto-select or overwrite a USB disk."), usbCard));
    auto *readme = makeButton(QStringLiteral("OPEN BOOT BUILD README"), usbCard);
    connect(readme, &QPushButton::clicked, this, [this] {
        const QString path = QDir(repositoryRoot_).filePath(QStringLiteral("boot/README.md"));
        if (!QFileInfo(path).isFile() || !QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
            showMessage(QStringLiteral("Boot documentation"),
                QStringLiteral("The boot README could not be opened from this package root."), true);
        }
    });
    usbLayout->addWidget(readme, 0, Qt::AlignLeft);
    layout->addWidget(usbCard);
    layout->addStretch(1);
    return page;
}

QWidget *DeploymentCenterDialog::buildBootPage()
{
    auto *page = new QWidget(tabs_);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(12, 15, 12, 14);
    layout->setSpacing(13);

    QVBoxLayout *bootLayout = nullptr;
    auto *bootCard = makePanel(page, &bootLayout);
    bootLayout->addWidget(makeEyebrow(QStringLiteral("UEFI FIRMWARE BOOT ENTRIES"), bootCard));
    bootLayout->addWidget(makeHeading(QStringLiteral("Choose the next operating system"), bootCard));
    bootLayout->addWidget(makeBody(
        QStringLiteral("On Linux UEFI sessions, this tool reads efibootmgr and can set only BootNext. "
                       "BootNext affects the next firmware boot attempt; it does not reorder BootOrder "
                       "or remove another operating system. BIOS, non-Linux and non-UEFI sessions are read-only here."),
        bootCard));

    bootCurrentLabel_ = makeBody(QStringLiteral("Current entry: not checked"), bootCard);
    bootNextLabel_ = makeBody(QStringLiteral("Next entry: not checked"), bootCard);
    bootLayout->addWidget(bootCurrentLabel_);
    bootLayout->addWidget(bootNextLabel_);

    bootEntryCombo_ = new QComboBox(bootCard);
    bootEntryCombo_->setMinimumHeight(42);
    bootEntryCombo_->setToolTip(QStringLiteral("Select a Boot#### entry that appeared in the latest firmware inventory."));
    bootLayout->addWidget(bootEntryCombo_);

    auto *buttons = new QHBoxLayout;
    refreshBootButton_ = makeButton(QStringLiteral("REFRESH INVENTORY"), bootCard);
    scheduleBootButton_ = makeButton(QStringLiteral("USE ON NEXT START"), bootCard, true);
    connect(refreshBootButton_, &QPushButton::clicked, this, [this] { refreshBootInventory(); });
    connect(scheduleBootButton_, &QPushButton::clicked, this, [this] { scheduleNextBoot(); });
    buttons->addWidget(refreshBootButton_);
    buttons->addWidget(scheduleBootButton_);
    buttons->addStretch(1);
    bootLayout->addLayout(buttons);

    bootFeedbackLabel_ = makeBody(
        QStringLiteral("No firmware change has been requested."), bootCard);
    bootFeedbackLabel_->setObjectName(QStringLiteral("deploymentMuted"));
    bootLayout->addWidget(bootFeedbackLabel_);
    layout->addWidget(bootCard);

    QVBoxLayout *policyLayout = nullptr;
    auto *policy = makePanel(page, &policyLayout);
    policyLayout->addWidget(makeEyebrow(QStringLiteral("SAFE BOOT POLICY"), policy));
    policyLayout->addWidget(makeBody(
        QStringLiteral("• This panel never formats disks or edits partition tables.\n"
                       "• It never deletes Boot#### entries.\n"
                       "• It never changes BootOrder; only the one-shot BootNext field can be requested.\n"
                       "• Every request re-reads the current firmware inventory and asks for confirmation.\n"
                       "• If the requested entry disappears or changes, the operation is denied."),
        policy));
    layout->addWidget(policy);
    layout->addStretch(1);
    return page;
}

QWidget *DeploymentCenterDialog::buildPackagesPage()
{
    auto *page = new QWidget(tabs_);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(12, 15, 12, 14);
    layout->setSpacing(13);

    auto *packageTabs = new QTabWidget(page);
    packageTabs->setDocumentMode(true);
    layout->addWidget(packageTabs, 1);

    // Development/build catalogue. This view never executes build recipes.
    auto *catalogPage = new QWidget(packageTabs);
    auto *catalogPageLayout = new QVBoxLayout(catalogPage);
    catalogPageLayout->setContentsMargins(0, 8, 0, 0);
    QVBoxLayout *catalogLayout = nullptr;
    auto *catalogCard = makePanel(catalogPage, &catalogLayout);
    catalogLayout->addWidget(makeEyebrow(QStringLiteral("BUILD CATALOG"), catalogCard));
    catalogLayout->addWidget(makeHeading(
        QStringLiteral("Inspect the package and build inventory"), catalogCard));
    catalogLayout->addWidget(makeBody(
        QStringLiteral("This repository catalog describes build targets and application components. "
                       "It is not a binary package repository. CMake recipes are shown as metadata and "
                       "are never executed from this screen."), catalogCard));

    auto *content = new QHBoxLayout;
    packageList_ = new QListWidget(catalogCard);
    packageList_->setMinimumWidth(260);
    packageList_->setMaximumWidth(430);
    packageDetails_ = new QPlainTextEdit(catalogCard);
    packageDetails_->setReadOnly(true);
    packageDetails_->setPlaceholderText(
        QStringLiteral("Select a package to inspect its local metadata."));
    content->addWidget(packageList_, 1);
    content->addWidget(packageDetails_, 2);
    catalogLayout->addLayout(content, 1);

    packageStatusLabel_ = makeBody(
        QStringLiteral("Loading package catalog…"), catalogCard);
    packageStatusLabel_->setObjectName(QStringLiteral("deploymentMuted"));
    catalogLayout->addWidget(packageStatusLabel_);
    connect(packageList_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0 || row >= packages_.size()) {
            packageDetails_->clear();
            return;
        }
        const auto &package = packages_.at(row);
        QStringList lines;
        lines << QStringLiteral("%1  /  %2").arg(package.name, package.id);
        lines << QStringLiteral("Type: %1").arg(package.type);
        lines << QStringLiteral("Description: %1").arg(package.description.isEmpty()
            ? QStringLiteral("No description supplied.") : package.description);
        if (!package.buildSystem.isEmpty()) {
            lines << QStringLiteral("Build system: %1").arg(package.buildSystem);
        }
        if (!package.buildTarget.isEmpty()) {
            lines << QStringLiteral("Build target: %1").arg(package.buildTarget);
        }
        if (!package.sourceDirectory.isEmpty()) {
            lines << QStringLiteral("Source directory: %1").arg(package.sourceDirectory);
        }
        lines << QStringLiteral("Declared installable: %1").arg(
            package.declaredInstallable ? QStringLiteral("yes") : QStringLiteral("no"));
        lines << QStringLiteral("Published artifact with SHA-256: %1").arg(
            package.hasPublishedArtifact ? QStringLiteral("present") : QStringLiteral("not present"));
        lines << QString();
        lines << QStringLiteral("This build catalog is inspection-only.");
        packageDetails_->setPlainText(lines.join(QLatin1Char('\n')));
    });
    catalogPageLayout->addWidget(catalogCard, 1);

    auto *refreshCatalog = makeButton(
        QStringLiteral("RELOAD BUILD CATALOG"), catalogPage);
    connect(refreshCatalog, &QPushButton::clicked, this,
        [this] { refreshPackageCatalog(); });
    catalogPageLayout->addWidget(refreshCatalog, 0, Qt::AlignLeft);
    packageTabs->addTab(catalogPage, QStringLiteral("BUILD CATALOG"));

    // The existing dakpkg backend runs only against an application-owned root.
    auto *storePage = new QWidget(packageTabs);
    auto *storePageLayout = new QVBoxLayout(storePage);
    storePageLayout->setContentsMargins(0, 8, 0, 0);
    QVBoxLayout *storeLayout = nullptr;
    auto *storeCard = makePanel(storePage, &storeLayout);
    storeLayout->addWidget(makeEyebrow(
        QStringLiteral("LOCAL DAK PACKAGE STORE"), storeCard));
    storeLayout->addWidget(makeHeading(
        QStringLiteral("Install, verify and remove local package archives"), storeCard));
    storeLayout->addWidget(makeBody(
        QStringLiteral("Uses the existing native/pkg/dakpkg.py backend with no shell and no "
                       "privilege escalation. Packages are staged in this user's private application "
                       "data root, never in the live system root. SHA-256 validates file integrity; "
                       "it does not authenticate the publisher. Do not use untrusted archives."), storeCard));

    packageStoreRootLabel_ = makeBody(
        QStringLiteral("User package root: %1").arg(packageStoreRoot_), storeCard);
    packageStoreRootLabel_->setObjectName(QStringLiteral("deploymentMuted"));
    packageStoreRootLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    storeLayout->addWidget(packageStoreRootLabel_);

    installedPackageList_ = new QListWidget(storeCard);
    installedPackageList_->setMinimumHeight(230);
    installedPackageList_->setSelectionMode(QAbstractItemView::SingleSelection);
    installedPackageList_->setToolTip(
        QStringLiteral("Packages stored under this user's Duck package staging root."));
    storeLayout->addWidget(installedPackageList_, 1);

    auto *actions = new QHBoxLayout;
    installPackageButton_ = makeButton(
        QStringLiteral("INSTALL ARCHIVE"), storeCard, true);
    refreshInstalledPackagesButton_ = makeButton(
        QStringLiteral("REFRESH"), storeCard);
    verifyPackageButton_ = makeButton(
        QStringLiteral("VERIFY SELECTED"), storeCard);
    removePackageButton_ = makeButton(
        QStringLiteral("REMOVE SELECTED"), storeCard);
    connect(installPackageButton_, &QPushButton::clicked, this,
        [this] { installPackageArchive(); });
    connect(refreshInstalledPackagesButton_, &QPushButton::clicked, this,
        [this] { refreshInstalledPackages(); });
    connect(verifyPackageButton_, &QPushButton::clicked, this,
        [this] { verifySelectedPackage(); });
    connect(removePackageButton_, &QPushButton::clicked, this,
        [this] { removeSelectedPackage(); });
    actions->addWidget(installPackageButton_);
    actions->addWidget(refreshInstalledPackagesButton_);
    actions->addWidget(verifyPackageButton_);
    actions->addWidget(removePackageButton_);
    storeLayout->addLayout(actions);

    connect(installedPackageList_, &QListWidget::currentItemChanged, this,
        [this](QListWidgetItem *, QListWidgetItem *) { updatePackageControls(); });

    packageStoreStatusLabel_ = makeBody(
        QStringLiteral("Checking dakpkg and the user package root…"), storeCard);
    packageStoreStatusLabel_->setObjectName(QStringLiteral("deploymentMuted"));
    storeLayout->addWidget(packageStoreStatusLabel_);
    storePageLayout->addWidget(storeCard, 1);
    packageTabs->addTab(storePage, QStringLiteral("LOCAL PACKAGE STORE"));
    return page;
}

QString DeploymentCenterDialog::findPackageManagerScript() const
{
    const QFileInfo rootInfo(repositoryRoot_);
    const QString candidate = QDir(repositoryRoot_).filePath(
        QStringLiteral("native/pkg/dakpkg.py"));
    const QFileInfo scriptInfo(candidate);
    if (rootInfo.canonicalFilePath().isEmpty()
        || !scriptInfo.exists() || !scriptInfo.isFile() || scriptInfo.isSymLink()) {
        return {};
    }

    const QString canonical = scriptInfo.canonicalFilePath();
    const QString relative = QDir(rootInfo.canonicalFilePath()).relativeFilePath(canonical);
    if (relative == QStringLiteral("..")
        || relative.startsWith(QStringLiteral("../"))
        || QDir::isAbsolutePath(relative)) {
        return {};
    }
    return canonical;
}

void DeploymentCenterDialog::refreshInstalledPackages()
{
    if (installedPackageList_ == nullptr || packageStoreStatusLabel_ == nullptr) {
        return;
    }
    if (packageManagerScript_.isEmpty() || pythonInterpreter_.isEmpty()) {
        installedPackageList_->clear();
        packageStoreStatusLabel_->setText(
            QStringLiteral("dakpkg unavailable: a verified repository script and Python 3 are required."));
        updatePackageControls();
        return;
    }
    runPackageManager({QStringLiteral("list")}, QStringLiteral("Listing installed packages"));
}

void DeploymentCenterDialog::installPackageArchive()
{
    const QString archivePath = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Select a DAK package archive"),
        QDir::homePath(),
        QStringLiteral("DAK packages (*.tar *.tar.gz *.tgz);;All files (*)"));
    if (archivePath.isEmpty()) {
        return;
    }

    const QFileInfo archiveInfo(archivePath);
    if (!archiveInfo.exists() || !archiveInfo.isFile() || archiveInfo.isSymLink()
        || archiveInfo.size() <= 0
        || archiveInfo.size() > 512LL * 1024LL * 1024LL) {
        showMessage(QStringLiteral("Package archive rejected"),
            QStringLiteral("Select a regular, non-symlink archive no larger than 512 MiB."), true);
        return;
    }

    const QString confirmation = QStringLiteral(
        "Install this package archive into the current user's staging root?\n\n"
        "File: %1\nCompressed size: %2\nTarget root: %3\n\n"
        "No system files, EFI entries or live OS packages will be modified.")
        .arg(archiveInfo.fileName(),
             humanBytes(static_cast<quint64>(archiveInfo.size())),
             packageStoreRoot_);
    if (QMessageBox::warning(
            this, QStringLiteral("Confirm local package installation"),
            confirmation, QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    runPackageManager(
        {QStringLiteral("install"), archiveInfo.canonicalFilePath()},
        QStringLiteral("Installing into the user package store"));
}

void DeploymentCenterDialog::verifySelectedPackage()
{
    if (installedPackageList_ == nullptr
        || installedPackageList_->currentItem() == nullptr) {
        return;
    }
    const QString name = installedPackageList_->currentItem()
        ->data(Qt::UserRole).toString();
    if (name.isEmpty()) {
        return;
    }
    runPackageManager(
        {QStringLiteral("verify"), name},
        QStringLiteral("Verifying package files"));
}

void DeploymentCenterDialog::removeSelectedPackage()
{
    if (installedPackageList_ == nullptr
        || installedPackageList_->currentItem() == nullptr) {
        return;
    }

    const auto *item = installedPackageList_->currentItem();
    const QString name = item->data(Qt::UserRole).toString();
    const QString version = item->data(Qt::UserRole + 1).toString();
    if (name.isEmpty() || version.isEmpty()) {
        return;
    }

    const QString message = QStringLiteral(
        "Remove %1 %2 from this user's Duck package staging root?\n\n"
        "Only the selected staged version and its registry record are affected.")
        .arg(name, version);
    if (QMessageBox::warning(
            this, QStringLiteral("Confirm local package removal"),
            message, QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    runPackageManager(
        {QStringLiteral("remove"), name, version},
        QStringLiteral("Removing the selected staged package"));
}

void DeploymentCenterDialog::runPackageManager(
    const QStringList &commandArguments,
    const QString &actionLabel)
{
    if (packageProcess_ != nullptr
        && packageProcess_->state() != QProcess::NotRunning) {
        return;
    }
    if (packageManagerScript_.isEmpty() || pythonInterpreter_.isEmpty()) {
        packageStoreStatusLabel_->setText(
            QStringLiteral("Package manager unavailable: repository script or Python 3 is missing."));
        updatePackageControls();
        return;
    }

    if (!QDir().mkpath(packageStoreRoot_)) {
        packageStoreStatusLabel_->setText(
            QStringLiteral("Cannot create the per-user package staging root."));
        updatePackageControls();
        return;
    }
    const QFileInfo rootInfo(packageStoreRoot_);
    if (!rootInfo.isDir() || rootInfo.isSymLink()
        || rootInfo.canonicalFilePath().isEmpty()) {
        packageStoreStatusLabel_->setText(
            QStringLiteral("Package root failed the local directory safety check."));
        updatePackageControls();
        return;
    }

    auto *process = new QProcess(this);
    packageProcess_ = process;
    process->setProgram(pythonInterpreter_);
    QStringList arguments{
        packageManagerScript_,
        QStringLiteral("--root"),
        rootInfo.canonicalFilePath()
    };
    arguments.append(commandArguments);
    process->setArguments(arguments);
    process->setWorkingDirectory(QFileInfo(packageManagerScript_).absolutePath());
    process->setProcessChannelMode(QProcess::MergedChannels);
    packageStoreStatusLabel_->setText(actionLabel + QStringLiteral("…"));
    updatePackageControls();

    const bool isListCommand = !commandArguments.isEmpty()
        && commandArguments.first() == QStringLiteral("list");
    connect(process, &QProcess::finished, this,
        [this, process, isListCommand, actionLabel](int exitCode, QProcess::ExitStatus status) {
            const QString output = QString::fromLocal8Bit(
                process->readAllStandardOutput()).trimmed();

            if (packageProcess_ == process) {
                packageProcess_.clear();
            }

            if (isListCommand) {
                installedPackageList_->clear();
                if (status == QProcess::NormalExit && exitCode == 0) {
                    const QStringList lines = output.split(
                        QLatin1Char('\n'), Qt::SkipEmptyParts);
                    for (const QString &lineValue : lines) {
                        const QString line = lineValue.trimmed();
                        if (line.isEmpty()
                            || line == QStringLiteral("no packages installed")) {
                            continue;
                        }
                        const qsizetype separator = line.indexOf(QLatin1Char(' '));
                        if (separator <= 0 || separator >= line.size() - 1) {
                            continue;
                        }
                        const QString name = line.left(separator).trimmed();
                        const QString version = line.mid(separator + 1).trimmed();
                        if (name.isEmpty() || version.isEmpty()) {
                            continue;
                        }
                        auto *item = new QListWidgetItem(
                            QStringLiteral("%1  ·  %2").arg(name, version),
                            installedPackageList_);
                        item->setData(Qt::UserRole, name);
                        item->setData(Qt::UserRole + 1, version);
                    }
                    packageStoreStatusLabel_->setText(
                        QStringLiteral("%1 package version(s) in the per-user staging store.")
                            .arg(installedPackageList_->count()));
                } else {
                    packageStoreStatusLabel_->setText(
                        QStringLiteral("Package inventory failed: %1").arg(output));
                }
            } else if (status == QProcess::NormalExit && exitCode == 0) {
                packageStoreStatusLabel_->setText(
                    QStringLiteral("%1\n%2").arg(actionLabel, output));
                QTimer::singleShot(0, this, [this] { refreshInstalledPackages(); });
            } else {
                packageStoreStatusLabel_->setText(
                    QStringLiteral("%1 failed (exit %2): %3")
                        .arg(actionLabel).arg(exitCode).arg(output));
            }

            process->deleteLater();
            updatePackageControls();
        });
    connect(process, &QProcess::errorOccurred, this,
        [this, process](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart) {
                return;
            }
            if (packageProcess_ == process) {
                packageProcess_.clear();
            }
            packageStoreStatusLabel_->setText(
                QStringLiteral("Could not start dakpkg: %1").arg(process->errorString()));
            process->deleteLater();
            updatePackageControls();
        });
    process->start();
    updatePackageControls();
}

void DeploymentCenterDialog::updatePackageControls()
{
    const bool busy = packageProcess_ != nullptr
        && packageProcess_->state() != QProcess::NotRunning;
    const bool available = !packageManagerScript_.isEmpty()
        && !pythonInterpreter_.isEmpty();

    if (installPackageButton_ != nullptr) {
        installPackageButton_->setEnabled(available && !busy);
    }
    if (refreshInstalledPackagesButton_ != nullptr) {
        refreshInstalledPackagesButton_->setEnabled(available && !busy);
    }
    const bool hasSelection = installedPackageList_ != nullptr
        && installedPackageList_->currentItem() != nullptr;
    if (verifyPackageButton_ != nullptr) {
        verifyPackageButton_->setEnabled(available && !busy && hasSelection);
    }
    if (removePackageButton_ != nullptr) {
        removePackageButton_->setEnabled(available && !busy && hasSelection);
    }
}

void DeploymentCenterDialog::refreshOverview()
{
    const auto exists = [this](const QString &relativePath) {
        return QFileInfo(QDir(repositoryRoot_).filePath(relativePath)).isFile();
    };

    const bool isoBuilder = exists(QStringLiteral("boot/build-iso.sh"));
    const bool limineConfig = exists(QStringLiteral("boot/limine.conf"));
    const bool installerBackend = exists(QStringLiteral("tools/installer/duck_installer_backend.py"));
    const bool installerGui = exists(QStringLiteral("tools/installer/duck_installer_gui.py"));
    const bool initramfs = exists(QStringLiteral("native/initramfs/root/init"));

    if (bootloaderLabel_ != nullptr) {
        bootloaderLabel_->setText(readinessValue(
            isoBuilder && limineConfig,
            QStringLiteral("Limine · ISO builder present"),
            QStringLiteral("Boot build inputs incomplete")));
    }
    if (installerLabel_ != nullptr) {
        installerLabel_->setText(readinessValue(
            installerBackend && installerGui,
            QStringLiteral("Live installer · user-space"),
            QStringLiteral("Installer source incomplete")));
    }
    if (runtimeLabel_ != nullptr) {
        runtimeLabel_->setText(QSysInfo::prettyProductName().isEmpty()
            ? QSysInfo::kernelType() + QLatin1Char(' ') + QSysInfo::kernelVersion()
            : QSysInfo::prettyProductName());
    }
    if (kernelBoundaryLabel_ != nullptr) {
        kernelBoundaryLabel_->setText(initramfs
            ? QStringLiteral("Stage 1 · initramfs validated, not executed")
            : QStringLiteral("Stage 1 · initramfs source missing"));
    }
}

void DeploymentCenterDialog::refreshBootInventory()
{
    bootInventory_ = {};
    bootEntryCombo_->clear();

#if defined(Q_OS_LINUX)
    const bool uefi = QFileInfo::exists(QStringLiteral("/sys/firmware/efi"));
    const QString program = trustedSystemExecutable(QStringLiteral("efibootmgr"));
    if (!uefi) {
        bootInventory_.error = QStringLiteral("This session does not expose a UEFI firmware interface.");
    } else if (program.isEmpty()) {
        bootInventory_.error = QStringLiteral("efibootmgr is not installed. The firmware inventory is unavailable.");
    } else {
        QString output;
        QString error;
        if (runReadOnlyCommand(program, {QStringLiteral("-v")}, 4000, &output, &error)) {
            bootInventory_ = dak::deployment::parseEfiBootManagerOutput(output, true, true);
        } else {
            bootInventory_.supported = true;
            bootInventory_.uefi = true;
            bootInventory_.error = error;
        }
    }
#else
    bootInventory_.error = QStringLiteral(
        "Firmware switching is not enabled on this host platform. This panel is read-only.");
#endif

    if (bootCurrentLabel_ != nullptr) {
        bootCurrentLabel_->setText(
            QStringLiteral("Current entry: %1").arg(
                bootInventory_.bootCurrent.isEmpty()
                    ? QStringLiteral("not reported")
                    : bootInventory_.bootCurrent));
    }
    if (bootNextLabel_ != nullptr) {
        bootNextLabel_->setText(
            QStringLiteral("Next entry: %1").arg(
                bootInventory_.bootNext.isEmpty()
                    ? QStringLiteral("not scheduled")
                    : bootInventory_.bootNext));
    }

    for (const auto &entry : bootInventory_.entries) {
        const QString suffix = entry.active ? QStringLiteral("  ·  active") : QString();
        bootEntryCombo_->addItem(
            QStringLiteral("%1  ·  %2%3").arg(entry.id, entry.label, suffix),
            entry.id);
    }
    if (!bootInventory_.error.isEmpty() && bootFeedbackLabel_ != nullptr) {
        bootFeedbackLabel_->setText(bootInventory_.error);
    } else if (bootFeedbackLabel_ != nullptr) {
        bootFeedbackLabel_->setText(QStringLiteral("Firmware inventory refreshed from efibootmgr -v."));
    }
    updateBootControls();
}

void DeploymentCenterDialog::refreshPackageCatalog()
{
    packageList_->clear();
    packageDetails_->clear();
    packages_.clear();

    const QString path = QDir(repositoryRoot_).filePath(
        QStringLiteral(".ivhs-package-manager/catalog.json"));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        packageStatusLabel_->setText(
            QStringLiteral("Package catalog unavailable: %1").arg(file.errorString()));
        return;
    }

    QString error;
    packages_ = dak::deployment::parsePackageCatalog(file.readAll(), &error);
    if (!error.isEmpty()) {
        packageStatusLabel_->setText(error);
        return;
    }

    for (const auto &package : packages_) {
        packageList_->addItem(QStringLiteral("%1\n%2  ·  %3")
            .arg(package.name, package.id, package.type));
    }

    packageStatusLabel_->setText(
        QStringLiteral("%1 catalog entries loaded. Build recipes are metadata, not installable OS packages.")
            .arg(packages_.size()));
    if (!packages_.isEmpty()) {
        packageList_->setCurrentRow(0);
    }
}

void DeploymentCenterDialog::launchInstaller()
{
    const QString launcher = dak::deployment::findInstallerLauncher(repositoryRoot_);
    if (launcher.isEmpty()) {
        showMessage(QStringLiteral("Duck Installer unavailable"),
            QStringLiteral("Neither /usr/bin/duck-installer nor the repository launcher was found. "
                           "Use the documented Live image installation workflow."), true);
        return;
    }

#if defined(Q_OS_LINUX)
    const QString rootHelper = QStringLiteral("/usr/lib/duck-installer/duck-installer-root");
    if (!QFileInfo(launcher).filePath().startsWith(QStringLiteral("/usr/bin/"))
        && !QFileInfo(rootHelper).isExecutable()) {
        showMessage(QStringLiteral("Live installer helper unavailable"),
            QStringLiteral("The repository launcher is present, but the privileged Live helper is not installed. "
                           "Boot the Duck Live image to perform installation. No disk operation was attempted."),
            true);
        return;
    }
    QString program = launcher;
    QStringList arguments;
    if (!QFileInfo(launcher).isExecutable()) {
        program = QStandardPaths::findExecutable(QStringLiteral("sh"));
        if (program.isEmpty()) {
            showMessage(QStringLiteral("Duck Installer unavailable"),
                QStringLiteral("The installer launcher is not executable and /bin/sh was not found."), true);
            return;
        }
        arguments.push_back(launcher);
    }
    qint64 processId = 0;
    if (!QProcess::startDetached(program, arguments, repositoryRoot_, &processId)) {
        showMessage(QStringLiteral("Duck Installer failed to start"),
            QStringLiteral("The installer process could not be launched. No disk operation was attempted."), true);
        return;
    }
    if (installerStatusLabel_ != nullptr) {
        installerStatusLabel_->setText(
            QStringLiteral("Installer process started (PID %1). Review its own disk plan and confirmation.")
                .arg(processId));
    }
#else
    Q_UNUSED(launcher);
    showMessage(QStringLiteral("Duck Installer unavailable"),
        QStringLiteral("The current dual-boot installer backend is qualified for its Linux Live environment. "
                       "This host platform is not supported by that installer entry point."), true);
#endif
}

void DeploymentCenterDialog::openInstallationGuide()
{
    const QString path = QDir(repositoryRoot_).filePath(
        QStringLiteral("tools/installer/README.md"));
    const QString fallback = QDir(repositoryRoot_).filePath(
        QStringLiteral("boot/README.md"));
    const QString selected = QFileInfo(path).isFile() ? path : fallback;
    if (!QFileInfo(selected).isFile()
        || !QDesktopServices::openUrl(QUrl::fromLocalFile(selected))) {
        showMessage(QStringLiteral("Installation guide"),
            QStringLiteral("The local installation guide could not be opened."), true);
    }
}

void DeploymentCenterDialog::scheduleNextBoot()
{
#if defined(Q_OS_LINUX)
    if (bootProcess_ != nullptr && bootProcess_->state() != QProcess::NotRunning) {
        return;
    }

    const QString id = bootEntryCombo_->currentData().toString();
    if (!dak::deployment::canSelectNextBoot(bootInventory_, id)) {
        showMessage(QStringLiteral("Boot entry unavailable"),
            QStringLiteral("Refresh the UEFI inventory and select an entry that is still present."), true);
        return;
    }

    const auto selected = std::find_if(
        bootInventory_.entries.cbegin(), bootInventory_.entries.cend(),
        [&id](const dak::deployment::BootEntry &entry) { return entry.id == id; });
    if (selected == bootInventory_.entries.cend()) {
        return;
    }

    const QString firmwareTool = trustedSystemExecutable(QStringLiteral("efibootmgr"));
    const QString privilegeTool = trustedSystemExecutable(QStringLiteral("pkexec"));
    if (firmwareTool.isEmpty() || privilegeTool.isEmpty()) {
        showMessage(QStringLiteral("Firmware update unavailable"),
            QStringLiteral("Both efibootmgr and pkexec are required. No firmware setting was changed."), true);
        return;
    }

    QString freshOutput;
    QString probeError;
    if (!runReadOnlyCommand(firmwareTool, {QStringLiteral("-v")}, 4000,
                            &freshOutput, &probeError)) {
        showMessage(QStringLiteral("Firmware inventory changed"),
            QStringLiteral("Could not re-read boot entries before the request: %1").arg(probeError), true);
        return;
    }
    const auto freshInventory =
        dak::deployment::parseEfiBootManagerOutput(freshOutput, true, true);
    if (!dak::deployment::canSelectNextBoot(freshInventory, id)) {
        refreshBootInventory();
        showMessage(QStringLiteral("Boot entry changed"),
            QStringLiteral("The selected entry is no longer present in the current firmware inventory. "
                           "Nothing was changed; select an entry again."), true);
        return;
    }

    const auto freshSelected = std::find_if(
        freshInventory.entries.cbegin(), freshInventory.entries.cend(),
        [&id](const dak::deployment::BootEntry &entry) { return entry.id == id; });
    if (freshSelected == freshInventory.entries.cend()
        || freshSelected->label != selected->label) {
        refreshBootInventory();
        showMessage(QStringLiteral("Boot entry identity changed"),
            QStringLiteral("The firmware label no longer matches the reviewed entry. No change was made."), true);
        return;
    }

    const QString message = QStringLiteral(
        "Set %1 (%2) as the one-time next boot entry?\n\n"
        "This does not change BootOrder or delete any operating system. "
        "The change applies to the next firmware boot attempt.")
        .arg(freshSelected->label, freshSelected->id);
    if (QMessageBox::warning(this, QStringLiteral("Confirm next boot"),
            message, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    auto *process = new QProcess(this);
    bootProcess_ = process;
    process->setProgram(privilegeTool);
    process->setArguments({
        firmwareTool,
        QStringLiteral("--bootnext"),
        id
    });
    process->setProcessChannelMode(QProcess::MergedChannels);

    scheduleBootButton_->setEnabled(false);
    bootFeedbackLabel_->setText(
        QStringLiteral("Waiting for authorization and firmware response…"));

    connect(process, &QProcess::finished, this,
        [this, process, id](int exitCode, QProcess::ExitStatus status) {
            const QString output = QString::fromLocal8Bit(process->readAllStandardOutput()).trimmed();
            if (status == QProcess::NormalExit && exitCode == 0) {
                bootFeedbackLabel_->setText(
                    QStringLiteral("BootNext request accepted for entry %1. Refreshing firmware inventory…")
                        .arg(id));
                refreshBootInventory();
            } else {
                const QString details = output.isEmpty()
                    ? process->errorString()
                    : output;
                bootFeedbackLabel_->setText(
                    QStringLiteral("BootNext was not confirmed: %1").arg(details));
            }
            if (bootProcess_ == process) {
                bootProcess_.clear();
            }
            process->deleteLater();
            updateBootControls();
        });

    connect(process, &QProcess::errorOccurred, this,
        [this, process](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                bootFeedbackLabel_->setText(
                    QStringLiteral("Could not start the authorized efibootmgr request."));
                if (bootProcess_ == process) {
                    bootProcess_.clear();
                }
                process->deleteLater();
                updateBootControls();
            }
        });
    process->start();
    if (!process->waitForStarted(2500)) {
        const QString detail = process->errorString();
        if (bootProcess_ == process) {
            bootProcess_.clear();
        }
        process->deleteLater();
        bootFeedbackLabel_->setText(
            QStringLiteral("The privileged helper did not start: %1").arg(detail));
        updateBootControls();
    }
#else
    showMessage(QStringLiteral("Unsupported operation"),
        QStringLiteral("Setting a one-time UEFI boot entry is only enabled for Linux UEFI sessions."), true);
#endif
}

void DeploymentCenterDialog::updateBootControls()
{
    const bool processBusy = bootProcess_ != nullptr
        && bootProcess_->state() != QProcess::NotRunning;
    const QString selectedId = bootEntryCombo_ != nullptr
        ? bootEntryCombo_->currentData().toString()
        : QString();
    const bool canSchedule = dak::deployment::canSelectNextBoot(bootInventory_, selectedId);

    if (scheduleBootButton_ != nullptr) {
        scheduleBootButton_->setEnabled(canSchedule && !processBusy);
    }
    if (refreshBootButton_ != nullptr) {
        refreshBootButton_->setEnabled(!processBusy);
    }
}

void DeploymentCenterDialog::showMessage(
    const QString &title,
    const QString &message,
    bool isError)
{
    if (isError) {
        QMessageBox::warning(this, title, message);
    } else {
        QMessageBox::information(this, title, message);
    }
}
