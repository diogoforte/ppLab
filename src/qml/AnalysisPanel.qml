import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ParkOut

// Optional analysis widget: runs the BFS and A* solvers on a worker thread and
// reports solvability and search effort. Showcases the concurrency module and
// the automatic-solver extra without ever freezing the UI.
Rectangle {
    id: panel
    implicitHeight: content.implicitHeight + Theme.pad
    radius: Theme.radius
    color: Theme.surface

    property var stats: null

    Connections {
        target: game
        function onSolverComparison(s) { panel.stats = s; }
    }

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: Theme.gap
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: qsTr("Solver analysis")
                color: Theme.textMuted
                font.pixelSize: 12
                font.bold: true
                Layout.fillWidth: true
            }
            BusyIndicator {
                running: game.solving
                visible: game.solving
                implicitWidth: 18
                implicitHeight: 18
            }
        }

        Text {
            visible: panel.stats !== null
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: panel.stats && panel.stats.solvable ? Theme.success : Theme.danger
            font.pixelSize: 12
            text: panel.stats
                  ? (panel.stats.solvable
                     ? qsTr("Solvable in %1 moves\nBFS: %2 nodes (%3 ms)\nA*: %4 nodes (%5 ms)")
                        .arg(panel.stats.solutionLength)
                        .arg(panel.stats.bfsNodes).arg(panel.stats.bfsMs)
                        .arg(panel.stats.astarNodes).arg(panel.stats.astarMs)
                     : qsTr("No solution from this position"))
                  : ""
        }

        // Verdict line: same optimal length, but A* usually expands fewer nodes.
        Text {
            visible: panel.stats !== null && panel.stats.solvable
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.textMuted
            font.pixelSize: 11
            text: {
                if (!panel.stats || !panel.stats.solvable)
                    return "";
                var b = panel.stats.bfsNodes;
                var a = panel.stats.astarNodes;
                if (a < b)
                    return qsTr("A* expanded %1 fewer nodes (heuristic focuses the search).")
                           .arg(b - a);
                if (b < a)
                    return qsTr("BFS expanded %1 fewer nodes here.").arg(a - b);
                return qsTr("Both expanded the same number of nodes.");
            }
        }

        Button {
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            text: qsTr("Analyze (BFS vs A*)")
            enabled: !game.solving
            onClicked: game.analyzeLevel()
            contentItem: Text {
                text: parent.text; color: Theme.textPrimary; font.pixelSize: 12
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle { radius: Theme.radius; color: parent.down ? Theme.accent : Theme.surfaceAlt }
        }
    }
}
