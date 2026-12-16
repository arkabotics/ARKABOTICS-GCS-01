import QtQuick

Item {
    id: root

    required property Theme theme
    required property string label
    required property string symbol
    required property string reading
    required property string unit
    property bool divider: false

    implicitHeight: theme.stripHeight - 2 * theme.sm
    Accessible.role: Accessible.StaticText
    Accessible.name: label + " " + (reading ? reading + " " + unit : qsTr("Unavailable"))

    Rectangle {
        visible: root.divider
        width: 1
        height: parent.height - 2 * root.theme.md
        anchors.verticalCenter: parent.verticalCenter
        color: root.theme.rule
    }
    Column {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: root.theme.compact ? root.theme.lg : root.theme.px(32)
        anchors.rightMargin: root.theme.lg
        anchors.verticalCenter: parent.verticalCenter
        spacing: root.theme.xs
        Row {
            spacing: root.theme.sm
            Glyph {
                visible: root.theme.detailed
                size: root.theme.px(19)
                path: root.symbol
                ink: root.theme.titanium
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: root.label.toUpperCase()
                font.family: root.theme.family
                font.pixelSize: root.theme.caption
                font.weight: Font.DemiBold
                font.letterSpacing: root.theme.px(1)
                color: root.theme.titanium
            }
        }
        Item {
            width: parent.width
            height: root.theme.px(43)
            Text {
                id: value
                objectName: "value"
                width: parent.width - unitText.implicitWidth - root.theme.sm
                height: parent.height
                text: root.reading || "—"
                textFormat: Text.PlainText
                color: root.theme.text
                font.family: root.theme.family
                font.pixelSize: root.theme.reading
                font.weight: Font.DemiBold
                minimumPixelSize: root.theme.body
                fontSizeMode: Text.HorizontalFit
                verticalAlignment: Text.AlignVCenter
            }
            Text {
                id: unitText
                anchors.baseline: value.baseline
                x: value.contentWidth + (root.unit === "°" ? 0 : root.theme.sm)
                text: root.unit
                color: root.theme.titanium
                font.family: root.theme.family
                font.pixelSize: root.unit === "°" ? root.theme.reading : root.theme.title
                font.weight: Font.Medium
            }
        }
    }
}
