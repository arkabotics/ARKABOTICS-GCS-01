pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Item {
    id: table
    required property Theme theme
    required property DiagnosticsModel monitor
    readonly property var dataSet: monitor.reading
    property int tab: 0
    // A new snapshot replaces both lists. Repeat their sizes so unchanged rows keep their cells.
    readonly property var timingRows: tab === 0 ? dataSet.timings || [] : []
    readonly property var fieldRows: (tab === 0 ? dataSet.overview : dataSet.details) || []
    readonly property int line: Math.max(theme.px(36), Math.floor((body.height - theme.px(148)) / 8))

    component Cell: Text {
        font.family: table.theme.family
        font.pixelSize: table.theme.body
        font.features: ({
                "tnum": 1
            })
        textFormat: Text.PlainText
        color: table.theme.text
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        elide: Text.ElideRight
    }
    Row {
        id: tabs
        spacing: table.theme.sm
        Repeater {
            model: [qsTr("Performance"), qsTr("System & media"), qsTr("Events")]
            delegate: TouchButton {
                required property int index
                required property string modelData
                objectName: "diagnosticTab" + index
                label: modelData
                theme: table.theme
                primary: table.tab === index
                onClicked: table.tab = index
            }
        }
    }
    Cell {
        anchors.right: parent.right
        anchors.verticalCenter: tabs.verticalCenter
        visible: !table.theme.compact && !!table.dataSet.count
        text: qsTr("Session  %1").arg(table.dataSet.session || "—")
        color: table.theme.secondary
    }
    Flickable {
        id: body
        anchors.top: tabs.bottom
        anchors.topMargin: table.theme.md
        anchors.bottom: parent.bottom
        width: parent.width
        visible: table.tab !== 2
        clip: true
        contentHeight: rows.height
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        Column {
            id: rows
            width: body.width - table.theme.sm
            visible: !!table.dataSet.count
            Item {
                visible: table.tab === 0
                width: parent.width
                height: table.line
                Row {
                    anchors.fill: parent
                    Repeater {
                        model: [qsTr("Timing  /  ms"), qsTr("Samples"), "p50", "p95", "p99"]
                        delegate: Cell {
                            required property int index
                            required property string modelData
                            width: rows.width * (index ? 0.15 : 0.4)
                            height: table.line
                            horizontalAlignment: index ? Text.AlignRight : Text.AlignLeft
                            text: modelData
                            color: table.theme.secondary
                            font.pixelSize: table.theme.caption
                            font.weight: Font.DemiBold
                        }
                    }
                }
            }
            Repeater {
                model: table.timingRows.length
                delegate: Row {
                    id: metric
                    required property int index
                    readonly property var rowData: table.timingRows[index] || ({})
                    objectName: "diagnosticTiming" + index
                    Repeater {
                        model: ["name", "n", "median", "high", "tail"]
                        delegate: Cell {
                            required property int index
                            required property string modelData
                            width: rows.width * (index ? 0.15 : 0.4)
                            height: table.line
                            text: metric.rowData[modelData] || ""
                            horizontalAlignment: index ? Text.AlignRight : Text.AlignLeft
                            color: index === 1 ? table.theme.secondary : table.theme.text
                            font.weight: index === 0 ? Font.Medium : Font.Normal
                        }
                    }
                }
            }
            Cell {
                visible: table.tab === 0
                width: parent.width
                height: table.theme.px(48)
                horizontalAlignment: Text.AlignLeft
                text: qsTr("Latest 60 s  ·  Up to 2,048 samples per series  ·  ≈ Estimate  ·  — Unavailable")
                color: table.theme.secondary
                font.pixelSize: table.theme.caption
            }
            Rectangle {
                width: parent.width
                height: 1
                color: table.theme.border
            }
            Grid {
                columns: 2
                columnSpacing: table.theme.xl
                topPadding: table.theme.md
                Repeater {
                    model: table.fieldRows.length
                    delegate: Item {
                        id: pair
                        required property int index
                        readonly property var rowData: table.fieldRows[index] || ({})
                        objectName: "diagnosticField" + index
                        width: (rows.width - table.theme.xl) / 2
                        height: table.tab === 0 ? table.line + table.theme.px(18) : table.theme.px(49)
                        Cell {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft
                            objectName: "diagnosticFieldName" + pair.index
                            text: pair.rowData.name || ""
                            color: table.theme.secondary
                            font.pixelSize: table.theme.caption
                        }
                        Cell {
                            y: table.theme.px(19)
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft
                            objectName: "diagnosticFieldValue" + pair.index
                            text: pair.rowData.value || ""
                            font.pixelSize: table.tab === 0 ? table.theme.title : table.theme.body
                            font.weight: Font.Medium
                        }
                    }
                }
            }
            Cell {
                visible: table.tab === 1
                width: parent.width
                height: table.theme.px(44)
                horizontalAlignment: Text.AlignLeft
                text: qsTr("¹ Advertised by the plugin registry. Device support is unverified.")
                color: table.theme.secondary
                font.pixelSize: table.theme.caption
            }
        }
    }
    ListView {
        id: events
        anchors.fill: body
        visible: table.tab === 2
        clip: true
        model: visible ? table.monitor.events : []
        ScrollBar.vertical: ScrollBar {}
        delegate: Item {
            id: eventRow
            required property var modelData
            width: events.width
            height: table.theme.px(62)
            Cell {
                text: eventRow.modelData.time
                height: parent.height
                color: table.theme.selected
            }
            Cell {
                x: table.theme.px(110)
                text: eventRow.modelData.component + "   ·   " + eventRow.modelData.phase
                height: eventRow.modelData.error ? parent.height / 2 : parent.height
            }
            Cell {
                x: table.theme.px(110)
                y: parent.height / 2
                text: eventRow.modelData.error
                color: table.theme.critical
                font.pixelSize: table.theme.caption
            }
            Cell {
                anchors.right: parent.right
                anchors.rightMargin: table.theme.md
                height: parent.height
                text: "#" + eventRow.modelData.session
                color: table.theme.secondary
            }
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: table.theme.border
            }
        }
    }
    Connections {
        target: table
        function onTabChanged(): void {
            body.contentY = 0;
        }
    }
}
