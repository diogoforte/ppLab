#pragma once

#include "Bus.h"
#include "GameState.h"
#include "Types.h"

#include <string>
#include <vector>

namespace core {

// Immutable description of a level. Parsed from JSON by the app layer, but kept
// Qt-free here so the solver and tests can build it directly.
struct Level {
    std::string id;
    std::string name;
    int rows = 8;
    int cols = 8;
    int platforms = 4;
    std::vector<Bus> buses;
    std::vector<Color> queue;

    // Builds the initial, fully resolved play state for this level.
    GameState initialState() const;

    // Basic structural validation (buses inside the board, balanced passengers
    // vs. capacities). Returns true when the level is well formed.
    bool validate(std::string *error = nullptr) const;
};

} // namespace core
