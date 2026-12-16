import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: button
    required property Theme theme
    required property string label
    required property string symbol
    property bool inset: false
    property bool marked: false
    Accessible.name: label
    text: label
    implicitWidth: theme.px(52)
    implicitHeight: implicitWidth
    opacity: enabled ? 1 : 0.5
    background: Rectangle {
        color: button.down ? button.theme.videoPressed : button.inset ? "transparent" : button.theme.videoPlate
        radius: button.inset ? button.theme.radius : width / 2
        border.color: button.visualFocus ? button.theme.focus : "transparent"
        border.width: 2
    }
    contentItem: Item {
        Glyph {
            anchors.centerIn: parent
            size: button.theme.glyph
            ink: button.marked ? button.theme.gold : button.theme.overlayText
            path: button.symbol
        }
    }
}
