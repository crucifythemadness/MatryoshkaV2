import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Media Center mode: everything is operable with the mouse alone. Shows only
// what is on an online drive (both proxies have onlineOnly set). The Movies /
// Series switch picks the poster wall; quality chips (movies), sort buttons
// and an A-Z strip replace typing; a click opens the details with a large
// Play (movie) or Continue (show) button. The header uses one or two rows,
// whatever fits the window (small screens, large font, several Wake chips).
// It also works with the keyboard alone, so an IR remote with a FLIRC receiver
// (which sends key presses) can drive it; the keys are listed in About ›
// Remote control (RemoteKeysPage.qml).
Rectangle {
    id: root

    property LibraryModel library
    property LibraryFilterProxy proxy        // movies, onlineOnly: true
    property SeriesModel series
    property SeriesFilterProxy seriesProxy   // shows, onlineOnly: true
    property FoldersModel folders            // sleeping network machines (Wake-on-LAN)
    property AppConfig appConfig

    signal playRequested(string fileId)
    signal wakeRequested(string volumeId)

    // Set once from config; the switch assigns it (and saves it).
    property string mediaType: appConfig.sectionValue("mediacenter", "mediaType")
    readonly property bool seriesMode: mediaType === "episode"
    readonly property var activeProxy: seriesMode ? seriesProxy : proxy
    readonly property var activeWall: seriesMode ? showWall : movieWall
    // First letters that have titles (A-Z strip and letter keys).
    readonly property var initials: seriesMode
        ? (series.revision >= 0 ? series.initials(true) : [])
        : (library.revision >= 0 ? library.initials(true, "movie") : [])
    // A key was used: the current poster shows the focus frame until the mouse moves.
    property bool keyNav: false
    // Remote control works TV-style in three areas: "wall" (posters), "header"
    // (Movies/Series, Wake, filter and sort chips) and "strip" (A-Z). The wall
    // keeps the keyboard focus throughout; the areas only move a ring.
    property string zone: "wall"
    property string headerId: ""     // "<kind>:<value>", see headerItems
    property string stripLetter: ""  // "★" = All
    // The header controls in reading order, as ids for headerId.
    readonly property var headerItems: {
        const ids = ["type:movie", "type:episode"]
        for (const h of (folders ? folders.sleepingHosts : []))
            ids.push("wake:" + h.volumeId)
        if (!seriesMode)
            ids.push("res:", "res:4K", "res:1080p", "res:720p", "hdr:")
        for (const o of sortOptions)
            ids.push("sort:" + o.key)
        return ids
    }
    readonly property var stripLetters: ["★"].concat("#ABCDEFGHIJKLMNOPQRSTUVWXYZ".split("").filter(c => initials.indexOf(c) >= 0))
    function headerFocus(id) { return keyNav && zone === "header" && headerId === id }

    readonly property var sortOptions: [
        { key: "title", label: qsTr("A–Z"), ascending: true },
        { key: "added", label: qsTr("Newest"), ascending: false },
        { key: "year", label: qsTr("Year"), ascending: false },
        { key: "played", label: qsTr("Last played"), ascending: false }
    ]

    function setSort(option) {   // both walls share the sort order
        for (const p of [proxy, seriesProxy]) {
            p.sortKey = option.key
            p.sortAscending = option.ascending
        }
        appConfig.setSectionValue("mediacenter", "sortKey", option.key)
        appConfig.setSectionValue("mediacenter", "sortAscending", option.ascending)
    }

    function setMediaType(kind) {
        mediaType = kind
        appConfig.setSectionValue("mediacenter", "mediaType", kind)
    }

    // ── Keyboard / remote control ────────────────────────────────────────
    function focusWall() { activeWall.forceActiveFocus() }

    function openCurrent() {
        const item = activeWall.currentItem
        if (!item) return
        if (seriesMode) seriesDetail.openFor(item.showKey)
        else detail.openFor(item.fileId)
    }

    // Play without opening the details: the movie, or the show's next episode.
    function playCurrent() {
        const item = activeWall.currentItem
        if (!item) return
        if (!seriesMode) { playRequested(item.fileId); return }
        const next = series.details(item.showKey).next || {}
        if (next.fileId) playRequested(next.fileId)
        else seriesDetail.openFor(item.showKey)
    }

    // The frame goes on the current poster if it is in view, otherwise on the
    // top-left one the user is looking at.
    function revealCurrent() {
        const wall = activeWall
        if (wall.count === 0) return
        const item = wall.currentItem
        const inView = wall.currentIndex >= 0 && item && item.y >= wall.contentY
                       && item.y + item.height <= wall.contentY + wall.height
        if (!inView)
            wall.currentIndex = Math.max(0, wall.indexAt(wall.cellWidth / 2, wall.contentY + wall.cellHeight / 2))
    }

    // The first key after the mouse only shows the frame.
    function moveBy(step) {
        const wall = activeWall
        if (wall.count === 0) return
        if (!keyNav || wall.currentIndex < 0) { revealCurrent(); return }
        wall.currentIndex = Math.max(0, Math.min(wall.count - 1, wall.currentIndex + step))
        wall.positionViewAtIndex(wall.currentIndex, GridView.Contain)
    }

    function enterWall() { zone = "wall"; revealCurrent() }
    function enterHeader() { zone = "header"; headerId = "type:" + mediaType }
    function enterStrip() { zone = "strip"; stripLetter = activeProxy.initial || "★" }
    // Tab / Shift+Tab: posters → header → A-Z strip → posters.
    function nextZone(step) {
        const zones = ["wall", "header", "strip"]
        const next = zones[(zones.indexOf(zone) + step + zones.length) % zones.length]
        if (next === "wall") enterWall()
        else if (next === "header") enterHeader()
        else enterStrip()
    }

    function activateHeader(id) {
        const kind = id.slice(0, id.indexOf(":"))
        const value = id.slice(id.indexOf(":") + 1)
        switch (kind) {
        case "type": setMediaType(value); break
        case "wake": wakeRequested(value); break
        case "res": proxy.resolutions = value === "" ? [] : [value]; break
        case "hdr": proxy.hdrOnly = !proxy.hdrOnly; break
        case "sort": setSort(sortOptions.find(o => o.key === value)); break
        }
    }

    function nextSort() {
        const i = sortOptions.findIndex(o => o.key === activeProxy.sortKey)
        setSort(sortOptions[(i + 1) % sortOptions.length])
    }

    // A letter or digit key does what the A-Z strip does: show only that
    // letter; the same key again shows everything.
    function filterByKey(text) {
        const c = /^[0-9]$/.test(text) ? "#" : text.toUpperCase()
        if (!/^[A-Z#]$/.test(c) || initials.indexOf(c) < 0) return false
        activeProxy.initial = activeProxy.initial === c ? "" : c
        activeWall.currentIndex = 0
        return true
    }

    // Up in the top row leaves for the header, Right in the last column for the
    // A-Z strip (with a visible frame; an empty wall leaves at once).
    function wallKey(event) {
        const wall = activeWall
        const page = wall.columns * Math.max(1, Math.floor(wall.height / wall.cellHeight))
        const shown = keyNav && wall.currentIndex >= 0
        // Without a visible frame, OK and Play first show which poster they would take.
        if (WindowHelper.isPlayKey(event.key, event.modifiers)) {
            if (keyNav) playCurrent(); else moveBy(0)
            return true
        }
        switch (event.key) {
        case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Select:
            if (keyNav) openCurrent(); else moveBy(0)
            break
        case Qt.Key_Left: moveBy(-1); break
        case Qt.Key_Right:
            if (wall.count === 0 || (shown && (wall.currentIndex % wall.columns === wall.columns - 1
                                               || wall.currentIndex === wall.count - 1))) enterStrip()
            else moveBy(1)
            break
        case Qt.Key_Up:
            if (wall.count === 0 || (shown && wall.currentIndex < wall.columns)) enterHeader()
            else moveBy(-wall.columns)
            break
        case Qt.Key_Down: moveBy(wall.columns); break
        case Qt.Key_PageUp: moveBy(-page); break
        case Qt.Key_PageDown: moveBy(page); break
        case Qt.Key_Home: moveBy(-wall.count); break
        case Qt.Key_End: moveBy(wall.count); break
        case Qt.Key_Escape: case Qt.Key_Backspace: case Qt.Key_Back:
            if (activeProxy.initial === "") return false
            activeProxy.initial = ""
            break
        default: return false
        }
        return true
    }

    // Left/Right move along the header controls, OK chooses, Down goes back.
    function headerKey(event) {
        const i = Math.max(0, headerItems.indexOf(headerId))
        switch (event.key) {
        case Qt.Key_Left: headerId = headerItems[Math.max(0, i - 1)]; break
        case Qt.Key_Right: headerId = headerItems[Math.min(headerItems.length - 1, i + 1)]; break
        case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Select: activateHeader(headerItems[i]); break
        case Qt.Key_Up: break
        case Qt.Key_Down: case Qt.Key_Escape: case Qt.Key_Backspace: case Qt.Key_Back: enterWall(); break
        default: return false
        }
        return true
    }

    // Up/Down move along the letters that have titles, OK filters like a
    // click, Left goes back to the posters.
    function stripKey(event) {
        const letters = stripLetters
        const i = Math.max(0, letters.indexOf(stripLetter))
        switch (event.key) {
        case Qt.Key_Up: stripLetter = letters[Math.max(0, i - 1)]; break
        case Qt.Key_Down: stripLetter = letters[Math.min(letters.length - 1, i + 1)]; break
        case Qt.Key_Home: stripLetter = letters[0]; break
        case Qt.Key_End: stripLetter = letters[letters.length - 1]; break
        case Qt.Key_Return: case Qt.Key_Enter: case Qt.Key_Select:
            activeProxy.initial = (letters[i] === "★" || activeProxy.initial === letters[i]) ? "" : letters[i]
            activeWall.currentIndex = 0
            break
        case Qt.Key_Right: break
        case Qt.Key_Left: case Qt.Key_Escape: case Qt.Key_Backspace: case Qt.Key_Back: enterWall(); break
        default: return false
        }
        return true
    }

    // Keys for every area first, then the area's own; letters filter anywhere.
    function viewKey(event) {
        let handled = true
        switch (event.key) {
        case Qt.Key_Tab: nextZone(1); break
        case Qt.Key_Backtab: nextZone(-1); break
        case Qt.Key_F3: nextSort(); break
        default:
            handled = zone === "header" ? headerKey(event) : zone === "strip" ? stripKey(event) : wallKey(event)
            if (!handled && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)))
                handled = filterByKey(event.text)
        }
        if (handled) keyNav = true
        return handled
    }

    // Keys reach the root when a header control had the focus; the wall takes it back.
    Keys.onPressed: (event) => {
        focusWall()
        event.accepted = viewKey(event)
    }
    onVisibleChanged: if (visible) Qt.callLater(focusWall)
    onSeriesModeChanged: if (visible) Qt.callLater(focusWall)
    Component.onCompleted: if (visible) Qt.callLater(focusWall)

    // The mouse is in charge again once it really moves (not when the wall
    // scrolls under a resting pointer).
    HoverHandler {
        property point last
        onPointChanged: {
            const p = point.scenePosition
            if (Math.abs(p.x - last.x) + Math.abs(p.y - last.y) > 4) { root.keyNav = false; root.zone = "wall" }
            last = p
        }
    }

    color: Theme.surfaceContainerLowest

    // The poster wall layout shared by movies and shows.
    component PosterWall: GridView {
        readonly property int columns: Math.max(3, Math.floor(width / Theme.fs(230)))
        cellWidth: Math.floor(width / columns)
        cellHeight: Math.round((cellWidth - 2 * Theme.sp3) * 1.5 + 2 * Theme.sp3 + Theme.fs(28))
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        cacheBuffer: cellHeight * 2
        reuseItems: true
        // Keys are handled by the view (wallKey), which also knows the paging,
        // letter and Movies/Series keys; the GridView's own arrows would bypass it.
        keyNavigationEnabled: false
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded; width: Theme.fs(14) }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp6
        spacing: Theme.sp4

        // One row when everything fits, otherwise two: title, switch and Wake
        // chips above, filters (left) and sorting (right) below. The chip groups
        // scroll sideways as a last resort, so the header never pushes the
        // poster wall and the A-Z strip out of the window.
        GridLayout {
            id: header
            readonly property bool wide: leftGroup.implicitWidth + columnSpacing + rightGroup.implicitWidth <= width
            Layout.fillWidth: true
            columns: wide ? 2 : 1
            columnSpacing: Theme.sp6
            rowSpacing: Theme.sp3

            RowLayout {
                id: leftGroup
                Layout.fillWidth: !header.wide
                Layout.minimumWidth: 0
                spacing: Theme.sp4

                Column {
                    Text {
                        text: qsTr("Ready to play")
                        font.family: Theme.fontFamilyHeadline
                        font.pixelSize: Theme.fs(34)
                        font.weight: Font.ExtraBold
                        color: Theme.fgSurface
                    }
                    Text {
                        text: root.seriesMode ? qsTr("%n show(s) on connected drives", "", root.seriesProxy.count)
                                              : qsTr("%n movie(s) on connected drives", "", root.proxy.count)
                        font.family: Theme.fontFamilyBody
                        font.pixelSize: Theme.fs(16)
                        color: Theme.fgSurfaceVariant
                    }
                }

                SegmentedControl {
                    Layout.leftMargin: Theme.sp4
                    segmentHeight: Theme.fs(44)
                    fontSize: Theme.fs(16)
                    value: root.mediaType
                    keyFocusValue: root.keyNav && root.zone === "header" && root.headerId.startsWith("type:") ? root.headerId.slice(5) : ""
                    model: [{ label: qsTr("Movies"), value: "movie", icon: "mediacenter" },
                            { label: qsTr("Series"), value: "episode", icon: "library" }]
                    onActivated: (kind) => root.setMediaType(kind)
                }

                // A machine with network shares is asleep: its movies are missing
                // here. Only this part scrolls when there are many machines.
                ChipScroller {
                    id: wakeChips
                    visible: wakeRepeater.count > 0
                    Layout.leftMargin: Theme.sp2
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.maximumWidth: wakeChips.implicitWidth
                    Repeater {
                        id: wakeRepeater
                        model: root.folders ? root.folders.sleepingHosts : []
                        BigChip {
                            required property var modelData
                            text: qsTr("Wake %1").arg(modelData.host)
                            keyFocus: root.headerFocus("wake:" + modelData.volumeId)
                            onClicked: root.wakeRequested(modelData.volumeId)
                        }
                    }
                }
            }

            ChipScroller {
                id: rightGroup
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: Theme.sp4

                Item { visible: header.wide; Layout.fillWidth: true }   // one row: chips to the right

                Row {
                    visible: !root.seriesMode
                    spacing: Theme.sp2
                    Repeater {
                        model: [{ label: qsTr("All"), value: "" }, { label: "4K", value: "4K" },
                                { label: "1080p", value: "1080p" }, { label: "720p", value: "720p" }]
                        BigChip {
                            required property var modelData
                            text: modelData.label
                            active: modelData.value === "" ? root.proxy.resolutions.length === 0
                                                           : root.proxy.resolutions.indexOf(modelData.value) >= 0
                            keyFocus: root.headerFocus("res:" + modelData.value)
                            onClicked: root.proxy.resolutions = modelData.value === "" ? [] : [modelData.value]
                        }
                    }
                    BigChip {
                        text: "HDR"
                        active: root.proxy.hdrOnly
                        keyFocus: root.headerFocus("hdr:")
                        onClicked: root.proxy.hdrOnly = !root.proxy.hdrOnly
                    }
                }

                // Only shown in one row, but always counted, so the width that
                // decides one or two rows is the same in both.
                Rectangle {
                    visible: !root.seriesMode
                    opacity: header.wide ? 1 : 0
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: Theme.fs(36)
                    color: Theme.outlineVariant
                }

                Item { visible: !header.wide; Layout.fillWidth: true }  // two rows: sorting to the right

                Row {
                    spacing: Theme.sp2
                    Repeater {
                        model: root.sortOptions
                        BigChip {
                            required property var modelData
                            text: modelData.label
                            active: root.activeProxy.sortKey === modelData.key
                            keyFocus: root.headerFocus("sort:" + modelData.key)
                            onClicked: root.setSort(modelData)
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.sp3

            // Two walls, each keeps its own scroll position.
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                PosterWall {
                    id: movieWall
                    anchors.fill: parent
                    visible: !root.seriesMode
                    model: root.proxy
                    delegate: MovieCard {
                        required property int index
                        width: movieWall.cellWidth
                        height: movieWall.cellHeight
                        keyFocus: root.keyNav && root.zone === "wall" && movieWall.activeFocus && GridView.isCurrentItem
                        onClicked: { movieWall.currentIndex = index; detail.openFor(fileId) }
                    }
                }
                PosterWall {
                    id: showWall
                    anchors.fill: parent
                    visible: root.seriesMode
                    model: root.seriesProxy
                    delegate: SeriesCard {
                        required property int index
                        width: showWall.cellWidth
                        height: showWall.cellHeight
                        keyFocus: root.keyNav && root.zone === "wall" && showWall.activeFocus && GridView.isCurrentItem
                        onClicked: { showWall.currentIndex = index; seriesDetail.openFor(showKey) }
                    }
                }
            }

            AlphabetStrip {
                Layout.fillHeight: true
                Layout.preferredWidth: Theme.fs(44)
                proxy: root.activeProxy
                available: root.initials
                keyLetter: root.keyNav && root.zone === "strip" ? root.stripLetter : ""
            }
        }
    }

    EmptyState {
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.sp8, Theme.fs(560))
        visible: root.activeProxy.count === 0
        iconName: "mediacenter"
        readonly property bool filtered: root.activeProxy.initial !== ""
                                         || (!root.seriesMode && (root.proxy.resolutions.length > 0 || root.proxy.hdrOnly))
        title: filtered ? (root.seriesMode ? qsTr("No shows match") : qsTr("No movies match"))
                        : (root.seriesMode ? qsTr("No series on connected drives") : qsTr("No movies on connected drives"))
        text: filtered ? qsTr("Choose \"All\" or another letter to see more.")
                       : qsTr("Connect a drive, or add and scan folders in Library mode.")
    }

    MediaCenterDetail {
        id: detail
        anchors.fill: parent
        library: root.library
        onPlayRequested: (fileId) => root.playRequested(fileId)
        onClosed: root.focusWall()
    }

    MediaCenterSeriesDetail {
        id: seriesDetail
        anchors.fill: parent
        library: root.library
        series: root.series
        onPlayRequested: (fileId) => root.playRequested(fileId)
        onClosed: root.focusWall()
    }
}
