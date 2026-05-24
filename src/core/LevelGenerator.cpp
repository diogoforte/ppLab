#include "LevelGenerator.h"

#include "Solver.h"

#include <algorithm>
#include <array>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace core {

namespace {

// Weighted capacity pool: smaller buses are more common, but every supported
// capacity (4/6/8/12) can appear so generated levels exercise the full design.
constexpr std::array<int, 7> kCapacityPool{4, 4, 6, 6, 8, 8, 12};

constexpr std::array<Color, 8> kPalette{Color::Red,    Color::Blue,   Color::Green,
                                        Color::Yellow, Color::Purple, Color::Orange,
                                        Color::Cyan,   Color::Pink};

// Randomly drops `target` non-overlapping buses onto an empty board. Returns
// however many actually fit (placement is best-effort).
std::vector<Bus> placeBuses(std::mt19937 &rng, int rows, int cols, int target) {
    std::vector<std::vector<bool>> occupied(
        static_cast<std::size_t>(rows), std::vector<bool>(static_cast<std::size_t>(cols), false));
    std::vector<Bus> buses;
    buses.reserve(static_cast<std::size_t>(target));

    std::uniform_int_distribution<int> capPick(0, static_cast<int>(kCapacityPool.size()) - 1);
    std::uniform_int_distribution<int> dirPick(0, 3);

    int nextId = 1;
    const int maxAttempts = target * 25;
    for (int attempt = 0; attempt < maxAttempts && static_cast<int>(buses.size()) < target;
         ++attempt) {
        const int capacity = kCapacityPool[static_cast<std::size_t>(capPick(rng))];
        const int len = cellsForCapacity(capacity);
        const Direction dir = static_cast<Direction>(dirPick(rng));
        const bool horizontal = isHorizontal(dir);

        int row = 0;
        int col = 0;
        std::vector<std::pair<int, int>> cells;
        cells.reserve(static_cast<std::size_t>(len));

        if (horizontal) {
            if (cols < len)
                continue;
            row = std::uniform_int_distribution<int>(0, rows - 1)(rng);
            col = std::uniform_int_distribution<int>(0, cols - len)(rng);
            for (int k = 0; k < len; ++k)
                cells.emplace_back(row, col + k);
        } else {
            if (rows < len)
                continue;
            row = std::uniform_int_distribution<int>(0, rows - len)(rng);
            col = std::uniform_int_distribution<int>(0, cols - 1)(rng);
            for (int k = 0; k < len; ++k)
                cells.emplace_back(row + k, col);
        }

        bool free = true;
        for (const auto &[r, c] : cells) {
            if (occupied[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)]) {
                free = false;
                break;
            }
        }
        if (!free)
            continue;

        for (const auto &[r, c] : cells)
            occupied[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = true;

        Bus bus;
        bus.id = nextId++;
        bus.capacity = capacity;
        bus.direction = dir;
        bus.row = row;
        bus.col = col;
        bus.color = Color::None;
        buses.push_back(bus);
    }
    return buses;
}

} // namespace

std::optional<Level> LevelGenerator::generate(unsigned int seed, const GenParams &params) {
    std::mt19937 rng(seed);

    const int colorCount =
        std::clamp(params.colorCount, 1, static_cast<int>(kPalette.size()));
    const std::vector<Color> palette(kPalette.begin(), kPalette.begin() + colorCount);

    const Solver solver(params.solverBudget);

    for (int attempt = 0; attempt < params.attempts; ++attempt) {
        std::vector<Bus> buses = placeBuses(rng, params.rows, params.cols, params.busCount);
        if (static_cast<int>(buses.size()) < 4)
            continue;

        std::uniform_int_distribution<int> colorPick(0, colorCount - 1);
        for (Bus &b : buses)
            b.color = palette[static_cast<std::size_t>(colorPick(rng))];

        // Distinct colours actually used, in a randomised boarding order.
        std::vector<Color> usedOrder;
        for (const Bus &b : buses) {
            if (std::find(usedOrder.begin(), usedOrder.end(), b.color) == usedOrder.end())
                usedOrder.push_back(b.color);
        }
        std::shuffle(usedOrder.begin(), usedOrder.end(), rng);

        Level level;
        level.id = "seed-" + std::to_string(seed);
        level.name = "Seed " + std::to_string(seed);
        level.rows = params.rows;
        level.cols = params.cols;
        level.platforms = params.platforms;
        level.buses = buses;

        // Build a balanced queue grouped by colour (validation requires the
        // passenger totals to match each colour's seating capacity exactly).
        for (Color color : usedOrder) {
            int seats = 0;
            for (const Bus &b : buses) {
                if (b.color == color)
                    seats += b.capacity;
            }
            for (int i = 0; i < seats; ++i)
                level.queue.push_back(color);
        }

        if (!level.validate())
            continue;

        const SolveResult result = solver.solve(level.initialState(), SolverStrategy::BFS);
        if (result.solved)
            return level;
    }
    return std::nullopt;
}

std::optional<Level> LevelGenerator::generateResilient(unsigned int seed, unsigned int *usedSeed,
                                                       const GenParams &params) {
    constexpr int kSeedFallbacks = 8;
    for (int i = 0; i < kSeedFallbacks; ++i) {
        const unsigned int candidate = seed + static_cast<unsigned int>(i);
        if (auto level = generate(candidate, params)) {
            if (usedSeed)
                *usedSeed = candidate;
            return level;
        }
    }
    return std::nullopt;
}

} // namespace core
