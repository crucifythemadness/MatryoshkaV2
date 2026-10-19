import QtQuick
import QtQuick.Layouts

// Centered icon + title + explanation for empty areas. Texts wrap to the
// width the parent gives; without one it stays at a readable line length.
ColumnLayout {
    id: root

    width: Theme.fs(480)

    property string iconName
    property url imageSource
    property string title
    property string text

    spacing: Theme.sp3

    Image {
        Layout.alignment: Qt.AlignHCenter
        visible: root.imageSource.toString().length > 0
        source: root.imageSource
        sourceSize: Qt.size(Theme.fs(112), Theme.fs(112))
        opacity: 0.9
    }
    SvgIcon {
        Layout.alignment: Qt.AlignHCenter
        visible: root.iconName.length > 0
        name: root.iconName
        size: Theme.fs(48)
        color: Theme.outline
    }
    Text {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: root.title
        font.family: Theme.fontFamilyHeadline
        font.pixelSize: Theme.headlineMd
        font.weight: Font.Bold
        color: Theme.fgSurface
    }
    Text {
        Layout.fillWidth: true
        text: root.text
        wrapMode: Text.WordWrap
        horizontalAlignment: Text.AlignHCenter
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.titleMd
        color: Theme.fgSurfaceVariant
        lineHeight: 1.3
    }
}
