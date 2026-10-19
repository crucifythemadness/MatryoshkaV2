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
