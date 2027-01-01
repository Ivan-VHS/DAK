#pragma once

#include <QApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDir>
#include <QHash>
#include <QString>

namespace MoraTheme {

inline QString loadStyleSheet(const QString &packageRoot)
{
    const QString selectedTheme = qEnvironmentVariable("DAK_SHELL_THEME").trimmed().toLower();
    if (selectedTheme == QStringLiteral("sovereign-dark")
        || selectedTheme == QStringLiteral("plasma-night")
        || selectedTheme == QStringLiteral("crimson-alert")) {
        const QString themePath = QDir(packageRoot).filePath(
            QStringLiteral("design-system/dak-shell/qt/") + selectedTheme + QStringLiteral(".qss"));
        QFile themeFile(themePath);
        if (themeFile.open(QIODevice::ReadOnly)) {
            const QString themedSheet = QString::fromUtf8(themeFile.readAll());
            if (!themedSheet.isEmpty() && !themedSheet.contains(QStringLiteral("{{"))) {
                return themedSheet;
            }
        }
    }

    const QString palettePath = QDir(packageRoot).filePath(QStringLiteral("mora/theme.json"));
    const QString stylePath = QDir(packageRoot).filePath(QStringLiteral("design-system/mora/mora-native.qss"));

    QFile paletteFile(palettePath);
    QFile styleFile(stylePath);
    if (!paletteFile.open(QIODevice::ReadOnly) || !styleFile.open(QIODevice::ReadOnly)) {
        return {};
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(paletteFile.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return {};
    }

    const QJsonObject root = document.object();
    const QJsonObject palettes = root.value(QStringLiteral("palettes")).toObject();
    const QJsonObject palette = palettes.value(root.value(QStringLiteral("defaultPalette")).toString(QStringLiteral("DAK"))).toObject();
    if (palette.isEmpty()) {
        return {};
    }

    QString sheet = QString::fromUtf8(styleFile.readAll());
    const QHash<QString, QString> substitutions{
        {QStringLiteral("page"), palette.value(QStringLiteral("page")).toString()},
        {QStringLiteral("surface"), palette.value(QStringLiteral("surface")).toString()},
        {QStringLiteral("elevated"), palette.value(QStringLiteral("elevated")).toString()},
        {QStringLiteral("text"), palette.value(QStringLiteral("text")).toString()},
        {QStringLiteral("secondary"), palette.value(QStringLiteral("secondary")).toString()},
        {QStringLiteral("muted"), palette.value(QStringLiteral("muted")).toString()},
        {QStringLiteral("brand"), palette.value(QStringLiteral("brand")).toString()},
        {QStringLiteral("brandHover"), palette.value(QStringLiteral("brandHover")).toString()},
        {QStringLiteral("onBrand"), palette.value(QStringLiteral("onBrand")).toString()},
        {QStringLiteral("border"), palette.value(QStringLiteral("border")).toString()},
        {QStringLiteral("selection"), palette.value(QStringLiteral("selection")).toString()},
        {QStringLiteral("focus"), palette.value(QStringLiteral("focus")).toString()}
    };

    for (auto it = substitutions.cbegin(); it != substitutions.cend(); ++it) {
        if (it.value().isEmpty()) {
            return {};
        }
        sheet.replace(QStringLiteral("{{") + it.key() + QStringLiteral("}}"), it.value());
    }

    if (sheet.contains(QStringLiteral("{{"))) {
        return {};
    }
    return sheet;
}

inline void apply(QApplication &application, const QString &packageRoot)
{
    const QString sheet = loadStyleSheet(packageRoot);
    if (!sheet.isEmpty()) {
        application.setStyleSheet(sheet);
    }
}

} // namespace MoraTheme
