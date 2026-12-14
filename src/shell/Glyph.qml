import QtQuick
import QtQuick.Shapes

Item {
    id: root

    required property string path
    required property color ink
    required property int size
    property bool solid: false

    implicitWidth: size
    implicitHeight: size

    Shape {
        anchors.centerIn: parent
        width: 24
        height: 24
        scale: root.size / 24

        ShapePath {
            strokeWidth: root.solid ? -1 : 1.75
            strokeColor: root.ink
            fillColor: root.solid ? root.ink : "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg {
                path: root.path
            }
        }
    }
}
