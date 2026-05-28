import QtQuick
import QtQuick.Layouts
import ParkOut

// Boarding platforms. Each slot holds at most one bus while it loads.
Flow {
    id: platforms
    spacing: Theme.gap
    property real slotSize: 64

    Repeater {
        model: game.platforms
        delegate: Rectangle {
            width: platforms.slotSize
            height: platforms.slotSize
            radius: Theme.radius
            color: modelData.occupied ? Theme.fill(modelData.colorName) : "transparent"
            border.width: 2
            border.color: modelData.occupied ? Theme.edge(modelData.colorName) : Theme.surfaceAlt

            Behavior on color { ColorAnimation { duration: 150 } }

            // Dashed look for empty slots.
            Text {
                anchors.centerIn: parent
                visible: !modelData.occupied
                text: "\u2295"
                color: Theme.textMuted
                font.pixelSize: parent.height * 0.4
            }

            ColumnLayout {
                anchors.centerIn: parent
                visible: modelData.occupied
                spacing: 0
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: modelData.loaded + "/" + modelData.capacity
                    color: "white"
                    font.bold: true
                    font.pixelSize: Math.max(13, platforms.slotSize * 0.26)
                    style: Text.Outline
                    styleColor: Theme.edge(modelData.colorName)
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("seats")
                    color: Qt.rgba(1, 1, 1, 0.8)
                    font.pixelSize: Math.max(9, platforms.slotSize * 0.14)
                }
            }
        }
    }
}
