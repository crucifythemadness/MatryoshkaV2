import QtQuick
import QtQuick.Controls

// Library mode, view "Card list": one wide card per movie (LibraryCard).
// Click selects (details pane), double-click or Enter plays; the arrow keys,
// Page Up/Down, Home and End move the selection like in the table. The owner
// holds the selection by file id; currentIndex is only the scroll cursor.
ListView {
    id: root

    property LibraryFilterProxy proxy
    property string selectedId

    signal activated(string fileId)
    signal selectRequested(string fileId)

    readonly property int cardHeight: Theme.fs(104)

    // One measurement for all cards: their columns are sized in characters.
    // `font.pixelSize` in the expression re-evaluates it on font slider changes;
    // advanceWidth() alone is a method call and would never update.
    readonly property real charWidth: mono.font.pixelSize > 0 ? mono.advanceWidth("0") : 7
    FontMetrics {
        id: mono
        font.family: Theme.fontFamilyMono
        font.pixelSize: Theme.monoMd
    }

    function selectRow(row) {
        if (count === 0) return
        row = Math.max(0, Math.min(count - 1, row))
        selectRequested(proxy.idAt(row))
        currentIndex = row
    }

    // Deferred: the view applies model changes in batches (see LibraryTable).
    function restoreSelection() {
        currentIndex = selectedId ? proxy.rowOfId(selectedId) : -1
    }
    onSelectedIdChanged: Qt.callLater(restoreSelection)
    Connections {
        target: root.proxy
        function onLayoutChanged() { Qt.callLater(root.restoreSelection) }
        function onModelReset() { Qt.callLater(root.restoreSelection) }
        function onCountChanged() { Qt.callLater(root.restoreSelection) }
    }

    model: proxy
    clip: true
    spacing: Theme.sp2
    focus: true
    keyNavigationEnabled: false // keys go through selectRow()
    highlightMoveDuration: 0
    currentIndex: -1
    boundsBehavior: Flickable.StopAtBounds
    reuseItems: true
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    Keys.onPressed: (event) => {
        const page = Math.max(1, Math.floor(height / (cardHeight + spacing)) - 1)
        const row = proxy.rowOfId(selectedId)
        if (event.key === Qt.Key_Down) selectRow(row < 0 ? 0 : row + 1)
        else if (event.key === Qt.Key_Up) selectRow(row < 0 ? 0 : row - 1)
        else if (event.key === Qt.Key_PageDown) selectRow(row + page)
        else if (event.key === Qt.Key_PageUp) selectRow(row - page)
        else if (event.key === Qt.Key_Home) selectRow(0)
        else if (event.key === Qt.Key_End) selectRow(count - 1)
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) activated(selectedId)
        else return
        event.accepted = true
    }

    delegate: LibraryCard {
        required property int index
        width: root.width - Theme.sp3 // room for the scroll bar
        height: root.cardHeight
        selected: fileId === root.selectedId
        charWidth: root.charWidth
        onClicked: { root.selectRow(index); root.forceActiveFocus() }
        onDoubleClicked: root.activated(fileId)
    }
}
