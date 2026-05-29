import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ParkOut

Item {
    id: gamePage
    signal back()

    // Desktop / wide windows use a side panel; narrow / portrait (mobile) uses a
    // stacked layout with the controls in a footer.
    readonly property bool landscape: width > height

    Rectangle { anchors.fill: parent; color: Theme.background }

    // ---- Header -----------------------------------------------------------
    Rectangle {
        id: header
        anchors { top: parent.top; left: parent.left; right: parent.right }
        height: 56
        color: Theme.surface

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.pad
            anchors.rightMargin: Theme.pad
            spacing: Theme.pad

            Button {
                text: "\u2190"
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                onClicked: gamePage.back()
                contentItem: Text {
                    text: parent.text; color: Theme.textPrimary; font.pixelSize: 22
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle { radius: Theme.radius; color: parent.down ? Theme.surfaceAlt : "transparent" }
            }

            ColumnLayout {
                spacing: 0
                Text {
                    text: game.levelName
                    color: Theme.textPrimary
                    font.pixelSize: 18
                    font.bold: true
                    elide: Text.ElideRight
                }
                Text {
                    text: qsTr("par %1 moves").arg(game.par)
                    color: Theme.textMuted
                    font.pixelSize: 11
                }
            }

            Item { Layout.fillWidth: true }

            Stat { label: qsTr("Moves"); value: game.moves }
            Stat { label: qsTr("Time"); value: Theme.formatTime(game.elapsedMs) }
        }
    }

    component Stat: ColumnLayout {
        id: statRoot
        property string label
        property string value
        spacing: 0
        Text { text: statRoot.value; color: Theme.textPrimary; font.pixelSize: 18; font.bold: true; Layout.alignment: Qt.AlignHCenter }
        Text { text: statRoot.label; color: Theme.textMuted; font.pixelSize: 11; Layout.alignment: Qt.AlignHCenter }
    }

    // ---- Body (adaptive) --------------------------------------------------
    Loader {
        id: body
        anchors { top: header.bottom; left: parent.left; right: parent.right; bottom: parent.bottom }
        anchors.margins: Theme.pad
        sourceComponent: gamePage.landscape ? landscapeLayout : portraitLayout
    }

    Component {
        id: landscapeLayout
        // Wrap the layout in a plain Item: the Loader resizes this Item, and the
        // RowLayout fills it via anchors. (Setting a size directly on a Layout is
        // unreliable and can collapse fill items to zero.)
        Item {
            RowLayout {
                anchors.fill: parent
                spacing: Theme.pad
                BoardView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumWidth: 240
                }
                ColumnLayout {
                    Layout.preferredWidth: 300
                    Layout.minimumWidth: 260
                    Layout.maximumWidth: 360
                    Layout.fillHeight: true
                    spacing: Theme.gap

                    SectionLabel { text: qsTr("Passengers waiting") }
                    QueueView { Layout.fillWidth: true }

                    SectionLabel { text: qsTr("Boarding platforms") }
                    PlatformsView { Layout.fillWidth: true; slotSize: 66 }

                    Item { Layout.fillHeight: true }

                    OptionsToggles { vertical: true; Layout.fillWidth: true }
                    AnalysisPanel { Layout.fillWidth: true }
                    ControlsBar { vertical: true; Layout.fillWidth: true }
                }
            }
        }
    }

    Component {
        id: portraitLayout
        Item {
            ColumnLayout {
                anchors.fill: parent
                spacing: Theme.gap

                SectionLabel { text: qsTr("Passengers waiting") }
                QueueView { Layout.fillWidth: true }

                SectionLabel { text: qsTr("Boarding platforms") }
                PlatformsView { Layout.fillWidth: true; slotSize: 56 }

                BoardView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 240
                }

                OptionsToggles { vertical: false; Layout.fillWidth: true }
                ControlsBar { vertical: false; Layout.fillWidth: true }
            }
        }
    }

    component SectionLabel: Text {
        color: Theme.textMuted
        font.pixelSize: 12
        font.bold: true
    }

    ResultOverlay {
        anchors.fill: parent
        onBack: gamePage.back()
    }

    // ---- Transient toast (solver feedback) --------------------------------
    Rectangle {
        id: toast
        property string message: ""
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.pad * 3
        width: Math.min(parent.width - Theme.pad * 2, toastText.implicitWidth + Theme.pad * 2)
        height: toastText.implicitHeight + Theme.pad
        radius: Theme.radius
        color: Theme.surfaceAlt
        border.color: Theme.danger
        opacity: 0
        visible: opacity > 0

        Text {
            id: toastText
            anchors.centerIn: parent
            width: parent.width - Theme.pad * 2
            text: toast.message
            color: Theme.textPrimary
            font.pixelSize: 13
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Behavior on opacity { NumberAnimation { duration: 180 } }

        function show(msg) {
            toast.message = msg;
            toast.opacity = 1;
            hideTimer.restart();
        }

        Timer {
            id: hideTimer
            interval: 2600
            onTriggered: toast.opacity = 0
        }
    }

    Connections {
        target: game
        function onNoSolution() {
            toast.show(qsTr("No solution from this position \u2014 try Undo or Restart."));
        }
    }
}
