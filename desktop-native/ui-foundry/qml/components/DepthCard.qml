import QtQuick 2.15

Item {
    id: card
    property string material: "glass"
    property color tint: "#181818"
    property color edge: "#454545"
    property real elevation: 12
    property real cornerRadius: 18
    default property alias content: contentLayer.data

    Rectangle {
        anchors.fill: parent
        anchors.topMargin: card.elevation * 0.9
        anchors.leftMargin: card.elevation * 0.12
        anchors.rightMargin: -card.elevation * 0.12
        radius: card.cornerRadius + 2
        color: "#000000"
        opacity: 0.18
    }
    Rectangle {
        anchors.fill: parent
        anchors.topMargin: card.elevation * 0.48
        anchors.leftMargin: card.elevation * 0.05
        anchors.rightMargin: -card.elevation * 0.05
        radius: card.cornerRadius + 1
        color: "#000000"
        opacity: 0.22
    }
    MaterialSurface {
        anchors.fill: parent
        material: card.material
        tint: card.tint
        edge: card.edge
        radius: card.cornerRadius
        highlight: 0.15
    }
    Item {
        id: contentLayer
        anchors.fill: parent
        clip: true
    }
}
