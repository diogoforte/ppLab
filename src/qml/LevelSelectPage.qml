import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ParkOut

Item {
    id: page
    signal levelChosen(int index)

    property string genError: ""

    Rectangle { anchors.fill: parent; color: Theme.background }

    Connections {
        target: game
        function onGenerationFailed() {
            page.genError = qsTr("Could not generate a level for that seed. Try another.");
        }
        function onGeneratingChanged() {
            if (game.generating)
                page.genError = "";
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pad
        spacing: Theme.pad

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.gap

            ColumnLayout {
                spacing: 2
                Text {
                    text: qsTr("Park Out")
                    color: Theme.textPrimary
                    font.pixelSize: 32
                    font.bold: true
                }
                Text {
                    text: qsTr("Clear the parking lot, one bus at a time.")
                    color: Theme.textMuted
                    font.pixelSize: 14
                }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: qsTr("Reset progress")
                onClicked: levelManager.resetProgress()
                contentItem: Text {
                    text: parent.text; color: Theme.textMuted
                    font.pixelSize: 13; horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    radius: Theme.radius; color: Theme.surface
                    border.color: Theme.surfaceAlt
                }
            }
        }

        // Procedural generation: enter a seed (any text/number) for a
        // reproducible level, or roll a random one.
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: genCol.implicitHeight + Theme.pad * 2
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.surfaceAlt

            ColumnLayout {
                id: genCol
                anchors.fill: parent
                anchors.margins: Theme.pad
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.gap

                    Text {
                        text: qsTr("Procedural level")
                        color: Theme.textPrimary
                        font.pixelSize: 16
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    BusyIndicator {
                        visible: game.generating
                        running: game.generating
                        implicitWidth: 22
                        implicitHeight: 22
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.gap

                    TextField {
                        id: seedField
                        Layout.fillWidth: true
                        enabled: !game.generating
                        placeholderText: qsTr("Seed (number or text) \u2014 leave empty for random")
                        color: Theme.textPrimary
                        placeholderTextColor: Theme.textMuted
                        font.pixelSize: 14
                        onAccepted: if (!game.generating) game.generateLevel(text)
                        background: Rectangle {
                            radius: Theme.radius
                            color: Theme.background
                            border.color: seedField.activeFocus ? Theme.accent : Theme.surfaceAlt
                        }
                    }

                    Button {
                        text: qsTr("Generate")
                        enabled: !game.generating
                        onClicked: game.generateLevel(seedField.text)
                        contentItem: Text {
                            text: parent.text
                            color: Theme.background
                            font.pixelSize: 13; font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: Theme.radius
                            color: parent.enabled ? Theme.accent : Theme.surfaceAlt
                        }
                    }

                    Button {
                        text: qsTr("Random")
                        enabled: !game.generating
                        onClicked: {
                            seedField.text = "";
                            game.generateLevel("");
                        }
                        contentItem: Text {
                            text: parent.text
                            color: Theme.textPrimary
                            font.pixelSize: 13
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: Theme.radius; color: Theme.surfaceAlt
                        }
                    }
                }

                Text {
                    visible: page.genError !== ""
                    text: page.genError
                    color: Theme.danger
                    font.pixelSize: 12
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }
            }
        }

        BusyIndicator {
            visible: levelManager.loading
            running: levelManager.loading
            Layout.alignment: Qt.AlignHCenter
        }

        Text {
            visible: !levelManager.loading && levelManager.levels.length === 0
            text: qsTr("No levels found.")
            color: Theme.textMuted
            Layout.alignment: Qt.AlignHCenter
        }

        GridView {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            cellWidth: Math.max(220, width / Math.max(1, Math.floor(width / 260)))
            cellHeight: 150
            model: levelManager.levels

            delegate: Item {
                width: grid.cellWidth
                height: grid.cellHeight

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: Theme.gap
                    radius: Theme.radius
                    color: cardMouse.containsMouse ? Theme.surfaceAlt : Theme.surface
                    border.color: modelData.completed ? Theme.success : Theme.surfaceAlt
                    border.width: modelData.completed ? 2 : 1

                    Behavior on color { ColorAnimation { duration: 120 } }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Theme.pad
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: modelData.name
                                color: Theme.textPrimary
                                font.pixelSize: 18
                                font.bold: true
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: modelData.completed ? "\u2605" : "\u2606"
                                color: modelData.completed ? Theme.hint : Theme.textMuted
                                font.pixelSize: 20
                            }
                        }
                        Text {
                            text: qsTr("%1 x %2 grid \u2022 %3 buses \u2022 %4 platforms")
                                .arg(modelData.rows).arg(modelData.cols)
                                .arg(modelData.busCount).arg(modelData.platforms)
                            color: Theme.textMuted
                            font.pixelSize: 12
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }
                        Item { Layout.fillHeight: true }
                        Text {
                            visible: modelData.completed
                            text: qsTr("Best: %1 \u2022 %2 moves \u2022 score %3")
                                .arg(Theme.formatTime(modelData.bestTimeMs))
                                .arg(modelData.bestMoves)
                                .arg(modelData.bestScore)
                            color: Theme.success
                            font.pixelSize: 12
                        }
                        Text {
                            visible: !modelData.completed
                            text: qsTr("Not cleared yet")
                            color: Theme.textMuted
                            font.pixelSize: 12
                        }
                    }

                    MouseArea {
                        id: cardMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: page.levelChosen(modelData.index)
                    }
                }
            }
        }
    }
}
