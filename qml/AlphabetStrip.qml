import QtQuick

// Vertical A-Z strip for Media Center mode: click a letter to show only
// titles starting with it, click it again (or "All") to show everything.
// Letters without movies are dimmed and not clickable.
Rectangle {
    id: root

    property var proxy   // LibraryFilterProxy or SeriesFilterProxy: anything with `initial`
    property var available: []
    property string keyLetter: ""   // letter with the remote / keyboard focus ring; "" = none

    readonly property var letters: ["★"].concat("#ABCDEFGHIJKLMNOPQRSTUVWXYZ".split(""))

    radius: width / 2
    color: Theme.surfaceContainer

    Column {
        anchors.fill: parent
        anchors.topMargin: Theme.sp2
        anchors.bottomMargin: Theme.sp2

        Repeater {
            model: root.letters
            delegate: Item {
                id: cell
                required property string modelData
                readonly property bool isAll: modelData === "★"
                readonly property bool enabledLetter: isAll || root.available.indexOf(modelData) >= 0
                readonly property bool active: isAll ? root.proxy.initial === "" : root.proxy.initial === modelData

                width: root.width
                height: (root.height - 2 * Theme.sp2) / root.letters.length

                Rectangle {
                    anchors.centerIn: parent
                    width: Math.min(parent.width, parent.height) - 2
                    height: width
                    radius: width / 2
                    color: cell.active ? Theme.primaryContainer : hover.hovered && cell.enabledLetter ? Theme.p20 : "transparent"
                    border.color: Theme.focusRing
                    border.width: root.keyLetter === cell.modelData ? Theme.focusRingWidthSm : 0
                }
                Text {
                    anchors.centerIn: parent
                    text: cell.isAll ? qsTr("All") : cell.modelData
                    font.family: Theme.fontFamilyHeadline
                    font.pixelSize: Math.min(Theme.fs(15), cell.height * 0.62)
                    font.weight: Font.Bold
                    color: cell.active ? Theme.fgPrimaryContainer
                         : cell.enabledLetter ? Theme.fgSurface : Theme.outlineVariant
                }
                HoverHandler { id: hover; cursorShape: cell.enabledLetter ? Qt.PointingHandCursor : Qt.ArrowCursor }
                TapHandler {
                    enabled: cell.enabledLetter
                    onTapped: root.proxy.initial = (cell.isAll || cell.active) ? "" : cell.modelData
                }
            }
        }
    }
}
