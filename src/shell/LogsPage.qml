pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Arkabotics.Presentation

ColumnLayout {
    id: page
    objectName: "logsPage"
    required property Theme theme
    required property SessionModel session
    required property EventModel journal
    signal showPosition
    property bool timeline: false
    property int minimumLevel: 0
    readonly property int current: timeline ? history.page : journal ? journal.page : 0
    readonly property int total: timeline ? history.pages : journal ? journal.pages : 0
    function turn(index: int): void {
        if (timeline)
            history.showPage(index);
        else if (journal)
            journal.showPage(index);
    }
    spacing: theme.sm
    HistoryModel {
        id: history
        objectName: "historyModel"
        table: true
        session: page.timeline ? page.session : null
    }
    WorkspaceTitle {
        theme: page.theme
        symbol: page.theme.icons.logs
        heading: qsTr("History")
        note: page.timeline ? qsTr("Select a row to pause and inspect on the map") : page.journal ? page.journal.status : qsTr("Event history unavailable")
        TouchButton {
            theme: page.theme
            objectName: "eventsTab"
            label: qsTr("Events")
            primary: !page.timeline
            onClicked: page.timeline = false
        }
        TouchButton {
            theme: page.theme
            objectName: "timelineTab"
            label: qsTr("Telemetry")
            primary: page.timeline
            onClicked: page.timeline = true
        }
    }
    RowLayout {
        Layout.fillWidth: true
        visible: !page.timeline
        spacing: page.theme.md
        Repeater {
            model: [qsTr("All levels"), qsTr("Warnings +"), qsTr("Errors")]
            delegate: TouchButton {
                required property int index
                required property string modelData
                objectName: "eventSeverity" + index
                theme: page.theme
                primary: page.minimumLevel === index
                label: modelData
                onClicked: {
                    page.minimumLevel = index;
                    if (page.journal)
                        page.journal.filter(index, recent.checked ? 60 : 0);
                }
            }
        }
        TouchButton {
            id: recent
            objectName: "eventTime"
            theme: page.theme
            checkable: true
            primary: checked
            label: qsTr("Last hour")
            onClicked: if (page.journal)
                page.journal.filter(page.minimumLevel, checked ? 60 : 0)
        }
        Item {
            Layout.fillWidth: true
        }
        TouchButton {
            theme: page.theme
            objectName: "eventCapture"
            label: page.journal && !page.journal.enabled ? qsTr("Resume logging") : qsTr("Pause logging")
            enabled: !!page.journal
            onClicked: page.journal.toggleRequested()
        }
    }
    RowLayout {
        visible: page.timeline
        Layout.fillWidth: true
        Text {
            text: qsTr("Find time")
            color: page.theme.titanium
            font.family: page.theme.family
            font.pixelSize: page.theme.body
        }
        Slider {
            id: lookup
            Layout.fillWidth: true
            Layout.preferredHeight: page.theme.target
            Accessible.name: qsTr("Find telemetry page")
            enabled: history.duration > 0
            to: Math.max(1, history.duration)
            value: history.rows.length ? history.rows[0].time : 0
            live: false
            onPressedChanged: if (!pressed && enabled)
                history.locate(Math.round(position * to))
        }
        Text {
            text: Math.round(lookup.position * lookup.to) + " ms"
            color: page.theme.selected
            font.family: page.theme.family
            font.pixelSize: page.theme.body
        }
    }
    Rectangle {
        Layout.fillHeight: true
        Layout.fillWidth: true
        color: page.theme.recessed
        border.color: page.theme.border
        radius: page.theme.radius
        Text {
            anchors.centerIn: parent
            visible: entries.count === 0
            text: page.timeline ? qsTr("Start simulation or load a telemetry CSV to inspect samples") : qsTr("No matching events")
            font.family: page.theme.family
            font.pixelSize: page.theme.body
            color: page.theme.secondary
        }
        ListView {
            id: entries
            objectName: "historyEntries"
            anchors.fill: parent
            anchors.margins: page.theme.sm
            clip: true
            model: page.timeline ? history.rows : page.journal ? page.journal.entries : []
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            onModelChanged: positionViewAtBeginning()
            delegate: AbstractButton {
                id: row
                required property var modelData
                required property int index
                readonly property bool isSample: modelData.sequence !== undefined
                objectName: "historyRow" + index
                width: entries.width
                height: page.theme.px(54)
                enabled: row.isSample
                Accessible.name: stamp.text + " " + description.text
                onClicked: {
                    history.review(index);
                    page.showPosition();
                }
                background: Rectangle {
                    color: row.down || row.visualFocus ? page.theme.pressed : "transparent"
                    Rectangle {
                        width: parent.width
                        height: 1
                        anchors.bottom: parent.bottom
                        color: page.theme.border
                    }
                }
                contentItem: RowLayout {
                    spacing: page.theme.xl
                    Text {
                        id: stamp
                        Layout.preferredWidth: page.theme.px(238)
                        text: row.isSample ? row.modelData.time + " ms" : row.modelData.time + " UTC"
                        font.family: page.theme.family
                        font.pixelSize: page.theme.body
                        color: page.theme.titanium
                    }
                    Text {
                        Layout.preferredWidth: page.theme.px(100)
                        text: row.isSample ? "#" + row.modelData.sequence : [qsTr("Info"), qsTr("Warning"), qsTr("Error")][row.modelData.severity]
                        color: row.isSample ? page.theme.selected : [page.theme.secondary, page.theme.warning, page.theme.critical][row.modelData.severity]
                        font.family: page.theme.family
                        font.pixelSize: page.theme.body
                    }
                    Text {
                        id: description
                        Layout.fillWidth: true
                        text: row.isSample ? row.modelData.position : row.modelData.title
                        elide: Text.ElideRight
                        font.family: page.theme.family
                        font.pixelSize: page.theme.body
                        color: page.theme.text
                    }
                    Text {
                        text: row.isSample ? qsTr("Map  ›") : row.modelData.offset
                        color: row.isSample ? page.theme.selected : page.theme.secondary
                        font.family: page.theme.family
                        font.pixelSize: page.theme.body
                    }
                }
            }
        }
    }
    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        spacing: page.theme.lg
        TouchButton {
            objectName: "historyPrev"
            theme: page.theme
            label: qsTr("Previous")
            symbol: page.theme.icons.back
            enabled: page.current > 0
            onClicked: page.turn(page.current - 1)
        }
        Text {
            text: (page.total ? page.current + 1 : 0) + "  /  " + page.total
            color: page.theme.text
            font.pixelSize: page.theme.body
            font.family: page.theme.family
        }
        TouchButton {
            objectName: "historyNext"
            theme: page.theme
            label: qsTr("Next")
            symbol: page.theme.icons.forward
            enabled: page.current + 1 < page.total
            onClicked: page.turn(page.current + 1)
        }
    }
    Component.onCompleted: if (journal)
        journal.filter(0, 0)
}
