import QtQuick
import QtQuick.Layouts

// Library totals at the bottom of the folders panel.
Rectangle {
    id: root

    property LibraryModel library

    implicitHeight: grid.implicitHeight + 2 * Theme.sp3
    radius: Theme.radiusLg
    color: Theme.surfaceContainer

    component Stat: ColumnLayout {
        property string label
        property string value
        property color valueColor: Theme.fgSurface
        spacing: 0
        Layout.fillWidth: true
        Text {
            text: parent.value
            font.family: Theme.fontFamilyMono
            font.pixelSize: Theme.monoDisplay
            font.weight: Font.Bold
            color: parent.valueColor
        }
        Text {
            text: parent.label
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelSm
            font.capitalization: Font.AllUppercase
            font.letterSpacing: Theme.lsWide / 2
            color: Theme.outline
        }
    }

    GridLayout {
        id: grid
        anchors.fill: parent
        anchors.margins: Theme.sp3
        columns: 2
        rowSpacing: Theme.sp3
        columnSpacing: Theme.sp3

        Stat { label: qsTr("Movies"); value: root.library.movieCount; valueColor: Theme.primary }
        Stat { label: qsTr("Episodes"); value: root.library.episodeCount; valueColor: Theme.primary }
        Stat { label: qsTr("Online"); value: root.library.onlineCount; valueColor: Theme.online }
        Stat { label: qsTr("Offline"); value: root.library.offlineCount; valueColor: root.library.offlineCount > 0 ? Theme.offline : Theme.fgSurface }
        Stat { label: qsTr("Total size"); value: Theme.formatBytes(root.library.totalBytes); Layout.columnSpan: 2 }
    }
}
