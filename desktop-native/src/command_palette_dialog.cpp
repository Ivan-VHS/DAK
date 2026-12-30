#include "command_palette_dialog.hpp"

#include <QEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QRect>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QScreen>
#include <QShortcut>
#include <QSize>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>

#include <algorithm>
#include <utility>

CommandPaletteDialog::CommandPaletteDialog(
    QVector<CommandPaletteEntry> entries,
    QWidget *parent)
    : QDialog(parent),
      entries_(std::move(entries))
{
    setWindowTitle(QStringLiteral("Mora Command Deck"));
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setWindowModality(Qt::ApplicationModal);
    setFixedSize(760, 520);
    setAccessibleName(QStringLiteral("Mora Command Deck"));

    setStyleSheet(QStringLiteral(R"(
        QDialog { background: transparent; color: #F4F5F7; }
        #commandDeckSurface {
            background: #101216;
            border: 1px solid #343941;
            border-radius: 18px;
        }
        #commandDeckTitle {
            color: #F0C84B;
            font-size: 11px;
            font-weight: 800;
            letter-spacing: 2px;
        }
        #commandDeckMeta, #commandDeckHint {
            color: #9299A4;
            font-size: 10px;
        }
        #commandDeckSearch {
            color: #F7F8FA;
            background: #191D23;
            border: 1px solid #414854;
            border-radius: 11px;
            padding: 15px 17px;
            font-size: 16px;
            selection-background-color: #786225;
        }
        #commandDeckSearch:focus { border: 1px solid #D7B341; }
        #commandDeckResults {
            color: #F4F5F7;
            background: #14171C;
            border: 1px solid #292E36;
            border-radius: 11px;
            outline: 0;
            padding: 5px;
        }
        #commandDeckResults::item {
            color: #E8EAF0;
            min-height: 38px;
            padding: 8px 12px;
            border-bottom: 1px solid #252A31;
            border-radius: 7px;
        }
        #commandDeckResults::item:selected {
            color: #FFF4CB;
            background: #302B1E;
            border: 1px solid #806A31;
        }
        #commandDeckDescription { color: #AAB1BC; font-size: 11px; }
    )"));

    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    auto *surface = new QFrame(this);
    surface->setObjectName(QStringLiteral("commandDeckSurface"));
    auto *layout = new QVBoxLayout(surface);
    layout->setContentsMargins(22, 19, 22, 17);
    layout->setSpacing(12);

    auto *heading = new QHBoxLayout;
    auto *brand = new QLabel(QStringLiteral("MORA  /  COMMAND DECK"), surface);
    brand->setObjectName(QStringLiteral("commandDeckTitle"));
    auto *shortcut = new QLabel(QStringLiteral("CTRL  K"), surface);
    shortcut->setObjectName(QStringLiteral("commandDeckMeta"));
    heading->addWidget(brand);
    heading->addStretch(1);
    heading->addWidget(shortcut);
    layout->addLayout(heading);

    search_ = new QLineEdit(surface);
    search_->setObjectName(QStringLiteral("commandDeckSearch"));
    search_->setAccessibleName(QStringLiteral("Поиск по разделам и приложениям"));
    search_->setPlaceholderText(QStringLiteral("Найти раздел или приложение…"));
    search_->setClearButtonEnabled(true);
    search_->installEventFilter(this);
    layout->addWidget(search_);

    results_ = new QListWidget(surface);
    results_->setObjectName(QStringLiteral("commandDeckResults"));
    results_->setAccessibleName(QStringLiteral("Результаты командного поиска"));
    results_->setVerticalScrollMode(QListWidget::ScrollPerPixel);
    results_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    results_->setSelectionMode(QListWidget::SingleSelection);
    results_->setMinimumHeight(310);
    layout->addWidget(results_, 1);

    description_ = new QLabel(QStringLiteral("Выберите действие и нажмите Enter."), surface);
    description_->setObjectName(QStringLiteral("commandDeckDescription"));
    description_->setWordWrap(true);
    layout->addWidget(description_);

    auto *footer = new QHBoxLayout;
    resultCount_ = new QLabel(surface);
    resultCount_->setObjectName(QStringLiteral("commandDeckMeta"));
    auto *hint = new QLabel(QStringLiteral("↑ ↓  выбрать     ↵  открыть     Esc  закрыть"), surface);
    hint->setObjectName(QStringLiteral("commandDeckHint"));
    footer->addWidget(resultCount_);
    footer->addStretch(1);
    footer->addWidget(hint);
    layout->addLayout(footer);

    outerLayout->addWidget(surface);

    connect(search_, &QLineEdit::textChanged, this, [this] { refreshResults(); });
    connect(search_, &QLineEdit::returnPressed, this, [this] { activateCurrent(); });
    connect(results_, &QListWidget::currentItemChanged, this,
        [this](QListWidgetItem *current, QListWidgetItem *) {
            description_->setText(current == nullptr
                ? QStringLiteral("Ничего не найдено.")
                : current->data(Qt::UserRole + 1).toString());
        });
    connect(results_, &QListWidget::itemActivated, this,
        [this](QListWidgetItem *) { activateCurrent(); });

    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escape, &QShortcut::activated, this, &QDialog::reject);

    refreshResults();
    search_->setFocus(Qt::OtherFocusReason);

    if (parentWidget() != nullptr) {
        const QRect parentRect = parentWidget()->frameGeometry();
        move(parentRect.center() - rect().center());
    } else if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        move(available.center() - rect().center());
    }
}

bool CommandPaletteDialog::hasSelection() const noexcept
{
    return hasSelection_;
}

CommandPaletteEntry CommandPaletteDialog::selectedEntry() const
{
    return selectedEntry_;
}

bool CommandPaletteDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == search_ && event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Down) {
            moveSelection(1);
            return true;
        }
        if (key->key() == Qt::Key_Up) {
            moveSelection(-1);
            return true;
        }
        if (key->key() == Qt::Key_Escape) {
            reject();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void CommandPaletteDialog::refreshResults()
{
    const QVector<CommandPaletteMatch> matches =
        searchCommandPalette(entries_, search_->text(), 9);

    results_->clear();
    for (const CommandPaletteMatch &match : matches) {
        const QString label = QStringLiteral("%1    /    %2")
            .arg(match.entry.title, match.entry.category);
        auto *item = new QListWidgetItem(label, results_);
        item->setData(Qt::UserRole, match.entry.id);
        item->setData(Qt::UserRole + 1, match.entry.description);
        item->setToolTip(match.entry.description);
        item->setSizeHint(QSize(0, 43));
    }

    resultCount_->setText(QStringLiteral("%1  ДЕЙСТВИЙ").arg(matches.size()));
    if (results_->count() > 0) {
        results_->setCurrentRow(0);
    } else {
        description_->setText(QStringLiteral("Нет совпадений. Попробуйте другое название или ключевое слово."));
    }
}

void CommandPaletteDialog::moveSelection(int offset)
{
    const int count = results_->count();
    if (count <= 0) return;

    const int current = results_->currentRow();
    const int next = current < 0
        ? 0
        : std::clamp(current + offset, 0, count - 1);
    results_->setCurrentRow(next);
}

void CommandPaletteDialog::activateCurrent()
{
    const QListWidgetItem *item = results_->currentItem();
    if (item == nullptr) return;

    const QString selectedId = item->data(Qt::UserRole).toString();
    const auto found = std::find_if(entries_.cbegin(), entries_.cend(),
        [&selectedId](const CommandPaletteEntry &entry) {
            return entry.id == selectedId;
        });
    if (found == entries_.cend()) return;

    selectedEntry_ = *found;
    hasSelection_ = true;
    accept();
}
