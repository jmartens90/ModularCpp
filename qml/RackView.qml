import QtQuick

// Het rack: rijen met modules, en een laag met kabels erboven.
// Houdt bij waar elke jack staat, zodat kabels getekend en gelegd kunnen worden.
Flickable {
    id: view
    property var rack          // RackModel
    property real u: 15        // pixels per HP
    readonly property real rowHeight: 25.3 * u
    property alias content: content
    signal message(string text)

    contentWidth: rack.rowWidth * u
    contentHeight: rack.rows * rowHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    // ---------- jacks bijhouden ----------
    property var jacks: ({})
    function key(moduleId, port) { return moduleId + "/" + port }
    function registerJack(j) { jacks[key(j.moduleId, j.port)] = j; cables.requestPaint() }
    function unregisterJack(j) { if (jacks[key(j.moduleId, j.port)] === j) delete jacks[key(j.moduleId, j.port)] }
    function jackAt(p) {
        for (const k in jacks) {
            const c = jacks[k].centerIn(content)
            if (Math.abs(c.x - p.x) < 1.4 * u && Math.abs(c.y - p.y) < 1.4 * u)
                return jacks[k]
        }
        return null
    }
    function panelMoved() { cables.requestPaint() }
    function say(text) { message(text) }

    // ---------- kabel leggen ----------
    property var dragFrom: null
    property point dragTo
    function beginCable(j, p) { dragFrom = j; dragTo = p; cables.requestPaint() }
    function dragCable(p) { if (dragFrom) { dragTo = p; cables.requestPaint() } }
    function endCable(p) {
        const from = dragFrom
        dragFrom = null
        const target = jackAt(p)
        if (from && target === from) {
            if (from.input) rack.disconnectInput(from.moduleId, from.port) // tik op een ingang: kabel eruit
        } else if (from && target) {
            if (!rack.connectPorts(from.moduleId, from.port, target.moduleId, target.port))
                say("verbind een uitgang met een ingang")
        }
        cables.requestPaint()
    }

    Item {
        id: content
        width: view.contentWidth
        height: view.contentHeight

        // rails en lege plaatsen
        Repeater {
            model: view.rack.rows
            Rectangle {
                required property int index
                y: index * view.rowHeight
                width: content.width
                height: view.rowHeight - 4
                color: "#f3f3f3"
                border.color: "#dddddd"
            }
        }

        Repeater {
            model: view.rack
            ModulePanel {
                u: view.u
                rowHeight: view.rowHeight
                rackView: view
                rack: view.rack
                onXChanged: view.panelMoved()
                onYChanged: view.panelMoved()
            }
        }

        Canvas {
            id: cables
            anchors.fill: parent

            function sagCurve(ctx, a, b) {
                const sag = Math.min(8 * view.u, Math.abs(a.x - b.x) * 0.3 + 2 * view.u)
                ctx.beginPath()
                ctx.moveTo(a.x, a.y)
                ctx.bezierCurveTo(a.x, a.y + sag, b.x, b.y + sag, b.x, b.y)
                ctx.stroke()
            }

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                ctx.lineCap = "round"
                ctx.lineWidth = Math.max(3, view.u * 0.35)
                for (const c of view.rack.cables) {
                    const a = view.jacks[view.key(c.from, c.output)]
                    const b = view.jacks[view.key(c.to, c.input)]
                    if (!a || !b) continue
                    ctx.strokeStyle = c.color
                    sagCurve(ctx, a.centerIn(content), b.centerIn(content))
                }
                if (view.dragFrom) {
                    ctx.strokeStyle = "#888888"
                    sagCurve(ctx, view.dragFrom.centerIn(content), view.dragTo)
                }
            }
        }
    }

    Connections {
        target: view.rack
        function onCablesChanged() { cables.requestPaint() }
    }
}
