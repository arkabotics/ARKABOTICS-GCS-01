pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Popup {
    id: root
    required property Theme theme
    required property string heading
    required property string description
    property string actionLabel: ""
    property string actionName: "dialogAction"
    signal accepted

    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    padding: theme.xl
    width: theme.dialogWidth
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    Overlay.modal: Rectangle {
        color: root.theme.scrim
    }
    background: Rectangle {
        color: root.theme.navigation
        radius: root.theme.radius
        border.color: root.theme.border
    }
    enter: Transition {
        enabled: root.theme.animationsEnabled
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: root.theme.popupMs
        }
    }

    contentItem: ColumnLayout {
        spacing: root.theme.lg
        Text {
            Layout.fillWidth: true
            text: root.heading
            font.family: root.theme.family
            font.pixelSize: root.theme.title
            font.weight: Font.Bold
            color: root.theme.text
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            text: root.description
            textFormat: Text.PlainText
            font.family: root.theme.family
            font.pixelSize: root.theme.body
            lineHeight: 1.4
            color: root.theme.titanium
            wrapMode: Text.Wrap
            maximumLineCount: 8
            elide: Text.ElideRight
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: root.theme.sm
            TouchButton {
                objectName: root.actionName
                visible: root.actionLabel !== ""
                theme: root.theme
                label: root.actionLabel
                onClicked: {
                    root.close();
                    root.accepted();
                }
            }
            Item {
                Layout.fillWidth: true
            }
            TouchButton {
                objectName: "dialogClose"
                theme: root.theme
                primary: true
                label: qsTr("Close")
                onClicked: root.close()
            }
        }
    }
}
