#!/usr/bin/env python3
"""Authoring helper: build the bundled levels, verify them, and write JSON.

This keeps the hand designed levels guaranteed valid + solvable: it reuses the
exact rules from level_verifier.py.
"""
from __future__ import annotations

import collections
import itertools
import json
import os

import level_verifier as lv


def queue_grouped(buses, color_order):
    cap = collections.Counter()
    for b in buses:
        cap[b["color"]] += b["capacity"]
    q = []
    for color in color_order:
        q += [color] * cap[color]
    # any colour not listed explicitly is appended at the end
    for color in cap:
        if color not in color_order:
            q += [color] * cap[color]
    return q


def bus(i, color, cap, direction, row, col):
    return {"id": i, "color": color, "capacity": cap,
            "direction": direction, "row": row, "col": col}


def find_solvable_queue(level, preferred_order):
    """Searches grouped-by-colour queue orderings for one that is solvable.

    The order in which colours appear at the front of the queue determines how
    many buses must wait on a platform before they can board, so picking a good
    order keeps a level within its platform budget. The preferred order is tried
    first, then every permutation of the colours.
    """
    colors = sorted({b["color"] for b in level["buses"]})
    candidates = [preferred_order]
    candidates += [list(p) for p in itertools.permutations(colors)]
    for order in candidates:
        trial = dict(level)
        trial["queue"] = queue_grouped(level["buses"], order)
        if lv.validate(trial):
            continue
        path, _, _ = lv.solve(trial)
        if path is not None:
            return trial["queue"], order, len(path)
    return None, None, None


def make_levels():
    levels = []

    # ---- Level 1: Warm Up ------------------------------------------------
    b = [
        bus(1, "red", 4, "right", 0, 0),
        bus(2, "red", 4, "right", 2, 0),
        bus(3, "blue", 4, "left", 4, 4),
        bus(4, "blue", 4, "left", 5, 4),
    ]
    levels.append({
        "id": "level-01", "name": "Warm Up", "rows": 6, "cols": 6, "platforms": 4,
        "buses": b, "_order": ["red", "blue"],
    })

    # ---- Level 2: Cross Traffic (acyclic blocking) -----------------------
    b = [
        bus(1, "red", 4, "right", 0, 0),
        bus(2, "blue", 6, "right", 1, 0),   # frees the column for bus 5
        bus(3, "green", 4, "down", 0, 5),
        bus(4, "red", 4, "left", 2, 4),
        bus(5, "blue", 6, "up", 3, 0),      # blocked until bus 2 leaves
        bus(6, "green", 4, "left", 5, 3),   # blocked until bus 5 leaves
    ]
    levels.append({
        "id": "level-02", "name": "Cross Traffic", "rows": 6, "cols": 6, "platforms": 4,
        "buses": b, "_order": ["blue", "red", "green"],
    })

    # ---- Level 3: Gridlock (chained blocking) ----------------------------
    b = [
        bus(1, "yellow", 4, "right", 0, 0),
        bus(2, "yellow", 4, "right", 0, 2),
        bus(3, "yellow", 4, "right", 0, 4),
        bus(4, "purple", 8, "down", 1, 0),
        bus(5, "purple", 8, "down", 1, 7),
        bus(6, "red", 6, "left", 6, 5),
        bus(7, "red", 6, "right", 7, 0),
    ]
    levels.append({
        "id": "level-03", "name": "Gridlock", "rows": 8, "cols": 8, "platforms": 5,
        "buses": b, "_order": ["yellow", "purple", "red"],
    })

    # ---- Level 4: Rush Hour (more colours, tighter) ----------------------
    b = [
        bus(1, "red", 4, "right", 0, 0),
        bus(2, "blue", 4, "right", 0, 2),
        bus(3, "green", 4, "right", 0, 4),
        bus(4, "orange", 6, "down", 1, 0),
        bus(5, "cyan", 6, "down", 1, 3),
        bus(6, "red", 4, "left", 5, 6),
        bus(7, "blue", 4, "left", 6, 6),
        bus(8, "green", 4, "up", 5, 1),
        bus(9, "orange", 6, "up", 4, 2),
        bus(10, "cyan", 6, "left", 7, 5),
    ]
    levels.append({
        "id": "level-04", "name": "Rush Hour", "rows": 8, "cols": 8, "platforms": 5,
        "buses": b, "_order": ["red", "blue", "green", "orange", "cyan"],
    })

    # ---- Level 5: Depot (big, 6 platforms) -------------------------------
    b = [
        bus(1, "red", 6, "right", 0, 0),
        bus(2, "blue", 6, "right", 2, 0),
        bus(3, "green", 8, "right", 4, 0),
        bus(4, "yellow", 4, "down", 0, 9),
        bus(5, "purple", 4, "down", 0, 7),
        bus(6, "red", 6, "left", 7, 6),
        bus(7, "blue", 6, "left", 8, 6),
        bus(8, "green", 8, "up", 6, 4),
        bus(9, "yellow", 4, "up", 6, 5),
        bus(10, "purple", 4, "left", 9, 8),
        bus(11, "pink", 4, "right", 6, 0),
        bus(12, "pink", 4, "left", 9, 6),
    ]
    levels.append({
        "id": "level-05", "name": "Central Depot", "rows": 10, "cols": 10, "platforms": 8,
        "buses": b, "_order": ["green", "blue", "red", "pink", "yellow", "purple"],
    })

    return levels


def main():
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out_dir = os.path.join(here, "levels")
    os.makedirs(out_dir, exist_ok=True)

    levels = make_levels()
    all_ok = True
    for level in levels:
        preferred = level.pop("_order")
        err = lv.validate(dict(level, queue=queue_grouped(level["buses"], preferred)))
        if err:
            print(f"[FAIL] {level['id']}: invalid geometry -> {err}")
            all_ok = False
            continue
        queue, used_order, length = find_solvable_queue(level, preferred)
        if queue is None:
            print(f"[FAIL] {level['id']}: no solvable queue ordering found")
            all_ok = False
            continue
        level["queue"] = queue
        path, expanded, _ = lv.solve(level)
        print(f"[ OK ] {level['id']:9} solvable in {length:2} moves, expanded {expanded:6} "
              f" colour order={used_order}")

    if not all_ok:
        print("\nNOT writing JSON: fix the failing levels first.")
        return 1

    for level in levels:
        out = os.path.join(out_dir, level["id"] + ".json")
        with open(out, "w", encoding="utf-8") as fh:
            json.dump(level, fh, indent=2)
            fh.write("\n")
        print(f"wrote {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
