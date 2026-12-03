import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ModularSynth

// Lade aan de rechterkant met de patches: bovenaan opslaan onder een naam, dan je eigen
// patches, onderaan de voorbeelden die bij de app horen. Tik op een patch om ze te laden.
Drawer {
    id: panel
    required property PatchLibrary library

    edge: Qt.RightEdge
    width: 340
    background: Rectangle { color: "#ffffff"; border.color: "#dddddd" }

    onOpened: { nameField.text = library.current; userList.confirmName = "" }

    // eigen knopjes i.p.v. Button: de standaardstijl van Windows negeert de kleuren
    component FlatButton: Rectangle {
        id: flat
        property alias text: label.text
        property color tint: "#111111"
        signal clicked()
        implicitWidth: label.implicitWidth + 20
        implicitHeight: 32
        radius: 4
        color: area.pressed ? Qt.darker(tint, 1.3) : tint
        Text { id: label; anchors.centerIn: parent; color: "#ffffff"; font.bold: true; font.pixelSize: 13 }
        MouseArea { id: area; anchors.fill: parent; onClicked: flat.clicked() }
    }

    // één rij in een lijst: naam (+ uitleg), tik om te laden
    component PatchRow: Rectangle {
        id: row
        property string name
        property string description
        property bool active: name === panel.library.current
        signal picked()
        default property alias extra: extraRow.data
        width: ListView.view ? ListView.view.width : 300
        implicitHeight: Math.max(40, texts.implicitHeight + 14)
        color: rowArea.pressed ? "#eeeeee" : active ? "#f4f0ff" : "#ffffff"
        MouseArea { id: rowArea; anchors.fill: parent; onClicked: row.picked() }
        Column {
            id: texts
            anchors { left: parent.left; right: extraRow.left; verticalCenter: parent.verticalCenter; leftMargin: 10; rightMargin: 6 }
            Text { text: row.name; font.pixelSize: 15; font.bold: row.active; width: parent.width; elide: Text.ElideRight }
            Text {
                visible: row.description !== ""
                text: row.description
                color: "#888888"; font.pixelSize: 12
                width: parent.width; wrapMode: Text.WordWrap
            }
        }
        Row { id: extraRow; anchors { right: parent.right; verticalCenter: parent.verticalCenter; rightMargin: 8 } }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: "#eeeeee" }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Label { text: "opslaan"; font.pixelSize: 18 }
        RowLayout {
            Layout.fillWidth: true
            TextField {
                id: nameField
                Layout.fillWidth: true
                placeholderText: "naam van je patch"
                onAccepted: saveButton.clicked()
            }
            FlatButton {
                id: saveButton
                text: panel.library.userPatches.indexOf(nameField.text.trim()) >= 0 ? "vervang" : "opslaan"
                tint: "#12a05a"
                onClicked: panel.library.saveUserPatch(nameField.text)
            }
        }

        Label { text: "mijn patches"; font.pixelSize: 18; Layout.topMargin: 8 }
        Label {
            visible: panel.library.userPatches.length === 0
            text: "nog niets opgeslagen"
            color: "#888888"
        }
        ListView {
            id: userList
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, panel.height * 0.35)
            clip: true
            model: panel.library.userPatches
            property string confirmName: "" // eerste tik op × vraagt "zeker?"
            delegate: PatchRow {
                required property string modelData
                name: modelData
                onPicked: { panel.library.loadUserPatch(modelData); panel.close() }
                FlatButton {
                    text: userList.confirmName === modelData ? "zeker?" : "×"
                    tint: "#e0452b"
                    onClicked: {
                        if (userList.confirmName === modelData) {
                            userList.confirmName = ""
                            panel.library.removeUserPatch(modelData)
                        } else {
                            userList.confirmName = modelData
                        }
                    }
                }
            }
        }

        Label { text: "voorbeelden"; font.pixelSize: 18; Layout.topMargin: 8 }
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: panel.library.presets
            delegate: PatchRow {
                required property var modelData
                required property int index
                name: modelData.name
                description: modelData.description
                onPicked: { panel.library.loadPreset(index); panel.close() }
            }
        }
    }
}
