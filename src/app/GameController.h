#pragma once

#include "BusModel.h"
#include "LevelManager.h"
#include "Persistence.h"
#include "core/GameState.h"
#include "core/Level.h"
#include "core/Solver.h"

#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <atomic>
#include <cstddef>
#include <vector>

// Bridges the pure C++ game core to QML. Owns the live (immutable) game state,
// the undo history, the boarding clock and the asynchronous solver. All game
// rules live in core::rules; this class only orchestrates state transitions and
// surfaces them to the UI through properties and signals.
class GameController : public QObject {
    Q_OBJECT
    Q_PROPERTY(LevelManager *levels READ levels CONSTANT)
    Q_PROPERTY(Persistence *progress READ progress CONSTANT)
    Q_PROPERTY(BusModel *buses READ buses CONSTANT)
    Q_PROPERTY(int rows READ rows NOTIFY levelChanged)
    Q_PROPERTY(int cols READ cols NOTIFY levelChanged)
    Q_PROPERTY(QString levelName READ levelName NOTIFY levelChanged)
    Q_PROPERTY(QString levelId READ levelId NOTIFY levelChanged)
    Q_PROPERTY(int levelIndex READ levelIndex NOTIFY levelChanged)
    Q_PROPERTY(QVariantList platforms READ platforms NOTIFY platformsChanged)
    Q_PROPERTY(QVariantList queue READ queue NOTIFY queueChanged)
    Q_PROPERTY(int moves READ moves NOTIFY movesChanged)
    Q_PROPERTY(int par READ par NOTIFY levelChanged)
    Q_PROPERTY(qlonglong elapsedMs READ elapsedMs NOTIFY elapsedMsChanged)
    Q_PROPERTY(int status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool generating READ generating NOTIFY generatingChanged)
    Q_PROPERTY(bool generated READ generated NOTIFY levelChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY canUndoChanged)
    Q_PROPERTY(bool solving READ solving NOTIFY solvingChanged)
    Q_PROPERTY(bool autoSolving READ autoSolving NOTIFY autoSolvingChanged)
    Q_PROPERTY(bool autoSolveEnabled READ autoSolveEnabled WRITE setAutoSolveEnabled
                   NOTIFY autoSolveEnabledChanged)
    Q_PROPERTY(bool autoAdvance READ autoAdvance WRITE setAutoAdvance NOTIFY autoAdvanceChanged)
    Q_PROPERTY(int hintBusId READ hintBusId NOTIFY hintChanged)
    Q_PROPERTY(int lastScore READ lastScore NOTIFY statusChanged)

public:
    explicit GameController(LevelManager *levels, Persistence *progress, QObject *parent = nullptr);

    LevelManager *levels() const { return m_levels; }
    Persistence *progress() const { return m_progress; }
    BusModel *buses() const { return m_busModel; }
    int rows() const { return m_state.rows; }
    int cols() const { return m_state.cols; }
    QString levelName() const;
    QString levelId() const;
    int levelIndex() const { return m_levelIndex; }
    QVariantList platforms() const;
    QVariantList queue() const;
    int moves() const { return m_state.moves; }
    int par() const { return m_par; }
    qlonglong elapsedMs() const { return m_elapsedMs; }
    int status() const { return static_cast<int>(m_status); }
    bool busy() const { return m_busy; }
    bool generating() const { return m_generating; }
    bool generated() const { return m_levelIndex < 0 && !m_level.id.empty(); }
    bool canUndo() const { return !m_history.empty(); }
    bool solving() const { return m_solving; }
    bool autoSolving() const { return m_autoSolving; }
    bool autoSolveEnabled() const { return m_autoSolveEnabled; }
    bool autoAdvance() const { return m_autoAdvance; }
    int hintBusId() const { return m_hintBusId; }
    int lastScore() const { return m_lastScore; }

public slots:
    void startLevel(int index);
    // Procedurally generate a solvable level from a seed (async) and start it.
    // `seedText` may be a number or any text (hashed to a seed); empty picks a
    // random seed. Emits generatedLevelReady() / generationFailed() when done.
    void generateLevel(const QString &seedText);
    void restart();
    void undo();
    void tapBus(int busId);
    void requestHint();
    void autoSolve();         // async A* search, then auto-plays the full solution
    void stopAutoSolve();
    void setAutoSolveEnabled(bool enabled); // persistent toggle: solve every level
    void setAutoAdvance(bool enabled);      // persistent toggle: next level on win
    void analyzeLevel();      // async BFS vs A* comparison (report data)
    void cancelSolver();

signals:
    void levelChanged();
    void platformsChanged();
    void queueChanged();
    void movesChanged();
    void elapsedMsChanged();
    void statusChanged();
    void busyChanged();
    void generatingChanged();
    void generatedLevelReady(uint seed);
    void generationFailed();
    void canUndoChanged();
    void solvingChanged();
    void autoSolvingChanged();
    void autoSolveEnabledChanged();
    void autoAdvanceChanged();
    void hintChanged();
    void noSolution();        // solver found no winning sequence from here
    void autoSolveFinished();
    void invalidMove(int busId);
    void won(int score, bool improved);
    void stuck();
    void solverComparison(QVariantMap stats);

private:
    void beginLevel(const core::Level &level, int index);
    void setGenerating(bool generating);
    void setAutoSolving(bool autoSolving);
    void beginExit(int busId);
    void advanceAutoSolve();
    void goToNextLevel();
    void loadState(const core::GameState &state);
    void finalizeExit();
    void refreshDynamic();
    void updateStatus();
    void startClock();
    void stopClock();
    void setBusy(bool busy);
    void setSolving(bool solving);
    void clearHint();

    LevelManager *m_levels;
    Persistence *m_progress;
    BusModel *m_busModel;

    core::Level m_level;
    core::GameState m_state;
    std::vector<core::GameState> m_history;
    int m_levelIndex = -1;
    int m_par = 0;

    core::GameStatus m_status = core::GameStatus::Playing;
    bool m_busy = false;
    int m_pendingBusId = -1;
    int m_lastScore = 0;

    QTimer m_exitTimer;
    QElapsedTimer m_clock;
    QTimer m_clockTimer;
    qlonglong m_elapsedMs = 0;

    // Asynchronous solver.
    bool m_solving = false;
    int m_hintBusId = -1;
    std::atomic_bool m_cancelSolver{false};
    QFutureWatcher<core::SolveResult> m_hintWatcher;
    QFutureWatcher<QVariantMap> m_analyzeWatcher;

    // Automatic full-solution playback.
    bool m_autoSolving = false;
    std::vector<int> m_autoQueue;
    std::size_t m_autoPos = 0;
    QTimer m_autoTimer;
    QFutureWatcher<core::SolveResult> m_solveWatcher;

    // Autopilot toggles.
    bool m_autoSolveEnabled = false;
    bool m_autoAdvance = false;
    QTimer m_advanceTimer; // brief pause on a win before loading the next level

    // Asynchronous procedural generation.
    bool m_generating = false;
    QFutureWatcher<std::optional<core::Level>> m_genWatcher;
};
