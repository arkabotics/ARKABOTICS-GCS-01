pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Rectangle {
    id: panel
    required property Theme theme
    property bool sampling: true
    required property SettingsModel settings
    color: theme.recessed
    radius: theme.radius
    border.color: theme.border

    Flickable {
        id: scroll
        anchors.fill: parent
        anchors.margins: panel.theme.xs
        clip: true
        contentWidth: width
        contentHeight: details.height + 2 * panel.theme.md
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        Column {
            id: details
            x: panel.theme.md
            y: panel.theme.sm
            width: scroll.width - 2 * x
            spacing: panel.theme.xs
            Item {
                width: parent.width
                height: panel.theme.target
                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: panel.theme.sm
                    Glyph {
                        visible: scroll.contentY <= details.y
                        anchors.verticalCenter: parent.verticalCenter
                        size: panel.theme.glyph
                        ink: panel.theme.titanium
                        path: panel.theme.icons.chip
                    }
                    Text {
                        text: panel.sampling ? qsTr("Device") : qsTr("Device · Paused")
                        font.pixelSize: panel.theme.title
                        font.family: panel.theme.family
                        font.weight: Font.DemiBold
                        color: panel.theme.text
                    }
                }
                TouchButton {
                    theme: panel.theme
                    anchors.right: parent.right
                    iconOnly: true
                    objectName: "refreshHardware"
                    enabled: panel.sampling
                    visible: scroll.contentY <= details.y
                    label: qsTr("Refresh hardware readings")
                    symbol: panel.theme.icons.refresh
                    onClicked: panel.settings.refreshRequested()
                }
            }
            Repeater {
                model: [qsTr("CPU"), qsTr("Free / total RAM"), qsTr("Display"), qsTr("Renderer"), qsTr("GPU acceleration"), qsTr("Home free"), qsTr("Temperature"), qsTr("Video acceleration")]
                delegate: Item {
                    id: reading
                    required property string modelData
                    required property int index
                    width: details.width
                    height: Math.max(panel.theme.px(28), readingValue.implicitHeight, readingTitle.implicitHeight)
                    Text {
                        id: readingTitle
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width * 0.415
                        text: reading.modelData
                        wrapMode: Text.Wrap
                        font.family: panel.theme.family
                        font.pixelSize: panel.theme.px(14)
                        color: panel.theme.secondary
                    }
                    Text {
                        id: readingValue
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.right: parent.right
                        width: parent.width * 0.575
                        text: panel.settings.hardware[reading.index] || qsTr("Unavailable")
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        horizontalAlignment: Text.AlignRight
                        font.family: panel.theme.family
                        font.pixelSize: panel.theme.px(14)
                        color: panel.theme.text
                    }
                }
            }
            Item {
                width: 1
                height: panel.theme.sm
            }
            Rectangle {
                width: parent.width
                height: 1
                color: panel.theme.border
            }
            Item {
                width: 1
                height: panel.theme.sm
            }
            Text {
                text: qsTr("RECOMMENDED")
                font.family: panel.theme.family
                font.pixelSize: panel.theme.caption
                font.letterSpacing: 1
                font.weight: Font.DemiBold
                color: panel.theme.secondary
            }
            Text {
                objectName: "recommendedProfile"
                text: panel.settings.recommendedName
                font.family: panel.theme.family
                font.pixelSize: panel.theme.title
                font.weight: Font.DemiBold
                color: panel.theme.selected
            }
            Text {
                width: parent.width
                text: panel.settings.explanation
                wrapMode: Text.Wrap
                font.family: panel.theme.family
                font.pixelSize: panel.theme.px(14)
                color: panel.theme.titanium
            }
        }
    }
}
