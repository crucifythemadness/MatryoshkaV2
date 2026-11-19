import QtQuick
import QtQuick.Layouts

// One movie in LibraryCardList: poster thumbnail, then title + year with the
// quality badges, and a second line with audio/subtitle languages and the
// length, size and drive. Offline movies are dimmed like in the table.
Rectangle {
    id: root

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
    required property int playCount
    required property string posterUrl
    required property real progress      // resume position 0..1, 0 = none

    property bool selected: false
    // Width of one character of the mono font (LibraryCardList's FontMetrics).
    // Line 2 is laid out in characters so its columns line up on every card.
    property real charWidth: 7

    signal clicked()
    signal doubleClicked()

    // As many codes as fit into maxChars, then "+N" for the rest; a code is
    // never cut in the middle.
    function fitLanguages(list, maxChars) {
        if (!list || list.length === 0) return "–"
        const codes = list.map(l => l.toUpperCase())
        if (codes.join(" ").length <= maxChars) return codes.join(" ")
        let shown = ""
        let i = 0
        for (; i < codes.length; ++i) {
            const next = shown ? shown + " " + codes[i] : codes[i]
            if (next.length + (" +" + (codes.length - i - 1)).length > maxChars) break
            shown = next
        }
        return (shown ? shown + " " : "") + "+" + (codes.length - i)
    }

    // Line 2 columns: audio (4 codes + "+N"), subtitles (takes the rest),
    // length, size, drive (24 chars). Length/size/drive are what the user
    // compares across cards, so they keep their place on every card. When the
    // card is narrow (large font, wide side panels), space is given up in this
    // order: subtitles down to 2 codes, drive down to 12 chars, audio down to
    // 2 codes, then the drive elides further. Length and size never shrink.
    readonly property string audioLabel: qsTr("Audio")
    readonly property string subsLabel: qsTr("Subtitles")
    readonly property real gap: Theme.sp4
    readonly property real lengthWidth: 7 * charWidth
    readonly property real sizeWidth: 9 * charWidth
    readonly property real subsMinWidth: (subsLabel.length + 1 + 9) * charWidth
    readonly property real metaRest: details.width - lengthWidth - sizeWidth - 4 * gap
    readonly property real audioWidth: Math.max((audioLabel.length + 1 + 9) * charWidth,
        Math.min((audioLabel.length + 1 + 15) * charWidth, metaRest - subsMinWidth - 12 * charWidth))
    readonly property real driveWidth: Math.max(0, Math.min(24 * charWidth, metaRest - audioWidth - subsMinWidth))
    readonly property real subsWidth: Math.max(subsMinWidth, metaRest - audioWidth - driveWidth)

    radius: Theme.radiusLg
    color: selected ? Theme.p20 : hover.hovered ? Theme.surfaceContainerHigh : Theme.surfaceContainerLow
    border.width: 1
    border.color: selected ? Theme.primary : Theme.outlineVariant

    HoverHandler { id: hover }
    TapHandler {
        onTapped: root.clicked()
        onDoubleTapped: root.doubleClicked()
    }

    component MetaText: Text {
        elide: Text.ElideRight
        font.family: Theme.fontFamilyMono
        font.pixelSize: Theme.monoMd
        color: root.online ? Theme.fgSurfaceVariant : Theme.outline
    }
    component LanguageColumn: Row {
        id: column
        property string label
        property var languages
        spacing: root.charWidth
        clip: true
        MetaText { text: column.label; color: Theme.outline }
        MetaText {
            text: root.fitLanguages(column.languages,
                                    Math.floor(column.width / root.charWidth) - column.label.length - 1)
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp2
        anchors.rightMargin: Theme.sp4
        spacing: Theme.sp4
        opacity: root.online ? 1 : 0.6

        PosterImage {
            Layout.fillHeight: true
            Layout.preferredWidth: height / 1.5
            source: root.posterUrl
            title: root.title
            year: root.year
            compact: true
            ProgressTrack {
                visible: root.progress > 0
                value: root.progress
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                radius: 0
            }
        }

        ColumnLayout {
            id: details
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: Theme.sp2

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.sp3

                StatusDot { online: root.online }
                Text {
                    Layout.fillWidth: true
                    Layout.maximumWidth: implicitWidth // the year follows the title
                    text: root.title + (root.duplicateGroup > 0 ? "  ⧉" : "")
                    elide: Text.ElideRight
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: Theme.headlineSm
                    font.weight: Font.DemiBold
                    color: root.online ? Theme.fgSurface : Theme.fgSurfaceVariant
                }
                Text {
                    visible: root.year > 0
                    text: root.year
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: Theme.monoLg
                    color: Theme.outline
                }
                Text {
                    visible: root.playCount > 0
                    text: "✓"
                    font.pixelSize: Theme.labelXl
                    color: Theme.primary
                }
                Item { Layout.fillWidth: true }
                Row {
                    spacing: Theme.sp1
                    Badge { text: root.resolution; large: true }
                    Badge { text: root.codec; large: true }
                    Badge { text: root.hdr; large: true }
                }
            }

            Row {
                Layout.fillWidth: true
                // The column widths derive from details.width; the row's own
                // implicit width must not feed back into it.
                Layout.preferredWidth: 0
                spacing: root.gap

                LanguageColumn {
                    width: root.audioWidth
                    label: root.audioLabel
                    languages: root.audioLanguages
                }
                LanguageColumn {
                    width: root.subsWidth
                    label: root.subsLabel
                    languages: root.subtitleLanguages
                }
                MetaText {
                    width: root.lengthWidth
                    horizontalAlignment: Text.AlignRight
                    text: Theme.formatDuration(root.durationMs)
                }
                MetaText {
                    width: root.sizeWidth
                    horizontalAlignment: Text.AlignRight
                    text: Theme.formatBytes(root.sizeBytes)
                }
                MetaText {
                    width: root.driveWidth
                    text: root.volumeName
                }
            }
        }
    }

    Rectangle { // selection marker, as in the table
        visible: root.selected
        x: 1
        y: Theme.radiusLg
        width: 3
        height: parent.height - 2 * Theme.radiusLg
        color: Theme.primary
    }
}
