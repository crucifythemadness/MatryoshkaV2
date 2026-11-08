import QtQuick
import QtQuick.Layouts

// TMDB attribution as required by the TMDB API terms (logo + notice).
// Shown in Settings > TMDB and in the About dialog.
RowLayout {
    spacing: Theme.sp4

    Image {
        source: "qrc:/qt/qml/MatryoshkaV2/resources/logos/tmdb_long.svg"
        Layout.preferredWidth: Theme.fs(150)
        Layout.preferredHeight: Theme.fs(20)
        sourceSize: Qt.size(Theme.fs(150) * 2, Theme.fs(20) * 2)
        fillMode: Image.PreserveAspectFit
        // A MouseArea, not a TapHandler: a TapHandler only grabs passively, so in
        // the About dialog the click also reached the movie behind it.
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: Qt.openUrlExternally("https://www.themoviedb.org/")
        }
    }
    Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: qsTr("This product uses the TMDB API but is not endorsed or certified by TMDB.")
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelLg
        color: Theme.fgSurfaceVariant
    }
}
