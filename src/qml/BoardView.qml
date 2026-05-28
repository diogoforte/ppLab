import QtQuick
import ParkOut

// Renders the parking grid and the buses on top. Cells are always square; the
// board scales to fit whatever space the layout grants it (desktop or mobile).
Item {
    id: boardView

    readonly property int gridRows: game.rows
    readonly property int gridCols: game.cols
    readonly property real cellSize: Math.floor(
        Math.min(width / Math.max(1, gridCols), height / Math.max(1, gridRows)))
    readonly property real boardWidth: cellSize * gridCols
    readonly property real boardHeight: cellSize * gridRows

    Rectangle {
        id: board
        width: boardView.boardWidth
        height: boardView.boardHeight
        anchors.centerIn: parent
        radius: Theme.radius
        color: Theme.boardCell
        clip: false

        // Checkerboard cells.
        Column {
            anchors.fill: parent
            Repeater {
                model: boardView.gridRows
                Row {
                    property int rowIndex: index
                    Repeater {
                        model: boardView.gridCols
                        Rectangle {
                            width: boardView.cellSize
                            height: boardView.cellSize
                            color: (index + rowIndex) % 2 === 0 ? Theme.boardCell : Theme.boardCellAlt
                            border.color: Theme.boardLine
                            border.width: 1
                        }
                    }
                }
            }
        }

        // Buses.
        Item {
            anchors.fill: parent
            Repeater {
                model: game.buses
                delegate: BusItem {
                    cellSize: boardView.cellSize
                    busId: model.busId
                    colorName: model.colorName
                    capacity: model.capacity
                    directionName: model.directionName
                    gridRow: model.row
                    gridCol: model.col
                    length: model.length
                    horizontal: model.horizontal
                    exiting: model.exiting
                    hint: model.hint
                }
            }
        }
    }
}
