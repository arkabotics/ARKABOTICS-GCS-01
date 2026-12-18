import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Item {
    id: bar
    required property Theme theme
    required property LiveModel model
    signal menu
    signal storage
    signal setup
    implicitHeight: theme.px(52)

    AbstractButton {
        id: source
        objectName: "liveMenu"
        text: qsTr("Source and workspaces")
        Accessible.name: text
        height: bar.height
        width: brand.implicitWidth + 2 * bar.theme.lg
        onClicked: bar.menu()
        background: Rectangle {
            radius: bar.theme.radius
            color: source.down ? bar.theme.videoPressed : bar.theme.videoPlate
            border.color: source.visualFocus ? bar.theme.focus : "transparent"
            border.width: 2
        }
        contentItem: Item {
            Row {
                id: brand
                anchors.centerIn: parent
                spacing: bar.theme.md
                Glyph {
                    size: bar.theme.px(27)
                    path: bar.theme.icons.brand
                    ink: bar.theme.gold
                    solid: true
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    visible: !bar.theme.compact
                    text: "ARKABOTICS"
                    font.family: bar.theme.family
                    font.pixelSize: bar.theme.px(17)
                    font.weight: Font.Bold
                    font.letterSpacing: 1
                    color: bar.theme.overlayText
                    anchors.verticalCenter: parent.verticalCenter
                }
                Rectangle {
                    height: bar.theme.px(22)
                    width: 1
                    color: bar.theme.videoLine
                    anchors.verticalCenter: parent.verticalCenter
                }
                Rectangle {
                    width: bar.theme.px(9)
                    height: width
                    radius: width / 2
                    color: bar.model.running ? bar.theme.videoGood : bar.model.sourceFault ? bar.theme.danger : bar.theme.secondary
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: bar.model.sourceLabel + (bar.model.diagnostics.active ? "  •  DIAG" : "")
                    font.family: bar.theme.family
                    font.pixelSize: bar.theme.body
                    font.weight: Font.Medium
                    color: bar.theme.overlayText
                    anchors.verticalCenter: parent.verticalCenter
                }
                Glyph {
                    path: bar.theme.icons.down
                    ink: bar.theme.overlayText
                    size: bar.theme.px(18)
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
    }

    Rectangle {
        anchors.right: parent.right
        height: bar.height
        width: disk.width + gear.width + 1
        radius: bar.theme.radius
        color: bar.theme.videoPlate
        AbstractButton {
            id: disk
            objectName: "diskButton"
            text: qsTr("Recording storage")
            Accessible.name: text
            width: readout.implicitWidth + 2 * bar.theme.lg
            height: parent.height
            onClicked: bar.storage()
            background: Rectangle {
                radius: bar.theme.radius
                color: disk.down ? bar.theme.videoPressed : "transparent"
                border.color: disk.visualFocus ? bar.theme.focus : "transparent"
            }
            contentItem: Item {
                Row {
                    id: readout
                    anchors.centerIn: parent
                    spacing: bar.theme.sm
                    Glyph {
                        path: bar.theme.icons.storage
                        ink: bar.model.storageMessage ? bar.theme.warning : bar.theme.overlayText
                        size: bar.theme.px(21)
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: bar.model.space || qsTr("Checking…")
                        color: bar.theme.overlayText
                        font.family: bar.theme.family
                        font.pixelSize: bar.theme.body
                        font.weight: Font.Medium
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }
        }
        Rectangle {
            anchors.left: disk.right
            anchors.verticalCenter: parent.verticalCenter
            height: bar.theme.px(22)
            width: 1
            color: bar.theme.videoLine
        }
        VideoButton {
            id: gear
            anchors.right: parent.right
            objectName: "liveSettings"
            theme: bar.theme
            label: qsTr("Settings")
            symbol: bar.theme.icons.setup
            inset: true
            onClicked: bar.setup()
        }
    }
}
