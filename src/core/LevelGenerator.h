#pragma once

#include "Level.h"

#include <optional>

// ---------------------------------------------------------------------------
// Procedural level generation (seeded).
//
// Produces guaranteed-solvable Park Out levels deterministically from a seed:
// the same seed (and parameters) always yields the same level. It works by
// "generate-and-verify" - random, non-overlapping bus placements are proposed
// and immediately checked with the core::Solver; only a configuration the
// solver can actually clear is returned. This reuses the very rules the player
// must obey, so a generated level is provably winnable.
//
// The module is pure C++ (no Qt) so it can run on a worker thread and be unit
// tested in isolation, like the rest of the core.
// ---------------------------------------------------------------------------

namespace core {

struct GenParams {
    int rows = 8;
    int cols = 8;
    int platforms = 5;
    int busCount = 10;       // target number of buses (fewer if the board fills up)
    int colorCount = 5;      // size of the colour palette used
    int attempts = 400;      // max placement attempts before giving up
    int solverBudget = 80000; // node budget for the verifying solver
};

class LevelGenerator {
public:
    // Returns a solvable level for the given seed, or std::nullopt if no
    // solvable configuration was found within `attempts` (very rare with the
    // default parameters). `usedSeed`, when provided, receives the seed that was
    // actually used (useful if callers fall back to neighbouring seeds).
    static std::optional<Level> generate(unsigned int seed, const GenParams &params = {});

    // Like generate(), but if `seed` fails it transparently tries the next few
    // seeds so callers practically always get a level. The seed that succeeded
    // is written to `usedSeed`.
    static std::optional<Level> generateResilient(unsigned int seed,
                                                  unsigned int *usedSeed = nullptr,
                                                  const GenParams &params = {});
};

} // namespace core
