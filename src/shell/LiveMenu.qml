pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Popup {
    id: menu
    required property Theme theme
    required property LiveModel model
    required property list<string> labels
    required property list<string> symbols
    signal navigate(int index)
    signal configureStream
    signal engineering
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: Math.min(theme.px(854), theme.availableWidth - theme.xl)
    padding: theme.xl
    background: Rectangle {
        color: menu.theme.canvas
        radius: menu.theme.radius
        border.color: menu.theme.border
    }
    Overlay.modal: Rectangle {
        color: menu.theme.scrim
    }
    contentItem: Column {
        spacing: menu.theme.lg
        Item {
            width: parent.width
            height: menu.theme.target
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Workspaces")
                font.family: menu.theme.family
                font.pixelSize: menu.theme.title
                font.weight: Font.DemiBold
                color: menu.theme.text
            }
            TouchButton {
                objectName: "openStream"
                anchors.right: closeMenu.left
                anchors.rightMargin: menu.theme.md
                theme: menu.theme
                label: qsTr("Network video")
                onClicked: {
                    menu.close();
                    menu.configureStream();
                }
            }
            TouchButton {
                id: closeMenu
                anchors.right: parent.right
                label: qsTr("Close")
                symbol: menu.theme.icons.close
                theme: menu.theme
                iconOnly: true
                onClicked: menu.close()
            }
        }
        NavigationBar {
            width: parent.width
            theme: menu.theme
            labels: menu.labels
            symbols: menu.symbols
            selectedIndex: 0
            onSelected: index => {
                menu.close();
                menu.navigate(index);
            }
        }
        Rectangle {
            width: parent.width
            height: 1
            color: menu.theme.border
        }
        Flow {
            width: parent.width
            spacing: menu.theme.md
            TouchButton {
                objectName: "openTelemetry"
                label: qsTr("Telemetry")
                theme: menu.theme
                symbol: menu.theme.icons.gauge
                onClicked: {
                    menu.close();
                    menu.navigate(6);
                }
            }
            TouchButton {
                objectName: "openEngineering"
                label: qsTr("Engineering")
                theme: menu.theme
                symbol: menu.theme.icons.chip
                onClicked: {
                    menu.close();
                    menu.engineering();
                }
            }
            TouchButton {
                objectName: "launchSource"
                label: qsTr("Restart input")
                theme: menu.theme
                symbol: menu.theme.icons.refresh
                enabled: !menu.model.busy && !menu.model.library.busy
                onClicked: {
                    menu.close();
                    menu.model.defaultRequested();
                }
            }
            TouchButton {
                objectName: "patternSource"
                label: qsTr("Test pattern")
                theme: menu.theme
                symbol: menu.theme.icons.camera
                enabled: !menu.model.busy && !menu.model.library.busy
                onClicked: {
                    menu.close();
                    menu.model.patternRequested();
                }
            }
        }
        Text {
            visible: menu.model.busy
            text: qsTr("Source changes are locked until recording finishes.")
            color: menu.theme.titanium
            font.family: menu.theme.family
            font.pixelSize: menu.theme.body
        }
    }
}
