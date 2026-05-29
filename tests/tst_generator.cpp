#include <QtTest>

#include "core/Level.h"
#include "core/LevelGenerator.h"
#include "core/Solver.h"

using namespace core;

class TstGenerator : public QObject {
    Q_OBJECT
private slots:
    void generatesSolvableLevel();
    void isDeterministicForSeed();
    void differentSeedsDiffer();
    void manySeedsAlwaysSolvable();
};

void TstGenerator::generatesSolvableLevel() {
    const auto level = LevelGenerator::generate(1234u);
    QVERIFY(level.has_value());

    std::string err;
    QVERIFY2(level->validate(&err), err.c_str());
    QVERIFY(level->buses.size() >= 4);

    Solver solver;
    const SolveResult r = solver.solve(level->initialState(), SolverStrategy::BFS);
    QVERIFY(r.solved);
}

void TstGenerator::isDeterministicForSeed() {
    const auto a = LevelGenerator::generate(42u);
    const auto b = LevelGenerator::generate(42u);
    QVERIFY(a.has_value());
    QVERIFY(b.has_value());
    QCOMPARE(a->buses.size(), b->buses.size());
    QCOMPARE(a->queue.size(), b->queue.size());
    QCOMPARE(a->buses, b->buses); // Bus has operator==
    QCOMPARE(a->id, b->id);
}

void TstGenerator::differentSeedsDiffer() {
    const auto a = LevelGenerator::generate(1u);
    const auto b = LevelGenerator::generate(2u);
    QVERIFY(a.has_value());
    QVERIFY(b.has_value());
    QVERIFY(a->id != b->id);
}

void TstGenerator::manySeedsAlwaysSolvable() {
    for (unsigned int seed = 0; seed < 12; ++seed) {
        unsigned int used = seed;
        const auto level = LevelGenerator::generateResilient(seed, &used);
        QVERIFY2(level.has_value(), qPrintable(QStringLiteral("seed %1").arg(seed)));
        Solver solver;
        const SolveResult r = solver.solve(level->initialState(), SolverStrategy::BFS);
        QVERIFY2(r.solved, qPrintable(QStringLiteral("seed %1 unsolvable").arg(used)));
    }
}

QTEST_GUILESS_MAIN(TstGenerator)
#include "tst_generator.moc"
