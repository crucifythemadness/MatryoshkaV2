import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Show overlay of Media Center mode: "Continue" plays the next unwatched
// episode; season tabs and the episode list (Play and a watched mark per
// episode) below. Closes like the movie overlay: ✕, a click outside the panel
// or the right mouse button. Keyboard / remote: Up/Down move through Continue,
// the season chips and the episodes, Tab jumps to the season chips and back,
// Left/Right or Page Up/Down change the season, Enter or Play plays, W toggles
// the watched mark, Backspace or Esc closes.
Item {
    id: root

    property LibraryModel library
    property SeriesModel series
    property string showKey
    // A show's key changes when it gets matched on TMDB; this file finds it again.
    property string anchorFileId
    property int selectedSeason: -1

    readonly property var d: (series.revision >= 0 && showKey) ? series.details(showKey) : ({})
    readonly property var seasons: d.seasons || []
    readonly property var currentSeason: seasons.find(s => s.number === selectedSeason) || seasons[0] || null
    readonly property var next: d.next || ({})
    readonly property bool anyWatched: d.unwatchedCount < d.episodeCount

    // Keyboard cursor: -1 = the Continue button, 0… = a row of the episode list.
    property int cursor: -1
    readonly property var cursorEpisode: currentSeason && cursor >= 0 ? currentSeason.episodes[cursor] || null : null
    // The season chips are an area of their own (Tab, or Up/Down through it, as
    // it sits between Continue and the episodes). The ring there: 0… = a season,
    // seasons.length = "Mark season watched".
    property bool seasonsFocus: false
    property int seasonRing: 0
    readonly property bool listFocus: activeFocus && !seasonsFocus

    signal playRequested(string fileId)
    signal closed()

    function openFor(key) {
        showKey = key
        const first = seasons.length > 0 ? seasons[0].episodes[0] : null
        anchorFileId = first ? first.fileId : ""
        selectedSeason = next.fileId ? next.season : (seasons.length > 0 ? seasons[0].number : -1)
        cursor = next.fileId ? -1 : 0
        seasonsFocus = false
        forceActiveFocus()
    }
    function close() { showKey = ""; anchorFileId = ""; closed() }

    function moveCursor(step) {
        // Down from Continue and Up from the first episode stop at the season chips.
        if ((step === 1 && cursor < 0) || (step === -1 && cursor === 0)) {
            enterSeasons(step === 1 ? 0 : -1)
            return
        }
        moveTo(cursor + step)
    }

    // returnTo: where Up (-1) or Down (0) leads back; remembered in the cursor.
    function enterSeasons(returnTo) {
        if (seasons.length === 0) return
        seasonRing = Math.max(0, seasons.findIndex(s => currentSeason !== null && s.number === currentSeason.number))
        if (returnTo !== undefined) cursor = returnTo
        seasonsFocus = true
    }
    function leaveSeasons(toCursor) {
        seasonsFocus = false
        if (toCursor === -1 && !next.fileId) toCursor = 0
        moveTo(toCursor)
    }
    function moveTo(index) {
        const count = currentSeason ? currentSeason.episodes.length : 0
        cursor = Math.max(next.fileId ? -1 : 0, Math.min(count - 1, index))
        if (cursor >= 0) episodes.positionViewAtIndex(cursor, ListView.Contain)
    }

    // Left/Right move the ring and show that season at once; OK on a season
    // goes to its episodes, on "Mark season watched" toggles the mark.
    function seasonsKey(event) {
        switch (event.key) {
        case Qt.Key_Left: case Qt.Key_Right: case Qt.Key_PageUp: case Qt.Key_PageDown: {
            const step = (event.key === Qt.Key_Left || event.key === Qt.Key_PageUp) ? -1 : 1
            seasonRing = Math.max(0, Math.min(seasons.length, seasonRing + step))
            if (seasonRing < seasons.length) {
                selectedSeason = seasons[seasonRing].number
                episodes.positionViewAtBeginning()
            }
            break
        }
        case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Select:
            if (seasonRing < seasons.length) leaveSeasons(0)
            else if (currentSeason) library.setWatched(currentSeason.fileIds, !currentSeason.watchedAll)
            break
        case Qt.Key_Up: leaveSeasons(-1); break
        case Qt.Key_Down: leaveSeasons(0); break
        case Qt.Key_Tab: case Qt.Key_Backtab: case Qt.Key_Escape: case Qt.Key_Backspace: case Qt.Key_Back:
            leaveSeasons(cursor); break
        }
    }

    function switchSeason(step) {
        const i = seasons.findIndex(s => currentSeason !== null && s.number === currentSeason.number)
        if (i + step < 0 || i + step >= seasons.length) return
        selectedSeason = seasons[i + step].number
        if (cursor >= 0) cursor = 0
        episodes.positionViewAtBeginning()
    }

    function playCursor() {
        if (cursor < 0 && next.fileId) playRequested(next.fileId)
        else if (cursorEpisode && cursorEpisode.online) playRequested(cursorEpisode.fileId)
    }

    Keys.onPressed: (event) => {
        if (WindowHelper.isPlayKey(event.key, event.modifiers)) playCursor()
        else if (seasonsFocus) seasonsKey(event)
        else switch (event.key) {
        case Qt.Key_Tab: case Qt.Key_Backtab: enterSeasons(); break
        case Qt.Key_Escape: case Qt.Key_Backspace: case Qt.Key_Back: close(); break
        case Qt.Key_Up: moveCursor(-1); break
        case Qt.Key_Down: moveCursor(1); break
        case Qt.Key_Left: case Qt.Key_PageUp: switchSeason(-1); break
        case Qt.Key_Right: case Qt.Key_PageDown: switchSeason(1); break
        case Qt.Key_Home: moveCursor(-1000); break
        case Qt.Key_End: moveCursor(1000); break
        case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Select: case Qt.Key_Space: playCursor(); break
        case Qt.Key_W:
            if (cursorEpisode) library.setWatched([cursorEpisode.fileId], !cursorEpisode.watched)
            break
        }
        event.accepted = true   // no key moves the poster wall behind the overlay
    }

    function episodeName(e) {
        if (e.title) return e.title
        const dot = e.fileName.lastIndexOf(".")
        return dot > 0 ? e.fileName.substring(0, dot) : e.fileName
    }

    onDChanged: if (showKey && d.key === undefined && anchorFileId) showKey = series.keyOfFile(anchorFileId)

    visible: opacity > 0
    opacity: showKey ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }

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
    // MouseAreas, not TapHandlers: clicks must never reach the poster wall below.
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
        width: Math.min(parent.width - 2 * Theme.sp8, Theme.fs(1280))
        height: Math.min(parent.height - 2 * Theme.sp8, content.implicitHeight + 2 * Theme.sp8)
        radius: Theme.radiusLg * 2
        color: Theme.surfaceContainer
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
                Layout.preferredWidth: Math.min(Theme.fs(300), panel.width * 0.25,
                                                (root.height - 4 * Theme.sp8) / 1.5)
                Layout.preferredHeight: Layout.preferredWidth * 1.5
                source: root.d.posterUrl || ""
                title: root.d.title || ""
                year: root.d.year || 0
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Theme.sp4

                SeriesHeader { }
                ContinueRow { }
                SeasonRow { }

                // No scrollbar (it disturbed the sofa view): the list scrolls with
                // the wheel or by dragging; fades at the edges show there is more.
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: Theme.fs(140)
                    Layout.preferredHeight: episodes.contentHeight

                    ListView {
                        id: episodes
                        anchors.fill: parent
                        clip: true
                        spacing: Theme.sp1
                        boundsBehavior: Flickable.StopAtBounds
                        model: root.currentSeason ? root.currentSeason.episodes : []
                        delegate: EpisodeRow { width: episodes.width }
                    }
                    EdgeFade { anchors.top: parent.top; shown: !episodes.atYBeginning; atTop: true }
                    EdgeFade { anchors.bottom: parent.bottom; shown: !episodes.atYEnd; atTop: false }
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

    component SeriesHeader: ColumnLayout {
        Layout.fillWidth: true
        spacing: Theme.sp2
        Text {
            Layout.fillWidth: true
            Layout.rightMargin: Theme.fs(48)   // room for ✕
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
            text: [root.d.year > 0 ? root.d.year : "",
                   qsTr("%n season(s)", "", root.d.seasonCount || 0),
                   qsTr("%n episode(s)", "", root.d.episodeCount || 0),
                   root.d.unwatchedCount > 0 ? qsTr("%n unwatched", "", root.d.unwatchedCount) : qsTr("all watched")]
                  .filter(s => s).join("   ·   ")
            font.family: Theme.fontFamilyMono
            font.pixelSize: Theme.fs(18)
            color: Theme.primary
        }
        Text { // TMDB: rating, genres
            Layout.fillWidth: true
            visible: text.length > 0
            text: [root.d.rating > 0 ? "★ " + root.d.rating.toFixed(1) : "", (root.d.genres || []).join(", ")]
                  .filter(s => s.length > 0).join("    ·    ")
            elide: Text.ElideRight
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.fs(16)
            color: Theme.tertiary
        }
        Text { // TMDB plot
            Layout.fillWidth: true
            visible: text.length > 0
            text: root.d.overview || ""
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.fs(17)
            lineHeight: 1.3
            color: Theme.fgSurface
        }
    }

    // "Continue: S02E05 · Title", or a note when there is nothing left to play.
    component ContinueRow: RowLayout {
        Layout.topMargin: Theme.sp2
        spacing: Theme.sp5

        Button {
            id: continueButton
            visible: !!root.next.fileId
            implicitHeight: Theme.fs(68)
            leftPadding: Theme.sp8
            rightPadding: Theme.sp8
            hoverEnabled: true
            focusPolicy: Qt.NoFocus   // the overlay keeps the keys
            onClicked: root.playRequested(root.next.fileId)
            background: Rectangle {
                radius: height / 2
                color: continueButton.down ? Theme.primary : continueButton.hovered ? Theme.primary : Theme.primaryContainer
                Behavior on color { ColorAnimation { duration: Theme.animFast } }
                border.color: Theme.focusRing
                border.width: root.listFocus && root.cursor < 0 ? Theme.focusRingWidth : 0
            }
            contentItem: Text {
                text: "▶   " + (root.anyWatched ? qsTr("Continue: %1").arg(root.next.label || "")
                                                : qsTr("Play %1").arg(root.next.label || ""))
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: Theme.fs(24)
                font.weight: Font.ExtraBold
                color: Theme.fgPrimaryContainer
            }
        }
        Text {
            Layout.fillWidth: true
            text: root.next.fileId ? root.episodeName(root.next)
                : root.d.unwatchedCount > 0 ? qsTr("The next episode is on a drive that is not connected.")
                                            : qsTr("All episodes watched.")
            elide: Text.ElideRight
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.fs(root.next.fileId ? 18 : 20)
            color: root.next.fileId ? Theme.fgSurfaceVariant : Theme.tertiary
        }
    }

    component SeasonRow: RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: Theme.sp2
        spacing: Theme.sp3
        Flow {
            Layout.fillWidth: true
            spacing: Theme.sp2
            Repeater {
                model: root.seasons
                BigChip {
                    required property var modelData
                    required property int index
                    text: modelData.label
                    active: root.currentSeason !== null && modelData.number === root.currentSeason.number
                    keyFocus: root.activeFocus && root.seasonsFocus && root.seasonRing === index
                    onClicked: root.selectedSeason = modelData.number
                }
            }
        }
        BigChip {
            Layout.alignment: Qt.AlignTop
            visible: root.currentSeason !== null
            keyFocus: root.activeFocus && root.seasonsFocus && root.seasonRing === root.seasons.length
            text: root.currentSeason && root.currentSeason.watchedAll ? qsTr("Mark season unwatched")
                                                                      : qsTr("Mark season watched")
            onClicked: root.library.setWatched(root.currentSeason.fileIds, !root.currentSeason.watchedAll)
        }
    }

    // Soft fade over the top or bottom edge of the episode list while it can
    // scroll further that way; clicks go through to the rows.
    component EdgeFade: Rectangle {
        id: fade
        property bool shown
        property bool atTop
        width: parent.width
        height: Theme.fs(40)
        enabled: false
        opacity: shown ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: Theme.animFast } }
        gradient: Gradient {
            GradientStop { position: 0; color: fade.atTop ? Theme.surfaceContainer : "transparent" }
            GradientStop { position: 1; color: fade.atTop ? "transparent" : Theme.surfaceContainer }
        }
    }

    // One episode: label, title, length, watched mark (click toggles), Play.
    component EpisodeRow: Rectangle {
        id: row
        required property var modelData
        required property int index
        readonly property bool playable: modelData.online
        readonly property bool keyFocus: root.listFocus && root.cursor === index
        height: Theme.fs(60)
        radius: Theme.radiusLg
        color: rowHover.hovered || keyFocus ? Theme.surfaceContainerHigh : Theme.surfaceContainerLow
        border.color: Theme.focusRing
        border.width: keyFocus ? Theme.focusRingWidth : 0
        opacity: playable ? 1 : 0.55
        HoverHandler { id: rowHover }
        ProgressTrack { // stopped partway (mpv)
            visible: (row.modelData.progress || 0) > 0
            value: row.modelData.progress || 0
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: Theme.radiusLg
            anchors.rightMargin: Theme.radiusLg
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.sp4
            anchors.rightMargin: Theme.sp3
            spacing: Theme.sp4

            Text {
                Layout.preferredWidth: Theme.fs(110)
                text: row.modelData.label
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.fs(17)
                color: Theme.primary
            }
            Text {
                Layout.fillWidth: true
                text: root.episodeName(row.modelData)
                elide: Text.ElideRight
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.fs(18)
                font.weight: Font.DemiBold
                color: Theme.fgSurface
            }
            Text {
                text: row.modelData.durationMs > 0 ? Theme.formatDuration(row.modelData.durationMs) : ""
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.fs(15)
                color: Theme.outline
            }
            AbstractButton { // watched mark: click to toggle
                id: watchedToggle
                implicitWidth: Theme.fs(40)
                implicitHeight: Theme.fs(40)
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                ToolTip.visible: hovered
                ToolTip.text: row.modelData.watched ? qsTr("Watched – click to mark as unwatched")
                                                    : qsTr("Mark as watched")
                onClicked: root.library.setWatched([row.modelData.fileId], !row.modelData.watched)
                background: Rectangle {
                    radius: width / 2
                    color: row.modelData.watched ? Theme.p20 : watchedToggle.hovered ? Theme.p10 : "transparent"
                    border.width: 2
                    border.color: row.modelData.watched ? Theme.primary : Theme.outlineVariant
                }
                contentItem: Text {
                    text: "✓"
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.pixelSize: Theme.fs(20)
                    font.weight: Font.Bold
                    color: row.modelData.watched ? Theme.primary : Theme.outlineVariant
                }
            }
            BigChip {
                text: "▶  " + qsTr("Play")
                enabled: row.playable
                active: (rowHover.hovered || row.keyFocus) && row.playable
                onClicked: root.playRequested(row.modelData.fileId)
            }
        }
    }
}
