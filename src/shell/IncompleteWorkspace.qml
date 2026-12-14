import QtQuick

Rectangle {
    id: root
    required property Theme theme
    required property string heading
    required property string symbol
    required property string description
    signal returnToView

    radius: theme.radius
    color: theme.navigation
    Column {
        anchors.centerIn: parent
        spacing: root.theme.lg
        Glyph {
            anchors.horizontalCenter: parent.horizontalCenter
            size: root.theme.px(48)
            path: root.symbol
            ink: root.theme.titanium
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.heading
            color: root.theme.text
            font.family: root.theme.family
            font.pixelSize: root.theme.heading
            font.weight: Font.DemiBold
        }
        StatusIndicator {
            anchors.horizontalCenter: parent.horizontalCenter
            theme: root.theme
            ink: root.theme.warning
            label: qsTr("Workspace incomplete")
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.description
            color: root.theme.titanium
            font.family: root.theme.family
            font.pixelSize: root.theme.body
        }
        TouchButton {
            objectName: "backToView"
            anchors.horizontalCenter: parent.horizontalCenter
            theme: root.theme
            label: qsTr("Back to View")
            onClicked: root.returnToView()
        }
    }
}
