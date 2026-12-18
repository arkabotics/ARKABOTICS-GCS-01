pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: tile
    required property Theme theme
    required property var entry
    required property int slot
    required property bool available
    signal play
    signal options
    color: theme.navigation
    radius: theme.radius
    border.color: theme.border

    AbstractButton {
        id: play
        objectName: "recentClip" + tile.slot
        anchors.fill: parent
        enabled: tile.available && !tile.entry.issue
        text: qsTr("Play %1").arg(tile.entry.name)
        Accessible.name: text
        onClicked: tile.play()
        background: Rectangle {
            color: play.down ? tile.theme.pressed : "transparent"
            radius: tile.theme.radius
            border.color: play.visualFocus ? tile.theme.gold : "transparent"
        }
        contentItem: Item {
            Item {
                id: preview
                anchors.fill: parent
                anchors.margins: tile.theme.xs
                anchors.bottomMargin: tile.theme.px(66)
                clip: true
                Rectangle {
                    anchors.fill: parent
                    color: tile.theme.panel
                }
                Image {
                    anchors.fill: parent
                    fillMode: Image.PreserveAspectCrop
                    cache: false
                    source: tile.entry.poster
                    opacity: play.down ? 0.65 : 1
                }
                Rectangle {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    anchors.margins: tile.theme.sm
                    visible: !tile.entry.issue
                    width: badge.implicitWidth + tile.theme.lg
                    height: tile.theme.px(28)
                    color: tile.theme.videoPlate
                    radius: tile.theme.xs
                    Row {
                        id: badge
                        anchors.centerIn: parent
                        spacing: tile.theme.sm
                        Glyph {
                            anchors.verticalCenter: parent.verticalCenter
                            path: tile.theme.icons.play
                            size: tile.theme.px(14)
                            ink: tile.theme.overlayText
                            solid: true
                        }
                        Text {
                            text: tile.entry.duration
                            font.family: tile.theme.family
                            font.pixelSize: tile.theme.caption
                            font.weight: Font.DemiBold
                            color: tile.theme.overlayText
                        }
                    }
                }
                Text {
                    anchors.centerIn: parent
                    width: parent.width - tile.theme.xl
                    text: tile.entry.issue
                    visible: text !== ""
                    color: tile.theme.titanium
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    font.family: tile.theme.family
                    font.pixelSize: tile.theme.body
                }
            }
            Column {
                anchors.left: parent.left
                anchors.leftMargin: tile.theme.md
                anchors.right: parent.right
                anchors.rightMargin: tile.theme.px(57)
                anchors.verticalCenter: tools.verticalCenter
                spacing: tile.theme.xs
                Text {
                    width: parent.width
                    text: tile.entry.date
                    color: tile.theme.text
                    elide: Text.ElideRight
                    font.family: tile.theme.family
                    font.weight: Font.DemiBold
                    font.pixelSize: tile.theme.body
                }
                Text {
                    width: parent.width
                    text: tile.entry.format + "   ·   " + tile.entry.size
                    color: tile.theme.titanium
                    elide: Text.ElideRight
                    font.family: tile.theme.family
                    font.pixelSize: tile.theme.caption
                }
            }
            Item {
                id: tools
                anchors.bottom: parent.bottom
                height: tile.theme.px(66)
            }
        }
    }
    TouchButton {
        objectName: "clipOptions" + tile.slot
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: tile.theme.sm
        theme: tile.theme
        label: qsTr("File options")
        iconOnly: true
        symbol: tile.theme.icons.more
        onClicked: tile.options()
    }
}
