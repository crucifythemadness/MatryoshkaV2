import QtQuick
import QtQuick.Layouts

// TMDB block of the details pane: poster, tagline, rating, genres, director,
// plot and cast. Shows a short note when the file has no TMDB match.
ColumnLayout {
    id: root

    property var details

    readonly property bool hasTmdb: details.hasTmdb === true

    Layout.fillWidth: true
    Layout.topMargin: Theme.sp3
    spacing: Theme.sp3

    component Line: Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelXl
        color: Theme.fgSurfaceVariant
        visible: text.length > 0
    }

    Text {
        visible: !root.hasTmdb && root.details.tmdbChecked === true
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: root.details.tmdbManual ? qsTr("Marked as \"not on TMDB\".")
                                      : qsTr("No TMDB match was found automatically – use \"Fix match…\".")
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelLg
        color: Theme.tertiary
    }

    RowLayout {
        visible: root.hasTmdb
        Layout.fillWidth: true
        spacing: Theme.sp4

        PosterImage {
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: Theme.fs(120)
            Layout.preferredHeight: Theme.fs(180)
            source: root.details.posterUrl || ""
            title: root.details.title || ""
            year: root.details.year || 0
            compact: true
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            spacing: Theme.sp2
            Line {
                text: root.details.tagline || ""
                font.italic: true
                color: Theme.fgSurface
            }
            Line {
                text: root.details.rating > 0
                      ? "★ " + root.details.rating.toFixed(1) + " / 10   (" + root.details.voteCount + ")" : ""
                font.family: Theme.fontFamilyMono
                color: Theme.tertiary
            }
            Line { text: (root.details.genres || []).join(" · ") }
            Line { text: root.details.runtime > 0 ? qsTr("%1 min").arg(root.details.runtime) : "" }
            Line {
                text: (root.details.directors || []).length > 0
                      ? qsTr("Director: %1").arg(root.details.directors.join(", ")) : ""
            }
            Line { // TV shows
                text: (root.details.creators || []).length > 0
                      ? qsTr("Created by: %1").arg(root.details.creators.join(", ")) : ""
            }
            Line {
                text: root.details.originalTitle && root.details.originalTitle !== root.details.title
                      ? qsTr("Original title: %1").arg(root.details.originalTitle) : ""
            }
        }
    }

    Line {
        visible: root.hasTmdb && text.length > 0
        text: root.details.overview || ""
        color: Theme.fgSurface
        lineHeight: 1.25
    }

    Line {
        visible: root.hasTmdb && text.length > 0
        text: {
            const cast = (root.details.cast || []).slice(0, 6).map(c => c.character ? c.name + " (" + c.character + ")" : c.name)
            return cast.length > 0 ? qsTr("Cast: %1").arg(cast.join(", ")) : ""
        }
        font.pixelSize: Theme.labelLg
    }
}
