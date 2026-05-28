import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ParkOut

// Action buttons shared by both layouts. `vertical` stacks them for the desktop
// side panel; otherwise they sit in a row for the mobile footer.
GridLayout {
    id: controls
    property bool vertical: false
    columns: vertical ? 1 : 3
    rowSpacing: Theme.gap
    columnSpacing: Theme.gap

    component ActionButton: Button {
        id: btn
        Layout.fillWidth: true
        Layout.preferredHeight: 46
        property color tint: Theme.accent
        contentItem: Text {
            text: btn.text
            color: btn.enabled ? Theme.textPrimary : Theme.textMuted
            font.pixelSize: 15
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: Theme.radius
            color: !btn.enabled ? Theme.surface
                   : btn.down ? Qt.darker(btn.tint, 1.3)
                   : btn.hovered ? Qt.lighter(btn.tint, 1.1) : btn.tint
            Behavior on color { ColorAnimation { duration: 100 } }
        }
    }

    ActionButton {
        text: qsTr("Restart")
        tint: Theme.surfaceAlt
        onClicked: game.restart()
    }
    ActionButton {
        text: qsTr("Undo")
        tint: Theme.surfaceAlt
        enabled: game.canUndo && !game.busy && !game.autoSolving
        onClicked: game.undo()
    }
    ActionButton {
        text: game.solving && !game.autoSolving ? qsTr("Thinking...") : qsTr("Hint")
        tint: Theme.accent
        enabled: !game.solving && !game.busy && !game.autoSolving && game.status === 0
        onClicked: game.requestHint()
    }
}
