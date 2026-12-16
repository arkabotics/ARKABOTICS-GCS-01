import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: root

    required property Theme theme
    required property string label
    property string symbol: ""
    property bool solid: false
    property bool primary: false
    property bool imageOverlay: false
    property bool iconOnly: false
    readonly property color ink: primary ? theme.goldInk : imageOverlay ? theme.overlayText : theme.text

    Accessible.name: label
    text: label
    implicitWidth: Math.max(theme.target, contentItem.implicitWidth + 2 * horizontalPadding)
    implicitHeight: theme.target
    horizontalPadding: iconOnly ? 0 : theme.lg
    opacity: enabled ? 1 : 0.45

    background: Rectangle {
        radius: root.theme.radius
        border.color: root.visualFocus ? root.theme.focus : "transparent"
        border.width: 2
        color: root.primary ? root.theme.gold : root.imageOverlay ? root.theme.overImage : root.down ? root.theme.pressed : root.iconOnly ? "transparent" : root.theme.panel
        opacity: root.down ? 0.78 : 1
        Behavior on opacity {
            enabled: root.theme.animationsEnabled
            NumberAnimation {
                duration: root.theme.pressMs
            }
        }
    }

    contentItem: Item {
        implicitWidth: parts.implicitWidth
        implicitHeight: parts.implicitHeight
        Row {
            id: parts
            anchors.centerIn: parent
            spacing: root.theme.sm
            Glyph {
                visible: root.symbol !== ""
                anchors.verticalCenter: parent.verticalCenter
                size: root.iconOnly ? root.theme.glyph : root.theme.px(18)
                path: root.symbol
                ink: root.ink
                solid: root.solid
            }
            Text {
                visible: !root.iconOnly
                anchors.verticalCenter: parent.verticalCenter
                text: root.label
                font.family: root.theme.family
                font.pixelSize: root.theme.body
                font.weight: Font.DemiBold
                color: root.ink
            }
        }
    }
}
