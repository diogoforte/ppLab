#include "Level.h"

#include "Rules.h"

#include <algorithm>
#include <array>
#include <map>
#include <sstream>

namespace core {

GameState Level::initialState() const {
    GameState state;
    state.rows = rows;
    state.cols = cols;
    state.buses = buses;
    state.queue = queue;
    state.platforms.assign(static_cast<std::size_t>(std::max(1, platforms)), std::nullopt);
    state.moves = 0;
    // A level may legitimately start with a passenger ready to board, but the
    // initial board has no buses on platforms, so resolving is a no-op. We run
    // it anyway for consistency.
    return rules::resolveBoarding(std::move(state));
}

bool Level::validate(std::string *error) const {
    auto fail = [&](const std::string &msg) {
        if (error)
            *error = msg;
        return false;
    };

    if (rows <= 0 || cols <= 0)
        return fail("board dimensions must be positive");
    if (platforms < 1)
        return fail("at least one platform is required");

    std::map<Color, int> capacityByColor;
    std::map<int, bool> seenIds;

    for (const Bus &b : buses) {
        if (seenIds.count(b.id))
            return fail("duplicate bus id");
        seenIds[b.id] = true;

        if (b.color == Color::None)
            return fail("bus has no colour");
        if (b.capacity <= 0 || b.capacity % 2 != 0)
            return fail("bus capacity must be a positive even number");
        if (b.row < 0 || b.col < 0 || b.lastRow() >= rows || b.lastCol() >= cols)
            return fail("bus is outside the board");

        capacityByColor[b.color] += b.capacity;
    }

    // Overlap check.
    for (std::size_t i = 0; i < buses.size(); ++i) {
        for (std::size_t j = i + 1; j < buses.size(); ++j) {
            const Bus &a = buses[i];
            const Bus &b = buses[j];
            for (int r = a.row; r <= a.lastRow(); ++r) {
                for (int c = a.col; c <= a.lastCol(); ++c) {
                    if (b.covers(r, c))
                        return fail("two buses overlap");
                }
            }
        }
    }

    // Passenger balance: every waiting passenger must have a seat of the right
    // colour, and every seat must eventually be filled, so the totals match.
    std::map<Color, int> passengersByColor;
    for (Color c : queue)
        passengersByColor[c] += 1;

    for (const auto &[color, count] : passengersByColor) {
        if (capacityByColor[color] != count) {
            std::ostringstream os;
            os << "passenger/seat mismatch for colour " << toString(color);
            return fail(os.str());
        }
    }
    for (const auto &[color, cap] : capacityByColor) {
        if (passengersByColor[color] != cap) {
            std::ostringstream os;
            os << "seat/passenger mismatch for colour " << toString(color);
            return fail(os.str());
        }
    }

    return true;
}

} // namespace core
