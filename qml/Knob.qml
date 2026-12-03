import QtQuick

// Draaiknop: sleep omhoog/omlaag (of scroll) om de waarde (0..1) te veranderen.
Item {
    id: knob
    property real value: 0
    property string label: ""
    property color color: "#111111"
    property real u: 15
    signal moved(real newValue)

    width: 2.8 * u
    height: 3.6 * u

    Rectangle {
        id: dial
        width: 2.4 * knob.u
        height: width
        radius: width / 2
        anchors.horizontalCenter: parent.horizontalCenter
        color: "#ffffff"
        border.color: knob.color
        border.width: Math.max(2, knob.u / 7)

        // streepje dat de stand toont: van -135° (0) tot +135° (1)
        Rectangle {
            id: pointer
            width: Math.max(2, knob.u / 7)
            height: dial.height / 2 - 2
            color: knob.color
            x: (dial.width - width) / 2
            y: 2
            transform: Rotation {
                // draaipunt = midden van de knop
                origin.x: pointer.width / 2
                origin.y: pointer.height
                angle: -135 + 270 * knob.value
            }
        }
    }

    Text {
        anchors.top: dial.bottom
        anchors.topMargin: 1
        anchors.horizontalCenter: parent.horizontalCenter
        text: knob.label
        font.pixelSize: Math.max(8, knob.u * 0.6)
        color: "#888888"
    }

    MouseArea {
        anchors.fill: dial
        preventStealing: true
        property real startY: 0
        property real startValue: 0
        onPressed: (mouse) => { startY = mouse.y; startValue = knob.value }
        onPositionChanged: (mouse) => {
            const v = Math.min(1, Math.max(0, startValue + (startY - mouse.y) / (10 * knob.u)))
            knob.moved(v)
        }
        onWheel: (wheel) => knob.moved(Math.min(1, Math.max(0, knob.value + wheel.angleDelta.y / 2400)))
    }
}
