import QtQuick

// One file in LibraryTable. Cell widths come from the table's columns.
Rectangle {
    id: root

    required property int index
    required property string fileId
    required property string title
    required property int year
    required property string resolution
    required property string codec
    required property string hdr
    required property var audioLanguages
    required property var subtitleLanguages
    required property real durationMs
    required property real sizeBytes
    required property string volumeName
    required property bool online
    required property int duplicateGroup
    required property string episodeLabel
    required property string episodeTitle
    required property int playCount

    // The owning LibraryTable (widthOf(), languages()); `var` because a typed
    // property would make LibraryTable <-> LibraryRow a cyclic type dependency.
    property var table
    property bool selected: false

    signal clicked()
    signal doubleClicked()

    color: selected ? Theme.p20 : hover.hovered ? Theme.surfaceContainerHigh
                    : (index % 2 ? Theme.surfaceContainerLowest : Theme.surface)

    HoverHandler { id: hover }
    TapHandler {
        onTapped: root.clicked()
        onDoubleTapped: root.doubleClicked()
    }

    component Cell: Item {   // a column the table does not show has width 0
        property string key
        width: root.table.widthOf(key)
        height: root.height
        visible: width > 0
    }
    component CellText: Text {
        anchors.verticalCenter: parent.verticalCenter
        x: Theme.sp2
        width: parent.width - Theme.sp3
        elide: Text.ElideRight
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelXl
        color: root.online ? Theme.fgSurfaceVariant : Theme.outline
    }

    Row {
        x: Theme.sp2
        height: parent.height
        opacity: root.online ? 1 : 0.6

        Cell { key: "online"; StatusDot { anchors.centerIn: parent; online: root.online } }
        Cell {
            key: "title"
            CellText {
                text: root.title + (root.duplicateGroup > 0 ? "  ⧉" : "")
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: Theme.titleMd
                font.weight: Font.DemiBold
                color: root.online ? Theme.fgSurface : Theme.fgSurfaceVariant
            }
        }
        Cell { key: "year"; CellText { text: root.year > 0 ? root.year : "" ; font.family: Theme.fontFamilyMono; font.pixelSize: Theme.monoLg } }
        Cell {
            key: "episode"
            CellText {
                text: root.episodeLabel + (root.playCount > 0 ? "  ✓" : "")
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoLg
                color: root.online ? Theme.primary : Theme.outline
            }
        }
        Cell { key: "episodeTitle"; CellText { text: root.episodeTitle } }
        Cell { key: "resolution"; Badge { x: Theme.sp2; anchors.verticalCenter: parent.verticalCenter; text: root.resolution } }
        Cell {
            key: "codec"
            Row {
                x: Theme.sp2
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.sp1
                Badge { text: root.codec }
                Badge { text: root.hdr }
            }
        }
        Cell { key: "audio"; CellText { text: root.table.languages(root.audioLanguages); font.family: Theme.fontFamilyMono; font.pixelSize: Theme.monoMd } }
        Cell { key: "subs"; CellText { text: root.table.languages(root.subtitleLanguages); font.family: Theme.fontFamilyMono; font.pixelSize: Theme.monoMd } }
        Cell { key: "duration"; CellText { text: Theme.formatDuration(root.durationMs); font.family: Theme.fontFamilyMono; font.pixelSize: Theme.monoMd } }
        Cell { key: "size"; CellText { text: Theme.formatBytes(root.sizeBytes); font.family: Theme.fontFamilyMono; font.pixelSize: Theme.monoMd } }
        Cell { key: "drive"; CellText { text: root.volumeName; font.pixelSize: Theme.labelLg } }
    }

    Rectangle {
        visible: root.selected
        width: 3
        height: parent.height
        color: Theme.primary
    }
}
