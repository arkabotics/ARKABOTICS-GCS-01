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
    property var backend: null
    property var surface: null
    readonly property real heading: session?.flight.headingDeg ?? -1
    readonly property bool nativeCamera: surface !== null && !surface.failed
    function updateTrack(): void {
        if (surface)
            surface.track(track.geoMarker, track.geoPaths)
    }
    function zoom(factor: real): void {
        if (nativeCamera)
            surface.gesture(Qt.point(0, 0), factor, 0, Qt.point(host.width / 2, host.height / 2))
        else
            pan.zoom *= factor
    }
    signal returnToView
    spacing: theme.sm
    HistoryModel {
        id: track
        objectName: "trackModel"
        session: page.session
        onChanged: page.updateTrack()
    }
    WorkspaceTitle {
        theme: page.theme
        heading: page.nativeCamera ? qsTr("Map") : qsTr("Offline map")
        symbol: page.theme.icons.map
        note: page.surface ? ((page.surface.failed ? qsTr("Synthetic terrain · ") : "") + (page.surface.status || page.surface.centerText)) : qsTr("Native map unavailable   /   Synthetic terrain")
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
        Item {
            id: host
            anchors.fill: parent
            readonly property bool supported: GraphicsInfo.api === GraphicsInfo.OpenGL && GraphicsInfo.majorVersion >= 3
            function open(): void {
                if (supported && page.backend && !page.surface) {
                    page.surface = page.backend.open(host, page.theme.detailed)
                    page.updateTrack()
                }
            }
            Component.onCompleted: open()
            onSupportedChanged: open()
        }
        Flickable {
            id: pan
            visible: !page.nativeCamera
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
            Loader {
                id: sheet
                active: pan.visible
                sourceComponent: TrainingMap {
                    theme: page.theme
                    track: track
                    heading: page.heading
                }
                x: (pan.contentWidth - width * scale) / 2
                y: (pan.contentHeight - height * scale) / 2
                transformOrigin: Item.TopLeft
                scale: pan.ratio
            }
        }
        Loader {
            active: page.surface !== null
            anchors.fill: parent
            sourceComponent: NativeMapOverlay {
                theme: page.theme
                surface: page.surface
                heading: page.heading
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
                enabled: page.nativeCamera || pan.zoom < 4
                onClicked: page.zoom(2)
            }
            TouchButton {
                objectName: "centerMap"
                imageOverlay: page.nativeCamera
                theme: page.theme
                label: qsTr("Recenter")
                symbol: page.theme.icons.compass
                iconOnly: true
                enabled: !page.nativeCamera || page.surface.showMarker
                onClicked: page.nativeCamera ? page.surface.center() : pan.center()
            }
            TouchButton {
                objectName: "zoomOut"
                theme: page.theme
                label: "−"
                enabled: page.nativeCamera || pan.zoom > 1
                onClicked: page.zoom(0.5)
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
        Text {
            visible: page.session?.phase === "live"
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            font.family: page.theme.family
            font.pixelSize: page.theme.body
            color: page.theme.text
            text: visible && page.session ? qsTr("MSL %1 m    GS %2 m/s    HDG %3°")
                .arg(page.session.altitude || "—").arg(page.session.speed || "—")
                .arg(page.session.heading || "—") : ""
        }
        Slider {
            id: scrub
            visible: page.session?.phase !== "live"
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
            text: page.session?.phase === "live" ? track.message : page.surface && track.geoMarker ? qsTr("Position at %1 ms").arg(track.position) : track.message
            font.family: page.theme.family
            font.pixelSize: page.theme.body
            color: (page.session?.phase === "live" ? page.session.positionState !== "VALID" : page.surface ? !track.geoMarker : track.marker.x < 0) ? page.theme.warning : page.theme.selected
        }
    }
}
