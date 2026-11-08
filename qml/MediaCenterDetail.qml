import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Detail overlay of Media Center mode. Close with the X, a click outside the
// panel or the right mouse button (the "back" gesture on the sofa). Keyboard /
// remote: Enter or Play plays, Backspace or Esc closes.
Item {
    id: root

    property LibraryModel library
    property string fileId
    readonly property var d: (library.revision >= 0 && fileId) ? library.details(fileId) : ({})

    // Chips beyond this collapse into "+N"; many files carry dozens of subtitle languages.
    readonly property int maxLanguageChips: 10
    readonly property var audioChips: (d.audio || []).map(
        a => ({ text: a.languageName + (a.channels ? "  " + a.channels : ""), highlight: a.isDefault }))
    readonly property var subtitleChips: {
        const seen = []
        for (const s of (d.subtitles || []))
            if (seen.indexOf(s.languageName) < 0) seen.push(s.languageName)
        return seen.map(name => ({ text: name, highlight: false }))
    }

    signal playRequested(string fileId)
    signal closed()

    function openFor(id) { fileId = id; forceActiveFocus() }
    function close() { fileId = ""; closed() }

    Keys.onPressed: (event) => {
        if (WindowHelper.isPlayKey(event.key, event.modifiers)) playRequested(fileId)
        else switch (event.key) {
        case Qt.Key_Escape: case Qt.Key_Backspace: case Qt.Key_Back: close(); break
        case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Select: case Qt.Key_Space: playRequested(fileId); break
        }
        event.accepted = true   // no key moves the poster wall behind the overlay
    }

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

    // A wrapping row of language chips, capped at maxChips plus a "+N" chip.
    component ChipFlow: Flow {
        id: chipFlow
        property var chips: []
        property int maxChips: 10
        Layout.fillWidth: true
        spacing: Theme.sp2
        Repeater {
            model: chipFlow.chips.slice(0, chipFlow.maxChips)
            LanguageChip {
                required property var modelData
                text: modelData.text
                highlight: modelData.highlight
            }
        }
        LanguageChip {
            visible: chipFlow.chips.length > chipFlow.maxChips
            text: "+" + (chipFlow.chips.length - chipFlow.maxChips)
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
    }
    // A MouseArea, not a TapHandler: a TapHandler only grabs passively, so the
    // click would still reach the poster under the overlay and open that movie.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        hoverEnabled: true
        onClicked: root.close()
        onWheel: (wheel) => wheel.accepted = true
    }

    Rectangle {
        id: panel
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.sp8, Theme.fs(1180))
        height: Math.min(parent.height - 2 * Theme.sp8, content.implicitHeight + 2 * Theme.sp8)
        radius: Theme.radiusLg * 2
        color: Qt.rgba(0x20 / 255, 0x1F / 255, 0x1F / 255, root.d.backdropUrl ? 0.88 : 1) // surfaceContainer
        border.color: Theme.outlineVariant

        MouseArea { // clicks on the panel neither close it nor fall through; right click is "back"
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            hoverEnabled: true
            onClicked: (mouse) => { if (mouse.button === Qt.RightButton) root.close() }
            onWheel: (wheel) => wheel.accepted = true
        }

        RowLayout {
            id: content
            anchors.fill: parent
            anchors.margins: Theme.sp8
            spacing: Theme.sp8

            PosterImage {
                Layout.alignment: Qt.AlignTop
                // Also bounded by the screen height, so a large font scale cannot push it out.
                Layout.preferredWidth: Math.min(Theme.fs(340), panel.width * 0.3,
                                                (root.height - 4 * Theme.sp8) / 1.5)
                Layout.preferredHeight: Layout.preferredWidth * 1.5
                source: root.d.posterUrl || ""
                title: root.d.title || ""
                year: root.d.year || 0
            }

            // Header and Play row keep their size; only the middle part shrinks,
            // so the Play button always stays inside the panel.
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Theme.sp4

                Text {
                    Layout.fillWidth: true
                    text: root.d.title || ""
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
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

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    Layout.preferredHeight: middle.implicitHeight
                    Layout.maximumHeight: middle.implicitHeight
                    clip: true // last resort at extreme font sizes

                    ColumnLayout {
                        id: middle
                        anchors.fill: parent
                        spacing: Theme.sp4

                        SectionLabel { Layout.topMargin: Theme.sp3; text: qsTr("Audio"); visible: root.audioChips.length > 0 }
                        ChipFlow { chips: root.audioChips; maxChips: root.maxLanguageChips }

                        SectionLabel { text: qsTr("Subtitles"); visible: root.subtitleChips.length > 0 }
                        ChipFlow { chips: root.subtitleChips; maxChips: root.maxLanguageChips }

                        Text { // TMDB: rating, genres, director
                            Layout.fillWidth: true
                            Layout.topMargin: Theme.sp2
                            visible: text.length > 0
                            wrapMode: Text.WordWrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                            text: [root.d.rating > 0 ? "★ " + root.d.rating.toFixed(1) : "",
                                   (root.d.genres || []).join(", "),
                                   (root.d.directors || []).length > 0 ? qsTr("Director: %1").arg(root.d.directors.join(", ")) : ""]
                                  .filter(s => s.length > 0).join("    ·    ")
                            font.family: Theme.fontFamilyBody
                            font.pixelSize: Theme.fs(16)
                            color: Theme.tertiary
                        }
                        PlotText {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.minimumHeight: 0
                            Layout.preferredHeight: fullHeight
                            Layout.maximumHeight: fullHeight
                            visible: text.length > 0
                            text: root.d.overview || ""
                        }
                        Text { // cast
                            Layout.fillWidth: true
                            visible: text.length > 0
                            text: (root.d.cast || []).slice(0, 5).map(c => c.name).join(", ")
                            wrapMode: Text.WordWrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                            font.family: Theme.fontFamilyBody
                            font.pixelSize: Theme.fs(15)
                            color: Theme.fgSurfaceVariant
                        }
                    }
                }

                RowLayout {
                    Layout.topMargin: Theme.sp5
                    spacing: Theme.sp5

                    Button {
                        id: playButton
                        implicitWidth: Theme.fs(260)
                        implicitHeight: Theme.fs(68)
                        hoverEnabled: true
                        focusPolicy: Qt.NoFocus   // the overlay keeps the keys
                        onClicked: root.playRequested(root.fileId)
                        background: Rectangle {
                            radius: height / 2
                            color: playButton.down ? Theme.primary : playButton.hovered ? "#B794FF" : Theme.primaryContainer
                            Behavior on color { ColorAnimation { duration: Theme.animFast } }
                            // Enter plays: the ring shows the remote's OK button where it goes.
                            border.color: Theme.focusRing
                            border.width: root.activeFocus ? Theme.focusRingWidth : 0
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

    // The plot, shortened with "…" to the lines that fit the height the layout gives it.
    // The full height comes from a hidden copy: the visible Text's own implicitHeight
    // shrinks once it is elided, which would never let the layout grow it again.
    component PlotText: Text {
        id: plot
        readonly property real fullHeight: full.implicitHeight
        readonly property real lineHeightPx: full.lineCount > 0 ? full.implicitHeight / full.lineCount : 1
        wrapMode: Text.WordWrap
        elide: Text.ElideRight
        maximumLineCount: Math.max(1, Math.floor(height / lineHeightPx))
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.fs(17)
        lineHeight: 1.3
        color: Theme.fgSurface
        clip: true

        Text {
            id: full
            visible: false
            width: plot.width
            text: plot.text
            wrapMode: plot.wrapMode
            font: plot.font
            lineHeight: plot.lineHeight
        }
    }
}
