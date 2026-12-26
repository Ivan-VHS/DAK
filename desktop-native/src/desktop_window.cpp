#include "desktop_window.hpp"
#include "native_apps.hpp"
#include "desktop_palette.h"

#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QFrame>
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
constexpr int kCardMinimumWidth = 252;
constexpr int kCardGap = 14;
constexpr int kMaximumGridColumns = 12;

QString desktopStyle()
{
    QString style = QStringLiteral(R"(
        QWidget#desktopRoot, QDialog {
            background: @DAK_PAGE@;
            color: @DAK_TEXT@;
            font-family: "Segoe UI", "Noto Sans", sans-serif;
            font-size: 10pt;
        }
        QFrame#topSystemBar, QFrame#leftAppRail, QFrame#rightOrbitRail,
        QFrame#heroPanel, QFrame#infoPanel, QFrame#dockBar,
        QFrame#appCard, QFrame#orbitCard {
            background: @DAK_SURFACE@;
            border: 1px solid @DAK_BORDER@;
            border-radius: 15px;
        }
        QFrame#heroPanel { background: @DAK_RAISED@; border-color: @DAK_BORDER@; }
        QFrame#dockBar { background: @DAK_SURFACE@; border-color: @DAK_BORDER@; }
        QFrame#appCard:hover { background: @DAK_RAISED@; border-color: @DAK_ACCENT@; }
        QLabel#brandMark {
            background: @DAK_ACCENT@; color: @DAK_PAGE@; border-radius: 9px;
            font-size: 15pt; font-weight: 900; min-width: 36px; min-height: 36px;
        }
        QLabel#brandName { color: @DAK_TEXT@; font-size: 11pt; font-weight: 900; letter-spacing: 2px; }
        QLabel#eyebrow { color: @DAK_ACCENT@; font-size: 8pt; font-weight: 800; letter-spacing: 1.3px; }
        QLabel#heroTitle { color: @DAK_TEXT@; font-size: 23pt; font-weight: 800; }
        QLabel#sectionTitle { color: @DAK_TEXT@; font-size: 12pt; font-weight: 800; }
        QLabel#appName { color: @DAK_TEXT@; font-size: 11pt; font-weight: 750; }
        QLabel#mutedText { color: @DAK_MUTED@; }
        QLabel#softText { color: @DAK_SECONDARY@; }
        QLabel#statusText { color: @DAK_ACCENT@; font-size: 9pt; font-weight: 700; }
        QLabel#clockLabel { color: @DAK_TEXT@; font-size: 10pt; font-weight: 800; }
        QLabel#hostContext { color: @DAK_MUTED@; font-size: 8pt; }
        QLineEdit, QComboBox {
            background: @DAK_RAISED@; color: @DAK_TEXT@; border: 1px solid @DAK_BORDER@;
            border-radius: 10px; padding: 10px 12px; min-height: 22px;
            selection-background-color: @DAK_ACCENT@; selection-color: @DAK_PAGE@;
        }
        QLineEdit:focus, QComboBox:focus { border: 1px solid @DAK_ACCENT@; }
        QComboBox QAbstractItemView {
            background: @DAK_SURFACE@; color: @DAK_TEXT@; selection-background-color: @DAK_SELECTION@;
            border: 1px solid @DAK_BORDER@; outline: 0; padding: 4px;
        }
        QPushButton {
            background: @DAK_RAISED@; color: @DAK_TEXT@; border: 1px solid @DAK_BORDER@;
            border-radius: 10px; padding: 9px 13px; min-height: 34px; font-weight: 700;
        }
        QPushButton:hover { background: @DAK_SELECTION@; border-color: @DAK_ACCENT@; }
        QPushButton:pressed { background: @DAK_BORDER@; }
        QPushButton:focus { border: 2px solid @DAK_ACCENT@; }
        QPushButton#primaryButton, QPushButton#startButton {
            background: @DAK_ACCENT@; color: @DAK_PAGE@; border: 1px solid @DAK_ACCENT@; font-weight: 850;
        }
        QPushButton#primaryButton:hover, QPushButton#startButton:hover {
            background: @DAK_ACCENT_HOVER@; border-color: @DAK_ACCENT_HOVER@;
        }
        QPushButton#quietButton { background: transparent; border-color: transparent; color: @DAK_SECONDARY@; }
        QPushButton#quietButton:hover { background: @DAK_RAISED@; border-color: @DAK_BORDER@; }
        QPushButton#shortcutTile {
            background: @DAK_RAISED@; border: 1px solid @DAK_BORDER@; border-radius: 12px;
            min-height: 62px; padding: 8px 5px; font-size: 9pt; font-weight: 750;
        }
        QPushButton#dockApp { background: transparent; border-color: transparent; padding: 7px 12px; }
        QPushButton#dockApp:hover { background: @DAK_SELECTION@; border-color: @DAK_BORDER@; }
        QPushButton#launchButton {
            background: @DAK_ACCENT@; color: @DAK_PAGE@; border: 0; border-radius: 8px;
            min-height: 34px; padding: 7px 13px; font-weight: 850;
        }
        QPushButton#launchButton:hover { background: @DAK_ACCENT_HOVER@; }
        QScrollArea { border: 0; background: transparent; }
        QScrollArea QWidget { background: transparent; }
        QPlainTextEdit { background: @DAK_SURFACE@; color: @DAK_TEXT@; border: 1px solid @DAK_BORDER@; border-radius: 10px; }
        QToolTip { background: @DAK_SURFACE@; color: @DAK_TEXT@; border: 1px solid @DAK_ACCENT@; padding: 6px 8px; }
    )");
    const dak_desktop_palette *palette = dak_desktop_default_palette();
    if (palette == nullptr) return style;
    style.replace(QStringLiteral("@DAK_PAGE@"), QString::fromLatin1(palette->window_background));
    style.replace(QStringLiteral("@DAK_TEXT@"), QString::fromLatin1(palette->foreground));
    style.replace(QStringLiteral("@DAK_SURFACE@"), QString::fromLatin1(palette->panel_background));
    style.replace(QStringLiteral("@DAK_RAISED@"), QString::fromLatin1(palette->raised_background));
    style.replace(QStringLiteral("@DAK_BORDER@"), QString::fromLatin1(palette->border));
    style.replace(QStringLiteral("@DAK_ACCENT@"), QString::fromLatin1(palette->accent));
    style.replace(QStringLiteral("@DAK_ACCENT_HOVER@"), QString::fromLatin1(palette->accent_hover));
    style.replace(QStringLiteral("@DAK_MUTED@"), QString::fromLatin1(palette->muted_foreground));
    style.replace(QStringLiteral("@DAK_SECONDARY@"), QString::fromLatin1(palette->secondary_foreground));
    style.replace(QStringLiteral("@DAK_SELECTION@"), QString::fromLatin1(palette->selection));
    return style;
}

QFrame *makeCard(QWidget *parent, const QString &objectName)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName(objectName);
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
    setWindowTitle(QStringLiteral("Duck · Mora Desktop"));
    setObjectName(QStringLiteral("moraDesktopWindow"));
    setMinimumSize(1200, 675);
    resize(1600, 900);

    QSettings settings;
    const QString savedWorkspace = settings.value(QStringLiteral("desktop/workspace"), QStringLiteral("home")).toString();
    activeWorkspace_ = workspaceIds().contains(savedWorkspace) ? savedWorkspace : QStringLiteral("home");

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
    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("desktopRoot"));
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(22, 18, 22, 16);
    rootLayout->setSpacing(13);

    auto *top = new QFrame(root);
    top->setObjectName(QStringLiteral("topSystemBar"));
    auto *topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(14, 9, 14, 9);
    topLayout->setSpacing(10);

    auto *mark = new QLabel(QStringLiteral("D"), top);
    mark->setObjectName(QStringLiteral("brandMark"));
    mark->setAlignment(Qt::AlignCenter);
    auto *brandStack = new QVBoxLayout;
    brandStack->setSpacing(0);
    auto *brand = new QLabel(QStringLiteral("Duck"), top);
    brand->setObjectName(QStringLiteral("brandName"));
    auto *brandNote = new QLabel(QStringLiteral("MORA  /  NATIVE DESKTOP"), top);
    brandNote->setObjectName(QStringLiteral("hostContext"));
    brandStack->addWidget(brand);
    brandStack->addWidget(brandNote);
    topLayout->addWidget(mark);
    topLayout->addLayout(brandStack);
    topLayout->addSpacing(10);

    workspaceSelector_ = new QComboBox(top);
    workspaceSelector_->setObjectName(QStringLiteral("workspaceSelector"));
    workspaceSelector_->addItem(QStringLiteral("Home"), QStringLiteral("home"));
    workspaceSelector_->addItem(QStringLiteral("Studio"), QStringLiteral("studio"));
    workspaceSelector_->addItem(QStringLiteral("Play"), QStringLiteral("play"));
    workspaceSelector_->addItem(QStringLiteral("System"), QStringLiteral("system"));
    topLayout->addWidget(workspaceSelector_);

    search_ = new QLineEdit(top);
    search_->setObjectName(QStringLiteral("globalAppSearch"));
    search_->setPlaceholderText(QStringLiteral("Поиск приложений и инструментов    Ctrl+K"));
    search_->setClearButtonEnabled(true);
    topLayout->addWidget(search_, 1);

    auto *notifications = new QPushButton(QStringLiteral("Уведомления"), top);
    notifications->setObjectName(QStringLiteral("quietButton"));
    notifications->setMinimumWidth(116);
    auto *quickSettings = new QPushButton(QStringLiteral("Настройки"), top);
    quickSettings->setObjectName(QStringLiteral("quietButton"));
    quickSettings->setMinimumWidth(104);
    clock_ = new QLabel(top);
    clock_->setObjectName(QStringLiteral("clockLabel"));
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    topLayout->addWidget(notifications);
    topLayout->addWidget(quickSettings);
    topLayout->addWidget(clock_);
    rootLayout->addWidget(top);

    auto *body = new QHBoxLayout;
    body->setSpacing(13);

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

    auto *center = new QWidget(root);
    center->setObjectName(QStringLiteral("workspaceCanvas"));
    auto *centerLayout = new QVBoxLayout(center);
    centerLayout->setContentsMargins(2, 0, 2, 0);
    centerLayout->setSpacing(11);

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
    for (const ApplicationInfo &entry : catalog_.applications()) {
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
        QStringLiteral("%1 записей в каталоге").arg(catalog_.applications().size()), catalogCard);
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
    auto *filesButton = new QPushButton(QStringLiteral("Открыть файлы"), quickCard);
    auto *notesButton = new QPushButton(QStringLiteral("Открыть заметки"), quickCard);
    quickLayout->addWidget(filesButton);
    quickLayout->addWidget(notesButton);
    connect(filesButton, &QPushButton::clicked, this, [this] {
        const QStringList ids{QStringLiteral("desktop"), QStringLiteral("files"), QStringLiteral("orriganize")};
        for (const QString &id : ids) if (catalog_.find(id) != nullptr) { openApplication(id); return; }
        showLauncher(QStringLiteral("file"));
    });
    connect(notesButton, &QPushButton::clicked, this, [this] {
        const QStringList ids{QStringLiteral("poi"), QStringLiteral("notes")};
        for (const QString &id : ids) if (catalog_.find(id) != nullptr) { openApplication(id); return; }
        showLauncher(QStringLiteral("note"));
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

    const auto addDockApp = [this, dock, dockLayout](const QString &label, const QString &id) {
        if (catalog_.find(id) == nullptr) return;
        auto *button = new QPushButton(label, dock);
        button->setObjectName(QStringLiteral("dockApp"));
        connect(button, &QPushButton::clicked, this, [this, id] { openApplication(id); });
        dockLayout->addWidget(button);
    };
    addDockApp(QStringLiteral("Файлы"), QStringLiteral("desktop"));
    addDockApp(QStringLiteral("Заметки"), QStringLiteral("poi"));
    addDockApp(QStringLiteral("Фото"), QStringLiteral("kavun"));
    addDockApp(QStringLiteral("Игры"), QStringLiteral("illidia"));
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

    QStringList preferred;
    if (activeWorkspace_ == QStringLiteral("studio")) {
        preferred = {QStringLiteral("reaper-workbench"), QStringLiteral("ventusample-workbench"),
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

    QSet<QString> used;
    QStringList selected;
    for (const QString &id : preferred) {
        if (catalog_.find(id) != nullptr && !used.contains(id) && selected.size() < 8) {
            selected.push_back(id);
            used.insert(id);
        }
    }
    for (const ApplicationInfo &entry : catalog_.applications()) {
        if (selected.size() >= 8) break;
        if (!used.contains(entry.id)) {
            selected.push_back(entry.id);
            used.insert(entry.id);
        }
    }

    for (int index = 0; index < selected.size(); ++index) {
        const ApplicationInfo *entry = catalog_.find(selected.at(index));
        if (entry == nullptr) continue;
        auto *button = new QPushButton(
            QStringLiteral("%1\n%2").arg(glyphForCategory(entry->category), entry->name), this);
        button->setObjectName(QStringLiteral("shortcutTile"));
        button->setToolTip(QStringLiteral("%1\n%2").arg(entry->name, statusText(*entry)));
        button->setMinimumHeight(70);
        connect(button, &QPushButton::clicked, this, [this, id = entry->id] { openApplication(id); });
        pinnedGrid_->addWidget(button, index / 2, index % 2);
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
    for (const ApplicationInfo &entry : catalog_.applications()) {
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

    appCount_->setText(QStringLiteral("%1 из %2  ·  %3 native  ·  %4 ready")
        .arg(visible).arg(catalog_.applications().size())
        .arg(catalog_.nativeCount()).arg(catalog_.launchableCount()));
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
    dialog->setWindowTitle(QStringLiteral("Duck · Start"));
    dialog->resize(720, 560);
    dialog->setStyleSheet(desktopStyle());
    auto *layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(20, 18, 20, 18);
    auto *title = new QLabel(QStringLiteral("Поиск по приложениям"), dialog);
    title->setObjectName(QStringLiteral("heroTitle"));
    auto *search = new QLineEdit(dialog);
    search->setPlaceholderText(QStringLiteral("Название, категория или описание…"));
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
        for (const ApplicationInfo &entry : catalog_.applications()) {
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
        const QStringList ids{QStringLiteral("setupup"), QStringLiteral("settings")};
        for (const QString &id : ids) if (catalog_.find(id) != nullptr) { openApplication(id); return; }
        showLauncher(QStringLiteral("settings"));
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
