pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQml.Models
import Arkabotics.Presentation

Window {
    id: root

    required property string applicationName
    property var mapBackend: null
    property SessionModel session: null
    property EventModel journal: null
    property LiveModel live: null
    readonly property bool liveOpen: live !== null && workspace === 0
    readonly property bool overviewOpen: workspace === 6 || (!live && workspace === 0)
    property int workspace: 0
    property bool expanded: false
    property bool restoreMaximized: false
    property bool animationsEnabled: true
    property SettingsModel settings: null
    readonly property bool setupOpen: workspace === 5 && settings !== null
    property bool healthSampling: true
    readonly property bool monitor: (setupOpen || (workspace === 2 && healthSampling)) && active && visible
    onMonitorChanged: if (settings)
        settings.monitoringRequested(monitor)
    readonly property alias theme: style
    readonly property list<string> labels: [qsTr("View"), qsTr("Map"), qsTr("Health"), qsTr("Inputs"), qsTr("Logs"), qsTr("Setup")]
    readonly property list<string> symbols: [style.icons.view, style.icons.map, style.icons.health, style.icons.inputs, style.icons.logs, style.icons.setup]

    width: 1280
    height: 720
    property bool desktopMode: false
    property bool fixedPreview: false
    minimumWidth: 800
    minimumHeight: 480

    function toggleFullscreen(): void {
        if (fixedPreview)
            return;
        if (visibility === Window.FullScreen) {
            if (restoreMaximized)
                showMaximized();
            else
                showNormal();
        } else {
            restoreMaximized = visibility === Window.Maximized;
            showFullScreen();
        }
    }

    Shortcut {
        sequence: "F11"
        enabled: root.desktopMode && !root.fixedPreview
        onActivated: root.toggleFullscreen()
    }
    Instantiator {
        model: root.desktopMode ? 6 : 0
        delegate: Shortcut {
            required property int index
            sequence: "Ctrl+" + (index + 1)
            onActivated: {
                root.expanded = false;
                root.workspace = index;
            }
        }
    }
    title: applicationName
    color: style.canvas

    Theme {
        id: style
        availableWidth: root.width
        availableHeight: root.height
        animationsEnabled: root.settings ? root.settings.animations : root.animationsEnabled
        translucent: root.settings ? root.settings.translucent : true
        detailed: root.settings ? root.settings.detailed : true
    }

    Loader {
        anchors.fill: parent
        active: root.live !== null
        visible: root.liveOpen
        sourceComponent: LiveView {
            theme: style
            model: root.live
            telemetry: root.session
            labels: root.labels
            symbols: root.symbols
            releasePosters: root.settings !== null && !root.settings.keepPreview
            full: root.visibility === Window.FullScreen
            onNavigate: index => root.workspace = index
            fixedPreview: root.fixedPreview
            onToggleFull: root.toggleFullscreen()
        }
    }
    ColumnLayout {
        visible: !root.liveOpen
        anchors.fill: parent
        spacing: 0

        Loader {
            Layout.fillWidth: true
            active: !root.liveOpen && root.live !== null && (root.live.busy || root.live.recordFailed)
            visible: active
            sourceComponent: CaptureStrip {
                theme: style
                model: root.live
                onReturnToView: root.workspace = 0
            }
        }
        StatusBar {
            id: header
            objectName: "header"
            Layout.fillWidth: true
            theme: style
            sourceName: root.session ? root.session.sourceLabel : qsTr("Offline")
            phase: root.session ? root.session.phase : "idle"
            elapsed: root.session ? root.session.elapsedText : ""
            positionState: root.session ? root.session.positionState : ""
            degraded: notice.visible || (phase === "live" && positionState !== "VALID")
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
                visible: root.overviewOpen
                theme: style
                session: root.session
                expanded: root.expanded
                keepPreview: root.live === null && (!root.settings || root.settings.keepPreview)
                onToggleExpanded: root.expanded = !root.expanded
            }
            Loader {
                id: settingsLoader
                objectName: "setupLoader"
                property bool visited: false
                anchors.fill: parent
                visible: root.setupOpen
                active: root.setupOpen || (visited && root.settings && root.settings.keepSetup)
                onLoaded: visited = true
                sourceComponent: PerformancePage {
                    theme: root.theme
                    settings: root.settings
                }
            }
            Loader {
                id: supporting
                objectName: "workspaceLoader"
                anchors.fill: parent
                active: root.visible && root.visibility !== Window.Minimized && root.workspace >= 1 && root.workspace <= 4
                sourceComponent: root.workspace === 1 ? mapPage : root.workspace === 2 ? healthPage : root.workspace === 3 ? inputPage : logsPage
            }
            Component {
                id: mapPage
                MapPage {
                    backend: root.mapBackend
                    mapProfile: root.settings?.mapProfile ?? 1
                    theme: style
                    session: root.session
                    onReturnToView: root.workspace = 0
                }
            }
            Component {
                id: healthPage
                HealthPage {
                    theme: style
                    sampling: root.healthSampling
                    onToggleSampling: root.healthSampling = !root.healthSampling
                    session: root.session
                    settings: root.settings
                    live: root.live
                    journal: root.journal
                }
            }
            Component {
                id: inputPage
                InputPage {
                    theme: style
                    windowTarget: root
                    simulation: root.desktopMode
                }
            }
            Component {
                id: logsPage
                LogsPage {
                    theme: style
                    session: root.session
                    journal: root.journal
                    onShowPosition: root.workspace = 1
                }
            }
            IncompleteWorkspace {
                objectName: "incomplete"
                anchors.fill: parent
                visible: root.workspace === 5 && !root.settings
                theme: style
                heading: root.labels[root.workspace] || ""
                symbol: root.symbols[root.workspace] || ""
                description: qsTr("Performance settings are unavailable in this host.")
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
            onSelected: index => {
                root.expanded = false;
                root.workspace = index;
            }
        }
    }

    ShellDialog {
        id: dialog
        objectName: "sessionDialog"
        theme: style
        heading: qsTr("Session details")
        description: (root.session ? root.session.sourceDetails : qsTr("No source loaded")) + "\n" + header.stateText + (header.elapsed && !header.idle ? "  ·  " + header.elapsed : "") + "\n" + (root.live ? qsTr("Telemetry is independent of Live View.") : qsTr("Video playback is unavailable in this build.")) + (notice.visible ? "\n" + notice.message : "")
        actionLabel: header.phase === "live" || header.idle || header.phase === "stopping" ? "" : header.failed ? qsTr("Clear error") : qsTr("Stop session")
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
