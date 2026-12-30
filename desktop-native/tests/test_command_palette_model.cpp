#include "command_palette_model.hpp"

#include <QCoreApplication>

#include <iostream>

namespace {
bool require(bool condition, const char *message)
{
    if (!condition) std::cerr << message << '\n';
    return condition;
}
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    Q_UNUSED(app);

    const QVector<CommandPaletteEntry> entries = {
        {QStringLiteral("page.home"), QStringLiteral("Home"),
         QStringLiteral("Рабочий стол и избранное"),
         QStringLiteral("home desktop старт рабочий стол"), QStringLiteral("Навигация"),
         QStringLiteral("navigate"), QStringLiteral("0")},
        {QStringLiteral("page.system"), QStringLiteral("System"),
         QStringLiteral("System status and diagnostics"),
         QStringLiteral("system status monitor hardware диагностика"), QStringLiteral("Навигация"),
         QStringLiteral("navigate"), QStringLiteral("4")},
        {QStringLiteral("app.calculator"), QStringLiteral("Calculator"),
         QStringLiteral("Quick local math utility"),
         QStringLiteral("calculator calc math числа"), QStringLiteral("Utilities"),
         QStringLiteral("application"), QStringLiteral("calculator")},
        {QStringLiteral("page.files"), QStringLiteral("Files"),
         QStringLiteral("Browse files and folders"),
         QStringLiteral("files file manager explorer файлы"), QStringLiteral("Навигация"),
         QStringLiteral("navigate"), QStringLiteral("2")}
    };

    const auto defaults = searchCommandPalette(entries, QStringLiteral("  "), 2);
    if (!require(defaults.size() == 2 && defaults.at(0).entry.id == QStringLiteral("page.home")
        && defaults.at(1).entry.id == QStringLiteral("page.system"),
        "Empty search must preserve the pinned entry order.")) return 1;

    const auto exact = searchCommandPalette(entries, QStringLiteral("calculator"), 5);
    if (!require(exact.size() == 1 && exact.first().entry.id == QStringLiteral("app.calculator"),
        "Exact application-name search must find the launchable command.")) return 2;

    const auto multiWord = searchCommandPalette(entries, QStringLiteral("system monitor"), 5);
    if (!require(!multiWord.isEmpty() && multiWord.first().entry.id == QStringLiteral("page.system"),
        "Every query token must be considered across the entry fields.")) return 3;

    const auto fuzzy = searchCommandPalette(entries, QStringLiteral("calclator"), 5);
    if (!require(!fuzzy.isEmpty() && fuzzy.first().entry.id == QStringLiteral("app.calculator"),
        "Subsequence search must tolerate a small typing omission.")) return 4;

    const auto localized = searchCommandPalette(entries, QStringLiteral("файлы"), 5);
    if (!require(localized.size() == 1 && localized.first().entry.id == QStringLiteral("page.files"),
        "Localized aliases must be searchable.")) return 5;

    const auto missing = searchCommandPalette(entries, QStringLiteral("no-such-action"), 5);
    if (!require(missing.isEmpty(), "Unmatched queries must return no actions.")) return 6;

    const auto capped = searchCommandPalette(entries, QString(), 1);
    if (!require(capped.size() == 1, "The result limit must be respected.")) return 7;

    if (!require(searchCommandPalette(entries, QStringLiteral("home"), 0).isEmpty(),
        "A non-positive result limit must return no actions.")) return 8;

    std::cout << "Mora command deck model passed: local search, ranking, aliases and limits.\n";
    return 0;
}
