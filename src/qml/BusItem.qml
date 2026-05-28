import QtQuick
import ParkOut

// One bus on the board. Position and size derive from its grid cell, capacity
// and orientation. Handles tap-to-exit, the drive-away animation, the hint
// pulse and the "blocked" shake feedback.
Item {
    id: root

    property int busId: -1
    property string colorName: "red"
    property int capacity: 4
    property string directionName: "right"
    property int gridRow: 0
    property int gridCol: 0
    property int length: 2
    property bool horizontal: true
    property bool exiting: false
    property bool hint: false
    property real cellSize: 48

    readonly property real baseX: gridCol * cellSize
    readonly property real baseY: gridRow * cellSize
    readonly property real exitDistance: (Math.max(8, length) + 10) * cellSize
    readonly property real exitDx: directionName === "left" ? -exitDistance
                                  : directionName === "right" ? exitDistance : 0
    readonly property real exitDy: directionName === "up" ? -exitDistance
                                  : directionName === "down" ? exitDistance : 0

    x: baseX
    y: baseY
    width: horizontal ? length * cellSize : cellSize
    height: horizontal ? cellSize : length * cellSize
    z: hint ? 5 : 1

    states: State {
        name: "exiting"
        when: root.exiting
        PropertyChanges {
            target: root
            x: root.baseX + root.exitDx
            y: root.baseY + root.exitDy
            opacity: 0
        }
    }
    transitions: Transition {
        to: "exiting"
        ParallelAnimation {
            NumberAnimation { properties: "x,y"; duration: 300; easing.type: Easing.InQuad }
            NumberAnimation { property: "opacity"; duration: 300 }
        }
    }

    Item {
        id: body
        anchors.fill: parent
        anchors.margins: Math.max(2, root.cellSize * 0.06)
        transform: Translate { id: shakeT }

        // The bus is drawn once facing RIGHT and then rotated to its real
        // direction. The graphic box uses the bus's long side as width and short
        // side as height; rotating 90/180/270 makes it fit the cell footprint.
        Item {
            id: busGraphic
            width: root.horizontal ? body.width : body.height
            height: root.horizontal ? body.height : body.width
            anchors.centerIn: parent
            rotation: root.directionName === "right" ? 0
                      : root.directionName === "down" ? 90
                      : root.directionName === "left" ? 180 : 270

            readonly property real h: height
            readonly property real w: width
            readonly property color base: Theme.fill(root.colorName)
            readonly property color line: Theme.edge(root.colorName)

            // Wheels (drawn first so they peek out below the body).
            Repeater {
                model: 2
                Rectangle {
                    width: busGraphic.h * 0.30
                    height: busGraphic.h * 0.26
                    radius: width * 0.5
                    color: "#15171c"
                    y: busGraphic.h - height * 0.45
                    x: index === 0 ? busGraphic.h * 0.20
                                   : busGraphic.w - width - busGraphic.h * 0.20
                }
            }

            // Body with a vertical gradient for depth.
            Rectangle {
                id: bodyRect
                anchors.fill: parent
                radius: busGraphic.h * 0.30
                border.color: root.hint ? Theme.hint : busGraphic.line
                border.width: root.hint ? 4 : 2
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.lighter(busGraphic.base, 1.25) }
                    GradientStop { position: 0.45; color: busGraphic.base }
                    GradientStop { position: 1.0; color: Qt.darker(busGraphic.base, 1.18) }
                }
            }

            // Passenger window band (glass).
            Rectangle {
                x: busGraphic.h * 0.22
                width: Math.max(busGraphic.h * 0.30, busGraphic.w - busGraphic.h * 1.05)
                y: busGraphic.h * 0.24
                height: busGraphic.h * 0.34
                radius: height * 0.30
                color: Qt.rgba(0.86, 0.94, 1.0, 0.55)
                border.color: Qt.rgba(1, 1, 1, 0.35)
                border.width: 1
            }

            // Front windshield / cab.
            Rectangle {
                id: windshield
                width: busGraphic.h * 0.40
                height: busGraphic.h * 0.52
                radius: busGraphic.h * 0.16
                x: busGraphic.w - width - busGraphic.h * 0.14
                y: busGraphic.h * 0.20
                color: Qt.rgba(0.80, 0.90, 1.0, 0.72)
                border.color: Qt.rgba(1, 1, 1, 0.45)
                border.width: 1

                // Direction arrow sits on the cab, pointing forward.
                Text {
                    anchors.centerIn: parent
                    text: "\u25B6"
                    color: busGraphic.line
                    font.pixelSize: parent.height * 0.6
                }
            }

            // Headlight.
            Rectangle {
                width: busGraphic.h * 0.12
                height: busGraphic.h * 0.12
                radius: width * 0.5
                x: busGraphic.w - width - busGraphic.h * 0.07
                y: busGraphic.h * 0.72
                color: "#FFE27A"
                border.color: "#C9A100"
                border.width: 1
            }

            // Capacity number, counter-rotated so it is always upright.
            Text {
                anchors.centerIn: parent
                rotation: -busGraphic.rotation
                text: root.capacity
                color: "white"
                font.bold: true
                font.pixelSize: Math.max(14, root.cellSize * 0.44)
                style: Text.Outline
                styleColor: busGraphic.line
            }
        }

        TapHandler {
            onTapped: if (!game.busy) game.tapBus(root.busId)
        }
    }

    // Hint pulse.
    SequentialAnimation {
        running: root.hint
        loops: Animation.Infinite
        NumberAnimation { target: body; property: "scale"; from: 1.0; to: 1.08; duration: 420; easing.type: Easing.InOutSine }
        NumberAnimation { target: body; property: "scale"; from: 1.08; to: 1.0; duration: 420; easing.type: Easing.InOutSine }
        onStopped: body.scale = 1.0
    }

    // Blocked feedback: shake horizontally when the player taps a bus that
    // cannot move.
    SequentialAnimation {
        id: shake
        NumberAnimation { target: shakeT; property: "x"; to: 6; duration: 45 }
        NumberAnimation { target: shakeT; property: "x"; to: -6; duration: 45 }
        NumberAnimation { target: shakeT; property: "x"; to: 4; duration: 45 }
        NumberAnimation { target: shakeT; property: "x"; to: 0; duration: 45 }
    }

    Connections {
        target: game
        function onInvalidMove(id) {
            if (id === root.busId)
                shake.restart();
        }
    }
}
