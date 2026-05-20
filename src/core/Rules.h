#pragma once

#include "GameState.h"
#include "Types.h"

#include <optional>
#include <vector>

// ---------------------------------------------------------------------------
// Functional core of Park Out.
//
// Every function in this namespace is a *pure* function: it has no side
// effects, never mutates its arguments, and returns a brand new value. This is
// the "functional style" module required by the brief. The benefits used in
// the rest of the code base:
//   * applyMove() returns a NEW GameState, enabling trivial Undo (a stack of
//     immutable snapshots) and a safe brute-force solver.
//   * canExit()/status() are referentially transparent and therefore directly
//     unit testable without any Qt or UI scaffolding.
// ---------------------------------------------------------------------------

namespace core::rules {

// True when cell (r, c) is inside the board and not covered by any bus other
// than the one identified by `exceptId`.
bool cellFree(const GameState &state, int r, int c, int exceptId);

// True when the straight corridor in front of the bus (towards the edge it
// points at) is completely empty, i.e. the bus is free to drive out.
bool pathClear(const GameState &state, const Bus &bus);

// True when the bus exists, has a clear path AND a boarding platform is free.
bool canExit(const GameState &state, int busId);

// Ids of every bus that can currently leave the board.
std::vector<int> exitableBuses(const GameState &state);

// Resolves passenger boarding to a fixed point: full buses depart (freeing
// their platform) and the front passenger keeps boarding any matching bus.
// Pure: takes the state by value and returns the settled state.
GameState resolveBoarding(GameState state);

// Applies a player's tap on `busId`. Returns the resulting state, or
// std::nullopt when the move is illegal (no such bus, blocked path, or no free
// platform). The returned state already has boarding resolved.
std::optional<GameState> applyMove(const GameState &state, int busId);

bool isWon(const GameState &state);
bool isStuck(const GameState &state);
GameStatus status(const GameState &state);

// Pure scoring helper. Rewards finishing fast and with few wasted taps. The
// score never goes negative.
int computeScore(int moves, long long elapsedMs, int par);

} // namespace core::rules
