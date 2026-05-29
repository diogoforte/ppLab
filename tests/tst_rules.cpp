#include <QtTest>

#include "core/GameState.h"
#include "core/Level.h"
#include "core/Rules.h"

using namespace core;

namespace {

// Helper to build a bus quickly.
Bus mkBus(int id, Color color, int capacity, Direction dir, int row, int col) {
    Bus b;
    b.id = id;
    b.color = color;
    b.capacity = capacity;
    b.direction = dir;
    b.row = row;
    b.col = col;
    return b;
}

} // namespace

class TstRules : public QObject {
    Q_OBJECT
private slots:
    void busGeometry();
    void pathClearAndBlocking();
    void applyMoveBoardsAndWins();
    void gridlockIsStuck();
    void noFreePlatformIsStuck();
    void scoreIsMonotonic();
    void levelValidation();
};

void TstRules::busGeometry() {
    Bus h = mkBus(1, Color::Red, 8, Direction::Right, 2, 1); // length 4
    QCOMPARE(h.length(), 4);
    QVERIFY(h.horizontal());
    QCOMPARE(h.lastCol(), 4);
    QCOMPARE(h.lastRow(), 2);
    QVERIFY(h.covers(2, 3));
    QVERIFY(!h.covers(3, 3));

    Bus v = mkBus(2, Color::Blue, 6, Direction::Up, 0, 5); // length 3, vertical
    QVERIFY(!v.horizontal());
    QCOMPARE(v.lastRow(), 2);
    QCOMPARE(v.lastCol(), 5);
}

void TstRules::pathClearAndBlocking() {
    GameState s;
    s.rows = 1;
    s.cols = 4;
    s.platforms.assign(2, std::nullopt);
    s.buses.push_back(mkBus(1, Color::Red, 4, Direction::Right, 0, 0)); // (0,0)(0,1)

    QVERIFY(rules::pathClear(s, s.buses[0])); // (0,2)(0,3) empty

    // Add a blocker ahead.
    s.buses.push_back(mkBus(2, Color::Blue, 4, Direction::Left, 0, 2)); // (0,2)(0,3)
    QVERIFY(!rules::pathClear(s, s.buses[0]));
    QVERIFY(!rules::pathClear(s, s.buses[1])); // head-on, both blocked
    QVERIFY(rules::exitableBuses(s).empty());
}

void TstRules::applyMoveBoardsAndWins() {
    GameState s;
    s.rows = 1;
    s.cols = 4;
    s.platforms.assign(1, std::nullopt);
    s.buses.push_back(mkBus(1, Color::Red, 4, Direction::Right, 0, 0));
    s.queue = {Color::Red, Color::Red, Color::Red, Color::Red};

    QVERIFY(rules::canExit(s, 1));
    auto next = rules::applyMove(s, 1);
    QVERIFY(next.has_value());

    // The bus boarded all four passengers and departed: everything is clear.
    QVERIFY(next->buses.empty());
    QVERIFY(next->queue.empty());
    QCOMPARE(next->freePlatformCount(), 1);
    QCOMPARE(next->moves, 1);
    QVERIFY(rules::isWon(*next));
    QCOMPARE(rules::status(*next), GameStatus::Won);
}

void TstRules::gridlockIsStuck() {
    GameState s;
    s.rows = 1;
    s.cols = 4;
    s.platforms.assign(2, std::nullopt);
    s.buses.push_back(mkBus(1, Color::Red, 4, Direction::Right, 0, 0));
    s.buses.push_back(mkBus(2, Color::Blue, 4, Direction::Left, 0, 2));
    s.queue = {Color::Red, Color::Red, Color::Red, Color::Red,
               Color::Blue, Color::Blue, Color::Blue, Color::Blue};

    QVERIFY(rules::exitableBuses(s).empty());
    QVERIFY(rules::isStuck(s));
    QCOMPARE(rules::status(s), GameStatus::Stuck);
}

void TstRules::noFreePlatformIsStuck() {
    GameState s;
    s.rows = 1;
    s.cols = 4;
    // The single platform is occupied by a bus that can never fill (no matching
    // passengers), so no bus can leave the board.
    s.platforms.assign(1, BoardingBus{99, Color::Green, 4, 1});
    s.buses.push_back(mkBus(1, Color::Red, 4, Direction::Right, 0, 0));
    s.queue = {Color::Red, Color::Red, Color::Red, Color::Red};

    QCOMPARE(s.firstFreePlatform(), -1);
    QVERIFY(!rules::canExit(s, 1));
    QVERIFY(rules::isStuck(s));
}

void TstRules::scoreIsMonotonic() {
    // Faster and fewer wasted moves must never score lower.
    const int fast = rules::computeScore(5, 1000, 5);
    const int slow = rules::computeScore(5, 50000, 5);
    QVERIFY(fast > slow);

    const int clean = rules::computeScore(5, 1000, 5);
    const int wasteful = rules::computeScore(8, 1000, 5);
    QVERIFY(clean > wasteful);
    QVERIFY(rules::computeScore(5, 999999999LL, 5) >= 0);
}

void TstRules::levelValidation() {
    Level good;
    good.id = "t";
    good.rows = 1;
    good.cols = 4;
    good.platforms = 1;
    good.buses.push_back(mkBus(1, Color::Red, 4, Direction::Right, 0, 0));
    good.queue = {Color::Red, Color::Red, Color::Red, Color::Red};
    std::string err;
    QVERIFY2(good.validate(&err), err.c_str());

    Level unbalanced = good;
    unbalanced.queue = {Color::Red, Color::Red}; // 2 passengers, 4 seats
    QVERIFY(!unbalanced.validate());

    Level outside = good;
    outside.buses[0] = mkBus(1, Color::Red, 12, Direction::Right, 0, 0); // length 6 > 4 cols
    QVERIFY(!outside.validate());
}

QTEST_GUILESS_MAIN(TstRules)
#include "tst_rules.moc"
