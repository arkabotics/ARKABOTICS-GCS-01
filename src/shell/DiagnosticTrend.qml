pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: trend
    required property Theme theme
    required property string label
    required property color ink
    required property var series

    Text {
        text: trend.label
        font.family: trend.theme.family
        font.pixelSize: trend.theme.body
        color: trend.theme.titanium
        height: trend.theme.px(32)
        verticalAlignment: Text.AlignVCenter
    }
    Text {
        anchors.right: parent.right
        text: trend.series.value
        font.family: trend.theme.family
        font.pixelSize: trend.theme.heading
        font.weight: Font.DemiBold
        color: trend.ink
    }
    Item {
        id: plot
        anchors.fill: parent
        anchors.topMargin: trend.theme.px(40)
        anchors.leftMargin: trend.theme.px(36)
        Repeater {
            model: 3
            delegate: Rectangle {
                required property int index
                height: 1
                width: plot.width
                y: Math.round(index * (plot.height - 1) / 2)
                color: trend.theme.border
            }
        }
        Repeater {
            model: 60
            delegate: Rectangle {
                required property int index
                readonly property int offset: index - 60 + trend.series.bars.length
                readonly property real value: offset < 0 || offset >= trend.series.bars.length ? -1 : trend.series.bars[offset]
                x: Math.floor(index * plot.width / 60)
                width: Math.max(1, Math.floor(plot.width / 60) - 1)
                anchors.bottom: plot.bottom
                height: Math.max(2, Math.round(plot.height * value))
                visible: value >= 0
                color: trend.ink
            }
        }
        Text {
            anchors.right: parent.left
            anchors.rightMargin: trend.theme.sm
            y: -height / 2
            text: trend.series.peak
            font.family: trend.theme.family
            font.pixelSize: trend.theme.caption
            color: trend.theme.secondary
        }
        Text {
            anchors.right: parent.left
            anchors.rightMargin: trend.theme.sm
            y: plot.height - height / 2
            text: "0"
            font.family: trend.theme.family
            font.pixelSize: trend.theme.caption
            color: trend.theme.secondary
        }
    }
}
