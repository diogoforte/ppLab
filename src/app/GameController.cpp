#include "GameController.h"

#include "LevelManager.h"
#include "Persistence.h"
#include "core/LevelGenerator.h"
#include "core/Rules.h"

#include <QRandomGenerator>
#include <QtConcurrent>

#include <optional>

namespace {
constexpr int kExitAnimationMs = 320;
constexpr int kClockTickMs = 100;
constexpr int kAutoSolveStepMs = 220; // pause between auto-played moves
constexpr int kAutoAdvanceMs = 1100;  // pause on a win before the next level
} // namespace

GameController::GameController(LevelManager *levels, Persistence *progress, QObject *parent)
    : QObject(parent), m_levels(levels), m_progress(progress),
      m_busModel(new BusModel(this)) {
    m_exitTimer.setSingleShot(true);
    m_exitTimer.setInterval(kExitAnimationMs);
    connect(&m_exitTimer, &QTimer::timeout, this, &GameController::finalizeExit);

    m_clockTimer.setInterval(kClockTickMs);
    connect(&m_clockTimer, &QTimer::timeout, this, [this]() {
        m_elapsedMs = m_clock.elapsed();
        emit elapsedMsChanged();
    });

    m_autoTimer.setSingleShot(true);
    m_autoTimer.setInterval(kAutoSolveStepMs);
    connect(&m_autoTimer, &QTimer::timeout, this, &GameController::advanceAutoSolve);

    m_advanceTimer.setSingleShot(true);
    m_advanceTimer.setInterval(kAutoAdvanceMs);
    connect(&m_advanceTimer, &QTimer::timeout, this, &GameController::goToNextLevel);

    connect(&m_hintWatcher, &QFutureWatcher<core::SolveResult>::finished, this, [this]() {
        setSolving(false);
        const core::SolveResult res = m_hintWatcher.result();
        if (res.solved && !res.moves.empty()) {
            m_hintBusId = res.moves.front();
            m_busModel->setHint(m_hintBusId);
            emit hintChanged();
        } else if (!res.cancelled) {
            emit noSolution();
        }
    });

    connect(&m_solveWatcher, &QFutureWatcher<core::SolveResult>::finished, this, [this]() {
        setSolving(false);
        const core::SolveResult res = m_solveWatcher.result();
        if (res.cancelled)
            return;
        if (!res.solved || res.moves.empty()) {
            emit noSolution();
            return;
        }
        m_autoQueue = res.moves;
        m_autoPos = 0;
        setAutoSolving(true);
        advanceAutoSolve();
    });

    connect(&m_analyzeWatcher, &QFutureWatcher<QVariantMap>::finished, this, [this]() {
        setSolving(false);
        emit solverComparison(m_analyzeWatcher.result());
    });

    connect(&m_genWatcher, &QFutureWatcher<std::optional<core::Level>>::finished, this, [this]() {
        setGenerating(false);
        const std::optional<core::Level> level = m_genWatcher.result();
        if (!level) {
            emit generationFailed();
            return;
        }
        beginLevel(*level, -1);
        uint seed = 0;
        const QString id = QString::fromStdString(level->id);
        const auto dash = id.lastIndexOf(QLatin1Char('-'));
        if (dash >= 0)
            seed = id.mid(dash + 1).toUInt();
        emit generatedLevelReady(seed);
    });
}

QString GameController::levelName() const {
    return QString::fromStdString(m_level.name);
}

QString GameController::levelId() const {
    return QString::fromStdString(m_level.id);
}

QVariantList GameController::platforms() const {
    QVariantList list;
    for (const auto &slot : m_state.platforms) {
        QVariantMap m;
        if (slot) {
            m.insert(QStringLiteral("occupied"), true);
            m.insert(QStringLiteral("colorName"), QString::fromLatin1(core::toString(slot->color)));
            m.insert(QStringLiteral("capacity"), slot->capacity);
            m.insert(QStringLiteral("loaded"), slot->loaded);
        } else {
            m.insert(QStringLiteral("occupied"), false);
            m.insert(QStringLiteral("colorName"), QStringLiteral("none"));
            m.insert(QStringLiteral("capacity"), 0);
            m.insert(QStringLiteral("loaded"), 0);
        }
        list.append(m);
    }
    return list;
}

QVariantList GameController::queue() const {
    QVariantList list;
    for (core::Color c : m_state.queue)
        list.append(QString::fromLatin1(core::toString(c)));
    return list;
}

void GameController::loadState(const core::GameState &state) {
    m_state = state;
    m_busModel->setBuses(m_state.buses);
    refreshDynamic();
    emit movesChanged();
}

void GameController::startLevel(int index) {
    if (!m_levels)
        return;
    auto level = m_levels->levelAt(index);
    if (!level)
        return;
    beginLevel(*level, index);
}

void GameController::beginLevel(const core::Level &level, int index) {
    cancelSolver();
    m_advanceTimer.stop();
    m_exitTimer.stop();
    m_busy = false;
    m_pendingBusId = -1;

    m_level = level;
    m_levelIndex = index;
    m_history.clear();
    m_par = static_cast<int>(m_level.buses.size());
    m_lastScore = 0;
    clearHint();

    loadState(m_level.initialState());

    m_status = core::GameStatus::Playing;
    startClock();

    emit levelChanged();
    emit canUndoChanged();
    emit busyChanged();
    emit statusChanged();

    // Autopilot: if the auto-solve toggle is on, immediately solve this level.
    if (m_autoSolveEnabled)
        autoSolve();
}

void GameController::generateLevel(const QString &seedText) {
    if (m_generating)
        return;

    // Resolve the seed: a plain number is used verbatim; any other text is
    // hashed; an empty string yields a fresh random seed.
    uint seed = 0;
    const QString trimmed = seedText.trimmed();
    if (trimmed.isEmpty()) {
        seed = QRandomGenerator::global()->generate();
    } else {
        bool ok = false;
        const qulonglong n = trimmed.toULongLong(&ok);
        seed = ok ? static_cast<uint>(n)
                  : static_cast<uint>(qHash(trimmed));
    }

    setGenerating(true);
    auto future = QtConcurrent::run([seed]() {
        unsigned int used = seed;
        return core::LevelGenerator::generateResilient(seed, &used);
    });
    m_genWatcher.setFuture(future);
}

void GameController::setGenerating(bool generating) {
    if (m_generating == generating)
        return;
    m_generating = generating;
    emit generatingChanged();
}

void GameController::restart() {
    // Works for both catalogue levels and generated ones (which have no
    // catalogue index). A level is loaded as soon as m_level has buses.
    if (m_level.buses.empty())
        return;
    cancelSolver();
    m_advanceTimer.stop();
    m_exitTimer.stop();
    setBusy(false);
    m_pendingBusId = -1;
    m_history.clear();
    clearHint();

    loadState(m_level.initialState());
    m_status = core::GameStatus::Playing;
    startClock();

    emit canUndoChanged();
    emit statusChanged();

    if (m_autoSolveEnabled)
        autoSolve();
}

void GameController::undo() {
    if (m_busy || m_history.empty())
        return;
    cancelSolver();
    m_advanceTimer.stop();
    clearHint();

    core::GameState prev = m_history.back();
    m_history.pop_back();
    loadState(prev);

    m_status = core::GameStatus::Playing;
    if (!m_clockTimer.isActive())
        m_clockTimer.start();

    emit canUndoChanged();
    emit statusChanged();
}

void GameController::tapBus(int busId) {
    // Ignore manual taps while the solver is auto-playing a solution.
    if (m_busy || m_autoSolving || m_status != core::GameStatus::Playing)
        return;

    if (!core::rules::canExit(m_state, busId)) {
        emit invalidMove(busId);
        return;
    }

    beginExit(busId);
}

void GameController::beginExit(int busId) {
    clearHint();
    setBusy(true);
    m_pendingBusId = busId;
    m_busModel->setExiting(busId, true);
    m_exitTimer.start();
}

void GameController::finalizeExit() {
    const int busId = m_pendingBusId;
    m_pendingBusId = -1;
    if (busId < 0) {
        setBusy(false);
        return;
    }

    auto next = core::rules::applyMove(m_state, busId);
    if (!next) {
        m_busModel->setExiting(busId, false);
        setBusy(false);
        setAutoSolving(false);
        return;
    }

    m_history.push_back(m_state);
    m_state = std::move(*next);
    m_busModel->removeBusById(busId);
    refreshDynamic();
    emit movesChanged();
    emit canUndoChanged();

    setBusy(false);
    updateStatus();

    // Continue (or end) automatic playback once the exit animation has settled.
    if (m_autoSolving) {
        if (m_status == core::GameStatus::Playing)
            m_autoTimer.start(); // advanceAutoSolve plays the next move / detects the end
        else
            setAutoSolving(false); // level ended (won or stuck) during playback
    }
}

void GameController::refreshDynamic() {
    emit platformsChanged();
    emit queueChanged();
}

void GameController::updateStatus() {
    const core::GameStatus s = core::rules::status(m_state);
    if (s == m_status && s == core::GameStatus::Playing)
        return;

    m_status = s;
    if (s == core::GameStatus::Won) {
        stopClock();
        m_lastScore = core::rules::computeScore(m_state.moves, m_elapsedMs, m_par);
        bool improved = false;
        if (m_progress)
            improved = m_progress->recordResult(levelId(), m_state.moves, m_elapsedMs, m_lastScore);
        emit statusChanged();
        emit won(m_lastScore, improved);
        if (m_levels)
            m_levels->refresh();
        // Auto-advance: briefly show the win, then load the next level.
        if (m_autoAdvance)
            m_advanceTimer.start();
        return;
    }
    if (s == core::GameStatus::Stuck) {
        stopClock();
        emit statusChanged();
        emit stuck();
        return;
    }
    emit statusChanged();
}

void GameController::startClock() {
    m_elapsedMs = 0;
    emit elapsedMsChanged();
    m_clock.restart();
    m_clockTimer.start();
}

void GameController::stopClock() {
    m_clockTimer.stop();
    m_elapsedMs = m_clock.elapsed();
    emit elapsedMsChanged();
}

void GameController::setBusy(bool busy) {
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void GameController::setSolving(bool solving) {
    if (m_solving == solving)
        return;
    m_solving = solving;
    emit solvingChanged();
}

void GameController::clearHint() {
    if (m_hintBusId != -1) {
        m_hintBusId = -1;
        emit hintChanged();
    }
    m_busModel->setHint(-1);
}

void GameController::requestHint() {
    if (m_solving || m_busy || m_autoSolving || m_status != core::GameStatus::Playing)
        return;

    setSolving(true);
    m_cancelSolver.store(false);
    const core::GameState snapshot = m_state;
    auto *cancel = &m_cancelSolver;
    auto future = QtConcurrent::run([snapshot, cancel]() {
        core::Solver solver;
        return solver.solve(snapshot, core::SolverStrategy::AStar, cancel);
    });
    m_hintWatcher.setFuture(future);
}

void GameController::autoSolve() {
    if (m_solving || m_busy || m_autoSolving || m_status != core::GameStatus::Playing)
        return;

    clearHint();
    setSolving(true);
    m_cancelSolver.store(false);
    const core::GameState snapshot = m_state;
    auto *cancel = &m_cancelSolver;
    auto future = QtConcurrent::run([snapshot, cancel]() {
        core::Solver solver;
        return solver.solve(snapshot, core::SolverStrategy::AStar, cancel);
    });
    m_solveWatcher.setFuture(future);
}

void GameController::advanceAutoSolve() {
    if (!m_autoSolving)
        return;
    if (m_status != core::GameStatus::Playing || m_autoPos >= m_autoQueue.size()) {
        const bool finished = m_autoPos >= m_autoQueue.size();
        setAutoSolving(false);
        if (finished)
            emit autoSolveFinished();
        return;
    }

    const int busId = m_autoQueue[m_autoPos++];
    // The plan was computed from the current position, so it should always be
    // applicable; bail out defensively if the board no longer matches.
    if (!core::rules::canExit(m_state, busId)) {
        setAutoSolving(false);
        return;
    }
    beginExit(busId);
}

void GameController::stopAutoSolve() {
    m_autoTimer.stop();
    if (m_solving)
        m_cancelSolver.store(true);
    setAutoSolving(false);
}

void GameController::setAutoSolving(bool autoSolving) {
    if (m_autoSolving == autoSolving)
        return;
    m_autoSolving = autoSolving;
    if (!m_autoSolving) {
        m_autoQueue.clear();
        m_autoPos = 0;
        m_autoTimer.stop();
    }
    emit autoSolvingChanged();
}

void GameController::setAutoSolveEnabled(bool enabled) {
    if (m_autoSolveEnabled == enabled)
        return;
    m_autoSolveEnabled = enabled;
    emit autoSolveEnabledChanged();

    if (enabled) {
        // Kick off straight away if we are sitting on a playable board.
        if (m_status == core::GameStatus::Playing && !m_busy && !m_solving && !m_autoSolving)
            autoSolve();
    } else {
        stopAutoSolve();
    }
}

void GameController::setAutoAdvance(bool enabled) {
    if (m_autoAdvance == enabled)
        return;
    m_autoAdvance = enabled;
    emit autoAdvanceChanged();

    // If we are already on a finished (won) board, advance now.
    if (enabled && m_status == core::GameStatus::Won)
        m_advanceTimer.start();
}

void GameController::goToNextLevel() {
    if (m_status != core::GameStatus::Won)
        return;

    // Generated levels have no catalogue index: roll a fresh random one.
    if (generated()) {
        generateLevel(QString());
        return;
    }
    if (!m_levels)
        return;

    const int count = m_levels->count();
    if (count <= 0)
        return;
    const int next = m_levelIndex + 1;
    // Wrap around so the autopilot keeps running through the whole catalogue.
    startLevel(next < count ? next : 0);
}

void GameController::analyzeLevel() {
    if (m_solving || m_autoSolving)
        return;
    setSolving(true);
    m_cancelSolver.store(false);
    const core::GameState snapshot = m_state;
    auto *cancel = &m_cancelSolver;

    auto future = QtConcurrent::run([snapshot, cancel]() {
        core::Solver solver;
        QElapsedTimer t;

        t.start();
        const core::SolveResult bfs = solver.solve(snapshot, core::SolverStrategy::BFS, cancel);
        const qint64 bfsMs = t.elapsed();

        t.restart();
        const core::SolveResult astar = solver.solve(snapshot, core::SolverStrategy::AStar, cancel);
        const qint64 astarMs = t.elapsed();

        QVariantMap m;
        m.insert(QStringLiteral("solvable"), bfs.solved);
        m.insert(QStringLiteral("solutionLength"),
                 bfs.solved ? static_cast<int>(bfs.moves.size()) : 0);
        m.insert(QStringLiteral("bfsNodes"), bfs.expandedNodes);
        m.insert(QStringLiteral("bfsMs"), static_cast<double>(bfsMs));
        m.insert(QStringLiteral("astarNodes"), astar.expandedNodes);
        m.insert(QStringLiteral("astarMs"), static_cast<double>(astarMs));
        return m;
    });
    m_analyzeWatcher.setFuture(future);
}

void GameController::cancelSolver() {
    if (m_autoSolving)
        setAutoSolving(false);
    if (!m_solving)
        return;
    m_cancelSolver.store(true);
}
