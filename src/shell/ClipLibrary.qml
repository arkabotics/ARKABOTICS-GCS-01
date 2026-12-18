pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Arkabotics.Presentation

Popup {
    id: library
    required property Theme theme
    required property LiveModel model
    required property bool release
    readonly property LibraryModel catalog: model.library
    readonly property list<string> orders: [qsTr("Newest first"), qsTr("Oldest first"), qsTr("Largest first"), qsTr("File name")]
    property int order: 0
    function query(page: int, scan: bool) {
        catalog.browseRequested(search.text, order, page, scan, release);
    }
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    width: parent.width
    height: parent.height
    padding: 0
    background: Rectangle {
        color: library.theme.canvas
    }
    onAboutToShow: {
        model.refreshRequested();
        query(0, true);
    }
    onClosed: {
        delay.stop();
        catalog.hidden();
    }
    Connections {
        target: library.catalog
        function onPlaying() {
            library.close();
        }
    }
    Timer {
        id: delay
        interval: 220
        onTriggered: library.query(0, false)
    }

    contentItem: Item {
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: library.theme.lg
            spacing: library.theme.md
            RowLayout {
                Layout.fillWidth: true
                spacing: library.theme.md
                TouchButton {
                    objectName: "closeLibrary"
                    theme: library.theme
                    iconOnly: true
                    label: qsTr("Return to Live View")
                    symbol: library.theme.icons.back
                    onClicked: library.close()
                }
                Text {
                    text: qsTr("Media library")
                    font.family: library.theme.family
                    font.pixelSize: library.theme.heading
                    font.weight: Font.DemiBold
                    color: library.theme.text
                }
                Text {
                    text: library.catalog.total
                    font.family: library.theme.family
                    font.pixelSize: library.theme.title
                    color: library.theme.selected
                }
                Item {
                    Layout.fillWidth: true
                }
                CaptureStrip {
                    visible: library.model.busy
                    theme: library.theme
                    model: library.model
                    floating: true
                    compact: true
                }
                Glyph {
                    path: library.theme.icons.storage
                    size: library.theme.glyph
                    ink: library.theme.titanium
                }
                Column {
                    spacing: library.theme.sm
                    Text {
                        id: disk
                        text: library.catalog.space
                        color: library.theme.text
                        font.family: library.theme.family
                        font.pixelSize: library.theme.body
                    }
                    Rectangle {
                        width: disk.width
                        height: library.theme.xs
                        radius: height / 2
                        color: library.theme.border
                        Rectangle {
                            height: parent.height
                            width: parent.width * Math.max(0, library.catalog.used)
                            radius: parent.radius
                            color: library.catalog.used > 0.9 ? library.theme.warning : library.theme.gold
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: library.theme.md
                TextField {
                    id: search
                    objectName: "librarySearch"
                    Layout.preferredWidth: library.theme.px(404)
                    implicitHeight: library.theme.target
                    leftPadding: library.theme.lg
                    rightPadding: library.theme.target
                    color: library.theme.text
                    font.family: library.theme.family
                    font.pixelSize: library.theme.body
                    placeholderText: qsTr("Search file name or date (YYYY-MM-DD)")
                    placeholderTextColor: library.theme.secondary
                    maximumLength: 128
                    selectByMouse: true
                    onTextChanged: if (library.visible)
                        delay.restart()
                    onAccepted: {
                        delay.stop();
                        library.query(0, false);
                    }
                    background: Rectangle {
                        color: library.theme.navigation
                        radius: library.theme.radius
                        border.color: search.activeFocus ? library.theme.selected : library.theme.border
                    }
                    TouchButton {
                        anchors.right: parent.right
                        visible: search.text !== ""
                        theme: library.theme
                        label: qsTr("Clear search")
                        iconOnly: true
                        symbol: library.theme.icons.close
                        onClicked: search.clear()
                    }
                }
                Item {
                    Layout.fillWidth: true
                }
                TouchButton {
                    id: orderButton
                    objectName: "sortLibrary"
                    theme: library.theme
                    symbol: library.theme.icons.sort
                    label: library.orders[library.order]
                    onClicked: choices.open()
                    Popup {
                        id: choices
                        y: orderButton.height + library.theme.xs
                        x: orderButton.width - width
                        width: library.theme.px(210)
                        padding: library.theme.sm
                        modal: true
                        focus: true
                        background: Rectangle {
                            color: library.theme.navigation
                            border.color: library.theme.border
                            radius: library.theme.radius
                        }
                        contentItem: Column {
                            spacing: library.theme.xs
                            Repeater {
                                model: library.orders
                                delegate: TouchButton {
                                    required property int index
                                    required property string modelData
                                    objectName: "sortBy" + index
                                    theme: library.theme
                                    width: parent.width
                                    primary: index === library.order
                                    label: modelData
                                    onClicked: {
                                        choices.close();
                                        library.order = index;
                                        library.query(0, false);
                                    }
                                }
                            }
                        }
                    }
                }
                TouchButton {
                    objectName: "refreshLibrary"
                    theme: library.theme
                    label: qsTr("Refresh")
                    iconOnly: true
                    symbol: library.theme.icons.refresh
                    onClicked: library.query(0, true)
                }
            }
            Item {
                id: grid
                Layout.fillHeight: true
                Layout.fillWidth: true
                Repeater {
                    model: library.catalog.items
                    delegate: LibraryTile {
                        required property int index
                        required property var modelData
                        width: (grid.width - 2 * library.theme.md) / 3
                        height: (grid.height - library.theme.md) / 2
                        x: (index % 3) * (width + library.theme.md)
                        y: Math.floor(index / 3) * (height + library.theme.md)
                        slot: index
                        theme: library.theme
                        entry: modelData
                        available: !library.model.busy && !library.catalog.busy
                        onPlay: library.catalog.playRequested(modelData.key)
                        onOptions: {
                            actions.entry = modelData;
                            actions.open();
                        }
                    }
                }
                Column {
                    anchors.centerIn: parent
                    visible: !library.catalog.items.length
                    spacing: library.theme.lg
                    Glyph {
                        anchors.horizontalCenter: parent.horizontalCenter
                        path: library.theme.icons.library
                        size: library.theme.px(44)
                        ink: library.theme.titanium
                    }
                    Text {
                        text: library.catalog.busy ? qsTr("Reading recordings…") : library.catalog.failed ? qsTr("Library unavailable") : search.text ? qsTr("No matching videos") : qsTr("No recordings yet")
                        color: library.theme.text
                        font.family: library.theme.family
                        font.pixelSize: library.theme.title
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: library.theme.md
                Text {
                    objectName: "libraryMessage"
                    Layout.fillWidth: true
                    text: library.catalog.busy ? qsTr("Working…") : library.catalog.message || library.model.directory
                    textFormat: Text.PlainText
                    color: library.catalog.failed ? library.theme.critical : library.theme.titanium
                    font.family: library.theme.family
                    font.pixelSize: library.theme.body
                    elide: Text.ElideMiddle
                    maximumLineCount: 2
                    wrapMode: Text.Wrap
                }
                TouchButton {
                    objectName: "previousPage"
                    theme: library.theme
                    label: qsTr("Previous page")
                    symbol: library.theme.icons.back
                    iconOnly: true
                    enabled: library.catalog.page > 0 && !library.catalog.busy
                    onClicked: library.query(library.catalog.page - 1, false)
                }
                Text {
                    text: (library.catalog.pages ? library.catalog.page + 1 : 0) + "  /  " + library.catalog.pages
                    color: library.theme.text
                    font.family: library.theme.family
                    font.pixelSize: library.theme.body
                }
                TouchButton {
                    objectName: "nextPage"
                    theme: library.theme
                    label: qsTr("Next page")
                    symbol: library.theme.icons.forward
                    iconOnly: true
                    enabled: library.catalog.page + 1 < library.catalog.pages && !library.catalog.busy
                    onClicked: library.query(library.catalog.page + 1, false)
                }
            }
        }
    }
    LibraryActions {
        id: actions
        onConfirmRemoval: confirm.open()
        theme: library.theme
        model: library.model
    }
    ShellDialog {
        id: confirm
        objectName: "deletionDialog"
        theme: library.theme
        heading: qsTr("Delete recording?")
        description: qsTr("This permanently removes the original video from this device.\n\n%1").arg(actions.entry?.name ?? "")
        actionLabel: qsTr("Delete permanently")
        actionName: "confirmDeletion"
        onAccepted: library.catalog.deleteConfirmed(actions.entry.key)
    }
}
