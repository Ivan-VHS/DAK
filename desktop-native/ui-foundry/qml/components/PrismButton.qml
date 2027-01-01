import QtQuick 2.15
import QtQuick.Controls 2.15

FocusScope {
    id: control
    property string text: "Action"
    property bool primary: false
    signal clicked()

    implicitWidth: label.implicitWidth + 34
    implicitHeight: 42
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: text

    Rectangle {
        anchors.fill: parent
        radius: 11
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? "#F7FF00"
                      : control.primary ? "#FFE600" : "#4A4A4A"
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: control.primary ? "#FFF07A"
                      : (hover.hovered ? "#2B2B2B" : "#202020")
            }
            GradientStop { position: 1.0; color: control.primary ? "#E6B900" : "#121212" }
        }
        opacity: control.enabled ? 1.0 : 0.42
    }
    Text {
        id: label
        anchors.centerIn: parent
        text: control.text
        color: control.primary ? "#111111" : "#F2F2F2"
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }
    HoverHandler { id: hover; enabled: control.enabled }
    TapHandler {
        enabled: control.enabled
        onTapped: control.clicked()
    }
    Keys.onReturnPressed: if (control.enabled) control.clicked()
    Keys.onSpacePressed: if (control.enabled) control.clicked()
}
