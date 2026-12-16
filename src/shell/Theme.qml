import QtQuick

// Each window has its own theme. Dimensions are logical pixels after Qt's DPI scaling.
QtObject {
    required property real availableWidth
    required property real availableHeight
    property bool night: true
    property bool animationsEnabled: true
    property bool translucent: true
    property bool detailed: true
    readonly property color recessed: night ? "#151515" : "#e1e6ec"
    readonly property color accentPanel: night ? "#302b1d" : "#fff4ca"
    readonly property Symbols icons: Symbols {}
    readonly property real scale: Math.max(1, Math.min(1.5, availableWidth / 1280, availableHeight / 720))
    readonly property bool compact: availableWidth < 1120
    function px(base: real): int {
        return Math.round(base * scale);
    }

    readonly property color canvas: night ? "#080808" : "#e5e9ee"
    readonly property color navigation: night ? "#151515" : "#ffffff"
    readonly property color panel: night ? "#222222" : "#f5f7fa"
    readonly property color border: night ? "#353535" : "#c7cfd7"
    readonly property color text: night ? "#ffffff" : "#131a20"
    readonly property color secondary: night ? "#a6a6a6" : "#4d5b66"
    readonly property color titanium: night ? "#bfc5cc" : "#42515e"
    readonly property color gold: "#e8c547"
    readonly property color selected: night ? gold : "#785700"
    readonly property color focus: "#3478f6"
    readonly property color good: night ? "#32c787" : "#006e46"
    readonly property color warning: night ? "#ffb340" : "#874700"
    readonly property color critical: night ? "#ff6258" : "#b52620"
    readonly property color danger: "#ff453a"
    readonly property color pressed: night ? "#404040" : "#d6e1ef"
    readonly property color goldInk: "#121212"
    readonly property color overImage: translucent ? "#db0c1013" : "#101418"
    // Fixed contrast above video even when the surrounding shell uses daylight colors.
    readonly property color videoPlate: translucent ? "#c4080808" : "#151515"
    readonly property color videoPressed: "#404040"
    readonly property color videoLine: "#4dffffff"
    readonly property color videoGood: "#32c787"
    readonly property color overlayText: "#ffffff"
    readonly property color scrim: "#99000000"
    readonly property color instrument: translucent ? (night ? "#e60c1013" : "#f5ffffff") : (night ? "#101418" : "#ffffff")
    readonly property color rule: night ? "#40bfc5cc" : "#3342515e"

    readonly property string family: Qt.platform.os === "windows" ? "Segoe UI" : "Noto Sans"
    readonly property int caption: px(13)
    readonly property int body: px(16)
    readonly property int title: px(20)
    readonly property int heading: px(26)
    readonly property int reading: px(36)
    readonly property int xs: px(4)
    readonly property int sm: px(8)
    readonly property int md: px(12)
    readonly property int lg: px(16)
    readonly property int xl: px(24)
    readonly property int radius: px(9)
    readonly property int corner: px(6)
    readonly property int target: px(48)
    readonly property int glyph: px(24)
    readonly property int headerHeight: px(72)
    readonly property int navHeight: px(88)
    readonly property int stripHeight: px(100)
    readonly property int dialogWidth: px(460)
    readonly property int pressMs: 80
    readonly property int popupMs: 110
}
