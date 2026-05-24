#include "Solver.h"

#include "Rules.h"

#include <queue>
#include <unordered_set>

namespace core {

namespace {

bool isCancelled(const std::atomic_bool *cancel) {
    return cancel && cancel->load();
}

// Admissible, consistent heuristic: at least one move per remaining bus.
int heuristic(const GameState &state) {
    return static_cast<int>(state.buses.size());
}

} // namespace

SolveResult Solver::solveBfs(const GameState &start, const std::atomic_bool *cancel) const {
    SolveResult result;

    struct Node {
        GameState state;
        std::vector<int> path;
    };

    std::queue<Node> frontier;
    std::unordered_set<std::string> visited;

    frontier.push({start, {}});
    visited.insert(start.key());

    while (!frontier.empty()) {
        if (isCancelled(cancel)) {
            result.cancelled = true;
            return result;
        }
        if (result.expandedNodes >= m_nodeBudget) {
            result.aborted = true;
            return result;
        }

        Node node = std::move(frontier.front());
        frontier.pop();
        ++result.expandedNodes;

        if (rules::isWon(node.state)) {
            result.solved = true;
            result.moves = std::move(node.path);
            return result;
        }
        if (rules::isStuck(node.state))
            continue;

        for (int busId : rules::exitableBuses(node.state)) {
            auto next = rules::applyMove(node.state, busId);
            if (!next)
                continue;
            if (!visited.insert(next->key()).second)
                continue;
            Node child{std::move(*next), node.path};
            child.path.push_back(busId);
            frontier.push(std::move(child));
        }
    }

    result.unsolvable = true;
    return result;
}

SolveResult Solver::solveAStar(const GameState &start, const std::atomic_bool *cancel) const {
    SolveResult result;

    struct Node {
        GameState state;
        std::vector<int> path;
        int f; // g + h, where g == path.size()
        std::string key; // cached so it is computed exactly once per state
    };
    struct Compare {
        bool operator()(const Node &a, const Node &b) const { return a.f > b.f; }
    };

    std::priority_queue<Node, std::vector<Node>, Compare> frontier;
    std::unordered_set<std::string> visited;

    frontier.push({start, {}, heuristic(start), start.key()});

    while (!frontier.empty()) {
        if (isCancelled(cancel)) {
            result.cancelled = true;
            return result;
        }
        if (result.expandedNodes >= m_nodeBudget) {
            result.aborted = true;
            return result;
        }

        Node node = frontier.top();
        frontier.pop();

        // Lazy deletion: a state can be queued more than once; skip duplicates.
        if (!visited.insert(node.key).second)
            continue;
        ++result.expandedNodes;

        if (rules::isWon(node.state)) {
            result.solved = true;
            result.moves = std::move(node.path);
            return result;
        }
        if (rules::isStuck(node.state))
            continue;

        for (int busId : rules::exitableBuses(node.state)) {
            auto next = rules::applyMove(node.state, busId);
            if (!next)
                continue;
            std::string childKey = next->key();
            if (visited.count(childKey))
                continue;
            Node child;
            child.path = node.path;
            child.path.push_back(busId);
            child.f = static_cast<int>(child.path.size()) + heuristic(*next);
            child.state = std::move(*next);
            child.key = std::move(childKey);
            frontier.push(std::move(child));
        }
    }

    result.unsolvable = true;
    return result;
}

SolveResult Solver::solve(const GameState &start, SolverStrategy strategy,
                          const std::atomic_bool *cancel) const {
    return strategy == SolverStrategy::BFS ? solveBfs(start, cancel)
                                           : solveAStar(start, cancel);
}

std::optional<int> Solver::hint(const GameState &start, SolverStrategy strategy,
                                const std::atomic_bool *cancel) const {
    const SolveResult r = solve(start, strategy, cancel);
    if (r.solved && !r.moves.empty())
        return r.moves.front();
    return std::nullopt;
}

} // namespace core
