pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

Item {
    id: overlay
    property bool aircraftOnly: false
    property real heading: -1
    required property Theme theme
    required property var surface
    clip: true
    DragHandler {
        enabled: overlay.surface && !overlay.surface.failed
        target: null
        onTranslationChanged: delta => overlay.surface?.gesture(Qt.point(delta.x, delta.y), 1, 0, centroid.position)
    }
    PinchHandler {
        enabled: overlay.surface && !overlay.surface.failed
        target: null
        onTranslationChanged: delta => overlay.surface?.gesture(Qt.point(delta.x, delta.y), 1, 0, centroid.position)
        onScaleChanged: delta => overlay.surface?.gesture(Qt.point(0, 0), delta, 0, centroid.position)
        onRotationChanged: delta => overlay.surface?.gesture(Qt.point(0, 0), 1, delta, centroid.position)
    }
    WheelHandler {
        enabled: overlay.surface && !overlay.surface.failed
        target: null
        onWheel: event => {
            const steps = event.angleDelta.y ? event.angleDelta.y / 120 : event.pixelDelta.y / 80
            overlay.surface?.gesture(Qt.point(0, 0), Math.pow(2, Math.max(-3, Math.min(3, steps))), 0, Qt.point(event.x, event.y))
            event.accepted = true
        }
    }
    Shape {
        anchors.fill: parent
        ShapePath {
            strokeColor: overlay.theme.selected
            strokeWidth: 4
            fillColor: "transparent"
            PathMultiline { paths: overlay.surface?.paths ?? [] }
        }
    }
    Rectangle {
        visible: !overlay.aircraftOnly && (overlay.surface?.showMarker ?? false)
        x: (overlay.surface?.marker.x ?? 0) - radius
        y: (overlay.surface?.marker.y ?? 0) - radius
        width: overlay.theme.px(16)
        height: width
        radius: width / 2
        color: overlay.theme.gold
        rotation: overlay.heading - (overlay.surface?.bearing ?? 0)
        Text {
            objectName: "overlayHeading"
            visible: overlay.heading >= 0
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.verticalCenter
            text: "▲"
            color: overlay.theme.gold
            style: Text.Outline
            styleColor: overlay.theme.goldInk
            font.pixelSize: parent.width
        }
        border.width: 2
        border.color: overlay.theme.goldInk
    }
    TouchButton {
        objectName: "northUp"
        visible: overlay.surface && !overlay.surface.failed
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.margins: overlay.theme.sm
        theme: overlay.theme
        label: qsTr("North up")
        onClicked: overlay.surface.north()
    }
    TouchButton {
        objectName: "retryMap"
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: overlay.theme.sm
        theme: overlay.theme
        visible: overlay.surface?.canRetry ?? false
        label: qsTr("Retry map")
        onClicked: overlay.surface.retry()
    }
    Column {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.margins: overlay.theme.sm
        spacing: 2
        Rectangle {
            width: cacheLabel.implicitWidth + 12
            height: cacheLabel.implicitHeight + 6
            color: overlay.theme.panel
            Text {
                id: cacheLabel
                anchors.centerIn: parent
                text: overlay.surface?.cacheInfo ?? ""
                color: overlay.theme.text
                font.pixelSize: overlay.theme.caption
            }
        }
        Rectangle {
            visible: scaleLabel.text !== ""
            width: 92
            height: scaleLabel.implicitHeight + 8
            color: overlay.theme.panel
            Text {
                id: scaleLabel
                anchors.horizontalCenter: parent.horizontalCenter
                text: overlay.surface?.scaleText ?? ""
                color: overlay.theme.text
                font.pixelSize: overlay.theme.caption
            }
            Rectangle {
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 4
                anchors.horizontalCenter: parent.horizontalCenter
                width: 80
                height: 2
                color: overlay.theme.text
            }
        }
        Rectangle {
            width: credits.implicitWidth + 12
            height: credits.implicitHeight + 8
            color: overlay.theme.panel
            Text {
                id: credits
                anchors.centerIn: parent
                textFormat: Text.StyledText
                text: overlay.surface?.attribution ?? ""
                color: overlay.theme.text
                linkColor: overlay.theme.text
                font.pixelSize: Math.max(12, overlay.theme.caption)
                onLinkActivated: link => Qt.openUrlExternally(link)
            }
        }
    }
}
