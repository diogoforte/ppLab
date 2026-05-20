#include "GameState.h"

#include <algorithm>
#include <string>

namespace core {

int GameState::indexOfBus(int id) const noexcept {
    for (std::size_t i = 0; i < buses.size(); ++i) {
        if (buses[i].id == id)
            return static_cast<int>(i);
    }
    return -1;
}

const Bus *GameState::findBus(int id) const noexcept {
    const int idx = indexOfBus(id);
    return idx < 0 ? nullptr : &buses[static_cast<std::size_t>(idx)];
}

int GameState::freePlatformCount() const noexcept {
    return static_cast<int>(std::count_if(platforms.begin(), platforms.end(),
                                           [](const auto &p) { return !p.has_value(); }));
}

int GameState::firstFreePlatform() const noexcept {
    for (std::size_t i = 0; i < platforms.size(); ++i) {
        if (!platforms[i].has_value())
            return static_cast<int>(i);
    }
    return -1;
}

std::string GameState::key() const {
    // Buses are sorted by id so the key is order independent.
    std::vector<const Bus *> sorted;
    sorted.reserve(buses.size());
    for (const Bus &b : buses)
        sorted.push_back(&b);
    std::sort(sorted.begin(), sorted.end(),
              [](const Bus *a, const Bus *b) { return a->id < b->id; });

    // Build the key directly into a std::string (no ostringstream): this runs
    // once per visited state and is the solver's hottest allocation.
    std::string key;
    key.reserve(buses.size() * 12 + platforms.size() * 8 + queue.size() + 8);

    key += 'B';
    for (const Bus *b : sorted) {
        key += std::to_string(b->id);
        key += ':';
        key += std::to_string(b->row);
        key += ',';
        key += std::to_string(b->col);
        key += ';';
    }
    key += "|P";
    for (const auto &p : platforms) {
        if (p) {
            key += std::to_string(static_cast<int>(p->color));
            key += '.';
            key += std::to_string(p->loaded);
            key += '/';
            key += std::to_string(p->capacity);
        }
        key += ';';
    }
    key += "|Q";
    for (Color c : queue)
        key += std::to_string(static_cast<int>(c));
    return key;
}

} // namespace core
