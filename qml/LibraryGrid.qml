import QtQuick
import QtQuick.Controls

// Library mode, view "Poster grid": the filtered library as poster cards.
// Click selects (details pane), double-click plays; offline movies are dimmed.
GridView {
    id: root

    property LibraryFilterProxy proxy
    property string selectedId

    signal activated(string fileId)
    signal selectRequested(string fileId) // the owner holds the selection

    // Keep the selected poster in view after filtering or sorting; deferred
    // until the view has applied the model changes.
    function revealSelection() {
        const row = selectedId ? proxy.rowOfId(selectedId) : -1
        if (row >= 0)
            positionViewAtIndex(row, GridView.Contain)
    }
    onSelectedIdChanged: Qt.callLater(revealSelection)
    Connections {
        target: root.proxy
        function onLayoutChanged() { Qt.callLater(root.revealSelection) }
        function onCountChanged() { Qt.callLater(root.revealSelection) }
    }

    readonly property int columns: Math.max(2, Math.floor(width / Theme.fs(180)))

    // Keys like the table and card list (also for a remote after switching
    // over from the Media Center): arrows, Page Up/Down, Home/End, Enter plays.
    function selectIndex(index) {
        if (count === 0) return
        selectRequested(proxy.idAt(Math.max(0, Math.min(count - 1, index))))
    }
    keyNavigationEnabled: false // keys go through selectIndex()
    Keys.onPressed: (event) => {
        const page = columns * Math.max(1, Math.floor(height / cellHeight))
        const row = proxy.rowOfId(selectedId)
        const from = (step) => selectIndex(row < 0 ? 0 : row + step)   // nothing selected: the first
        switch (event.key) {
        case Qt.Key_Left: from(-1); break
        case Qt.Key_Right: from(1); break
        case Qt.Key_Up: from(-columns); break
        case Qt.Key_Down: from(columns); break
        case Qt.Key_PageUp: from(-page); break
        case Qt.Key_PageDown: from(page); break
        case Qt.Key_Home: selectIndex(0); break
        case Qt.Key_End: selectIndex(count - 1); break
        case Qt.Key_Return: case Qt.Key_Enter: if (selectedId) activated(selectedId); break
        default: return
        }
        event.accepted = true
    }

    model: proxy
    clip: true
    cellWidth: Math.floor(width / columns)
    cellHeight: Math.round((cellWidth - 2 * Theme.sp3) * 1.5 + 2 * Theme.sp3 + Theme.fs(44))
    boundsBehavior: Flickable.StopAtBounds
    cacheBuffer: cellHeight * 2
    reuseItems: true
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    delegate: MovieCard {
        width: root.cellWidth
        height: root.cellHeight
        selectable: true
        selected: fileId === root.selectedId
        onClicked: root.selectRequested(fileId)
        onDoubleClicked: root.activated(fileId)
    }
}
