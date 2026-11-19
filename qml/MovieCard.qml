import QtQuick

// One movie as a poster card: Media Center poster wall and the Library mode
// poster grid. The whole card is the click target; hover lifts it and shows a
// play hint. `selectable` (Library grid) adds a selection frame. `keyFocus`
// (Media Center keyboard / remote) looks like hover.
Item {
    id: root

    required property string fileId
    required property string title
    required property int year
    required property string resolution
    required property string hdr
    required property real durationMs
    required property string posterUrl
    required property bool online
    required property real progress      // resume position 0..1, 0 = none

    property bool selectable: false
    property bool selected: false
    property bool keyFocus: false
    readonly property bool lifted: hover.hovered || keyFocus

    signal clicked()
    signal doubleClicked()

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler {
        onTapped: root.clicked()
        onDoubleTapped: root.doubleClicked()
    }

    Item {
        id: lift
        anchors.fill: parent
        anchors.margins: Theme.sp3
        scale: root.lifted ? 1.05 : 1.0
        z: root.lifted ? 1 : 0
        opacity: root.online ? 1 : 0.55
        Behavior on scale { NumberAnimation { duration: Theme.animNormal; easing.type: Easing.OutCubic } }

        PosterImage {
            id: poster
            width: parent.width
            height: width * 1.5
            source: root.posterUrl
            title: root.title
            year: root.year
            compact: width < Theme.fs(200)

            Row { // quality badges on the poster
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: Theme.sp2
                spacing: Theme.sp1
                Badge { text: root.resolution; large: !poster.compact }
                Badge { text: root.hdr; large: !poster.compact }
            }

            ProgressTrack { // where an mpv playback was stopped
                visible: root.progress > 0
                value: root.progress
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                implicitHeight: Theme.fs(5)
                radius: 0
            }

            Rectangle { // play hint
                anchors.centerIn: parent
                width: Theme.fs(poster.compact ? 52 : 72)
                height: width
                radius: width / 2
                color: Qt.rgba(0, 0, 0, 0.55)
                border.color: Theme.primary
                border.width: 2
                opacity: root.lifted && !root.selectable ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }
                Text {
                    anchors.centerIn: parent
                    anchors.horizontalCenterOffset: 3
                    text: "▶"
                    font.pixelSize: parent.width * 0.42
                    color: Theme.primary
                }
            }
        }

        Rectangle { // hover / selection outline
            anchors.fill: poster
            radius: Theme.radiusLg
            color: "transparent"
            border.width: 3
            border.color: Theme.primary
            opacity: root.lifted || root.selected ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }
        }

        Column {
            anchors.top: poster.bottom
            anchors.topMargin: Theme.sp2
            width: parent.width
            spacing: 2
            Text { // the title is only on generated posters; real covers need it below
                visible: poster.hasImage
                width: parent.width
                text: root.title
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: poster.compact ? Theme.labelLg : Theme.titleMd
                font.weight: Font.DemiBold
                color: Theme.fgSurface
            }
            Text {
                width: parent.width
                text: [poster.hasImage && root.year > 0 ? String(root.year) : "",
                       root.durationMs > 0 ? Theme.formatDuration(root.durationMs) : ""].filter(s => s).join("  ·  ")
                horizontalAlignment: Text.AlignHCenter
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoMd
                color: Theme.outline
            }
        }
    }
}
