import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: button
    required property Theme theme
    required property bool stopping
    required property bool finishing
    implicitWidth: theme.px(82)
    implicitHeight: implicitWidth
    text: stopping ? qsTr("Stop recording") : finishing ? qsTr("Finishing recording") : qsTr("Record video")
    Accessible.name: text
    opacity: enabled || finishing ? 1 : 0.5
    background: Rectangle {
        radius: width / 2
        color: button.theme.videoPlate
        border.color: button.visualFocus ? button.theme.gold : button.theme.overlayText
        border.width: button.theme.xs
        Rectangle {
            anchors.centerIn: parent
            width: button.theme.px(button.stopping ? 30 : 64)
            height: width
            radius: button.stopping ? button.theme.xs : width / 2
            color: button.finishing ? button.theme.secondary : button.theme.danger
            scale: button.down ? 0.90 : 1
        }
    }
}
