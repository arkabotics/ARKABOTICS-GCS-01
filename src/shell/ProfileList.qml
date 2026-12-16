pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Flickable {
    id: list
    required property SettingsModel settings
    required property Theme theme
    readonly property list<string> labels: [qsTr("Auto"), qsTr("Efficiency"), qsTr("Balanced"), qsTr("High Performance"), qsTr("Custom")]
    readonly property list<string> descriptions: [qsTr("Use the startup recommendation for this device."), qsTr("Release idle resources and skip decorative motion."), qsTr("Keep standard effects and the preview in memory."), qsTr("Keep visited panels and graphics ready for a quick return."), qsTr("Fine-tune rendering and resource use in the tabs above.")]
    readonly property list<string> icons: [theme.icons.chip, theme.icons.leaf, theme.icons.balance, theme.icons.gauge, theme.icons.tune]

    clip: true
    contentWidth: width
    contentHeight: stack.height
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    Column {
        id: stack
        width: list.width
        spacing: list.theme.sm
        Repeater {
            model: list.labels.length
            delegate: AbstractButton {
                id: entry
                required property int index
                readonly property bool selected: list.settings.profile === index
                objectName: "profile" + index
                enabled: !list.settings.locked && !list.settings.resetOnly
                width: stack.width
                height: Math.max(list.theme.px(68), (list.height - 4 * stack.spacing) / 5, copy.implicitHeight + 2 * list.theme.sm)
                text: list.labels[index]
                Accessible.role: Accessible.RadioButton
                Accessible.checked: selected
                Accessible.description: list.descriptions[index]
                onClicked: list.settings.profileRequested(index)
                background: Rectangle {
                    radius: list.theme.radius
                    color: entry.down ? list.theme.pressed : entry.selected ? list.theme.accentPanel : list.theme.recessed
                    border.color: entry.visualFocus ? list.theme.focus : entry.selected ? list.theme.selected : list.theme.border
                }
                contentItem: Item {
                    Glyph {
                        id: icon
                        // Software Shape rendering can paint beyond a Flickable clip.
                        readonly property real viewportY: entry.y + (entry.height - height) / 2 - list.contentY
                        visible: viewportY >= 0 && viewportY + height <= list.height
                        anchors.left: parent.left
                        anchors.leftMargin: list.theme.xl
                        anchors.verticalCenter: parent.verticalCenter
                        size: list.theme.px(26)
                        path: list.icons[entry.index]
                        ink: entry.selected ? list.theme.selected : list.theme.titanium
                    }
                    Column {
                        id: copy
                        anchors.left: icon.right
                        anchors.right: radio.left
                        anchors.leftMargin: list.theme.lg
                        anchors.rightMargin: list.theme.sm
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: list.theme.px(2)
                        Text {
                            text: entry.text
                            font.family: list.theme.family
                            font.pixelSize: list.theme.px(17)
                            font.weight: Font.DemiBold
                            color: entry.selected ? list.theme.selected : list.theme.text
                        }
                        Text {
                            text: list.descriptions[entry.index]
                            width: parent.width
                            wrapMode: Text.Wrap
                            font.family: list.theme.family
                            font.pixelSize: list.theme.px(14)
                            color: list.theme.secondary
                        }
                    }
                    Rectangle {
                        id: radio
                        anchors.right: parent.right
                        anchors.rightMargin: list.theme.xl
                        anchors.verticalCenter: parent.verticalCenter
                        width: list.theme.px(21)
                        height: width
                        radius: width / 2
                        border.width: 2
                        border.color: entry.selected ? list.theme.selected : list.theme.secondary
                        color: "transparent"
                        Rectangle {
                            anchors.centerIn: parent
                            width: list.theme.px(11)
                            height: width
                            radius: width / 2
                            color: list.theme.selected
                            visible: entry.selected
                        }
                    }
                }
            }
        }
    }
}
