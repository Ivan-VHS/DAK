#include "command_palette.hpp"

#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QShortcut>
#include <QKeySequence>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSize>

#include <algorithm>
#include <utility>

CommandPaletteDialog::CommandPaletteDialog(QVector<CommandPaletteEntry> entries, QWidget *parent)
    : QDialog(parent),
      entries_(std::move(entries))
{
    setWindowTitle(QStringLiteral("Mora Command Palette"));
    setWindowModality(Qt::ApplicationModal);
    setMinimumSize(680, 500);
    resize(780, 600);
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(12);

    auto *eyebrow = new QLabel(QStringLiteral("MORA  /  COMMAND PALETTE"), this);
    eyebrow->setObjectName(QStringLiteral("commandPaletteEyebrow"));
    layout->addWidget(eyebrow);

    auto *heading = new QLabel(QStringLiteral("Что будем делать?"), this);
    heading->setObjectName(QStringLiteral("commandPaletteHeading"));
    layout->addWidget(heading);

    searchField_ = new QLineEdit(this);
    searchField_->setObjectName(QStringLiteral("commandPaletteSearch"));
    searchField_->setClearButtonEnabled(true);
    searchField_->setPlaceholderText(QStringLiteral("Найти приложение, действие или настройку…"));
    searchField_->setAccessibleName(QStringLiteral("Поиск команд Mora"));
    searchField_->setAccessibleDescription(QStringLiteral("Поиск по названию, описанию, категории и ключевым словам."));
    layout->addWidget(searchField_);

    results_ = new QListWidget(this);
    results_->setObjectName(QStringLiteral("commandPaletteResults"));
    results_->setAccessibleName(QStringLiteral("Результаты поиска команд"));
    results_->setUniformItemSizes(true);
    results_->setSpacing(3);
    results_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    layout->addWidget(results_, 1);

    auto *footer = new QHBoxLayout;
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("commandPaletteStatus"));
    footer->addWidget(status_, 1);

    auto *keys = new QLabel(QStringLiteral("↑ ↓ выбрать   ·   Enter выполнить   ·   Esc закрыть"), this);
    keys->setObjectName(QStringLiteral("commandPaletteKeys"));
    keys->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    footer->addWidget(keys);
    layout->addLayout(footer);

    setStyleSheet(QStringLiteral(
        "QDialog { background:#080808; color:#FFFFFF; }"
        "QLabel#commandPaletteEyebrow { color:#FFD400; font-size:10px; font-weight:700; letter-spacing:2px; }"
        "QLabel#commandPaletteHeading { color:#FFFFFF; font-size:22px; font-weight:700; padding:2px 0 4px 0; }"
        "QLineEdit#commandPaletteSearch { background:#151515; color:#FFFFFF; border:1px solid #3A3A3A;"
        " border-radius:10px; padding:13px 14px; font-size:15px; selection-background-color:#FFD400; }"
        "QLineEdit#commandPaletteSearch:focus { border:1px solid #FFD400; }"
        "QListWidget#commandPaletteResults { background:#101010; color:#FFFFFF; border:1px solid #303030;"
        " border-radius:10px; padding:6px; outline:0; }"
        "QListWidget#commandPaletteResults::item { padding:10px 12px; border-bottom:1px solid #242424;"
        " border-radius:7px; min-height:42px; }"
        "QListWidget#commandPaletteResults::item:selected { background:#3A3100; border-left:3px solid #FFD400; }"
        "QLabel#commandPaletteStatus, QLabel#commandPaletteKeys { color:#A6A6A6; font-size:10px; }"
    ));

    connect(searchField_, &QLineEdit::textChanged, this, [this] { rebuildResults(); });
    connect(searchField_, &QLineEdit::returnPressed, this, [this] { activateCurrent(); });
    connect(results_, &QListWidget::itemActivated, this, [this](QListWidgetItem *) { activateCurrent(); });
    connect(results_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *) { activateCurrent(); });

    auto *moveDown = new QShortcut(QKeySequence(Qt::Key_Down), searchField_);
    connect(moveDown, &QShortcut::activated, this, [this] {
        if (results_->count() == 0) return;
        results_->setCurrentRow(qMin(results_->currentRow() + 1, results_->count() - 1));
        results_->setFocus(Qt::ShortcutFocusReason);
    });

    auto *moveUp = new QShortcut(QKeySequence(Qt::Key_Up), searchField_);
    connect(moveUp, &QShortcut::activated, this, [this] {
        if (results_->count() == 0) return;
        results_->setCurrentRow(qMax(0, results_->currentRow() - 1));
        results_->setFocus(Qt::ShortcutFocusReason);
    });

    rebuildResults();
    searchField_->setFocus(Qt::OtherFocusReason);
}

int CommandPaletteDialog::commandCount() const noexcept
{
    return entries_.size();
}

int CommandPaletteDialog::visibleCommandCount() const noexcept
{
    return visibleEntryIndexes_.size();
}

QLineEdit *CommandPaletteDialog::searchField() const noexcept
{
    return searchField_;
}

void CommandPaletteDialog::rebuildResults()
{
    results_->clear();
    visibleEntryIndexes_.clear();

    const QString query = searchField_->text().simplified().toCaseFolded();
    const QStringList tokens = query.split(QLatin1Char(' '), Qt::SkipEmptyParts);

    struct Match {
        int index = 0;
        int score = 0;
    };
    QVector<Match> matches;
    matches.reserve(entries_.size());

    for (int index = 0; index < entries_.size(); ++index) {
        const CommandPaletteEntry &entry = entries_.at(index);
        const QString title = entry.title.toCaseFolded();
        const QString id = entry.id.toCaseFolded();
        const QString corpus = QStringList{
            entry.id, entry.title, entry.description, entry.group, entry.keywords
        }.join(QLatin1Char(' ')).toCaseFolded();

        bool allTokensFound = true;
        for (const QString &token : tokens) {
            if (!corpus.contains(token)) {
                allTokensFound = false;
                break;
            }
        }
        if (!allTokensFound) continue;

        int score = 0;
        if (!query.isEmpty()) {
            if (title.startsWith(query)) score += 100;
            if (id.startsWith(query)) score += 90;
            if (title.contains(query)) score += 70;
            if (entry.group.toCaseFolded().startsWith(query)) score += 30;
            if (entry.keywords.toCaseFolded().contains(query)) score += 10;
        }
        matches.append({index, score});
    }

    std::stable_sort(matches.begin(), matches.end(), [](const Match &left, const Match &right) {
        return left.score > right.score;
    });

    constexpr int maximumVisibleRows = 24;
    for (const Match &match : matches) {
        visibleEntryIndexes_.append(match.index);
        if (results_->count() >= maximumVisibleRows) continue;

        const CommandPaletteEntry &entry = entries_.at(match.index);
        auto *item = new QListWidgetItem(
            QStringLiteral("%1    ·    %2\n%3").arg(entry.title, entry.group, entry.description),
            results_);
        item->setData(Qt::UserRole, match.index);
        item->setToolTip(QStringLiteral("%1\n%2").arg(entry.title, entry.description));
        item->setSizeHint(QSize(0, 58));
    }

    if (matches.isEmpty()) {
        auto *empty = new QListWidgetItem(QStringLiteral("Ничего не найдено. Попробуй другое слово."), results_);
        empty->setFlags(Qt::NoItemFlags);
    } else {
        results_->setCurrentRow(0);
    }

    status_->setText(QStringLiteral("%1 команд · %2 совпадений")
        .arg(entries_.size()).arg(matches.size()));
}

void CommandPaletteDialog::activateCurrent()
{
    const QListWidgetItem *item = results_->currentItem();
    if (item == nullptr || !(item->flags() & Qt::ItemIsEnabled)) return;

    bool indexOk = false;
    const int index = item->data(Qt::UserRole).toInt(&indexOk);
    if (!indexOk || index < 0 || index >= entries_.size()) return;

    const std::function<void()> action = entries_.at(index).invoke;
    accept();
    if (action) action();
}
