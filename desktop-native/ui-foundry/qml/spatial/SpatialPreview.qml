import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Window 2.15
import QtQuick3D
import QtQuick3D.Helpers

Window {
    id: root
    width: 1280
    height: 820
    minimumWidth: 960
    minimumHeight: 640
    visible: true
    color: "#070809"
    title: "DAK Spatial Material Lab"

    property color activeColor: "#C5A059"
    property real activeMetalness: 0.94
    property real activeRoughness: roughnessControl.value

    Rectangle {
        anchors.fill: parent
        color: "#090A0C"
    }

    Rectangle {
        id: inspector
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 312
        color: "#111315"
        border.color: "#303438"
        border.width: 1

        Column {
            anchors.fill: parent
            anchors.margins: 26
            spacing: 22

            Column {
                spacing: 5
                Text {
                    text: "DAK / UI FOUNDRY"
                    color: "#F2F2F2"
                    font.pixelSize: 18
                    font.weight: Font.Black
                    font.letterSpacing: 1.1
                }
                Text {
                    text: "SPATIAL MATERIAL LAB  ·  PREVIEW"
                    color: "#A4A7AA"
                    font.pixelSize: 9
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1.2
                }
            }

            Rectangle { width: parent.width; height: 1; color: "#303438" }

            Column {
                width: parent.width
                spacing: 12
                Text { text: "SURFACE PRESET"; color: "#E6E6E6"; font.pixelSize: 11; font.weight: Font.Bold }
                Row {
                    spacing: 8
                    Button {
                        text: "Sovereign Gold"
                        onClicked: {
                            root.activeColor = "#C5A059";
                            root.activeMetalness = 0.94;
                            roughnessControl.value = 0.24;
                        }
                        contentItem: Text { text: parent.text; color: "#111111"; font.pixelSize: 11; font.weight: Font.Bold; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        background: Rectangle { radius: 7; color: "#C5A059" }
                    }
                    Button {
                        text: "Graphite"
                        onClicked: {
                            root.activeColor = "#24282C";
                            root.activeMetalness = 0.08;
                            roughnessControl.value = 0.72;
                        }
                        contentItem: Text { text: parent.text; color: "#F2F2F2"; font.pixelSize: 11; font.weight: Font.DemiBold; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        background: Rectangle { radius: 7; color: "#292D31"; border.color: "#4B5156"; border.width: 1 }
                    }
                }
            }

            Column {
                width: parent.width
                spacing: 9
                Row {
                    width: parent.width
                    Text { text: "ROUGHNESS"; color: "#E6E6E6"; font.pixelSize: 11; font.weight: Font.Bold }
                    Item { width: 1; height: 1 }
                    Text { text: root.activeRoughness.toFixed(2); color: "#C5A059"; font.pixelSize: 11; font.family: "monospace" }
                }
                Slider {
                    id: roughnessControl
                    width: parent.width
                    from: 0.08
                    to: 0.9
                    value: 0.24
                }
                Text {
                    width: parent.width
                    text: "Live material response. The viewport uses a real 3D scene, directional lighting, shadow mapping and a generated HDR light probe."
                    color: "#A4A7AA"
                    font.pixelSize: 10
                    wrapMode: Text.WordWrap
                    lineHeight: 1.3
                }
            }

            Rectangle { width: parent.width; height: 1; color: "#303438" }

            Column {
                spacing: 7
                Text { text: "RENDER PATH"; color: "#E6E6E6"; font.pixelSize: 11; font.weight: Font.Bold }
                Text { text: "Qt Quick 3D · PrincipledMaterial"; color: "#B7BDC2"; font.pixelSize: 10 }
                Text { text: "Metal / roughness PBR"; color: "#B7BDC2"; font.pixelSize: 10 }
                Text { text: "Directional key + HDR environment"; color: "#B7BDC2"; font.pixelSize: 10 }
                Text { text: "Real-time shadow mapping"; color: "#B7BDC2"; font.pixelSize: 10 }
            }

            Item { width: 1; height: 1 }

            Text {
                width: parent.width
                text: "This is an optional visual lab. It does not replace the main UI Foundry host or claim to be the Reaper Vulkan adapter."
                color: "#858B90"
                font.pixelSize: 9
                wrapMode: Text.WordWrap
            }
        }
    }

    View3D {
        id: view
        camera: camera
        anchors.left: inspector.right
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.SkyBox
            lightProbe: Texture {
                textureData: ProceduralSkyTextureData {
                    skyTopColor: "#26364B"
                    skyHorizonColor: "#8C8A83"
                    skyEnergy: 0.65
                    groundHorizonColor: "#343638"
                    groundBottomColor: "#090A0C"
                    groundEnergy: 0.28
                    sunColor: "#FFE0A5"
                    sunEnergy: 1.9
                    sunLatitude: 32
                    sunLongitude: -35
                    textureQuality: ProceduralSkyTextureData.SkyTextureQualityMedium
                }
            }
        }

        PerspectiveCamera {
            id: camera
            position: Qt.vector3d(0, 125, 560)
            eulerRotation.x: -11
            clipNear: 1
            clipFar: 3000
        }

        DirectionalLight {
            eulerRotation: Qt.vector3d(-35, -28, 0)
            color: "#FFF1D8"
            brightness: 1.45
            castsShadow: true
            shadowMapQuality: Light.ShadowMapQualityHigh
            shadowBias: 0.015
            shadowFactor: 65
        }

        PointLight {
            position: Qt.vector3d(-210, 140, 120)
            color: "#9FB8D8"
            brightness: 0.55
        }

        Model {
            source: "#Rectangle"
            y: -96
            eulerRotation.x: -90
            scale: Qt.vector3d(6.8, 5.5, 1)
            materials: PrincipledMaterial {
                baseColor: "#121518"
                metalness: 0.12
                roughness: 0.86
            }
        }

        Model {
            id: buttonBody
            source: "#Cube"
            position: Qt.vector3d(0, -40, 0)
            scale: Qt.vector3d(2.45, 0.34, 1.65)
            materials: PrincipledMaterial {
                baseColor: "#1A1E22"
                metalness: 0.18
                roughness: 0.72
                clearcoatAmount: 0.22
                clearcoatRoughnessAmount: 0.3
            }
        }

        Model {
            id: goldPlate
            source: "#Cube"
            position: Qt.vector3d(0, -16, 0)
            scale: Qt.vector3d(2.28, 0.12, 1.48)
            materials: PrincipledMaterial {
                baseColor: root.activeColor
                metalness: root.activeMetalness
                roughness: root.activeRoughness
                clearcoatAmount: 0.18
                clearcoatRoughnessAmount: 0.22
            }

            SequentialAnimation on eulerRotation.y {
                loops: Animation.Infinite
                NumberAnimation { from: -9; to: 9; duration: 5200; easing.type: Easing.InOutSine }
                NumberAnimation { from: 9; to: -9; duration: 5200; easing.type: Easing.InOutSine }
            }
        }

        Model {
            source: "#Cylinder"
            position: Qt.vector3d(-86, 7, 8)
            scale: Qt.vector3d(0.18, 0.11, 0.18)
            materials: PrincipledMaterial {
                baseColor: "#B98D45"
                metalness: 0.9
                roughness: 0.28
            }
        }

        Model {
            source: "#Cylinder"
            position: Qt.vector3d(86, 7, 8)
            scale: Qt.vector3d(0.18, 0.11, 0.18)
            materials: PrincipledMaterial {
                baseColor: "#B98D45"
                metalness: 0.9
                roughness: 0.28
            }
        }

        Model {
            source: "#Sphere"
            position: Qt.vector3d(150, -8, -65)
            scale: Qt.vector3d(0.62, 0.62, 0.62)
            materials: PrincipledMaterial {
                baseColor: "#D7D9DB"
                metalness: 0.08
                roughness: 0.42
            }
        }
    }

    Rectangle {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 22
        width: 146
        height: 30
        radius: 7
        color: "#1B1D20"
        opacity: 0.88
        border.width: 1
        border.color: "#5E6368"
        z: 10
        Row {
            anchors.centerIn: parent
            spacing: 7
            Rectangle { width: 6; height: 6; radius: 3; color: "#A7D7A8"; anchors.verticalCenter: parent.verticalCenter }
            Text { text: "3D SCENE LIVE"; color: "#E7E9EA"; font.pixelSize: 9; font.weight: Font.Bold; anchors.verticalCenter: parent.verticalCenter }
        }
    }
}
