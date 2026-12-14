import QtQuick

Rectangle {
    id: root

    required property Theme theme
    required property string message
    required property bool critical
    readonly property color ink: critical ? theme.critical : theme.warning

    implicitHeight: Math.max(theme.target, description.implicitHeight + 2 * theme.sm)
    visible: message.length > 0
    color: theme.navigation
    Accessible.role: Accessible.AlertMessage
    Accessible.name: message
    Glyph {
        id: icon
        anchors.left: parent.left
        anchors.leftMargin: root.theme.xl
        anchors.verticalCenter: parent.verticalCenter
        size: root.theme.glyph
        path: root.theme.icons.warning
        ink: root.critical && root.theme.night ? root.theme.danger : root.ink
    }
    Text {
        id: description
        text: root.message
        textFormat: Text.PlainText
        font.pixelSize: root.theme.body
        font.family: root.theme.family
        font.weight: Font.DemiBold
        color: root.ink
        anchors.left: icon.right
        anchors.leftMargin: root.theme.md
        anchors.right: parent.right
        anchors.rightMargin: root.theme.xl
        anchors.verticalCenter: parent.verticalCenter
        wrapMode: Text.Wrap
    }
}
