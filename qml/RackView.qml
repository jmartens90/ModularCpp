import QtQuick

// Het rack: rijen met modules, en een laag met kabels erboven.
// Houdt bij waar elke jack staat, zodat kabels getekend en gelegd kunnen worden.
Flickable {
    id: view
    property var rack          // RackModel
    property real u: 15        // pixels per HP
    property var highlights: [] // "module.jack" of "module.knop" die oplichten (tutorial)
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

    // ---------- kabels leggen en weghalen ----------
    // - sleep van een jack naar een andere: nieuwe kabel
    // - tik op een ingang: zijn kabel eruit; tik op een uitgang: al zijn kabels eruit
    // - sleep vanuit een ingang met een kabel: je neemt die kabel op; laat los op een andere
    //   ingang om hem te verplaatsen, of in het niets om hem weg te doen
    property var dragFrom: null   // de jack waar de getekende kabel vertrekt
    property point dragTo
    property point pressPoint
    property var pressedJack: null
    property var pickedUp: null   // de kabel die je uit een ingang hebt opgenomen

    function cableInto(j) {
        for (const c of rack.cables)
            if (c.to === j.moduleId && c.input === j.port)
                return c
        return null
    }

    function beginCable(j, p) {
        pressedJack = j
        pressPoint = p
        dragTo = p
        pickedUp = j.input ? cableInto(j) : null
        if (pickedUp) {
            // kabel losmaken aan de ingang; hij hangt nu nog aan zijn uitgang
            rack.disconnectInput(j.moduleId, j.port)
            dragFrom = jacks[key(pickedUp.from, pickedUp.output)] || null
        } else {
            dragFrom = j
        }
        cables.requestPaint()
    }

    function dragCable(p) {
        if (!pressedJack) return
        dragTo = p
        cables.requestPaint()
    }

    function endCable(p) {
        const pressed = pressedJack
        const from = dragFrom
        const picked = pickedUp
        pressedJack = null
        dragFrom = null
        pickedUp = null
        if (!pressed) return

        const tap = Math.abs(p.x - pressPoint.x) < 0.8 * u && Math.abs(p.y - pressPoint.y) < 0.8 * u
        if (tap) {
            if (!pressed.input)
                rack.disconnectOutput(pressed.moduleId, pressed.port) // tik op uitgang: alles eruit
            // tik op een ingang: de kabel is bij het indrukken al losgemaakt
        } else {
            const target = jackAt(p)
            if (from && target && target !== from) {
                if (!rack.connectPorts(from.moduleId, from.port, target.moduleId, target.port))
                    say("verbind een uitgang met een ingang")
            }
            // losgelaten in het niets: een opgenomen kabel blijft weg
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
                if (view.dragFrom && view.pressedJack) {
                    ctx.strokeStyle = view.pickedUp ? view.pickedUp.color : "#888888"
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
