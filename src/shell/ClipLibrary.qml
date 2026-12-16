pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Popup {
    id: library
    required property Theme theme
    required property LiveModel model
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: theme.px(560)
    padding: theme.xl
    background: Rectangle {
        color: library.theme.navigation
        radius: library.theme.radius
        border.color: library.theme.border
    }
    Overlay.modal: Rectangle {
        color: library.theme.scrim
    }
    contentItem: Column {
        spacing: library.theme.md
        Item {
            width: parent.width
            height: library.theme.target
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Media library")
                font.family: library.theme.family
                font.pixelSize: library.theme.heading
                font.weight: Font.DemiBold
                color: library.theme.text
            }
            TouchButton {
                objectName: "closeLibrary"
                anchors.right: parent.right
                theme: library.theme
                iconOnly: true
                symbol: library.theme.icons.close
                label: qsTr("Close library")
                onClicked: library.close()
            }
        }
        Text {
            width: parent.width
            text: library.model.busy ? qsTr("Playback is available after recording finishes.") : library.model.clips.length === 0 ? qsTr("No verified recordings this session.") : qsTr("Recent recordings from this session")
            color: library.theme.titanium
            font.family: library.theme.family
            font.pixelSize: library.theme.body
            wrapMode: Text.WordWrap
        }
        ListView {
            id: list
            objectName: "clipList"
            visible: count > 0
            width: parent.width
            height: Math.min(5, count) * (library.theme.target + spacing)
            clip: true
            spacing: library.theme.sm
            model: library.model.clips
            ScrollBar.vertical: ScrollBar {}
            delegate: TouchButton {
                required property int index
                required property string modelData
                objectName: "recentClip" + index
                width: list.width - library.theme.sm
                theme: library.theme
                symbol: library.theme.icons.play
                solid: true
                label: modelData
                enabled: !library.model.busy
                onClicked: {
                    library.close();
                    library.model.playRequested(index);
                }
            }
        }
        Text {
            width: parent.width
            text: library.model.directory
            color: library.theme.secondary
            textFormat: Text.PlainText
            font.family: library.theme.family
            font.pixelSize: library.theme.caption
            maximumLineCount: 2
            wrapMode: Text.WrapAnywhere
            elide: Text.ElideMiddle
        }
    }
}
