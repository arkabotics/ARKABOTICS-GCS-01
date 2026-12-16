import QtQuick
import Arkabotics.Presentation

Item {
    id: root
    required property Theme theme
    required property SessionModel session
    required property bool expanded
    property bool keepPreview: true
    signal toggleExpanded

    Image {
        id: scenery
        objectName: "scenery"
        anchors.fill: parent
        // Only the static demo asset follows this cache policy. Live frames bypass it.
        cache: root.keepPreview
        source: root.visible || root.keepPreview ? "assets/AlpineLake.png" : ""
        fillMode: Image.PreserveAspectCrop
        verticalAlignment: Image.AlignTop
        asynchronous: true
        clip: true
    }
    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: root.theme.lg
        color: root.theme.overImage
        radius: root.theme.corner
        width: preview.implicitWidth + root.theme.xl
        height: root.theme.px(36)
        Row {
            id: preview
            anchors.centerIn: parent
            spacing: root.theme.sm
            Glyph {
                size: root.theme.px(18)
                ink: root.theme.overlayText
                path: root.theme.icons.image
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: scenery.status === Image.Error ? qsTr("PREVIEW UNAVAILABLE") : qsTr("STATIC PREVIEW")
                font.family: root.theme.family
                font.pixelSize: root.theme.caption
                font.weight: Font.DemiBold
                font.letterSpacing: 1
                color: root.theme.overlayText
            }
        }
    }
    TouchButton {
        objectName: "expandButton"
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: root.theme.lg
        theme: root.theme
        symbol: root.expanded ? root.theme.icons.collapse : root.theme.icons.expand
        label: root.expanded ? qsTr("Show navigation") : qsTr("Expand view")
        iconOnly: true
        imageOverlay: true
        onClicked: root.toggleExpanded()
    }
    InstrumentPanel {
        objectName: "metrics"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: root.theme.lg
        height: root.theme.stripHeight
        theme: root.theme
        overlay: true
        Row {
            id: metrics
            anchors.fill: parent
            MetricCard {
                objectName: "altitude"
                width: metrics.width / 4
                theme: root.theme
                label: qsTr("Altitude")
                symbol: root.theme.icons.altitude
                reading: root.visible && root.session ? root.session.altitude : ""
                unit: "m"
            }
            MetricCard {
                objectName: "speed"
                width: metrics.width / 4
                theme: root.theme
                label: qsTr("Speed")
                symbol: root.theme.icons.speed
                reading: root.visible && root.session ? root.session.speed : ""
                unit: "m/s"
                divider: true
            }
            MetricCard {
                objectName: "heading"
                width: metrics.width / 4
                theme: root.theme
                label: qsTr("Heading")
                symbol: root.theme.icons.compass
                reading: root.visible && root.session ? root.session.heading : ""
                unit: "°"
                divider: true
            }
            MetricCard {
                objectName: "battery"
                width: metrics.width / 4
                theme: root.theme
                label: qsTr("Battery")
                symbol: root.theme.icons.battery
                reading: root.visible && root.session ? root.session.battery : ""
                unit: "%"
                divider: true
            }
        }
    }
}
