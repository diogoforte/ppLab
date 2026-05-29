#include <QtTest>

#include "core/GameState.h"
#include "core/Rules.h"
#include "core/Solver.h"

using namespace core;

namespace {
Bus mkBus(int id, Color color, int capacity, Direction dir, int row, int col) {
    Bus b{};
    b.id = id;
    b.color = color;
    b.capacity = capacity;
    b.direction = dir;
    b.row = row;
    b.col = col;
    return b;
}
} // namespace

class TstSolver : public QObject {
    Q_OBJECT
private slots:
    void solvesOrderedExit();
    void detectsUnsolvable();
    void bfsAndAStarAgree();
    void hintReturnsFirstMove();
    void fullSequenceWins();
};

// Two red buses in a row; the rear one is blocked until the front one exits.
static GameState chainState() {
    GameState s;
    s.rows = 1;
    s.cols = 6;
    s.platforms.assign(2, std::nullopt);
    s.buses.push_back(mkBus(1, Color::Red, 4, Direction::Right, 0, 0)); // (0,0)(0,1)
    s.buses.push_back(mkBus(2, Color::Red, 4, Direction::Right, 0, 2)); // (0,2)(0,3)
    s.queue = std::vector<Color>(8, Color::Red);
    return s;
}

void TstSolver::solvesOrderedExit() {
    Solver solver;
    const SolveResult r = solver.solve(chainState(), SolverStrategy::BFS);
    QVERIFY(r.solved);
    QCOMPARE(static_cast<int>(r.moves.size()), 2);
    // Bus 2 (ahead) must leave before bus 1.
    QCOMPARE(r.moves.front(), 2);
}

void TstSolver::detectsUnsolvable() {
    GameState s;
    s.rows = 1;
    s.cols = 4;
    s.platforms.assign(2, std::nullopt);
    s.buses.push_back(mkBus(1, Color::Red, 4, Direction::Right, 0, 0));
    s.buses.push_back(mkBus(2, Color::Blue, 4, Direction::Left, 0, 2)); // head-on
    s.queue = {Color::Red, Color::Red, Color::Red, Color::Red,
               Color::Blue, Color::Blue, Color::Blue, Color::Blue};

    Solver solver;
    const SolveResult r = solver.solve(s, SolverStrategy::AStar);
    QVERIFY(!r.solved);
    QVERIFY(r.unsolvable);
}

void TstSolver::bfsAndAStarAgree() {
    Solver solver;
    const SolveResult bfs = solver.solve(chainState(), SolverStrategy::BFS);
    const SolveResult astar = solver.solve(chainState(), SolverStrategy::AStar);
    QVERIFY(bfs.solved);
    QVERIFY(astar.solved);
    // Every successful move removes one bus, so the solution lengths match.
    QCOMPARE(bfs.moves.size(), astar.moves.size());
}

void TstSolver::hintReturnsFirstMove() {
    Solver solver;
    const auto hint = solver.hint(chainState(), SolverStrategy::AStar);
    QVERIFY(hint.has_value());
    QCOMPARE(*hint, 2);
}

// Replaying the entire returned move sequence must clear the level: this is the
// guarantee the auto-solver relies on when it plays the plan move by move.
void TstSolver::fullSequenceWins() {
    Solver solver;
    const SolveResult r = solver.solve(chainState(), SolverStrategy::AStar);
    QVERIFY(r.solved);

    GameState s = chainState();
    for (int busId : r.moves) {
        auto next = rules::applyMove(s, busId);
        QVERIFY2(next.has_value(), "every planned move must be applicable in order");
        s = std::move(*next);
    }
    QVERIFY(rules::isWon(s));
}

QTEST_GUILESS_MAIN(TstSolver)
#include "tst_solver.moc"
