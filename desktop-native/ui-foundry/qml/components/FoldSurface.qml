import QtQuick 2.15
import QtQuick.Shapes 1.15

Item {
    id: fold
    property color paper: NativeMoraTheme.surface
    property color ink: NativeMoraTheme.text
    property real corner: 46
    property real radius: NativeMoraTheme.panelRadiusPx
    property string caption: ""

    Rectangle {
        anchors.fill: parent
        radius: fold.radius
        color: fold.paper
        border.width: 1
        border.color: NativeMoraTheme.border
    }
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 1
        height: 1
        color: "#FFFFFF"
        opacity: NativeMoraTheme.topHighlightOpacity
    }
    Shape {
        anchors.fill: parent
        ShapePath {
            fillColor: NativeMoraTheme.raised
            strokeColor: NativeMoraTheme.border
            strokeWidth: 1
            startX: fold.width - fold.corner
            startY: 0
            PathLine { x: fold.width; y: 0 }
            PathLine { x: fold.width; y: fold.corner }
            PathLine { x: fold.width - fold.corner; y: 0 }
        }
        ShapePath {
            fillColor: NativeMoraTheme.elevated
            strokeColor: NativeMoraTheme.border
            strokeWidth: 1
            startX: fold.width - fold.corner
            startY: 0
            PathLine { x: fold.width; y: fold.corner }
            PathLine { x: fold.width - fold.corner; y: fold.corner }
            PathLine { x: fold.width - fold.corner; y: 0 }
        }
    }
    Text {
        visible: fold.caption.length > 0
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 22
        text: fold.caption
        color: fold.ink
        font.pixelSize: 10
        font.weight: Font.DemiBold
        font.letterSpacing: 2.2
    }
}
