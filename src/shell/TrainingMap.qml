pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Arkabotics.Presentation

// Fictional terrain. WGS 84 sheet edges and projection live in HistoryModel.
Rectangle {
    id: sheet
    property real heading: -1
    required property Theme theme
    required property HistoryModel track
    width: 1200
    height: 720
    color: theme.night ? "#1a2728" : "#e3e8df"
    clip: true
    Shape {
        anchors.fill: parent
        ShapePath {
            strokeWidth: -1
            fillColor: sheet.theme.night ? "#233731" : "#c8ddca"
            PathSvg {
                path: "M0 0H590 Q532 112 460 124 T295 265 T0 396Z M1200 257 Q985 282 984 377 T790 537 T681 720 H1200Z"
            }
        }
        ShapePath {
            strokeWidth: 2
            strokeColor: sheet.theme.night ? "#35493d" : "#afc8b3"
            fillColor: "transparent"
            PathSvg {
                path: "M0 370 Q195 341 254 245 T425 102 T566 0 M0 323 Q163 311 216 216 T403 65 T490 0 M0 273 Q134 262 186 174 T340 45 T409 0 M0 245 Q100 220 144 138 T313 0 M0 193 Q57 181 109 99 T245 0 M735 720 Q778 590 890 548 T1006 404 T1200 300 M797 720 Q823 622 932 583 T1049 442 T1200 355 M851 720 Q879 644 976 615 T1099 467 T1200 407 M926 720 Q953 679 1031 643 T1141 513 T1200 475 M1032 720 Q1144 667 1200 565"
            }
        }
        ShapePath {
            strokeWidth: -1
            fillColor: sheet.theme.night ? "#23485a" : "#8bc3db"
            PathSvg {
                path: "M650 -20 C694 139 514 180 585 284 C670 414 486 365 530 510 C555 590 458 573 454 744 L479 744 C482 616 599 592 563 504 C526 401 709 408 605 274 C534 176 727 152 675 -20Z M562 377 C643 301 811 439 904 266 Q862 403 714 379 T558 403Z"
            }
        }
        ShapePath {
            strokeWidth: 4
            strokeColor: sheet.theme.night ? "#515249" : "#c0b6a2"
            fillColor: "transparent"
            PathSvg {
                path: "M-10 440 L310 410 Q412 399 438 322 L509 149 L728 182 L1180 -5 M419 744 L353 594 L409 520 L451 466 L755 511 L885 307 L1210 193 M76 746 L238 603 L259 415 M768 508 L820 735 M718 184 L858 321"
            }
        }
    }
    Repeater {
        model: 11
        delegate: Rectangle {
            id: gridLine
            required property int index
            color: sheet.theme.night ? "#435052" : "#acbab9"
            width: index < 7 ? 1 : sheet.width
            height: index < 7 ? sheet.height : 1
            x: index < 7 ? index * 200 : 0
            y: index < 7 ? 0 : 120 + (index - 7) * 200
            Text {
                x: 8
                y: 8
                text: gridLine.index < 7 ? (76.982 + gridLine.index * 0.01).toFixed(3) + "° E" : (12.024 - (gridLine.index - 7) * 0.01).toFixed(3) + "° N"
                font.family: sheet.theme.family
                font.pixelSize: 18
                color: sheet.theme.titanium
            }
        }
    }
    Shape {
        anchors.fill: parent
        ShapePath {
            strokeColor: sheet.theme.selected
            strokeWidth: 5
            capStyle: ShapePath.RoundCap
            fillColor: "transparent"
            PathMultiline {
                paths: sheet.track.paths
            }
        }
    }
    Rectangle {
        objectName: "positionMarker"
        visible: sheet.track.marker.x >= 0
        x: sheet.track.marker.x - radius
        y: sheet.track.marker.y - radius
        width: 24
        height: width
        radius: width / 2
        color: sheet.theme.gold
        rotation: sheet.heading - 0
        Text {
            objectName: "sheetHeading"
            visible: sheet.heading >= 0
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.verticalCenter
            text: "▲"
            color: sheet.theme.gold
            style: Text.Outline
            styleColor: sheet.theme.goldInk
            font.pixelSize: parent.width
        }
        border.color: "#080808"
        border.width: 4
    }
}
