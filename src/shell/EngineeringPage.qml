pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Arkabotics.Presentation

Rectangle {
    id: page
    objectName: "engineeringPage"
    required property Theme theme
    required property LiveModel live
    required property Item preview
    readonly property DiagnosticsModel monitor: live.diagnostics
    readonly property var dataSet: monitor.reading
    signal back
    signal record
    color: theme.canvas

    Rectangle {
        id: toolbar
        width: parent.width
        height: page.theme.headerHeight
        color: page.theme.navigation
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: page.theme.xl
            anchors.rightMargin: page.theme.xl
            spacing: page.theme.md
            TouchButton {
                objectName: "exitEngineering"
                theme: page.theme
                label: qsTr("Live View")
                symbol: page.theme.icons.back
                onClicked: page.back()
            }
            Text {
                Layout.leftMargin: page.theme.sm
                text: qsTr("Engineering")
                color: page.theme.text
                font.family: page.theme.family
                font.pixelSize: page.theme.heading
                font.weight: Font.DemiBold
            }
            StatusIndicator {
                theme: page.theme
                label: !page.monitor.active ? qsTr("Stopped") : page.monitor.interval ? qsTr("Every %1 s").arg(page.monitor.interval / 1000) : qsTr("Manual")
                ink: page.monitor.active ? page.theme.good : page.theme.secondary
            }
            Item {
                Layout.fillWidth: true
            }
            TouchButton {
                objectName: "sampleDiagnostics"
                label: qsTr("Sample")
                symbol: page.theme.icons.refresh
                theme: page.theme
                enabled: page.monitor.active && !page.monitor.collecting
                onClicked: page.monitor.sampleRequested()
            }
            TouchButton {
                objectName: "toggleDiagnostics"
                label: page.monitor.active ? qsTr("Stop run") : qsTr("New run")
                theme: page.theme
                enabled: page.monitor.active || (!page.monitor.collecting && !page.monitor.exporting)
                onClicked: page.monitor.toggleRequested()
            }
            TouchButton {
                objectName: "exportDiagnostics"
                label: page.monitor.exporting ? qsTr("Writing…") : qsTr("Export JSON")
                theme: page.theme
                primary: true
                symbol: page.theme.icons.exportFile
                enabled: !page.monitor.exporting && !!page.dataSet.count
                onClicked: page.monitor.exportRequested()
            }
        }
    }
    ColumnLayout {
        id: traces
        x: page.preview.x
        y: page.preview.y + page.preview.height + page.theme.sm
        width: page.preview.width
        height: footer.y - y - page.theme.xl
        spacing: page.theme.sm
        RowLayout {
            Layout.fillWidth: true
            Column {
                Layout.fillWidth: true
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: page.live.sourceLabel + (page.live.busy ? "   •   " + page.live.timerText : "")
                    color: page.live.busy ? page.theme.critical : page.theme.text
                    font.family: page.theme.family
                    font.pixelSize: page.theme.body
                    font.weight: Font.DemiBold
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: page.live.sourceMessage || (page.live.resolution + "  ·  " + page.live.rate)
                    color: page.live.sourceFault ? page.theme.critical : page.theme.secondary
                    font.family: page.theme.family
                    font.pixelSize: page.theme.caption
                }
            }
            TouchButton {
                objectName: "engineeringRecord"
                theme: page.theme
                label: page.live.canStop ? qsTr("Stop") : page.live.busy ? page.live.recordLabel : qsTr("Record")
                enabled: page.live.canStop || (!page.live.busy && !page.live.library.busy && page.live.running && page.live.space !== "" && !page.live.storageMessage && !page.live.sourceMessage)
                onClicked: {
                    if (page.live.canStop)
                        page.live.stopRequested();
                    else
                        page.record();
                }
            }
        }
        Repeater {
            model: page.dataSet.count ? 2 : 0
            delegate: DiagnosticTrend {
                required property int index
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: page.theme.xs
                series: (index ? page.dataSet.cpu : page.dataSet.fps) || ({
                        bars: [],
                        peak: "",
                        value: ""
                    })
                label: index ? qsTr("CPU  ·  % of one core") : qsTr("Presented  ·  FPS ≈")
                theme: page.theme
                ink: index ? page.theme.good : page.theme.selected
            }
        }
        Item {
            visible: !page.dataSet.count
            Layout.fillHeight: true
        }
    }

    DiagnosticTable {
        anchors.left: traces.right
        anchors.leftMargin: page.theme.px(32)
        anchors.right: parent.right
        anchors.rightMargin: page.theme.xl
        anchors.top: toolbar.bottom
        anchors.topMargin: page.theme.lg
        anchors.bottom: footer.top
        anchors.bottomMargin: page.theme.sm
        theme: page.theme
        monitor: page.monitor
    }

    Rectangle {
        id: footer
        anchors.bottom: parent.bottom
        width: parent.width
        height: page.theme.target
        color: page.theme.navigation
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: page.theme.xl
            anchors.rightMargin: page.theme.xl
            spacing: page.theme.lg
            Text {
                text: page.dataSet.count ? qsTr("Last sample  %1    /    %2 of 60").arg(page.dataSet.time).arg(page.dataSet.count) : qsTr("Waiting for sample")
                color: page.theme.titanium
                font.family: page.theme.family
                font.pixelSize: page.theme.caption
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                text: page.monitor.error || (page.live.recordFailed ? page.live.recordNotice : "") || page.monitor.path || (page.monitor.active ? qsTr("Collection continues in Live View. Stop run to freeze the report.") : qsTr("New run clears the current sample history."))
                color: page.monitor.error || page.live.recordFailed ? page.theme.critical : page.monitor.path ? page.theme.good : page.theme.secondary
                font.family: page.theme.family
                font.pixelSize: page.theme.caption
            }
        }
    }
}
