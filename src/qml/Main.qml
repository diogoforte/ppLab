import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Window
import ParkOut

ApplicationWindow {
    id: window
    width: 1024
    height: 720
    minimumWidth: 360
    minimumHeight: 560
    visible: true
    title: qsTr("Park Out")
    color: Theme.background

    // Single navigation stack: level select -> game.
    StackView {
        id: stack
        anchors.fill: parent
        initialItem: levelSelectComponent

        pushEnter: Transition {
            PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 180 }
        }
        popEnter: Transition {
            PropertyAnimation { property: "opacity"; from: 0; to: 1; duration: 180 }
        }
    }

    // A procedurally generated level becomes ready asynchronously: jump to the
    // game once the worker thread has produced (and verified) it.
    Connections {
        target: game
        function onGeneratedLevelReady(seed) {
            if (stack.depth === 1)
                stack.push(gameComponent);
        }
    }

    Component {
        id: levelSelectComponent
        LevelSelectPage {
            onLevelChosen: function (index) {
                game.startLevel(index);
                stack.push(gameComponent);
            }
        }
    }

    Component {
        id: gameComponent
        GamePage {
            onBack: stack.pop()
        }
    }
}
