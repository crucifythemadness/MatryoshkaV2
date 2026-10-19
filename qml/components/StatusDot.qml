import QtQuick

// Green (online) / red (offline) indicator with a soft halo.
Item {
    id: root

    property bool online: false
    property int dotSize: Math.round(Theme.labelXl * 0.75)

    implicitWidth: dotSize * 2
    implicitHeight: dotSize * 2

    Rectangle {
        anchors.centerIn: parent
        width: root.dotSize * 2
        height: width
        radius: width / 2
        color: root.online ? Theme.online : Theme.offline
        opacity: 0.18
    }
    Rectangle {
        anchors.centerIn: parent
        width: root.dotSize
        height: width
        radius: width / 2
        color: root.online ? Theme.online : Theme.offline
        Behavior on color { ColorAnimation { duration: Theme.animNormal } }
    }
}
