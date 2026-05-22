#!/usr/bin/env python3
"""Park Out level verifier.

A faithful Python port of the C++ rules (src/core/Rules.cpp) used to validate
and BFS-solve hand designed levels before they are committed as JSON. Run it
after editing any level to make sure it is balanced and solvable.

Usage:
    python tools/level_verifier.py            # verify every levels/*.json
    python tools/level_verifier.py path.json  # verify a single file
"""
from __future__ import annotations

import collections
import glob
import json
import os
import sys
from dataclasses import dataclass, field
from typing import Optional

DIRECTIONS = {"up", "down", "left", "right"}


@dataclass(frozen=True)
class Bus:
    id: int
    color: str
    capacity: int
    direction: str
    row: int
    col: int

    @property
    def length(self) -> int:
        return self.capacity // 2

    @property
    def horizontal(self) -> bool:
        return self.direction in ("left", "right")

    @property
    def last_row(self) -> int:
        return self.row if self.horizontal else self.row + self.length - 1

    @property
    def last_col(self) -> int:
        return self.col + self.length - 1 if self.horizontal else self.col

    def covers(self, r: int, c: int) -> bool:
        return self.row <= r <= self.last_row and self.col <= c <= self.last_col


@dataclass
class State:
    rows: int
    cols: int
    buses: list
    queue: list
    platforms: list  # list of None | (color, capacity, loaded)
    moves: int = 0

    def key(self):
        bs = tuple(sorted((b.id, b.row, b.col) for b in self.buses))
        ps = tuple(p if p is None else (p[0], p[1], p[2]) for p in self.platforms)
        return (bs, ps, tuple(self.queue))

    def first_free_platform(self) -> int:
        for i, p in enumerate(self.platforms):
            if p is None:
                return i
        return -1


def cell_free(state: State, r: int, c: int, except_id: int) -> bool:
    if r < 0 or c < 0 or r >= state.rows or c >= state.cols:
        return False
    for b in state.buses:
        if b.id == except_id:
            continue
        if b.covers(r, c):
            return False
    return True


def path_clear(state: State, bus: Bus) -> bool:
    if bus.direction == "up":
        r, c, dr, dc = bus.row - 1, bus.col, -1, 0
    elif bus.direction == "down":
        r, c, dr, dc = bus.last_row + 1, bus.col, 1, 0
    elif bus.direction == "left":
        r, c, dr, dc = bus.row, bus.col - 1, 0, -1
    else:
        r, c, dr, dc = bus.row, bus.last_col + 1, 0, 1
    while 0 <= r < state.rows and 0 <= c < state.cols:
        if not cell_free(state, r, c, bus.id):
            return False
        r += dr
        c += dc
    return True


def resolve_boarding(state: State) -> State:
    platforms = list(state.platforms)
    queue = list(state.queue)
    changed = True
    while changed:
        changed = False
        for i, p in enumerate(platforms):
            if p is not None and p[2] >= p[1]:
                platforms[i] = None
                changed = True
        if not queue:
            break
        front = queue[0]
        target = -1
        for i, p in enumerate(platforms):
            if p is not None and p[0] == front and p[2] < p[1]:
                target = i
                break
        if target >= 0:
            color, cap, loaded = platforms[target]
            platforms[target] = (color, cap, loaded + 1)
            queue.pop(0)
            changed = True
    state.platforms = platforms
    state.queue = queue
    return state


def exitable_buses(state: State):
    if state.first_free_platform() < 0:
        return []
    return [b.id for b in state.buses if path_clear(state, b)]


def apply_move(state: State, bus_id: int) -> Optional[State]:
    bus = next((b for b in state.buses if b.id == bus_id), None)
    if bus is None or not path_clear(state, bus):
        return None
    platform = state.first_free_platform()
    if platform < 0:
        return None
    new_buses = [b for b in state.buses if b.id != bus_id]
    new_platforms = list(state.platforms)
    new_platforms[platform] = (bus.color, bus.capacity, 0)
    nxt = State(state.rows, state.cols, new_buses, list(state.queue),
                new_platforms, state.moves + 1)
    return resolve_boarding(nxt)


def is_won(state: State) -> bool:
    return (not state.buses and not state.queue and
            all(p is None for p in state.platforms))


def initial_state(level: dict) -> State:
    buses = [Bus(b["id"], b["color"], b["capacity"], b["direction"], b["row"], b["col"])
             for b in level["buses"]]
    platforms = [None] * level.get("platforms", 4)
    state = State(level.get("rows", 8), level.get("cols", 8), buses,
                  list(level.get("queue", [])), platforms)
    return resolve_boarding(state)


def validate(level: dict) -> Optional[str]:
    rows, cols = level.get("rows", 8), level.get("cols", 8)
    if rows <= 0 or cols <= 0:
        return "board dimensions must be positive"
    if level.get("platforms", 4) < 1:
        return "need >= 1 platform"
    seen = set()
    cap_by_color = collections.Counter()
    buses = [Bus(b["id"], b["color"], b["capacity"], b["direction"], b["row"], b["col"])
             for b in level["buses"]]
    for b in buses:
        if b.id in seen:
            return f"duplicate bus id {b.id}"
        seen.add(b.id)
        if b.direction not in DIRECTIONS:
            return f"bad direction {b.direction}"
        if b.capacity <= 0 or b.capacity % 2:
            return f"bad capacity {b.capacity}"
        if b.row < 0 or b.col < 0 or b.last_row >= rows or b.last_col >= cols:
            return f"bus {b.id} outside board"
        cap_by_color[b.color] += b.capacity
    for i in range(len(buses)):
        for j in range(i + 1, len(buses)):
            a, b = buses[i], buses[j]
            for r in range(a.row, a.last_row + 1):
                for c in range(a.col, a.last_col + 1):
                    if b.covers(r, c):
                        return f"buses {a.id} and {b.id} overlap"
    pax = collections.Counter(level.get("queue", []))
    if pax != cap_by_color:
        return f"passenger/seat mismatch: passengers={dict(pax)} seats={dict(cap_by_color)}"
    return None


def solve(level: dict, node_budget: int = 500000):
    start = initial_state(level)
    frontier = collections.deque([(start, [])])
    visited = {start.key()}
    expanded = 0
    while frontier:
        state, path = frontier.popleft()
        expanded += 1
        if expanded > node_budget:
            return None, expanded, "budget exceeded"
        if is_won(state):
            return path, expanded, None
        for bus_id in exitable_buses(state):
            nxt = apply_move(state, bus_id)
            if nxt is None:
                continue
            k = nxt.key()
            if k in visited:
                continue
            visited.add(k)
            frontier.append((nxt, path + [bus_id]))
    return None, expanded, "unsolvable"


def verify_file(path: str) -> bool:
    with open(path, encoding="utf-8") as fh:
        level = json.load(fh)
    name = level.get("id", os.path.basename(path))
    err = validate(level)
    if err:
        print(f"[FAIL] {name}: invalid -> {err}")
        return False
    path_moves, expanded, reason = solve(level)
    if path_moves is None:
        print(f"[FAIL] {name}: not solvable ({reason}, expanded {expanded})")
        return False
    print(f"[ OK ] {name}: solvable in {len(path_moves)} moves "
          f"(expanded {expanded}). order={path_moves}")
    return True


def main(argv):
    if len(argv) > 1:
        files = argv[1:]
    else:
        here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        files = sorted(glob.glob(os.path.join(here, "levels", "*.json")))
    if not files:
        print("no level files found")
        return 1
    ok = all(verify_file(f) for f in files)
    return 0 if ok else 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
