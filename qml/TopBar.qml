import QtQuick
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

        SegmentedControl {
            Layout.alignment: Qt.AlignVCenter
            value: root.mode
            model: [{ label: qsTr("Library"), value: "library", icon: "library" },
                    { label: qsTr("Media Center"), value: "mediacenter", icon: "mediacenter" }]
            onActivated: (mode) => root.modeSelected(mode)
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
