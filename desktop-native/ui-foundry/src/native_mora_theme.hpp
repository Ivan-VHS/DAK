#pragma once

#include "mora_visual_profile.h"

#include <QColor>
#include <QObject>

class NativeMoraTheme final : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool darkMode READ darkMode WRITE setDarkMode NOTIFY themeChanged)

    Q_PROPERTY(QColor canvas READ canvas NOTIFY themeChanged)
    Q_PROPERTY(QColor page READ page NOTIFY themeChanged)
    Q_PROPERTY(QColor surface READ surface NOTIFY themeChanged)
    Q_PROPERTY(QColor elevated READ elevated NOTIFY themeChanged)
    Q_PROPERTY(QColor raised READ raised NOTIFY themeChanged)
    Q_PROPERTY(QColor text READ text NOTIFY themeChanged)
    Q_PROPERTY(QColor secondary READ secondary NOTIFY themeChanged)
    Q_PROPERTY(QColor muted READ muted NOTIFY themeChanged)
    Q_PROPERTY(QColor border READ border NOTIFY themeChanged)
    Q_PROPERTY(QColor accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QColor onAccent READ onAccent NOTIFY themeChanged)
    Q_PROPERTY(QColor accentStrong READ accentStrong NOTIFY themeChanged)
    Q_PROPERTY(QColor accentHover READ accentHover NOTIFY themeChanged)
    Q_PROPERTY(QColor selection READ selection NOTIFY themeChanged)
    Q_PROPERTY(QColor focus READ focus NOTIFY themeChanged)
    Q_PROPERTY(QColor success READ success NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(QColor danger READ danger NOTIFY themeChanged)
    Q_PROPERTY(QColor info READ info NOTIFY themeChanged)

    Q_PROPERTY(int minimumTargetPx READ minimumTargetPx CONSTANT)
    Q_PROPERTY(int topBarHeightPx READ topBarHeightPx CONSTANT)
    Q_PROPERTY(int dockHeightPx READ dockHeightPx CONSTANT)
    Q_PROPERTY(int sidebarWidthPx READ sidebarWidthPx CONSTANT)
    Q_PROPERTY(int widgetRailWidthPx READ widgetRailWidthPx CONSTANT)
    Q_PROPERTY(int panelRadiusPx READ panelRadiusPx CONSTANT)
    Q_PROPERTY(int windowRadiusPx READ windowRadiusPx CONSTANT)
    Q_PROPERTY(int controlRadiusPx READ controlRadiusPx CONSTANT)
    Q_PROPERTY(int spacingUnitPx READ spacingUnitPx CONSTANT)

    Q_PROPERTY(int motionFastMs READ motionFastMs CONSTANT)
    Q_PROPERTY(int motionStandardMs READ motionStandardMs CONSTANT)
    Q_PROPERTY(int motionSpatialMs READ motionSpatialMs CONSTANT)
    Q_PROPERTY(int reducedMotionMs READ reducedMotionMs CONSTANT)
    Q_PROPERTY(qreal topHighlightOpacity READ topHighlightOpacity CONSTANT)
    Q_PROPERTY(qreal shadowOpacity READ shadowOpacity CONSTANT)

public:
    explicit NativeMoraTheme(QObject *parent = nullptr);
    bool darkMode() const;
    void setDarkMode(bool dark);

    QColor canvas() const;
    QColor page() const;
    QColor surface() const;
    QColor elevated() const;
    QColor raised() const;
    QColor text() const;
    QColor secondary() const;
    QColor muted() const;
    QColor border() const;
    QColor accent() const;
    QColor onAccent() const;
    QColor accentStrong() const;
    QColor accentHover() const;
    QColor selection() const;
    QColor focus() const;
    QColor success() const;
    QColor warning() const;
    QColor danger() const;
    QColor info() const;

    int minimumTargetPx() const;
    int topBarHeightPx() const;
    int dockHeightPx() const;
    int sidebarWidthPx() const;
    int widgetRailWidthPx() const;
    int panelRadiusPx() const;
    int windowRadiusPx() const;
    int controlRadiusPx() const;
    int spacingUnitPx() const;

    int motionFastMs() const;
    int motionStandardMs() const;
    int motionSpatialMs() const;
    int reducedMotionMs() const;
    qreal topHighlightOpacity() const;
    qreal shadowOpacity() const;

signals:
    void themeChanged();

private:
    static QColor toColor(uint32_t rgb);
    const DakMoraVisualProfile *profile_;
};
