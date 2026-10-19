import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Detail overlay of Media Center mode. Close with the X, a click outside the
// panel or the right mouse button (the "back" gesture on the sofa).
Item {
    id: root

    property LibraryModel library
    property string fileId
    readonly property var d: (library.revision >= 0 && fileId) ? library.details(fileId) : ({})

    signal playRequested(string fileId)

    function openFor(id) { fileId = id }
    function close() { fileId = "" }

    visible: opacity > 0
    opacity: fileId ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }

    component LanguageChip: Rectangle {
        property string text
        property bool highlight: false
        implicitWidth: chipText.implicitWidth + 2 * Theme.sp3
        implicitHeight: chipText.implicitHeight + Theme.sp2
        radius: height / 2
        color: highlight ? Theme.p20 : Theme.surfaceContainerHighest
        Text {
            id: chipText
            anchors.centerIn: parent
            text: parent.text
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.fs(15)
            color: Theme.fgSurface
        }
    }

    Image { // TMDB backdrop behind everything, if downloaded
        anchors.fill: parent
        source: root.d.backdropUrl || ""
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        sourceSize: Qt.size(width, height)
        opacity: 0.55
    }
    Rectangle { // scrim
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, root.d.backdropUrl ? 0.55 : 0.72)
        TapHandler { onTapped: root.close() }
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: root.close()
    }

    Rectangle {
        id: panel
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.sp8, Theme.fs(1180))
        height: Math.min(parent.height - 2 * Theme.sp8, content.implicitHeight + 2 * Theme.sp8)
        radius: Theme.radiusLg * 2
        color: Qt.rgba(0x20 / 255, 0x1F / 255, 0x1F / 255, root.d.backdropUrl ? 0.88 : 1) // surfaceContainer
        border.color: Theme.outlineVariant
        TapHandler {} // clicks on the panel must not close it

        RowLayout {
            id: content
            anchors.fill: parent
            anchors.margins: Theme.sp8
            spacing: Theme.sp8

            PosterImage {
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: Math.min(Theme.fs(340), panel.width * 0.3)
                Layout.preferredHeight: Layout.preferredWidth * 1.5
                source: root.d.posterUrl || ""
                title: root.d.title || ""
                year: root.d.year || 0
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                spacing: Theme.sp4

                Text {
                    Layout.fillWidth: true
                    text: root.d.title || ""
                    wrapMode: Text.WordWrap
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: Theme.fs(40)
                    font.weight: Font.ExtraBold
                    color: Theme.fgSurface
                }
                Text {
                    text: [root.d.year > 0 ? root.d.year : "", Theme.formatDuration(root.d.durationMs),
                           Theme.formatBytes(root.d.sizeBytes)].filter(s => s && s !== "–").join("   ·   ")
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: Theme.fs(18)
                    color: Theme.primary
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    Badge { large: true; text: root.d.resolution || "" }
                    Badge { large: true; text: root.d.codec || "" }
                    Badge { large: true; text: root.d.hdr || "" }
                }

                SectionLabel { Layout.topMargin: Theme.sp3; text: qsTr("Audio"); visible: !!root.d.audio && root.d.audio.length > 0 }
                Flow {
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    Repeater {
                        model: root.d.audio || []
                        LanguageChip {
                            required property var modelData
                            highlight: modelData.isDefault
                            text: modelData.languageName + (modelData.channels ? "  " + modelData.channels : "")
                        }
                    }
                }

                SectionLabel { text: qsTr("Subtitles"); visible: !!root.d.subtitles && root.d.subtitles.length > 0 }
                Flow {
                    Layout.fillWidth: true
                    spacing: Theme.sp2
                    Repeater {
                        // Distinct languages; many files carry dozens of tracks.
                        model: {
                            const seen = []
                            for (const s of (root.d.subtitles || []))
                                if (seen.indexOf(s.languageName) < 0) seen.push(s.languageName)
                            return seen
                        }
                        LanguageChip { required property string modelData; text: modelData }
                    }
                }

                Text { // TMDB: rating, genres, director
                    Layout.fillWidth: true
                    Layout.topMargin: Theme.sp2
                    visible: text.length > 0
                    wrapMode: Text.WordWrap
                    text: [root.d.rating > 0 ? "★ " + root.d.rating.toFixed(1) : "",
                           (root.d.genres || []).join(", "),
                           (root.d.directors || []).length > 0 ? qsTr("Director: %1").arg(root.d.directors.join(", ")) : ""]
                          .filter(s => s.length > 0).join("    ·    ")
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.fs(16)
                    color: Theme.tertiary
                }
                Text { // plot
                    Layout.fillWidth: true
                    Layout.maximumHeight: Theme.fs(170)
                    visible: text.length > 0
                    text: root.d.overview || ""
                    wrapMode: Text.WordWrap
                    elide: Text.ElideRight
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.fs(17)
                    lineHeight: 1.3
                    color: Theme.fgSurface
                }
                Text { // cast
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: (root.d.cast || []).slice(0, 5).map(c => c.name).join(", ")
                    wrapMode: Text.WordWrap
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.fs(15)
                    color: Theme.fgSurfaceVariant
                }

                RowLayout {
                    Layout.topMargin: Theme.sp5
                    spacing: Theme.sp5

                    Button {
                        id: playButton
                        implicitWidth: Theme.fs(260)
                        implicitHeight: Theme.fs(68)
                        hoverEnabled: true
                        onClicked: root.playRequested(root.fileId)
                        background: Rectangle {
                            radius: height / 2
                            color: playButton.down ? Theme.primary : playButton.hovered ? "#B794FF" : Theme.primaryContainer
                            Behavior on color { ColorAnimation { duration: Theme.animFast } }
                        }
                        contentItem: Text {
                            text: "▶   " + qsTr("Play")
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.family: Theme.fontFamilyHeadline
                            font.pixelSize: Theme.fs(24)
                            font.weight: Font.ExtraBold
                            color: Theme.fgPrimaryContainer
                        }
                    }
                    Text {
                        visible: root.d.playCount > 0
                        text: qsTr("Played %n time(s)", "", root.d.playCount || 0) + "\n"
                              + qsTr("last on %1").arg(root.d.lastPlayedAt ? Qt.formatDate(root.d.lastPlayedAt, Locale.ShortFormat) : "")
                        font.family: Theme.fontFamilyBody
                        font.pixelSize: Theme.fs(14)
                        color: Theme.fgSurfaceVariant
                    }
                }
            }
        }

        IconButton {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: Theme.sp3
            buttonSize: Theme.fs(48)
            iconName: "close"
            tooltip: qsTr("Close (right mouse button)")
            onClicked: root.close()
        }
    }
}
