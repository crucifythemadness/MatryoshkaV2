import QtQuick
import QtQuick.Controls

// The library as a sortable table (view mode "table").
// * Click a header to sort, click again to reverse.
// * Drag the line between two column headers to move it: the column on the
//   left grows, the one on the right shrinks (splitter model), nothing else
//   moves. Widths are saved per layout set (windowed / full screen) when the
//   drag ends. "Title" takes the remaining width, and the other columns shrink
//   to fit if needed, so there is never a horizontal scrollbar.
// * The selection is kept by file id, so it survives sorting and filtering.
//   The owner holds it; this view only asks for changes (selectRequested).
Item {
    id: root

    property LibraryFilterProxy proxy
    property AppConfig appConfig
    property bool fullscreenLayout: false
    property string selectedId

    signal activated(string fileId)
    signal selectRequested(string fileId)

    readonly property int rowHeight: Theme.fs(40)
    readonly property bool seriesMode: proxy.mediaType === "episode"
    // Series: "Show" is sorted show -> season -> episode (LibraryFilterProxy).
    readonly property var columns: [
        { key: "online", title: "", sort: "", width: 32, min: 32, fixed: true },
        { key: "title", title: seriesMode ? qsTr("Show") : qsTr("Title"), sort: "title", width: 0, min: 200 }
    ].concat(seriesMode
        ? [{ key: "episode", title: qsTr("Ep."), sort: "episode", width: 92, min: 70 },
           { key: "episodeTitle", title: qsTr("Episode title"), sort: "episodeTitle", width: 200, min: 100 }]
        : [{ key: "year", title: qsTr("Year"), sort: "year", width: 64, min: 52 }]
    ).concat([
        { key: "resolution", title: qsTr("Quality"), sort: "resolution", width: 84, min: 64 },
        { key: "codec", title: qsTr("Codec"), sort: "codec", width: 112, min: 70 },
        { key: "audio", title: qsTr("Audio"), sort: "", width: 110, min: 60 },
        { key: "subs", title: qsTr("Subtitles"), sort: "", width: 110, min: 60 },
        { key: "duration", title: qsTr("Length"), sort: "duration", width: 76, min: 60 },
        { key: "size", title: qsTr("Size"), sort: "size", width: 86, min: 64 },
        { key: "drive", title: qsTr("Drive"), sort: "drive", width: 150, min: 80 }
    ])
    property var widths: ({})          // stored (wanted) widths per column key
    // What is actually drawn: `widths` shrunk to fit, plus the title's share.
    readonly property var effectiveWidths: fitWidths(widths, list.width - Theme.sp4)
    property var resize: null          // the boundary being dragged, see beginResize()

    function loadWidths() {
        const w = {}
        for (const c of columns)
            w[c.key] = (c.fixed || c.key === "title") ? Theme.fs(c.width)
                     : appConfig.layoutValue(fullscreenLayout, "col." + c.key, Theme.fs(c.width))
        widths = w
    }

    // If the columns plus the title's minimum do not fit, each column gives up
    // the same share of its slack above its minimum.
    function fitWidths(stored, available) {
        const w = {}
        let sum = 0
        let slack = 0
        let titleMin = 0
        for (const c of columns) {
            if (c.key === "title") { titleMin = Theme.fs(c.min); continue }
            w[c.key] = stored[c.key] || Theme.fs(c.width)
            sum += w[c.key]
            if (!c.fixed) slack += Math.max(0, w[c.key] - Theme.fs(c.min))
        }
        const excess = sum + titleMin - available
        if (excess > 0 && slack > 0) {
            const share = Math.min(1, excess / slack)
            for (const c of columns)
                if (c.key !== "title" && !c.fixed) {
                    const cut = Math.max(0, w[c.key] - Theme.fs(c.min)) * share
                    w[c.key] -= cut
                    sum -= cut
                }
        }
        w.title = Math.max(titleMin, available - sum)
        return w
    }

    function widthOf(key) {
        return effectiveWidths[key] || 0
    }

    // Splitter model: the boundary right of column i moves, columns i and i+1
    // trade width. The fitted layout is taken over first so nothing jumps.
    function beginResize(i, x) {
        widths = Object.assign({}, effectiveWidths)
        resize = { left: columns[i], right: columns[i + 1], x0: x,
                   startLeft: effectiveWidths[columns[i].key], startRight: effectiveWidths[columns[i + 1].key] }
    }

    function resizeTo(x) {
        if (!resize) return
        const total = resize.startLeft + resize.startRight
        const left = Math.max(Theme.fs(resize.left.min),
                              Math.min(total - Theme.fs(resize.right.min), resize.startLeft + x - resize.x0))
        const copy = Object.assign({}, widths)
        if (resize.left.key !== "title")   // the title is whatever is left
            copy[resize.left.key] = left
        copy[resize.right.key] = total - left
        widths = copy
    }

    function endResize() {
        resize = null
        for (const c of columns)
            if (!c.fixed && c.key !== "title")
                appConfig.setLayoutValue(fullscreenLayout, "col." + c.key, Math.round(widths[c.key]))
    }

    function sortBy(key) {
        if (!key) return
        proxy.sortAscending = (proxy.sortKey === key) ? !proxy.sortAscending : true
        proxy.sortKey = key
        appConfig.setSectionValue("library", "sortKey", key)
        appConfig.setSectionValue("library", "sortAscending", proxy.sortAscending)
    }

    function languages(list) {
        if (!list || list.length === 0) return "–"
        const up = list.map(l => l.toUpperCase())
        return up.length > 3 ? up.slice(0, 3).join(" ") + " +" + (up.length - 3) : up.join(" ")
    }

    function focusList() { list.forceActiveFocus() }   // LibraryView.focusList

    function selectRow(row) {
        if (list.count === 0) return
        row = Math.max(0, Math.min(list.count - 1, row))
        selectRequested(proxy.idAt(row))
        list.currentIndex = row
    }

    // Rows are marked by file id; currentIndex is only the scroll cursor. It is
    // re-found later because the ListView applies model changes in batches and
    // would shift an index set while a filter change is still in progress.
    function restoreSelection() {
        list.currentIndex = selectedId ? proxy.rowOfId(selectedId) : -1
    }

    onFullscreenLayoutChanged: loadWidths()
    onColumnsChanged: loadWidths()
    onSelectedIdChanged: Qt.callLater(restoreSelection)
    Component.onCompleted: loadWidths()

    Connections {
        target: root.proxy
        function onLayoutChanged() { Qt.callLater(root.restoreSelection) }
        function onModelReset() { Qt.callLater(root.restoreSelection) }
        function onCountChanged() { Qt.callLater(root.restoreSelection) }
    }

    // ── Header ───────────────────────────────────────────────────────────
    Rectangle {
        id: header
        width: parent.width
        height: Theme.fs(34)
        color: Theme.surfaceContainerLow
        z: 2

        Row {
            x: Theme.sp2
            height: parent.height
            Repeater {
                model: root.columns
                delegate: HeaderCell {}
            }
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.outlineVariant }
    }

    component HeaderCell: Item {
        id: cell
        required property var modelData
        required property int index
        readonly property bool sorted: root.proxy.sortKey === modelData.sort && modelData.sort !== ""
        z: root.columns.length - index   // the boundary handle reaches into the next cell
        width: root.widthOf(modelData.key)
        height: header.height

        Text {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: Theme.sp2
            width: parent.width - Theme.sp3
            text: cell.modelData.title + (cell.sorted ? (root.proxy.sortAscending ? "  ▲" : "  ▼") : "")
            font.family: Theme.fontFamilyHeadline
            font.pixelSize: Theme.labelMd
            font.weight: Font.Bold
            font.letterSpacing: Theme.lsWide / 2
            font.capitalization: Font.AllUppercase
            color: cell.sorted ? Theme.primary : Theme.fgSurfaceVariant
            elide: Text.ElideRight
        }
        MouseArea {
            anchors.fill: parent
            enabled: cell.modelData.sort !== ""
            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: root.sortBy(cell.modelData.sort)
        }
        MouseArea { // resize handle on the boundary to the next column
            visible: !cell.modelData.fixed && cell.index < root.columns.length - 1
            x: parent.width - 4
            z: 1
            width: 8
            height: parent.height
            cursorShape: Qt.SplitHCursor
            onPressed: (mouse) => root.beginResize(cell.index, mapToItem(root, mouse.x, 0).x)
            onPositionChanged: (mouse) => root.resizeTo(mapToItem(root, mouse.x, 0).x)
            onReleased: root.endResize()
            onCanceled: root.endResize()
            Rectangle { anchors.centerIn: parent; width: 1; height: parent.height * 0.5; color: Theme.outlineVariant }
        }
    }

    // ── Rows ─────────────────────────────────────────────────────────────
    ListView {
        id: list
        anchors.top: header.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        clip: true
        model: root.proxy
        focus: true
        keyNavigationEnabled: false // keys go through selectRow()
        highlightMoveDuration: 0
        currentIndex: -1
        boundsBehavior: Flickable.StopAtBounds
        reuseItems: true
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

        Keys.onPressed: (event) => {
            const page = Math.max(1, Math.floor(height / root.rowHeight) - 1)
            const row = root.proxy.rowOfId(root.selectedId)
            if (event.key === Qt.Key_Down) root.selectRow(row < 0 ? 0 : row + 1)
            else if (event.key === Qt.Key_Up) root.selectRow(row < 0 ? 0 : row - 1)
            else if (event.key === Qt.Key_PageDown) root.selectRow(row + page)
            else if (event.key === Qt.Key_PageUp) root.selectRow(row - page)
            else if (event.key === Qt.Key_Home) root.selectRow(0)
            else if (event.key === Qt.Key_End) root.selectRow(count - 1)
            else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) root.activated(root.selectedId)
            else return
            event.accepted = true
        }

        delegate: LibraryRow {
            width: list.width
            height: root.rowHeight
            table: root
            selected: fileId === root.selectedId
            onClicked: { root.selectRow(index); list.forceActiveFocus() }
            onDoubleClicked: root.activated(fileId)
        }
    }
}
