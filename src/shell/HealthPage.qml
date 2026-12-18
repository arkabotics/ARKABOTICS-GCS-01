pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Arkabotics.Presentation

ColumnLayout {
    id: page
    objectName: "healthPage"
    required property Theme theme
    required property bool sampling
    signal toggleSampling
    required property SessionModel session
    required property SettingsModel settings
    required property LiveModel live
    required property EventModel journal
    spacing: theme.sm
    WorkspaceTitle {
        theme: page.theme
        symbol: page.theme.icons.health
        heading: qsTr("System health")
        note: page.settings ? page.settings.activeName : qsTr("Host probes unavailable")
        TouchButton {
            objectName: "healthSampling"
            theme: page.theme
            visible: !!page.settings
            label: page.sampling ? qsTr("Pause device probes") : qsTr("Resume device probes")
            onClicked: page.toggleSampling()
        }
    }
    RowLayout {
        Layout.fillHeight: true
        Layout.fillWidth: true
        spacing: page.theme.md
        Loader {
            Layout.fillHeight: true
            Layout.preferredWidth: page.width * 0.34
            active: !!page.settings
            visible: active
            sourceComponent: DevicePanel {
                sampling: page.sampling
                theme: page.theme
                settings: page.settings
            }
        }
        ReadingList {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            theme: page.theme
            heading: qsTr("Telemetry")
            labels: [qsTr("Source"), qsTr("Condition"), qsTr("Sample age"), qsTr("Discarded replies"), qsTr("Position"), qsTr("Diagnostics"), qsTr("Battery")]
            values: page.session ? page.session.health : []
        }
        ReadingList {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            theme: page.theme
            heading: qsTr("Application")
            labels: [qsTr("Video"), qsTr("Format"), qsTr("Recorder"), qsTr("Free space"), qsTr("Storage"), qsTr("Event log")]
            values: [page.live ? (page.live.displayLost ? qsTr("Display lost") : page.live.sourceMessage || (page.live.running ? qsTr("Running") : qsTr("Stopped"))) : "", page.live && page.live.running ? page.live.resolution + "  " + page.live.rate : "", page.live ? page.live.recordLabel || page.live.recordNotice || qsTr("Idle") : "", page.live ? page.live.space : "", page.live ? page.live.storageMessage || (page.live.space ? qsTr("Available") : "") : "", page.journal ? page.journal.status : ""]
        }
    }
}
