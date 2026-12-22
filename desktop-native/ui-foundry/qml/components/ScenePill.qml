import QtQuick 2.15

Rectangle {
    id: pill
    property string text: "READY"
    property color accent: NativeMoraTheme.accent
    property bool outlined: true

    implicitWidth: label.implicitWidth + 20
    implicitHeight: 28
    radius: NativeMoraTheme.controlRadiusPx
    color: pill.outlined ? "transparent" : NativeMoraTheme.selection
    border.width: 1
    border.color: pill.accent

    Text {
        id: label
        anchors.centerIn: parent
        text: pill.text
        color: pill.accent
        font.pixelSize: 9
        font.weight: Font.Bold
        font.letterSpacing: 1.1
    }
}
