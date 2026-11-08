import QtQuick

// One show on the Media Center series wall (same look as MovieCard). The badge
// counts the unwatched episodes, or shows ✓ when everything has been watched.
Item {
    id: root

    required property string showKey
    required property string title
    required property int year
    required property string posterUrl
    required property bool online
    required property int seasonCount
    required property int episodeCount
    required property int unwatchedCount

    property bool keyFocus: false   // keyboard / remote: looks like hover
    readonly property bool lifted: hover.hovered || keyFocus

    signal clicked()

    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: root.clicked() }

    Item {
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

            Badge {
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: Theme.sp2
                large: !poster.compact
                text: root.unwatchedCount > 0 ? qsTr("%n unwatched", "", root.unwatchedCount) : "✓"
            }
        }

        Rectangle { // hover / focus outline
            anchors.fill: poster
            radius: Theme.radiusLg
            color: "transparent"
            border.width: 3
            border.color: Theme.primary
            opacity: root.lifted ? 1 : 0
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
                text: [qsTr("%n season(s)", "", root.seasonCount),
                       qsTr("%n episode(s)", "", root.episodeCount)].join("  ·  ")
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoMd
                color: Theme.outline
            }
        }
    }
}
