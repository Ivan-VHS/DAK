import QtQuick 2.15

QtObject {
    readonly property color page: "#050505"
    readonly property color surface: "#141414"
    readonly property color surfaceRaised: "#1F1F1F"
    readonly property color surfaceActive: "#2E2E2E"
    readonly property color text: "#FFFFFF"
    readonly property color textSecondary: "#D8D8D8"
    readonly property color textMuted: "#A6A6A6"
    readonly property color border: "#4A4A4A"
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
