import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ModularSynth

// Hoofdscherm: het rack, met onderaan de lade met modules. Het geluid staat altijd aan.
ApplicationWindow {
    id: window
    width: 1280
    height: 900
    visible: true
    title: "Modular Synth"
    color: "#ffffff"

    SynthController {
        id: synth
        onNotice: (text) => { messageLabel.text = text; messageTimer.restart() }
    }

    // patches kiezen en opslaan, binnen de app
    PatchPanel {
        id: patchPanel
        library: synth.patches
        height: window.height
        onClosed: keyCatcher.forceActiveFocus() // terug naar het toetsenbord-klavier
    }

    header: ToolBar {
        background: Rectangle { color: "#ffffff"; border.color: "#dddddd" }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            Label { text: "modular synth"; font.pixelSize: 20 }
            ToolButton { text: "nieuw"; onClicked: synth.newPatch() }
            ToolButton { text: "patches"; onClicked: patchPanel.open() }
            ToolButton {
                text: synth.tutorial.active ? "tutorial stoppen" : "tutorial"
                onClicked: synth.tutorial.active ? synth.tutorial.stop() : synth.tutorial.start()
            }
            ToolButton {
                text: "klavier"
                checkable: true
                checked: piano.visible
                onClicked: piano.visible = !piano.visible
            }
            Label {
                text: synth.tutorial.active ? "" : synth.patches.current
                color: "#888888"
                font.italic: true
            }
            Item { Layout.fillWidth: true }
            Label {
                text: synth.midi.ports.length === 0 ? "midi: geen toestel  ·  speel met a w s e d f t g y h u j k"
                                                    : "midi:"
                color: "#888888"
            }
            ComboBox {
                visible: synth.midi.ports.length > 0
                model: synth.midi.ports
                currentIndex: synth.midi.currentPort
                implicitWidth: 260
                onActivated: (index) => synth.midi.openPort(index)
            }
            Label {
                visible: synth.psocPort !== ""
                text: "psoc: " + synth.psocPort
                color: "#3a9b4f"
            }
            Label {
                id: messageLabel
                color: "#e0452b"
                text: synth.error !== "" ? synth.error : synth.midi.error !== "" ? synth.midi.error : synth.psocError
            }
        }
    }

    // computertoetsenbord als klavier (handig zonder MIDI-keyboard): a = middelste C
    readonly property var keyNotes: ({
        "a": 60, "w": 61, "s": 62, "e": 63, "d": 64, "f": 65, "t": 66,
        "g": 67, "y": 68, "h": 69, "u": 70, "j": 71, "k": 72
    })
    Item {
        id: keyCatcher
        focus: true
        Keys.onPressed: (event) => {
            const note = window.keyNotes[event.text.toLowerCase()]
            if (note !== undefined && !event.isAutoRepeat) { synth.keyboardNote(note, true); event.accepted = true }
        }
        Keys.onReleased: (event) => {
            const note = window.keyNotes[event.text.toLowerCase()]
            if (note !== undefined && !event.isAutoRepeat) { synth.keyboardNote(note, false); event.accepted = true }
        }
    }

    RackView {
        id: rackView
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: piano.visible ? piano.top : parent.bottom }
        anchors.margins: 8
        rack: synth.rack
        highlights: synth.tutorial.highlights
        // het rack past in de hoogte van het scherm (handig op een tablet)
        u: Math.max(9, Math.min(18, height / (rack.rows * 25.3)))
        onMessage: (text) => { messageLabel.text = text; messageTimer.restart() }
    }

    // lespaneel van de tutorial, rechtsonder over het rack
    TutorialPanel {
        tutorial: synth.tutorial
        anchors { right: parent.right; bottom: rackView.bottom; margins: 16 }
        width: Math.min(400, parent.width - 32)
    }

    // klavier op het scherm (knop "klavier" bovenaan)
    PianoKeys {
        id: piano
        synth: synth
        visible: false
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
    }

    Timer {
        id: messageTimer
        interval: 2500
        onTriggered: messageLabel.text = Qt.binding(() => synth.error !== "" ? synth.error : synth.midi.error !== "" ? synth.midi.error : synth.psocError)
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
                    // eigen knop i.p.v. Button: de standaardstijl van Windows negeert de kleuren
                    Rectangle {
                        id: drawerButton
                        required property string modelData
                        width: drawerText.implicitWidth + 24
                        height: 36
                        radius: 4
                        color: drawerMouse.pressed ? Qt.darker(synth.rack.colorOf(modelData), 1.3)
                                                   : synth.rack.colorOf(modelData)
                        Text {
                            id: drawerText
                            anchors.centerIn: parent
                            text: "+ " + synth.rack.titleOf(drawerButton.modelData)
                            color: "#ffffff"
                            font.pixelSize: 14
                            font.bold: true
                        }
                        MouseArea {
                            id: drawerMouse
                            anchors.fill: parent
                            onClicked: {
                                if (synth.rack.addModule(drawerButton.modelData) === "") {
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
}
