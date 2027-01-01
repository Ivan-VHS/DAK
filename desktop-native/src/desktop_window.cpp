#include "desktop_window.hpp"
#include "native_apps.hpp"
#include "mora_layout_contract.h"

#include <algorithm>
#include <QApplication>
#include <QAbstractButton>
#include <QButtonGroup>
#include <QComboBox>
#include <QCheckBox>
#include <QSignalBlocker>
#include <QDateTime>
#include <QDialog>
#include <QFrame>
#include <QColor>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QScrollArea>
#include <QStyle>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QWidget>

namespace {
struct ShellPalette {
    const char *page, *surface, *text, *muted, *border, *cta, *onCta, *hover;
};
constexpr std::array<ShellPalette, 9> kShellPalettes{{
    {"#0A0B0E","#212225","#FFFFFF","#B6B6B7","#2F3033","#FFB800","#000000","#EBA900"},
    {"#0D1B2A","#222F3E","#FFFFFF","#B6BBBF","#2F3B49","#FF6B35","#000000","#FF7745"},
    {"#11221B","#283730","#FFFFFF","#B8BDBB","#36443D","#F2A900","#000000","#F3B014"},
    {"#F8FAFC","#E1E3E7","#000000","#4A4B4C","#D3D6DA","#0066FF","#FFFFFF","#1472FF"},
    {"#FAF6F0","#E4E0DB","#000000","#4B4A48","#D8D4CF","#D94E34","#000000","#DC5C44"},
    {"#EEF4F2","#D8DFDE","#000000","#474949","#CBD3D3","#FF4F5E","#000000","#FF5D6B"},
    {"#06121E","#1C2933","#FFFFFF","#B4B8BC","#2A3640","#00E5A8","#000000","#00D39B"},
    {"#1B1026","#31273A","#FFFFFF","#BBB7BE","#3F3547","#F5B700","#000000","#E1A800"},
    {"#0C0F0D","#232624","#FFFFFF","#B6B7B6","#313432","#A3E635","#000000","#96D431"}
}};
const ShellPalette &shellPalette(int index) {
    const int safe = std::clamp(index, 0, static_cast<int>(kShellPalettes.size()) - 1);
    return kShellPalettes[static_cast<std::size_t>(safe)];
}
QString cardStyle(int index) {
    const auto &p = shellPalette(index);
    return QStringLiteral(
        "QFrame#appCard { background:#111315; border:1px solid #34373D; border-radius:12px; }"
        "QFrame#appCard:hover { border:1px solid #665600; background:#1A1C20; }"
        "QLabel#appName { color:#F5F5F5; font-size:14px; font-weight:700; }"
        "QLabel#appState { color:#D8DADF; font-size:10px; }"
        "QLabel#appState[availability=\"ready\"] { color:#66C58A; }"
        "QLabel#appState[availability=\"planned\"] { color:#D8DADF; }"
        "QLabel#appDescription { color:#B8BBC1; font-size:11px; }"
        "QPushButton#launchButton { background:#FFD700; color:#050505; border:0; border-radius:8px; padding:8px 14px; font-weight:700; min-height:20px; }"
        "QPushButton#launchButton:hover { background:#FFE36A; }"
        "QPushButton#launchButton:focus { border:2px solid #FFFFFF; }");
}

bool applicationBelongsToWorkspace(const ApplicationInfo &application, const QString &workspaceId)
{
    const QString category = application.category.toCaseFolded();
    const QString id = application.id.toCaseFolded();

    if (workspaceId == QStringLiteral("home")) return true;
    if (workspaceId == QStringLiteral("studio")) {
        return category == QStringLiteral("productivity")
            || category == QStringLiteral("multimedia")
            || category == QStringLiteral("developer tools")
            || id.contains(QStringLiteral("reaper"))
            || id.contains(QStringLiteral("pytyliki"))
            || id.contains(QStringLiteral("oplague"))
            || id.contains(QStringLiteral("ventusample"));
    }
    if (workspaceId == QStringLiteral("play")) {
        return category == QStringLiteral("games")
            || id.contains(QStringLiteral("illidia"))
            || id.contains(QStringLiteral("game"));
    }
    if (workspaceId == QStringLiteral("system")) {
        return category == QStringLiteral("system")
            || category == QStringLiteral("tools")
            || category == QStringLiteral("utilities")
            || id.contains(QStringLiteral("security"))
            || id.contains(QStringLiteral("hardware"))
            || id.contains(QStringLiteral("driver"))
            || id.contains(QStringLiteral("settings"));
    }
    return false;
}
}

QString desktopStyle()
{
    accentColor_ = configuredAccent();
    setWindowTitle(QStringLiteral("Mora · DAK Native Desktop"));
    resize(1440, 900);
    setMinimumSize(720, 520);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background:#050505; color:#FFFFFF; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:#141414; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:8px; padding:8px; }"
        "QPushButton { background:#1F1F1F; color:#FFFFFF; border:1px solid #4A4A4A; border-radius:8px; padding:8px 12px; }"
        "QPushButton:hover { border-color:#FFE600; }"
        "QPushButton:checked { background:#2B2400; color:#FFE600; border-color:#FFE600; }"
        "QScrollArea { border:0; }"));
    buildUi();
    QSettings settings;
    const QString savedTheme = settings.value(QStringLiteral("ui/natural-triad"),
        QStringLiteral("triad-1-volcanic-amber")).toString();
    const int savedIndex = theme_->findData(savedTheme);
    theme_->setCurrentIndex(savedIndex >= 0 ? savedIndex : 0);
    applyTheme();
}

bool DesktopWindow::shellContractSatisfied() const
{
    return findChild<QWidget *>(QStringLiteral("topSystemBar")) != nullptr
        && findChild<QWidget *>(QStringLiteral("leftAppRail")) != nullptr
        && findChild<QWidget *>(QStringLiteral("workspaceCanvas")) != nullptr
        && findChild<QWidget *>(QStringLiteral("rightOrbitRail")) != nullptr
        && findChild<QWidget *>(QStringLiteral("dockBar")) != nullptr
        && workspaceSelector_ != nullptr && workspaceSelector_->count() == 4
        && pinnedGrid_ != nullptr && grid_ != nullptr && gridHost_ != nullptr
        && findChild<QPushButton *>(QStringLiteral("startButton")) != nullptr;
}

void DesktopWindow::buildUi()
{
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
    auto *root = new QWidget(this);
    rootLayout_ = new QVBoxLayout(root);
    rootLayout_->setContentsMargins(32, 24, 32, 20);
    rootLayout_->setSpacing(18);

    auto *top = new QHBoxLayout;
    top->setSpacing(14);
    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK CONTINUUM"), root);
    brand->setObjectName(QStringLiteral("brandLabel"));
    continuumStatus_ = new QLabel(QStringLiteral("CONTINUUM / INITIALIZING"), root);
    continuumStatus_->setObjectName(QStringLiteral("statusPill"));
    clock_ = new QLabel(root);
    clock_->setObjectName(QStringLiteral("desktopClock"));
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(continuumStatus_);
    top->addSpacing(18);
    top->addWidget(clock_);
    focusButton_ = new QPushButton(QStringLiteral("Фокус"), root);
    focusButton_->setCheckable(true);
    focusButton_->setMinimumSize(92, 44);
    top->addSpacing(12);
    top->addWidget(focusButton_);
    rootLayout_->addLayout(top);

    headline_ = new QLabel(QStringLiteral("СПОКОЙНОЕ РАБОЧЕЕ ПРОСТРАНСТВО"), root);
    headline_->setStyleSheet(QStringLiteral("font-size:10px; font-weight:800; letter-spacing:2px; color:#F5EED6;"));
    subtitle_ = new QLabel(QStringLiteral("Чистая рабочая поверхность · локальные пространства · быстрый доступ к инструментам"), root);
    subtitle_->setStyleSheet(QStringLiteral("color:#D4D4D4;"));
    rootLayout_->addWidget(headline_);
    rootLayout_->addWidget(subtitle_);

    workspaceBar_ = new QWidget(root);
    auto *workspaceLayout = new QHBoxLayout(workspaceBar_);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(8);
    workspaceGroup_ = new QButtonGroup(this);
    workspaceGroup_->setExclusive(true);
    const QList<QPair<QString, QString>> workspaces{
        {QStringLiteral("Главная"), QStringLiteral("home")},
        {QStringLiteral("Студия"), QStringLiteral("studio")},
        {QStringLiteral("Игры"), QStringLiteral("play")},
        {QStringLiteral("Система"), QStringLiteral("system")}
    };
    for (const auto &entry : workspaces) {
        auto *button = new QPushButton(entry.first, workspaceBar_);
        button->setCheckable(true);
        button->setMinimumHeight(44);
        button->setProperty("workspaceId", entry.second);
        workspaceGroup_->addButton(button);
        workspaceLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = entry.second] {
            setWorkspace(id);
        });
        if (entry.second == activeWorkspace_) button->setChecked(true);
    }
    workspaceLayout->addStretch();
    rootLayout_->addWidget(workspaceBar_);

    auto *chronoRow = new QHBoxLayout;
    auto *chronoConsent = new QCheckBox(
        QStringLiteral("CHRONO-SYNAPSE · разрешить локальные интервалы событий внутри DAK"),
        root);
    chronoConsent->setStyleSheet(QStringLiteral("color:#dddddd; font-size:16px;"));
    chronoStatus_ = new QLabel(QStringLiteral("OFF · события не собираются"), root);
    chronoStatus_->setStyleSheet(QStringLiteral("color:#a1a1a1; font-size:14px;"));
    chronoRow->addWidget(chronoConsent);
    chronoRow->addStretch();
    chronoRow->addWidget(chronoStatus_);
    layout->addLayout(chronoRow);
    connect(chronoConsent, &QCheckBox::toggled, this, [this, chronoConsent](bool enabled) {
        if (!enabled) {
            chronoSession_.stop();
            chronoStatus_->setText(QStringLiteral("OFF · буфер очищен"));
            return;
        }
        if (!chronoSession_.start()) {
            const QSignalBlocker blocker(chronoConsent);
            chronoConsent->setChecked(false);
            chronoStatus_->setText(QStringLiteral("UNAVAILABLE · локальная сессия не запущена"));
            return;
        }
        chronoStatus_->setText(QStringLiteral("ON · только тип события и интервалы · без содержимого"));
    });

    auto *toolbar = new QHBoxLayout;
    search_ = new QLineEdit(root);
    search_->setPlaceholderText(QStringLiteral("Найти приложение…"));
    search_->setMinimumHeight(44);
    category_ = new QComboBox(root);
    category_->setMinimumHeight(44);
    category_->addItems({QStringLiteral("Все приложения"), QStringLiteral("System"), QStringLiteral("Developer Tools"),
                         QStringLiteral("Productivity"), QStringLiteral("Multimedia"), QStringLiteral("Games"),
                         QStringLiteral("Tools"), QStringLiteral("Applications"), QStringLiteral("Utilities")});
    toolbar->addWidget(search_, 1);
    toolbar->addWidget(category_);
    rootLayout_->addLayout(toolbar);

    auto *contextActions = new QHBoxLayout;
    undoViewButton_ = new QPushButton(QStringLiteral("↶  Отменить вид"), root);
    redoViewButton_ = new QPushButton(QStringLiteral("↷  Повторить вид"), root);
    auto *saveViewButton = new QPushButton(QStringLiteral("Снимок вида"), root);
    restoreViewButton_ = new QPushButton(QStringLiteral("Вернуть снимок"), root);
    auto *intentButton = new QPushButton(QStringLiteral("Намерение…"), root);
    auto *privacyButton = new QPushButton(QStringLiteral("Потоки данных"), root);
    contextActions->addWidget(undoViewButton_);
    contextActions->addWidget(redoViewButton_);
    contextActions->addWidget(saveViewButton);
    contextActions->addWidget(restoreViewButton_);
    contextActions->addWidget(intentButton);
    contextActions->addWidget(privacyButton);
    contextActions->addStretch();
    layout->addLayout(contextActions);

    connect(undoViewButton_, &QPushButton::clicked, this, [this] { undoViewChange(); });
    connect(redoViewButton_, &QPushButton::clicked, this, [this] { redoViewChange(); });
    connect(saveViewButton, &QPushButton::clicked, this, [this] { saveViewSnapshot(); });
    connect(restoreViewButton_, &QPushButton::clicked, this, [this] { restoreViewSnapshot(); });
    connect(intentButton, &QPushButton::clicked, this, [this] { previewIntent(); });
    connect(privacyButton, &QPushButton::clicked, this, [this] { showPrivacyDeclarations(); });
    refreshViewActions();

    auto *catalogHeading = new QHBoxLayout;
    auto *catalogLabel = new QLabel(QStringLiteral("ПРИЛОЖЕНИЯ"), root);
    catalogLabel->setObjectName(QStringLiteral("sectionTitle"));
    status_ = new QLabel(root);
    status_->setObjectName(QStringLiteral("catalogStatus"));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    rootLayout_->addLayout(catalogHeading);

    auto *content = new QHBoxLayout;
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(18);

    auto *scroll = new QScrollArea(root);
    scroll->setObjectName(QStringLiteral("appScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    gridHost_ = new QWidget(scroll);
    gridHost_->setObjectName(QStringLiteral("appGridHost"));
    grid_ = new QGridLayout(gridHost_);
    grid_->setContentsMargins(2, 2, 8, 8);
    grid_->setHorizontalSpacing(18);
    grid_->setVerticalSpacing(18);
    scroll->setWidget(gridHost_);
    content->addWidget(scroll, 1);

    auto *contextCard = new QFrame(root);
    contextCard->setObjectName(QStringLiteral("contextRail"));
    contextCard->setMinimumWidth(210);
    contextCard->setMaximumWidth(260);
    contextCard->setStyleSheet(QStringLiteral(
        "QFrame#contextRail { background:#111111; border:1px solid #343434; border-radius:12px; }"
        "QLabel { background:transparent; border:0; }"));
    auto *contextLayout = new QVBoxLayout(contextCard);
    contextLayout->setContentsMargins(16, 16, 16, 16);
    contextLayout->setSpacing(10);
    contextTitle_ = new QLabel(QStringLiteral("Главная"), contextCard);
    contextTitle_->setStyleSheet(QStringLiteral("font-size:16px; font-weight:700; color:#FFFFFF;"));
    contextSummary_ = new QLabel(contextCard);
    contextSummary_->setWordWrap(true);
    contextSummary_->setStyleSheet(QStringLiteral("font-size:11px; color:#FFE600;"));
    contextBody_ = new QLabel(contextCard);
    contextBody_->setWordWrap(true);
    contextBody_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    contextBody_->setStyleSheet(QStringLiteral("font-size:12px; color:#D4D4D4;"));
    contextLayout->addWidget(contextTitle_);
    contextLayout->addWidget(contextSummary_);
    contextLayout->addWidget(contextBody_, 1);
    contextPanel_ = contextCard;
    content->addWidget(contextPanel_);
    rootLayout_->addLayout(content, 1);

    auto *dockScroll = new QScrollArea(root);
    dockScroll->setWidgetResizable(true);
    dockScroll->setFrameShape(QFrame::NoFrame);
    dockScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    dockScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    dockHost_ = new QWidget(dockScroll);
    auto *dock = new QHBoxLayout(dockHost_);
    dock->setContentsMargins(6, 4, 6, 4);
    dock->setSpacing(8);
    const auto addDockButton = [dock, root, this](const QString &title, const QString &id) {
        auto *button = new QPushButton(title, dockHost_);
        button->setMinimumSize(88, 44);
        QObject::connect(button, &QPushButton::clicked, root, [root, id] {
            auto *window = qobject_cast<DesktopWindow *>(root->window());
            if (window) window->openApplication(id);
        });
        dock->addWidget(button);
    };
    addDockButton(QStringLiteral("Files"), QStringLiteral("files"));
    addDockButton(QStringLiteral("Notes"), QStringLiteral("notes"));
    addDockButton(QStringLiteral("Calculator"), QStringLiteral("calculator"));
    addDockButton(QStringLiteral("Settings"), QStringLiteral("setupup"));
    addDockButton(QStringLiteral("System"), QStringLiteral("sestem"));
    dock->addStretch();
    dockScroll->setWidget(dockHost_);
    dockScroll->setMinimumHeight(58);
    dockScroll->setMaximumHeight(66);
    rootLayout_->addWidget(dockScroll);

    setCentralWidget(root);
    connect(search_, &QLineEdit::textChanged, this, &DesktopWindow::rebuildGrid);
    connect(category_, &QComboBox::currentTextChanged, this, &DesktopWindow::rebuildGrid);
    connect(focusButton_, &QPushButton::toggled, this, &DesktopWindow::setFocusMode);

    auto *canvas = new QFrame(root);
    canvas->setObjectName(QStringLiteral("workspaceCanvas"));
    auto *canvasLayout = new QVBoxLayout(canvas);
    canvasLayout->setContentsMargins(6, 4, 6, 4);
    canvasLayout->setSpacing(12);

    auto *canvasHeading = new QHBoxLayout;
    auto *headingCopy = new QVBoxLayout;
    headingCopy->setSpacing(3);
    workspaceHeading_ = new QLabel(QStringLiteral("Добро пожаловать домой"), canvas);
    workspaceHeading_->setObjectName(QStringLiteral("workspaceHeading"));
    auto *subtitle = new QLabel(
        QStringLiteral("Приложения, инструменты и рабочие пространства Duck — в одном месте."),
        canvas);
    subtitle->setObjectName(QStringLiteral("mutedText"));
    subtitle->setWordWrap(true);
    headingCopy->addWidget(workspaceHeading_);
    headingCopy->addWidget(subtitle);
    canvasHeading->addLayout(headingCopy, 1);

    auto *focusMode = new QPushButton(QStringLiteral("Режим фокуса"), canvas);
    focusMode->setObjectName(QStringLiteral("quietButton"));
    focusMode->setMinimumHeight(40);
    focusMode->setCheckable(true);
    focusMode->setAccessibleName(QStringLiteral("Переключить режим фокуса"));
    canvasHeading->addWidget(focusMode, 0, Qt::AlignRight | Qt::AlignVCenter);
    canvasLayout->addLayout(canvasHeading);

    auto *hero = new QFrame(canvas);
    hero->setObjectName(QStringLiteral("heroCard"));
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(22, 18, 22, 18);
    heroLayout->setSpacing(16);
    auto *heroCopy = new QVBoxLayout;
    heroCopy->setSpacing(6);
    heroCopy->addWidget(makeEyebrow(QStringLiteral("MORA  /  РАБОЧАЯ СРЕДА"), hero));
    auto *heroTitle = new QLabel(QStringLiteral("Всё нужное — под рукой."), hero);
    heroTitle->setObjectName(QStringLiteral("heroTitle"));
    auto *heroText = new QLabel(
        QStringLiteral("Открывайте нативные приложения, переключайте рабочие профили и держите важные инструменты рядом."),
        hero);
    heroText->setObjectName(QStringLiteral("heroCopy"));
    heroText->setWordWrap(true);
    heroCopy->addWidget(heroTitle);
    heroCopy->addWidget(heroText);
    heroLayout->addLayout(heroCopy, 1);

    auto *heroActions = new QVBoxLayout;
    auto *catalogButton = new QPushButton(QStringLiteral("Открыть каталог"), hero);
    catalogButton->setObjectName(QStringLiteral("primaryButton"));
    catalogButton->setMinimumSize(148, 44);
    connect(catalogButton, &QPushButton::clicked, this, [this] { showLauncher(); });
    auto *overviewButton = new QPushButton(QStringLiteral("Обзор окон"), hero);
    overviewButton->setObjectName(QStringLiteral("quietButton"));
    overviewButton->setMinimumSize(148, 42);
    connect(overviewButton, &QPushButton::clicked, this, [this] { showLauncher(); });
    heroActions->addWidget(catalogButton);
    heroActions->addWidget(overviewButton);
    heroLayout->addLayout(heroActions);
    canvasLayout->addWidget(hero, 0);

    auto *catalogHeader = new QHBoxLayout;
    auto *catalogTitle = new QLabel(QStringLiteral("Приложения"), canvas);
    catalogTitle->setObjectName(QStringLiteral("sectionTitle"));
    catalogHeader->addWidget(catalogTitle);
    status_ = new QLabel(canvas);
    status_->setObjectName(QStringLiteral("mutedText"));
    catalogHeader->addStretch();
    catalogHeader->addWidget(status_);
    canvasLayout->addLayout(catalogHeader);

    auto *filters = new QHBoxLayout;
    filters->setSpacing(6);
    category_ = new QComboBox(canvas);
    category_->setObjectName(QStringLiteral("categoryFilter"));
    category_->addItems({
        QStringLiteral("Все приложения"),
        QStringLiteral("System"),
        QStringLiteral("Developer Tools"),
        QStringLiteral("Productivity"),
        QStringLiteral("Multimedia"),
        QStringLiteral("Games"),
        QStringLiteral("Tools"),
        QStringLiteral("Applications"),
        QStringLiteral("Utilities")
    });
    category_->setMinimumHeight(42);
    filters->addWidget(category_);
    filters->addStretch();
    canvasLayout->addLayout(filters);

    gridScroll_ = new QScrollArea(canvas);
    gridScroll_->setObjectName(QStringLiteral("applicationGridScroll"));
    gridScroll_->setWidgetResizable(true);
    gridScroll_->setFrameShape(QFrame::NoFrame);
    gridHost_ = new QWidget(gridScroll_);
    grid_ = new QGridLayout(gridHost_);
    grid_->setContentsMargins(4, 4, 10, 10);
    grid_->setHorizontalSpacing(14);
    grid_->setVerticalSpacing(14);
    grid_->setAlignment(Qt::AlignTop);
    emptyState_ = new QLabel(gridHost_);
    emptyState_->setObjectName(QStringLiteral("emptyState"));
    emptyState_->setAlignment(Qt::AlignCenter);
    emptyState_->setWordWrap(true);
    emptyState_->setMinimumHeight(180);
    emptyState_->hide();
    gridScroll_->setWidget(gridHost_);
    canvasLayout->addWidget(gridScroll_, 1);

    connect(focusMode, &QPushButton::toggled, this, [root, leftRail, focusMode](bool enabled) {
        leftRail->setVisible(!enabled);
        focusMode->setText(enabled ? QStringLiteral("Выйти из фокуса") : QStringLiteral("Режим фокуса"));
        root->setProperty("focusMode", enabled);
        root->style()->unpolish(root);
        root->style()->polish(root);
    });
    auto *focusEscape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(focusEscape, &QShortcut::activated, this, [focusMode] {
        if (focusMode->isChecked()) focusMode->setChecked(false);
    });
    auto *focusShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), this);
    connect(focusShortcut, &QShortcut::activated, this, [focusMode] {
        focusMode->setChecked(!focusMode->isChecked());
    });

    auto *rightRail = makeCard(root, QStringLiteral("rightOrbitRail"));
    rightRail->setMinimumWidth(214);
    rightRail->setMaximumWidth(252);
    auto *rightLayout = qobject_cast<QVBoxLayout *>(rightRail->layout());
    rightLayout->addWidget(makeEyebrow(QStringLiteral("ORBIT  /  КОНТЕКСТ"), rightRail));

    auto *catalogCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *catalogLayout = qobject_cast<QVBoxLayout *>(catalogCard->layout());
    auto *catalogCardTitle = new QLabel(QStringLiteral("Каталог"), catalogCard);
    catalogCardTitle->setObjectName(QStringLiteral("cardTitle"));
    catalogLayout->addWidget(catalogCardTitle);
    const int totalApps = catalog_.applications().size();
    auto *catalogCount = new QLabel(
        QStringLiteral("%1 записей в каталоге").arg(totalApps), catalogCard);
    catalogCount->setObjectName(QStringLiteral("mutedText"));
    catalogCount->setWordWrap(true);
    catalogLayout->addWidget(catalogCount);

    const QVector<QPair<QString, QString>> groups{
        {QStringLiteral("Система"), QStringLiteral("system")},
        {QStringLiteral("Работа"), QStringLiteral("work")},
        {QStringLiteral("Творчество"), QStringLiteral("creative")},
        {QStringLiteral("Игры"), QStringLiteral("play")}
    };
    for (const auto &group : groups) {
        int count = 0;
        for (const ApplicationInfo &entry : catalog_.applications()) {
            const QString category = entry.category.toCaseFolded();
            if ((group.second == QStringLiteral("system")
                 && (category.contains(QStringLiteral("system"))
                     || category.contains(QStringLiteral("security"))))
                || (group.second == QStringLiteral("work")
                    && (category.contains(QStringLiteral("product"))
                        || category.contains(QStringLiteral("develop"))
                        || category.contains(QStringLiteral("file"))
                        || category.contains(QStringLiteral("note"))))
                || (group.second == QStringLiteral("creative")
                    && (category.contains(QStringLiteral("audio"))
                        || category.contains(QStringLiteral("photo"))
                        || category.contains(QStringLiteral("creative"))
                        || category.contains(QStringLiteral("media"))))
                || (group.second == QStringLiteral("play")
                    && (category.contains(QStringLiteral("game"))
                        || category.contains(QStringLiteral("gaming"))))) {
                ++count;
            }
        }

        auto *row = new QWidget(catalogCard);
        auto *rowLayout = new QVBoxLayout(row);
        rowLayout->setContentsMargins(0, 4, 0, 4);
        rowLayout->setSpacing(4);
        auto *labels = new QHBoxLayout;
        auto *name = new QLabel(group.first, row);
        name->setObjectName(QStringLiteral("mutedText"));
        auto *value = new QLabel(QString::number(count), row);
        value->setAlignment(Qt::AlignRight);
        labels->addWidget(name);
        labels->addStretch();
        labels->addWidget(value);
        auto *bar = new QProgressBar(row);
        bar->setObjectName(QStringLiteral("categoryBar"));
        bar->setRange(0, qMax(1, totalApps));
        bar->setValue(count);
        bar->setTextVisible(false);
        rowLayout->addLayout(labels);
        rowLayout->addWidget(bar);
        catalogLayout->addWidget(row);
    }
    rightLayout->addWidget(catalogCard);

    auto *sessionCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *sessionLayout = qobject_cast<QVBoxLayout *>(sessionCard->layout());
    sessionLayout->addWidget(makeEyebrow(QStringLiteral("СЕССИЯ"), sessionCard));
    auto *sessionNote = new QLabel(
        QStringLiteral("Qt 6 · отдельное host-приложение. Ядро Duck пока не запускает эту оболочку как compositor-session."),
        sessionCard);
    sessionNote->setObjectName(QStringLiteral("mutedText"));
    sessionNote->setWordWrap(true);
    sessionLayout->addWidget(sessionNote);
    rightLayout->addWidget(sessionCard);

    auto *nextCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *nextLayout = qobject_cast<QVBoxLayout *>(nextCard->layout());
    auto *nextTitle = new QLabel(QStringLiteral("Быстрый старт"), nextCard);
    nextTitle->setObjectName(QStringLiteral("cardTitle"));
    nextLayout->addWidget(nextTitle);
    auto *notesButton = new QPushButton(QStringLiteral("Открыть заметки"), nextCard);
    notesButton->setMinimumHeight(42);
    connect(notesButton, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("poi")); });
    auto *settingsButton = new QPushButton(QStringLiteral("Настройки"), nextCard);
    settingsButton->setMinimumHeight(42);
    connect(settingsButton, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("setupup")); });
    nextLayout->addWidget(notesButton);
    nextLayout->addWidget(settingsButton);
    rightLayout->addWidget(nextCard);
    rightLayout->addStretch(1);

    body->addWidget(leftRail, 0);
    body->addWidget(center, 1);
    body->addWidget(rightRail, 0);
    rootLayout->addLayout(body, 1);

    auto *dock = new QFrame(root);
    dock->setObjectName(QStringLiteral("dockBar"));
    auto *dockLayout = new QHBoxLayout(dock);
    dockLayout->setContentsMargins(10, 7, 10, 7);
    dockLayout->setSpacing(5);
    auto *dockStart = new QPushButton(QStringLiteral("◈"), dock);
    dockStart->setObjectName(QStringLiteral("startButton"));
    dockStart->setFixedSize(44, 42);
    dockStart->setToolTip(QStringLiteral("Меню Duck"));
    dockStart->setAccessibleName(QStringLiteral("Меню приложений Duck"));
    connect(dockStart, &QPushButton::clicked, this, [this] { showLauncher(); });
    dockLayout->addWidget(dockStart);

    auto *dockSeparator = new QFrame(dock);
    dockSeparator->setFrameShape(QFrame::VLine);
    dockSeparator->setObjectName(QStringLiteral("shellDivider"));
    dockLayout->addWidget(dockSeparator);

    const QVector<QPair<QString, QString>> dockApps{
        {QStringLiteral("Файлы"), QStringLiteral("desktop")},
        {QStringLiteral("Заметки"), QStringLiteral("poi")},
        {QStringLiteral("Фото"), QStringLiteral("kavun")},
        {QStringLiteral("Игры"), QStringLiteral("illidia")},
        {QStringLiteral("Настройки"), QStringLiteral("setupup")},
        {QStringLiteral("Reaper"), QStringLiteral("reaper-workbench")},
        {QStringLiteral("Pytyliki"), QStringLiteral("pytyliki-workbench")}
    };
    for (const auto &entry : dockApps) {
        if (catalog_.find(entry.second) == nullptr) continue;
        auto *button = new QPushButton(entry.first, dock);
        button->setObjectName(QStringLiteral("dockApp"));
        button->setMinimumHeight(42);
        button->setAccessibleName(QStringLiteral("Открыть %1").arg(entry.first));
        const QString id = entry.second;
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        dockLayout->addWidget(button);
    }
    dockLayout->addStretch(1);

    auto *dockStatus = new QLabel(QStringLiteral("LOCAL SESSION"), dock);
    dockStatus->setObjectName(QStringLiteral("continuumStatus"));
    dockLayout->addWidget(dockStatus);
    rootLayout->addWidget(dock, 0);
    setCentralWidget(root);

    connect(search_, &QLineEdit::textChanged, this, [this](const QString &) { rebuildGrid(); });
    connect(category_, &QComboBox::currentTextChanged, this, [this](const QString &) { rebuildGrid(); });
    connect(workspaceSelector_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                if (index >= 0) setWorkspace(workspaceSelector_->itemData(index).toString());
            });

    const QString savedWorkspace = QSettings().value(QStringLiteral("desktop/workspace"), QStringLiteral("home")).toString();
    activeWorkspace_ = savedWorkspace;
    setWorkspace(activeWorkspace_);
    auto *fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullscreen, &QShortcut::activated, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    auto *palette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(palette, &QShortcut::activated, this, [this] {
        search_->setFocus(Qt::ShortcutFocusReason);
        search_->selectAll();
    });
    auto *clearSearch = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(clearSearch, &QShortcut::activated, this, [this] {
        if (!search_->text().isEmpty()) {
            search_->clear();
            search_->clearFocus();
        }
    });
    auto *openFiles = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), this);
    connect(openFiles, &QShortcut::activated, this, [this] { openApplication(QStringLiteral("files")); });

    auto *quit = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    connect(quit, &QShortcut::activated, qApp, &QApplication::quit);
    auto *commandPalette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(commandPalette, &QShortcut::activated, this, focusSearch);
    auto *clearFilters = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    clearFilters->setObjectName(QStringLiteral("clearApplicationFiltersShortcut"));
    connect(clearFilters, &QShortcut::activated, this, [this] {
        if (!search_->text().isEmpty() || category_->currentIndex() != 0) {
            search_->clear();
            category_->setCurrentIndex(0);
            search_->setFocus(Qt::ShortcutFocusReason);
        }
    });
    auto *commandPaletteSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Space), this);
    connect(commandPaletteSpace, &QShortcut::activated, this, focusSearch);
    auto *commandPaletteMeta = new QShortcut(QKeySequence(Qt::META | Qt::Key_K), this);
    connect(commandPaletteMeta, &QShortcut::activated, this, &DesktopWindow::showCommandPalette);

    const QList<QPair<int, QString>> workspaceShortcuts{
        {Qt::Key_1, QStringLiteral("home")},
        {Qt::Key_2, QStringLiteral("studio")},
        {Qt::Key_3, QStringLiteral("play")},
        {Qt::Key_4, QStringLiteral("system")}
    };
    for (const auto &entry : workspaceShortcuts) {
        auto *shortcut = new QShortcut(QKeySequence(Qt::ALT | entry.first), this);
        connect(shortcut, &QShortcut::activated, this, [this, id = entry.second] {
            setWorkspace(id);
        });
    }
    auto *focusShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), this);
    connect(focusShortcut, &QShortcut::activated, this, [this] {
        setFocusMode(!focusMode_);
    });
    auto *escapeFocus = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escapeFocus, &QShortcut::activated, this, [this] {
        if (focusMode_) setFocusMode(false);
    });

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm:ss")));
        const auto chrono = chronoSession_.snapshot();
        if (chrono.enabled) {
            chronoStatus_->setText(
                QStringLiteral("ON · key intervals %1 · scroll intervals %2 · pointer-action intervals %3")
                    .arg(chrono.keyIntervalSamples)
                    .arg(chrono.scrollIntervalSamples)
                    .arg(chrono.pointerActionIntervalSamples));
        } else {
            chronoStatus_->setText(QStringLiteral("OFF · события не собираются"));
        }
        refreshContinuumContext();
    });
    timer->start(1000);
    clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm:ss")));
    refreshContinuumContext();
    applyLayoutProfile();
    setWorkspace(QStringLiteral("home"));
}

void DesktopWindow::setWorkspace(const QString &workspaceId)
{
    activeWorkspace_ = workspaceIds().contains(workspaceId) ? workspaceId : QStringLiteral("home");
    const int index = workspaceSelector_->findData(activeWorkspace_);
    if (index >= 0 && workspaceSelector_->currentIndex() != index)
        workspaceSelector_->setCurrentIndex(index);

    QSettings settings;
    settings.setValue(QStringLiteral("desktop/workspace"), activeWorkspace_);
    updateGreeting();
    rebuildPinnedApps();
}

QString DesktopWindow::workspaceName() const
{
    if (activeWorkspace_ == QStringLiteral("studio")) return QStringLiteral("Studio");
    if (activeWorkspace_ == QStringLiteral("play")) return QStringLiteral("Play");
    if (activeWorkspace_ == QStringLiteral("system")) return QStringLiteral("System");
    return QStringLiteral("Home");
}

void DesktopWindow::updateGreeting()
{
    if (workspaceHeading_ == nullptr) return;
    if (activeWorkspace_ == QStringLiteral("studio")) {
        workspaceHeading_->setText(QStringLiteral("Творческая студия"));
        workspaceDescription_->setText(QStringLiteral("Инструменты производства, разработки и рабочих проектов."));
    } else if (activeWorkspace_ == QStringLiteral("play")) {
        workspaceHeading_->setText(QStringLiteral("Игровое пространство"));
        workspaceDescription_->setText(QStringLiteral("Игры, контроллеры и производительность."));
    } else if (activeWorkspace_ == QStringLiteral("system")) {
        workspaceHeading_->setText(QStringLiteral("Система под контролем"));
        workspaceDescription_->setText(QStringLiteral("Настройки, безопасность и диагностика."));
    } else {
        workspaceHeading_->setText(QStringLiteral("Добро пожаловать."));
        workspaceDescription_->setText(QStringLiteral("Личное пространство для повседневной работы."));
    }
}

void DesktopWindow::rebuildPinnedApps()
{
    if (pinnedGrid_ == nullptr) return;
    while (QLayoutItem *item = pinnedGrid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }

    QStringList preferred;
    if (activeWorkspace_ == QStringLiteral("studio")) {
        preferred = {QStringLiteral("reaper-workbench"), QStringLiteral("duckcut-workbench"), QStringLiteral("ventusample-workbench"),
                     QStringLiteral("pytyliki-workbench"), QStringLiteral("poi"),
                     QStringLiteral("setupup"), QStringLiteral("kavun")};
    } else if (activeWorkspace_ == QStringLiteral("play")) {
        preferred = {QStringLiteral("illidia"), QStringLiteral("gamecharager"),
                     QStringLiteral("mora-boost"), QStringLiteral("gamepad-hardware"),
                     QStringLiteral("hardware-monitor"), QStringLiteral("unify")};
    } else if (activeWorkspace_ == QStringLiteral("system")) {
        preferred = {QStringLiteral("sestem"), QStringLiteral("setupup"),
                     QStringLiteral("security"), QStringLiteral("updates"),
                     QStringLiteral("hardware-monitor"), QStringLiteral("driver-manager")};
    } else {
        preferred = {QStringLiteral("abriganza"), QStringLiteral("poi"),
                     QStringLiteral("kavun"), QStringLiteral("orriganize"),
                     QStringLiteral("sestem"), QStringLiteral("setupup")};
    }

    const QRect geometry = activeScreen->availableGeometry();
    const int dpi = qRound(activeScreen->logicalDotsPerInch());
    if (geometry.width() <= 0 || geometry.height() <= 0 || dpi < 40 || dpi > 1000) {
        continuumStatus_->setText(QStringLiteral("DISPLAY / INVALID MEASUREMENTS"));
        return;
    }

    bool hardwareKeyboard = false;
    bool pointingDevice = false;
    const QList<const QInputDevice *> inputDevices = QInputDevice::devices();
    for (const QInputDevice *device : inputDevices) {
        if (device == nullptr) continue;
        hardwareKeyboard = hardwareKeyboard || device->type() == QInputDevice::DeviceType::Keyboard;
        pointingDevice = pointingDevice ||
            device->type() == QInputDevice::DeviceType::Mouse ||
            device->type() == QInputDevice::DeviceType::TouchPad;
    }

    const uint64_t sourceTimestampNs =
        static_cast<uint64_t>(QDateTime::currentMSecsSinceEpoch()) * UINT64_C(1000000);
    // The desktop target has no Pytyliki-to-Continuum provider yet. Keep processor
    // fields UNKNOWN rather than publishing fabricated CPU or memory measurements.
    dak_device_context_v1 context{};
    context.struct_size = static_cast<uint32_t>(sizeof(context));
    context.status = static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE);
    context.valid_fields =
        DAK_DEVICE_FIELD_DISPLAY |
        DAK_DEVICE_FIELD_DENSITY |
        DAK_DEVICE_FIELD_KEYBOARD |
        DAK_DEVICE_FIELD_POINTER |
        DAK_DEVICE_FIELD_EXTERNAL_DISPLAY;
    context.width_px = static_cast<uint32_t>(geometry.width());
    context.height_px = static_cast<uint32_t>(geometry.height());
    context.density_dpi = static_cast<uint32_t>(dpi);
    context.hardware_keyboard = hardwareKeyboard ? 1u : 0u;
    context.pointing_device = pointingDevice ? 1u : 0u;
    context.external_display = QGuiApplication::screens().size() > 1 ? 1u : 0u;
    context.source_timestamp_ns = sourceTimestampNs;

    const dak_continuum_result published =
        dak_global_state_publish_device(continuumStore_, &context);
    if (published != DAK_CONTINUUM_OK) {
        continuumStatus_->setText(QStringLiteral("CONTINUUM / PUBLISH ERROR %1").arg(static_cast<int>(published)));
        return;
    }

    dak_global_state_view view{};
    if (dak_global_state_acquire(continuumStore_, &view) != DAK_CONTINUUM_OK) {
        continuumStatus_->setText(QStringLiteral("CONTINUUM / SNAPSHOT UNAVAILABLE"));
        return;
    }

    const dak_global_state_v1 *snapshot = view.snapshot;
    const uint32_t columns = snapshot->layout.grid_columns;
    QString nextLayout = QStringLiteral("UNKNOWN");
    switch (static_cast<dak_form_factor>(snapshot->layout.form_factor)) {
    case DAK_FORM_FACTOR_PHONE:
        nextLayout = QStringLiteral("PHONE");
        break;
    case DAK_FORM_FACTOR_TABLET:
        nextLayout = QStringLiteral("TABLET");
        break;
    case DAK_FORM_FACTOR_DESKTOP:
        nextLayout = QStringLiteral("DESKTOP");
        break;
    default:
        break;
    }

    continuumGridColumns_ = columns >= 1u && columns <= 6u ? columns : 4u;
    layoutLabel_ = nextLayout;
    QString processorSummary = QStringLiteral("CPU/MEMORY UNKNOWN");
    if (snapshot->processor.status == static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE)) {
        QStringList processorParts;
        if ((snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_LOGICAL_CPUS) != 0u) {
            processorParts.push_back(QStringLiteral("%1 logical CPUs").arg(snapshot->processor.logical_cpu_count));
        }
    }
    continuumStatus_->setText(
        QStringLiteral("CONTINUUM / %1 · %2 · K3 DEPTH %3 · %4 FPS POLICY · %5")
            .arg(layoutLabel_)
            .arg(layoutProfileLabel_)
            .arg(snapshot->layout.max_expanded_k3_depth)
            .arg(snapshot->render_budget.target_frame_rate_hz)
            .arg(processorSummary));

    (void)dak_global_state_release(&view);
    applyLayoutProfile();
}

void DesktopWindow::applyTheme()
{
    const auto &p = shellPalette(theme_ ? theme_->currentIndex() : 0);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background:%1; color:%2; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:%3; color:%2; border:1px solid %4; border-radius:8px; padding:8px; }"
        "QPushButton { background:%3; color:%2; border:1px solid %4; border-radius:8px; padding:8px 12px; }"
        "QPushButton:hover { border-color:%7; }"
        "QScrollArea { border:0; background:transparent; }"
        "QComboBox:focus, QLineEdit:focus { border:2px solid %7; }"
        "QLabel#mutedText { color:%6; } QLabel#accentText { color:%5; }")
        .arg(QString::fromLatin1(p.page), QString::fromLatin1(p.text),
             QString::fromLatin1(p.surface), QString::fromLatin1(p.border),
             QString::fromLatin1(p.cta), QString::fromLatin1(p.muted),
             QString::fromLatin1(p.hover)));
    QSettings settings;
    settings.setValue(QStringLiteral("ui/natural-triad"), theme_->currentData().toString());
    setProperty("naturalTriad", theme_->currentData().toString());
}

void DesktopWindow::rebuildGrid()
{
    if (grid_ == nullptr) return;
    while (QLayoutItem *item = grid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }
    const QString query = search_->text().trimmed().toCaseFolded();
    const QString selectedCategory = category_->currentText();
    int visible = 0;
    int index = 0;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (!applicationBelongsToWorkspace(application, activeWorkspace_)) continue;
        if (selectedCategory != QStringLiteral("Все приложения") && application.category != selectedCategory) continue;
        if (!query.isEmpty() && !application.name.toCaseFolded().contains(query)
            && !application.id.toCaseFolded().contains(query)
            && !application.description.toCaseFolded().contains(query)) continue;

        auto *card = new QFrame(gridHost_);
        card->setObjectName(QStringLiteral("appCard"));
        card->setStyleSheet(cardStyle(theme_->currentIndex()));
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(14, 12, 14, 12);
        auto *name = new QLabel(application.name, card);
        name->setObjectName(QStringLiteral("appName"));
        name->setWordWrap(true);
        auto *state = new QLabel(statusText(entry), card);
        state->setObjectName(QStringLiteral("mutedText"));
        state->setWordWrap(true);
        state->setProperty(
            "availability",
            (!application.nativeAction.isEmpty() || application.launchable)
                ? QStringLiteral("ready")
                : QStringLiteral("planned"));
        state->style()->unpolish(state);
        state->style()->polish(state);
        auto *description = new QLabel(application.description, card);
        description->setObjectName(QStringLiteral("appDescription"));
        description->setWordWrap(true);
        description->setMinimumHeight(38);
        auto *button = new QPushButton(
            entry.launchable || !entry.nativeAction.isEmpty()
                ? QStringLiteral("Открыть")
                : QStringLiteral("Подробнее"), card);
        button->setObjectName(QStringLiteral("launchButton"));
        button->setMinimumHeight(44);
        cardLayout->addWidget(name);
        cardLayout->addWidget(state);
        cardLayout->addWidget(description, 1);
        cardLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = application.id] { openApplication(id); });
        grid_->addWidget(card, index / static_cast<int>(gridColumns_), index % static_cast<int>(gridColumns_));
        ++index;
        ++visible;
    }
    const bool hasFilter = !query.isEmpty() || selectedCategory != QStringLiteral("Все приложения");
    const dak_ui_content_state contentState = dak_ui_resolve_content_state(
        static_cast<size_t>(catalog_.applications().size()),
        static_cast<size_t>(visible),
        hasFilter ? 1 : 0);
    if (contentState != DAK_UI_CONTENT_READY) {
        QString message;
        switch (contentState) {
        case DAK_UI_CONTENT_EMPTY_CATALOG:
            message = QStringLiteral("Каталог приложений пуст. Проверьте источник каталога DAK.");
            break;
        case DAK_UI_CONTENT_FILTER_NO_MATCHES:
            message = QStringLiteral("Ничего не найдено. Нажмите Escape, чтобы очистить поиск и категорию.");
            break;
        case DAK_UI_CONTENT_NO_VISIBLE_APPS:
            message = QStringLiteral("В каталоге пока нет доступных для отображения приложений.");
            break;
        case DAK_UI_CONTENT_READY:
        default:
            break;
        }
        auto *emptyState = new QLabel(message, gridHost_);
        emptyState->setObjectName(QStringLiteral("applicationCatalogEmptyState"));
        emptyState->setAccessibleName(QStringLiteral("Пустое состояние каталога приложений"));
        emptyState->setAccessibleDescription(message);
        emptyState->setWordWrap(true);
        emptyState->setMinimumHeight(72);
        emptyState->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        grid_->addWidget(emptyState, 0, 0, 1, static_cast<int>(gridColumns_));
    }
    status_->setText(QStringLiteral("%1 приложений · %2 нативных модулей · %3 подключаемых процессов · %4 столбцов")
        .arg(visible).arg(catalog_.nativeCount()).arg(catalog_.launchableCount()).arg(gridColumns_));
    updateWorkspaceSummary(visible);
}


void DesktopWindow::applyLayoutProfile()
{
    if (rootLayout_ == nullptr || grid_ == nullptr) return;

    const int logicalWidth = width();
    const int logicalHeight = height();
    if (logicalWidth < static_cast<int>(DAK_MORA_LAYOUT_MIN_WIDTH_PX)
        || logicalHeight < static_cast<int>(DAK_MORA_LAYOUT_MIN_HEIGHT_PX)) {
        return;
    }

    int scaleMilli = qRound(devicePixelRatioF() * 1000.0);
    if (scaleMilli < 750 || scaleMilli > 4000) scaleMilli = 1000;

    dak_mora_layout_profile_v1 profile{};
    const dak_mora_layout_result result = dak_mora_layout_resolve_v1(
        static_cast<uint32_t>(logicalWidth),
        static_cast<uint32_t>(logicalHeight),
        static_cast<uint32_t>(scaleMilli),
        accessibilityScaleMilli_,
        &profile);
    if (result != DAK_MORA_LAYOUT_OK) return;

    const uint32_t nextColumns = qMax(
        UINT32_C(1), qMin(continuumGridColumns_, profile.app_columns));
    const bool columnsChanged = nextColumns != gridColumns_;
    gridColumns_ = nextColumns;
    contextRailAvailable_ = profile.show_context_rail != 0u;

    rootLayout_->setContentsMargins(
        static_cast<int>(profile.safe_margin_px),
        static_cast<int>(profile.safe_margin_px * 3u / 4u),
        static_cast<int>(profile.safe_margin_px),
        static_cast<int>(profile.safe_margin_px / 2u));
    rootLayout_->setSpacing(static_cast<int>(profile.gap_px));
    grid_->setHorizontalSpacing(static_cast<int>(profile.gap_px));
    grid_->setVerticalSpacing(static_cast<int>(profile.gap_px));

    switch (static_cast<dak_mora_layout_class>(profile.layout_class)) {
    case DAK_MORA_LAYOUT_COMPACT:
        layoutProfileLabel_ = QStringLiteral("COMPACT");
        break;
    case DAK_MORA_LAYOUT_MEDIUM:
        layoutProfileLabel_ = QStringLiteral("MEDIUM");
        break;
    case DAK_MORA_LAYOUT_WIDE:
        layoutProfileLabel_ = QStringLiteral("WIDE");
        break;
    case DAK_MORA_LAYOUT_ULTRAWIDE:
        layoutProfileLabel_ = QStringLiteral("ULTRAWIDE");
        break;
    default:
        layoutProfileLabel_ = QStringLiteral("UNKNOWN");
        break;
    }

    if (contextPanel_ != nullptr) {
        contextPanel_->setVisible(contextRailAvailable_ && !focusMode_);
    }
    if (dockHost_ != nullptr && dockHost_->layout() != nullptr) {
        dockHost_->layout()->setSpacing(
            profile.dock_mode == DAK_MORA_DOCK_SCROLL ? 6 : 8);
    }
    if (columnsChanged) rebuildGrid();
}

void DesktopWindow::setWorkspace(const QString &workspaceId)
{
    if (workspaceId != QStringLiteral("home")
        && workspaceId != QStringLiteral("studio")
        && workspaceId != QStringLiteral("play")
        && workspaceId != QStringLiteral("system")) {
        return;
    }

    activeWorkspace_ = workspaceId;
    if (workspaceGroup_ != nullptr) {
        for (QAbstractButton *button : workspaceGroup_->buttons()) {
            if (button->property("workspaceId").toString() == workspaceId) {
                button->setChecked(true);
                break;
            }
        }
    }
    rebuildGrid();
}

void DesktopWindow::setFocusMode(bool enabled)
{
    focusMode_ = enabled;
    if (focusButton_ != nullptr) {
        const QSignalBlocker blocker(focusButton_);
        focusButton_->setChecked(enabled);
        focusButton_->setText(enabled
            ? QStringLiteral("Выйти из фокуса")
            : QStringLiteral("Фокус"));
        focusButton_->setMinimumWidth(enabled ? 144 : 92);
    }
    if (headline_ != nullptr) headline_->setVisible(!enabled);
    if (subtitle_ != nullptr) subtitle_->setVisible(!enabled);
    if (workspaceBar_ != nullptr) workspaceBar_->setVisible(!enabled);
    if (contextPanel_ != nullptr) {
        contextPanel_->setVisible(!enabled && contextRailAvailable_);
    }
}

void DesktopWindow::updateWorkspaceSummary(int visibleApplications)
{
    if (contextTitle_ == nullptr || contextSummary_ == nullptr || contextBody_ == nullptr) return;

    QString title = QStringLiteral("Главная");
    QString description = QStringLiteral(
        "Все приложения и инструменты собраны в одном каталоге. Поиск и запуск выполняются локально.");
    if (activeWorkspace_ == QStringLiteral("studio")) {
        title = QStringLiteral("Студия");
        description = QStringLiteral(
            "Инструменты разработки, проектной работы и мультимедиа. Состав определяется каталогом DAK.");
    } else if (activeWorkspace_ == QStringLiteral("play")) {
        title = QStringLiteral("Игры");
        description = QStringLiteral(
            "Игровые приложения и связанные инструменты. Здесь отображаются зарегистрированные элементы каталога.");
    } else if (activeWorkspace_ == QStringLiteral("system")) {
        title = QStringLiteral("Система");
        description = QStringLiteral(
            "Системные инструменты, диагностика и утилиты. Пространство не выдаёт приложениям дополнительные полномочия.");
    }

    int available = 0;
    int nativeRoutes = 0;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (!applicationBelongsToWorkspace(application, activeWorkspace_)) continue;
        ++available;
        if (!application.nativeAction.isEmpty() || application.launchable) ++nativeRoutes;
    }

    contextTitle_->setText(title);
    contextSummary_->setText(
        QStringLiteral("%1 в пространстве · %2 показано").arg(available).arg(visibleApplications));
    contextBody_->setText(description + QStringLiteral(
        "\n\n%1 элементов имеют зарегистрированный нативный маршрут или безопасный запуск. "
        "Фактическая доступность проверяется каталогом и launcher перед действием.").arg(nativeRoutes));
}

void DesktopWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    applyLayoutProfile();
}

QString DesktopWindow::statusText(const ApplicationInfo &application) const
{
    if (application.state == QStringLiteral("needs-build")) return QStringLiteral("NEEDS BUILD · требуется Qt WebEngine");
    if (!application.nativeAction.isEmpty()) return QStringLiteral("NATIVE · встроенный модуль");
    if (application.installedPackage) return QStringLiteral("INSTALLED · VERIFIED · %1").arg(application.packageVersion);
    if (application.launchable) return QStringLiteral("READY · отдельный процесс");
    return QStringLiteral("NOT PORTED · спецификация / прототип");
}

void DesktopWindow::openApplication(const QString &id)
{
    if (id == QStringLiteral("mora-innovation-hub")) {
        openInnovationHub();
        return;
    }
    const ApplicationInfo *application = catalog_.find(id);
    if (application == nullptr) {
        status_->setText(QStringLiteral("Приложение не найдено в каталоге."));
        return;
    }
    status_->setText(QStringLiteral("Открывается: %1").arg(application->name));
    if (application->nativeAction == QStringLiteral("dak-system-center")) {
        showSystemCenter();
        return;
    }
    if (!application->nativeAction.isEmpty()) {
        NativeApps::open(application->nativeAction, application->id, application->name, catalog_.rootPath(), this);
        return;
    }
    if (application->launchable) {
        launchProcess(*application);
        return;
    }
    showApplicationInfo(*application);
}

void DesktopWindow::openInnovationHub()
{
    if (!innovationHub_) innovationHub_ = new MoraInnovationHub(this, continuumStore_, catalog_.rootPath());
    innovationHub_->showNormal();
    innovationHub_->raise();
    innovationHub_->activateWindow();
}

void DesktopWindow::launchProcess(const ApplicationInfo &application)
{
    if (application.installedPackage) {
        const QString details = QStringLiteral(
            "Запустить %1 версии %2?\n\nИздатель: %3\nПлатформа: %4\nSHA-256: %5\n\n"
            "Процесс запускается с правами текущего пользователя, без shell и без повышения привилегий.")
            .arg(application.name, application.packageVersion, application.packageRepository,
                 application.packageTarget, application.packageSha256);
        if (QMessageBox::question(this, QStringLiteral("Duck · Подтверждение запуска"), details,
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
    }

    QString error;
    QProcess *process = launcher_.start(application, &error);
    if (process == nullptr) {
        QMessageBox::warning(this, QStringLiteral("Duck · %1").arg(application.name), error);
        status_->setText(QStringLiteral("Не удалось запустить %1.").arg(application.name));
        return;
    }

    const bool guiProcess = application.installedPackage
        || application.id == QStringLiteral("ventusample-workbench")
        || application.id == QStringLiteral("duckcut-workbench")
        || application.id == QStringLiteral("oplague-workbench")
#ifdef Q_OS_WIN
        || application.id == QStringLiteral("pytyliki-workbench")
#endif
        ;
    if (guiProcess) {
        status_->setText(QStringLiteral("%1 запущено в отдельном окне.").arg(application.name));
        connect(process, &QProcess::finished, this, [this, name = application.name](int, QProcess::ExitStatus) {
            status_->setText(QStringLiteral("%1 закрыто.").arg(name));
        });
        connect(process, &QProcess::errorOccurred, this,
            [this, process, name = application.name](QProcess::ProcessError) {
                if (process->state() == QProcess::NotRunning)
                    QMessageBox::warning(this, QStringLiteral("Duck"), QStringLiteral("%1: %2").arg(name, process->errorString()));
            });
    } else {
        showProcessOutput(application, process);
    }
}

void DesktopWindow::showProcessOutput(const ApplicationInfo &application, QProcess *process)
{
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("%1 · Native process").arg(application.name));
    dialog->resize(760, 520);
    dialog->setStyleSheet(desktopStyle());
    auto *layout = new QVBoxLayout(dialog);
    auto *output = new QPlainTextEdit(dialog);
    output->setReadOnly(true);
    output->setPlaceholderText(QStringLiteral("Ожидание вывода процесса…"));
    auto *close = new QPushButton(QStringLiteral("Закрыть окно вывода"), dialog);
    layout->addWidget(output, 1);
    layout->addWidget(close);
    connect(process, &QProcess::readyReadStandardOutput, dialog, [process, output] {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(QString::fromLocal8Bit(process->readAllStandardOutput()));
    });
    connect(process, &QProcess::readyReadStandardError, dialog, [process, output] {
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(QString::fromLocal8Bit(process->readAllStandardError()));
    });
    connect(process, &QProcess::finished, dialog, [process, output](int code, QProcess::ExitStatus) {
        output->appendPlainText(QStringLiteral("\n[process finished: %1]").arg(code));
        process->deleteLater();
    });
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    dialog->show();
}

void DesktopWindow::showApplicationInfo(const ApplicationInfo &application)
{
    QMessageBox::information(
        this,
        application.name,
        QStringLiteral("%1\n\nКатегория: %2\nID: %3\nСостояние: нативный запуск пока не подключён. "
                       "Карточка каталога не считается готовой программой.")
            .arg(application.description, application.category, application.id));
}
