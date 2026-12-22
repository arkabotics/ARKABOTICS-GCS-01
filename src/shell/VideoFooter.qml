pragma ComponentBehavior: Bound
import QtQuick
import Arkabotics.Presentation

Item {
    id: footer
    required property Theme theme
    required property LiveModel model
    property bool fixedPreview: false
    required property bool full
    required property bool chrome
    signal hideControls
    signal toggleFull
    readonly property string warning: model.recordFailed || model.busy ? model.recordNotice : model.library.busy ? qsTr("Updating media library…") : model.library.indexWarning || (saved.running ? model.recordNotice : model.storageMessage || (model.running ? model.sourceMessage : ""))
    Rectangle {
        visible: footer.chrome && footer.model.running
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: footer.theme.xl
        width: format.implicitWidth + 2 * footer.theme.lg
        height: footer.theme.target
        color: footer.theme.videoPlate
        radius: footer.theme.radius
        Row {
            id: format
            anchors.centerIn: parent
            spacing: footer.theme.md
            Glyph {
                anchors.verticalCenter: parent.verticalCenter
                path: footer.theme.icons.camera
                size: footer.theme.px(22)
                ink: footer.theme.gold
            }
            Text {
                objectName: "videoResolution"
                anchors.verticalCenter: parent.verticalCenter
                text: footer.model.resolution
                color: footer.theme.overlayText
                font.family: footer.theme.family
                font.pixelSize: footer.theme.body
                font.weight: Font.DemiBold
            }
            Rectangle {
                width: 1
                height: footer.theme.px(18)
                color: footer.theme.videoLine
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                objectName: "videoRate"
                anchors.verticalCenter: parent.verticalCenter
                text: footer.model.rate
                color: footer.theme.overlayText
                font.family: footer.theme.family
                font.pixelSize: footer.theme.body
                font.weight: Font.Medium
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: footer.theme.xl
        spacing: footer.theme.md
        visible: footer.chrome
        VideoButton {
            objectName: "hideVideoUi"
            label: qsTr("Hide controls")
            symbol: footer.theme.icons.hide
            theme: footer.theme
            enabled: footer.model.running
            onClicked: footer.hideControls()
        }
        VideoButton {
            objectName: "videoFullscreen"
            visible: !footer.fixedPreview
            label: footer.full ? qsTr("Exit fullscreen") : qsTr("Fullscreen")
            theme: footer.theme
            symbol: footer.full ? footer.theme.icons.collapse : footer.theme.icons.expand
            onClicked: footer.toggleFull()
        }
    }

    PlaybackSeek {
        id: timeline
        theme: footer.theme
        library: footer.model.library
        visible: footer.chrome && !footer.model.sourceFault && !library.busy && library.duration > 0 && !footer.model.busy && (footer.model.running || footer.model.canRetry)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: footer.theme.xl
    }
    Rectangle {
        id: feedback
        objectName: "videoNotice"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: footer.theme.xl + (timeline.visible ? footer.theme.target + footer.theme.sm : 0)
        height: Math.max(footer.theme.target, alert.implicitHeight + footer.theme.md)
        width: Math.min(footer.width - footer.theme.px(548), Math.max(alert.implicitWidth, footer.theme.target) + 2 * footer.theme.lg)
        color: footer.theme.videoPlate
        radius: footer.theme.radius
        visible: footer.warning !== ""
        Text {
            id: alert
            width: parent.width - 2 * footer.theme.lg
            anchors.centerIn: parent
            text: footer.warning
            color: footer.model.recordFailed ? footer.theme.danger : footer.theme.overlayText
            font.family: footer.theme.family
            font.pixelSize: footer.theme.body
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
        Timer {
            id: saved
            interval: 3000
        }
        Connections {
            target: footer.model
            function onSourceChanged() {
                saved.stop();
            }
            function onRecordingChanged() {
                if (!footer.model.busy && !footer.model.recordFailed && footer.model.recordNotice)
                    saved.restart();
            }
        }
    }
}
