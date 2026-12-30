import QtQuick 2.15

QtObject {
    // Every token is read from the native C11 MORA profile through the Qt bridge.
    readonly property bool darkMode: NativeMoraTheme.darkMode
    readonly property color canvas: NativeMoraTheme.canvas
    readonly property color page: NativeMoraTheme.page
    readonly property color surface: NativeMoraTheme.surface
    readonly property color elevated: NativeMoraTheme.elevated
    readonly property color raised: NativeMoraTheme.raised
    readonly property color text: NativeMoraTheme.text
    readonly property color secondary: NativeMoraTheme.secondary
    readonly property color muted: NativeMoraTheme.muted
    readonly property color border: NativeMoraTheme.border
    readonly property color accent: NativeMoraTheme.accent
    readonly property color onAccent: NativeMoraTheme.onAccent
    readonly property color accentStrong: NativeMoraTheme.accentStrong
    readonly property color accentHover: NativeMoraTheme.accentHover
    readonly property color selection: NativeMoraTheme.selection
    readonly property color focus: NativeMoraTheme.focus
    readonly property color success: NativeMoraTheme.success
    readonly property color warning: NativeMoraTheme.warning
    readonly property color danger: NativeMoraTheme.danger
    readonly property color info: NativeMoraTheme.info

    readonly property int spacingUnit: NativeMoraTheme.spacingUnitPx
    readonly property int minimumHitTarget: NativeMoraTheme.minimumTargetPx
    readonly property real focusRingWidth: 2
    readonly property int radiusControl: NativeMoraTheme.controlRadiusPx
    readonly property int radiusCard: NativeMoraTheme.panelRadiusPx
    readonly property int radiusWindow: NativeMoraTheme.windowRadiusPx
    readonly property real topHighlightOpacity: NativeMoraTheme.topHighlightOpacity
    readonly property real shadowOpacity: NativeMoraTheme.shadowOpacity
}
