import QtQuick
import QtQuick.Layouts

// Slim status line while TMDB data and posters are being loaded.
Rectangle {
    id: root

    property TmdbController tmdb

    implicitHeight: tmdb.busy ? row.implicitHeight + 2 * Theme.sp2 : 0
    clip: true
    color: Theme.surfaceContainer
    Behavior on implicitHeight { NumberAnimation { duration: Theme.animNormal } }

    RowLayout {
        id: row
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: Theme.sp4
        anchors.rightMargin: Theme.sp4
        spacing: Theme.sp3

        Image {
            source: "qrc:/qt/qml/MatryoshkaV2/resources/logos/tmdb_short.svg"
            sourceSize: Qt.size(Theme.fs(60) * 2, Theme.fs(8) * 2)
            Layout.preferredWidth: Theme.fs(60)
            Layout.preferredHeight: Theme.fs(8)
        }
        Text {
            text: qsTr("Loading movie information and posters… %1 of %2").arg(root.tmdb.done).arg(root.tmdb.total)
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelLg
            color: Theme.fgSurfaceVariant
        }
        Rectangle {
            Layout.fillWidth: true
            height: 3
            radius: 2
            color: Theme.surfaceContainerHighest
            Rectangle {
                width: parent.width * (root.tmdb.total > 0 ? root.tmdb.done / root.tmdb.total : 0)
                height: parent.height
                radius: 2
                color: Theme.secondaryContainer
                Behavior on width { NumberAnimation { duration: Theme.animNormal } }
            }
        }
        ThemedButton {
            text: qsTr("Stop")
            variant: "ghost"
            implicitHeight: Theme.fs(26)
            onClicked: root.tmdb.cancel()
        }
    }
}
