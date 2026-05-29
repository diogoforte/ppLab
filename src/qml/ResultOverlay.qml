import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ParkOut

// Modal overlay shown when the level is won (status 1) or stuck (status 2).
Item {
    id: overlay
    signal back()

    property bool won: game.status === 1
    property bool stuck: game.status === 2
    visible: won || stuck

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.6)
        MouseArea { anchors.fill: parent } // swallow taps behind the panel
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 2 * Theme.pad, 420)
        implicitHeight: column.implicitHeight + 2 * Theme.pad * 1.5
        radius: Theme.radius * 1.5
        color: Theme.surface
        border.color: overlay.won ? Theme.success : Theme.danger
        border.width: 2

        scale: overlay.visible ? 1 : 0.85
        Behavior on scale { NumberAnimation { duration: 180; easing.type: Easing.OutBack } }

        ColumnLayout {
            id: column
            anchors.centerIn: parent
            width: parent.width - 2 * Theme.pad
            spacing: Theme.gap

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: overlay.won ? "\u2605" : "\u26A0"
                color: overlay.won ? Theme.hint : Theme.danger
                font.pixelSize: 56
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                text: overlay.won ? qsTr("Level cleared!") : qsTr("No moves left")
                color: Theme.textPrimary
                font.pixelSize: 24
                font.bold: true
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                visible: overlay.won
                text: qsTr("Time %1  \u2022  %2 moves  \u2022  score %3")
                    .arg(Theme.formatTime(game.elapsedMs))
                    .arg(game.moves)
                    .arg(game.lastScore)
                color: Theme.textMuted
                font.pixelSize: 15
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                visible: overlay.stuck
                text: qsTr("Every platform is blocked. Restart or undo your last move.")
                color: Theme.textMuted
                font.pixelSize: 15
            }

            RowLayout {
                Layout.topMargin: Theme.gap
                Layout.fillWidth: true
                spacing: Theme.gap

                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 46
                    text: qsTr("Levels")
                    onClicked: overlay.back()
                    contentItem: Text {
                        text: parent.text; color: Theme.textPrimary; font.bold: true
                        font.pixelSize: 15
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle { radius: Theme.radius; color: Theme.surfaceAlt }
                }
                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 46
                    visible: overlay.stuck
                    text: qsTr("Undo")
                    enabled: game.canUndo
                    onClicked: game.undo()
                    contentItem: Text {
                        text: parent.text; color: Theme.textPrimary; font.bold: true
                        font.pixelSize: 15
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle { radius: Theme.radius; color: Theme.accent }
                }
                Button {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 46
                    text: overlay.won && game.generated
                          ? qsTr("New level")
                          : (overlay.won && game.levelIndex + 1 < levelManager.levels.length
                             ? qsTr("Next") : qsTr("Retry"))
                    enabled: !game.generating
                    onClicked: {
                        if (overlay.won && game.generated)
                            game.generateLevel("");
                        else if (overlay.won && game.levelIndex + 1 < levelManager.levels.length)
                            game.startLevel(game.levelIndex + 1);
                        else
                            game.restart();
                    }
                    contentItem: Text {
                        text: parent.text; color: "white"; font.bold: true
                        font.pixelSize: 15
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle { radius: Theme.radius; color: overlay.won ? Theme.success : Theme.accent }
                }
            }
        }
    }
}
