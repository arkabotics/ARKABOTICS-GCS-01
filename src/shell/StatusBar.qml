pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    required property Theme theme
    required property string sourceName
    property string positionState: ""
    required property string phase
    required property string elapsed
    required property bool degraded
    readonly property bool idle: phase === "idle"
    readonly property bool playing: phase === "playing"
    readonly property bool failed: phase === "failed"
    readonly property bool busy: phase === "loading" || phase === "stopping" || phase === "seeking"
    readonly property string stateText: {
        switch (phase) {
        case "live":
            return positionState;
        case "playing":
            return qsTr("Playing");
        case "paused":
            return qsTr("Paused");
        case "ended":
            return qsTr("Ended");
        case "loading":
            return qsTr("Loading");
        case "seeking":
            return qsTr("Seeking");
        case "stopping":
            return qsTr("Stopping");
        case "failed":
            return qsTr("Source error");
        default:
            return qsTr("Idle");
        }
    }
    signal playback
    signal clearFailure
    signal toggleTheme
    signal details

    implicitHeight: theme.headerHeight
    color: theme.canvas

    component Divider: Rectangle {
        implicitWidth: 1
        implicitHeight: root.theme.glyph
        color: root.theme.border
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: root.theme.xl
        anchors.rightMargin: root.theme.md
        spacing: root.theme.md
        Glyph {
            path: root.theme.icons.brand
            size: root.theme.px(35)
            solid: true
            ink: root.theme.selected
        }
        Text {
            text: "ARKABOTICS"
            color: root.theme.text
            font.family: root.theme.family
            font.pixelSize: root.theme.title
            font.letterSpacing: root.theme.px(1)
            font.weight: Font.Bold
        }
        Divider {
            Layout.leftMargin: root.theme.sm
            Layout.rightMargin: root.theme.sm
        }
        Text {
            objectName: "sourceLabel"
            text: root.sourceName
            font.family: root.theme.family
            font.pixelSize: root.theme.body
            color: root.theme.titanium
        }
        Item {
            Layout.fillWidth: true
        }
        StatusIndicator {
            objectName: "phaseIndicator"
            visible: !root.idle
            theme: root.theme
            label: root.stateText
            ink: root.failed ? root.theme.critical : root.degraded ? root.theme.warning : root.playing ? root.theme.good : root.theme.titanium
            symbol: root.failed || root.degraded ? root.theme.icons.warning : root.playing ? root.theme.icons.check : ""
        }
        Text {
            visible: !root.idle && !root.failed && root.phase !== "live"
            text: root.elapsed
            color: root.theme.text
            font.family: root.theme.family
            font.pixelSize: root.theme.body
            font.weight: Font.DemiBold
            Layout.leftMargin: root.theme.sm
        }
        TouchButton {
            objectName: "playbackButton"
            visible: root.phase !== "live"
            theme: root.theme
            primary: root.idle
            enabled: !root.busy
            iconOnly: !root.idle && !root.failed
            label: root.failed ? qsTr("Clear") : root.idle ? qsTr("Start simulation") : root.playing ? qsTr("Pause") : root.phase === "ended" ? qsTr("Replay") : qsTr("Play")
            symbol: root.failed ? root.theme.icons.close : root.playing ? root.theme.icons.pause : root.theme.icons.play
            solid: !root.failed
            onClicked: root.failed ? root.clearFailure() : root.playback()
        }
        Divider {}
        TouchButton {
            objectName: "themeButton"
            theme: root.theme
            label: root.theme.night ? qsTr("Switch to day theme") : qsTr("Switch to night theme")
            symbol: root.theme.night ? root.theme.icons.sun : root.theme.icons.moon
            iconOnly: true
            onClicked: root.toggleTheme()
        }
        TouchButton {
            objectName: "detailsButton"
            theme: root.theme
            label: qsTr("Session details")
            symbol: root.theme.icons.more
            iconOnly: true
            onClicked: root.details()
        }
    }
}
