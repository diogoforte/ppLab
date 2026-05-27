pragma Singleton
import QtQuick

// Centralised palette and metrics. Declared as a QML singleton so every
// component shares one source of truth for colours and spacing.
QtObject {
    id: theme

    // Backgrounds / surfaces.
    readonly property color background: "#101826"
    readonly property color surface: "#1B2436"
    readonly property color surfaceAlt: "#243049"
    readonly property color boardCell: "#EDEFF4"
    readonly property color boardCellAlt: "#E2E6EE"
    readonly property color boardLine: "#C7CDDA"
    readonly property color textPrimary: "#F4F6FB"
    readonly property color textMuted: "#9AA6BF"
    readonly property color accent: "#2F80ED"
    readonly property color danger: "#E5443B"
    readonly property color success: "#36A84B"
    readonly property color hint: "#FFD23F"

    // Spacing scale.
    readonly property int gap: 8
    readonly property int pad: 16
    readonly property int radius: 12

    // Maps a logical bus/passenger colour name to a fill and a darker edge.
    function fill(name) {
        switch (name) {
        case "red": return "#E5443B";
        case "blue": return "#2F6BE0";
        case "green": return "#36A84B";
        case "yellow": return "#F2B705";
        case "purple": return "#9B3FB8";
        case "orange": return "#EF7F1A";
        case "cyan": return "#1FA9BD";
        case "pink": return "#E368A0";
        default: return "#7A8699";
        }
    }

    function edge(name) {
        switch (name) {
        case "red": return "#B22B24";
        case "blue": return "#1E49A8";
        case "green": return "#247A36";
        case "yellow": return "#C28F00";
        case "purple": return "#6F2A85";
        case "orange": return "#B85C0A";
        case "cyan": return "#147A89";
        case "pink": return "#B24578";
        default: return "#55606F";
        }
    }

    function formatTime(ms) {
        var totalSeconds = Math.floor(ms / 1000);
        var minutes = Math.floor(totalSeconds / 60);
        var seconds = totalSeconds % 60;
        var tenths = Math.floor((ms % 1000) / 100);
        return (minutes < 10 ? "0" : "") + minutes + ":" +
               (seconds < 10 ? "0" : "") + seconds + "." + tenths;
    }
}
