#include "desktop_window.hpp"
#include "native_apps.hpp"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDateTime>
#include <QDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDevice>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScreen>
#include <QSizePolicy>
#include <QPair>
#include <QSettings>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QSet>

#include <algorithm>

namespace {
constexpr uint32_t kGridMinimumCardWidthDp = 248u;
constexpr uint32_t kGridHorizontalMarginDp = 14u;
constexpr uint32_t kGridGapDp = 16u;

QString cardStyle()
{
    const MoraPalette &p = moraPalette();
    return QStringLiteral(
        "QFrame#appCard { background:#141414; border:1px solid #3B3B3A; border-radius:16px; }"
        "QFrame#appCard:hover { border:1px solid #FFE600; background:#1F1F1F; }"
        "QLabel#appName { color:#FFFFFF; font-size:16px; font-weight:700; }"
        "QLabel#appState { color:#F5EED6; font-size:10px; font-weight:600; }"
        "QLabel#appDescription { color:#D4D4D4; font-size:11px; }"
        "QPushButton#launchButton { background:#FFE600; color:#0A0A0A; border:0; border-radius:9px; min-height:36px; padding:7px 14px; font-weight:700; }"
        "QPushButton#launchButton:hover { background:#E09F00; }"
        "QPushButton#launchButton:focus { border:2px solid #F7FF00; }");
}
}

QString desktopStyle()
{
    return QStringLiteral(R"(
        QDialog, QMainWindow, QWidget#desktopRoot {
            background: #050505;
            color: #F7F7F5;
            font-family: "Segoe UI", "Noto Sans", sans-serif;
            font-size: 10pt;
        }
        QFrame#topSystemBar, QFrame#leftAppRail, QFrame#rightOrbitRail,
        QFrame#heroCard, QFrame#orbitCard, QFrame#workspaceCanvas,
        QFrame#dockBar {
            background: #111111;
            border: 1px solid #303030;
            border-radius: 16px;
        }
        QFrame#topSystemBar { border-radius: 14px; }
        QFrame#heroCard { background: #171717; border-color: #665600; }
        QFrame#dockBar { background: rgba(17,17,17,238); border-radius: 18px; }
        QLabel#brandMark { color: #FFD700; font-size: 16pt; font-weight: 900; }
        QLabel#brandName { color: #FFFFFF; font-size: 10pt; font-weight: 900; letter-spacing: 2px; }
        QLabel#workspaceHeading { color:#FFFFFF; font-size:22pt; font-weight:850; }
        QLabel#sectionTitle { color:#FFFFFF; font-size:12pt; font-weight:800; }
        QLabel#brandName { color: #FFFFFF; font-size: 10pt; font-weight: 800; letter-spacing: 2px; }
        QLabel#eyebrow { color: #FFD700; font-size: 8pt; font-weight: 800; letter-spacing: 1.5px; }
        QLabel#mutedText { color: #A8A8A8; }
        QLabel#cardTitle { color: #F7F7F5; font-size: 11pt; font-weight: 800; }
        QLabel#heroTitle { color: #FFFFFF; font-size: 25pt; font-weight: 800; }
        QLabel#heroCopy { color: #D4D4D4; font-size: 10pt; }
        QLabel#statusText { color: #FFE600; font-size: 9pt; font-weight: 700; }
        QLabel#clockLabel { color: #FFFFFF; font-size: 10pt; font-weight: 800; }
        QLabel#continuumStatus { color: #A8A8A8; font-size: 8pt; }
        QLineEdit, QComboBox {
            background: #151515;
            color: #F7F7F5;
            border: 1px solid #3B3B3B;
            border-radius: 11px;
            padding: 9px 11px;
            min-height: 22px;
            selection-background-color: #FFE600;
            selection-color: #090909;
        }
        QLineEdit:focus, QComboBox:focus { border: 2px solid #FFE6A3; }
        QPushButton {
            background: #1B1B1B;
            color: #F7F7F5;
            border: 1px solid #383838;
            border-radius: 11px;
            padding: 9px 13px;
            min-height: 34px;
            font-weight: 700;
        }
        QPushButton:hover { background: #252525; border-color: #BBA900; }
        QPushButton:pressed { background: #34300D; }
        QPushButton#startButton, QPushButton#primaryButton, QPushButton#railPrimary {
            background: #FFD700;
            color: #080808;
            border: 1px solid #FFD700;
            font-weight: 800;
        }
        QPushButton#railLink { background: transparent; border: 1px solid transparent; color:#E5E5E5; text-align:left; }
        QPushButton#railLink:hover { background:#1A1A1A; border-color:#665600; }
        QPushButton#startButton:hover, QPushButton#primaryButton:hover, QPushButton#railPrimary:hover {
            background: #FFE6A3;
            border-color: #FFE6A3;
            color: #080808;
        }
        QPushButton#shortcutTile {
            background: #151515;
            border: 1px solid #303030;
            border-radius: 13px;
            min-height: 66px;
            padding: 8px 4px;
            font-size: 9pt;
            font-weight: 800;
        }
        QPushButton#dockApp {
            background: transparent;
            border: 1px solid transparent;
            border-radius: 10px;
            padding: 7px 10px;
            font-weight: 700;
        }
        QPushButton#dockApp:hover { background: #24210A; border-color: #514900; }
        QPushButton#quietButton {
            background: transparent;
            border: 1px solid transparent;
            color: #D4D4D4;
        }
        QPushButton#quietButton:hover { background: #1E1E1E; border-color: #665600; }
        QProgressBar#categoryBar {
            background: #252525;
            border: 0;
            border-radius: 4px;
            max-height: 7px;
            min-height: 7px;
        }
        QProgressBar#categoryBar::chunk {
            background: #FFE600;
            border-radius: 4px;
        }
        QScrollArea { border: 0; background: transparent; }
        QScrollArea QWidget { background: transparent; }
        QPlainTextEdit {
            background: #101010;
            color: #F7F7F5;
            border: 1px solid #363636;
            border-radius: 11px;
            selection-background-color: #FFE600;
            selection-color: #090909;
        }
        QToolTip { background: #191919; color: #FFFFFF; border: 1px solid #FFE600; padding: 6px 8px; }
    )");
}

QFrame *makeCard(QWidget *parent, const QString &objectName)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName(objectName);
    frame->setFrameShape(QFrame::NoFrame);
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(9);
    return frame;
}

QLabel *makeEyebrow(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("eyebrow"));
    return label;
}

bool categoryMatchesGroup(const QString &category, const QString &group)
{
    const QString value = category.toCaseFolded();
    if (group == QStringLiteral("system")) {
        return value == QStringLiteral("system") || value == QStringLiteral("security")
            || value == QStringLiteral("recovery") || value == QStringLiteral("workspace")
            || value == QStringLiteral("observability");
    }
    if (group == QStringLiteral("work")) {
        return value == QStringLiteral("productivity") || value == QStringLiteral("files")
            || value == QStringLiteral("notes") || value == QStringLiteral("knowledge")
            || value == QStringLiteral("development") || value == QStringLiteral("application_catalogue");
    }
    if (group == QStringLiteral("creative")) {
        return value == QStringLiteral("photos") || value == QStringLiteral("multimedia")
            || value == QStringLiteral("audio") || value == QStringLiteral("creative");
    }
    if (group == QStringLiteral("play")) {
        return value == QStringLiteral("games") || value == QStringLiteral("gaming")
            || value == QStringLiteral("input");
    }
    return false;
}

} // namespace

DesktopWindow::DesktopWindow(
    ApplicationCatalog catalog,
    dak_global_state_store *continuumStore,
    QWidget *parent)
    : QMainWindow(parent),
      catalog_(std::move(catalog)),
      launcher_(catalog_.rootPath(), this),
      continuumStore_(continuumStore)
{
    setWindowTitle(QStringLiteral("Mora · Duck Desktop"));
    setObjectName(QStringLiteral("moraDesktopWindow"));
    resize(1440, 900);
    setMinimumSize(960, 640);
    setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget#moraDesktopRoot {
            background:#050505; color:#FFFFFF;
            font-family:"Segoe UI","Noto Sans",sans-serif; font-size:10pt;
        }
        QFrame#topSystemBar, QFrame#leftAppRail, QFrame#rightOrbitRail,
        QFrame#heroCard, QFrame#orbitCard, QFrame#dockBar {
            background:#101010; border:1px solid #343434; border-radius:14px;
        }
        QLabel#brandMark { color:#FFD700; font-size:18pt; font-weight:900; }
        QLabel#brandName { color:#FFFFFF; font-size:11pt; font-weight:900; letter-spacing:2px; }
        QLabel#eyebrow { color:#FFD700; font-size:8pt; font-weight:800; letter-spacing:1px; }
        QLabel#mutedText, QLabel#continuumStatus { color:#A6A6A6; }
        QLabel#workspaceHeading { color:#FFFFFF; font-size:22pt; font-weight:800; }
        QLabel#sectionTitle, QLabel#cardTitle { color:#FFFFFF; font-size:11pt; font-weight:800; }
        QLabel#heroTitle { color:#FFFFFF; font-size:22pt; font-weight:850; }
        QLabel#heroCopy { color:#E5E5E5; font-size:10pt; }
        QLabel#clockLabel { color:#FFFFFF; font-size:10pt; font-weight:750; }
        QFrame#heroCard { background:#171717; border-color:#665600; }
        QFrame#shellDivider { background:#343434; border:0; max-width:1px; }
        QLineEdit, QComboBox {
            background:#141414; color:#FFFFFF; border:1px solid #343434;
            border-radius:10px; padding:8px 11px; min-height:24px;
            selection-background-color:#2B2200; selection-color:#FFFFFF;
        }
        QLineEdit:focus, QComboBox:focus { border:2px solid #FFE6A3; }
        QPushButton {
            background:#171717; color:#FFFFFF; border:1px solid #343434;
            border-radius:10px; padding:8px 12px; min-height:28px;
        }
        QPushButton:hover { background:#1F1F1F; border-color:#FFD700; }
        QPushButton:pressed { background:#2B2200; }
        QPushButton:focus { border:2px solid #FFE6A3; }
        QPushButton#primaryButton, QPushButton#railPrimary, QPushButton#startButton {
            background:#FFD700; color:#080808; border:1px solid #FFD700; font-weight:800;
        }
        QPushButton#primaryButton:hover, QPushButton#railPrimary:hover, QPushButton#startButton:hover {
            background:#FFE6A3; border-color:#FFE6A3; color:#080808;
        }
        QPushButton#quietButton, QPushButton#railLink {
            background:transparent; border:1px solid transparent; color:#E5E5E5;
        }
        QPushButton#quietButton:hover, QPushButton#railLink:hover {
            background:#1A1A1A; border-color:#665600;
        }
        QFrame#dockBar { background:#101010; border-color:#343434; border-radius:16px; }
        QPushButton#dockApp {
            background:transparent; border:1px solid transparent; border-radius:10px;
            min-height:30px; padding:6px 12px; font-weight:700;
        }
        QPushButton#dockApp:hover { background:#1F1F1F; border-color:#665600; }
        QFrame#appCard {
            background:#171717; border:1px solid #343434; border-radius:14px;
        }
        QFrame#appCard:hover { background:#1F1F1F; border-color:#FFD700; }
        QLabel#appName { color:#FFFFFF; font-size:11pt; font-weight:800; }
        QLabel#appState { color:#E5E5E5; font-size:8pt; font-weight:700; }
        QLabel#appDescription { color:#A6A6A6; font-size:9pt; }
        QPushButton#launchButton {
            background:#FFD700; color:#080808; border:0; border-radius:9px;
            min-height:34px; padding:6px 12px; font-weight:800;
        }
        QPushButton#launchButton:hover { background:#FFE6A3; }
        QProgressBar#categoryBar {
            background:#262626; border:0; border-radius:4px; max-height:7px; min-height:7px;
        }
        QProgressBar#categoryBar::chunk { background:#FFD700; border-radius:4px; }
        QScrollArea { border:0; background:transparent; }
        QScrollArea QWidget { background:transparent; }
        QPlainTextEdit {
            background:#101010; color:#FFFFFF; border:1px solid #343434;
            border-radius:10px; selection-background-color:#2B2200; selection-color:#FFFFFF;
        }
        QLabel#emptyState {
            color:#E5E5E5; background:#101010; border:1px dashed #4A4A4A;
            border-radius:14px; padding:24px; font-size:10pt;
        }
        QToolTip { background:#171717; color:#FFFFFF; border:1px solid #FFD700; padding:6px 8px; }
    )")); 
    buildUi();
}

bool DesktopWindow::shellContractSatisfied() const
{
    const bool regionsExist =
        findChild<QWidget *>(QStringLiteral("topSystemBar")) != nullptr
        && findChild<QWidget *>(QStringLiteral("leftAppRail")) != nullptr
        && findChild<QWidget *>(QStringLiteral("workspaceCanvas")) != nullptr
        && findChild<QWidget *>(QStringLiteral("rightOrbitRail")) != nullptr
        && findChild<QWidget *>(QStringLiteral("dockBar")) != nullptr;
    const bool navigationReady =
        workspaceSelector_ != nullptr && workspaceSelector_->count() == 4
        && pinnedGrid_ != nullptr && pinnedGrid_->count() >= 6;
    const bool actionsReady =
        findChild<QPushButton *>(QStringLiteral("startButton")) != nullptr
        && findChild<QPushButton *>(QStringLiteral("notificationsButton")) != nullptr
        && findChild<QPushButton *>(QStringLiteral("quickSettingsButton")) != nullptr;
    return regionsExist && navigationReady && actionsReady;
}

void DesktopWindow::buildUi()
{
    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("moraDesktopRoot"));
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(18, 14, 18, 14);
    rootLayout->setSpacing(10);

    auto *topBar = new QFrame(root);
    topBar->setObjectName(QStringLiteral("topSystemBar"));
    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(16, 7, 16, 7);
    topLayout->setSpacing(12);

    auto *brandMark = new QLabel(QStringLiteral("M"), topBar);
    brandMark->setObjectName(QStringLiteral("brandMark"));
    brandMark->setFixedWidth(24);
    auto *brandName = new QLabel(QStringLiteral("MORA"), topBar);
    brandName->setObjectName(QStringLiteral("brandName"));
    auto *contextLabel = new QLabel(QStringLiteral("DUCK DESKTOP"), topBar);
    contextLabel->setObjectName(QStringLiteral("mutedText"));
    topLayout->addWidget(brandMark);
    topLayout->addWidget(brandName);
    topLayout->addWidget(contextLabel);
    topLayout->addSpacing(12);

    search_ = new QLineEdit(topBar);
    search_->setObjectName(QStringLiteral("desktopGlobalSearch"));
    search_->setPlaceholderText(QStringLiteral("Поиск приложений и инструментов   Ctrl+K"));
    search_->setClearButtonEnabled(true);
    search_->setMinimumWidth(240);
    search_->setMaximumWidth(560);
    search_->setAccessibleName(QStringLiteral("Поиск приложений и инструментов"));
    topLayout->addWidget(search_, 1);

    auto *topActions = new QHBoxLayout;
    topActions->setSpacing(6);
    auto *notifications = new QPushButton(QStringLiteral("Уведомления"), topBar);
    notifications->setObjectName(QStringLiteral("quietButton"));
    notifications->setMinimumHeight(40);
    notifications->setAccessibleName(QStringLiteral("Открыть центр уведомлений"));
    connect(notifications, &QPushButton::clicked, this, [this] { showNotifications(); });
    auto *quickSettings = new QPushButton(QStringLiteral("Быстрые настройки"), topBar);
    quickSettings->setObjectName(QStringLiteral("quietButton"));
    quickSettings->setMinimumHeight(40);
    quickSettings->setAccessibleName(QStringLiteral("Открыть быстрые настройки"));
    connect(quickSettings, &QPushButton::clicked, this, [this] { showQuickSettings(); });
    topActions->addWidget(notifications);
    topActions->addWidget(quickSettings);
    topLayout->addLayout(topActions);

    auto *topDivider = new QFrame(topBar);
    topDivider->setFrameShape(QFrame::VLine);
    topDivider->setObjectName(QStringLiteral("shellDivider"));
    topLayout->addWidget(topDivider);

    continuumStatus_ = new QLabel(QStringLiteral("HOST / INITIALIZING"), topBar);
    continuumStatus_->setObjectName(QStringLiteral("continuumStatus"));
    continuumStatus_->setMinimumWidth(112);
    topLayout->addWidget(continuumStatus_);

    clock_ = new QLabel(topBar);
    clock_->setObjectName(QStringLiteral("clockLabel"));
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    clock_->setMinimumWidth(136);
    topLayout->addWidget(clock_);
    rootLayout->addWidget(topBar, 0);

    auto *body = new QHBoxLayout;
    body->setSpacing(12);

    auto *leftRail = makeCard(root, QStringLiteral("leftAppRail"));
    leftRail->setMinimumWidth(184);
    leftRail->setMaximumWidth(212);
    auto *leftLayout = qobject_cast<QVBoxLayout *>(leftRail->layout());
    leftLayout->setSpacing(8);
    leftLayout->addWidget(makeEyebrow(QStringLiteral("WORKSPACE"), leftRail));

    auto *startButton = new QPushButton(QStringLiteral("◈   Все приложения"), leftRail);
    startButton->setObjectName(QStringLiteral("railPrimary"));
    startButton->setMinimumHeight(44);
    startButton->setAccessibleName(QStringLiteral("Открыть меню всех приложений"));
    connect(startButton, &QPushButton::clicked, this, [this] { showLauncher(); });
    leftLayout->addWidget(startButton);

    workspaceSelector_ = new QComboBox(leftRail);
    workspaceSelector_->setObjectName(QStringLiteral("workspaceSelector"));
    workspaceSelector_->setMinimumHeight(42);
    workspaceSelector_->addItem(QStringLiteral("Главная"), QStringLiteral("home"));
    workspaceSelector_->addItem(QStringLiteral("Студия"), QStringLiteral("studio"));
    workspaceSelector_->addItem(QStringLiteral("Игры"), QStringLiteral("play"));
    workspaceSelector_->addItem(QStringLiteral("Система"), QStringLiteral("system"));
    workspaceSelector_->setToolTip(QStringLiteral("Локальные рабочие профили Mora"));
    leftLayout->addWidget(workspaceSelector_);

    auto *navDivider = new QFrame(leftRail);
    navDivider->setFrameShape(QFrame::HLine);
    navDivider->setObjectName(QStringLiteral("shellDivider"));
    leftLayout->addWidget(navDivider);
    leftLayout->addWidget(makeEyebrow(QStringLiteral("БЫСТРЫЙ ДОСТУП"), leftRail));

    const QVector<QPair<QString, QString>> navigation{
        {QStringLiteral("Файлы"), QStringLiteral("desktop")},
        {QStringLiteral("Заметки"), QStringLiteral("poi")},
        {QStringLiteral("Галерея"), QStringLiteral("kavun")},
        {QStringLiteral("Калькулятор"), QStringLiteral("calculator")},
        {QStringLiteral("Reaper"), QStringLiteral("reaper-workbench")},
        {QStringLiteral("Pytyliki"), QStringLiteral("pytyliki-workbench")},
        {QStringLiteral("OPlague"), QStringLiteral("oplague-workbench")},
        {QStringLiteral("VentuSample"), QStringLiteral("ventusample-workbench")}
    };
    for (const auto &entry : navigation) {
        if (catalog_.find(entry.second) == nullptr) continue;
        auto *button = new QPushButton(entry.first, leftRail);
        button->setObjectName(QStringLiteral("railLink"));
        button->setMinimumHeight(40);
        button->setAccessibleName(QStringLiteral("Открыть %1").arg(entry.first));
        const QString id = entry.second;
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        leftLayout->addWidget(button);
    }
    leftLayout->addItem(new QSpacerItem(1, 1, QSizePolicy::Minimum, QSizePolicy::Expanding));
    auto *railFootnote = new QLabel(QStringLiteral("LOCAL SESSION\nQt 6 · HOST NATIVE"), leftRail);
    railFootnote->setObjectName(QStringLiteral("mutedText"));
    railFootnote->setWordWrap(true);
    leftLayout->addWidget(railFootnote);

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
    auto *catalogCount = new QLabel(
        QStringLiteral("%1 записей в каталоге").arg(catalog_.applications().size()),
        catalogCard);
    catalogCount->setObjectName(QStringLiteral("mutedText"));
    catalogCount->setWordWrap(true);
    catalogLayout->addWidget(catalogCount);

    const QVector<QPair<QString, QString>> categoryGroups{
        {QStringLiteral("Система"), QStringLiteral("system")},
        {QStringLiteral("Работа"), QStringLiteral("work")},
        {QStringLiteral("Творчество"), QStringLiteral("creative")},
        {QStringLiteral("Игры"), QStringLiteral("play")}
    };
    const int totalApps = std::max(1, static_cast<int>(catalog_.applications().size()));
    for (const auto &group : categoryGroups) {
        int count = 0;
        for (const ApplicationInfo &application : catalog_.applications()) {
            if (categoryMatchesGroup(application.category, group.second)) ++count;
        }
        auto *row = new QWidget(catalogCard);
        auto *rowLayout = new QVBoxLayout(row);
        rowLayout->setContentsMargins(0, 3, 0, 1);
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
        bar->setRange(0, totalApps);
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
    body->addWidget(canvas, 1);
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
    connect(workspaceSelector_, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index >= 0) setWorkspace(workspaceSelector_->itemData(index).toString());
    });

    const QString savedWorkspace = QSettings().value(QStringLiteral("desktop/workspace"), QStringLiteral("home")).toString();
    activeWorkspace_ = savedWorkspace;
    setWorkspace(activeWorkspace_);
    auto *fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullscreen, &QShortcut::activated, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    auto *quit = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), qApp);
    connect(quit, &QShortcut::activated, qApp, &QApplication::quit);
    auto *commandPalette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(commandPalette, &QShortcut::activated, this, [this] {
        showLauncher(search_ != nullptr ? search_->text() : QString());
    });
    auto *commandPaletteSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Space), this);
    connect(commandPaletteSpace, &QShortcut::activated, this, [this] { showLauncher(); });
    for (int index = 0; index < 4; ++index) {
        auto *workspaceShortcut = new QShortcut(QKeySequence(Qt::ALT | (Qt::Key_1 + index)), this);
        connect(workspaceShortcut, &QShortcut::activated, this, [this, index] {
            static const QStringList workspaces{
                QStringLiteral("home"), QStringLiteral("studio"),
                QStringLiteral("play"), QStringLiteral("system")
            };
            setWorkspace(workspaces.at(index));
        });
    }

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        if (clock_ != nullptr) {
            clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm")));
        }
        refreshContinuumContext();
    });
    timer->start(1000);
    clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm")));
    refreshContinuumContext();
    rebuildGrid();
    QTimer::singleShot(0, this, [this] { updateGridColumns(); });
}

void DesktopWindow::setWorkspace(const QString &workspaceId)
{
    const QStringList allowed{
        QStringLiteral("home"), QStringLiteral("studio"),
        QStringLiteral("play"), QStringLiteral("system")
    };
    activeWorkspace_ = allowed.contains(workspaceId) ? workspaceId : QStringLiteral("home");

    if (workspaceSelector_ != nullptr) {
        const int index = workspaceSelector_->findData(activeWorkspace_);
        if (index >= 0 && workspaceSelector_->currentIndex() != index) {
            workspaceSelector_->setCurrentIndex(index);
        }
    }

    QSettings settings;
    settings.setValue(QStringLiteral("desktop/workspace"), activeWorkspace_);
    updateGreeting();
    rebuildPinnedApps();
    if (status_ != nullptr) {
        status_->setText(QStringLiteral("Активное пространство: %1").arg(workspaceName()));
    }
}

QString DesktopWindow::workspaceName() const
{
    if (activeWorkspace_ == QStringLiteral("studio")) return QStringLiteral("Studio");
    if (activeWorkspace_ == QStringLiteral("play")) return QStringLiteral("Игры");
    if (activeWorkspace_ == QStringLiteral("system")) return QStringLiteral("Система");
    return QStringLiteral("Главная");
}

void DesktopWindow::updateGreeting()
{
    if (workspaceHeading_ == nullptr) return;
    if (activeWorkspace_ == QStringLiteral("studio")) {
        workspaceHeading_->setText(QStringLiteral("Рабочая студия"));
    } else if (activeWorkspace_ == QStringLiteral("play")) {
        workspaceHeading_->setText(QStringLiteral("Время играть"));
    } else if (activeWorkspace_ == QStringLiteral("system")) {
        workspaceHeading_->setText(QStringLiteral("Управление Duck"));
    } else {
        workspaceHeading_->setText(QStringLiteral("Добро пожаловать домой"));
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
        preferred = {QStringLiteral("reaper-workbench"), QStringLiteral("ventusample-workbench"),
                     QStringLiteral("pytyliki-workbench"), QStringLiteral("jora"),
                     QStringLiteral("mora-commons"), QStringLiteral("abriganza"),
                     QStringLiteral("poi"), QStringLiteral("setupup")};
    } else if (activeWorkspace_ == QStringLiteral("play")) {
        preferred = {QStringLiteral("illidia"), QStringLiteral("gamecharager"),
                     QStringLiteral("mora-boost"), QStringLiteral("gamepad-hardware"),
                     QStringLiteral("hardware-monitor"), QStringLiteral("unify"),
                     QStringLiteral("poi"), QStringLiteral("setupup")};
    } else if (activeWorkspace_ == QStringLiteral("system")) {
        preferred = {QStringLiteral("sestem"), QStringLiteral("setupup"),
                     QStringLiteral("security"), QStringLiteral("updates"),
                     QStringLiteral("hardware-monitor"), QStringLiteral("driver-manager"),
                     QStringLiteral("continuity"), QStringLiteral("provenance")};
    } else {
        preferred = {QStringLiteral("abriganza"), QStringLiteral("poi"),
                     QStringLiteral("kavun"), QStringLiteral("orriganize"),
                     QStringLiteral("sestem"), QStringLiteral("setupup"),
                     QStringLiteral("illidia"), QStringLiteral("unify")};
    }

    QSet<QString> used;
    QStringList selected;
    for (const QString &id : preferred) {
        if (catalog_.find(id) != nullptr && !used.contains(id) && selected.size() < 8) {
            selected.push_back(id);
            used.insert(id);
        }
    }
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (selected.size() >= 8) break;
        if (!used.contains(application.id)) {
            selected.push_back(application.id);
            used.insert(application.id);
        }
    }

    int index = 0;
    for (const QString &id : selected) {
        const ApplicationInfo *application = catalog_.find(id);
        if (application == nullptr) continue;
        auto *button = new QPushButton(
            QStringLiteral("%1\n%2").arg(glyphForCategory(application->category), application->name),
            this);
        button->setObjectName(QStringLiteral("shortcutTile"));
        button->setToolTip(QStringLiteral("%1\n%2").arg(application->name, statusText(*application)));
        button->setMinimumHeight(76);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        pinnedGrid_->addWidget(button, index / 2, index % 2);
        ++index;
    }
}

void DesktopWindow::showLauncher(const QString &initialQuery)
{
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setObjectName(QStringLiteral("appLauncherDialog"));
    dialog->setWindowTitle(QStringLiteral("Duck · Start"));
    dialog->resize(760, 610);
    dialog->setStyleSheet(desktopStyle());

    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("Все приложения"), dialog);
    title->setObjectName(QStringLiteral("heroTitle"));
    layout->addWidget(title);

    auto *filters = new QHBoxLayout;
    auto *search = new QLineEdit(dialog);
    search->setObjectName(QStringLiteral("launcherSearch"));
    search->setPlaceholderText(QStringLiteral("Введите название или назначение…"));
    auto *category = new QComboBox(dialog);
    category->setObjectName(QStringLiteral("launcherCategory"));
    category->addItem(QStringLiteral("Все категории"), QString());
    QStringList categories;
    QSet<QString> uniqueCategories;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (!application.category.isEmpty() && !uniqueCategories.contains(application.category)) {
            uniqueCategories.insert(application.category);
            categories.push_back(application.category);
        }
    }
    std::sort(categories.begin(), categories.end(), [](const QString &left, const QString &right) {
        return left.toCaseFolded() < right.toCaseFolded();
    });
    for (const QString &entry : categories) category->addItem(entry, entry);
    filters->addWidget(search, 1);
    filters->addWidget(category);
    layout->addLayout(filters);

    auto *resultCount = new QLabel(dialog);
    resultCount->setObjectName(QStringLiteral("mutedText"));
    layout->addWidget(resultCount);

    auto *scroll = new QScrollArea(dialog);
    scroll->setWidgetResizable(true);
    auto *gridHost = new QWidget(scroll);
    auto *grid = new QGridLayout(gridHost);
    grid->setContentsMargins(4, 4, 8, 8);
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(10);
    scroll->setWidget(gridHost);
    layout->addWidget(scroll, 1);

    const auto rebuild = [this, search, category, resultCount, grid, gridHost, dialog] {
        while (QLayoutItem *item = grid->takeAt(0)) {
            if (QWidget *widget = item->widget()) widget->deleteLater();
            delete item;
        }

        const QString query = search->text().trimmed().toCaseFolded();
        const QString selectedCategory = category->currentData().toString();
        int visible = 0;
        for (const ApplicationInfo &application : catalog_.applications()) {
            if (!selectedCategory.isEmpty() && application.category != selectedCategory) continue;
            if (!query.isEmpty()
                && !application.name.toCaseFolded().contains(query)
                && !application.id.toCaseFolded().contains(query)
                && !application.description.toCaseFolded().contains(query)) {
                continue;
            }

            auto *button = new QPushButton(
                QStringLiteral("%1\n%2\n%3")
                    .arg(glyphForCategory(application.category), application.name, statusText(application)),
                gridHost);
            button->setObjectName(QStringLiteral("launcherAppButton"));
            button->setMinimumSize(150, 104);
            button->setToolTip(application.description);
            const QString id = application.id;
            connect(button, &QPushButton::clicked, dialog, [this, dialog, id] {
                dialog->close();
                openApplication(id);
            });
            grid->addWidget(button, visible / 4, visible % 4);
            ++visible;
        }
        resultCount->setText(QStringLiteral("%1 приложений").arg(visible));
    };

    connect(search, &QLineEdit::textChanged, dialog, [rebuild](const QString &) { rebuild(); });
    connect(category, &QComboBox::currentTextChanged, dialog, [rebuild](const QString &) { rebuild(); });
    search->setText(initialQuery);
    rebuild();
    search->setFocus(Qt::OtherFocusReason);
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void DesktopWindow::showQuickSettings()
{
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Быстрые настройки Duck"));
    dialog->resize(430, 330);
    dialog->setStyleSheet(desktopStyle());
    auto *layout = new QVBoxLayout(dialog);

    auto *title = new QLabel(QStringLiteral("Быстрые настройки"), dialog);
    title->setObjectName(QStringLiteral("cardTitle"));
    layout->addWidget(title);

    QScreen *activeScreen = screen();
    if (activeScreen == nullptr) activeScreen = QGuiApplication::primaryScreen();
    QString displayDescription = QStringLiteral("Дисплей: данные недоступны");
    if (activeScreen != nullptr) {
        const QRect geometry = activeScreen->availableGeometry();
        displayDescription = QStringLiteral("Дисплей: %1 × %2 px · %3 DPI")
            .arg(geometry.width()).arg(geometry.height()).arg(qRound(activeScreen->logicalDotsPerInch()));
    }
    auto *details = new QLabel(
        QStringLiteral("%1\nАктивное пространство: %2\nМониторов обнаружено: %3")
            .arg(displayDescription, workspaceName()).arg(QGuiApplication::screens().size()),
        dialog);
    details->setWordWrap(true);
    details->setObjectName(QStringLiteral("mutedText"));
    layout->addWidget(details);

    auto *fullscreen = new QPushButton(
        isFullScreen() ? QStringLiteral("Выйти из полного экрана") : QStringLiteral("Полный экран"),
        dialog);
    connect(fullscreen, &QPushButton::clicked, dialog, [this, dialog] {
        isFullScreen() ? showMaximized() : showFullScreen();
        dialog->close();
    });
    auto *settings = new QPushButton(QStringLiteral("Открыть SetupUP"), dialog);
    connect(settings, &QPushButton::clicked, dialog, [this, dialog] {
        dialog->close();
        openApplication(QStringLiteral("setupup"));
    });
    auto *close = new QPushButton(QStringLiteral("Закрыть"), dialog);
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    layout->addWidget(fullscreen);
    layout->addWidget(settings);
    layout->addStretch(1);
    layout->addWidget(close);
    dialog->show();
}

void DesktopWindow::showNotifications()
{
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Уведомления Duck"));
    dialog->resize(420, 300);
    dialog->setStyleSheet(desktopStyle());
    auto *layout = new QVBoxLayout(dialog);

    auto *title = new QLabel(QStringLiteral("Центр уведомлений"), dialog);
    title->setObjectName(QStringLiteral("cardTitle"));
    layout->addWidget(title);

    auto *emptyState = new QLabel(
        QStringLiteral("Новых уведомлений нет. Когда нативные приложения передадут событие, оно появится здесь."),
        dialog);
    emptyState->setWordWrap(true);
    emptyState->setObjectName(QStringLiteral("mutedText"));
    layout->addWidget(emptyState);
    layout->addStretch(1);

    auto *close = new QPushButton(QStringLiteral("Закрыть"), dialog);
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    layout->addWidget(close);
    dialog->show();
}

void DesktopWindow::refreshContinuumContext()
{
    if (continuumStatus_ == nullptr) return;
    if (continuumStore_ == nullptr) {
        continuumStatus_->setText(QStringLiteral("DISPLAY / UNAVAILABLE"));
        return;
    }

    QScreen *activeScreen = screen();
    if (activeScreen == nullptr) activeScreen = QGuiApplication::primaryScreen();
    if (activeScreen == nullptr) {
        continuumStatus_->setText(QStringLiteral("DISPLAY / UNKNOWN"));
        return;
    }

    const QRect geometry = activeScreen->availableGeometry();
    const int dpi = qRound(activeScreen->logicalDotsPerInch());
    if (geometry.width() <= 0 || geometry.height() <= 0 || dpi < 40 || dpi > 1000) {
        continuumStatus_->setText(QStringLiteral("DISPLAY / INVALID"));
        return;
    }

    bool hardwareKeyboard = false;
    bool pointingDevice = false;
    for (const QInputDevice *device : QInputDevice::devices()) {
        if (device == nullptr) continue;
        hardwareKeyboard = hardwareKeyboard || device->type() == QInputDevice::DeviceType::Keyboard;
        pointingDevice = pointingDevice || device->type() == QInputDevice::DeviceType::Mouse
            || device->type() == QInputDevice::DeviceType::TouchPad;
    }

    const uint64_t sourceTimestampNs =
        static_cast<uint64_t>(QDateTime::currentMSecsSinceEpoch()) * UINT64_C(1000000);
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
    context.source_timestamp_ns =
        static_cast<uint64_t>(QDateTime::currentMSecsSinceEpoch()) * UINT64_C(1000000);

    if (dak_global_state_publish_device(continuumStore_, &context) != DAK_CONTINUUM_OK) {
        continuumStatus_->setText(QStringLiteral("CONTINUUM / PUBLISH ERROR"));
        return;
    }

    dak_global_state_view view{};
    if (dak_global_state_acquire(continuumStore_, &view) != DAK_CONTINUUM_OK) {
        continuumStatus_->setText(QStringLiteral("CONTINUUM / SNAPSHOT UNAVAILABLE"));
        return;
    }
    if (view.snapshot == nullptr) {
        (void)dak_global_state_release(&view);
        continuumStatus_->setText(QStringLiteral("CONTINUUM / EMPTY SNAPSHOT"));
        return;
    }

    const uint32_t nextPolicyColumns = columns >= 1u && columns <= 6u ? columns : 4u;
    const bool gridPolicyChanged = nextPolicyColumns != gridPolicyColumns_ || nextLayout != layoutLabel_;
    gridPolicyColumns_ = nextPolicyColumns;
    layoutLabel_ = nextLayout;
    QString processorSummary = QStringLiteral("CPU/MEMORY UNKNOWN");
    if (snapshot->processor.status == static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE)) {
        QStringList processorParts;
        if ((snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_LOGICAL_CPUS) != 0u) {
            processorParts.push_back(QStringLiteral("CPU %1").arg(snapshot->processor.logical_cpu_count));
        }
        if ((snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_MEMORY) != 0u) {
            const uint64_t totalMiB = snapshot->processor.memory_total_bytes / UINT64_C(1048576);
            const uint64_t availableMiB = snapshot->processor.memory_available_bytes / UINT64_C(1048576);
            processorParts.push_back(QStringLiteral("RAM %1/%2 MiB").arg(availableMiB).arg(totalMiB));
        }
        if (!processorParts.isEmpty()) summary += QStringLiteral("  ·  ") + processorParts.join(QStringLiteral(" · "));
    }
    continuumStatus_->setText(summary);
    (void)dak_global_state_release(&view);
    if (gridPolicyChanged) updateGridColumns();
}

void DesktopWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    QTimer::singleShot(0, this, [this] { updateGridColumns(); });
}

void DesktopWindow::updateGridColumns()
{
    if (gridScroll_ == nullptr) return;
    const int width = gridScroll_->viewport()->width();
    if (width <= static_cast<int>(kGridHorizontalMarginDp)) return;

    dak_layout_policy_v1 policy{};
    policy.grid_columns = gridPolicyColumns_;
    const uint32_t logicalWidth = static_cast<uint32_t>(
        width - static_cast<int>(kGridHorizontalMarginDp));
    const uint32_t nextColumns = dak_layout_grid_columns_for_width(
        &policy, logicalWidth, kGridMinimumCardWidthDp, kGridGapDp);
    if (nextColumns == 0u || nextColumns == gridColumns_) return;

    gridColumns_ = nextColumns;
    if (grid_ != nullptr) rebuildGrid();
}

void DesktopWindow::rebuildGrid()
{
    while (QLayoutItem *item = grid_->takeAt(0)) {
        QWidget *widget = item->widget();
        if (widget != nullptr && widget != emptyState_) widget->deleteLater();
        if (widget == emptyState_) widget->hide();
        delete item;
    }
    const QString query = search_->text().trimmed().toCaseFolded();
    const QString selectedCategory = category_->currentText();
    int visible = 0;
    int index = 0;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (selectedCategory != QStringLiteral("Все приложения") && application.category != selectedCategory) continue;
        if (!query.isEmpty() && !application.name.toCaseFolded().contains(query)
            && !application.id.toCaseFolded().contains(query)
            && !application.description.toCaseFolded().contains(query)) continue;

        auto *card = new QFrame(gridHost_);
        card->setObjectName(QStringLiteral("appCard"));
        card->setStyleSheet(cardStyle());
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 16, 18, 16);
        cardLayout->setSpacing(9);
        auto *name = new QLabel(application.name, card);
        name->setObjectName(QStringLiteral("appName"));
        name->setWordWrap(true);
        auto *state = new QLabel(statusText(application), card);
        state->setObjectName(QStringLiteral("appState"));
        state->setWordWrap(true);
        auto *description = new QLabel(application.description, card);
        description->setObjectName(QStringLiteral("appDescription"));
        description->setWordWrap(true);
        description->setMinimumHeight(38);
        description->setMaximumHeight(52);
        auto *button = new QPushButton(application.launchable ? QStringLiteral("Открыть") : QStringLiteral("Подробнее"), card);
        button->setObjectName(QStringLiteral("launchButton"));
        button->setMinimumHeight(40);
        cardLayout->addWidget(name);
        cardLayout->addWidget(state);
        cardLayout->addWidget(description, 1);
        cardLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = application.id] { openApplication(id); });
        grid_->addWidget(card, index / static_cast<int>(gridColumns_), index % static_cast<int>(gridColumns_));
        ++index;
        ++visible;
    }
    if (visible == 0 && emptyState_ != nullptr) {
        emptyState_->setText(query.isEmpty()
            ? QStringLiteral("В этой категории пока нет приложений.")
            : QStringLiteral("Ничего не найдено. Измените запрос или выберите другую категорию."));
        grid_->addWidget(emptyState_, 0, 0, 1, static_cast<int>(gridColumns_));
        emptyState_->show();
    }

    for (int column = 0; column < 6; ++column) {
        grid_->setColumnStretch(column, 0);
    }
    for (uint32_t column = 0u; column < gridColumns_; ++column) {
        grid_->setColumnStretch(static_cast<int>(column), 1);
    }
    status_->setText(QStringLiteral("%1 приложений · %2 нативных модулей · %3 подключаемых процессов · %4 колонки")
        .arg(visible).arg(catalog_.nativeCount()).arg(catalog_.launchableCount()).arg(gridColumns_));
}

QString DesktopWindow::statusText(const ApplicationInfo &application) const
{
    if (!application.nativeAction.isEmpty()) return QStringLiteral("NATIVE · встроенный модуль");
    if (application.installedPackage) return QStringLiteral("INSTALLED · VERIFIED · %1").arg(application.packageVersion);
    if (application.launchable) return QStringLiteral("READY · подключённый процесс");
    return QStringLiteral("NOT PORTED · спецификация / прототип");
}

void DesktopWindow::openApplication(const QString &id)
{
    const ApplicationInfo *application = catalog_.find(id);
    if (application == nullptr) {
        if (status_ != nullptr) status_->setText(QStringLiteral("Приложение не найдено в текущем каталоге."));
        return;
    }
    if (status_ != nullptr) status_->setText(QStringLiteral("Открывается: %1").arg(application->name));
    if (!application->nativeAction.isEmpty()) {
        NativeApps::open(application->nativeAction, application->id, application->name, this);
        return;
    }
    if (application->launchable) {
        launchProcess(*application);
        return;
    }
    showApplicationInfo(*application);
}

void DesktopWindow::launchProcess(const ApplicationInfo &application)
{
    if (application.installedPackage) {
        const QString details = QStringLiteral(
            "Запустить %1 версии %2?\n\nИздатель: %3\nЦелевая платформа: %4\nSHA-256: %5\n\n"
            "Программа будет запущена с правами текущего пользователя без shell и без повышения привилегий.")
            .arg(application.name, application.packageVersion, application.packageRepository,
                 application.packageTarget, application.packageSha256);
        if (QMessageBox::question(this, QStringLiteral("Duck · Подтверждение запуска"),
                                  details, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
            != QMessageBox::Yes) {
            return;
        }
    }
    QString error;
    QProcess *process = launcher_.start(application, &error);
    if (process == nullptr) {
        QMessageBox::warning(this, QStringLiteral("Duck · %1").arg(application.name), error);
        if (status_ != nullptr) status_->setText(QStringLiteral("Не удалось запустить %1.").arg(application.name));
        return;
    }

    bool guiProcess = application.installedPackage
        || application.id == QStringLiteral("ventusample-workbench")
        || application.id == QStringLiteral("oplague-workbench");
#ifdef Q_OS_WIN
    guiProcess = guiProcess || application.id == QStringLiteral("pytyliki-workbench");
#endif
    if (guiProcess) {
        if (status_ != nullptr) status_->setText(QStringLiteral("%1 запущено в отдельном окне.").arg(application.name));
        connect(process, &QProcess::finished, this, [this, name = application.name](int, QProcess::ExitStatus) {
            if (status_ != nullptr) status_->setText(QStringLiteral("%1 закрыто.").arg(name));
        });
        connect(process, &QProcess::errorOccurred, this, [this, process, name = application.name](QProcess::ProcessError) {
            if (process->state() == QProcess::NotRunning) {
                QMessageBox::warning(this, QStringLiteral("Duck"), QStringLiteral("%1: %2").arg(name, process->errorString()));
            }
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
    connect(process, &QProcess::finished, dialog, [process, output](int code, QProcess::ExitStatus) {
        output->appendPlainText(QStringLiteral("\n[process finished: %1]").arg(code));
        process->deleteLater();
    });
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    dialog->show();
}

QString DesktopWindow::statusText(const ApplicationInfo &application) const
{
    if (!application.nativeAction.isEmpty()) return QStringLiteral("NATIVE · встроенная панель");
    if (application.launchable) return QStringLiteral("READY · отдельный процесс");
    return QStringLiteral("NOT PORTED · спецификация / прототип");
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
