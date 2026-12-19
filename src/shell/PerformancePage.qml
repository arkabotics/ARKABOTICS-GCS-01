pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Item {
    id: page
    objectName: "performancePage"
    required property Theme theme
    required property SettingsModel settings
    property int tab: 0

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: page.theme.md
        anchors.rightMargin: page.theme.md
        spacing: page.theme.sm

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: page.theme.target
            spacing: page.theme.md
            Glyph {
                path: page.theme.icons.tune
                ink: page.theme.selected
                size: page.theme.glyph
            }
            Text {
                text: qsTr("Performance & graphics")
                font.family: page.theme.family
                font.pixelSize: page.theme.heading
                font.weight: Font.DemiBold
                color: page.theme.text
                Layout.fillWidth: true
            }
            Rectangle {
                implicitWidth: page.theme.px(8)
                implicitHeight: implicitWidth
                radius: width / 2
                color: page.theme.good
            }
            Text {
                text: qsTr("Active")
                color: page.theme.secondary
                font.family: page.theme.family
                font.pixelSize: page.theme.body
            }
            Text {
                objectName: "activeProfile"
                text: page.settings.activeName
                color: page.theme.text
                font.family: page.theme.family
                font.pixelSize: page.theme.body
                font.weight: Font.DemiBold
            }
        }

        RowLayout {
            Layout.fillHeight: true
            Layout.fillWidth: true
            spacing: page.theme.lg
            DevicePanel {
                // Read the outer size, so the row does not invalidate itself during layout.
                Layout.preferredWidth: Math.round((page.width - 2 * page.theme.md) * 0.335)
                Layout.fillHeight: true
                theme: page.theme
                settings: page.settings
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: page.theme.sm

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: page.theme.target
                    color: page.theme.recessed
                    radius: page.theme.radius
                    Row {
                        id: tabs
                        anchors.fill: parent
                        Repeater {
                            model: [qsTr("Profile"), qsTr("Rendering"), qsTr("Resources"), qsTr("About")]
                            delegate: AbstractButton {
                                id: button
                                required property int index
                                required property string modelData
                                objectName: "settingsTab" + index
                                readonly property bool selected: page.tab === index
                                width: tabs.width / 4
                                height: tabs.height
                                text: modelData
                                Accessible.role: Accessible.PageTab
                                Accessible.selected: selected
                                onClicked: page.tab = index
                                background: Rectangle {
                                    color: button.down ? page.theme.pressed : button.selected ? page.theme.panel : "transparent"
                                    radius: page.theme.radius
                                    border.color: button.visualFocus ? page.theme.focus : "transparent"
                                    Rectangle {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        anchors.bottom: parent.bottom
                                        height: page.theme.px(3)
                                        radius: height / 2
                                        width: page.theme.px(38)
                                        color: page.theme.selected
                                        visible: button.selected
                                    }
                                }
                                contentItem: Text {
                                    text: button.text
                                    color: button.selected ? page.theme.selected : page.theme.titanium
                                    font.family: page.theme.family
                                    font.pixelSize: page.theme.body
                                    font.weight: Font.DemiBold
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                }

                Loader {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: 1
                    Layout.minimumHeight: 1
                    sourceComponent: page.tab === 0 ? profiles : page.tab === 3 ? about : options
                }
                Component {
                    id: about
                    ReadingList {
                        objectName: "aboutPanel"
                        theme: page.theme
                        heading: qsTr("ARKABOTICS GCS-01")
                        labels: [qsTr("Application version"), qsTr("Qt runtime"), qsTr("Kernel"), qsTr("CPU architecture"), qsTr("Qt build ABI")]
                        values: page.settings.systemInfo
                    }
                }
                Component {
                    id: profiles
                    ProfileList {
                        theme: page.theme
                        settings: page.settings
                    }
                }
                Component {
                    id: options
                    PerformanceOptions {
                        theme: page.theme
                        settings: page.settings
                        resources: page.tab === 2
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: page.theme.target + page.theme.sm
            spacing: page.theme.md
            TouchButton {
                objectName: "restoreDefaults"
                theme: page.theme
                label: qsTr("Restore defaults")
                symbol: page.theme.icons.refresh
                enabled: !page.settings.locked
                onClicked: page.settings.defaultsRequested()
            }
            Text {
                objectName: "settingsStatus"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                wrapMode: Text.Wrap
                font.family: page.theme.family
                font.pixelSize: page.theme.px(14)
                color: page.settings.warning || page.settings.restart ? page.theme.warning : page.theme.secondary
                text: page.settings.message + (page.settings.restart ? qsTr("  ·  Restart required for renderer") : "")
            }
            TouchButton {
                objectName: "discardSettings"
                theme: page.theme
                label: qsTr("Discard")
                enabled: page.settings.canDiscard && !page.settings.locked
                onClicked: page.settings.discardRequested()
            }
            TouchButton {
                objectName: "applySettings"
                theme: page.theme
                primary: true
                label: page.settings.busy ? qsTr("Saving…") : qsTr("Apply changes")
                symbol: page.theme.icons.check
                enabled: !page.settings.locked && page.settings.dirty
                onClicked: page.settings.applyRequested()
            }
        }
    }
}
