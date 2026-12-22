pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Arkabotics.Presentation

ColumnLayout {
    id: page
    objectName: "inputPage"
    required property Theme theme
    required property Window windowTarget
    property bool simulation: false
    spacing: theme.sm
    InputMonitor {
        id: observer
        objectName: "inputMonitor"
        target: page.visible && page.windowTarget.active ? page.windowTarget : null
    }
    WorkspaceTitle {
        theme: page.theme
        heading: qsTr("Local inputs")
        symbol: page.theme.icons.inputs
        note: page.simulation ? qsTr("Arrow keys · Simulated stick   /   Read only") : qsTr("Read only   /   Window coordinates   /   No key text retained")
    }
    RowLayout {
        spacing: page.theme.md
        Layout.fillWidth: true
        Layout.fillHeight: true
        Rectangle {
            id: pad
            objectName: "inputPad"
            color: page.theme.recessed
            radius: page.theme.radius
            border.color: page.theme.border
            clip: true
            Layout.fillWidth: true
            Layout.fillHeight: true
            Repeater {
                model: 15
                delegate: Rectangle {
                    required property int index
                    width: index < 10 ? 1 : pad.width
                    height: index < 10 ? pad.height : 1
                    x: index < 10 ? Math.round((index + 1) * pad.width / 11) : 0
                    y: index < 10 ? 0 : Math.round((index - 9) * pad.height / 6)
                    color: page.theme.border
                }
            }
            // Accept contacts only inside this inert test area. The monitor never consumes events.
            MultiPointTouchArea {
                anchors.fill: parent
                mouseEnabled: false
                maximumTouchPoints: 10
            }
            Item {
                anchors.fill: parent
                visible: observer.point.x >= 0 && pad.contains(marker.localPoint)
                Rectangle {
                    width: 1
                    height: parent.height
                    x: marker.x + marker.radius
                    color: page.theme.selected
                }
                Rectangle {
                    height: 1
                    width: parent.width
                    y: marker.y + marker.radius
                    color: page.theme.selected
                }
                Rectangle {
                    id: marker
                    objectName: "touchMarker"
                    readonly property point localPoint: pad.mapFromItem(page.windowTarget.contentItem, observer.point.x * page.windowTarget.width, observer.point.y * page.windowTarget.height)
                    x: localPoint.x - radius
                    y: localPoint.y - radius
                    width: page.theme.px(24)
                    height: width
                    radius: width / 2
                    color: observer.buttons || observer.contacts ? page.theme.selected : page.theme.canvas
                    border.color: page.theme.selected
                    border.width: 2
                }
            }
            Text {
                anchors.centerIn: parent
                visible: observer.point.x < 0
                text: qsTr("Move the pointer or touch the grid")
                color: page.theme.secondary
                font.family: page.theme.family
                font.pixelSize: page.theme.title
            }
        }
        ReadingList {
            theme: page.theme
            Layout.preferredWidth: page.width * 0.36
            Layout.fillHeight: true
            heading: observer.target ? observer.activity : qsTr("Inactive")
            labels: (page.simulation ? [qsTr("Sim stick")] : []).concat([qsTr("Window X"), qsTr("Window Y"), qsTr("Buttons held"), qsTr("Contacts"), qsTr("Keys held")])
            values: (page.simulation ? [observer.stick.x + ", " + observer.stick.y] : []).concat([observer.point.x < 0 ? "" : (observer.point.x * 100).toFixed(1) + " %", observer.point.y < 0 ? "" : (observer.point.y * 100).toFixed(1) + " %", String(observer.buttons), String(observer.contacts), String(observer.keys)])
        }
    }
}
