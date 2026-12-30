#include "command_palette.hpp"

#include <QApplication>
#include <QLineEdit>

#include <iostream>
#include <utility>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    Q_UNUSED(application);

    QVector<CommandPaletteEntry> entries;
    entries.reserve(50);
    int executedCommand = 0;

    for (int index = 0; index < 50; ++index) {
        const QString token = QStringLiteral("modern-token-%1").arg(index);
        entries.append({
            QStringLiteral("tool-%1").arg(index),
            QStringLiteral("Tool %1").arg(index + 1),
            QStringLiteral("Verified local action"),
            QStringLiteral("System"),
            QStringLiteral("utility diagnostic %1").arg(token),
            [&executedCommand, index] { executedCommand = index + 1; }
        });
    }

    CommandPaletteDialog palette(std::move(entries));
    if (palette.commandCount() != 50) {
        std::cerr << "Expected exactly 50 registered commands.\n";
        return 1;
    }

    palette.searchField()->setText(QStringLiteral("system modern-token-17"));
    if (palette.visibleCommandCount() != 1) {
        std::cerr << "Multi-token search did not find exactly one matching command.\n";
        return 2;
    }

    palette.searchField()->setText(QStringLiteral("missing-token"));
    if (palette.visibleCommandCount() != 0) {
        std::cerr << "Search returned a result for an unknown token.\n";
        return 3;
    }

    palette.searchField()->setText(QStringLiteral("modern-token-17"));
    if (palette.visibleCommandCount() != 1) {
        std::cerr << "Keyword search did not return the expected command.\n";
        return 4;
    }
    palette.searchField()->returnPressed();

    if (executedCommand != 18) {
        std::cerr << "Enter did not execute the selected command.\n";
        return 5;
    }

    std::cout << "Mora command palette passed: 50 commands, multi-token search, "
                 "empty-state handling and keyboard activation.\n";
    return 0;
}
