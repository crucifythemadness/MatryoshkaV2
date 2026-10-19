import QtQuick
import QtQuick.Layouts

// One TMDB search result in the Fix Match dialog.
Rectangle {
    id: root

    required property var modelData
    property bool current: false

    signal chosen()

    implicitHeight: Math.max(poster.height, info.implicitHeight) + 2 * Theme.sp3
    radius: Theme.radiusLg
    color: hover.hovered ? Theme.surfaceContainerHigh : Theme.surfaceContainerLow
    border.width: current ? 2 : 0
    border.color: Theme.primary

    HoverHandler { id: hover }

    RowLayout {
        anchors.fill: parent
        anchors.margins: Theme.sp3
        spacing: Theme.sp4

        PosterImage {
            id: poster
            Layout.alignment: Qt.AlignTop
            Layout.preferredWidth: Theme.fs(64)
            Layout.preferredHeight: Theme.fs(96)
            source: root.modelData.posterUrl
            title: root.modelData.title
            compact: true
        }

        ColumnLayout {
            id: info
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            spacing: Theme.sp1
            Text {
                Layout.fillWidth: true
                text: root.modelData.title + (root.modelData.year > 0 ? "  (" + root.modelData.year + ")" : "")
                    + (root.current ? "   ✓ " + qsTr("current") : "")
                elide: Text.ElideRight
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: Theme.titleMd
                font.weight: Font.Bold
                color: Theme.fgSurface
            }
            Text {
                Layout.fillWidth: true
                visible: root.modelData.originalTitle !== root.modelData.title
                text: root.modelData.originalTitle
                elide: Text.ElideRight
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelLg
                font.italic: true
                color: Theme.outline
            }
            Text {
                Layout.fillWidth: true
                text: root.modelData.overview
                wrapMode: Text.WordWrap
                maximumLineCount: 3
                elide: Text.ElideRight
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelLg
                color: Theme.fgSurfaceVariant
            }
        }

        ThemedButton {
            Layout.alignment: Qt.AlignVCenter
            variant: "primary"
            text: qsTr("Use this")
            onClicked: root.chosen()
        }
    }
}
