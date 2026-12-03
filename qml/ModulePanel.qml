import QtQuick
import "PanelLayout.js" as Layout

// Eén module in het rack: titel (om te verslepen), knoppen bovenaan, jacks onderaan.
Rectangle {
    id: panel
    required property string moduleId
    required property string title
    required property string panelColor
    required property int hp
    required property int row
    required property int position
    required property var knobs
    required property var inputs
    required property var outputs

    property real u: 15
    property real rowHeight: 380
    property var rackView
    property var rack // RackModel

    x: position * u
    y: row * rowHeight
    width: hp * u - 1
    height: rowHeight - 4
    color: "#ffffff"
    border.color: "#111111"
    border.width: 1
    radius: 2

    // titelbalk: sleep om te verplaatsen, × om te verwijderen
    Rectangle {
        id: titleBar
        width: parent.width
        height: Layout.titleHeight(panel.u)
        color: panel.panelColor
        radius: 2

        Text {
            anchors.centerIn: parent
            width: parent.width - 2 * panel.u
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: panel.title
            color: "#ffffff"
            font.pixelSize: Math.max(9, panel.u * 0.75)
            font.bold: true
        }

        MouseArea {
            anchors.fill: parent
            drag.target: panel
            drag.axis: Drag.XAndYAxis
            preventStealing: true
            onPositionChanged: rackView.panelMoved()
            onReleased: {
                const newRow = Math.max(0, Math.round(panel.y / panel.rowHeight))
                const newPos = Math.max(0, Math.round(panel.x / panel.u))
                if (!panel.rack.moveModule(panel.moduleId, newRow, newPos))
                    rackView.say("daar is geen plaats")
                // na het slepen weer aan het model vastmaken
                panel.x = Qt.binding(() => panel.position * panel.u)
                panel.y = Qt.binding(() => panel.row * panel.rowHeight)
                rackView.panelMoved()
            }
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: panel.u * 0.3
            anchors.verticalCenter: parent.verticalCenter
            text: "×"
            color: "#ffffff"
            font.pixelSize: panel.u
            MouseArea {
                anchors.fill: parent
                anchors.margins: -panel.u * 0.3
                onClicked: panel.rack.removeModule(panel.moduleId)
            }
        }
    }

    Repeater {
        model: panel.knobs
        Knob {
            required property var modelData
            required property int index
            readonly property var c: Layout.knobCenter(index, panel.hp, panel.u)
            u: panel.u
            x: c.x - width / 2
            y: c.y - 1.2 * panel.u
            value: modelData.value
            label: modelData.id
            toggle: modelData.toggle
            color: panel.panelColor
            highlighted: panel.rackView.highlights.indexOf(panel.moduleId + "." + modelData.id) >= 0
            onMoved: (v) => panel.rack.setKnob(panel.moduleId, modelData.id, v)
        }
    }

    Repeater {
        model: panel.inputs.concat(panel.outputs)
        Jack {
            required property var modelData
            required property int index
            readonly property var c: Layout.jackCenter(index, panel.inputs.length + panel.outputs.length,
                                                       panel.hp, panel.u, panel.height)
            u: panel.u
            x: c.x - width / 2
            y: c.y - 1.1 * panel.u
            moduleId: panel.moduleId
            port: modelData
            input: index < panel.inputs.length
            rackView: panel.rackView
            highlighted: panel.rackView.highlights.indexOf(panel.moduleId + "." + modelData) >= 0
        }
    }
}
