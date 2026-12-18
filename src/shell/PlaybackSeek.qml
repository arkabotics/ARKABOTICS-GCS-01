pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Rectangle {
    id: bar
    required property Theme theme
    required property LibraryModel library
    color: theme.videoPlate
    radius: theme.radius
    height: theme.target
    width: theme.px(398)
    Text {
        id: time
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: bar.theme.md
        text: bar.library.elapsed
        color: bar.theme.overlayText
        font.family: bar.theme.family
        font.pixelSize: bar.theme.caption
        font.features: {
            "tnum": 1
        }
    }
    Slider {
        id: seek
        objectName: "playbackSeek"
        Accessible.name: qsTr("Seek video")
        anchors.left: time.right
        anchors.leftMargin: bar.theme.sm
        anchors.right: parent.right
        anchors.rightMargin: bar.theme.sm
        height: parent.height
        from: 0
        to: Math.max(1, bar.library.duration - 1)
        live: false
        value: bar.library.position
        onPressedChanged: if (!pressed && bar.visible && bar.enabled)
            bar.library.seekRequested(Math.round(visualPosition * to))
        background: Rectangle {
            x: seek.leftPadding
            y: (seek.height - height) / 2
            width: seek.availableWidth
            height: bar.theme.xs
            radius: height / 2
            color: bar.theme.videoLine
            Rectangle {
                height: parent.height
                width: parent.width * seek.visualPosition
                radius: parent.radius
                color: bar.theme.gold
            }
        }
        handle: Rectangle {
            x: seek.leftPadding + seek.visualPosition * (seek.availableWidth - width)
            anchors.verticalCenter: parent.verticalCenter
            width: bar.theme.px(18)
            height: width
            radius: width / 2
            color: seek.pressed ? bar.theme.gold : bar.theme.overlayText
        }
    }
}
