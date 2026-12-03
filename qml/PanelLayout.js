// Plaats van knoppen en jacks op een modulepaneel. Het paneel (ModulePanel.qml) en de kabels
// (RackView.qml) gebruiken dezelfde functies, zodat een kabel altijd precies in zijn jack steekt.
// u = breedte van 1 HP in pixels.
.pragma library

function columns(hp, u) {
    return Math.max(1, Math.floor(hp * u / (3.4 * u)))
}

function titleHeight(u) {
    return 1.8 * u
}

function knobCenter(index, hp, u) {
    var cols = columns(hp, u)
    var cell = hp * u / cols
    return {
        x: cell * (index % cols + 0.5),
        y: titleHeight(u) + 2.2 * u + Math.floor(index / cols) * 4 * u
    }
}

// jacks: eerst de ingangen, dan de uitgangen, onderaan het paneel
function jackCenter(index, count, hp, u, panelHeight) {
    var cols = columns(hp, u)
    var cell = hp * u / cols
    var rows = Math.ceil(count / cols)
    var top = panelHeight - rows * 3.4 * u - 0.6 * u
    return {
        x: cell * (index % cols + 0.5),
        y: top + Math.floor(index / cols) * 3.4 * u + 1.7 * u
    }
}
