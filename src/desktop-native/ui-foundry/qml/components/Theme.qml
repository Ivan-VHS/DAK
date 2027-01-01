import QtQuick 2.15

QtObject {
    readonly property color page: "#080808"
    readonly property color surface: "#111111"
    readonly property color surfaceRaised: "#202020"
    readonly property color surfaceActive: "#2A2A2A"
    readonly property color text: "#FFFFFF"
    readonly property color textSecondary: "#D8D8D8"
    readonly property color textMuted: "#A6A6A6"
    readonly property color border: "#3A3A3A"
    readonly property color accent: "#FFE600"
    readonly property color accentHover: "#FFF06A"
    readonly property color signalColor: "#FFE600"
    readonly property color warning: "#FFE600"
    readonly property real spacingUnit: 4
    readonly property real minimumHitTarget: 44
    readonly property real focusRingWidth: 2
    readonly property int radiusControl: NativeMoraTheme.controlRadiusPx
    readonly property int radiusCard: NativeMoraTheme.panelRadiusPx
    readonly property int radiusWindow: NativeMoraTheme.windowRadiusPx
    readonly property real topHighlightOpacity: NativeMoraTheme.topHighlightOpacity
    readonly property real shadowOpacity: NativeMoraTheme.shadowOpacity
}
