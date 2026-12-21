import QtQuick 2.15
import QtQuick.Window 2.15
import DAK.UIFoundry.Native 1.0
import "components"

Window {
    id: root
    width: 1540
    height: 960
    minimumWidth: 960
    minimumHeight: 640
    visible: true
    color: theme.page
    title: "DAK UI Foundry · Native Scene Studio"

    property var frames: []
    property string selectedMaterial: "GLASS / GRAPHITE"

    Theme { id: theme }
    LayoutEngine {
        id: layoutEngine
        onLastErrorChanged: if (lastError.length > 0) console.warn("UI Foundry:", lastError)
    }

    // Flat pre-order scene: every child references an earlier parent.
    property var layoutSpec: [
        { parent: -1, flow: "column", paddingTop: 10, paddingRight: 10, paddingBottom: 10, paddingLeft: 10, gap: 12 },
        { parent: 0, flow: "row", height: 64 },
        { parent: 0, flow: "row", grow: 1, gap: 14 },
        { parent: 2, flow: "column", width: 216, gap: 11, paddingTop: 14, paddingRight: 12, paddingBottom: 14, paddingLeft: 12 },
        { parent: 2, flow: "column", grow: 1, gap: 12 },
        { parent: 2, flow: "column", width: 258, gap: 12, paddingTop: 14, paddingRight: 12, paddingBottom: 14, paddingLeft: 12 },
        { parent: 4, flow: "row", height: 74 },
        { parent: 4, flow: "stack", grow: 1 },
        { parent: 0, flow: "row", height: 34 }
    ]

    function frame(index) {
        if (index >= 0 && index < frames.length) return frames[index]
        return { x: 24, y: 24, width: Math.max(0, width - 48), height: Math.max(0, height - 48) }
    }

    function rebuildLayout() {
        frames = layoutEngine.solve(layoutSpec, width, height,
                                    Math.max(1, Screen.devicePixelRatio),
                                    { left: 24, top: 24, right: 24, bottom: 24 })
    }

    onWidthChanged: Qt.callLater(rebuildLayout)
    onHeightChanged: Qt.callLater(rebuildLayout)
    Component.onCompleted: Qt.callLater(rebuildLayout)

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#101010" }
            GradientStop { position: 0.52; color: theme.page }
            GradientStop { position: 1.0; color: "#050505" }
        }
    }

    MaterialSurface {
        x: root.frame(0).x; y: root.frame(0).y
        width: root.frame(0).width; height: root.frame(0).height
        material: "glass"; tint: "#191919"; edge: "#555555"
        highlight: 0.22; radius: 24
    }

    // Command rail
    MaterialSurface {
        x: root.frame(1).x; y: root.frame(1).y
        width: root.frame(1).width; height: root.frame(1).height
        material: "metal"; tint: "#242424"; edge: "#515151"; radius: 16
    }
    Row {
        x: root.frame(1).x + 22
        y: root.frame(1).y
        height: root.frame(1).height
        spacing: 13
        Rectangle {
            width: 31; height: 31; radius: 10
            anchors.verticalCenter: parent.verticalCenter
            color: theme.accent
            Text { anchors.centerIn: parent; text: "D"; color: "#090909"; font.pixelSize: 19; font.weight: Font.Black }
        }
        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            Text { text: "DAK / UI FOUNDRY"; color: theme.text; font.pixelSize: 13; font.weight: Font.Black; font.letterSpacing: 1.5 }
            Text { text: "NATIVE SCENE STUDIO  ·  ENGINEERING WORKSPACE"; color: "#9C9C9C"; font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 1.4 }
        }
    }
    Row {
        x: root.frame(1).x + root.frame(1).width - implicitWidth - 20
        y: root.frame(1).y
        height: root.frame(1).height
        spacing: 10
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "LIVE LAYOUT"; accent: theme.accent }
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "DPI AWARE"; accent: "#D4D4D4" }
        PrismButton {
            anchors.verticalCenter: parent.verticalCenter
            text: "Reflow layout"
            primary: true
            onClicked: root.rebuildLayout()
        }
    }

    // Tool rail
    MaterialSurface {
        x: root.frame(3).x; y: root.frame(3).y
        width: root.frame(3).width; height: root.frame(3).height
        material: "ceramic"; tint: "#1C1C1C"; edge: "#414141"; radius: 18
    }
    Column {
        x: root.frame(3).x + 15; y: root.frame(3).y + 17
        width: root.frame(3).width - 30
        spacing: 10
        Text { text: "WORKSPACE"; color: "#888888"; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 1.8 }
        Repeater {
            model: ["Scene graph", "Materials", "Geometry", "Motion", "Typography", "Assets"]
            delegate: Rectangle {
                width: root.frame(3).width - 30; height: 43; radius: 10
                color: index === 0 ? "#302B0A" : "#171717"
                border.width: 1; border.color: index === 0 ? "#8E7D00" : "#343434"
                Row {
                    anchors.fill: parent; anchors.leftMargin: 11; spacing: 10
                    Rectangle {
                        width: 6; height: 6; radius: 3
                        anchors.verticalCenter: parent.verticalCenter
                        color: index === 0 ? theme.accent : "#737373"
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData
                        color: index === 0 ? "#FFF7B8" : "#C5C5C5"
                        font.pixelSize: 11
                        font.weight: index === 0 ? Font.DemiBold : Font.Normal
                    }
                }
            }
        }
        Item { width: 1; height: 12 }
        Text { text: "RENDER TARGET"; color: "#888888"; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 1.8 }
        ScenePill { text: "3840 × 2160"; accent: "#EAEAEA" }
        ScenePill { text: "SCALE 150%"; accent: theme.accent }
        Text { text: "SAFE AREA  /  24 PX"; color: "#777777"; font.pixelSize: 8; font.letterSpacing: 1.0 }
    }

    // Design canvas
    MaterialSurface {
        x: root.frame(4).x; y: root.frame(4).y
        width: root.frame(4).width; height: root.frame(4).height
        material: "ink"; tint: "#111111"; edge: "#3A3A3A"; radius: 18
    }
    Row {
        x: root.frame(6).x + 20; y: root.frame(6).y
        width: root.frame(6).width - 40; height: root.frame(6).height
        spacing: 10
        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            Text { text: "MATERIAL STUDY / 04"; color: theme.accent; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 2.0 }
            Text { text: "Layered surfaces, tuned by geometry"; color: theme.text; font.pixelSize: 18; font.weight: Font.DemiBold }
        }
        Item { width: Math.max(0, parent.width - 420); height: 1 }
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "256 NODE BUDGET"; accent: "#D8D8D8" }
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "QT QUICK / HOST"; accent: theme.accent }
    }

    Item {
        x: root.frame(7).x; y: root.frame(7).y
        width: root.frame(7).width; height: root.frame(7).height
        clip: true

        Rectangle {
            anchors.fill: parent; anchors.margins: 1
            radius: 16; color: "#0A0A0A"
            border.width: 1; border.color: "#262626"
        }
        Canvas {
            anchors.fill: parent
            opacity: 0.22
            onPaint: {
                var context = getContext("2d")
                context.clearRect(0, 0, width, height)
                context.strokeStyle = "#5D5D5D"
                context.lineWidth = 1
                var step = 32
                for (var x = 0; x < width; x += step) {
                    context.beginPath(); context.moveTo(x, 0); context.lineTo(x, height); context.stroke()
                }
                for (var y = 0; y < height; y += step) {
                    context.beginPath(); context.moveTo(0, y); context.lineTo(width, y); context.stroke()
                }
            }
        }

        FoldSurface {
            x: 34; y: 26
            width: Math.min(parent.width * 0.66, 650)
            height: Math.min(parent.height - 52, 510)
            caption: "FLEXIBLE MATERIAL / 07"
        }
        Column {
            x: 62; y: 58
            width: Math.min(parent.width * 0.58, 555)
            spacing: 14
            Text { text: "A surface is"; color: "#1A1A1A"; font.pixelSize: 15; font.weight: Font.Medium }
            Text { text: "more than a rectangle."; color: "#111111"; font.pixelSize: 34; font.weight: Font.Black; font.letterSpacing: -1.4 }
            Text {
                width: 420
                text: "Depth, fold, grain and light are independent, reusable material properties. The scene remains responsive instead of collapsing into a static concept image."
                wrapMode: Text.WordWrap; color: "#555044"
                font.pixelSize: 12; lineHeight: 1.35
            }
            Row {
                spacing: 9
                PrismButton { text: "Inspect surface"; primary: true; onClicked: root.selectedMaterial = "PAPER / WARM CHALK" }
                PrismButton { text: "Compare"; onClicked: root.selectedMaterial = "METAL / BRUSHED" }
            }
        }

        DepthCard {
            x: Math.max(0, parent.width - 310); y: 48
            width: 254; height: 170; elevation: 16
            material: root.selectedMaterial === "PAPER / WARM CHALK" ? "paper"
                      : root.selectedMaterial === "CERAMIC / MATTE" ? "ceramic"
                      : root.selectedMaterial === "METAL / BRUSHED" ? "metal" : "glass"
            tint: "#242424"; edge: "#6B6B6B"; cornerRadius: 18
            Column {
                anchors.fill: parent; anchors.margins: 17; spacing: 8
                Text { text: "LAYER  /  04"; color: theme.accent; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 1.7 }
                Text { text: root.selectedMaterial; color: theme.text; font.pixelSize: 13; font.weight: Font.DemiBold }
                Text { text: "EDGE 22 PX   ·   HIGHLIGHT 15%"; color: "#AFAFAF"; font.pixelSize: 8; font.letterSpacing: 1.0 }
                Item { width: 1; height: 5 }
                Rectangle { width: parent.width; height: 1; color: "#515151" }
                Row {
                    spacing: 7
                    ScenePill { text: "EDGE LIGHT"; accent: theme.accent }
                    ScenePill { text: "LAYERED"; accent: "#D7D7D7" }
                }
            }
        }

        DepthCard {
            x: Math.max(0, parent.width - 340); y: 246
            width: 282; height: 184; elevation: 18
            material: "ceramic"; tint: "#1D1D1D"; edge: "#474747"; cornerRadius: 18
            Column {
                anchors.fill: parent; anchors.margins: 18; spacing: 9
                Text { text: "KINETIC SYSTEM"; color: theme.accent; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 1.8 }
                Text { text: "Motion with weight"; color: theme.text; font.pixelSize: 18; font.weight: Font.DemiBold }
                Text { text: "Spring / response curve"; color: "#969696"; font.pixelSize: 10 }
                Canvas {
                    width: parent.width; height: 66
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)
                        ctx.beginPath(); ctx.moveTo(0, height - 8)
                        ctx.bezierCurveTo(width * 0.16, height - 8, width * 0.17, 4, width * 0.34, 12)
                        ctx.bezierCurveTo(width * 0.48, 19, width * 0.52, height - 4, width * 0.68, height - 9)
                        ctx.bezierCurveTo(width * 0.82, height - 14, width * 0.85, height - 8, width, height - 8)
                        ctx.strokeStyle = "#FFE600"; ctx.lineWidth = 2; ctx.stroke()
                        ctx.beginPath(); ctx.moveTo(0, height - 7); ctx.lineTo(width, height - 7)
                        ctx.strokeStyle = "#4C4C4C"; ctx.lineWidth = 1; ctx.stroke()
                    }
                }
            }
        }
        Row {
            x: 38; y: parent.height - 44; spacing: 10
            ScenePill { text: "X  24 PX"; accent: "#9D9D9D" }
            ScenePill { text: "Y  24 PX"; accent: "#9D9D9D" }
            ScenePill { text: "PIXEL GRID / LOCKED"; accent: theme.accent }
        }
    }

    // Inspector
    MaterialSurface {
        x: root.frame(5).x; y: root.frame(5).y
        width: root.frame(5).width; height: root.frame(5).height
        material: "ceramic"; tint: "#1A1A1A"; edge: "#414141"; radius: 18
    }
    Column {
        x: root.frame(5).x + 15; y: root.frame(5).y + 18
        width: root.frame(5).width - 30
        spacing: 13
        Text { text: "INSPECTOR"; color: theme.text; font.pixelSize: 11; font.weight: Font.Bold; font.letterSpacing: 1.8 }
        Text { text: "ACTIVE LAYER"; color: "#888888"; font.pixelSize: 8; font.weight: Font.Bold; font.letterSpacing: 1.5 }
        DepthCard {
            width: parent.width; height: 93; elevation: 7
            material: "glass"; tint: "#252525"; edge: "#5A5A5A"; cornerRadius: 13
            Row {
                anchors.fill: parent; anchors.margins: 12; spacing: 10
                Rectangle {
                    width: 42; height: 42; radius: 12
                    anchors.verticalCenter: parent.verticalCenter
                    color: theme.accent
                    Text { anchors.centerIn: parent; text: "04"; color: "#111111"; font.pixelSize: 13; font.weight: Font.Black }
                }
                Column {
                    anchors.verticalCenter: parent.verticalCenter; spacing: 4
                    Text { text: "Surface / Glass"; color: theme.text; font.pixelSize: 11; font.weight: Font.DemiBold }
                    Text { text: "Material node"; color: "#939393"; font.pixelSize: 9 }
                }
            }
        }
        Text { text: "MATERIAL PRESET"; color: "#888888"; font.pixelSize: 8; font.weight: Font.Bold; font.letterSpacing: 1.5 }
        Repeater {
            model: ["GLASS / GRAPHITE", "CERAMIC / MATTE", "PAPER / WARM CHALK", "METAL / BRUSHED"]
            delegate: Rectangle {
                width: parent.width; height: 38; radius: 9
                color: root.selectedMaterial === modelData ? "#2E2A11" : "#151515"
                border.width: 1; border.color: root.selectedMaterial === modelData ? "#C5AD00" : "#383838"
                Row {
                    anchors.fill: parent; anchors.leftMargin: 10; spacing: 8
                    Rectangle {
                        width: 10; height: 10; radius: 5; anchors.verticalCenter: parent.verticalCenter
                        color: index === 2 ? "#E8E1D2" : index === 3 ? "#8B8B8B" : index === 1 ? "#4A4A4A" : "#9F9F9F"
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData
                        color: root.selectedMaterial === modelData ? "#FFF4A0" : "#B9B9B9"
                        font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 0.7
                    }
                }
                TapHandler { onTapped: root.selectedMaterial = modelData }
            }
        }
        Text { text: "DEPTH / ELEVATION"; color: "#888888"; font.pixelSize: 8; font.weight: Font.Bold; font.letterSpacing: 1.5 }
        Row {
            width: parent.width
            Text { text: "16 px"; color: theme.text; font.pixelSize: 12; font.weight: Font.DemiBold }
            Item { width: Math.max(0, parent.width - 60); height: 1 }
            Text { text: "01 / 32"; color: "#888888"; font.pixelSize: 9 }
        }
        Rectangle {
            width: parent.width; height: 4; radius: 2; color: "#393939"
            Rectangle { width: parent.width * 0.5; height: parent.height; radius: 2; color: theme.accent }
        }
        Text { text: "GEOMETRY"; color: "#888888"; font.pixelSize: 8; font.weight: Font.Bold; font.letterSpacing: 1.5 }
        Grid {
            width: parent.width; columns: 2; spacing: 7
            Repeater {
                model: ["RADIUS   18", "BORDER   01", "BLUR     22", "GRAIN    04"]
                delegate: Rectangle {
                    width: (parent.width - 7) / 2; height: 37; radius: 8
                    color: "#121212"; border.width: 1; border.color: "#303030"
                    Text { anchors.centerIn: parent; text: modelData; color: "#B1B1B1"; font.pixelSize: 8; font.family: "monospace" }
                }
            }
        }
        ScenePill { text: "CONTRAST / TARGET"; accent: theme.accent }
        Text { text: "Layout from C11 core"; color: "#777777"; font.pixelSize: 9 }
    }

    // Status rail
    MaterialSurface {
        x: root.frame(8).x; y: root.frame(8).y
        width: root.frame(8).width; height: root.frame(8).height
        material: "metal"; tint: "#1B1B1B"; edge: "#393939"; radius: 10
    }
    Row {
        x: root.frame(8).x + 13; y: root.frame(8).y
        height: root.frame(8).height; spacing: 12
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "READY"; accent: theme.accent }
        Text { anchors.verticalCenter: parent.verticalCenter; text: "DAK UI Foundry · host scene renderer"; color: "#A4A4A4"; font.pixelSize: 9 }
    }
    Text {
        x: root.frame(8).x + root.frame(8).width - width - 14
        y: root.frame(8).y; height: root.frame(8).height
        verticalAlignment: Text.AlignVCenter
        text: "C11 GEOMETRY  /  QML MATERIALS  /  QT QUICK"
        color: "#777777"; font.pixelSize: 8; font.letterSpacing: 0.9
    }
}
