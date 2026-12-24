#include "repository_workspace_window.hpp"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QKeySequence>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSplitter>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>

namespace {
QJsonObject objectAt(const QJsonObject &object, const QString &key)
{
    return object.value(key).toObject();
}
QString valueAt(const QJsonObject &object, const QString &key, const QString &fallback)
{
    const QString value = object.value(key).toString();
    return value.isEmpty() ? fallback : value;
}
QLabel *makeLabel(const QString &text, const QString &name, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(name);
    label->setWordWrap(true);
    return label;
}
QPushButton *makeButton(const QString &text, const QString &name, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(name);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(44);
    return button;
}
}

RepositoryWorkspaceWindow::RepositoryWorkspaceWindow(QVector<RepositoryEntry> repositories,
                                                     const QJsonObject &tokens,
                                                     QWidget *parent)
    : QMainWindow(parent), repositories_(std::move(repositories)), tokens_(tokens)
{
    setWindowTitle(QStringLiteral("Ivan-VHS · Repository Workspace"));
    setMinimumSize(1060, 700);
    resize(1500, 940);
    buildUi();
    setTheme(true);
    if (!repositories_.isEmpty()) selectRepository(repositories_.first().id);
    applyFilters();
}

QFrame *RepositoryWorkspaceWindow::metric(const QString &value, const QString &caption, QWidget *parent)
{
    auto *frame = new QFrame(parent);
    frame->setObjectName(QStringLiteral("metric"));
    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->addWidget(makeLabel(value, QStringLiteral("metricValue"), frame));
    layout->addWidget(makeLabel(caption, QStringLiteral("micro"), frame));
    return frame;
}

void RepositoryWorkspaceWindow::buildUi()
{
    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("rootSurface"));
    auto *outer = new QVBoxLayout(root);
    outer->setContentsMargins(20, 18, 20, 18);
    outer->setSpacing(14);

    auto *top = new QFrame(root);
    top->setObjectName(QStringLiteral("topBar"));
    auto *topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(16, 10, 16, 10);
    topLayout->addWidget(makeLabel(QStringLiteral("IVHS"), QStringLiteral("brand"), top));
    topLayout->addWidget(makeLabel(QStringLiteral("REPOSITORY WORKSPACE"), QStringLiteral("micro"), top));
    topLayout->addStretch(1);
    search_ = new QLineEdit(top);
    search_->setObjectName(QStringLiteral("search"));
    search_->setPlaceholderText(QStringLiteral("Search projects…  Ctrl+K"));
    search_->setClearButtonEnabled(true);
    search_->setMinimumWidth(230);
    topLayout->addWidget(search_, 2);

    domainFilter_ = new QComboBox(top);
    domainFilter_->setObjectName(QStringLiteral("filter"));
    domainFilter_->addItem(QStringLiteral("All domains"), QString());
    QStringList roles;
    for (const RepositoryEntry &entry : repositories_)
        if (!roles.contains(entry.role)) roles.push_back(entry.role);
    roles.sort(Qt::CaseInsensitive);
    for (const QString &role : roles) domainFilter_->addItem(role, role);
    topLayout->addWidget(domainFilter_);
    themeButton_ = makeButton(QStringLiteral("LIGHT MODE"), QStringLiteral("toolbarButton"), top);
    densityButton_ = makeButton(QStringLiteral("COMFORTABLE"), QStringLiteral("toolbarButton"), top);
    topLayout->addWidget(themeButton_);
    topLayout->addWidget(densityButton_);
    outer->addWidget(top);

    auto *hero = new QFrame(root);
    hero->setObjectName(QStringLiteral("hero"));
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(20, 18, 20, 18);
    auto *heroText = new QVBoxLayout;
    heroText->addWidget(makeLabel(QStringLiteral("SOURCE CONTROL  /  PROJECT FLEET"), QStringLiteral("micro"), hero));
    heroText->addWidget(makeLabel(QStringLiteral("Repository workspace"), QStringLiteral("heroTitle"), hero));
    heroText->addWidget(makeLabel(QStringLiteral("A native index for the Ivan-VHS project ecosystem."), QStringLiteral("secondary"), hero));
    heroLayout->addLayout(heroText, 1);
    auto *metrics = new QHBoxLayout;
    metrics->addWidget(metric(QString::number(repositories_.size()).rightJustified(2, QLatin1Char('0')),
                              QStringLiteral("REPOSITORIES"), hero));
    metrics->addWidget(metric(QString::number(roles.size()).rightJustified(2, QLatin1Char('0')),
                              QStringLiteral("DOMAINS"), hero));
    metrics->addWidget(metric(QStringLiteral("LOCAL"), QStringLiteral("CATALOG SOURCE"), hero));
    heroLayout->addLayout(metrics);
    outer->addWidget(hero);

    auto *splitter = new QSplitter(Qt::Horizontal, root);
    splitter->setChildrenCollapsible(false);
    auto *sidebar = new QFrame(splitter);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setMinimumWidth(170);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(12, 14, 12, 14);
    sideLayout->addWidget(makeLabel(QStringLiteral("PROJECT DOMAINS"), QStringLiteral("micro"), sidebar));
    domainList_ = new QListWidget(sidebar);
    domainList_->setObjectName(QStringLiteral("domainList"));
    domainList_->addItem(QStringLiteral("All repositories"));
    for (const QString &role : roles) domainList_->addItem(role);
    domainList_->setCurrentRow(0);
    sideLayout->addWidget(domainList_, 1);
    sideLayout->addWidget(makeLabel(QStringLiteral("LOCAL SNAPSHOT\nNo live GitHub or CI provider is connected."),
                                     QStringLiteral("boundary"), sidebar));
    splitter->addWidget(sidebar);

    auto *center = new QFrame(splitter);
    center->setObjectName(QStringLiteral("content"));
    auto *centerLayout = new QVBoxLayout(center);
    centerLayout->setContentsMargins(16, 14, 16, 14);
    auto *section = new QHBoxLayout;
    section->addWidget(makeLabel(QStringLiteral("PROJECT REPOSITORIES"), QStringLiteral("micro"), center));
    section->addStretch(1);
    resultCount_ = makeLabel(QString(), QStringLiteral("micro"), center);
    section->addWidget(resultCount_);
    centerLayout->addLayout(section);
    cardScroll_ = new QScrollArea(center);
    cardScroll_->setWidgetResizable(true);
    cardScroll_->setFrameShape(QFrame::NoFrame);
    cardHost_ = new QWidget(cardScroll_);
    cardGrid_ = new QGridLayout(cardHost_);
    cardGrid_->setContentsMargins(2, 4, 8, 8);
    cardGrid_->setHorizontalSpacing(12);
    cardGrid_->setVerticalSpacing(12);
    cardScroll_->setWidget(cardHost_);
    centerLayout->addWidget(cardScroll_, 1);
    splitter->addWidget(center);

    auto *inspector = new QFrame(splitter);
    inspector->setObjectName(QStringLiteral("inspector"));
    inspector->setMinimumWidth(260);
    auto *inspectLayout = new QVBoxLayout(inspector);
    inspectLayout->setContentsMargins(16, 16, 16, 16);
    inspectLayout->addWidget(makeLabel(QStringLiteral("REPOSITORY INSPECTOR"), QStringLiteral("micro"), inspector));
    inspectorName_ = makeLabel(QStringLiteral("Select a project"), QStringLiteral("inspectTitle"), inspector);
    inspectorDomain_ = makeLabel(QString(), QStringLiteral("accentText"), inspector);
    inspectorDescription_ = makeLabel(QStringLiteral("Select a card to inspect its catalog entry."), QStringLiteral("secondary"), inspector);
    inspectLayout->addWidget(inspectorName_);
    inspectLayout->addWidget(inspectorDomain_);
    inspectLayout->addWidget(inspectorDescription_);

    auto *metadata = new QFrame(inspector);
    metadata->setObjectName(QStringLiteral("metadata"));
    auto *metaLayout = new QVBoxLayout(metadata);
    metaLayout->setContentsMargins(12, 12, 12, 12);
    inspectorFullName_ = makeLabel(QString(), QStringLiteral("metaValue"), metadata);
    inspectorVisibility_ = makeLabel(QString(), QStringLiteral("metaValue"), metadata);
    inspectorBranch_ = makeLabel(QString(), QStringLiteral("metaValue"), metadata);
    metaLayout->addWidget(makeLabel(QStringLiteral("FULL NAME"), QStringLiteral("micro"), metadata));
    metaLayout->addWidget(inspectorFullName_);
    metaLayout->addWidget(makeLabel(QStringLiteral("VISIBILITY"), QStringLiteral("micro"), metadata));
    metaLayout->addWidget(inspectorVisibility_);
    metaLayout->addWidget(makeLabel(QStringLiteral("DEFAULT BRANCH"), QStringLiteral("micro"), metadata));
    metaLayout->addWidget(inspectorBranch_);
    inspectLayout->addWidget(metadata);

    providerBoundary_ = makeLabel(QStringLiteral("CATALOG ENTRY ONLY\nNo remote API, CI, pull request, release or metrics request is made."),
                                  QStringLiteral("boundary"), inspector);
    inspectLayout->addWidget(providerBoundary_);
    inspectLayout->addStretch(1);
    openGitHubButton_ = makeButton(QStringLiteral("OPEN ON GITHUB"), QStringLiteral("primaryButton"), inspector);
    copyCloneButton_ = makeButton(QStringLiteral("COPY CLONE URL"), QStringLiteral("toolbarButton"), inspector);
    inspectLayout->addWidget(openGitHubButton_);
    inspectLayout->addWidget(copyCloneButton_);
    splitter->addWidget(inspector);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setStretchFactor(2, 0);
    splitter->setSizes({190, 900, 300});
    outer->addWidget(splitter, 1);
    outer->addWidget(makeLabel(QStringLiteral("IVHS TRIAD 22  ·  MORA BLACKLINE  ·  NATIVE QT WIDGETS  ·  LOCAL INDEX"),
                               QStringLiteral("micro"), root));
    setCentralWidget(root);

    connect(search_, &QLineEdit::textChanged, this, [this] { applyFilters(); });
    connect(domainFilter_, &QComboBox::currentIndexChanged, this, [this](int index) {
        selectedDomain_ = domainFilter_->itemData(index).toString();
        const auto matches = selectedDomain_.isEmpty()
            ? QList<QListWidgetItem *>() : domainList_->findItems(selectedDomain_, Qt::MatchExactly);
        const int row = matches.isEmpty() ? 0 : domainList_->row(matches.first());
        if (domainList_->currentRow() != row) {
            const QSignalBlocker blocker(domainList_);
            domainList_->setCurrentRow(row);
        }
        applyFilters();
    });
    connect(domainList_, &QListWidget::currentRowChanged, this, [this](int row) {
        selectedDomain_ = row <= 0 || domainList_->item(row) == nullptr
            ? QString() : domainList_->item(row)->text();
        const int index = domainFilter_->findData(selectedDomain_);
        if (domainFilter_->currentIndex() != (index >= 0 ? index : 0)) {
            const QSignalBlocker blocker(domainFilter_);
            domainFilter_->setCurrentIndex(index >= 0 ? index : 0);
        }
        applyFilters();
    });
    connect(themeButton_, &QPushButton::clicked, this, [this] { setTheme(!darkTheme_); });
    connect(densityButton_, &QPushButton::clicked, this, [this] { setCompact(!compact_); });
    connect(openGitHubButton_, &QPushButton::clicked, this, [this] {
        for (const RepositoryEntry &entry : repositories_)
            if (entry.id == selectedId_) { (void)QDesktopServices::openUrl(QUrl(entry.htmlUrl)); return; }
    });
    connect(copyCloneButton_, &QPushButton::clicked, this, [this] {
        for (const RepositoryEntry &entry : repositories_) {
            if (entry.id == selectedId_) {
                QApplication::clipboard()->setText(entry.cloneUrl);
                providerBoundary_->setText(QStringLiteral("CLONE URL COPIED\nURL copied to the clipboard; no repository operation was performed."));
                return;
            }
        }
    });
    auto *shortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+K")), this);
    connect(shortcut, &QShortcut::activated, search_, qOverload<>(&QWidget::setFocus));
}

void RepositoryWorkspaceWindow::setTheme(bool dark)
{
    darkTheme_ = dark;
    activeTheme_ = objectAt(objectAt(tokens_, QStringLiteral("color")),
                            darkTheme_ ? QStringLiteral("dark") : QStringLiteral("light"));
    applyTheme();
}

void RepositoryWorkspaceWindow::setCompact(bool compact)
{
    compact_ = compact;
    densityButton_->setText(compact_ ? QStringLiteral("COMPACT") : QStringLiteral("COMFORTABLE"));
    applyTheme();
    rebuildCards();
}

QString RepositoryWorkspaceWindow::themeStyleSheet() const
{
    const QJsonObject surface = objectAt(activeTheme_, QStringLiteral("surface"));
    const QJsonObject text = objectAt(activeTheme_, QStringLiteral("text"));
    const QJsonObject border = objectAt(activeTheme_, QStringLiteral("border"));
    const QJsonObject accent = objectAt(activeTheme_, QStringLiteral("accent"));
    QString style = QStringLiteral(R"QSS(
        QWidget#rootSurface,QMainWindow{background:__CANVAS__;color:__TEXT__}
        QWidget{font-family:system-ui,"Segoe UI",sans-serif;font-size:13px;color:__TEXT__}
        QLabel{background:transparent}
        QFrame#topBar,QFrame#hero,QFrame#sidebar,QFrame#content,QFrame#inspector{background:__SURFACE__;border:1px solid __BORDER__;border-radius:12px}
        QFrame#metric,QFrame#metadata{background:__RAISED__;border:1px solid __BORDER__;border-radius:9px}
        QLabel#brand{font-size:23px;font-weight:900;letter-spacing:1px}
        QLabel#heroTitle,QLabel#inspectTitle{font-size:25px;font-weight:800}
        QLabel#micro{font-family:ui-monospace,Consolas,monospace;font-size:9px;font-weight:700;letter-spacing:.7px;color:__MUTED__}
        QLabel#accentText,QLabel#metricValue{font-family:ui-monospace,Consolas,monospace;font-size:12px;font-weight:700;color:__ACCENT__}
        QLabel#secondary,QLabel#boundary{color:__SECONDARY__}
        QLabel#boundary{background:__RAISED__;border:1px solid __BORDER__;border-radius:8px;padding:10px;font-size:11px}
        QLabel#metaValue{font-family:ui-monospace,Consolas,monospace;font-size:11px;color:__TEXT__}
        QLineEdit,QComboBox{background:__RAISED__;border:1px solid __BORDER__;border-radius:8px;padding:9px 11px;min-height:24px;color:__TEXT__}
        QLineEdit:focus,QComboBox:focus{border:2px solid __FOCUS__}
        QComboBox QAbstractItemView{background:__RAISED__;color:__TEXT__;selection-background-color:__ACTIVE__}
        QPushButton{background:__RAISED__;border:1px solid __BORDER__;border-radius:8px;padding:8px 12px;min-height:28px;font-size:10px;font-weight:700;color:__TEXT__}
        QPushButton:hover{background:__ACTIVE__;border-color:__FOCUS__}
        QPushButton:focus{border:2px solid __FOCUS__}
        QPushButton#primaryButton{background:__ACCENT__;color:__ON_ACCENT__;border-color:__ACCENT__}
        QListWidget{background:transparent;border:0;outline:0}
        QListWidget::item{padding:10px 8px;border-radius:6px;color:__SECONDARY__}
        QListWidget::item:selected{background:__ACTIVE__;border:1px solid __ACCENT__;color:__TEXT__}
        QScrollArea,QWidget#cardHost{background:transparent;border:0}
        QFrame#repoCard{background:__RAISED__;border:1px solid __BORDER__;border-radius:10px}
        QFrame#repoCard:hover{background:__ACTIVE__;border-color:__FOCUS__}
        QLabel#repoMark,QLabel#repoRole,QLabel#repoAction{font-family:ui-monospace,Consolas,monospace;font-size:9px;font-weight:700;color:__ACCENT__}
        QLabel#repoName{font-size:18px;font-weight:800}
        QLabel#repoDescription{font-size:12px;color:__SECONDARY__}
        QLabel#repoMeta{font-family:ui-monospace,Consolas,monospace;font-size:9px;color:__MUTED__}
        QFrame#cardRule{background:__BORDER__;max-height:1px}
        QSplitter::handle{background:transparent;width:8px}
        QScrollBar:vertical{background:transparent;width:10px;margin:3px}
        QScrollBar::handle:vertical{background:__BORDER__;min-height:24px;border-radius:5px}
    )QSS");
    const QList<QPair<QString, QString>> values = {
        {QStringLiteral("__CANVAS__"), valueAt(surface, QStringLiteral("canvas"), QStringLiteral("#050505"))},
        {QStringLiteral("__SURFACE__"), valueAt(surface, QStringLiteral("primary"), QStringLiteral("#141414"))},
        {QStringLiteral("__RAISED__"), valueAt(surface, QStringLiteral("raised"), QStringLiteral("#1F1F1F"))},
        {QStringLiteral("__ACTIVE__"), valueAt(surface, QStringLiteral("active"), QStringLiteral("#2E2E2E"))},
        {QStringLiteral("__TEXT__"), valueAt(text, QStringLiteral("primary"), QStringLiteral("#FFFFFF"))},
        {QStringLiteral("__SECONDARY__"), valueAt(text, QStringLiteral("secondary"), QStringLiteral("#F5EED6"))},
        {QStringLiteral("__MUTED__"), valueAt(text, QStringLiteral("muted"), QStringLiteral("#D4D4D4"))},
        {QStringLiteral("__BORDER__"), valueAt(border, QStringLiteral("subtle"), QStringLiteral("#4A4A4A"))},
        {QStringLiteral("__ACCENT__"), valueAt(accent, QStringLiteral("primary"), QStringLiteral("#FFE600"))},
        {QStringLiteral("__FOCUS__"), valueAt(accent, QStringLiteral("signal"), QStringLiteral("#F7FF00"))},
        {QStringLiteral("__ON_ACCENT__"), valueAt(activeTheme_, QStringLiteral("onAccent"), QStringLiteral("#050505"))}
    };
    for (const auto &item : values) style.replace(item.first, item.second);
    return style;
}

void RepositoryWorkspaceWindow::applyTheme()
{
    setStyleSheet(themeStyleSheet());
    themeButton_->setText(darkTheme_ ? QStringLiteral("LIGHT MODE") : QStringLiteral("DARK MODE"));
}

int RepositoryWorkspaceWindow::gridColumnCount() const
{
    const int width = cardScroll_ ? cardScroll_->viewport()->width() : 900;
    if (width < 560) return 1;
    if (width < 880) return 2;
    return 3;
}

void RepositoryWorkspaceWindow::applyFilters()
{
    const QString query = search_->text().trimmed().toCaseFolded();
    int count = 0;
    for (const RepositoryEntry &entry : repositories_) {
        if (!selectedDomain_.isEmpty() && entry.role != selectedDomain_) continue;
        const QString haystack = (entry.name + QLatin1Char(' ') + entry.fullName + QLatin1Char(' ')
            + entry.domain + QLatin1Char(' ') + entry.role + QLatin1Char(' ') + entry.description).toCaseFolded();
        if (query.isEmpty() || haystack.contains(query)) ++count;
    }
    resultCount_->setText(QStringLiteral("%1 / %2 ENTRIES").arg(count).arg(repositories_.size()));
    rebuildCards();
}

void RepositoryWorkspaceWindow::rebuildCards()
{
    while (QLayoutItem *item = cardGrid_->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }
    const QString query = search_->text().trimmed().toCaseFolded();
    const int columns = gridColumnCount();
    const int gap = compact_ ? 9 : 13;
    cardGrid_->setHorizontalSpacing(gap);
    cardGrid_->setVerticalSpacing(gap);
    int index = 0;

    for (const RepositoryEntry &entry : repositories_) {
        if (!selectedDomain_.isEmpty() && entry.role != selectedDomain_) continue;
        const QString haystack = (entry.name + QLatin1Char(' ') + entry.fullName + QLatin1Char(' ')
            + entry.domain + QLatin1Char(' ') + entry.role + QLatin1Char(' ') + entry.description).toCaseFolded();
        if (!query.isEmpty() && !haystack.contains(query)) continue;

        auto *card = new QFrame(cardHost_);
        card->setObjectName(QStringLiteral("repoCard"));
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(14, compact_ ? 10 : 14, 14, compact_ ? 10 : 14);
        layout->setSpacing(compact_ ? 6 : 9);
        auto *top = new QHBoxLayout;
        top->addWidget(makeLabel(QStringLiteral("IVHS / %1").arg(entry.id.left(4).toUpper()), QStringLiteral("repoMark"), card));
        top->addStretch(1);
        top->addWidget(makeLabel(entry.visibility.toUpper(), QStringLiteral("repoMeta"), card));
        layout->addLayout(top);
        layout->addWidget(makeLabel(entry.name, QStringLiteral("repoName"), card));
        layout->addWidget(makeLabel(entry.domain.toUpper(), QStringLiteral("repoRole"), card));
        auto *description = makeLabel(entry.description, QStringLiteral("repoDescription"), card);
        description->setMinimumHeight(compact_ ? 34 : 44);
        layout->addWidget(description, 1);
        auto *rule = new QFrame(card);
        rule->setObjectName(QStringLiteral("cardRule"));
        rule->setFixedHeight(1);
        layout->addWidget(rule);
        auto *bottom = new QHBoxLayout;
        bottom->addWidget(makeLabel(entry.defaultBranch.toUpper() + QStringLiteral("  ·  CATALOG"), QStringLiteral("repoMeta"), card));
        bottom->addStretch(1);
        bottom->addWidget(makeLabel(QStringLiteral("INSPECT"), QStringLiteral("repoAction"), card));
        layout->addLayout(bottom);
        auto *inspect = makeButton(QStringLiteral("Inspect %1").arg(entry.name), QStringLiteral("toolbarButton"), card);
        inspect->setAccessibleName(QStringLiteral("Inspect repository %1").arg(entry.fullName));
        layout->addWidget(inspect);
        connect(inspect, &QPushButton::clicked, this, [this, id = entry.id] { selectRepository(id); });
        cardGrid_->addWidget(card, index / columns, index % columns);
        ++index;
    }

    if (index == 0) {
        auto *empty = new QFrame(cardHost_);
        empty->setObjectName(QStringLiteral("repoCard"));
        auto *layout = new QVBoxLayout(empty);
        layout->addWidget(makeLabel(QStringLiteral("NO MATCHING REPOSITORIES"), QStringLiteral("repoRole"), empty));
        layout->addWidget(makeLabel(QStringLiteral("Clear the search or choose another domain."), QStringLiteral("repoDescription"), empty));
        cardGrid_->addWidget(empty, 0, 0, 1, columns);
    }
    for (int column = 0; column < 4; ++column) cardGrid_->setColumnStretch(column, column < columns ? 1 : 0);
}

void RepositoryWorkspaceWindow::selectRepository(const QString &id)
{
    for (const RepositoryEntry &entry : repositories_) {
        if (entry.id == id) {
            selectedId_ = id;
            updateInspector(entry);
            return;
        }
    }
}

void RepositoryWorkspaceWindow::updateInspector(const RepositoryEntry &entry)
{
    inspectorName_->setText(entry.name);
    inspectorDomain_->setText(entry.domain.toUpper() + QStringLiteral("  /  ") + entry.role.toUpper());
    inspectorDescription_->setText(entry.description);
    inspectorFullName_->setText(entry.fullName);
    inspectorVisibility_->setText(entry.visibility.toUpper());
    inspectorBranch_->setText(entry.defaultBranch);
    providerBoundary_->setText(QStringLiteral("LOCAL CATALOG SNAPSHOT\nLive GitHub, CI, pull requests and release metadata are not connected."));
    openGitHubButton_->setText(QStringLiteral("OPEN %1 ON GITHUB").arg(entry.name.toUpper()));
    openGitHubButton_->setAccessibleName(QStringLiteral("Open %1 on GitHub").arg(entry.fullName));
}

void RepositoryWorkspaceWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    rebuildCards();
}
