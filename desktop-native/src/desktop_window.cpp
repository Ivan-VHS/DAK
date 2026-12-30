#include "desktop_window.hpp"
#include "native_apps.hpp"
#include "mora_visual_profile.h"

#include <QApplication>
#include <QDir>
#include <QDesktopServices>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QTabWidget>
#include <QUrl>
#include <QComboBox>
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
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollArea>
#include <QSettings>
#include <QShortcut>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QProcess>
#include <QPair>
#include <QSet>

#include <algorithm>
#include <utility>

namespace {
constexpr uint32_t kGridMinimumCardWidthDp = 248u;
constexpr uint32_t kGridHorizontalMarginDp = 14u;
constexpr uint32_t kGridGapDp = 16u;

QString themeColor(uint32_t color)
{
    return QStringLiteral("#%1")
        .arg(static_cast<qulonglong>(color), 6, 16, QLatin1Char('0'))
        .toUpper();
}

QString cardStyle()
{
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
    QString style = QStringLiteral(R"(
        QFrame#appCard {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 @raised, stop:1 @surface);
            border: 1px solid @border;
            border-radius: @panelRadiuspx;
        }
        QFrame#appCard:hover {
            background: @elevated;
            border: 1px solid @accentStrong;
        }
        QLabel#appName { color: @text; font-size: 16px; font-weight: 700; }
        QLabel#appState { color: @secondary; font-size: 10px; font-weight: 600; }
        QLabel#appDescription { color: @muted; font-size: 11px; }
        QPushButton#launchButton {
            background: @accentStrong;
            color: @onAccent;
            border: 0;
            border-radius: @controlRadiuspx;
            min-height: @targetPx;
            padding: 7px 14px;
            font-weight: 700;
        }
        QPushButton#launchButton:hover { background: @accentHover; }
        QPushButton#launchButton:focus { border: 2px solid @focus; }
    )");
    style.replace(QStringLiteral("@raised"), themeColor(theme->raised));
    style.replace(QStringLiteral("@surface"), themeColor(theme->surface));
    style.replace(QStringLiteral("@elevated"), themeColor(theme->elevated));
    style.replace(QStringLiteral("@border"), themeColor(theme->border));
    style.replace(QStringLiteral("@accentStrong"), themeColor(theme->accent_strong));
    style.replace(QStringLiteral("@accentHover"), themeColor(theme->accent_hover));
    style.replace(QStringLiteral("@text"), themeColor(theme->text));
    style.replace(QStringLiteral("@secondary"), themeColor(theme->secondary));
    style.replace(QStringLiteral("@muted"), themeColor(theme->muted));
    style.replace(QStringLiteral("@onAccent"), themeColor(theme->on_accent));
    style.replace(QStringLiteral("@focus"), themeColor(theme->focus));
    style.replace(QStringLiteral("@panelRadius"), QString::number(theme->panel_radius_px));
    style.replace(QStringLiteral("@controlRadius"), QString::number(theme->control_radius_px));
    style.replace(QStringLiteral("@target"), QString::number(theme->minimum_target_px));
    return style;
}
}

QString desktopStyle()
{
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
    QString style = QStringLiteral(R"(
        QMainWindow, QWidget#moraDesktopRoot {
            background: @page;
            color: @text;
            font-family: "Segoe UI", "Noto Sans", sans-serif;
            font-size: 10pt;
        }
        QFrame#topSystemBar, QFrame#appRail, QFrame#leftAppRail,
        QFrame#orbitRail, QFrame#rightOrbitRail, QFrame#orbitCard,
        QFrame#heroCard, QFrame#moraHeroPanel, QFrame#recentCard,
        QFrame#dockBar {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 @elevated, stop:1 @surface);
            border: 1px solid @border;
            border-radius: @panelRadiuspx;
        }
        QFrame#topSystemBar { border-radius: @controlRadiuspx; }
        QFrame#heroCard, QFrame#moraHeroPanel {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 @raised, stop:1 @elevated);
        }
        QFrame#dockBar { border-radius: @windowRadiuspx; }
        QLabel#brandMark { color: @accentStrong; font-size: 16pt; font-weight: 900; }
        QLabel#brandName { color: @text; font-size: 10pt; font-weight: 800; letter-spacing: 2px; }
        QLabel#eyebrow { color: @muted; font-size: 8pt; font-weight: 800; letter-spacing: 1.5px; }
        QLabel#mutedText { color: @muted; }
        QLabel#cardTitle { color: @text; font-size: 11pt; font-weight: 800; }
        QLabel#heroTitle { color: @text; font-size: 25pt; font-weight: 800; }
        QLabel#heroCopy, QLabel#heroText { color: @secondary; font-size: 10pt; }
        QLabel#heroEyebrow { color: @accentStrong; font-size: 8pt; font-weight: 800; letter-spacing: 1.4px; }
        QLabel#heroSeal { color: @accentStrong; background: @surface; border: 1px solid @border; border-radius: @controlRadiuspx; font-weight: 900; }
        QLabel#statusText { color: @success; font-size: 9pt; font-weight: 700; }
        QLabel#warningText { color: @warning; }
        QLabel#errorText { color: @danger; }
        QLabel#infoText { color: @info; }
        QLabel#clockLabel { color: @text; font-size: 10pt; font-weight: 800; }
        QLabel#continuumStatus { color: @muted; font-size: 8pt; }
        QLineEdit, QComboBox, QPlainTextEdit {
            background: @surface;
            color: @text;
            border: 1px solid @border;
            border-radius: @controlRadiuspx;
            padding: 8px 10px;
            min-height: 28px;
            selection-background-color: @selection;
            selection-color: @text;
        }
        QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus {
            border: 2px solid @focus;
        }
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 @raised, stop:1 @elevated);
            color: @text;
            border: 1px solid @border;
            border-radius: @controlRadiuspx;
            padding: 8px 12px;
            min-height: 28px;
            font-weight: 700;
        }
        QPushButton:hover { background: @selection; border-color: @accent; }
        QPushButton:pressed { background: @surface; }
        QPushButton:focus { border: 2px solid @focus; }
        QPushButton#startButton, QPushButton#primaryButton {
            background: @accent;
            color: @canvas;
            border: 1px solid @accent;
        }
        QPushButton#startButton:hover, QPushButton#primaryButton:hover {
            background: @accentHover;
            border-color: @accentHover;
        }
        QPushButton#quietButton { background: transparent; border-color: transparent; color: #D8D8D8; }
        QPushButton#quietButton:hover { background: #1F1F1F; border-color: #4A4A4A; }
        QPushButton#shortcutTile {
            background: @elevated;
            border: 1px solid @border;
            border-radius: @controlRadiuspx;
            min-height: @targetPx;
            padding: 8px 4px;
            font-size: 9pt;
            font-weight: 800;
        }
        QPushButton#dockApp, QPushButton#dockButton {
            background: transparent;
            border: 1px solid transparent;
            border-radius: 9px;
            padding: 7px 10px;
            font-weight: 700;
        }
        QPushButton#dockApp:hover, QPushButton#dockButton:hover { background: @selection; border-color: @border; }
        QPushButton#quietButton {
            background: transparent;
            border: 1px solid transparent;
            color: @secondary;
        }
        QPushButton#quietButton:hover { background: @selection; border-color: @border; }
        QProgressBar#categoryBar {
            background: @raised;
            border: 0;
            border-radius: 4px;
            max-height: 7px;
            min-height: 7px;
        }
        QProgressBar#categoryBar::chunk {
            background: @accent;
            border-radius: 4px;
        }
        QPushButton#launchButton:hover { background: #FFE66E; }
        QScrollArea { border: 0; background: transparent; }
        QScrollArea QWidget { background: transparent; }
        QLabel#emptyState {
            color: @secondary;
            background: @surface;
            border: 1px dashed @border;
            border-radius: @panelRadiuspx;
            padding: 24px;
            font-size: 13px;
        }
    )");
    style.replace(QStringLiteral("@canvas"), themeColor(theme->canvas));
    style.replace(QStringLiteral("@page"), themeColor(theme->page));
    style.replace(QStringLiteral("@surface"), themeColor(theme->surface));
    style.replace(QStringLiteral("@elevated"), themeColor(theme->elevated));
    style.replace(QStringLiteral("@raised"), themeColor(theme->raised));
    style.replace(QStringLiteral("@text"), themeColor(theme->text));
    style.replace(QStringLiteral("@secondary"), themeColor(theme->secondary));
    style.replace(QStringLiteral("@muted"), themeColor(theme->muted));
    style.replace(QStringLiteral("@border"), themeColor(theme->border));
    style.replace(QStringLiteral("@accentStrong"), themeColor(theme->accent_strong));
    style.replace(QStringLiteral("@accentHover"), themeColor(theme->accent_hover));
    style.replace(QStringLiteral("@accent"), themeColor(theme->accent));
    style.replace(QStringLiteral("@onAccent"), themeColor(theme->on_accent));
    style.replace(QStringLiteral("@selection"), themeColor(theme->selection));
    style.replace(QStringLiteral("@focus"), themeColor(theme->focus));
    style.replace(QStringLiteral("@success"), themeColor(theme->success));
    style.replace(QStringLiteral("@warning"), themeColor(theme->warning));
    style.replace(QStringLiteral("@danger"), themeColor(theme->danger));
    style.replace(QStringLiteral("@info"), themeColor(theme->info));
    style.replace(QStringLiteral("@panelRadius"), QString::number(theme->panel_radius_px));
    style.replace(QStringLiteral("@windowRadius"), QString::number(theme->window_radius_px));
    style.replace(QStringLiteral("@controlRadius"), QString::number(theme->control_radius_px));
    style.replace(QStringLiteral("@target"), QString::number(theme->minimum_target_px));
    return style;
}

QFrame *makeCard(QWidget *parent, const QString &objectName)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName(objectName);
    frame->setFrameShape(QFrame::NoFrame);
    auto *shadow = new QGraphicsDropShadowEffect(frame);
    shadow->setBlurRadius(22.0);
    shadow->setOffset(0.0, 5.0);
    shadow->setColor(QColor(0, 0, 0, 48));
    frame->setGraphicsEffect(shadow);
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

QString glyphForCategory(const QString &category)
{
    const QString value = category.toCaseFolded();
    if (value.contains(QStringLiteral("system"))) return QStringLiteral("◈");
    if (value.contains(QStringLiteral("file"))) return QStringLiteral("▤");
    if (value.contains(QStringLiteral("game"))) return QStringLiteral("◇");
    if (value.contains(QStringLiteral("audio")) || value.contains(QStringLiteral("music"))) return QStringLiteral("♫");
    if (value.contains(QStringLiteral("photo")) || value.contains(QStringLiteral("image"))) return QStringLiteral("▧");
    if (value.contains(QStringLiteral("develop")) || value.contains(QStringLiteral("code"))) return QStringLiteral("</>");
    if (value.contains(QStringLiteral("note"))) return QStringLiteral("✎");
    return QStringLiteral("●");
}

QStringList workspaceIds()
{
    return {QStringLiteral("home"), QStringLiteral("studio"),
            QStringLiteral("play"), QStringLiteral("system")};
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
    Q_UNUSED(continuumStore_);
    setWindowTitle(QStringLiteral("DAK · Mora Desktop"));
    setObjectName(QStringLiteral("moraDesktopWindow"));
    resize(1440, 900);
    setMinimumSize(960, 640);
    setStyleSheet(desktopStyle());
    buildUi();
}

bool DesktopWindow::shellContractSatisfied() const
{
    return findChild<QWidget *>(QStringLiteral("topSystemBar")) != nullptr
        && findChild<QWidget *>(QStringLiteral("leftAppRail")) != nullptr
        && findChild<QWidget *>(QStringLiteral("workspaceCanvas")) != nullptr
        && findChild<QWidget *>(QStringLiteral("rightOrbitRail")) != nullptr
        && findChild<QWidget *>(QStringLiteral("dockBar")) != nullptr
        && workspaceSelector_ != nullptr && workspaceSelector_->count() == 4
        && pinnedGrid_ != nullptr && appGrid_ != nullptr
        && findChild<QPushButton *>(QStringLiteral("startButton")) != nullptr;
}

void DesktopWindow::buildUi()
{
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("desktopRoot"));
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(22, 18, 22, 16);
    rootLayout->setSpacing(13);

    auto *top = new QHBoxLayout;
    auto *brand = new QLabel(QStringLiteral("MORA  /  DAK"), root);
    brand->setStyleSheet(QStringLiteral("font-size:15px; font-weight:800; letter-spacing:2px; color:%1;").arg(themeColor(theme->accent_strong)));
    continuumStatus_ = new QLabel(QStringLiteral("CONTINUUM / INITIALIZING"), root);
    continuumStatus_->setStyleSheet(QStringLiteral("font-size:8px; color:%1; background:%2; border:1px solid %3; border-radius:9px; padding:7px 10px;").arg(themeColor(theme->secondary), themeColor(theme->surface), themeColor(theme->border)));
    clock_ = new QLabel(root);
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    clock_->setStyleSheet(QStringLiteral("font-size:12px; color:%1; font-weight:650;").arg(themeColor(theme->text)));
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(continuumStatus_);
    top->addSpacing(18);
    top->addWidget(clock_);
    layout->addLayout(top);

    auto *headline = new QLabel(QStringLiteral("Ваша рабочая среда."), root);
    headline->setStyleSheet(QStringLiteral("font-size:25px; font-weight:750; color:%1;").arg(themeColor(theme->text)));
    auto *subtitle = new QLabel(QStringLiteral("Приложения, инструменты и рабочие пространства — в одном месте."), root);
    subtitle->setStyleSheet(QStringLiteral("font-size:11px; color:%1;").arg(themeColor(theme->secondary)));
    layout->addWidget(headline);
    layout->addWidget(subtitle);

    auto *leftRail = makeCard(root, QStringLiteral("leftAppRail"));
    leftRail->setMinimumWidth(186);
    leftRail->setMaximumWidth(218);
    auto *leftLayout = qobject_cast<QVBoxLayout *>(leftRail->layout());
    leftLayout->addWidget(makeEyebrow(QStringLiteral("WORKSPACE"), leftRail));
    auto *pinnedHeading = new QLabel(QStringLiteral("Быстрый доступ"), leftRail);
    pinnedHeading->setObjectName(QStringLiteral("sectionTitle"));
    leftLayout->addWidget(pinnedHeading);
    auto *pinnedHost = new QWidget(leftRail);
    pinnedGrid_ = new QGridLayout(pinnedHost);
    pinnedGrid_->setContentsMargins(0, 4, 0, 0);
    pinnedGrid_->setHorizontalSpacing(7);
    pinnedGrid_->setVerticalSpacing(8);
    leftLayout->addWidget(pinnedHost);

    auto *workspaceNote = makeCard(leftRail, QStringLiteral("infoPanel"));
    auto *noteLayout = qobject_cast<QVBoxLayout *>(workspaceNote->layout());
    noteLayout->addWidget(makeEyebrow(QStringLiteral("LOCAL FIRST"), workspaceNote));
    auto *noteText = new QLabel(
        QStringLiteral("Каталог показывает реальные встроенные панели и доступные процессы. "
                       "Описание или прототип не выдаются за готовое приложение."),
        workspaceNote);
    noteText->setObjectName(QStringLiteral("mutedText"));
    noteText->setWordWrap(true);
    noteLayout->addWidget(noteText);
    leftLayout->addStretch(1);
    leftLayout->addWidget(workspaceNote);

    auto *catalogHeading = new QHBoxLayout;
    auto *catalogLabel = new QLabel(QStringLiteral("ПРИЛОЖЕНИЯ"), root);
    catalogLabel->setStyleSheet(QStringLiteral("font-size:10px; font-weight:850; letter-spacing:2px; color:%1;").arg(themeColor(theme->accent)));
    status_ = new QLabel(root);
    status_->setObjectName(QStringLiteral("appCount"));
    status_->setStyleSheet(QStringLiteral("color:%1; font-size:8px;").arg(themeColor(theme->secondary)));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    layout->addLayout(catalogHeading);

    auto *headingRow = new QHBoxLayout;
    auto *headingStack = new QVBoxLayout;
    headingStack->setSpacing(2);
    workspaceHeading_ = new QLabel(center);
    workspaceHeading_->setObjectName(QStringLiteral("heroTitle"));
    workspaceDescription_ = new QLabel(center);
    workspaceDescription_->setObjectName(QStringLiteral("mutedText"));
    headingStack->addWidget(workspaceHeading_);
    headingStack->addWidget(workspaceDescription_);
    headingRow->addLayout(headingStack, 1);
    auto *startButton = new QPushButton(QStringLiteral("Открыть меню  ↗"), center);
    startButton->setObjectName(QStringLiteral("startButton"));
    startButton->setMinimumWidth(148);
    headingRow->addWidget(startButton, 0, Qt::AlignBottom);
    centerLayout->addLayout(headingRow);

    auto *hero = makeCard(center, QStringLiteral("heroPanel"));
    auto *heroLayout = qobject_cast<QVBoxLayout *>(hero->layout());
    heroLayout->setContentsMargins(20, 16, 20, 16);
    heroLayout->addWidget(makeEyebrow(QStringLiteral("MORA  /  PERSONAL WORKSPACE"), hero));
    auto *heroTitle = new QLabel(QStringLiteral("Всё необходимое — под рукой."), hero);
    heroTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto *heroCopy = new QLabel(
        QStringLiteral("Рабочие пространства, локальные приложения и системные инструменты "
                       "в одной спокойной и быстрой среде."),
        hero);
    heroCopy->setObjectName(QStringLiteral("softText"));
    heroCopy->setWordWrap(true);
    heroLayout->addWidget(heroTitle);
    heroLayout->addWidget(heroCopy);
    centerLayout->addWidget(hero);

    auto *libraryHeader = new QHBoxLayout;
    auto *libraryTitle = new QLabel(QStringLiteral("ПРИЛОЖЕНИЯ"), center);
    libraryTitle->setObjectName(QStringLiteral("eyebrow"));
    appCount_ = new QLabel(center);
    appCount_->setObjectName(QStringLiteral("mutedText"));
    categorySelector_ = new QComboBox(center);
    categorySelector_->setObjectName(QStringLiteral("categorySelector"));
    categorySelector_->addItem(QStringLiteral("Все категории"), QString());
    QSet<QString> categories;
    for (const ApplicationInfo &entry : catalog_.desktopApplications()) {
        if (!entry.category.isEmpty() && !categories.contains(entry.category)) {
            categories.insert(entry.category);
            categorySelector_->addItem(entry.category, entry.category);
        }
    }
    libraryHeader->addWidget(libraryTitle);
    libraryHeader->addStretch(1);
    libraryHeader->addWidget(appCount_);
    libraryHeader->addWidget(categorySelector_);
    centerLayout->addLayout(libraryHeader);

    appScroll_ = new QScrollArea(center);
    appScroll_->setObjectName(QStringLiteral("appLibraryScroll"));
    appScroll_->setWidgetResizable(true);
    appScroll_->setFrameShape(QFrame::NoFrame);
    appGridHost_ = new QWidget(appScroll_);
    appGridHost_->setObjectName(QStringLiteral("appLibraryHost"));
    appGrid_ = new QGridLayout(appGridHost_);
    appGrid_->setContentsMargins(2, 2, 8, 10);
    appGrid_->setHorizontalSpacing(kCardGap);
    appGrid_->setVerticalSpacing(kCardGap);
    appGrid_->setAlignment(Qt::AlignTop);
    appScroll_->setWidget(appGridHost_);
    centerLayout->addWidget(appScroll_, 1);

    auto *rightRail = makeCard(root, QStringLiteral("rightOrbitRail"));
    rightRail->setMinimumWidth(218);
    rightRail->setMaximumWidth(254);
    auto *rightLayout = qobject_cast<QVBoxLayout *>(rightRail->layout());
    rightLayout->addWidget(makeEyebrow(QStringLiteral("ORBIT  /  OVERVIEW"), rightRail));

    auto *catalogCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *catalogLayout = qobject_cast<QVBoxLayout *>(catalogCard->layout());
    auto *catalogTitle = new QLabel(QStringLiteral("Каталог"), catalogCard);
    catalogTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto *catalogCount = new QLabel(
        QStringLiteral("1 приложение · %1 внутренних модулей").arg(qMax(0, catalog_.applications().size() - 1)), catalogCard);
    catalogCount->setObjectName(QStringLiteral("mutedText"));
    catalogLayout->addWidget(catalogTitle);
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
            if ((group.second == QStringLiteral("system") &&
                 (category.contains(QStringLiteral("system")) || category.contains(QStringLiteral("security")))) ||
                (group.second == QStringLiteral("work") &&
                 (category.contains(QStringLiteral("product")) || category.contains(QStringLiteral("develop")) ||
                  category.contains(QStringLiteral("file")) || category.contains(QStringLiteral("note")))) ||
                (group.second == QStringLiteral("creative") &&
                 (category.contains(QStringLiteral("audio")) || category.contains(QStringLiteral("photo")) ||
                  category.contains(QStringLiteral("creative")) || category.contains(QStringLiteral("media")))) ||
                (group.second == QStringLiteral("play") &&
                 (category.contains(QStringLiteral("game")) || category.contains(QStringLiteral("gaming"))))) {
                ++count;
            }
        }
        auto *row = new QHBoxLayout;
        auto *name = new QLabel(group.first, catalogCard);
        name->setObjectName(QStringLiteral("mutedText"));
        auto *value = new QLabel(QString::number(count), catalogCard);
        value->setObjectName(QStringLiteral("softText"));
        row->addWidget(name);
        row->addStretch(1);
        row->addWidget(value);
        catalogLayout->addLayout(row);
    }
    rightLayout->addWidget(catalogCard);

    auto *sessionCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *sessionLayout = qobject_cast<QVBoxLayout *>(sessionCard->layout());
    sessionLayout->addWidget(makeEyebrow(QStringLiteral("HOST SESSION"), sessionCard));
    hostContext_ = new QLabel(sessionCard);
    hostContext_->setObjectName(QStringLiteral("hostContext"));
    hostContext_->setWordWrap(true);
    sessionLayout->addWidget(hostContext_);
    rightLayout->addWidget(sessionCard);

    auto *quickCard = makeCard(rightRail, QStringLiteral("orbitCard"));
    auto *quickLayout = qobject_cast<QVBoxLayout *>(quickCard->layout());
    quickLayout->addWidget(makeEyebrow(QStringLiteral("QUICK ACTIONS"), quickCard));
    auto *systemButton = new QPushButton(QStringLiteral("Открыть DAK System"), quickCard);
    systemButton->setObjectName(QStringLiteral("primaryButton"));
    quickLayout->addWidget(systemButton);
    connect(systemButton, &QPushButton::clicked, this, [this] {
        openApplication(QStringLiteral("dak-system"));
    });
    rightLayout->addWidget(quickCard);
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
    auto *dockStart = new QPushButton(QStringLiteral("▦  ПУСК"), dock);
    dockStart->setObjectName(QStringLiteral("startButton"));
    dockStart->setMinimumWidth(112);
    connect(dockStart, &QPushButton::clicked, this, [this] { showLauncher(); });
    dockLayout->addWidget(dockStart);

    auto *separator = new QFrame(dock);
    separator->setFrameShape(QFrame::VLine);
    separator->setStyleSheet(QStringLiteral("color:%1;").arg(themeColor(theme->border)));
    dockLayout->addWidget(separator);

    const auto addDockButton = [this, dock, dockLayout](const QString &label, const QString &id) {
        if (catalog_.find(id) == nullptr) return;
        auto *button = new QPushButton(label, dock);
        button->setObjectName(QStringLiteral("dockApp"));
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        dockLayout->addWidget(button);
    };
    addDockApp(QStringLiteral("DAK System"), QStringLiteral("dak-system"));
    dockLayout->addStretch(1);
    status_ = new QLabel(QStringLiteral("NATIVE HOST  ·  Qt 6 Widgets"), dock);
    status_->setObjectName(QStringLiteral("statusText"));
    dockLayout->addWidget(status_);
    rootLayout->addWidget(dock);
    setCentralWidget(root);

    connect(workspaceSelector_, &QComboBox::currentIndexChanged, this, [this](int index) {
        setWorkspace(workspaceSelector_->itemData(index).toString());
    });
    connect(search_, &QLineEdit::textChanged, this, [this] { rebuildGrid(); });
    connect(categorySelector_, &QComboBox::currentIndexChanged, this, [this] { rebuildGrid(); });
    connect(startButton, &QPushButton::clicked, this, [this] { showLauncher(); });
    connect(notifications, &QPushButton::clicked, this, [this] { showNotifications(); });
    connect(quickSettings, &QPushButton::clicked, this, [this] { showQuickSettings(); });

    auto *fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullscreen, &QShortcut::activated, this, [this] {
        isFullScreen() ? showMaximized() : showFullScreen();
    });
    auto *palette = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    connect(palette, &QShortcut::activated, this, [this] { showLauncher(); });
    auto *paletteSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Space), this);
    connect(paletteSpace, &QShortcut::activated, this, [this] { showLauncher(); });
    auto *quit = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    connect(quit, &QShortcut::activated, qApp, &QApplication::quit);
    for (int index = 0; index < 4; ++index) {
        auto *shortcut = new QShortcut(QKeySequence(Qt::ALT | (Qt::Key_1 + index)), this);
        connect(shortcut, &QShortcut::activated, this, [this, index] {
            setWorkspace(workspaceIds().at(index));
        });
    }

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm")));
        refreshHostContext();
    });
    timer->start(1000);
    clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm")));

    setWorkspace(activeWorkspace_);
    refreshHostContext();
    rebuildGrid();
    QTimer::singleShot(0, this, [this] { updateGridColumns(); });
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

    int index = 0;
    for (const ApplicationInfo &entry : catalog_.desktopApplications()) {
        auto *button = new QPushButton(QStringLiteral("D\nDAK System"), this);
        button->setObjectName(QStringLiteral("shortcutTile"));
        button->setToolTip(QStringLiteral("Единый центр · %1 внутренних модулей")
            .arg(qMax(0, catalog_.applications().size() - 1)));
        button->setMinimumHeight(70);
        connect(button, &QPushButton::clicked, this, [this, id = entry.id] { openApplication(id); });
        pinnedGrid_->addWidget(button, index / 2, index % 2);
        ++index;
    }
}

void DesktopWindow::rebuildGrid()
{
    if (appGrid_ == nullptr) return;
    while (QLayoutItem *item = appGrid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }

    const QString query = search_->text().trimmed().toCaseFolded();
    const QString selectedCategory = categorySelector_->currentData().toString();
    int visible = 0;
    for (const ApplicationInfo &entry : catalog_.desktopApplications()) {
        if (!selectedCategory.isEmpty() && entry.category != selectedCategory) continue;
        if (!query.isEmpty() && !entry.name.toCaseFolded().contains(query)
            && !entry.id.toCaseFolded().contains(query)
            && !entry.description.toCaseFolded().contains(query)) continue;

        auto *card = makeCard(appGridHost_, QStringLiteral("appCard"));
        auto *layout = qobject_cast<QVBoxLayout *>(card->layout());
        auto *icon = new QLabel(glyphForCategory(entry.category), card);
        icon->setObjectName(QStringLiteral("eyebrow"));
        auto *name = new QLabel(entry.name, card);
        name->setObjectName(QStringLiteral("appName"));
        name->setWordWrap(true);
        auto *state = new QLabel(statusText(entry), card);
        state->setObjectName(QStringLiteral("mutedText"));
        state->setWordWrap(true);
        auto *description = new QLabel(entry.description, card);
        description->setObjectName(QStringLiteral("softText"));
        description->setWordWrap(true);
        description->setMinimumHeight(38);
        auto *button = new QPushButton(
            entry.launchable || !entry.nativeAction.isEmpty()
                ? QStringLiteral("Открыть")
                : QStringLiteral("Подробнее"), card);
        button->setObjectName(QStringLiteral("launchButton"));
        connect(button, &QPushButton::clicked, this, [this, id = entry.id] { openApplication(id); });
        layout->addWidget(icon);
        layout->addWidget(name);
        layout->addWidget(state);
        layout->addWidget(description, 1);
        layout->addWidget(button);
        appGrid_->addWidget(card, visible / gridColumns_, visible % gridColumns_);
        ++visible;
    }

    if (visible == 0) {
        auto *empty = new QLabel(
            query.isEmpty() ? QStringLiteral("В этой категории пока нет приложений.")
                            : QStringLiteral("Ничего не найдено. Измените запрос или категорию."),
            appGridHost_);
        empty->setObjectName(QStringLiteral("mutedText"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setMinimumHeight(140);
        appGrid_->addWidget(empty, 0, 0, 1, gridColumns_);
    }
    for (int column = 0; column < kMaximumGridColumns; ++column)
        appGrid_->setColumnStretch(column, column < gridColumns_ ? 1 : 0);

    appCount_->setText(QStringLiteral("%1 верхнеуровневое приложение · %2 внутренних модулей")
        .arg(visible).arg(qMax(0, catalog_.applications().size() - 1)));
}

void DesktopWindow::updateGridColumns()
{
    if (appScroll_ == nullptr) return;
    const int width = appScroll_->viewport()->width();
    if (width <= 0) return;
    const int next = std::clamp((width + kCardGap) / (kCardMinimumWidth + kCardGap), 1, kMaximumGridColumns);
    if (next == gridColumns_) return;
    gridColumns_ = next;
    rebuildGrid();
}

void DesktopWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    QTimer::singleShot(0, this, [this] { updateGridColumns(); });
}

void DesktopWindow::refreshHostContext()
{
    if (hostContext_ == nullptr) return;
    QScreen *active = screen();
    if (active == nullptr) active = QGuiApplication::primaryScreen();
    if (active == nullptr) {
        hostContext_->setText(QStringLiteral("Дисплей недоступен. Нативная оболочка выполняется как host-приложение Qt 6."));
        return;
    }
    const QRect geometry = active->geometry();
    const qreal ratio = active->devicePixelRatio();
    const int pixelWidth = qRound(static_cast<qreal>(geometry.width()) * ratio);
    const int pixelHeight = qRound(static_cast<qreal>(geometry.height()) * ratio);
    const int dpi = qRound(active->logicalDotsPerInch());
    hostContext_->setText(
        QStringLiteral("Экран: %1 × %2 px\nМасштаб: %3×  ·  %4 DPI\nМониторов: %5\nQt 6 host session")
            .arg(pixelWidth).arg(pixelHeight).arg(ratio, 0, 'f', 2).arg(dpi).arg(QGuiApplication::screens().size()));
}

void DesktopWindow::showLauncher(const QString &initialQuery)
{
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("DAK System · Пуск"));
    dialog->resize(720, 560);
    dialog->setStyleSheet(desktopStyle());
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(20, 18, 20, 18);
    auto *title = new QLabel(QStringLiteral("DAK System"), dialog);
    title->setObjectName(QStringLiteral("heroTitle"));
    auto *search = new QLineEdit(dialog);
    search->setPlaceholderText(QStringLiteral("DAK System — единая точка входа"));
    search->setText(initialQuery);
    auto *category = new QComboBox(dialog);
    category->addItem(QStringLiteral("Все категории"), QString());
    for (int i = 1; i < categorySelector_->count(); ++i)
        category->addItem(categorySelector_->itemText(i), categorySelector_->itemData(i));
    auto *scroll = new QScrollArea(dialog);
    scroll->setWidgetResizable(true);
    auto *host = new QWidget(scroll);
    auto *grid = new QGridLayout(host);
    scroll->setWidget(host);
    auto *count = new QLabel(dialog);
    count->setObjectName(QStringLiteral("mutedText"));
    layout->addWidget(title);
    auto *filters = new QHBoxLayout;
    filters->addWidget(search, 1);
    filters->addWidget(category);
    layout->addLayout(filters);
    layout->addWidget(count);
    layout->addWidget(scroll, 1);

    const auto rebuild = [this, dialog, search, category, host, grid, count] {
        while (QLayoutItem *item = grid->takeAt(0)) {
            if (QWidget *widget = item->widget()) widget->deleteLater();
            delete item;
        }
        const QString query = search->text().trimmed().toCaseFolded();
        const QString filter = category->currentData().toString();
        int index = 0;
        for (const ApplicationInfo &entry : catalog_.desktopApplications()) {
            if (!filter.isEmpty() && entry.category != filter) continue;
            if (!query.isEmpty() && !entry.name.toCaseFolded().contains(query)
                && !entry.id.toCaseFolded().contains(query)
                && !entry.description.toCaseFolded().contains(query)) continue;
            auto *button = new QPushButton(
                QStringLiteral("%1\n%2\n%3").arg(glyphForCategory(entry.category), entry.name, statusText(entry)),
                host);
            button->setMinimumSize(150, 92);
            const QString id = entry.id;
            connect(button, &QPushButton::clicked, dialog, [this, dialog, id] {
                dialog->close();
                openApplication(id);
            });
            grid->addWidget(button, index / 3, index % 3);
            ++index;
        }
        count->setText(QStringLiteral("%1 приложений").arg(index));
    };
    connect(search, &QLineEdit::textChanged, dialog, [rebuild](const QString &) { rebuild(); });
    connect(category, &QComboBox::currentIndexChanged, dialog, [rebuild](int) { rebuild(); });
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
    dialog->setWindowTitle(QStringLiteral("Duck · Быстрые настройки"));
    dialog->resize(430, 330);
    dialog->setStyleSheet(desktopStyle());
    auto *layout = new QVBoxLayout(dialog);
    auto *title = new QLabel(QStringLiteral("Быстрые настройки"), dialog);
    title->setObjectName(QStringLiteral("sectionTitle"));
    auto *details = new QLabel(dialog);
    details->setObjectName(QStringLiteral("mutedText"));
    details->setWordWrap(true);
    QScreen *active = screen();
    if (active == nullptr) active = QGuiApplication::primaryScreen();
    QString screenText = QStringLiteral("Данные дисплея недоступны.");
    if (active != nullptr) {
        const QRect geometry = active->geometry();
        const qreal ratio = active->devicePixelRatio();
        screenText = QStringLiteral("%1 × %2 px  ·  %3×  ·  %4 DPI")
            .arg(qRound(static_cast<qreal>(geometry.width()) * ratio))
            .arg(qRound(static_cast<qreal>(geometry.height()) * ratio))
            .arg(ratio, 0, 'f', 2).arg(qRound(active->logicalDotsPerInch()));
    }
    details->setText(QStringLiteral("Дисплей: %1\nРабочее пространство: %2\nМониторов: %3\n\nDuck desktop сейчас работает как нативное host-приложение Qt 6; compositor ядра здесь не заявляется.")
        .arg(screenText, workspaceName()).arg(QGuiApplication::screens().size()));
    auto *fullscreen = new QPushButton(isFullScreen() ? QStringLiteral("Выйти из полного экрана") : QStringLiteral("Полный экран"), dialog);
    connect(fullscreen, &QPushButton::clicked, dialog, [this, dialog] {
        isFullScreen() ? showMaximized() : showFullScreen();
        dialog->close();
    });
    auto *system = new QPushButton(QStringLiteral("Открыть системные настройки"), dialog);
    connect(system, &QPushButton::clicked, dialog, [this, dialog] {
        dialog->close();
        openApplication(QStringLiteral("dak-system"));
    });
    layout->addWidget(title);
    layout->addWidget(details);
    layout->addWidget(fullscreen);
    layout->addWidget(system);
    layout->addStretch(1);
    auto *close = new QPushButton(QStringLiteral("Закрыть"), dialog);
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    layout->addWidget(close);
    dialog->show();
}


void DesktopWindow::showSystemCenter()
{
    const QString manifestPath = QDir(catalog_.rootPath()).filePath(QStringLiteral("mora/system-modules.v1.json"));
    QFile file(manifestPath);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024) {
        QMessageBox::warning(this, QStringLiteral("DAK System"),
            QStringLiteral("Локальный реестр системных модулей недоступен или превышает лимит размера."));
        return;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        QMessageBox::warning(this, QStringLiteral("DAK System"),
            QStringLiteral("Реестр модулей повреждён: %1").arg(parseError.errorString()));
        return;
    }
    const QJsonObject registry = document.object();
    const QJsonArray sections = registry.value(QStringLiteral("sections")).toArray();
    const QJsonArray modules = registry.value(QStringLiteral("modules")).toArray();
    if (registry.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.mora.system-modules.v1")
        || registry.value(QStringLiteral("version")).toInt() != 1
        || sections.isEmpty() || modules.isEmpty() || modules.size() > 64) {
        QMessageBox::warning(this, QStringLiteral("DAK System"),
            QStringLiteral("Реестр DAK System имеет неподдерживаемую схему."));
        return;
    }

    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("DAK System · Единый центр управления"));
    dialog->resize(1180, 780);
    dialog->setStyleSheet(desktopStyle());
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(20, 18, 20, 18);
    auto *heading = new QLabel(QStringLiteral("DAK System"), dialog);
    heading->setObjectName(QStringLiteral("heroTitle"));
    auto *copy = new QLabel(
        QStringLiteral("Один системный интерфейс для ядра, устройств, безопасности, разработки и пользовательских проектов. "
                       "Модули сохраняют собственные технические границы и открываются только по выбору пользователя."),
        dialog);
    copy->setObjectName(QStringLiteral("mutedText"));
    copy->setWordWrap(true);
    auto *tabs = new QTabWidget(dialog);
    tabs->setDocumentMode(true);
    layout->addWidget(heading);
    layout->addWidget(copy);
    layout->addWidget(tabs, 1);

    for (const QJsonValue &sectionValue : sections) {
        const QJsonObject section = sectionValue.toObject();
        const QString sectionId = section.value(QStringLiteral("id")).toString();
        const QString sectionName = section.value(QStringLiteral("name")).toString();
        auto *page = new QWidget(tabs);
        auto *pageLayout = new QVBoxLayout(page);
        auto *description = new QLabel(section.value(QStringLiteral("description")).toString(), page);
        description->setObjectName(QStringLiteral("mutedText"));
        description->setWordWrap(true);
        pageLayout->addWidget(description);
        auto *scroll = new QScrollArea(page);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        auto *host = new QWidget(scroll);
        auto *grid = new QGridLayout(host);
        grid->setContentsMargins(2, 2, 8, 8);
        grid->setHorizontalSpacing(12);
        grid->setVerticalSpacing(12);
        int index = 0;
        for (const QJsonValue &moduleValue : modules) {
            const QJsonObject module = moduleValue.toObject();
            if (module.value(QStringLiteral("section")).toString() != sectionId) continue;
            auto *card = makeCard(host, QStringLiteral("appCard"));
            auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
            const QString name = module.value(QStringLiteral("name")).toString();
            const QString details = module.value(QStringLiteral("description")).toString();
            const QString maturity = module.value(QStringLiteral("maturity")).toString();
            auto *title = new QLabel(name, card);
            title->setObjectName(QStringLiteral("appName"));
            title->setWordWrap(true);
            auto *state = new QLabel(maturity, card);
            state->setObjectName(QStringLiteral("statusText"));
            auto *summary = new QLabel(details + QStringLiteral("\n\n") +
                module.value(QStringLiteral("status_note")).toString(), card);
            summary->setObjectName(QStringLiteral("softText"));
            summary->setWordWrap(true);
            summary->setMinimumHeight(82);
            cardLayout->addWidget(title);
            cardLayout->addWidget(state);
            cardLayout->addWidget(summary, 1);
            const QString panelId = module.value(QStringLiteral("panel_id")).toString();
            const QString repositoryUrl = module.value(QStringLiteral("repository_url")).toString();
            auto *open = new QPushButton(panelId.isEmpty()
                ? QStringLiteral("Открыть репозиторий")
                : QStringLiteral("Открыть внутренний модуль"), card);
            open->setObjectName(QStringLiteral("launchButton"));
            connect(open, &QPushButton::clicked, dialog, [this, panelId, repositoryUrl, name] {
                if (!panelId.isEmpty()) {
                    const ApplicationInfo *entry = catalog_.find(panelId);
                    if (entry != nullptr) {
                        if (entry->nativeAction == QStringLiteral("settings")) {
                            NativeApps::open(QStringLiteral("settings"), entry->id, entry->name, catalog_.rootPath(), this);
                        } else if (!entry->nativeAction.isEmpty() || entry->launchable) {
                            openApplication(panelId);
                        } else {
                            showApplicationInfo(*entry);
                        }
                        return;
                    }
                }
                if (!repositoryUrl.isEmpty()) {
                    QDesktopServices::openUrl(QUrl(repositoryUrl));
                } else {
                    QMessageBox::information(this, name, QStringLiteral("Для этого модуля пока нет установленного адаптера."));
                }
            });
            cardLayout->addWidget(open);
            grid->addWidget(card, index / 2, index % 2);
            ++index;
        }
        if (index == 0) {
            auto *empty = new QLabel(QStringLiteral("В этой группе пока нет модулей."), host);
            empty->setObjectName(QStringLiteral("mutedText"));
            grid->addWidget(empty, 0, 0);
        }
        scroll->setWidget(host);
        pageLayout->addWidget(scroll, 1);
        tabs->addTab(page, sectionName);
    }

    auto *footer = new QLabel(
        QStringLiteral("Один верхнеуровневый app · %1 внутренних модулей · без shell, auto-build и повышения привилегий. "
                       "Статусы Ring 3, ELF и installed desktop подтверждаются отдельными QEMU/boot evidence.")
            .arg(modules.size()),
        dialog);
    footer->setObjectName(QStringLiteral("mutedText"));
    footer->setWordWrap(true);
    layout->addWidget(footer);
    dialog->show();
}

void DesktopWindow::showNotifications()
{
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Duck · Уведомления"));
    dialog->resize(420, 280);
    dialog->setStyleSheet(desktopStyle());
    auto *layout = new QVBoxLayout(dialog);
    auto *title = new QLabel(QStringLiteral("Центр уведомлений"), dialog);
    title->setObjectName(QStringLiteral("sectionTitle"));
    auto *empty = new QLabel(
        QStringLiteral("Пока нет уведомлений. Здесь появятся только реальные события, переданные приложениями."),
        dialog);
    empty->setObjectName(QStringLiteral("mutedText"));
    empty->setWordWrap(true);
    auto *close = new QPushButton(QStringLiteral("Закрыть"), dialog);
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    layout->addWidget(title);
    layout->addWidget(empty);
    layout->addStretch(1);
    layout->addWidget(close);
    dialog->show();
}

QString DesktopWindow::statusText(const ApplicationInfo &application) const
{
    if (!application.nativeAction.isEmpty()) return QStringLiteral("NATIVE · встроенная панель");
    if (application.installedPackage) return QStringLiteral("INSTALLED · VERIFIED · %1").arg(application.packageVersion);
    if (application.launchable) return QStringLiteral("READY · отдельный процесс");
    return QStringLiteral("NOT PORTED · спецификация / прототип");
}

void DesktopWindow::openApplication(const QString &id)
{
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
