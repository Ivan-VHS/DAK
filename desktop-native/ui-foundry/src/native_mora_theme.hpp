#pragma once

#include "mora_visual_profile.h"

#include <QColor>
#include <QObject>

class NativeMoraTheme final : public QObject {
    Q_OBJECT

    Q_PROPERTY(QColor canvas READ canvas CONSTANT)
    Q_PROPERTY(QColor page READ page CONSTANT)
    Q_PROPERTY(QColor surface READ surface CONSTANT)
    Q_PROPERTY(QColor elevated READ elevated CONSTANT)
    Q_PROPERTY(QColor raised READ raised CONSTANT)
    Q_PROPERTY(QColor text READ text CONSTANT)
    Q_PROPERTY(QColor secondary READ secondary CONSTANT)
    Q_PROPERTY(QColor muted READ muted CONSTANT)
    Q_PROPERTY(QColor border READ border CONSTANT)
    Q_PROPERTY(QColor accent READ accent CONSTANT)
    Q_PROPERTY(QColor accentStrong READ accentStrong CONSTANT)
    Q_PROPERTY(QColor accentHover READ accentHover CONSTANT)
    Q_PROPERTY(QColor selection READ selection CONSTANT)
    Q_PROPERTY(QColor focus READ focus CONSTANT)
    Q_PROPERTY(QColor success READ success CONSTANT)
    Q_PROPERTY(QColor warning READ warning CONSTANT)
    Q_PROPERTY(QColor danger READ danger CONSTANT)
    Q_PROPERTY(QColor info READ info CONSTANT)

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

private:
    static QColor toColor(uint32_t rgb);
    const DakMoraVisualProfile *profile_;
};
