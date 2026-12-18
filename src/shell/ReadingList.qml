pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: panel
    required property Theme theme
    required property string heading
    required property list<string> labels
    required property list<string> values
    color: theme.recessed
    border.color: theme.border
    radius: theme.radius
    Flickable {
        anchors.fill: parent
        anchors.margins: panel.theme.md
        clip: true
        contentWidth: width
        contentHeight: details.height
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        Column {
            id: details
            width: parent.width - panel.theme.sm
            Text {
                text: panel.heading
                font.family: panel.theme.family
                font.pixelSize: panel.theme.title
                font.weight: Font.DemiBold
                color: panel.theme.text
                height: panel.theme.target
                verticalAlignment: Text.AlignVCenter
            }
            Repeater {
                model: panel.labels.length
                delegate: Item {
                    id: line
                    required property int index
                    width: details.width
                    height: Math.max(panel.theme.px(42), value.implicitHeight + panel.theme.md, caption.implicitHeight + panel.theme.md)
                    Rectangle {
                        width: parent.width
                        height: 1
                        color: panel.theme.border
                    }
                    Text {
                        id: caption
                        width: parent.width * 0.4
                        anchors.verticalCenter: parent.verticalCenter
                        wrapMode: Text.Wrap
                        text: panel.labels[line.index]
                        color: panel.theme.secondary
                        font.family: panel.theme.family
                        font.pixelSize: panel.theme.body
                    }
                    Text {
                        id: value
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width * 0.58
                        text: panel.values[line.index] || qsTr("Unavailable")
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        horizontalAlignment: Text.AlignRight
                        color: panel.theme.titanium
                        font.family: panel.theme.family
                        font.pixelSize: panel.theme.body
                        font.weight: Font.Medium
                    }
                }
            }
        }
    }
}
