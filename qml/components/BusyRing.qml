import QtQuick

// Busy indicator: an arc circling around an icon, with a slowly pulsing halo.
// `running: false` shows the ring at rest (no animation).
Item {
    id: root

    property bool running: true
    property string iconName: "power"
    property color color: Theme.primary
    property real ringWidth: Theme.fs(5)

    implicitWidth: Theme.fs(120)
    implicitHeight: implicitWidth
    onColorChanged: arc.requestPaint()

    Rectangle { // halo
        anchors.centerIn: parent
        width: parent.width
        height: width
        radius: width / 2
        color: Theme.p10
        SequentialAnimation on scale {
            running: root.running
            loops: Animation.Infinite
            NumberAnimation { from: 0.82; to: 1.0; duration: 1100; easing.type: Easing.InOutSine }
            NumberAnimation { from: 1.0; to: 0.82; duration: 1100; easing.type: Easing.InOutSine }
        }
    }

    Rectangle { // track
        anchors.centerIn: parent
        width: parent.width * 0.78
        height: width
        radius: width / 2
        color: "transparent"
        border.width: root.ringWidth
        border.color: Theme.surfaceContainerHighest
    }

    Canvas { // the moving arc
        id: arc
        anchors.centerIn: parent
        width: parent.width * 0.78
        height: width
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.lineWidth = root.ringWidth
            ctx.lineCap = "round"
            ctx.strokeStyle = root.color
            const r = (width - root.ringWidth) / 2
            ctx.beginPath()
            ctx.arc(width / 2, height / 2, r, -Math.PI / 2, Math.PI * 0.35)
            ctx.stroke()
        }
        RotationAnimation on rotation {
            running: root.running
            loops: Animation.Infinite
            from: 0
            to: 360
            duration: 1200
        }
    }

    SvgIcon {
        anchors.centerIn: parent
        name: root.iconName
        size: parent.width * 0.32
        color: root.color
    }
}
