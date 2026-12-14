import QtQuick

Rectangle {
    id: root

    required property Theme theme
    property bool overlay: false
    default property alias instruments: inner.data

    radius: theme.radius
    color: overlay ? theme.instrument : theme.panel
    border.color: overlay ? theme.rule : theme.border

    Item {
        id: inner
        anchors.fill: parent
        anchors.margins: root.theme.sm
    }
}
