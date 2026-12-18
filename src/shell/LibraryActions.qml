pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Arkabotics.Presentation

Popup {
    id: actions
    required property Theme theme
    required property LiveModel model
    property var entry: null
    property bool copying: false
    signal confirmRemoval
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: theme.px(560)
    padding: theme.xl
    onAboutToShow: {
        copying = false;
        folder.text = model.library.exportFolder;
    }
    background: Rectangle {
        color: actions.theme.navigation
        radius: actions.theme.radius
        border.color: actions.theme.border
    }
    Overlay.modal: Rectangle {
        color: actions.theme.scrim
    }
    contentItem: ColumnLayout {
        spacing: actions.theme.lg
        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: actions.copying ? qsTr("Export video") : actions.entry?.owned ? qsTr("Recording details") : qsTr("Local video")
                font.family: actions.theme.family
                font.pixelSize: actions.theme.title
                font.bold: true
                color: actions.theme.text
            }
            TouchButton {
                theme: actions.theme
                label: qsTr("Close")
                iconOnly: true
                symbol: actions.theme.icons.close
                onClicked: actions.close()
            }
        }
        Text {
            Layout.fillWidth: true
            text: actions.entry?.name ?? ""
            textFormat: Text.PlainText
            wrapMode: Text.WrapAnywhere
            maximumLineCount: 3
            elide: Text.ElideMiddle
            font.family: actions.theme.family
            font.pixelSize: actions.theme.body
            color: actions.theme.text
        }
        Text {
            Layout.fillWidth: true
            text: actions.copying ? qsTr("Enter an existing local folder. Files are never overwritten.") : actions.entry?.issue || (actions.entry?.owned ? qsTr("Recorded by Arkabotics") : qsTr("Date from last modification. This file is protected from deletion."))
            wrapMode: Text.WordWrap
            color: actions.theme.titanium
            font.family: actions.theme.family
            font.pixelSize: actions.theme.body
        }
        TextField {
            id: folder
            objectName: "exportFolder"
            visible: actions.copying
            Layout.fillWidth: true
            implicitHeight: actions.theme.target
            color: actions.theme.text
            font.pixelSize: actions.theme.body
            selectByMouse: true
            Accessible.name: qsTr("Destination folder")
            background: Rectangle {
                color: actions.theme.panel
                border.color: folder.activeFocus ? actions.theme.gold : actions.theme.border
                radius: actions.theme.corner
            }
        }
        RowLayout {
            Layout.fillWidth: true
            enabled: !actions.model.busy && !actions.model.library.busy && !actions.entry?.issue
            TouchButton {
                objectName: "deleteClip"
                visible: !actions.copying && !!actions.entry?.owned
                theme: actions.theme
                label: qsTr("Delete")
                symbol: actions.theme.icons.trash
                onClicked: {
                    actions.close();
                    actions.confirmRemoval();
                }
            }
            Item {
                Layout.fillWidth: true
            }
            TouchButton {
                objectName: "exportClip"
                theme: actions.theme
                primary: true
                label: actions.copying ? qsTr("Save copy") : qsTr("Export")
                symbol: actions.theme.icons.exportFile
                enabled: !actions.copying || folder.text.length > 0
                onClicked: {
                    if (!actions.copying) {
                        actions.copying = true;
                        folder.forceActiveFocus();
                    } else {
                        actions.close();
                        actions.model.library.exportRequested(actions.entry.key, folder.text);
                    }
                }
            }
        }
    }
}
