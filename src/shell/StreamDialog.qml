pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Popup {
    id: dialog
    required property Theme theme
    required property LiveModel model
    readonly property bool valid: model.networkValid(endpoint.text)
    readonly property bool unlocked: !model.busy && !model.library.busy
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: Math.min(theme.px(656), theme.availableWidth - theme.lg)
    padding: theme.lg
    onClosed: endpoint.clear()
    background: Rectangle {
        color: dialog.theme.canvas
        radius: dialog.theme.radius
        border.color: dialog.theme.border
    }
    Overlay.modal: Rectangle {
        color: dialog.theme.scrim
    }
    contentItem: Column {
        spacing: dialog.theme.md
        Text {
            text: qsTr("Network video  ·  RTSP / TCP")
            font.family: dialog.theme.family
            font.pixelSize: dialog.theme.title
            color: dialog.theme.text
        }
        Text {
            text: dialog.model.network ? (dialog.model.streamInfo || dialog.model.sourceMessage) : qsTr("H.264  ·  Anonymous sources on trusted networks only")
            font.pixelSize: dialog.theme.body
            font.family: dialog.theme.family
            color: dialog.model.network && dialog.model.running ? dialog.theme.good : dialog.theme.titanium
        }
        TextField {
            id: endpoint
            objectName: "streamEndpoint"
            width: parent.width
            height: dialog.theme.target
            placeholderText: qsTr("rtsp://host:8554/stream")
            Accessible.name: qsTr("RTSP address")
            maximumLength: 513
            selectByMouse: true
            inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoPredictiveText | Qt.ImhSensitiveData
            color: dialog.theme.text
            placeholderTextColor: dialog.theme.secondary
            font.pixelSize: dialog.theme.body
            font.family: dialog.theme.family
            background: Rectangle {
                radius: dialog.theme.radius
                color: dialog.theme.panel
                border.color: endpoint.activeFocus ? dialog.theme.gold : dialog.theme.border
            }
        }
        Text {
            text: !dialog.unlocked ? qsTr("Wait for recording or library operations to finish.") : endpoint.text.length && !dialog.valid ? qsTr("Use rtsp://host/path without credentials, queries or spaces.") : qsTr("Session only  ·  No credentials or access tokens")
            font.pixelSize: dialog.theme.body
            font.family: dialog.theme.family
            color: endpoint.text.length && !dialog.valid ? dialog.theme.critical : dialog.theme.secondary
        }
        Row {
            spacing: dialog.theme.sm
            TouchButton {
                id: latency
                objectName: "streamLatency"
                property int ms: 200
                label: qsTr("Buffer  %1 ms").arg(ms)
                theme: dialog.theme
                onClicked: ms = ms === 200 ? 500 : ms === 500 ? 100 : 200
            }
            TouchButton {
                id: retries
                objectName: "streamRetries"
                property int count: 2
                label: qsTr("Retries  %1").arg(count)
                theme: dialog.theme
                onClicked: count = (count + 1) % 4
            }
        }
        Row {
            spacing: dialog.theme.sm
            TouchButton {
                objectName: "connectStream"
                label: qsTr("Connect")
                theme: dialog.theme
                primary: true
                enabled: dialog.valid && dialog.unlocked
                onClicked: {
                    dialog.model.networkRequested(endpoint.text, latency.ms, retries.count);
                    dialog.close();
                }
            }
            TouchButton {
                objectName: "disconnectStream"
                label: qsTr("Disconnect")
                theme: dialog.theme
                enabled: dialog.model.network && !dialog.model.busy
                onClicked: {
                    dialog.model.disconnectRequested();
                    dialog.close();
                }
            }
            TouchButton {
                label: qsTr("Close")
                theme: dialog.theme
                onClicked: dialog.close()
            }
        }
    }
}
