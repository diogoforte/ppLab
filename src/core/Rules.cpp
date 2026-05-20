#include "Rules.h"

#include <algorithm>

namespace core::rules {

bool cellFree(const GameState &state, int r, int c, int exceptId) {
    if (r < 0 || c < 0 || r >= state.rows || c >= state.cols)
        return false;
    for (const Bus &b : state.buses) {
        if (b.id == exceptId)
            continue;
        if (b.covers(r, c))
            return false;
    }
    return true;
}

bool pathClear(const GameState &state, const Bus &bus) {
    const Step s = stepFor(bus.direction);
    // Start from the cell immediately in front of the bus's leading edge.
    int r = bus.row;
    int c = bus.col;
    switch (bus.direction) {
    case Direction::Up:    r = bus.row - 1;       c = bus.col;        break;
    case Direction::Down:  r = bus.lastRow() + 1; c = bus.col;        break;
    case Direction::Left:  r = bus.row;           c = bus.col - 1;    break;
    case Direction::Right: r = bus.row;           c = bus.lastCol() + 1; break;
    }

    // Walk towards the edge; every cell along the way must be empty.
    while (r >= 0 && c >= 0 && r < state.rows && c < state.cols) {
        if (!cellFree(state, r, c, bus.id))
            return false;
        r += s.dRow;
        c += s.dCol;
    }
    return true;
}

bool canExit(const GameState &state, int busId) {
    const Bus *bus = state.findBus(busId);
    if (!bus)
        return false;
    if (state.firstFreePlatform() < 0)
        return false;
    return pathClear(state, *bus);
}

std::vector<int> exitableBuses(const GameState &state) {
    std::vector<int> ids;
    // No bus can leave without a free platform; check once up front.
    if (state.firstFreePlatform() < 0)
        return ids;
    ids.reserve(state.buses.size());
    for (const Bus &b : state.buses) {
        if (pathClear(state, b))
            ids.push_back(b.id);
    }
    return ids;
}

GameState resolveBoarding(GameState state) {
    bool changed = true;
    while (changed) {
        changed = false;

        // 1) Depart every bus that has filled up, freeing its platform.
        for (auto &slot : state.platforms) {
            if (slot && slot->full()) {
                slot.reset();
                changed = true;
            }
        }

        if (state.queue.empty())
            break;

        // 2) The front passenger boards a matching bus if one is available.
        const Color front = state.queue.front();
        int target = -1;
        for (std::size_t i = 0; i < state.platforms.size(); ++i) {
            const auto &slot = state.platforms[i];
            if (slot && slot->color == front && !slot->full()) {
                target = static_cast<int>(i);
                break;
            }
        }
        if (target >= 0) {
            state.platforms[static_cast<std::size_t>(target)]->loaded += 1;
            state.queue.erase(state.queue.begin());
            changed = true;
        }
    }
    return state;
}

std::optional<GameState> applyMove(const GameState &state, int busId) {
    const int idx = state.indexOfBus(busId);
    if (idx < 0)
        return std::nullopt;

    const Bus bus = state.buses[static_cast<std::size_t>(idx)];
    if (!pathClear(state, bus))
        return std::nullopt;

    const int platform = state.firstFreePlatform();
    if (platform < 0)
        return std::nullopt;

    GameState next = state;
    next.buses.erase(next.buses.begin() + idx);
    next.platforms[static_cast<std::size_t>(platform)] =
        BoardingBus{bus.id, bus.color, bus.capacity, 0};
    next.moves += 1;

    return resolveBoarding(std::move(next));
}

bool isWon(const GameState &state) {
    if (!state.buses.empty() || !state.queue.empty())
        return false;
    return state.freePlatformCount() == static_cast<int>(state.platforms.size());
}

bool isStuck(const GameState &state) {
    if (isWon(state))
        return false;

    if (!state.buses.empty()) {
        const bool platformFree = state.firstFreePlatform() >= 0;
        const bool anyExitable = !exitableBuses(state).empty();
        return !(platformFree && anyExitable);
    }

    // No buses left on the board but the level is not won: leftover passengers
    // or boarding buses can never be served.
    return true;
}

GameStatus status(const GameState &state) {
    if (isWon(state))
        return GameStatus::Won;
    if (isStuck(state))
        return GameStatus::Stuck;
    return GameStatus::Playing;
}

int computeScore(int moves, long long elapsedMs, int par) {
    constexpr int kBase = 10000;
    const long long timePenalty = elapsedMs / 100;          // 1 point per 0.1s
    const int wasted = std::max(0, moves - par);            // mis-taps if counted
    const int wastePenalty = wasted * 250;
    const long long score = kBase - timePenalty - wastePenalty;
    return static_cast<int>(std::max<long long>(0, score));
}

} // namespace core::rules
