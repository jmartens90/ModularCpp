import QtQuick
import QtQuick.Layouts
import ModularSynth

// Het lespaneel: één klein idee per stap. Bovenaan het hoofdstuk en bolletjes per stap,
// dan de uitleg, de hints (lampje), de opdracht (→, of ✓ als het gelukt is) en wat je leerde.
Rectangle {
    id: card
    required property Tutorial tutorial

    visible: tutorial.active
    width: 400
    height: content.implicitHeight + 28
    radius: 10
    color: "#ffffff"
    border.color: tutorial.puzzle && !tutorial.done ? "#8b5cf6" : "#dddddd"
    border.width: 2

    // klein knopje (de Windows-stijl negeert kleuren van Button)
    component Pill: Rectangle {
        id: pill
        property alias text: label.text
        property bool enabled: true
        property bool strong: false
        signal clicked()
        implicitWidth: label.implicitWidth + 22
        implicitHeight: 32
        radius: 16
        opacity: enabled ? 1 : 0.35
        color: strong ? (area.pressed ? "#0b7a43" : "#12a05a") : (area.pressed ? "#e6e6e6" : "#f3f3f3")
        Text { id: label; anchors.centerIn: parent; font.pixelSize: 14; font.bold: pill.strong; color: pill.strong ? "#ffffff" : "#111111" }
        MouseArea { id: area; anchors.fill: parent; enabled: pill.enabled; onClicked: pill.clicked() }
    }

    // even oplichten als een stap lukt
    Rectangle {
        id: flash
        anchors.fill: parent
        radius: parent.radius
        color: "#12a05a"
        opacity: 0
        NumberAnimation on opacity { id: flashAnim; running: false; from: 0.25; to: 0; duration: 700 }
    }
    Connections {
        target: card.tutorial
        function onStepDone() { flashAnim.restart() }
    }

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Text {
                id: chapterButton
                text: (card.tutorial.chapter + 1) + "/" + card.tutorial.chapterNames.length + " · "
                      + card.tutorial.chapterNames[card.tutorial.chapter] + " ▾"
                font.pixelSize: 13
                color: "#666666"
                MouseArea { anchors.fill: parent; onClicked: chapterList.visible = !chapterList.visible }
            }
            Row {
                spacing: 4
                Repeater {
                    model: card.tutorial.stepCount
                    Rectangle {
                        required property int index
                        width: 8; height: 8; radius: 4
                        color: index < card.tutorial.step || (index === card.tutorial.step && card.tutorial.done) ? "#12a05a"
                             : index === card.tutorial.step ? "#111111" : "#dddddd"
                    }
                }
            }
            Item { Layout.fillWidth: true }
            Text {
                text: "×"
                font.pixelSize: 22
                color: "#888888"
                MouseArea { anchors.fill: parent; anchors.margins: -8; onClicked: card.tutorial.stop() }
            }
        }

        // hoofdstuk kiezen
        Flow {
            id: chapterList
            visible: false
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: card.tutorial.chapterNames
                Pill {
                    required property string modelData
                    required property int index
                    text: (index + 1) + " · " + modelData
                    onClicked: { chapterList.visible = false; card.tutorial.goToChapter(index) }
                }
            }
        }

        Text {
            text: card.tutorial.title
            font.pixelSize: 20
            font.bold: true
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Text {
            visible: card.tutorial.text !== ""
            text: card.tutorial.text
            font.pixelSize: 15
            color: "#333333"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Repeater {
            model: card.tutorial.shownHints
            Text {
                required property string modelData
                text: "💡 " + modelData
                font.pixelSize: 14
                color: "#8b5cf6"
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
        Text {
            visible: card.tutorial.taskVisible && card.tutorial.task !== ""
            text: (card.tutorial.done ? "✓ " : "→ ") + card.tutorial.task
            font.pixelSize: 15
            font.bold: true
            color: card.tutorial.done ? "#12a05a" : "#111111"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Text {
            visible: card.tutorial.done && card.tutorial.aha !== ""
            text: card.tutorial.aha
            font.pixelSize: 15
            font.italic: true
            color: "#0b7a43"
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4
            Pill {
                visible: card.tutorial.moreHints
                text: "💡 hint"
                onClicked: card.tutorial.showHint()
            }
            Item { Layout.fillWidth: true }
            Pill {
                text: "←"
                enabled: card.tutorial.chapter > 0 || card.tutorial.step > 0
                onClicked: card.tutorial.previous()
            }
            Pill {
                text: card.tutorial.last ? "klaar" : "verder →"
                strong: card.tutorial.done
                enabled: card.tutorial.done
                onClicked: card.tutorial.next()
            }
        }
    }
}
