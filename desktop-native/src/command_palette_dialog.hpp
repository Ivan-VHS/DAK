#pragma once

#include "command_palette_model.hpp"

#include <QDialog>
#include <QVector>

class QLabel;
class QLineEdit;
class QListWidget;
class QEvent;

class CommandPaletteDialog final : public QDialog {
public:
    explicit CommandPaletteDialog(
        QVector<CommandPaletteEntry> entries,
        QWidget *parent = nullptr);

    bool hasSelection() const noexcept;
    CommandPaletteEntry selectedEntry() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void refreshResults();
    void moveSelection(int offset);
    void activateCurrent();

    QVector<CommandPaletteEntry> entries_;
    CommandPaletteEntry selectedEntry_;
    bool hasSelection_ = false;
    QLineEdit *search_ = nullptr;
    QListWidget *results_ = nullptr;
    QLabel *description_ = nullptr;
    QLabel *resultCount_ = nullptr;
};
