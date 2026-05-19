#pragma once

#include <array>
#include <cstdint>
#include <string>

// ---------------------------------------------------------------------------
// Park Out - core domain primitive types.
//
// This header is deliberately free of any Qt GUI/QML dependency so that the
// game rules can be unit tested in isolation and reused by the solver.
// ---------------------------------------------------------------------------

namespace core {

// Colours a bus (and a passenger) can have. The palette is intentionally small
// so hand designed levels stay readable.
enum class Color : std::uint8_t {
    Red = 0,
    Blue,
    Green,
    Yellow,
    Purple,
    Orange,
    Cyan,
    Pink,
    None
};

// The fixed direction a bus is allowed to drive towards. The bus leaves the
// board through the edge it points at.
enum class Direction : std::uint8_t {
    Up = 0,
    Down,
    Left,
    Right
};

// High level state machine of a single play session.
enum class GameStatus : std::uint8_t {
    Playing = 0,
    Won,
    Stuck
};

// Capacities supported by the design. The number of grid cells a bus occupies
// is derived from its capacity (see cellsForCapacity), so a 12 seat bus is
// visually three times longer than a 4 seat bus.
inline constexpr std::array<int, 4> kSupportedCapacities{4, 6, 8, 12};

// A bus that seats `capacity` passengers occupies `capacity / 2` grid cells
// along its orientation. This keeps the on-screen footprint proportional to
// the capacity as required by the brief.
inline constexpr int cellsForCapacity(int capacity) noexcept {
    return capacity > 0 ? capacity / 2 : 1;
}

// True when the direction implies a horizontal bus (occupies cells along a row).
inline constexpr bool isHorizontal(Direction d) noexcept {
    return d == Direction::Left || d == Direction::Right;
}

inline constexpr bool isVertical(Direction d) noexcept {
    return !isHorizontal(d);
}

// Unit step (dRow, dCol) describing how a bus advances per cell when moving.
struct Step {
    int dRow;
    int dCol;
};

inline constexpr Step stepFor(Direction d) noexcept {
    switch (d) {
    case Direction::Up:    return {-1, 0};
    case Direction::Down:  return {1, 0};
    case Direction::Left:  return {0, -1};
    case Direction::Right: return {0, 1};
    }
    return {0, 0};
}

const char *toString(Color c) noexcept;
const char *toString(Direction d) noexcept;

// Parsing helpers used when loading levels from JSON. They are tolerant to
// case and return Color::None / Direction::Right on unknown input.
Color colorFromString(const std::string &s) noexcept;
Direction directionFromString(const std::string &s) noexcept;

} // namespace core
