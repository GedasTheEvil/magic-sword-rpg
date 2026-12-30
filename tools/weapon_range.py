#!/usr/bin/env python3
"""The weapons of a skill side by side: what a blow does, what a second does, who sells it, how often it is found.

    tools/weapon_range.py SKILL... [--faster PERCENT] [--might N]

For balancing a range (plan sword-types and the other weapon ranges). SKILL: sword, axe, bow ...; several are listed one after
the other. The columns:

* blow: the average of the dice and the attack bonus, which counts on the damage too, and --might (0) on a melee blow;
* /s: a second of the plain recovery; fast/s: with --faster percent (40: both the skill and Armsmaster expert at level 10)
  off the recovery, never under 30 % of it (CombatTuning::MIN_RECOVERY);
* pair/s: fast/s with two of them, one in each hand (a sword's master, a dagger's expert);
* level: its treasure level (src/rules/loot.cpp), 0 never found; find: its share of the weapons of its table found there;
* shops: who sells it and how many.

Misses, armour and enchantments are not in it: for those tools/fight_sim.py and tools/balance.py.
"""

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from table import read_tsv  # noqa: E402

TABLES = ROOT / "content" / "tables"
MIN_RECOVERY = 0.3
PAIRS = ("sword", "dagger")
HEADER = ("id", "damage", "hands", "recovery", "value", "blow", "/s", "fast/s", "pair/s", "level", "find", "shops")


def treasure_values(source):
    """TREASURE_VALUE of loot.cpp's text: the most gold an item of each level is worth."""
    return [int(v) for v in re.search(r"TREASURE_VALUE = \{([\d, ]+)\}", source).group(1).split(",")]


def rows_of(path):
    header, rows = read_tsv(path.read_text(encoding="utf-8"))
    return [dict(zip(header, row)) for row in rows]


def average(dice):
    """The average roll of `3d3` or `1d6+1`."""
    count, sides, bonus = re.fullmatch(r"(\d+)d(\d+)([+-]\d+)?", dice).groups()
    return int(count) * (int(sides) + 1) / 2 + int(bonus or 0)


def level_of(row, values):
    if row.get("treasure"):
        return int(row["treasure"])
    return 1 + sum(int(row["value"]) > most for most in values)


def find_share(row, table, values):
    """The chance of this row among its table's finds at its own level, whose rolls take the level below too."""
    level = level_of(row, values)
    if level == 0:
        return 0.0

    def weight(r):
        return values[-1] / max(int(r["value"]), values[-1])

    return weight(row) / sum(weight(r) for r in table if level_of(r, values) in (level, max(level - 1, 1)))


def lines_of(skill, table, shops, values, faster, might=0):
    out = []
    for row in table:
        if row["skill"] != skill:
            continue
        melee = "two_handed" in row
        two = row.get("two_handed") == "yes"
        blow = average(row["damage"]) + int(row["attack"] or 0)
        recovery = float(row["recovery"])
        quick = recovery * max(1 - faster / 100, MIN_RECOVERY)
        strong = might if melee else 0
        sold = [f"{s['keeper']} {n}" for s in shops for i, n in re.findall(r"(\S+) (\d+)", s["stock"]) if i == row["id"]]
        out.append((row["id"], f"{row['damage']} {int(row['attack'] or 0):+d}", "2" if two else "1", row["recovery"], row["value"],
                    f"{blow + strong:g}", f"{(blow + strong) / recovery:.1f}", f"{(blow + strong) / quick:.1f}",
                    f"{(2 * blow + strong) / quick:.1f}" if skill in PAIRS and not two else "", str(level_of(row, values)),
                    f"{100 * find_share(row, table, values):.0f}%", ", ".join(sold)))
    return out


def aligned(rows):
    widths = [max(len(r[i]) for r in rows) for i in range(len(rows[0]))]
    return "\n".join("  ".join(c.ljust(w) for c, w in zip(r, widths)).rstrip() for r in rows)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("skills", nargs="+", metavar="SKILL")
    ap.add_argument("--faster", type=int, default=40)
    ap.add_argument("--might", type=int, default=0)
    args = ap.parse_args(argv)
    tables = [rows_of(TABLES / "items" / name) for name in ("melee.tsv", "ranged.tsv")]
    shops = rows_of(TABLES / "shops.tsv")
    values = treasure_values((ROOT / "src" / "rules" / "loot.cpp").read_text(encoding="utf-8"))
    for skill in args.skills:
        lines = [line for table in tables for line in lines_of(skill, table, shops, values, args.faster, args.might)]
        if not lines:
            known = sorted({r["skill"] for table in tables for r in table})
            print(f"{skill}: no weapon has it ({', '.join(known)})", file=sys.stderr)
            return 2
        print(aligned([HEADER, *lines]) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
