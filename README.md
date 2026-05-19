# Park Out

Cross-platform puzzle game built with **C++17** and **Qt 6** (Qt Quick / QML),
running on **Desktop** (Windows / macOS / Linux) and **Mobile** (Android / iOS).

Buses of different colours and capacities are parked in a lot, each facing a
**fixed direction**. Tap a bus and, if the corridor in front of it is clear, it
drives off the board onto a boarding platform where matching-colour passengers
climb aboard. Clear every bus and board every passenger to win — in as few moves
and as little time as possible.

![App icon](icons/appicon.svg)

## Gameplay rules

- The board is a parameterisable grid (levels ship as 6×6, 8×8 and 10×10).
- Each bus has a colour, a capacity (**4, 6, 8 or 12**) and a fixed direction.
  Its on-screen length is proportional to its capacity (`length = capacity / 2`
  cells).
- A bus can only move if every cell between it and the board edge it faces is
  empty. Tapping a blocked bus does nothing (it shakes).
- Boarding platforms (**4–8** per level) hold one bus each. The passenger at the
  front of the queue boards a matching-colour bus on a platform; a full bus
  departs and frees its platform.
- **Win**: board empty, queue empty, all platforms empty.
- **Stuck**: no bus can reach a free platform (gridlock or platforms saturated).
- **Restart** resets the level; **Undo** steps back through the move history.
- **Hint** highlights an optimal first move. Two in-game toggles enable an
  **autopilot**: *Auto-solve* solves every level you load, and *Auto-advance*
  jumps to the next map shortly after each win — turn both on to watch the game
  clear the whole catalogue by itself.

### Procedural levels (seed)

Besides the bundled JSON levels you can generate an endless supply from the
level-select screen: type a **seed** (any number or text — same seed always
yields the same level) or hit **Random**. Generation runs on a worker thread
(`QtConcurrent`) and uses **generate-and-verify** — `core::LevelGenerator`
proposes random, non-overlapping bus placements and only accepts a layout that
`core::Solver` can actually clear, so every generated level is **guaranteed
solvable**. See `src/core/LevelGenerator.{h,cpp}`.

## Project layout

```
ppLab/
├── CMakeLists.txt          # top-level build (core lib, app lib, app, tests)
├── src/
│   ├── core/               # pure C++17 game core (no Qt) — POO + functional
│   ├── app/                # Qt service/controller layer (Core + Concurrent)
│   ├── qml/                # Qt Quick UI (adaptive desktop / mobile)
│   └── main.cpp
├── levels/                 # JSON levels (validated + solvable)
├── tests/                  # Qt Test unit tests (core rules, solver, services)
├── tools/                  # Python level verifier / designer (dev only)
├── android/                # Android manifest
└── docs/                   # Technical report
```

## Architecture at a glance

| Layer | Responsibility | Key types |
|-------|----------------|-----------|
| `core` | Domain model + **pure** rules + solver | `Bus`, `GameState`, `Level`, `rules::*`, `Solver` |
| `app`  | Qt glue, persistence, async | `GameController`, `BusModel`, `LevelManager`, `Persistence` |
| `qml`  | Presentation, input, animation | `Main`, `GamePage`, `BoardView`, `BusItem`, … |

The UI never touches game rules directly: QML talks to `GameController`, which
applies **immutable** state transitions from `core::rules` and exposes the
result through models and properties.

## Building (Desktop)

Requirements: **Qt 6.5+**, **CMake 3.21+**, a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="<path-to-Qt>/6.x.y/<kit>"
cmake --build build --config Release
# run
./build/appParkOut            # Linux
./build/Release/appParkOut.exe  # Windows
open ./build/appParkOut.app   # macOS
```

(Easiest path: open `CMakeLists.txt` in **Qt Creator**, pick a desktop kit and
press Run.)

## Building (Android)

```bash
cmake -S . -B build-android \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
  -DQT_HOST_PATH=<Qt-host> \
  -DCMAKE_PREFIX_PATH=<Qt>/6.x.y/android_arm64_v8a \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28
cmake --build build-android
```

Again, the supported workflow is **Qt Creator** with an Android kit + NDK:
select the `appParkOut` target and Run/Deploy to a device or emulator. iOS uses
the analogous iOS kit + Xcode.

## Tests

```bash
cmake --build build --target tst_rules tst_solver tst_app
ctest --test-dir build --output-on-failure
```

## Level tooling (development only)

`tools/level_verifier.py` re-implements the exact C++ rules in Python and
BFS-solves a level, guaranteeing every shipped level is valid and solvable.
`tools/design_levels.py` builds the levels and writes the JSON only when they
pass.

```bash
python tools/level_verifier.py          # verify every levels/*.json
python tools/design_levels.py           # (re)generate the bundled levels
```

## Paradigm requirements (where to look)

- **OOP / architecture**: `src/core` (domain) vs `src/app` (services) vs
  `src/qml` (UI); clear encapsulation and a controller between QML and C++.
- **Functional style**: `src/core/Rules.{h,cpp}` — pure, side-effect-free
  functions; `applyMove` returns a *new* `GameState` (immutability powers Undo).
- **Concurrency**: `LevelManager` loads levels with `QtConcurrent`;
  `GameController` runs the BFS/A\* solver on a worker thread via
  `QtConcurrent::run` + `QFutureWatcher`, never blocking the UI.
- **Automatic solver (extra)**: `src/core/Solver.{h,cpp}` (BFS vs A\*, hints,
  unsolvable detection), surfaced in the in-game *Analyze* panel.

See `docs/Relatorio.md` for the full technical report.
