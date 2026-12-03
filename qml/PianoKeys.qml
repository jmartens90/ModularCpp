import QtQuick
import ModularSynth

// Klavier op het scherm (handig op een tablet): twee octaven, met - en + om te verschuiven.
// Elke toets heeft een eigen TapHandler, zodat je met meerdere vingers tegelijk kunt spelen.
Rectangle {
    id: piano
    required property SynthController synth
    property int octave: 0          // verschuiving t.o.v. middelste C
    readonly property int firstNote: 60 + 12 * octave
    readonly property int whiteCount: 15 // twee octaven + de hoge C
    readonly property var whiteSteps: [0, 2, 4, 5, 7, 9, 11]

    height: 120
    color: "#f7f7f7"
    border.color: "#dddddd"

    function whiteNote(i) { return firstNote + 12 * Math.floor(i / 7) + whiteSteps[i % 7] }

    // octaaf kiezen
    Column {
        id: shift
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 8
        spacing: 6
        Repeater {
            model: [["+", 1], ["−", -1]]
            Rectangle {
                required property var modelData
                width: 40; height: 40; radius: 6
                color: shiftTap.pressed ? "#dddddd" : "#ffffff"
                border.color: "#bbbbbb"
                Text { anchors.centerIn: parent; text: modelData[0]; font.pixelSize: 22 }
                TapHandler {
                    id: shiftTap
                    onTapped: piano.octave = Math.max(-3, Math.min(2, piano.octave + modelData[1]))
                }
            }
        }
    }

    Item {
        id: keys
        anchors { left: shift.right; right: parent.right; top: parent.top; bottom: parent.bottom; margins: 8 }
        readonly property real keyWidth: width / piano.whiteCount

        Repeater {
            model: piano.whiteCount
            Rectangle {
                required property int index
                readonly property int note: piano.whiteNote(index)
                x: index * keys.keyWidth
                width: keys.keyWidth - 2
                height: keys.height
                radius: 3
                color: whiteTap.pressed ? "#ffd166" : "#ffffff"
                border.color: "#999999"
                Text {
                    visible: note % 12 === 0
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottomMargin: 4
                    text: "C" + (Math.floor(note / 12) - 1)
                    font.pixelSize: 11
                    color: "#888888"
                }
                TapHandler {
                    id: whiteTap
                    gesturePolicy: TapHandler.WithinBounds
                    onPressedChanged: piano.synth.keyboardNote(parent.note, pressed)
                }
            }
        }
        Repeater {
            // zwarte toetsen: na C, D, F, G en A (niet na E en B)
            model: piano.whiteCount - 1
            Rectangle {
                required property int index
                readonly property int step: index % 7
                readonly property int note: piano.whiteNote(index) + 1
                visible: step !== 2 && step !== 6
                x: (index + 1) * keys.keyWidth - width / 2 - 1
                width: keys.keyWidth * 0.6
                height: keys.height * 0.6
                radius: 3
                color: blackTap.pressed ? "#e0a800" : "#111111"
                TapHandler {
                    id: blackTap
                    enabled: parent.visible
                    gesturePolicy: TapHandler.WithinBounds
                    onPressedChanged: piano.synth.keyboardNote(parent.note, pressed)
                }
            }
        }
    }
}
