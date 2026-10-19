import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// "Fix match": search TMDB by hand and choose the right movie for a file, or
// mark the file as not on TMDB. A manual choice is never overwritten by the
// automatic matching.
ThemedPopup {
    id: root

    property TmdbController tmdb
    property LibraryModel library
    property string fileId
    property int currentTmdbId: 0
    property var results: []
    property bool searching: false
    property string status

    function openFor(id) {
        fileId = id
        const d = library.details(id)
        currentTmdbId = d.tmdbId || 0
        queryField.text = d.title || ""
        yearField.text = d.year > 0 ? String(d.year) : ""
        results = []
        open()
        queryField.forceActiveFocus()
        runSearch()
    }

    function runSearch() {
        if (queryField.text.trim().length === 0)
            return
        searching = true
        status = qsTr("Searching TMDB…")
        tmdb.search(queryField.text.trim(), parseInt(yearField.text) || 0)
    }

    function choose(tmdbId) {
        tmdb.fixMatch(fileId, tmdbId)
        close()
    }

    title: qsTr("Fix match")
    width: Math.min(Theme.fs(860), parent ? parent.width - 2 * Theme.sp8 : Theme.fs(860))
    height: Math.min(Theme.fs(680), parent ? parent.height - 2 * Theme.sp8 : Theme.fs(680))

    Connections {
        target: root.tmdb
        function onSearchFinished(list, error) {
            // `visible`, not `opened`: `opened` only becomes true after the
            // enter animation, and a fast answer would be dropped.
            if (!root.visible)
                return
            root.searching = false
            root.results = list
            root.status = error.length > 0 ? error
                        : list.length === 0 ? qsTr("Nothing found – try a shorter title or without the year.")
                        : qsTr("%n result(s). Choose the right movie.", "", list.length)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.sp3

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2
            ThemedTextField {
                id: queryField
                Layout.fillWidth: true
                placeholderText: qsTr("Title")
                onAccepted: root.runSearch()
            }
            ThemedTextField {
                id: yearField
                Layout.preferredWidth: Theme.fs(90)
                placeholderText: qsTr("Year")
                inputMethodHints: Qt.ImhDigitsOnly
                onAccepted: root.runSearch()
            }
            ThemedButton {
                variant: "primary"
                iconName: "search"
                text: qsTr("Search")
                enabled: !root.searching
                onClicked: root.runSearch()
            }
        }

        Text {
            Layout.fillWidth: true
            text: root.status
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelLg
            color: Theme.fgSurfaceVariant
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: Theme.sp2
            model: root.results
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            delegate: FixMatchResult {
                width: list.width
                current: modelData.id === root.currentTmdbId
                onChosen: root.choose(modelData.id)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            ThemedButton {
                variant: "ghost"
                text: qsTr("Not on TMDB")
                onClicked: { root.tmdb.clearMatch(root.fileId); root.close() }
            }
            Item { Layout.fillWidth: true }
            ThemedButton { text: qsTr("Cancel"); onClicked: root.close() }
        }
    }
}
