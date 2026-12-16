pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import Arkabotics.Presentation

Flickable {
    id: view
    required property SettingsModel settings
    required property Theme theme
    required property bool resources
    readonly property bool savingPower: settings.choices[SettingsModel.Power] === 1
    clip: true
    contentWidth: width
    contentHeight: content.height
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}
    onResourcesChanged: contentY = 0

    Column {
        id: content
        width: view.width
        spacing: view.theme.sm
        OptionRow {
            visible: !view.resources
            option: SettingsModel.Motion
            title: qsTr("Animation quality")
            detail: qsTr("Button feedback and dialog entry")
            choices: [qsTr("Instant"), qsTr("Smooth")]
        }
        OptionRow {
            visible: !view.resources
            option: SettingsModel.Effects
            title: qsTr("Graphical effects")
            detail: qsTr("Background of the instrument strip")
            choices: [qsTr("Opaque"), qsTr("Translucent")]
        }
        OptionRow {
            visible: !view.resources
            option: SettingsModel.Overlay
            title: qsTr("Overlay detail")
            detail: qsTr("Decorative metric icons only")
            choices: [qsTr("Simple"), qsTr("Detailed")]
        }
        OptionRow {
            visible: !view.resources
            option: SettingsModel.BackendChoice
            title: qsTr("Graphics backend")
            detail: view.settings.softwareAllowed ? qsTr("Auto allows GPU acceleration. Software uses the CPU. Restart to change.") : qsTr("Software override unavailable. Platform renderer in use.")
            choices: [qsTr("Qt Auto"), qsTr("Software")]
        }
        OptionRow {
            visible: view.resources
            option: SettingsModel.Power
            title: qsTr("Power saving")
            detail: qsTr("Release idle resources and sample manually")
            choices: [qsTr("Off"), qsTr("On")]
        }
        OptionRow {
            visible: view.resources
            option: SettingsModel.Diagnostics
            title: qsTr("Device sampling")
            detail: qsTr("Refresh only while Setup is active")
            choices: [qsTr("Manual"), qsTr("5 s"), qsTr("1 s")]
        }
        OptionRow {
            visible: view.resources
            option: SettingsModel.Preview
            title: qsTr("Preview image cache")
            detail: qsTr("Choose what stays in memory outside View")
            choices: [qsTr("Release"), qsTr("Keep one")]
        }
        OptionRow {
            visible: view.resources
            option: SettingsModel.Workspace
            title: qsTr("Setup workspace")
            detail: qsTr("Choose what happens after leaving Setup")
            choices: [qsTr("Unload"), qsTr("Keep ready")]
        }
        OptionRow {
            visible: view.resources
            option: SettingsModel.Persistence
            title: qsTr("Hidden window")
            detail: qsTr("Qt retention request when hidden")
            choices: [qsTr("Release"), qsTr("Graphics"), qsTr("Full")]
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            font.family: view.theme.family
            font.pixelSize: view.theme.px(14)
            color: view.theme.secondary
            text: view.resources ? qsTr("Sampling stops outside Setup. Graph history and thumbnail caching are not available yet.") : qsTr("Refresh rate follows the display. Editing a setting selects Custom.")
        }
    }

    component OptionRow: Rectangle {
        id: row
        required property int option
        required property string title
        required property string detail
        required property list<string> choices
        readonly property bool limited: view.savingPower && option > SettingsModel.Power
        readonly property int current: view.settings.choices[option]
        width: content.width
        height: Math.max(view.theme.target + 2 * view.theme.sm, info.height + 2 * view.theme.sm)
        radius: view.theme.radius
        color: view.theme.recessed
        Column {
            id: info
            anchors.left: parent.left
            anchors.leftMargin: view.theme.lg
            anchors.right: group.left
            anchors.rightMargin: view.theme.sm
            anchors.verticalCenter: parent.verticalCenter
            spacing: view.theme.xs
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: row.title
                font.family: view.theme.family
                font.weight: Font.DemiBold
                font.pixelSize: view.theme.body
                color: view.theme.text
            }
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: row.limited ? qsTr("Managed by power saving") : row.detail
                font.family: view.theme.family
                font.pixelSize: view.theme.caption
                color: view.theme.secondary
            }
        }
        Row {
            id: group
            anchors.right: parent.right
            anchors.rightMargin: view.theme.md
            anchors.verticalCenter: parent.verticalCenter
            spacing: view.theme.xs
            Repeater {
                model: row.choices
                delegate: AbstractButton {
                    id: choice
                    required property int index
                    required property string modelData
                    objectName: "choice" + row.option + "_" + index
                    readonly property bool selected: row.current === index
                    text: modelData
                    width: Math.max(view.theme.px(72), contentItem.implicitWidth + 2 * view.theme.md)
                    height: view.theme.target
                    enabled: !view.settings.locked && !view.settings.resetOnly && !row.limited && (row.option !== SettingsModel.BackendChoice || index === 0 || view.settings.softwareAllowed)
                    opacity: enabled ? 1 : 0.56
                    Accessible.role: Accessible.RadioButton
                    Accessible.name: row.title + " " + text
                    Accessible.checked: selected
                    onClicked: view.settings.optionRequested(row.option, index)
                    background: Rectangle {
                        radius: view.theme.corner
                        color: choice.down ? view.theme.pressed : choice.selected ? view.theme.accentPanel : view.theme.panel
                        border.color: choice.visualFocus ? view.theme.focus : choice.selected ? view.theme.selected : view.theme.border
                    }
                    contentItem: Text {
                        text: choice.text
                        font.family: view.theme.family
                        font.weight: Font.DemiBold
                        font.pixelSize: view.theme.px(14)
                        color: choice.selected ? view.theme.selected : view.theme.text
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }
    }
}
