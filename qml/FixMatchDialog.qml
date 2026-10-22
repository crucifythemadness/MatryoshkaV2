import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// "Fix match": search TMDB by hand and choose the right movie or TV show for a
// file, or mark it as not on TMDB. A manual choice is never overwritten by the
// automatic matching. For an episode the show applies to all its episodes;
// choosing the other kind (Movie / Series) also corrects a wrongly detected file.
ThemedPopup {
    id: root

    property TmdbController tmdb
    property LibraryModel library
    property string fileId
    property string fileKind: "movie"      // what the file is now: "movie" | "tv"
    property string kind: "movie"          // what to search for
    property int currentTmdbId: 0
    property var results: []
    property bool searching: false
    property string status

    function openFor(id) {
        fileId = id
        const d = library.details(id)
        fileKind = d.isEpisode ? "tv" : "movie"
        kind = fileKind
        currentTmdbId = d.tmdbId || 0
        queryField.text = d.title || ""
        yearField.text = d.year > 0 ? String(d.year) : ""
        results = []
        open()
        queryField.forceActiveFocus()
        runSearch()
    }

    function setKind(value) {
        kind = value
        runSearch()
    }

    function runSearch() {
        if (queryField.text.trim().length === 0)
            return
        searching = true
        status = qsTr("Searching TMDB…")
        tmdb.search(queryField.text.trim(), parseInt(yearField.text) || 0, kind)
    }

    function choose(tmdbId) {
        tmdb.fixMatch(fileId, tmdbId, kind)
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
                        : root.kind === "tv" ? qsTr("%n result(s). Choose the right show.", "", list.length)
                                             : qsTr("%n result(s). Choose the right movie.", "", list.length)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.sp3

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.sp2
            SegmentedControl {
                segmentHeight: Theme.controlHeight - 4
                value: root.kind
                model: [{ label: qsTr("Movie"), value: "movie" }, { label: qsTr("Series"), value: "tv" }]
                onActivated: (value) => root.setKind(value)
            }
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

        Text { // switching the kind changes what the file is
            Layout.fillWidth: true
            visible: root.kind !== root.fileKind
            wrapMode: Text.WordWrap
            text: root.kind === "tv"
                  ? qsTr("This file was recognised as a movie. Choosing a show turns it into an episode.")
                  : qsTr("This file was recognised as an episode. Choosing a movie turns it into a movie.")
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelLg
            color: Theme.tertiary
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
                current: modelData.id === root.currentTmdbId && root.kind === root.fileKind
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
