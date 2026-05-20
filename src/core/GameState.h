#pragma once

#include "Bus.h"
#include "Types.h"

#include <optional>
#include <string>
#include <vector>

namespace core {

// A bus that has left the board and is currently parked on a boarding platform
// while passengers of its colour climb aboard.
struct BoardingBus {
    int busId = -1;
    Color color = Color::None;
    int capacity = 0;
    int loaded = 0;

    bool full() const noexcept { return loaded >= capacity; }
};

// Immutable snapshot of an entire play session.
//
// State transitions in Rules.cpp never mutate an existing GameState in place;
// they return a brand new value. This functional style makes Undo trivial
// (just keep a stack of previous states) and makes the solver's search safe.
struct GameState {
    int rows = 8;
    int cols = 8;
    std::vector<Bus> buses;                       // buses still on the board
    std::vector<Color> queue;                     // waiting passengers (front = index 0)
    std::vector<std::optional<BoardingBus>> platforms; // boarding slots
    int moves = 0;                                // successful exits performed

    // Index of the bus with the given id, or -1.
    int indexOfBus(int id) const noexcept;
    const Bus *findBus(int id) const noexcept;

    int freePlatformCount() const noexcept;
    int firstFreePlatform() const noexcept; // -1 if none

    // Deterministic textual key used by the solver to detect already visited
    // states. Two equivalent states always produce the same key.
    std::string key() const;
};

} // namespace core
