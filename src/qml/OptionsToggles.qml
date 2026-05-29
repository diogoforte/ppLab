import QtQuick
import QtQuick.Layouts
import ParkOut

// Autopilot switches: "Auto-solve" makes the solver clear every level you load;
// "Auto-advance" jumps to the next map a moment after each win. Enable both for
// a hands-free demo that plays the whole catalogue by itself.
GridLayout {
    id: options
    property bool vertical: false
    columns: vertical ? 1 : 2
    rowSpacing: Theme.gap
    columnSpacing: Theme.gap

    // A compact, theme-styled on/off switch with a caption.
    component Toggle: Rectangle {
        id: toggle
        property string label
        property bool active: false
        property color accent: Theme.accent
        signal toggled(bool value)

        Layout.fillWidth: true
        implicitHeight: 40
        radius: Theme.radius
        color: row.hovered ? Theme.surfaceAlt : Theme.surface
        border.color: toggle.active ? toggle.accent : Theme.surfaceAlt
        Behavior on color { ColorAnimation { duration: 100 } }

        RowLayout {
            id: row
            property bool hovered: mouse.containsMouse
            anchors.fill: parent
            anchors.leftMargin: Theme.gap + 2
            anchors.rightMargin: Theme.gap
            spacing: Theme.gap

            Text {
                text: toggle.label
                color: Theme.textPrimary
                font.pixelSize: 13
                font.bold: true
                Layout.fillWidth: true
                elide: Text.ElideRight
            }

            Rectangle {
                id: track
                Layout.alignment: Qt.AlignVCenter
                width: 42
                height: 22
                radius: height / 2
                color: toggle.active ? toggle.accent : Theme.surfaceAlt
                Behavior on color { ColorAnimation { duration: 120 } }

                Rectangle {
                    width: 16
                    height: 16
                    radius: 8
                    color: "white"
                    anchors.verticalCenter: parent.verticalCenter
                    x: toggle.active ? track.width - width - 3 : 3
                    Behavior on x { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                }
            }
        }

        MouseArea {
            id: mouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: toggle.toggled(!toggle.active)
        }
    }

    Toggle {
        label: qsTr("Auto-solve")
        accent: Theme.success
        active: game.autoSolveEnabled
        onToggled: function (value) { game.autoSolveEnabled = value; }
    }
    Toggle {
        label: qsTr("Auto-advance")
        accent: Theme.accent
        active: game.autoAdvance
        onToggled: function (value) { game.autoAdvance = value; }
    }
}
