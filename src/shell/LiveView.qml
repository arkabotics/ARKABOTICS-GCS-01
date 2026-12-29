pragma ComponentBehavior: Bound
import QtQuick
import Arkabotics.Presentation

Rectangle {
    id: view
    property SessionModel telemetry: null
    required property Theme theme
    required property LiveModel model
    required property bool releasePosters
    property bool fixedPreview: false
    required property bool full
    required property list<string> labels
    required property list<string> symbols
    property bool overlays: true
    property bool guides: false
    property bool engineering: false
    readonly property bool chrome: overlays || !model.running
    signal navigate(int index)
    signal toggleFull
    objectName: "liveView"
    color: "black"
    onVisibleChanged: if (visible)
        overlays = true

    Rectangle {
        id: picture
        objectName: "pictureHost"
        color: "black"
        visible: !library.visible
        z: view.engineering ? 2 : 0
        x: view.engineering ? view.theme.xl : 0
        y: view.engineering ? view.theme.px(96) : 0
        width: view.engineering ? Math.round(Math.min(view.width * 0.32, view.theme.px(430))) : view.width
        height: view.engineering ? Math.round(Math.min(width * 9 / 16, view.height * 0.33)) : view.height
        TapHandler {
            enabled: view.model.running && !view.engineering
            onTapped: view.overlays = !view.overlays
        }
    }
    Shortcut {
        sequence: "Esc"
        enabled: view.visible && !menu.visible && !library.visible && !confirm.visible && !storage.visible
        onActivated: {
            if (view.engineering)
                view.engineering = false;
            else if (!view.chrome)
                view.overlays = true;
            else if (view.full)
                view.toggleFull();
        }
    }

    Item {
        objectName: "gridArea"
        anchors.centerIn: parent
        width: Math.min(view.width, view.height * view.model.aspect)
        height: Math.min(view.height, view.width / view.model.aspect)
        visible: !view.engineering && view.chrome && view.guides && view.model.running
        Repeater {
            model: 4
            delegate: Rectangle {
                required property int index
                readonly property bool vertical: index < 2
                width: vertical ? 1 : parent.width
                height: vertical ? parent.height : 1
                x: vertical ? Math.round(parent.width * (index + 1) / 3) : 0
                y: vertical ? 0 : Math.round(parent.height * (index - 1) / 3)
                color: "#80ffffff"
            }
        }
    }

    Column {
        objectName: "noVideo"
        visible: !view.engineering && !view.model.running
        anchors.centerIn: parent
        spacing: view.theme.lg
        Glyph {
            anchors.horizontalCenter: parent.horizontalCenter
            size: view.theme.px(44)
            ink: view.model.sourceFault ? view.theme.danger : view.theme.titanium
            path: view.model.sourceFault ? view.theme.icons.warning : view.theme.icons.camera
        }
        Text {
            objectName: "sourceMessage"
            anchors.horizontalCenter: parent.horizontalCenter
            text: view.model.sourceMessage
            font.family: view.theme.family
            font.pixelSize: view.theme.title
            color: view.theme.overlayText
        }
        Row {
            visible: view.model.canRetry && (!view.model.busy || view.model.displayLost)
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: view.theme.md
            TouchButton {
                objectName: "retryVideo"
                enabled: !view.model.library.busy
                label: view.model.network ? qsTr("Reconnect") : view.model.sourceFault ? qsTr("Retry") : qsTr("Replay")
                symbol: view.theme.icons.refresh
                theme: view.theme
                primary: true
                onClicked: view.model.retryRequested()
            }
            TouchButton {
                objectName: "useTestVideo"
                enabled: !view.model.busy && !view.model.library.busy
                label: qsTr("Use test pattern")
                theme: view.theme
                onClicked: view.model.patternRequested()
            }
        }
    }

    Rectangle {
        objectName: "aircraftHud"
        visible: !view.engineering && view.telemetry?.phase === "live"
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.topMargin: view.theme.xl + view.theme.px(52) + view.theme.sm
        anchors.margins: view.theme.xl
        width: metrics.implicitWidth + 20
        height: metrics.implicitHeight + 12
        color: view.theme.videoPlate
        radius: view.theme.radius
        Text {
            id: metrics
            anchors.centerIn: parent
            color: view.theme.overlayText
            font.pixelSize: view.theme.body
            text: visible && view.telemetry ? qsTr("%1  ·  %2    MSL %3 m    GS %4 m/s    HDG %5°")
                .arg(view.telemetry.sourceLabel).arg(view.telemetry.positionState)
                .arg(view.telemetry.altitude || "—").arg(view.telemetry.speed || "—")
                .arg(view.telemetry.heading || "—") : ""
        }
    }
    VideoHeader {
        objectName: "liveHeader"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: view.theme.xl
        visible: !view.engineering && view.chrome
        theme: view.theme
        model: view.model
        onMenu: menu.open()
        onStorage: {
            view.model.refreshRequested();
            storage.open();
        }
        onSetup: view.navigate(5)
    }

    CaptureStrip {
        objectName: "captureStatus"
        visible: !view.engineering && view.model.busy
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: view.theme.xl
        theme: view.theme
        model: view.model
        floating: true
        compact: !view.chrome
    }

    Column {
        id: tools
        visible: !view.engineering && view.chrome
        anchors.verticalCenter: parent.verticalCenter
        anchors.right: parent.right
        anchors.rightMargin: view.theme.xl
        spacing: view.theme.px(26)
        VideoButton {
            objectName: "gridToggle"
            anchors.horizontalCenter: parent.horizontalCenter
            label: qsTr("Composition grid")
            theme: view.theme
            symbol: view.theme.icons.guides
            enabled: view.model.running
            marked: view.guides
            onClicked: view.guides = !view.guides
        }
        RecordButton {
            objectName: "liveRecord"
            theme: view.theme
            enabled: stopping || (!view.model.busy && !view.model.library.busy && view.model.running && view.model.space !== "" && !view.model.storageMessage && !view.model.sourceMessage)
            stopping: view.model.canStop
            finishing: view.model.busy && !stopping
            onClicked: {
                if (stopping)
                    view.model.stopRequested();
                else
                    confirm.open();
            }
        }
        VideoButton {
            objectName: "openLibrary"
            anchors.horizontalCenter: parent.horizontalCenter
            label: qsTr("Media library")
            theme: view.theme
            symbol: view.theme.icons.library
            onClicked: library.open()
        }
    }

    VideoFooter {
        visible: !view.engineering
        anchors.fill: parent
        theme: view.theme
        model: view.model
        chrome: view.chrome
        fixedPreview: view.fixedPreview
        full: view.full
        onHideControls: view.overlays = false
        onToggleFull: view.toggleFull()
    }

    Loader {
        z: 1
        active: view.engineering
        anchors.fill: parent
        sourceComponent: EngineeringPage {
            theme: view.theme
            live: view.model
            preview: picture
            onBack: view.engineering = false
            onRecord: confirm.open()
        }
    }
    StreamDialog {
        id: stream
        theme: view.theme
        model: view.model
    }
    LiveMenu {
        onConfigureStream: stream.open()
        id: menu
        objectName: "workspaceMenu"
        theme: view.theme
        model: view.model
        labels: view.labels
        symbols: view.symbols
        onNavigate: index => view.navigate(index)
        onEngineering: {
            view.engineering = true;
            if (!view.model.diagnostics.active && !view.model.diagnostics.reading.count)
                view.model.diagnostics.toggleRequested();
        }
    }
    ClipLibrary {
        id: library
        objectName: "clipLibrary"
        release: view.releasePosters
        theme: view.theme
        model: view.model
    }
    ShellDialog {
        id: storage
        objectName: "storageInfo"
        heading: qsTr("Recording storage")
        theme: view.theme
        description: (view.model.storageMessage || view.model.space) + "\n" + view.model.directory + "\n\n" + qsTr("Disk space is shared. The recorder also checks its folder quota and closing reserve.")
        actionLabel: qsTr("Refresh")
        onAccepted: view.model.refreshRequested()
    }
    ShellDialog {
        id: confirm
        objectName: "recordConsent"
        actionName: "confirmRecord"
        heading: qsTr("Record video?")
        description: qsTr("Save video only as VP8 / WebM. Lossy encoding may reduce fine detail. Recording stops at 18,000 frames.") + "\n\n" + view.model.directory
        theme: view.theme
        actionLabel: view.model.running && !view.model.busy && !view.model.storageMessage ? qsTr("Start recording") : ""
        onAccepted: view.model.startRequested()
    }
}
