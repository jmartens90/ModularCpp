import QtQuick

// Een jack. Uitgangen hebben een donker vlakje erachter, zoals op een echte module.
// Druk en sleep naar een andere jack om een kabel te leggen; tik op een ingang om zijn kabel eruit te trekken.
Item {
    id: jack
    property string moduleId
    property string port
    property bool input: true
    property real u: 15
    property var rackView   // de RackView die de kabels beheert
    property bool highlighted: false

    width: 3 * u
    height: 3.2 * u

    Rectangle {
        visible: !jack.input
        anchors.fill: parent
        radius: jack.u * 0.3
        color: "#111111"
    }

    Rectangle {
        id: hole
        width: 1.7 * jack.u
        height: width
        radius: width / 2
        anchors.horizontalCenter: parent.horizontalCenter
        y: 0.25 * jack.u
        color: "#222222"
        border.color: "#bbbbbb"
        border.width: Math.max(2, jack.u / 6)
    }


    // oplichten in de tutorial: een kloppende ring
    Rectangle {
        visible: jack.highlighted
        anchors.centerIn: hole
        width: hole.width + jack.u * 0.9
        height: width
        radius: width / 2
        color: "transparent"
        border.color: "#ffb400"
        border.width: Math.max(3, jack.u / 4)
        SequentialAnimation on opacity {
            running: jack.highlighted
            loops: Animation.Infinite
            NumberAnimation { from: 1; to: 0.25; duration: 600; easing.type: Easing.InOutQuad }
            NumberAnimation { from: 0.25; to: 1; duration: 600; easing.type: Easing.InOutQuad }
        }
    }

    Text {
        anchors.top: hole.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        text: jack.port
        font.pixelSize: Math.max(8, jack.u * 0.55)
        color: jack.input ? "#888888" : "#ffffff"
    }

    // middelpunt van het gaatje, in de coördinaten van 'target'
    function centerIn(target) {
        return hole.mapToItem(target, hole.width / 2, hole.height / 2)
    }

    Component.onCompleted: rackView.registerJack(jack)
    Component.onDestruction: rackView.unregisterJack(jack)

    MouseArea {
        anchors.fill: parent
        preventStealing: true
        onPressed: (mouse) => rackView.beginCable(jack, mapToItem(rackView.content, mouse.x, mouse.y))
        onPositionChanged: (mouse) => rackView.dragCable(mapToItem(rackView.content, mouse.x, mouse.y))
        onReleased: (mouse) => rackView.endCable(mapToItem(rackView.content, mouse.x, mouse.y))
    }
}
