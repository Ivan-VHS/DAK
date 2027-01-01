#include "mora_theme.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QByteArray>

static bool writeFile(const QString &path, const QByteArray &contents)
{
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) return false;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    return file.write(contents) == contents.size();
}

int main()
{
    QTemporaryDir temporary;
    if (!temporary.isValid()) return 1;
    const QString root = temporary.path();
    const QByteArray palette = R"({
      "schema":"mora.theme.v1",
      "defaultPalette":"DAK",
      "palettes":{"DAK":{
        "page":"#050508","surface":"#121216","elevated":"#1B1B21",
        "text":"#F0F0F5","secondary":"#A0A0B0","muted":"#A0A0B0",
        "brand":"#D4AF37","brandHover":"#E1C15D","onBrand":"#050508",
        "border":"#303039","selection":"#2A2412","focus":"#D4AF37"
      }}
    })";
    if (!writeFile(QDir(root).filePath("mora/theme.json"), palette)) return 2;
    if (!writeFile(QDir(root).filePath("design-system/mora/mora-native.qss"), "QWidget { color: {{text}}; }")) return 3;
    if (!writeFile(QDir(root).filePath("design-system/dak-shell/qt/plasma-night.qss"), "QWidget { color: #00E5FF; }")) return 4;

    qputenv("DAK_SHELL_THEME", "plasma-night");
    const QString selected = MoraTheme::loadStyleSheet(root);
    if (!selected.contains(QStringLiteral("#00E5FF"))) return 5;
    if (selected.contains(QStringLiteral("{{"))) return 6;

    qputenv("DAK_SHELL_THEME", "../../outside");
    const QString fallback = MoraTheme::loadStyleSheet(root);
    if (!fallback.contains(QStringLiteral("#F0F0F5"))) return 7;
    if (fallback.contains(QStringLiteral("{{"))) return 8;
    qunsetenv("DAK_SHELL_THEME");
    return 0;
}