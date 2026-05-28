import QtQuick
import ParkOut

// Horizontal strip of waiting passengers. The first passenger (front of the
// queue) is highlighted because only a matching bus on a platform can board it.
Item {
    id: queueView
    implicitHeight: 44

    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: Theme.surface
    }

    Text {
        id: emptyLabel
        anchors.centerIn: parent
        visible: game.queue.length === 0
        text: qsTr("All passengers boarded")
        color: Theme.textMuted
        font.pixelSize: 13
    }

    ListView {
        id: list
        anchors.fill: parent
        anchors.margins: Theme.gap
        orientation: ListView.Horizontal
        spacing: 6
        clip: true
        visible: game.queue.length > 0
        model: game.queue

        delegate: Item {
            width: height
            height: list.height

            Rectangle {
                anchors.centerIn: parent
                width: Math.min(parent.width, parent.height) - (index === 0 ? 2 : 8)
                height: width
                radius: width / 2
                color: Theme.fill(modelData)
                border.width: index === 0 ? 3 : 2
                border.color: index === 0 ? Theme.hint : Theme.edge(modelData)

                Behavior on width { NumberAnimation { duration: 120 } }
            }
        }

        add: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 }
        }
        remove: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 150 }
        }
    }
}
