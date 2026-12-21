"""Native QML reference scene used by the Mora desktop smoke tests."""
QML_SOURCE = r"""
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root
    width: 720
    height: 480
    visible: false
    title: "Mora — DuckOS"

    Rectangle {
        anchors.fill: parent
        color: "#10142A"

        Column {
            anchors.centerIn: parent
            spacing: 16

            Label {
                text: "MORA"
                color: "#F5F4FF"
                font.pixelSize: 28
                font.bold: true
            }

            Label {
                text: "Native Qt Quick scene"
                color: "#A8ADC8"
            }

            Button {
                text: "Ready"
                onClicked: root.title = "Mora — Ready"
            }
        }
    }
}
"""
