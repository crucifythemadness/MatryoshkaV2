import QtQuick
import QtQuick.Layouts

// Wake-on-LAN: wakes the machine behind a network share and waits until the
// share answers again (at most WakeController.timeoutSeconds). With a known
// MAC address it starts at once; Cancel, ✕ or Esc stop waiting.
ThemedPopup {
    id: root

    property WakeController wake
    property string inputError
    readonly property bool waiting: wake.state === "waiting"

    function openFor(volumeId) {
        wake.prepare(volumeId)
        macField.text = wake.macAddress
        inputError = ""
        open()
        if (wake.macAddress.length > 0)
            start()
        else
            macField.forceActiveFocus()
    }

    function start() {
        inputError = wake.wake(macField.text)
    }

    title: qsTr("Wake %1").arg(wake.hostName)
    width: Theme.fs(520)
    onClosed: wake.cancel()

    Connections {
        target: root.wake
        function onFinished(success) {
            if (success)
                root.close()
        }
    }

    component InfoLabel: Text {
        font.family: Theme.fontFamilyBody
        font.pixelSize: Theme.labelLg
        color: Theme.outline
    }
    component InfoValue: Text {
        Layout.fillWidth: true
        elide: Text.ElideRight
        font.family: Theme.fontFamilyMono
        font.pixelSize: Theme.monoMd
        color: Theme.fgSurface
    }

    ColumnLayout {
        width: parent.width
        spacing: Theme.sp4

        BusyRing {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.sp2
            running: root.waiting
            color: root.wake.state === "timeout" || root.wake.state === "error" ? Theme.tertiary : Theme.primary
        }

        Text { // what is happening
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            font.family: Theme.fontFamilyHeadline
            font.pixelSize: Theme.headlineSm
            font.weight: Font.DemiBold
            color: Theme.fgSurface
            text: root.waiting ? qsTr("Waking %1 …").arg(root.wake.hostName)
                : root.wake.state === "timeout" ? qsTr("No answer after %1 seconds").arg(root.wake.timeoutSeconds)
                : root.wake.state === "error" ? qsTr("Could not send the wake-up packet")
                : qsTr("Ready to wake %1").arg(root.wake.hostName)
        }
        ColumnLayout {
            Layout.fillWidth: true
            visible: root.waiting
            spacing: Theme.sp2
            ProgressTrack {
                Layout.fillWidth: true
                value: root.wake.elapsed / root.wake.timeoutSeconds
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("Waiting for the share to answer · %1 s of %2 s").arg(root.wake.elapsed).arg(root.wake.timeoutSeconds)
                font.family: Theme.fontFamilyMono
                font.pixelSize: Theme.monoSm
                color: Theme.fgSurfaceVariant
            }
        }
        Text { // why it may not have worked
            Layout.fillWidth: true
            visible: root.wake.state === "timeout" || root.wake.state === "error"
            wrapMode: Text.WordWrap
            font.family: Theme.fontFamilyBody
            font.pixelSize: Theme.labelLg
            color: Theme.fgSurfaceVariant
            text: root.wake.state === "error" ? root.wake.errorText
                : qsTr("Check that Wake-on-LAN is enabled on %1 (BIOS/UEFI and network adapter, also for hibernation), that it is in the same network as this computer, and that the MAC address is right.").arg(root.wake.hostName)
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.outlineVariant }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.sp4
            rowSpacing: Theme.sp2
            InfoLabel { text: qsTr("Machine") }
            InfoValue { text: root.wake.hostName }
            InfoLabel { text: qsTr("Share") }
            InfoValue { text: root.wake.sharePath.length > 0 ? root.wake.sharePath : root.wake.shareName }
            InfoLabel { text: qsTr("IP address") }
            InfoValue { text: root.wake.ipAddress.length > 0 ? root.wake.ipAddress : qsTr("unknown") }
            InfoLabel { text: qsTr("MAC address"); Layout.alignment: Qt.AlignTop; Layout.topMargin: Theme.sp2 }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.sp1
                ThemedTextField {
                    id: macField
                    Layout.fillWidth: true
                    enabled: !root.waiting
                    font.family: Theme.fontFamilyMono
                    placeholderText: "AA:BB:CC:DD:EE:FF"
                    onAccepted: root.start()
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.family: Theme.fontFamilyBody
                    font.pixelSize: Theme.labelMd
                    color: root.inputError.length > 0 ? Theme.offline : Theme.outline
                    text: root.inputError.length > 0 ? root.inputError
                        : root.wake.macLearned ? qsTr("Learned automatically while the share was online.")
                        : root.wake.macAddress.length > 0 ? qsTr("Entered by hand.")
                        : qsTr("Not known yet. It is learned automatically while the share is online, or enter it here (e.g. from the router or \"ipconfig /all\" on %1).").arg(root.wake.hostName)
                }
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: Theme.sp2
            ThemedButton {
                text: root.waiting ? qsTr("Cancel") : qsTr("Close")
                variant: "ghost"
                onClicked: root.close()
            }
            ThemedButton {
                visible: !root.waiting
                text: root.wake.state === "idle" ? qsTr("Wake up") : qsTr("Try again")
                variant: "primary"
                iconName: "power"
                onClicked: root.start()
            }
        }
    }
}
