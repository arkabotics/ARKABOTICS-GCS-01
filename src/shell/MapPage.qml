pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import Arkabotics.Presentation

ColumnLayout {
    id: page
    objectName: "mapPage"
    required property Theme theme
    required property SessionModel session
    signal returnToView
    spacing: theme.sm
    HistoryModel {
        id: track
        objectName: "trackModel"
        session: page.session
    }
    WorkspaceTitle {
        theme: page.theme
        heading: qsTr("Offline map")
        symbol: page.theme.icons.map
        note: qsTr("Synthetic terrain   /   WGS 84   /   North up")
        TouchButton {
            objectName: "showTrail"
            theme: page.theme
            label: checked ? qsTr("Trail on") : qsTr("Trail off")
            checkable: true
            checked: true
            primary: checked
            onClicked: track.trailEnabled = checked
        }
        TouchButton {
            theme: page.theme
            objectName: "backToView"
            label: qsTr("Return to View")
            symbol: page.theme.icons.view
            iconOnly: true
            onClicked: page.returnToView()
        }
    }
    Rectangle {
        Layout.fillHeight: true
        Layout.fillWidth: true
        color: page.theme.recessed
        radius: page.theme.radius
        Flickable {
            id: pan
            objectName: "mapViewport"
            anchors.fill: parent
            property int zoom: 1
            readonly property real ratio: Math.min(width / 1200, height / 720) * zoom
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            contentWidth: Math.max(width, 1200 * ratio)
            contentHeight: Math.max(height, 720 * ratio)
            function center(): void {
                const valid = track.marker.x >= 0;
                contentX = Math.max(0, Math.min(contentWidth - width, valid ? sheet.x + track.marker.x * ratio - width / 2 : (contentWidth - width) / 2));
                contentY = Math.max(0, Math.min(contentHeight - height, valid ? sheet.y + track.marker.y * ratio - height / 2 : (contentHeight - height) / 2));
            }
            onZoomChanged: Qt.callLater(center)
            TrainingMap {
                id: sheet
                theme: page.theme
                track: track
                x: (pan.contentWidth - width * scale) / 2
                y: (pan.contentHeight - height * scale) / 2
                transformOrigin: Item.TopLeft
                scale: pan.ratio
            }
        }
        Column {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.rightMargin: page.theme.md
            spacing: page.theme.sm
            TouchButton {
                objectName: "zoomIn"
                theme: page.theme
                label: "+"
                enabled: pan.zoom < 4
                onClicked: pan.zoom *= 2
            }
            TouchButton {
                objectName: "centerMap"
                theme: page.theme
                label: qsTr("Recenter")
                symbol: page.theme.icons.compass
                iconOnly: true
                onClicked: pan.center()
            }
            TouchButton {
                objectName: "zoomOut"
                theme: page.theme
                label: "−"
                enabled: pan.zoom > 1
                onClicked: pan.zoom /= 2
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: page.theme.lg
        Text {
            text: track.coordinate || qsTr("No position")
            font.family: page.theme.family
            font.pixelSize: page.theme.body
            color: page.theme.text
        }
        Slider {
            id: scrub
            objectName: "mapSeek"
            Layout.fillWidth: true
            Layout.preferredHeight: page.theme.target
            Accessible.name: qsTr("Review telemetry time")
            enabled: track.duration > 0
            to: Math.max(1, track.duration)
            value: track.position
            live: false
            onPressedChanged: if (!pressed && enabled && page.session)
                page.session.reviewRequested(Math.round(visualPosition * to))
        }
        Text {
            text: track.message
            font.family: page.theme.family
            font.pixelSize: page.theme.body
            color: track.marker.x < 0 ? page.theme.warning : page.theme.selected
        }
    }
}
