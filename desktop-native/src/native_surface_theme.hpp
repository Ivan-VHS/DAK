#pragma once

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QString>

namespace dak::ui {

inline QPalette nativeSurfacePalette()
{
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#080808"));
    palette.setColor(QPalette::WindowText, QColor("#FFFFFF"));
    palette.setColor(QPalette::Base, QColor("#111111"));
    palette.setColor(QPalette::AlternateBase, QColor("#191919"));
    palette.setColor(QPalette::ToolTipBase, QColor("#191919"));
    palette.setColor(QPalette::ToolTipText, QColor("#FFFFFF"));
    palette.setColor(QPalette::Text, QColor("#FFFFFF"));
    palette.setColor(QPalette::Button, QColor("#202020"));
    palette.setColor(QPalette::ButtonText, QColor("#FFFFFF"));
    palette.setColor(QPalette::BrightText, QColor("#FFE600"));
    palette.setColor(QPalette::Highlight, QColor("#FFE600"));
    palette.setColor(QPalette::HighlightedText, QColor("#080808"));
    palette.setColor(QPalette::PlaceholderText, QColor("#A6A6A6"));
    return palette;
}

inline QString nativeSurfaceStyleSheet()
{
    return QStringLiteral(R"(
        QWidget {
            color: #FFFFFF;
            font-family: "Segoe UI", "Noto Sans", sans-serif;
            font-size: 10pt;
        }
        QMainWindow, QDialog { background: #080808; }
        QFrame, QGroupBox {
            background: #111111;
            border: 1px solid #343434;
            border-radius: 12px;
        }
        QGroupBox { margin-top: 12px; padding: 12px 10px 10px; }
        QGroupBox::title { color: #FFE600; subcontrol-origin: margin; left: 12px; padding: 0 5px; }
        QPushButton {
            min-height: 38px;
            padding: 6px 14px;
            color: #FFFFFF;
            background: #202020;
            border: 1px solid #3A3A3A;
            border-radius: 9px;
            font-weight: 600;
        }
        QPushButton:hover { background: #292929; border-color: #B8A600; }
        QPushButton:pressed { background: #3A3200; }
        QPushButton:focus, QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus {
            border: 2px solid #FFE600;
        }
        QPushButton#primaryButton, QPushButton#launchButton {
            color: #080808;
            background: #FFE600;
            border-color: #FFE600;
            font-weight: 700;
        }
        QPushButton#primaryButton:hover, QPushButton#launchButton:hover {
            background: #FFF06A;
            border-color: #FFF06A;
        }
        QLineEdit, QComboBox, QPlainTextEdit, QTextEdit {
            min-height: 34px;
            padding: 5px 9px;
            color: #FFFFFF;
            background: #151515;
            border: 1px solid #3A3A3A;
            border-radius: 8px;
            selection-background-color: #FFE600;
            selection-color: #080808;
        }
        QHeaderView::section {
            color: #E5E5E5;
            background: #202020;
            border: 0;
            border-bottom: 1px solid #3A3A3A;
            padding: 8px 10px;
            font-weight: 700;
        }
        QToolTip { color: #FFFFFF; background: #191919; border: 1px solid #FFE600; padding: 5px 7px; }
    )");
}

inline void applyNativeSurfaceTheme(QApplication &application)
{
    application.setStyle(QStringLiteral("Fusion"));
    application.setPalette(nativeSurfacePalette());
    application.setStyleSheet(nativeSurfaceStyleSheet());

    QFont font = application.font();
    font.setFamily(QStringLiteral("Segoe UI"));
    font.setPointSize(10);
    application.setFont(font);
}

} // namespace dak::ui
