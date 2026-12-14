pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: root

    required property Theme theme
    required property int selectedIndex
    required property list<string> labels
    required property list<string> symbols
    signal selected(int index)

    implicitHeight: theme.navHeight
    color: theme.canvas
    Row {
        anchors.fill: parent
        Repeater {
            model: root.labels.length
            delegate: AbstractButton {
                id: tab
                required property int index
                readonly property bool active: root.selectedIndex === index
                readonly property color ink: active ? root.theme.selected : root.theme.titanium
                objectName: "nav" + index
                width: root.width / root.labels.length
                height: root.height
                text: root.labels[index]
                Accessible.role: Accessible.PageTab
                Accessible.name: text
                Accessible.selected: active
                onClicked: root.selected(index)

                background: Rectangle {
                    color: tab.down ? root.theme.panel : "transparent"
                    border.width: 2
                    border.color: tab.visualFocus ? root.theme.focus : "transparent"
                    radius: root.theme.radius
                }
                contentItem: Item {
                    Column {
                        anchors.centerIn: parent
                        spacing: root.theme.xs
                        Glyph {
                            anchors.horizontalCenter: parent.horizontalCenter
                            size: root.theme.px(26)
                            path: root.symbols[tab.index]
                            ink: tab.ink
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            font.family: root.theme.family
                            font.pixelSize: root.theme.body
                            font.weight: tab.active ? Font.Bold : Font.Medium
                            text: tab.text
                            color: tab.ink
                        }
                    }
                    Rectangle {
                        visible: tab.active
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: root.theme.sm
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: root.theme.px(38)
                        height: root.theme.px(3)
                        radius: height / 2
                        color: root.theme.gold
                    }
                }
            }
        }
    }
}
