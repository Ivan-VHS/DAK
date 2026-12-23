import QtQuick 2.15
import QtQuick.Controls 2.15

FocusScope {
    id: control
    property string text: "Action"
    property bool primary: false
    signal clicked()

    implicitWidth: label.implicitWidth + 34
    implicitHeight: NativeMoraTheme.minimumTargetPx
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: text

    Rectangle {
        anchors.fill: parent
        radius: NativeMoraTheme.controlRadiusPx
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? NativeMoraTheme.focus
                      : control.primary ? NativeMoraTheme.accent : NativeMoraTheme.border
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: control.primary ? NativeMoraTheme.accentStrong
                      : (hover.hovered ? NativeMoraTheme.elevated : NativeMoraTheme.surface)
            }
            GradientStop {
                position: 1.0
                color: control.primary ? NativeMoraTheme.accent : NativeMoraTheme.page
            }
        }
        opacity: control.enabled ? 1.0 : 0.42
    }
    Text {
        id: label
        anchors.centerIn: parent
        text: control.text
        color: control.primary ? NativeMoraTheme.onAccent : NativeMoraTheme.text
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
