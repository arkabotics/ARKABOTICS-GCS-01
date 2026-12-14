import QtQuick

Row {
    id: root

    required property Theme theme
    required property string label
    required property color ink
    property string symbol: ""
    spacing: theme.sm

    Glyph {
        visible: root.symbol !== ""
        anchors.verticalCenter: parent.verticalCenter
        size: root.theme.px(20)
        ink: root.ink
        path: root.symbol
    }
    Rectangle {
        visible: root.symbol === ""
        anchors.verticalCenter: parent.verticalCenter
        color: root.ink
        width: root.theme.sm
        height: width
        radius: width / 2
    }
    Text {
        anchors.verticalCenter: parent.verticalCenter
        text: root.label
        font.family: root.theme.family
        font.pixelSize: root.theme.body
        font.weight: Font.Medium
        color: root.ink
    }
}
