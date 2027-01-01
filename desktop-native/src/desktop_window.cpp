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
#ifndef DUCKOS_SOURCE_ROOT
#define DUCKOS_SOURCE_ROOT "."
#endif

struct MoraPalette {
    QString canvas;
    QString page;
    QString surface;
    QString elevated;
    QString text;
    QString secondary;
    QString muted;
    QString border;
    QString accent;
    QString accentStrong;
};

MoraPalette loadMoraPalette()
{
    MoraPalette palette{
        QStringLiteral("#090A0D"), QStringLiteral("#111317"), QStringLiteral("#191C21"),
        QStringLiteral("#242830"), QStringLiteral("#F6F2E8"), QStringLiteral("#D4D0C5"),
        QStringLiteral("#AAA79F"), QStringLiteral("#4A4D52"), QStringLiteral("#E3B72F"),
        QStringLiteral("#FFE36C")
    };

    const QString tokenPath = QDir(QString::fromUtf8(DUCKOS_SOURCE_ROOT))
        .filePath(QStringLiteral("design-system/mora-visual-tokens.v1.json"));
    QFile tokenFile(tokenPath);
    if (!tokenFile.open(QIODevice::ReadOnly)) return palette;

    const QJsonDocument document = QJsonDocument::fromJson(tokenFile.readAll());
    if (!document.isObject()) return palette;
    const QJsonObject palettes = document.object().value(QStringLiteral("palettes")).toObject();
    const QJsonObject dark = palettes.value(QStringLiteral("dark")).toObject();
    if (dark.isEmpty()) return palette;

    const auto token = [&dark](const QString &name, const QString &fallback) {
        const QString value = dark.value(name).toString();
        return value.startsWith(QLatin1Char('#')) && value.size() == 7 ? value : fallback;
    };
    palette.canvas = token(QStringLiteral("canvas"), palette.canvas);
    palette.page = token(QStringLiteral("page"), palette.page);
    palette.surface = token(QStringLiteral("surface"), palette.surface);
    palette.elevated = token(QStringLiteral("elevated"), palette.elevated);
    palette.text = token(QStringLiteral("text"), palette.text);
    palette.secondary = token(QStringLiteral("secondary"), palette.secondary);
    palette.muted = token(QStringLiteral("muted"), palette.muted);
    palette.border = token(QStringLiteral("border"), palette.border);
    palette.accent = token(QStringLiteral("accent"), palette.accent);
    palette.accentStrong = token(QStringLiteral("accentStrong"), palette.accentStrong);
    return palette;
}

const MoraPalette &moraPalette()
{
    static const MoraPalette palette = loadMoraPalette();
    return palette;
}

QString desktopStyleSheet()
{
    const MoraPalette &p = moraPalette();
    return QStringLiteral(
        "QMainWindow, QWidget { color:%1; font-family:'Segoe UI'; font-size:9pt; }"
        "QWidget#moraDesktopRoot { background:%2; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:%3; color:%1; border:1px solid %4; border-radius:10px; padding:9px 11px; selection-background-color:%5; }"
        "QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus { border:1px solid %5; }"
        "QPushButton { background:%6; color:%1; border:1px solid %4; border-radius:10px; padding:9px 13px; }"
        "QPushButton:hover { border-color:%5; background:%7; }"
        "QPushButton:pressed { background:%5; color:%2; }"
        "QScrollArea { border:0; background:transparent; }"
        "QScrollArea QWidget#qt_scrollarea_viewport { background:%2; }"
        "QScrollBar:vertical { width:8px; margin:2px; background:transparent; }"
        "QScrollBar::handle:vertical { min-height:30px; border-radius:4px; background:%4; }"
        "QScrollBar::handle:vertical:hover { background:%5; }"
        "QFrame#moraHeroPanel { border:1px solid %4; border-radius:20px; background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %7,stop:.58 %3,stop:1 %2); }"
        "QLabel#heroEyebrow { color:%8; font-size:8px; font-weight:800; letter-spacing:2px; }"
        "QLabel#heroTitle { color:%1; font-size:25px; font-weight:800; }"
        "QLabel#heroText { color:%8; font-size:9px; }"
        "QLabel#heroSeal { color:%5; background:rgba(227,183,47,24); border:1px solid %4; border-radius:15px; font-size:14px; font-weight:800; padding:16px; }"
        "QLabel#appCount { color:%8; font-size:8px; }"
        "QFrame#appCard { background:%3; border:1px solid %4; border-radius:15px; }"
        "QFrame#appCard:hover { border:1px solid %5; background:%7; }"
        "QLabel#appName { color:%1; font-size:14px; font-weight:750; }"
        "QLabel#appState { color:%5; font-size:8px; font-weight:700; }"
        "QPushButton#launchButton { background:%5; color:%2; border:1px solid %9; border-radius:9px; padding:9px 14px; font-weight:800; }"
        "QPushButton#launchButton:hover { background:%10; border-color:%10; }"
    ).arg(p.text).arg(p.canvas).arg(p.surface).arg(p.border).arg(p.accent)
     .arg(p.elevated).arg(p.page).arg(p.secondary).arg(p.accentStrong).arg(p.accentStrong);
}

QString cardStyle()
{
    const MoraPalette &p = moraPalette();
    return QStringLiteral(
        "QFrame#appCard { background:%1; border:1px solid %2; border-radius:15px; }"
        "QFrame#appCard:hover { border:1px solid %3; background:%4; }"
        "QLabel#appName { color:%5; font-size:14px; font-weight:750; }"
        "QLabel#appState { color:%3; font-size:8px; font-weight:700; }"
        "QPushButton#launchButton { background:%3; color:%6; border:1px solid %7; border-radius:9px; padding:9px 14px; font-weight:800; }"
        "QPushButton#launchButton:hover { background:%8; border-color:%8; }")
        .arg(p.surface).arg(p.border).arg(p.accent).arg(p.elevated)
        .arg(p.text).arg(p.canvas).arg(p.accentStrong).arg(p.accentStrong);
}
}

QString desktopStyle()
{
    return QStringLiteral(R"(
        QMainWindow, QWidget#desktopRoot {
            background: #F6F0E8;
            color: #2D211B;
            font-family: "Segoe UI", "Noto Sans", sans-serif;
            font-size: 10pt;
        }
        QFrame#topSystemBar, QFrame#appRail, QFrame#orbitRail,
        QFrame#heroCard, QFrame#recentCard, QFrame#orbitCard,
        QFrame#dockBar {
            background: #FBF7F1;
            border: 1px solid #D9C9BA;
            border-radius: 16px;
        }
        QFrame#topSystemBar { border-radius: 14px; }
        QFrame#heroCard { background: #EFE3D6; border-color: #E5D1BC; }
        QFrame#dockBar { background: #FBF7F1; border-radius: 18px; }
        QLabel#brandMark { color: #B96F5D; font-size: 16pt; font-weight: 900; }
        QLabel#brandName { color: #2D211B; font-size: 10pt; font-weight: 800; letter-spacing: 2px; }
        QLabel#eyebrow { color: #8B7668; font-size: 8pt; font-weight: 800; letter-spacing: 1.5px; }
        QLabel#mutedText { color: #8B7668; }
        QLabel#cardTitle { color: #2D211B; font-size: 11pt; font-weight: 800; }
        QLabel#heroTitle { color: #2D211B; font-size: 25pt; font-weight: 800; }
        QLabel#heroCopy { color: #5C4539; font-size: 10pt; }
        QLabel#statusText { color: #64765E; font-size: 9pt; font-weight: 700; }
        QLabel#clockLabel { color: #2D211B; font-size: 10pt; font-weight: 800; }
        QLabel#continuumStatus { color: #8B7668; font-size: 8pt; }
        QLineEdit, QComboBox {
            background: #FFFFFF;
            color: #2D211B;
            border: 1px solid #D9C9BA;
            border-radius: 9px;
            padding: 8px 10px;
            min-height: 20px;
            selection-background-color: #F4D8CE;
        }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #B96F5D; }
        QPushButton {
            background: #F4EAE0;
            color: #2D211B;
            border: 1px solid #D9C9BA;
            border-radius: 10px;
            padding: 8px 12px;
            font-weight: 700;
        }
        QPushButton:hover { background: #F4D8CE; border-color: #B96F5D; }
        QPushButton:pressed { background: #E5D1BC; }
        QPushButton#startButton, QPushButton#primaryButton {
            background: #B96F5D;
            color: #FFFFFF;
            border: 1px solid #B96F5D;
        }
        QPushButton#startButton:hover, QPushButton#primaryButton:hover {
            background: #A95F50;
            border-color: #A95F50;
        }
        QPushButton#shortcutTile {
            background: #F8F2EC;
            border: 1px solid #E2D4C7;
            border-radius: 12px;
            min-height: 66px;
            padding: 8px 4px;
            font-size: 9pt;
            font-weight: 800;
        }
        QPushButton#dockApp {
            background: transparent;
            border: 0;
            border-radius: 9px;
            padding: 7px 10px;
            font-weight: 700;
        }
        QPushButton#dockApp:hover { background: #F4D8CE; }
        QPushButton#quietButton {
            background: transparent;
            border: 1px solid transparent;
            color: #5C4539;
        }
        QPushButton#quietButton:hover { background: #F4D8CE; border-color: #E9A18B; }
        QProgressBar#categoryBar {
            background: #E5D1BC;
            border: 0;
            border-radius: 4px;
            max-height: 7px;
            min-height: 7px;
        }
        QProgressBar#categoryBar::chunk {
            background: #B96F5D;
            border-radius: 4px;
        }
        QScrollArea { border: 0; background: transparent; }
        QScrollArea QWidget { background: transparent; }
        QPlainTextEdit {
            background: #FFFFFF;
            color: #2D211B;
            border: 1px solid #D9C9BA;
            border-radius: 10px;
        }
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
    setWindowTitle(QStringLiteral("MORA · DAK Desktop"));
    setObjectName(QStringLiteral("moraDesktopWindow"));
    resize(1440, 900);
    setMinimumSize(960, 640);
    setStyleSheet(desktopStyleSheet());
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
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("moraDesktopRoot"));
    auto *layout = new QVBoxLayout(root);
    layout->setContentsMargins(28, 22, 28, 20);
    layout->setSpacing(13);

    auto *top = new QHBoxLayout;
    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK CONTINUUM"), root);
    brand->setStyleSheet(QStringLiteral("font-size:16px; font-weight:850; color:%1; letter-spacing:1px;").arg(moraPalette().accent));
    continuumStatus_ = new QLabel(QStringLiteral("CONTINUUM / INITIALIZING"), root);
    continuumStatus_->setStyleSheet(QStringLiteral("font-size:8px; color:%1; background:%2; border:1px solid %3; border-radius:9px; padding:7px 10px;").arg(moraPalette().secondary, moraPalette().surface, moraPalette().border));
    clock_ = new QLabel(root);
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    clock_->setStyleSheet(QStringLiteral("font-size:12px; color:%1; font-weight:650;").arg(moraPalette().text));
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(continuumStatus_);
    top->addSpacing(18);
    top->addWidget(clock_);
    layout->addLayout(top);

    auto *headline = new QLabel(QStringLiteral("Живая рабочая среда DAK"), root);
    headline->setStyleSheet(QStringLiteral("font-size:8px; font-weight:800; color:%1; letter-spacing:2px;").arg(moraPalette().accent));
    auto *subtitle = new QLabel(QStringLiteral("Native Qt desktop · реальные окна и процессы · без браузера, WebView и HTML-оболочки"), root);
    subtitle->setStyleSheet(QStringLiteral("color:%1; font-size:9px;").arg(moraPalette().secondary));
    layout->addWidget(headline);
    layout->addWidget(subtitle);

    auto *hero = new QFrame(root);
    hero->setObjectName(QStringLiteral("moraHeroPanel"));
    hero->setMinimumHeight(132);
    hero->setMaximumHeight(156);
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(22, 17, 22, 17);
    auto *heroCopy = new QVBoxLayout;
    heroCopy->setSpacing(7);
    auto *heroEyebrow = new QLabel(QStringLiteral("MORA / FIELD NOTES    ·    NATIVE HOST"), hero);
    heroEyebrow->setObjectName(QStringLiteral("heroEyebrow"));
    auto *heroTitle = new QLabel(QStringLiteral("Рабочая среда без границ"), hero);
    heroTitle->setObjectName(QStringLiteral("heroTitle"));
    auto *heroText = new QLabel(QStringLiteral("Приложения, локальные процессы и инструменты DAK — в едином рабочем пространстве."), hero);
    heroText->setObjectName(QStringLiteral("heroText"));
    heroText->setWordWrap(true);
    heroCopy->addWidget(heroEyebrow);
    heroCopy->addWidget(heroTitle);
    heroCopy->addWidget(heroText);
    auto *heroSeal = new QLabel(QStringLiteral("MORA\nDAK"), hero);
    heroSeal->setObjectName(QStringLiteral("heroSeal"));
    heroSeal->setAlignment(Qt::AlignCenter);
    heroSeal->setMinimumWidth(86);
    heroLayout->addLayout(heroCopy, 1);
    heroLayout->addWidget(heroSeal, 0, Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(hero);

    auto *toolbar = new QHBoxLayout;
    search_ = new QLineEdit(root);
    search_->setPlaceholderText(QStringLiteral("Найти приложение…"));
    category_ = new QComboBox(root);
    category_->addItems({QStringLiteral("Все приложения"), QStringLiteral("System"), QStringLiteral("Developer Tools"),
                         QStringLiteral("Productivity"), QStringLiteral("Multimedia"), QStringLiteral("Games"),
                         QStringLiteral("Tools"), QStringLiteral("Applications"), QStringLiteral("Utilities")});
    toolbar->addWidget(search_, 1);
    toolbar->addWidget(category_);
    layout->addLayout(toolbar);

    auto *catalogHeading = new QHBoxLayout;
    auto *catalogLabel = new QLabel(QStringLiteral("ПРИЛОЖЕНИЯ"), root);
    catalogLabel->setStyleSheet(QStringLiteral("font-size:10px; font-weight:850; letter-spacing:2px; color:%1;").arg(moraPalette().accent));
    status_ = new QLabel(root);
    status_->setObjectName(QStringLiteral("appCount"));
    status_->setStyleSheet(QStringLiteral("color:%1; font-size:8px;").arg(moraPalette().secondary));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    layout->addLayout(catalogHeading);

    pinnedGrid_ = new QGridLayout;
    pinnedGrid_->setContentsMargins(0, 6, 0, 0);
    pinnedGrid_->setHorizontalSpacing(8);
    pinnedGrid_->setVerticalSpacing(8);
    leftLayout->addLayout(pinnedGrid_);
    leftLayout->addStretch(1);

    auto *allAppsButton = new QPushButton(QStringLiteral("Все приложения  →"), leftRail);
    allAppsButton->setObjectName(QStringLiteral("primaryButton"));
    allAppsButton->setMinimumHeight(42);
    connect(allAppsButton, &QPushButton::clicked, this, [this] { showLauncher(); });
    leftLayout->addWidget(allAppsButton);

    auto *canvas = new QFrame(root);
    canvas->setObjectName(QStringLiteral("workspaceCanvas"));
    canvas->setStyleSheet(QStringLiteral("QFrame#workspaceCanvas { background:transparent; border:0; }"));
    auto *canvasLayout = new QVBoxLayout(canvas);
    canvasLayout->setContentsMargins(0, 0, 0, 0);
    canvasLayout->setSpacing(12);

    auto *hero = makeCard(canvas, QStringLiteral("heroCard"));
    auto *heroLayout = qobject_cast<QVBoxLayout *>(hero->layout());
    heroLayout->addWidget(makeEyebrow(QStringLiteral("DAK  /  ВАШЕ РАБОЧЕЕ ПРОСТРАНСТВО"), hero));
    workspaceHeading_ = new QLabel(hero);
    workspaceHeading_->setObjectName(QStringLiteral("heroTitle"));
    workspaceHeading_->setWordWrap(true);
    heroLayout->addWidget(workspaceHeading_);

    auto *heroCopy = new QLabel(
        QStringLiteral("Спокойное пространство для приложений, проектов и повседневной работы. "
                       "Все основные действия доступны из ярлыков и нижней панели."),
        hero);
    heroCopy->setObjectName(QStringLiteral("heroCopy"));
    heroCopy->setWordWrap(true);
    heroLayout->addWidget(heroCopy);

    auto *heroActions = new QHBoxLayout;
    auto *openCatalog = new QPushButton(QStringLiteral("Открыть каталог"), hero);
    openCatalog->setObjectName(QStringLiteral("primaryButton"));
    connect(openCatalog, &QPushButton::clicked, this, [this] { showLauncher(); });
    auto *openFiles = new QPushButton(QStringLiteral("Открыть файлы"), hero);
    connect(openFiles, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("desktop")); });
    heroActions->addWidget(openCatalog);
    heroActions->addWidget(openFiles);
    heroActions->addStretch(1);
    heroLayout->addLayout(heroActions);

    auto *recent = makeCard(canvas, QStringLiteral("recentCard"));
    auto *recentLayout = qobject_cast<QVBoxLayout *>(recent->layout());
    recentLayout->addWidget(makeEyebrow(QStringLiteral("БЫСТРЫЙ ДОСТУП"), recent));
    auto *recentActions = new QHBoxLayout;
    const auto addRecentButton = [this, recent, recentActions](const QString &label, const QString &id) {
        auto *button = new QPushButton(label, recent);
        button->setObjectName(QStringLiteral("recentAction"));
        button->setMinimumHeight(48);
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        recentActions->addWidget(button);
    };
    addRecentButton(QStringLiteral("Заметки"), QStringLiteral("poi"));
    addRecentButton(QStringLiteral("Система"), QStringLiteral("sestem"));
    addRecentButton(QStringLiteral("Игры"), QStringLiteral("illidia"));
    addRecentButton(QStringLiteral("Studio"), QStringLiteral("reaper-workbench"));
    recentActions->addStretch(1);
    recentLayout->addLayout(recentActions);

    status_ = new QLabel(QStringLiteral("Рабочая среда готова."), canvas);
    status_->setObjectName(QStringLiteral("statusText"));
    canvasLayout->addWidget(hero, 0);
    canvasLayout->addWidget(recent, 0);
    canvasLayout->addWidget(status_);
    canvasLayout->addStretch(1);

    auto *rightRail = makeCard(root, QStringLiteral("rightOrbitRail"));
    rightRail->setMinimumWidth(226);
    rightRail->setMaximumWidth(272);
    auto *rightLayout = qobject_cast<QVBoxLayout *>(rightRail->layout());
    rightLayout->addWidget(makeEyebrow(QStringLiteral("ORBIT  /  ВИДЖЕТЫ"), rightRail));

    auto *catalogCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *catalogLayout = qobject_cast<QVBoxLayout *>(catalogCard->layout());
    auto *catalogTitle = new QLabel(QStringLiteral("Каталог приложений"), catalogCard);
    catalogTitle->setObjectName(QStringLiteral("cardTitle"));
    catalogLayout->addWidget(catalogTitle);
    auto *catalogCount = new QLabel(QStringLiteral("%1 элементов в каталоге").arg(catalog_.applications().size()), catalogCard);
    catalogCount->setObjectName(QStringLiteral("mutedText"));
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
        auto *value = new QLabel(QStringLiteral("%1").arg(count), row);
        value->setAlignment(Qt::AlignRight);
        labels->addWidget(name);
        labels->addStretch(1);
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

    auto *startCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *startLayout = qobject_cast<QVBoxLayout *>(startCard->layout());
    auto *startTitle = new QLabel(QStringLiteral("Быстрый старт"), startCard);
    startTitle->setObjectName(QStringLiteral("cardTitle"));
    startLayout->addWidget(startTitle);
    auto *newNote = new QPushButton(QStringLiteral("Открыть Poi"), startCard);
    newNote->setMinimumHeight(42);
    connect(newNote, &QPushButton::clicked, this, [this] { openApplication(QStringLiteral("poi")); });
    auto *startButton = new QPushButton(QStringLiteral("Открыть Start"), startCard);
    startButton->setObjectName(QStringLiteral("orbitStartButton"));
    startButton->setMinimumHeight(42);
    connect(startButton, &QPushButton::clicked, this, [this] { showLauncher(); });
    startLayout->addWidget(newNote);
    startLayout->addWidget(startButton);
    rightLayout->addWidget(startCard);

    auto *sessionCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *sessionLayout = qobject_cast<QVBoxLayout *>(sessionCard->layout());
    sessionLayout->addWidget(makeEyebrow(QStringLiteral("ТЕКУЩАЯ СЕССИЯ"), sessionCard));
    auto *sessionNote = new QLabel(
        QStringLiteral("Нативная оболочка Qt 6. Окна и запуск приложений обслуживаются хостовой ОС; "
                       "это не выдаётся за готовую графическую сессию ядра DAK."),
        sessionCard);
    sessionNote->setWordWrap(true);
    sessionNote->setObjectName(QStringLiteral("mutedText"));
    sessionLayout->addWidget(sessionNote);
    rightLayout->addWidget(sessionCard);
    rightLayout->addStretch(1);

    body->addWidget(leftRail, 0);
    body->addWidget(canvas, 1);
    body->addWidget(rightRail, 0);
    rootLayout->addLayout(body, 1);

    auto *dock = new QFrame(root);
    dock->setObjectName(QStringLiteral("dockBar"));
    auto *dockLayout = new QHBoxLayout(dock);
    dockLayout->setContentsMargins(10, 7, 10, 7);
    dockLayout->setSpacing(4);

    auto *dockStart = new QPushButton(QStringLiteral("◈"), dock);
    dockStart->setObjectName(QStringLiteral("startButton"));
    dockStart->setFixedSize(42, 38);
    dockStart->setToolTip(QStringLiteral("Меню DAK"));
    connect(dockStart, &QPushButton::clicked, this, [this] { showLauncher(); });
    dockLayout->addWidget(dockStart);

    auto *separator = new QFrame(dock);
    separator->setFrameShape(QFrame::VLine);
    separator->setStyleSheet(QStringLiteral("color:#D9C9BA;"));
    dockLayout->addWidget(separator);

    const auto addDockButton = [this, dock, dockLayout](const QString &label, const QString &id) {
        if (catalog_.find(id) == nullptr) return;
        auto *button = new QPushButton(label, dock);
        button->setObjectName(QStringLiteral("dockApp"));
        button->setMinimumHeight(36);
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        dockLayout->addWidget(button);
    };
    addDockButton(QStringLiteral("Файлы"), QStringLiteral("desktop"));
    addDockButton(QStringLiteral("Заметки"), QStringLiteral("poi"));
    addDockButton(QStringLiteral("Фото"), QStringLiteral("kavun"));
    addDockButton(QStringLiteral("Игры"), QStringLiteral("illidia"));
    addDockButton(QStringLiteral("Настройки"), QStringLiteral("setupup"));
    dockLayout->addStretch(1);

    continuumStatus_ = new QLabel(QStringLiteral("DISPLAY / DETECTING"), dock);
    continuumStatus_->setObjectName(QStringLiteral("continuumStatus"));
    dockLayout->addWidget(continuumStatus_);
    rootLayout->addWidget(dock);
    setCentralWidget(root);

    setWorkspace(activeWorkspace_);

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
    auto *quit = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    connect(quit, &QShortcut::activated, qApp, &QApplication::quit);
    auto *commandPalette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(commandPalette, &QShortcut::activated, this, [this] { showLauncher(); });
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
        clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm")));
        refreshContinuumContext();
    });
    timer->start(1000);
    clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm")));
    refreshContinuumContext();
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
        workspaceHeading_->setText(QStringLiteral("Управление DAK"));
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
    dialog->setWindowTitle(QStringLiteral("DAK · Start"));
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
    dialog->setWindowTitle(QStringLiteral("Быстрые настройки DAK"));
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
    dialog->setWindowTitle(QStringLiteral("Уведомления DAK"));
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

    const dak_global_state_v1 *snapshot = view.snapshot;
    QString summary = QStringLiteral("%1 × %2 · %3 DPI · %4 дисплея")
        .arg(snapshot->device.width_px)
        .arg(snapshot->device.height_px)
        .arg(snapshot->device.density_dpi)
        .arg(QGuiApplication::screens().size());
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
    if (gridChanged && grid_ != nullptr) rebuildGrid();
}

void DesktopWindow::rebuildGrid()
{
    while (QLayoutItem *item = grid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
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
        cardLayout->setContentsMargins(14, 12, 14, 12);
        auto *name = new QLabel(application.name, card);
        name->setObjectName(QStringLiteral("appName"));
        auto *state = new QLabel(statusText(application), card);
        state->setObjectName(QStringLiteral("appState"));
        state->setWordWrap(true);
        auto *description = new QLabel(application.description, card);
        description->setStyleSheet(QStringLiteral("color:%1; font-size:9px;").arg(moraPalette().secondary));
        description->setWordWrap(true);
        description->setMaximumHeight(42);
        auto *button = new QPushButton(application.launchable ? QStringLiteral("Открыть") : QStringLiteral("Подробнее"), card);
        button->setObjectName(QStringLiteral("launchButton"));
        cardLayout->addWidget(name);
        cardLayout->addWidget(state);
        cardLayout->addWidget(description, 1);
        cardLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, id = application.id] { openApplication(id); });
        grid_->addWidget(card, index / static_cast<int>(gridColumns_), index % static_cast<int>(gridColumns_));
        ++index;
        ++visible;
    }
    status_->setText(QStringLiteral("%1 приложений · %2 нативных модулей · %3 подключаемых процессов · %4 columns")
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
        if (QMessageBox::question(this, QStringLiteral("DAK · Подтверждение запуска"),
                                  details, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
            != QMessageBox::Yes) {
            return;
        }
    }
    QString error;
    QProcess *process = launcher_.start(application, &error);
    if (process == nullptr) {
        QMessageBox::warning(this, QStringLiteral("DAK · %1").arg(application.name), error);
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
                QMessageBox::warning(this, QStringLiteral("DAK"), QStringLiteral("%1: %2").arg(name, process->errorString()));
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
