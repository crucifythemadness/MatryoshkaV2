import QtQuick

// Transient notification at the bottom of the window: show("text").
Rectangle {
    id: root

    function show(message, isError) {
        label.text = message
        root.isError = isError === true
        root.opacity = 1
        hideTimer.restart()
    }

    property bool isError: false

    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom
    anchors.bottomMargin: Theme.sp8
    width: Math.min(label.implicitWidth + 2 * Theme.sp5, parent.width - 2 * Theme.sp8)
    height: label.implicitHeight + 2 * Theme.sp3
    radius: Theme.radiusLg
    color: isError ? Theme.errorContainer : Theme.surfaceContainerHighest
    border.color: isError ? Theme.error : Theme.outlineVariant
    opacity: 0
    visible: opacity > 0
    z: 1000

    Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }

    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, root.parent.width - 4 * Theme.sp8)
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.titleMd
        color: root.isError ? Theme.error : Theme.fgSurface
    }

    Timer {
        id: hideTimer
        interval: 4000
        onTriggered: root.opacity = 0
    }

    MouseArea {
        anchors.fill: parent
        onClicked: root.opacity = 0
    }
}
