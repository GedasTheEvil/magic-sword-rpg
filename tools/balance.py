#!/usr/bin/env python3
"""What each map pays and how hard it is (plan balance-report): experience, gold and danger against the party's level.

    tools/balance.py [MAP...] [--all] [--gear GOLD]

A line a map, in the order of tools/balance/order.tsv (which may also set the party's level there), then for each map its
monsters. MAP: only these (their levels still from the whole order). --all: the peaceful and timid ones in the lists too.
It reports, it does not judge: not in `make check`. Balance is the user's.

The numbers come from bin/balance (tools/balance/balance.cpp), by the game's own rules:
* experience each of every monster killed once, and of the quests: a kill quest on the map of its monsters, any other where
  it is rewarded; the pieces not made yet (`later`) left out;
* gold on average: corpses, chests, quests; not what the items found would sell for;
* the party: the default four, no promotion, no spells, no enchantments; at most --gear gold a level (30) for each piece they
  wear, the skill points on weapon, armour, shield and bodybuilding. A yardstick, not a real party: with magic it does better;
* blows: a member's to kill the monster; bites: its blows to bring a member down, misses counted in both; kill s: the four
  together on one;
* wear: the part of the party's health lost if what attacks came one after another, no healing. 100 % is a whole party's
  health; several at once cost more. What weapons do nothing to (immune) is not in it.
"""

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from table import read_tsv  # noqa: E402

ORDER = ROOT / "tools" / "balance" / "order.tsv"
PROGRAM = ROOT / "bin" / "balance"
FIGHTS = ("hostile", "territorial")
MAP_HEADER = ("map", "level", "xp kills", "xp quests", "gold corpses", "chests", "quests", "level after", "wear")
MONSTER_HEADER = ("monster", "count", "hp", "xp", "blows", "bites", "kill s", "temper")


def shipped_maps(content=ROOT / "content"):
    return sorted(p.parent.name for p in content.glob("maps/*/*/*.map") if p.parent.parent.name != "test")


def arguments(order_text, shipped):
    """bin/balance's maps, `NAME` or `NAME=LEVEL`: the order's, then the shipped ones it does not list."""
    _, rows = read_tsv(order_text)
    listed = [row[0] for row in rows]
    return [f"{name}={level}" if level else name for name, level in rows] + [m for m in shipped if m not in listed]


def parse(text):
    """[(map cells, [monster cells])] of bin/balance's lines."""
    maps = []
    for line in text.splitlines():
        kind, *cells = line.split("\t")
        if kind == "map":
            maps.append((cells, []))
        else:
            maps[-1][1].append(cells)
    return maps


def aligned(header, rows):
    widths = [max(len(r[i]) for r in [header, *rows]) for i in range(len(header))]
    return ["  ".join(c.ljust(w) if i == 0 else c.rjust(w) for i, (c, w) in enumerate(zip(r, widths))).rstrip()
            for r in [header, *rows]]


def monster_row(cells):
    out = list(cells)
    if float(out[4]) == 0:
        out[4] = out[6] = "immune"  # weapons do nothing to it
    if float(out[5]) == 0:
        out[5] = "-"
    return out


def layout(maps, everyone=False):
    rows = [[*cells[:-1], f"{float(cells[-1]) * 100:.0f} %"] for cells, _ in maps]
    out = aligned(MAP_HEADER, rows)
    for cells, monsters in maps:
        shown = [monster_row(m) for m in monsters if everyone or m[7] in FIGHTS]
        rest = sum(int(m[1]) for m in monsters) - sum(int(m[1]) for m in shown)
        out += ["", f"{cells[0]}, level {cells[1]}" + (f" ({rest} more that do not attack)" if rest else "")]
        if shown:
            out += ["  " + line for line in aligned(MONSTER_HEADER, shown)]
    return out


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    p.add_argument("maps", nargs="*", metavar="MAP")
    p.add_argument("--all", action="store_true", help="the monsters that do not attack too")
    p.add_argument("--gear", type=int, default=30, help="gold a worn piece may cost, a level (30)")
    a = p.parse_args(argv)
    shipped = shipped_maps()
    if unknown := [m for m in a.maps if m not in shipped]:
        p.error(f"no shipped map {', '.join(unknown)} (one of {', '.join(shipped)})")
    if not PROGRAM.exists():
        p.error("no bin/balance: run make first")
    run = subprocess.run([PROGRAM, "--gear", str(a.gear), *arguments(ORDER.read_text(), shipped)],
                         capture_output=True, text=True)
    if run.returncode:
        print(run.stderr, end="", file=sys.stderr)
        return run.returncode
    print("\n".join(layout([m for m in parse(run.stdout) if not a.maps or m[0][0] in a.maps], a.all)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
