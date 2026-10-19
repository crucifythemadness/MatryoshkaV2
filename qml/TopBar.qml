import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// App bar: logo, mode switch (Library / Media Center), global actions. In
// full screen (frameless) it also carries minimize and close buttons.
Rectangle {
    id: root

    property string mode
    property bool fullscreen

    signal modeSelected(string mode)
    signal fullscreenToggled()
    signal settingsRequested()
    signal aboutRequested()
    signal minimizeRequested()
    signal closeRequested()

    implicitHeight: Theme.topBarHeight
    color: Theme.surfaceContainerLow

    component ModeSegment: AbstractButton {
        id: segment
        property string modeName
        property string iconName
        readonly property bool active: root.mode === modeName

        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        implicitHeight: Theme.controlHeight
        leftPadding: Theme.sp4
        rightPadding: Theme.sp4
        onClicked: root.modeSelected(modeName)

        background: Rectangle {
            radius: Theme.radiusMd
            color: segment.active ? Theme.primaryContainer : segment.hovered ? Theme.p10 : "transparent"
            Behavior on color { ColorAnimation { duration: Theme.animFast } }
        }
        contentItem: Row {
            spacing: Theme.sp2
            SvgIcon {
                anchors.verticalCenter: parent.verticalCenter
                name: segment.iconName
                size: Theme.iconSize
                color: segment.active ? Theme.fgPrimaryContainer : Theme.fgSurfaceVariant
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: segment.text
                font.family: Theme.fontFamilyBody
                font.pixelSize: Theme.labelXl
                font.weight: Font.DemiBold
                color: segment.active ? Theme.fgPrimaryContainer : Theme.fgSurfaceVariant
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.sp4
        anchors.rightMargin: Theme.sp3
        spacing: Theme.sp3

        Image {
            source: "qrc:/qt/qml/MatryoshkaV2/resources/icons/matryoshka.svg"
            sourceSize: Qt.size(Theme.fs(34) * 2, Theme.fs(34) * 2)
            Layout.preferredWidth: Theme.fs(34)
            Layout.preferredHeight: Theme.fs(34)
            smooth: true
            mipmap: true
        }

        Row {
            Layout.alignment: Qt.AlignVCenter
            Text {
                text: "MATRYOSHKA"
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: Theme.headlineSm
                font.weight: Font.ExtraBold
                font.letterSpacing: Theme.lsWide
                color: Theme.fgSurface
            }
            Text {
                text: "V2"
                font.family: Theme.fontFamilyHeadline
                font.pixelSize: Theme.headlineSm
                font.weight: Font.ExtraBold
                color: Theme.primary
            }
        }

        Item { Layout.fillWidth: true }

        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            implicitWidth: segments.implicitWidth + 8
            implicitHeight: segments.implicitHeight + 8
            radius: Theme.radiusLg / 2 + 2
            color: Theme.surfaceContainerLowest
            Row {
                id: segments
                anchors.centerIn: parent
                spacing: 4
                ModeSegment { text: qsTr("Library"); modeName: "library"; iconName: "library" }
                ModeSegment { text: qsTr("Media Center"); modeName: "mediacenter"; iconName: "mediacenter" }
            }
        }

        Item { Layout.fillWidth: true }

        IconButton {
            iconName: "info"
            tooltip: qsTr("About MatryoshkaV2 (F1)")
            onClicked: root.aboutRequested()
        }
        IconButton {
            iconName: "settings"
            tooltip: qsTr("Settings (Ctrl+,)")
            onClicked: root.settingsRequested()
        }
        IconButton {
            iconName: root.fullscreen ? "windowed" : "fullscreen"
            tooltip: root.fullscreen ? qsTr("Window (F11)") : qsTr("Full screen (F11)")
            onClicked: root.fullscreenToggled()
        }
        Rectangle {
            visible: root.fullscreen
            Layout.preferredWidth: 1
            Layout.preferredHeight: Theme.controlHeight * 0.6
            color: Theme.outlineVariant
        }
        IconButton {
            visible: root.fullscreen
            iconName: "minimize"
            tooltip: qsTr("Minimize")
            onClicked: root.minimizeRequested()
        }
        IconButton {
            visible: root.fullscreen
            iconName: "close"
            tooltip: qsTr("Close MatryoshkaV2")
            danger: true
            onClicked: root.closeRequested()
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.outlineVariant
        opacity: 0.6
    }
}
