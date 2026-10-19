import QtQuick

// Generated poster (2:3) until TMDB covers exist (milestone 4): a gradient
// chosen from the title (stable per movie), a large initial and the title.
Rectangle {
    id: root

    property string title
    property int year: 0
    property bool compact: false     // smaller text for small cards

    readonly property var palettes: [
        ["#3C0091", "#A078FF"], ["#004D44", "#03C6B2"], ["#673D00", "#FFB869"],
        ["#340080", "#44E2CD"], ["#5A1020", "#FF8FA3"], ["#14305A", "#6FA8FF"],
        ["#2E3A10", "#B5D96A"], ["#4A1458", "#E38BFF"]
    ]
    readonly property var colors: {
        let h = 0
        for (let i = 0; i < title.length; ++i)
            h = (h * 31 + title.charCodeAt(i)) % 100003
        return palettes[h % palettes.length]
    }

    radius: Theme.radiusLg
    clip: true
    gradient: Gradient {
        orientation: Gradient.Vertical
        GradientStop { position: 0.0; color: root.colors[1] }
        GradientStop { position: 1.0; color: root.colors[0] }
    }

    Text { // watermark initial
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -parent.height * 0.08
        text: root.title.length > 0 ? root.title.charAt(0).toUpperCase() : "?"
        font.family: Theme.fontFamilyHeadline
        font.pixelSize: parent.height * 0.5
        font.weight: Font.ExtraBold
        color: "white"
        opacity: 0.16
    }

    Rectangle { // bottom scrim for the title
        anchors.bottom: parent.bottom
        width: parent.width
        height: parent.height * 0.45
        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.6) }
        }
    }

    Column {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: root.compact ? Theme.sp2 : Theme.sp4
        spacing: 2
        Text {
            width: parent.width
            text: root.title
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
            font.family: Theme.fontFamilyHeadline
            font.pixelSize: root.compact ? Theme.titleMd : Theme.headlineMd
            font.weight: Font.ExtraBold
            color: "white"
        }
        Text {
            visible: root.year > 0
            text: root.year
            font.family: Theme.fontFamilyMono
            font.pixelSize: root.compact ? Theme.monoSm : Theme.monoLg
            color: Qt.rgba(1, 1, 1, 0.8)
        }
    }
}
