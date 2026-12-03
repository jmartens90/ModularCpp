import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ModularSynth

// Hoofdscherm: bovenaan speel/stop, in het midden het rack, onderaan de lade met modules.
ApplicationWindow {
    id: window
    width: 1280
    height: 900
    visible: true
    title: "Modular Synth"
    color: "#ffffff"

    SynthController { id: synth }

    header: ToolBar {
        background: Rectangle { color: "#ffffff"; border.color: "#dddddd" }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            Label { text: "modular synth"; font.pixelSize: 20 }
            Item { Layout.fillWidth: true }
            Label {
                id: messageLabel
                color: "#e0452b"
                text: synth.error
            }
            Button {
                text: synth.playing ? "stop" : "speel"
                onClicked: synth.togglePlaying()
            }
        }
    }

    RackView {
        id: rackView
        anchors.fill: parent
        anchors.margins: 8
        rack: synth.rack
        // het rack past in de hoogte van het scherm (handig op een tablet)
        u: Math.max(9, Math.min(18, height / (rack.rows * 25.3)))
        onMessage: (text) => { messageLabel.text = text; messageTimer.restart() }
    }

    Timer {
        id: messageTimer
        interval: 2500
        onTriggered: messageLabel.text = Qt.binding(() => synth.error)
    }

    footer: ToolBar {
        implicitHeight: 52
        background: Rectangle { color: "#f7f7f7"; border.color: "#dddddd" }
        Flickable {
            anchors.fill: parent
            contentWidth: drawerRow.width
            clip: true
            Row {
                id: drawerRow
                spacing: 6
                padding: 6
                Repeater {
                    model: synth.rack.moduleTypes
                    Button {
                        required property string modelData
                        text: "+ " + synth.rack.titleOf(modelData).replace("&", "&&") // & is anders een sneltoets
                        palette.button: synth.rack.colorOf(modelData)
                        palette.buttonText: "#ffffff"
                        onClicked: {
                            if (synth.rack.addModule(modelData) === "") {
                                messageLabel.text = "het rack is vol"
                                messageTimer.restart()
                            }
                        }
                    }
                }
            }
        }
    }
}
