#include "desktop_window.hpp"
#include "native_apps.hpp"
#include "innovation_hub.hpp"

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
#include <QMessageBox>
#include <QInputDialog>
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
        "QFrame#appCard { background:#102B3D; border:1px solid #3F6172; border-radius:4px; }"
        "QFrame#appCard:hover { border:1px solid #7EB9D1; background:#17384B; }"
        "QLabel#appName { color:#EDF4F7; font-size:15px; font-weight:700; }"
        "QLabel#appState { color:#C6D5DE; font-size:11px; }"
        "QPushButton#launchButton { background:#7EB9D1; color:#080808; border:0; border-radius:3px; padding:8px 14px; font-weight:700; }");
}
}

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
        QLineEdit:focus, QComboBox:focus { border: 2px solid #FFE6A3; }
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
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background:#081B29; color:#EDF4F7; }"
        "QLineEdit, QComboBox, QPlainTextEdit { background:#102B3D; color:#EDF4F7; border:1px solid #3F6172; border-radius:3px; padding:8px; }"
        "QPushButton { background:#17384B; color:#EDF4F7; border:1px solid #3F6172; border-radius:3px; padding:8px 12px; }"
        "QPushButton:hover { border-color:#7EB9D1; }"
        "QScrollArea { border:0; }"));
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
        && pinnedGrid_ != nullptr && grid_ != nullptr && gridHost_ != nullptr
        && findChild<QPushButton *>(QStringLiteral("startButton")) != nullptr;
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
    auto *brand = new QLabel(QStringLiteral("DUCKOS  /  MORA NATIVE"), root);
    brand->setStyleSheet(QStringLiteral("font-size:17px; font-weight:800; color:#7EB9D1;"));
    clock_ = new QLabel(root);
    clock_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    clock_->setStyleSheet(QStringLiteral("font-size:13px; color:#C6D5DE;"));
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(continuumStatus_);
    top->addSpacing(18);
    top->addWidget(clock_);
    layout->addLayout(top);

    auto *headline = new QLabel(QStringLiteral("Живая рабочая среда DAK"), root);
    headline->setStyleSheet(QStringLiteral("font-size:60px; font-weight:800; color:#f5f5f5;"));
    auto *subtitle = new QLabel(QStringLiteral("Native Qt desktop · реальные окна и процессы · без браузера, WebView и HTML-оболочки"), root);
    subtitle->setStyleSheet(QStringLiteral("color:#A1B6C1;"));
    layout->addWidget(headline);
    layout->addWidget(subtitle);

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
    category_ = new QComboBox(root);
    QStringList categories;
    for (const ApplicationInfo &application : catalog_.applications()) {
        if (!application.category.isEmpty() && !categories.contains(application.category)) {
            categories.push_back(application.category);
        }
    }
    categories.sort(Qt::CaseInsensitive);
    category_->addItem(QStringLiteral("Все приложения"));
    category_->addItems(categories);
    toolbar->addWidget(search_, 1);
    toolbar->addWidget(category_);
    layout->addLayout(toolbar);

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
    catalogLabel->setStyleSheet(QStringLiteral("font-size:12px; font-weight:800; letter-spacing:2px; color:#7EB9D1;"));
    status_ = new QLabel(root);
    status_->setStyleSheet(QStringLiteral("color:#A1B6C1;"));
    catalogHeading->addWidget(catalogLabel);
    catalogHeading->addStretch();
    catalogHeading->addWidget(status_);
    layout->addLayout(catalogHeading);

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
    addDockButton(QStringLiteral("Files"), QStringLiteral("files"));
    addDockButton(QStringLiteral("Notes"), QStringLiteral("notes"));
    addDockButton(QStringLiteral("Calculator"), QStringLiteral("calculator"));
    addDockButton(QStringLiteral("Settings"), QStringLiteral("setupup"));
    addDockButton(QStringLiteral("System"), QStringLiteral("sestem"));
    dock->addStretch();
    layout->addLayout(dock);

    setCentralWidget(root);
    connect(search_, &QLineEdit::textChanged, this, &DesktopWindow::rebuildGrid);
    connect(search_, &QLineEdit::editingFinished, this, [this] { commitViewState(); });
    connect(category_, &QComboBox::currentTextChanged, this, [this] {
        commitViewState();
        rebuildGrid();
    });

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
    auto *innovationHub = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_M), this);
    connect(innovationHub, &QShortcut::activated, this, &DesktopWindow::openInnovationHub);
    auto *commandPaletteSpace = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Space), this);
    connect(commandPaletteSpace, &QShortcut::activated, this, [this] { showLauncher(); });
    for (int index = 0; index < 4; ++index) {
        auto *shortcut = new QShortcut(QKeySequence(Qt::ALT | (Qt::Key_1 + index)), this);
        connect(shortcut, &QShortcut::activated, this, [this, index] {
            setWorkspace(workspaceIds().at(index));
        });
    }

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
    clock_->setText(QDateTime::currentDateTime().toString(QStringLiteral("ddd, dd MMM  ·  HH:mm")));

    setWorkspace(activeWorkspace_);
    refreshHostContext();
    rebuildGrid();
    lastViewState_ = currentViewState();
    viewStateInitialized_ = true;
    refreshViewActions();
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
        button->setToolTip(QStringLiteral("Единый центр · %1 внутренних модулей")
            .arg(qMax(0, catalog_.applications().size() - 1)));
        button->setMinimumHeight(70);
        connect(button, &QPushButton::clicked, this, [this, id = entry.id] { openApplication(id); });
        pinnedGrid_->addWidget(button, index / 2, index % 2);
    }
}


DesktopWindow::DesktopViewState DesktopWindow::currentViewState() const
{
    return {
        search_ != nullptr ? search_->text() : QString(),
        category_ != nullptr ? category_->currentText() : QString()
    };
}

void DesktopWindow::refreshViewActions()
{
    if (undoViewButton_ != nullptr) undoViewButton_->setEnabled(!undoViewStates_.empty());
    if (redoViewButton_ != nullptr) redoViewButton_->setEnabled(!redoViewStates_.empty());
    if (restoreViewButton_ != nullptr) restoreViewButton_->setEnabled(savedViewSnapshot_.has_value());
}

void DesktopWindow::commitViewState()
{
    if (!viewStateInitialized_ || applyingViewState_) return;
    const DesktopViewState current = currentViewState();
    if (current == lastViewState_) return;
    constexpr std::size_t historyLimit = 64u;
    if (undoViewStates_.size() >= historyLimit) undoViewStates_.erase(undoViewStates_.begin());
    undoViewStates_.push_back(lastViewState_);
    redoViewStates_.clear();
    lastViewState_ = current;
    refreshViewActions();
}

void DesktopWindow::applyViewState(const DesktopViewState &state)
{
    if (search_ == nullptr || category_ == nullptr) return;
    applyingViewState_ = true;
    search_->setText(state.searchText);
    const int categoryIndex = category_->findText(state.category, Qt::MatchFixedString);
    if (categoryIndex >= 0) category_->setCurrentIndex(categoryIndex);
    applyingViewState_ = false;
    lastViewState_ = currentViewState();
    rebuildGrid();
    refreshViewActions();
}

void DesktopWindow::undoViewChange()
{
    commitViewState();
    if (undoViewStates_.empty()) return;
    constexpr std::size_t historyLimit = 64u;
    if (redoViewStates_.size() >= historyLimit) redoViewStates_.erase(redoViewStates_.begin());
    redoViewStates_.push_back(currentViewState());
    const DesktopViewState previous = undoViewStates_.back();
    undoViewStates_.pop_back();
    applyViewState(previous);
}

void DesktopWindow::redoViewChange()
{
    commitViewState();
    if (redoViewStates_.empty()) return;
    constexpr std::size_t historyLimit = 64u;
    if (undoViewStates_.size() >= historyLimit) undoViewStates_.erase(undoViewStates_.begin());
    undoViewStates_.push_back(currentViewState());
    const DesktopViewState next = redoViewStates_.back();
    redoViewStates_.pop_back();
    applyViewState(next);
}

void DesktopWindow::saveViewSnapshot()
{
    commitViewState();
    savedViewSnapshot_ = currentViewState();
    refreshViewActions();
    QMessageBox::information(
        this,
        QStringLiteral("DAK · Снимок представления"),
        QStringLiteral("Сохранены поисковый запрос и выбранная категория.\n"
                       "Системные настройки, файлы и данные других приложений не включены.\n"
                       "Снимок действует в текущем процессе оболочки."));
}

void DesktopWindow::restoreViewSnapshot()
{
    if (!savedViewSnapshot_) return;
    commitViewState();
    constexpr std::size_t historyLimit = 64u;
    if (undoViewStates_.size() >= historyLimit) undoViewStates_.erase(undoViewStates_.begin());
    undoViewStates_.push_back(currentViewState());
    redoViewStates_.clear();
    applyViewState(*savedViewSnapshot_);
}

void DesktopWindow::previewIntent()
{
    const QStringList choices{
        QStringLiteral("Показать все приложения"),
        QStringLiteral("Показать системные приложения"),
        QStringLiteral("Показать инструменты разработчика"),
        QStringLiteral("Показать мультимедиа")
    };
    bool accepted = false;
    const QString selected = QInputDialog::getItem(
        this,
        QStringLiteral("DAK · План намерения"),
        QStringLiteral("Выберите поддерживаемое намерение:"),
        choices,
        0,
        false,
        &accepted);
    if (!accepted || selected.isEmpty()) return;

    QString targetCategory = QStringLiteral("Все приложения");
    if (selected == QStringLiteral("Показать системные приложения"))
        targetCategory = QStringLiteral("System");
    else if (selected == QStringLiteral("Показать инструменты разработчика"))
        targetCategory = QStringLiteral("Developer Tools");
    else if (selected == QStringLiteral("Показать мультимедиа"))
        targetCategory = QStringLiteral("Multimedia");

    const QString preview = QStringLiteral(
        "План: очистить поисковую строку и установить категорию «%1».\n"
        "Будет изменён только вид каталога приложений. Запуск процессов и системные операции не выполняются.\n\n"
        "Применить этот план?")
        .arg(targetCategory);
    if (QMessageBox::question(
            this,
            QStringLiteral("Предпросмотр действия"),
            preview,
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) != QMessageBox::Yes) return;

    commitViewState();
    applyViewState({QString(), targetCategory});
    if (status_ != nullptr)
        status_->setText(QStringLiteral("Применён подтверждённый план: %1").arg(selected));
}

void DesktopWindow::showPrivacyDeclarations()
{
    QMessageBox::information(
        this,
        QStringLiteral("DAK · Потоки данных"),
        QStringLiteral(
            "Заявленные потоки этого desktop host:\n"
            "• Каталог приложений → локальные карточки интерфейса.\n"
            "• Запуск процесса → только после явного нажатия пользователем.\n"
            "• Микрофон, камера и буфер обмена этим окном не читаются.\n"
            "• Сетевой аудит и системный мониторинг пакетов не подключены.\n\n"
            "Это декларация возможностей текущего host, а не live-аудит всех процессов ОС."));
}

void DesktopWindow::rebuildGrid()
{
    if (grid_ == nullptr) return;
    while (QLayoutItem *item = grid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }

    const QString query = search_->text().trimmed().toCaseFolded();
    QString selectedCategory = category_->currentText();
    if (selectedCategory == QStringLiteral("Все приложения"))
        selectedCategory.clear();
    int visible = 0;
    for (const ApplicationInfo &entry : catalog_.desktopApplications()) {
        if (!selectedCategory.isEmpty() && entry.category != selectedCategory) continue;
        if (!query.isEmpty() && !entry.name.toCaseFolded().contains(query)
            && !entry.id.toCaseFolded().contains(query)
            && !entry.description.toCaseFolded().contains(query)) continue;

        auto *card = makeCard(gridHost_, QStringLiteral("appCard"));
        auto *layout = qobject_cast<QVBoxLayout *>(card->layout());
        auto *icon = new QLabel(glyphForCategory(entry.category), card);
        icon->setObjectName(QStringLiteral("eyebrow"));
        auto *name = new QLabel(entry.name, card);
        name->setObjectName(QStringLiteral("appName"));
        name->setWordWrap(true);
        auto *state = new QLabel(statusText(entry), card);
        state->setObjectName(QStringLiteral("mutedText"));
        state->setWordWrap(true);
        auto *description = new QLabel(application.description, card);
        description->setStyleSheet(QStringLiteral("color:#A1B6C1;"));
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
        grid_->addWidget(card, visible / gridColumns_, visible % gridColumns_);
        ++visible;
    }

    if (visible == 0) {
        auto *empty = new QLabel(
            query.isEmpty() ? QStringLiteral("В этой категории пока нет приложений.")
                            : QStringLiteral("Ничего не найдено. Измените запрос или категорию."),
            gridHost_);
        empty->setObjectName(QStringLiteral("mutedText"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setMinimumHeight(140);
        grid_->addWidget(empty, 0, 0, 1, gridColumns_);
    }
    for (int column = 0; column < kMaximumGridColumns; ++column)
        grid_->setColumnStretch(column, column < gridColumns_ ? 1 : 0);

    appCount_->setText(QStringLiteral("%1 верхнеуровневое приложение · %2 внутренних модулей")
        .arg(visible).arg(qMax(0, catalog_.applications().size() - 1)));
}

void DesktopWindow::updateGridColumns()
{
    if (gridScroll_ == nullptr) return;
    const int width = gridScroll_->viewport()->width();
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
    for (int i = 1; i < category_->count(); ++i) {
        const QString label = category_->itemText(i);
        category->addItem(label, label);
    }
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
