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
            GradientStop { position: 0.0; color: theme.page }
            GradientStop { position: 0.52; color: theme.page }
            GradientStop { position: 1.0; color: theme.canvas }
        }
    }

    MaterialSurface {
        x: root.frame(0).x; y: root.frame(0).y
        width: root.frame(0).width; height: root.frame(0).height
        material: "glass"; tint: theme.surface; edge: theme.border
        highlight: theme.topHighlightOpacity; radius: theme.radiusCard
    }

    // Command rail
    MaterialSurface {
        x: root.frame(1).x; y: root.frame(1).y
        width: root.frame(1).width; height: root.frame(1).height
        material: "metal"; tint: theme.elevated; edge: theme.border; radius: 16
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
            Text { anchors.centerIn: parent; text: "D"; color: theme.onAccent; font.pixelSize: 19; font.weight: Font.Black }
        }
        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            Text { text: "DAK / UI FOUNDRY"; color: theme.text; font.pixelSize: 13; font.weight: Font.Black; font.letterSpacing: 1.5 }
            Text { text: "NATIVE SCENE STUDIO  ·  ENGINEERING WORKSPACE"; color: theme.muted; font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 1.4 }
        }
    }
    Row {
        x: root.frame(1).x + root.frame(1).width - implicitWidth - 20
        y: root.frame(1).y
        height: root.frame(1).height
        spacing: 10
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "LIVE LAYOUT"; accent: theme.accent }
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "DPI AWARE"; accent: theme.secondary }
        PrismButton {
            anchors.verticalCenter: parent.verticalCenter
            text: theme.darkMode ? "LIGHT MODE" : "DARK MODE"
            onClicked: NativeMoraTheme.darkMode = !theme.darkMode
        }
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
        material: "ceramic"; tint: theme.elevated; edge: theme.border; radius: 18
    }
    Column {
        x: root.frame(3).x + 15; y: root.frame(3).y + 17
        width: root.frame(3).width - 30
        spacing: 10
        Text { text: "WORKSPACE"; color: theme.muted; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 1.8 }
        Repeater {
            model: ["Scene graph", "Materials", "Geometry", "Motion", "Typography", "Assets"]
            delegate: Rectangle {
                width: root.frame(3).width - 30; height: 43; radius: 10
                color: index === 0 ? theme.selection : theme.surface
                border.width: 1; border.color: index === 0 ? theme.accent : theme.border
                Row {
                    anchors.fill: parent; anchors.leftMargin: 11; spacing: 10
                    Rectangle {
                        width: 6; height: 6; radius: 3
                        anchors.verticalCenter: parent.verticalCenter
                        color: index === 0 ? theme.accent : theme.muted
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData
                        color: index === 0 ? theme.accentStrong : theme.secondary
                        font.pixelSize: 11
                        font.weight: index === 0 ? Font.DemiBold : Font.Normal
                    }
                }
            }
        }
        Item { width: 1; height: 12 }
        Text { text: "RENDER TARGET"; color: theme.muted; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 1.8 }
        ScenePill { text: "3840 × 2160"; accent: theme.text }
        ScenePill { text: "SCALE 150%"; accent: theme.accent }
        Text { text: "SAFE AREA  /  24 PX"; color: theme.muted; font.pixelSize: 8; font.letterSpacing: 1.0 }
    }

    // Design canvas
    MaterialSurface {
        x: root.frame(4).x; y: root.frame(4).y
        width: root.frame(4).width; height: root.frame(4).height
        material: "ink"; tint: theme.page; edge: theme.border; radius: theme.radiusCard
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
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "256 NODE BUDGET"; accent: theme.secondary }
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "QT QUICK / HOST"; accent: theme.accent }
    }

    Item {
        x: root.frame(7).x; y: root.frame(7).y
        width: root.frame(7).width; height: root.frame(7).height
        clip: true

        Rectangle {
            anchors.fill: parent; anchors.margins: 1
            radius: 16; color: theme.canvas
            border.width: 1; border.color: theme.border
        }
        Canvas {
            anchors.fill: parent
            opacity: 0.22
            onPaint: {
                var context = getContext("2d")
                context.clearRect(0, 0, width, height)
                context.strokeStyle = theme.border.toString()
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
            Text { text: "A surface is"; color: theme.text; font.pixelSize: 15; font.weight: Font.Medium }
            Text { text: "more than a rectangle."; color: theme.text; font.pixelSize: 34; font.weight: Font.Black; font.letterSpacing: -1.4 }
            Text {
                width: 420
                text: "Depth, fold, grain and light are independent, reusable material properties. The scene remains responsive instead of collapsing into a static concept image."
                wrapMode: Text.WordWrap; color: theme.secondary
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
            tint: theme.elevated; edge: theme.muted; cornerRadius: 18
            Column {
                anchors.fill: parent; anchors.margins: 17; spacing: 8
                Text { text: "LAYER  /  04"; color: theme.accent; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 1.7 }
                Text { text: root.selectedMaterial; color: theme.text; font.pixelSize: 13; font.weight: Font.DemiBold }
                Text { text: "EDGE 22 PX   ·   HIGHLIGHT 14%"; color: theme.muted; font.pixelSize: 8; font.letterSpacing: 1.0 }
                Item { width: 1; height: 5 }
                Rectangle { width: parent.width; height: 1; color: theme.border }
                Row {
                    spacing: 7
                    ScenePill { text: "EDGE LIGHT"; accent: theme.accent }
                    ScenePill { text: "LAYERED"; accent: theme.secondary }
                }
            }
        }

        DepthCard {
            x: Math.max(0, parent.width - 340); y: 246
            width: 282; height: 184; elevation: 18
            material: "ceramic"; tint: theme.surface; edge: theme.border; cornerRadius: 18
            Column {
                anchors.fill: parent; anchors.margins: 18; spacing: 9
                Text { text: "KINETIC SYSTEM"; color: theme.accent; font.pixelSize: 9; font.weight: Font.Bold; font.letterSpacing: 1.8 }
                Text { text: "Motion with weight"; color: theme.text; font.pixelSize: 18; font.weight: Font.DemiBold }
                Text { text: "Spring / response curve"; color: theme.muted; font.pixelSize: 10 }
                Canvas {
                    width: parent.width; height: 66
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)
                        ctx.beginPath(); ctx.moveTo(0, height - 8)
                        ctx.bezierCurveTo(width * 0.16, height - 8, width * 0.17, 4, width * 0.34, 12)
                        ctx.bezierCurveTo(width * 0.48, 19, width * 0.52, height - 4, width * 0.68, height - 9)
                        ctx.bezierCurveTo(width * 0.82, height - 14, width * 0.85, height - 8, width, height - 8)
                        ctx.strokeStyle = theme.accentStrong.toString(); ctx.lineWidth = 2; ctx.stroke()
                        ctx.beginPath(); ctx.moveTo(0, height - 7); ctx.lineTo(width, height - 7)
                        ctx.strokeStyle = theme.border.toString(); ctx.lineWidth = 1; ctx.stroke()
                    }
                }
            }
        }
        Row {
            x: 38; y: parent.height - 44; spacing: 10
            ScenePill { text: "X  24 PX"; accent: theme.muted }
            ScenePill { text: "Y  24 PX"; accent: theme.muted }
            ScenePill { text: "PIXEL GRID / LOCKED"; accent: theme.accent }
        }
    }

    // Inspector
    MaterialSurface {
        x: root.frame(5).x; y: root.frame(5).y
        width: root.frame(5).width; height: root.frame(5).height
        material: "ceramic"; tint: theme.elevated; edge: theme.border; radius: 18
    }
    Column {
        x: root.frame(5).x + 15; y: root.frame(5).y + 18
        width: root.frame(5).width - 30
        spacing: 13
        Text { text: "INSPECTOR"; color: theme.text; font.pixelSize: 11; font.weight: Font.Bold; font.letterSpacing: 1.8 }
        Text { text: "ACTIVE LAYER"; color: theme.muted; font.pixelSize: 8; font.weight: Font.Bold; font.letterSpacing: 1.5 }
        DepthCard {
            width: parent.width; height: 93; elevation: 7
            material: "glass"; tint: theme.elevated; edge: theme.border; cornerRadius: 13
            Row {
                anchors.fill: parent; anchors.margins: 12; spacing: 10
                Rectangle {
                    width: 42; height: 42; radius: 12
                    anchors.verticalCenter: parent.verticalCenter
                    color: theme.accent
                    Text { anchors.centerIn: parent; text: "04"; color: theme.onAccent; font.pixelSize: 13; font.weight: Font.Black }
                }
                Column {
                    anchors.verticalCenter: parent.verticalCenter; spacing: 4
                    Text { text: "Surface / Glass"; color: theme.text; font.pixelSize: 11; font.weight: Font.DemiBold }
                    Text { text: "Material node"; color: theme.muted; font.pixelSize: 9 }
                }
            }
        }
        Text { text: "MATERIAL PRESET"; color: theme.muted; font.pixelSize: 8; font.weight: Font.Bold; font.letterSpacing: 1.5 }
        Repeater {
            model: ["GLASS / GRAPHITE", "CERAMIC / MATTE", "PAPER / WARM CHALK", "METAL / BRUSHED"]
            delegate: Rectangle {
                width: parent.width; height: 38; radius: 9
                color: root.selectedMaterial === modelData ? theme.selection : theme.surface
                border.width: 1; border.color: root.selectedMaterial === modelData ? theme.accent : theme.border
                Row {
                    anchors.fill: parent; anchors.leftMargin: 10; spacing: 8
                    Rectangle {
                        width: 10; height: 10; radius: 5; anchors.verticalCenter: parent.verticalCenter
                        color: index === 2 ? theme.surface : index === 3 ? theme.muted : index === 1 ? theme.raised : theme.elevated
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData
                        color: root.selectedMaterial === modelData ? theme.accentStrong : theme.secondary
                        font.pixelSize: 8; font.weight: Font.DemiBold; font.letterSpacing: 0.7
                    }
                }
                TapHandler { onTapped: root.selectedMaterial = modelData }
            }
        }
        Text { text: "DEPTH / ELEVATION"; color: theme.muted; font.pixelSize: 8; font.weight: Font.Bold; font.letterSpacing: 1.5 }
        Row {
            width: parent.width
            Text { text: "16 px"; color: theme.text; font.pixelSize: 12; font.weight: Font.DemiBold }
            Item { width: Math.max(0, parent.width - 60); height: 1 }
            Text { text: "01 / 32"; color: theme.muted; font.pixelSize: 9 }
        }
        Rectangle {
            width: parent.width; height: 4; radius: 2; color: theme.border
            Rectangle { width: parent.width * 0.5; height: parent.height; radius: 2; color: theme.accent }
        }
        Text { text: "GEOMETRY"; color: theme.muted; font.pixelSize: 8; font.weight: Font.Bold; font.letterSpacing: 1.5 }
        Grid {
            width: parent.width; columns: 2; spacing: 7
            Repeater {
                model: ["RADIUS   18", "BORDER   01", "BLUR     22", "GRAIN    04"]
                delegate: Rectangle {
                    width: (parent.width - 7) / 2; height: 37; radius: 8
                    color: theme.page; border.width: 1; border.color: theme.raised
                    Text { anchors.centerIn: parent; text: modelData; color: theme.muted; font.pixelSize: 8; font.family: "monospace" }
                }
            }
        }
        ScenePill { text: "CONTRAST / TARGET"; accent: theme.accent }
        Text { text: "Layout from C11 core"; color: theme.muted; font.pixelSize: 9 }
    }

    // Status rail
    MaterialSurface {
        x: root.frame(8).x; y: root.frame(8).y
        width: root.frame(8).width; height: root.frame(8).height
        material: "metal"; tint: theme.surface; edge: theme.border; radius: 10
    }
    Row {
        x: root.frame(8).x + 13; y: root.frame(8).y
        height: root.frame(8).height; spacing: 12
        ScenePill { anchors.verticalCenter: parent.verticalCenter; text: "READY"; accent: theme.success }
        Text { anchors.verticalCenter: parent.verticalCenter; text: "DAK UI Foundry · host scene renderer"; color: theme.muted; font.pixelSize: 9 }
    }
    Text {
        x: root.frame(8).x + root.frame(8).width - width - 14
        y: root.frame(8).y; height: root.frame(8).height
        verticalAlignment: Text.AlignVCenter
        text: "C11 GEOMETRY  /  QML MATERIALS  /  QT QUICK"
        color: theme.muted; font.pixelSize: 8; font.letterSpacing: 0.9
    }
}
