#pragma once

#include "Types.h"

namespace core {

// A bus parked on the board. The struct is a plain value type so it can be
// freely copied by the (immutable) state transitions used in the rules module.
struct Bus {
    int id = -1;            // stable identity, unique within a level
    Color color = Color::None;
    int capacity = 4;       // 4, 6, 8 or 12 passengers
    Direction direction = Direction::Right; // fixed driving direction
    int row = 0;            // anchor cell (top-most / left-most occupied cell)
    int col = 0;

    // Number of grid cells occupied along the bus orientation.
    int length() const noexcept { return cellsForCapacity(capacity); }

    bool horizontal() const noexcept { return isHorizontal(direction); }

    // Inclusive bounds of the cells occupied by the bus.
    int lastRow() const noexcept { return horizontal() ? row : row + length() - 1; }
    int lastCol() const noexcept { return horizontal() ? col + length() - 1 : col; }

    // True if the bus body covers the given cell.
    bool covers(int r, int c) const noexcept {
        return r >= row && r <= lastRow() && c >= col && c <= lastCol();
    }

    friend bool operator==(const Bus &a, const Bus &b) noexcept {
        return a.id == b.id && a.color == b.color && a.capacity == b.capacity &&
               a.direction == b.direction && a.row == b.row && a.col == b.col;
    }
};

} // namespace core
