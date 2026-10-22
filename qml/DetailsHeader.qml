import QtQuick
import QtQuick.Layouts

// Title, badges and location of the selected file (top of DetailsPane).
ColumnLayout {
    id: root

    property var details

    Layout.fillWidth: true
    spacing: Theme.sp2

    Text {
        Layout.fillWidth: true
        text: root.details.title || ""
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamilyHeadline
        font.pixelSize: Theme.headlineLg
        font.weight: Font.ExtraBold
        color: Theme.fgSurface
    }
    Text { // episodes: "S01E02 · Episode title" under the show
        Layout.fillWidth: true
        visible: root.details.isEpisode === true
        text: [root.details.episodeLabel, root.details.episodeTitle].filter(s => s).join("  ·  ")
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamilyHeadline
        font.pixelSize: Theme.headlineSm
        font.weight: Font.DemiBold
        color: Theme.primary
    }
    Text {
        visible: root.details.year > 0
        text: root.details.year || ""
        font.family: Theme.fontFamilyMono
        font.pixelSize: Theme.monoXxl
        color: Theme.primary
    }

    Flow {
        Layout.fillWidth: true
        Layout.topMargin: Theme.sp1
        spacing: Theme.sp2
        Badge { large: true; text: root.details.resolution || "" }
        Badge { large: true; text: root.details.codec || "" }
        Badge { large: true; text: root.details.hdr || "" }
    }

    // Location: where the file is, and whether it can be played right now.
    Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: Theme.sp2
        implicitHeight: loc.implicitHeight + 2 * Theme.sp3
        radius: Theme.radiusLg
        color: Theme.surfaceContainer

        ColumnLayout {
            id: loc
            anchors.fill: parent
            anchors.margins: Theme.sp3
            spacing: Theme.sp1

            RowLayout {
                spacing: Theme.sp1
                StatusDot { online: root.details.online === true }
                Text {
                    Layout.fillWidth: true
                    text: root.details.online
                          ? root.details.volumeName
                          : qsTr("On \"%1\" (offline) in %2").arg(root.details.volumeName).arg(root.details.folderOnDrive)
                    wrapMode: Text.Wrap
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.labelXl
                    font.weight: Font.DemiBold
                    color: root.details.online ? Theme.fgSurface : Theme.offline
                }
            }
            Text {
                Layout.fillWidth: true
                text: root.details.path || ""
                wrapMode: Text.WrapAnywhere
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoSm
                color: Theme.fgSurfaceVariant
            }
            Text {
                visible: root.details.hasMediaInfo === false
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("No media information – MediaInfo was not available when this file was scanned.")
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelLg
                color: Theme.tertiary
            }
        }
    }
}
