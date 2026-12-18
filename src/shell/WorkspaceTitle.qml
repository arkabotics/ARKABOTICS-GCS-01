pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

RowLayout {
    id: title
    required property Theme theme
    required property string heading
    required property string symbol
    property string note: ""
    spacing: theme.md
    Layout.fillWidth: true
    Layout.preferredHeight: theme.target
    Glyph {
        path: title.symbol
        ink: title.theme.selected
        size: title.theme.glyph
    }
    Text {
        text: title.heading
        color: title.theme.text
        font.family: title.theme.family
        font.weight: Font.DemiBold
        font.pixelSize: title.theme.heading
    }
    Text {
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        text: title.note
        color: title.theme.secondary
        font.family: title.theme.family
        font.pixelSize: title.theme.caption
        elide: Text.ElideRight
    }
}
