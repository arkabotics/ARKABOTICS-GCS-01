import QtQuick
import Arkabotics.Presentation

Rectangle {
    id: strip
    required property Theme theme
    required property LiveModel model
    property bool floating: false
    property bool compact: false
    signal returnToView

    implicitWidth: line.implicitWidth + 2 * theme.lg
    implicitHeight: theme.px(52)
    color: floating ? theme.videoPlate : theme.recessed
    radius: floating ? theme.radius : 0
    Row {
        id: line
        anchors.centerIn: parent
        spacing: strip.theme.md
        StatusIndicator {
            theme: strip.theme
            anchors.verticalCenter: parent.verticalCenter
            visible: strip.model.busy
            label: strip.model.recordLabel
            ink: strip.model.recording ? strip.theme.danger : strip.theme.gold
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            color: strip.floating ? strip.theme.overlayText : strip.theme.text
            font.family: strip.theme.family
            font.pixelSize: strip.theme.px(18)
            font.weight: Font.DemiBold
            font.features: {
                "tnum": 1
            }
            text: strip.model.timerText
        }
        Text {
            visible: !strip.floating && strip.model.recordNotice !== ""
            anchors.verticalCenter: parent.verticalCenter
            font.family: strip.theme.family
            font.pixelSize: strip.theme.body
            color: strip.model.recordFailed ? strip.theme.critical : strip.theme.text
            text: strip.model.recordNotice
            width: Math.min(implicitWidth, strip.theme.px(350))
            elide: Text.ElideRight
        }
        TouchButton {
            objectName: strip.floating ? "minimalStop" : "workspaceStop"
            visible: strip.model.canStop && (!strip.floating || strip.compact)
            theme: strip.theme
            symbol: strip.theme.icons.stop
            solid: true
            label: qsTr("Stop")
            onClicked: strip.model.stopRequested()
        }
        TouchButton {
            objectName: "returnLive"
            visible: !strip.floating
            theme: strip.theme
            label: qsTr("Live View")
            symbol: strip.theme.icons.camera
            onClicked: strip.returnToView()
        }
    }
}
