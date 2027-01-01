#pragma once

#include <QColor>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QString>
#include <QWidget>

#include "application_catalog.hpp"

namespace blackline_ui {

inline QString colorHex(uint32_t color)
{
    return QStringLiteral("#%1%2%3")
        .arg((color >> 16U) & UINT32_C(0xFF), 2, 16, QLatin1Char('0'))
        .arg((color >> 8U) & UINT32_C(0xFF), 2, 16, QLatin1Char('0'))
        .arg(color & UINT32_C(0xFF), 2, 16, QLatin1Char('0'))
        .toUpper();
}

inline QLabel *makeHeading(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("pageHeading"));
    label->setWordWrap(true);
    return label;
}

inline QLabel *makeEyebrow(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("eyebrow"));
    return label;
}

inline QFrame *makePanel(const QString &title, QWidget *parent)
{
    auto *panel = new QFrame(parent);
    panel->setObjectName(QStringLiteral("blacklinePanel"));
    panel->setAttribute(Qt::WA_StyledBackground, true);
    auto *shadow = new QGraphicsDropShadowEffect(panel);
    shadow->setBlurRadius(24.0);
    shadow->setOffset(0.0, 8.0);
    shadow->setColor(QColor(0, 0, 0, 150));
    panel->setGraphicsEffect(shadow);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(10);
    if (!title.isEmpty()) {
        auto *heading = new QLabel(title, panel);
        heading->setObjectName(QStringLiteral("panelHeading"));
        layout->addWidget(heading);
    }
    return panel;
}

inline QPushButton *makeAction(const QString &text, QWidget *parent, bool primary = false)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(primary ? QStringLiteral("primaryAction") : QStringLiteral("secondaryAction"));
    button->setMinimumHeight(46);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

inline QLabel *makeValue(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("statValue"));
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setWordWrap(true);
    return label;
}

inline QString humanBytes(quint64 bytes)
{
    static const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    double value = static_cast<double>(bytes);
    int unit = 0;
    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    return QStringLiteral("%1 %2").arg(value, 0, 'f', unit == 0 ? 0 : 1).arg(QString::fromLatin1(units[unit]));
}

inline QString appDisplayState(const ApplicationInfo &app)
{
    if (!app.nativeAction.isEmpty()) return QStringLiteral("NATIVE · встроенный модуль");
    if (app.launchable) return QStringLiteral("READY · отдельный процесс");
    return QStringLiteral("NOT PORTED · только запись каталога");
}

inline QWidget *wrapInScroll(QWidget *content, QWidget *parent)
{
    auto *scroll = new QScrollArea(parent);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(content);
    return scroll;
}

} // namespace blackline_ui
