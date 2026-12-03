import QtQuick
import QtQuick.Controls

// Hoofdscherm. Voorlopig enkel een leeg rack; modules komen in stap 3 en 4.
ApplicationWindow {
    width: 1024
    height: 640
    visible: true
    title: "Modular Synth"
    color: "#ffffff"

    Column {
        anchors.centerIn: parent
        spacing: 12

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "modular synth"
            font.pixelSize: 36
            color: "#111111"
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "het rack is nog leeg"
            font.pixelSize: 16
            color: "#888888"
        }
    }
}
