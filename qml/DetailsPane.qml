import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Right column of Library mode: everything about the selected file.
Rectangle {
    id: root

    property LibraryModel library

    property string fileId
    property bool tmdbUsable: false

    signal playRequested(string fileId)
    signal fixMatchRequested(string fileId)

    // Re-read when the library changes (rescan, drive online/offline).
    // `revision >= 0` makes the binding depend on revision (a bare
    // `library.revision;` statement can be optimised away by qmlcachegen).
    readonly property var d: (library.revision >= 0 && fileId) ? library.details(fileId) : ({})
    readonly property bool hasFile: d.id !== undefined

    color: Theme.surfaceContainerLow

    component SectionTitle: SectionLabel { Layout.topMargin: Theme.sp4 }
    component KeyValue: RowLayout {
        property string label
        property string value
        visible: value.length > 0 && value !== "–"
        Layout.fillWidth: true
        spacing: Theme.sp3
        Text {
            Layout.preferredWidth: Theme.fs(110)
            text: parent.label
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelLg
            color: Theme.outline
        }
        Text {
            Layout.fillWidth: true
            text: parent.value
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelXl
            color: Theme.fgSurface
            wrapMode: Text.Wrap
        }
    }
    component TrackRow: Rectangle {
        property string heading
        property string detail
        property bool flagged
        Layout.fillWidth: true
        implicitHeight: trackCol.implicitHeight + 2 * Theme.sp2
        radius: Theme.radiusMd
        color: Theme.surfaceContainer
        border.color: flagged ? Theme.primaryContainer : "transparent"
        ColumnLayout {
            id: trackCol
            anchors.fill: parent
            anchors.margins: Theme.sp2
            anchors.leftMargin: Theme.sp3
            spacing: 2
            Text { text: heading; font.family: Theme.fontFamilyBody; font.pixelSize: Theme.labelXl; font.weight: Font.DemiBold; color: Theme.fgSurface }
            Text { Layout.fillWidth: true; text: detail; visible: detail.length > 0; font.family: Theme.fontFamilyMono; font.pixelSize: Theme.monoSm; color: Theme.fgSurfaceVariant; wrapMode: Text.Wrap }
        }
    }

    EmptyState {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.sp6
        visible: !root.hasFile
        iconName: "info"
        title: qsTr("Nothing selected")
        text: qsTr("Select a movie or episode to see its video, audio and subtitle details.")
    }

    Flickable {
        anchors.fill: parent
        anchors.margins: Theme.sp5
        visible: root.hasFile
        contentHeight: col.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: col
            width: parent.width
            spacing: Theme.sp2

            DetailsHeader { details: root.d }

            Flow { // wraps when the pane is narrow (episodes have one button more)
                Layout.fillWidth: true
                Layout.topMargin: Theme.sp2
                spacing: Theme.sp2
                ThemedButton {
                    variant: "primary"
                    text: "▶  " + qsTr("Play")
                    enabled: root.d.online === true
                    onClicked: root.playRequested(root.fileId)
                }
                ThemedButton {
                    visible: root.d.isEpisode === true
                    text: root.d.watched ? qsTr("Mark unwatched") : qsTr("Mark watched")
                    onClicked: root.library.setWatched([root.fileId], !root.d.watched)
                }
                ThemedButton {
                    visible: root.tmdbUsable
                    text: qsTr("Fix match…")
                    onClicked: root.fixMatchRequested(root.fileId)
                }
                ThemedButton {
                    visible: root.d.hasTmdb === true
                    variant: "ghost"
                    text: "TMDB ↗"
                    onClicked: Qt.openUrlExternally(root.d.tmdbUrl)
                }
            }

            TmdbInfo { details: root.d }

            SectionTitle { text: qsTr("Video"); visible: !!root.d.video && root.d.video.width > 0 }
            KeyValue { label: qsTr("Resolution"); value: root.d.video && root.d.video.width > 0 ? root.d.video.width + " × " + root.d.video.height : "" }
            KeyValue { label: qsTr("Codec"); value: root.d.video ? [root.d.video.format, root.d.video.profile].filter(s => s).join(" · ") : "" }
            KeyValue { label: qsTr("HDR"); value: root.d.video ? root.d.video.hdrFormat : "" }
            KeyValue { label: qsTr("Bit depth"); value: root.d.video && root.d.video.bitDepth > 0 ? root.d.video.bitDepth + " bit" : "" }
            KeyValue { label: qsTr("Frame rate"); value: root.d.video && root.d.video.frameRate > 0 ? root.d.video.frameRate.toFixed(3) + " fps" : "" }
            KeyValue { label: qsTr("Aspect ratio"); value: root.d.video && root.d.video.aspect > 0 ? root.d.video.aspect.toFixed(2) + " : 1" : "" }
            KeyValue { label: qsTr("Video bitrate"); value: root.d.video ? Theme.formatBitRate(root.d.video.bitRate) : "" }
            KeyValue { label: qsTr("Scan type"); value: root.d.video ? root.d.video.scanType : "" }

            SectionTitle { text: qsTr("Audio (%1)").arg(root.d.audio ? root.d.audio.length : 0); visible: !!root.d.audio && root.d.audio.length > 0 }
            Repeater {
                model: root.d.audio || []
                TrackRow {
                    required property var modelData
                    flagged: modelData.isDefault
                    heading: modelData.languageName + (modelData.isDefault ? "  ·  " + qsTr("default") : "")
                    detail: [modelData.format, modelData.channels, Theme.formatBitRate(modelData.bitRate) === "–" ? "" : Theme.formatBitRate(modelData.bitRate), modelData.title].filter(s => s).join("  ·  ")
                }
            }

            SectionTitle { text: qsTr("Subtitles (%1)").arg(root.d.subtitles ? root.d.subtitles.length : 0); visible: !!root.d.subtitles && root.d.subtitles.length > 0 }
            Flow {
                Layout.fillWidth: true
                spacing: Theme.sp1
                Repeater {
                    model: root.d.subtitles || []
                    Badge {
                        required property var modelData
                        text: (modelData.language ? modelData.language.toUpperCase() : "?") + (modelData.forced ? " " + qsTr("forced") : "")
                        ToolTip.visible: subHover.hovered
                        ToolTip.text: [modelData.languageName, modelData.format, modelData.title].filter(s => s).join(" · ")
                        HoverHandler { id: subHover }
                    }
                }
            }

            SectionTitle { text: qsTr("File") }
            KeyValue { label: qsTr("Size"); value: Theme.formatBytes(root.d.sizeBytes) }
            KeyValue { label: qsTr("Length"); value: Theme.formatDuration(root.d.durationMs) }
            KeyValue { label: qsTr("Overall bitrate"); value: Theme.formatBitRate(root.d.overallBitRate) }
            KeyValue { label: qsTr("File name"); value: root.d.fileName || "" }
            KeyValue { label: qsTr("Added"); value: root.d.addedAt ? Qt.formatDate(root.d.addedAt, Locale.ShortFormat) : "" }

            SectionTitle { text: qsTr("Also on"); visible: !!root.d.duplicates && root.d.duplicates.length > 0 }
            Repeater {
                model: root.d.duplicates || []
                TrackRow {
                    required property var modelData
                    heading: modelData.volumeName + (modelData.online ? "" : "  ·  " + qsTr("offline"))
                    detail: modelData.path
                }
            }
        }
    }
}
