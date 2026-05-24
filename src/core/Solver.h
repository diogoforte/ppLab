#pragma once

#include "GameState.h"

#include <atomic>
#include <optional>
#include <vector>

// ---------------------------------------------------------------------------
// Automatic solver / optimisation module (the "team of 3" extra).
//
// Provides two search strategies over the space of game states:
//   * Breadth-first search (BFS) - explores by increasing move count.
//   * A* with an admissible heuristic (number of buses still on the board).
//
// Because every successful move removes exactly one bus, any full solution has
// the same length (= bus count); the search therefore really looks for a valid
// *ordering* that never deadlocks. The two strategies are compared in the
// report (completeness, optimality and node expansion).
//
// The solver is pure logic (no Qt) so it can run on a worker thread driven by
// QtConcurrent. A cancellation flag lets the UI abort a long search.
// ---------------------------------------------------------------------------

namespace core {

enum class SolverStrategy { BFS, AStar };

struct SolveResult {
    bool solved = false;
    bool unsolvable = false;     // search exhausted without finding a goal
    bool cancelled = false;
    bool aborted = false;        // node budget exceeded
    std::vector<int> moves;      // ordered bus ids to tap
    int expandedNodes = 0;
};

class Solver {
public:
    explicit Solver(int nodeBudget = 200000) : m_nodeBudget(nodeBudget) {}

    SolveResult solve(const GameState &start, SolverStrategy strategy,
                      const std::atomic_bool *cancel = nullptr) const;

    // Convenience: return the first move of an optimal solution, if any.
    std::optional<int> hint(const GameState &start,
                            SolverStrategy strategy = SolverStrategy::AStar,
                            const std::atomic_bool *cancel = nullptr) const;

private:
    SolveResult solveBfs(const GameState &start, const std::atomic_bool *cancel) const;
    SolveResult solveAStar(const GameState &start, const std::atomic_bool *cancel) const;

    int m_nodeBudget;
};

} // namespace core
