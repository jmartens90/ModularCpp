import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ModularSynth

// Testscherm: een vaste demo-patch (sequencer speelt een melodie). Het echte rack-scherm komt later.
ApplicationWindow {
    width: 1024
    height: 640
    visible: true
    title: "Modular Synth"
    color: "#ffffff"

    SynthController { id: synth }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 420)
        spacing: 16

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: "modular synth"
            font.pixelSize: 36
            color: "#111111"
        }

        Button {
            Layout.alignment: Qt.AlignHCenter
            text: synth.playing ? "stop" : "speel"
            onClicked: synth.togglePlaying()
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            visible: synth.error !== ""
            text: synth.error
            color: "#e0452b"
        }

        Label { text: "tempo: " + synth.bpm.toFixed(0) + " bpm" }
        Slider {
            Layout.fillWidth: true
            value: synth.tempo
            onMoved: synth.tempo = value
        }

        Label { text: "tune: " + synth.frequency.toFixed(1) + " Hz" }
        Slider {
            Layout.fillWidth: true
            value: synth.tune
            onMoved: synth.tune = value
        }

        Label { text: "wave: sin → tri → saw → sqr" }
        Slider {
            Layout.fillWidth: true
            value: synth.wave
            onMoved: synth.wave = value
        }

        Label { text: "filter" }
        Slider {
            Layout.fillWidth: true
            value: synth.cutoff
            onMoved: synth.cutoff = value
        }

        Label { text: "volume" }
        Slider {
            Layout.fillWidth: true
            value: synth.volume
            onMoved: synth.volume = value
        }
    }
}
