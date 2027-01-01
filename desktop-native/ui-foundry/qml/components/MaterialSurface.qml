import QtQuick 2.15

Rectangle {
    id: surface
    property string material: "glass" // glass, ceramic, paper, metal, ink
    property color tint: "#171717"
    property color edge: "#474747"
    property real highlight: 0.18
    property real grain: 0.0
    property bool innerBevel: true

    radius: material === "paper" ? 14 : 18
    color: tint
    border.width: 1
    border.color: edge
    antialiasing: true

    gradient: Gradient {
        GradientStop {
            position: 0.0
            color: surface.material === "paper" ? "#F4F0E6"
                  : surface.material === "ceramic" ? "#303030"
                  : surface.material === "metal" ? "#343434"
                  : surface.material === "ink" ? "#101010" : surface.tint
        }
        GradientStop {
            position: 0.48
            color: surface.material === "paper" ? "#E4DED0"
                  : surface.material === "ceramic" ? "#202020"
                  : surface.material === "metal" ? "#1D1D1D"
                  : surface.material === "ink" ? "#080808" : "#111111"
        }
        GradientStop {
            position: 1.0
            color: surface.material === "paper" ? "#CEC7B8"
                  : surface.material === "ceramic" ? "#151515"
                  : surface.material === "metal" ? "#111111"
                  : surface.material === "ink" ? "#050505" : "#0A0A0A"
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
        opacity: surface.innerBevel ? (surface.material === "paper" ? 0.32 : 0.055) : 0.0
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
