import QtQuick 2.15

Rectangle {
    id: surface
    property string material: "glass" // glass, ceramic, paper, metal, ink
    property color tint: NativeMoraTheme.surface
    property color edge: NativeMoraTheme.border
    property real highlight: NativeMoraTheme.topHighlightOpacity
    property real grain: 0.0
    property bool innerBevel: true

    radius: NativeMoraTheme.panelRadiusPx
    color: tint
    border.width: 1
    border.color: edge
    antialiasing: true

    gradient: Gradient {
        GradientStop {
            position: 0.0
            color: surface.material === "paper" ? NativeMoraTheme.surface
                  : surface.material === "ceramic" ? NativeMoraTheme.raised
                  : surface.material === "metal" ? NativeMoraTheme.elevated
                  : surface.material === "ink" ? NativeMoraTheme.page : surface.tint
        }
        GradientStop {
            position: 0.48
            color: surface.material === "paper" ? NativeMoraTheme.elevated
                  : surface.material === "ceramic" ? NativeMoraTheme.elevated
                  : surface.material === "metal" ? NativeMoraTheme.surface
                  : surface.material === "ink" ? NativeMoraTheme.canvas : NativeMoraTheme.surface
        }
        GradientStop {
            position: 1.0
            color: surface.material === "paper" ? NativeMoraTheme.raised
                  : surface.material === "ceramic" ? NativeMoraTheme.surface
                  : surface.material === "metal" ? NativeMoraTheme.page
                  : surface.material === "ink" ? NativeMoraTheme.page : NativeMoraTheme.page
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 1
        height: 1
        radius: 1
        color: "#FFFFFF"
        opacity: surface.highlight
        visible: surface.material !== "paper"
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: Math.max(0, parent.radius - 1)
        color: "transparent"
        border.width: 1
        border.color: "#FFFFFF"
        opacity: surface.innerBevel ? 0.055 : 0.0
    }

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "transparent"
        border.width: 1
        border.color: surface.edge
        opacity: surface.grain > 0 ? Math.min(0.22, surface.grain) : 0.0
    }
}
