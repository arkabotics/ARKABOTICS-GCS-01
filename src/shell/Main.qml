import QtQuick
import QtQuick.Layouts
import Arkabotics.Presentation

Window {
    id: root

    required property string applicationName
    property SessionModel session: null
    property int workspace: 0
    property bool expanded: false
    readonly property alias theme: style
    readonly property list<string> labels: [qsTr("View"), qsTr("Map"), qsTr("Health"), qsTr("Inputs"), qsTr("Logs"), qsTr("Setup")]
    readonly property list<string> symbols: [style.icons.view, style.icons.map, style.icons.health, style.icons.inputs, style.icons.logs, style.icons.setup]
    readonly property list<string> descriptions: ["", qsTr("Offline maps and recorded tracks are unavailable."), qsTr("System health monitoring is unavailable."), qsTr("Local input monitoring is unavailable."), qsTr("Event history and playback tools are unavailable."), qsTr("Saved preferences are unavailable. Use the sun or moon button to change the theme.")]

    width: 1280
    height: 720
    minimumWidth: 960
    minimumHeight: 540
    title: applicationName
    color: style.canvas

    Theme {
        id: style
        availableWidth: root.width
        availableHeight: root.height
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        StatusBar {
            id: header
            objectName: "header"
            Layout.fillWidth: true
            theme: style
            sourceName: root.session ? root.session.sourceLabel : qsTr("Offline")
            phase: root.session ? root.session.phase : "idle"
            elapsed: root.session ? root.session.elapsedText : ""
            degraded: notice.visible
            onPlayback: if (root.session)
                root.session.playbackRequested()
            onClearFailure: if (root.session)
                root.session.stopRequested()
            onToggleTheme: style.night = !style.night
            onDetails: dialog.open()
        }
        NoticeBar {
            id: notice
            objectName: "notice"
            Layout.fillWidth: true
            theme: style
            message: root.session ? root.session.notice : ""
            critical: header.failed
        }
        Item {
            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.leftMargin: style.md
            Layout.rightMargin: style.md
            Layout.topMargin: notice.visible ? style.sm : 0
            Layout.bottomMargin: root.expanded ? style.md : 0

            Overview {
                objectName: "overview"
                anchors.fill: parent
                visible: root.workspace === 0
                theme: style
                session: root.session
                expanded: root.expanded
                onToggleExpanded: root.expanded = !root.expanded
            }
            IncompleteWorkspace {
                objectName: "incomplete"
                anchors.fill: parent
                visible: root.workspace !== 0
                theme: style
                heading: root.labels[root.workspace]
                symbol: root.symbols[root.workspace]
                description: root.descriptions[root.workspace]
                onReturnToView: root.workspace = 0
            }
        }
        NavigationBar {
            objectName: "navigation"
            Layout.fillWidth: true
            visible: !root.expanded
            theme: style
            selectedIndex: root.workspace
            labels: root.labels
            symbols: root.symbols
            onSelected: index => root.workspace = index
        }
    }

    ShellDialog {
        id: dialog
        objectName: "sessionDialog"
        theme: style
        heading: qsTr("Session details")
        description: (root.session ? root.session.sourceDetails : qsTr("No source loaded")) + "\n" + header.stateText + (header.elapsed && !header.idle ? "  ·  " + header.elapsed : "") + "\n" + qsTr("Video playback is incomplete. View uses a static illustration.") + (notice.visible ? "\n" + notice.message : "")
        actionLabel: header.idle || header.phase === "stopping" ? "" : header.failed ? qsTr("Clear error") : qsTr("Stop session")
        onAccepted: if (root.session)
            root.session.stopRequested()
    }
    Connections {
        target: root.session
        function onActionRejected(reason: string) {
            rejected.description = reason;
            rejected.open();
        }
    }
    ShellDialog {
        id: rejected
        theme: style
        heading: qsTr("Action unavailable")
        description: ""
    }
}
