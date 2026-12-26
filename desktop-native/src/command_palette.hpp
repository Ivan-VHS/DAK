#pragma once

#include <QDialog>
#include <QVector>

#include <functional>

class QLabel;
class QLineEdit;
class QListWidget;

struct CommandPaletteEntry {
    QString id;
    QString title;
    QString description;
    QString group;
    QString keywords;
    std::function<void()> invoke;
};

class CommandPaletteDialog final : public QDialog {
public:
    explicit CommandPaletteDialog(QVector<CommandPaletteEntry> entries, QWidget *parent = nullptr);

    int commandCount() const noexcept;
    int visibleCommandCount() const noexcept;
    QLineEdit *searchField() const noexcept;

private:
    void rebuildResults();
    void activateCurrent();

    QVector<CommandPaletteEntry> entries_;
    QVector<int> visibleEntryIndexes_;
    QLineEdit *searchField_ = nullptr;
    QListWidget *results_ = nullptr;
    QLabel *status_ = nullptr;
};
