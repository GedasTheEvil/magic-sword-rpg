#!/usr/bin/env python3
"""The looks of the towns' houses (plan house-looks; design.md, Buildings of the peoples): which stand new or old, painted or bare.

    python3 tools/map/house_looks.py report          # the shares by people and town, twins side by side, outbuildings that do not fit
    python3 tools/map/house_looks.py assign [--dry]  # a draft over all regions, the same every run: swaps the ids in region.map, nothing else

A look is a decor id (`log_house_new_red`; decor.tsv): the same model, another picture. SHARES hold per people over all
regions, about so in a town. OWNERS: the houses whose owner says it (by the door's screen). A granary, barn or stable takes its house's age (the
nearest of its people). `assign` drops edits made by hand to the ids: say an owner here instead.
"""

import math
import os
import random
import re
import sys
from collections import Counter, namedtuple

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
REGIONS = os.path.join(ROOT, "content", "maps", "regions")

NP, NB, OB, OP = "new_painted", "new_plain", "old_plain", "old_faded"
SHARES = {NP: 0.4, NB: 0.2, OB: 0.2, OP: 0.2}
# people: model: look: its ids.
HOUSES = {
    "baltic": {
        "log_house": {NP: ["log_house_new_red", "log_house_new_blue"], NB: ["log_house_new"], OB: ["log_house"], OP: ["log_house_old_ochre"]},
        "log_house_small": {NP: ["log_house_small_new_ochre", "log_house_small_new_red"], NB: ["log_house_small_new"], OB: ["log_house_small"],
                            OP: ["log_house_small_old_blue"]},
        "log_house_shingle": {NP: ["log_house_shingle_new_blue", "log_house_shingle_new_ochre"], NB: ["log_house_shingle_new"],
                              OB: ["log_house_shingle"], OP: ["log_house_shingle_old_red"]},
        "log_house_elder": {NP: ["log_house_elder_new_red"], OB: ["log_house_elder"]},
        "tavern": {NP: ["tavern_new_ochre"], OB: ["tavern"], OP: ["tavern_old_blue"]},
        "smithy": {NB: ["smithy_new"], OB: ["smithy"], OP: ["smithy_old_red"]},
    },
    "slavic": {
        "izba": {NP: ["izba", "izba_green", "izba_red"], NB: ["izba_new"], OB: ["izba_old"], OP: ["izba_old_blue", "izba_old_red"]},
        "izba_long": {NP: ["izba_long"], OB: ["izba_long_old"], OP: ["izba_long_old_blue"]},
    },
    "germanic": {
        "timber_frame_house": {NP: ["timber_frame_house_ochre", "timber_frame_house_red"], NB: ["timber_frame_house"], OB: ["timber_frame_house_old"],
                               OP: ["timber_frame_house_old_ochre", "timber_frame_house_old_red"]},
        "timber_frame_cottage": {NP: ["timber_frame_cottage_ochre"], NB: ["timber_frame_cottage"], OB: ["timber_frame_cottage_old"],
                                 OP: ["timber_frame_cottage_old_ochre"]},
        "merchant_house": {NB: ["merchant_house"], OB: ["merchant_house_old"]},
    },
}
# people: outbuilding: (new, old). The Germanic ones have one look.
OUTBUILDINGS = {
    "baltic": {"granary": ("granary_new", "granary"), "barn": ("barn_new", "barn"), "stable": ("stable_new", "stable")},
    "slavic": {"ambar": ("ambar", "ambar_old"), "stable_slavic": ("stable_slavic", "stable_slavic_old")},
}
NEW, OLD = (NP, NB), (OB, OP)
OWNERS = {
    "elder": (NP,), "tavern": (NP,), "town_inn": (NP,), "hill_tavern": (NP,), "belozersk_tavern": (NP,), "crossed_keys": NEW,
    "trader_house": (NP,), "fur_trader": (NP,), "belozersk_market": (NP,), "germanic_merchant": (NP,), "merchant_store": NEW,
    "volkmar_house": NEW, "wine_merchant_house": NEW, "salt_merchant_house": OLD,  # not three twins in a row
    "old_mother": OLD, "widow_house": OLD,
}
BESIDE = 26.0  # metres between next neighbours at most

House = namedtuple("House", "town line people model x z owner")
LOOK_OF = {i: (people, model, look) for people, models in HOUSES.items() for model, looks in models.items() for look, ids in looks.items() for i in ids}
OUT_OF = {i: (people, kind, k) for people, kinds in OUTBUILDINGS.items() for kind, ids in kinds.items() for k, i in enumerate(ids)}


def read(regions=REGIONS):
    """{town: its region.map's lines}."""
    towns = {}
    for town in sorted(os.listdir(regions)):
        path = os.path.join(regions, town, "region.map")
        if os.path.exists(path):
            with open(path, encoding="utf-8") as f:
                towns[town] = f.read().split("\n")
    return towns


def places(towns):
    """The houses and the outbuildings [(town, line, id, x, z)] of the maps."""
    houses, out = [], []
    for town, lines in towns.items():
        doors = [(float(x), float(z), s) for x, z, s in re.findall(r"^door (\S+) (\S+) screen (\S+)", "\n".join(lines), re.M)]
        for n, line in enumerate(lines):
            m = re.match(r"decor (\S+) (\S+) (\S+)", line)
            if not m or m[1] not in LOOK_OF and m[1] not in OUT_OF:
                continue
            x, z = float(m[2]), float(m[3])
            if m[1] in OUT_OF:
                out.append((town, n, m[1], x, z))
                continue
            near = min(doors, key=lambda d: math.hypot(d[0] - x, d[1] - z), default=None)
            owner = near[2] if near and math.hypot(near[0] - x, near[1] - z) < 6.5 else ""
            houses.append(House(town, n, *LOOK_OF[m[1]][:2], x, z, owner))
    return houses, out


def pairs(houses):
    """Next neighbours: near each other, no third house nearer to both."""
    d = lambda a, b: math.hypot(a.x - b.x, a.z - b.z)  # noqa: E731
    near = [(i, j) for i, a in enumerate(houses) for j, b in enumerate(houses[:i]) if a.town == b.town and d(a, b) < BESIDE]
    return [(i, j) for i, j in near
            if not any(h.town == houses[i].town and max(d(h, houses[i]), d(h, houses[j])) < d(houses[i], houses[j]) for h in houses)]


def cost(ids, houses, beside):
    """How far a choice of ids is from what is wanted."""
    c = 0.0
    counts, towns = {}, {}
    for h, i in zip(houses, ids):
        look = LOOK_OF[i][2]
        counts.setdefault(h.people, Counter())[look] += 1
        towns.setdefault((h.town, h.people), Counter())[look] += 1
    for group, weight in ((counts, 3.0), (towns, 1.0)):
        for n in group.values():
            total = sum(n.values())
            c += weight * sum((n[look] - share * total) ** 2 for look, share in SHARES.items())
    for a, b in beside:
        if ids[a] == ids[b]:
            c += 8.0
        elif LOOK_OF[ids[a]][2] == LOOK_OF[ids[b]][2]:
            c += 0.7
    colours = Counter(ids)
    return c + 0.02 * sum(n * n for n in colours.values())  # the colours of a look by turns


def choose(houses):
    """An id a house: a seeded search by swaps, cooling down."""
    rnd = random.Random(17)
    choices = []
    for h in houses:
        looks = HOUSES[h.people][h.model]
        wanted = [i for look in OWNERS.get(h.owner, ()) for i in looks.get(look, [])]
        choices.append(wanted or [i for ids in looks.values() for i in ids])
    beside = pairs(houses)
    ids = [rnd.choice(c) for c in choices]
    now = cost(ids, houses, beside)
    best, least = list(ids), now
    steps = 40000
    for step in range(steps):
        k = rnd.randrange(len(ids))
        was = ids[k]
        ids[k] = rnd.choice(choices[k])
        then = cost(ids, houses, beside)
        if then <= now or rnd.random() < math.exp((now - then) / (4.0 * (1 - step / steps) + 1e-3)):
            now = then
            if now < least:
                best, least = list(ids), now
        else:
            ids[k] = was
    return best


def fitting(house_ids, houses, out):
    """The id each outbuilding should have: the age of the nearest house of its people in its town."""
    ids = []
    for town, _, i, x, z in out:
        people, kind, _ = OUT_OF[i]
        near = [(math.hypot(h.x - x, h.z - z), k) for k, h in enumerate(houses) if h.town == town and h.people == people]
        old = LOOK_OF[house_ids[min(near)[1]]][2] in OLD if near else False
        ids.append(OUTBUILDINGS[people][kind][old])
    return ids


def id_at(towns, town, line):
    return towns[town][line].split()[1]


def report(towns):
    houses, out = places(towns)
    ids = [id_at(towns, h.town, h.line) for h in houses]
    rows = {}
    for h, i in zip(houses, ids):
        for key in ((h.people, ""), (h.people, h.town)):
            rows.setdefault(key, Counter())[LOOK_OF[i][2]] += 1
    print("{:<24}{}".format("", "".join("{:>14}".format(look) for look in SHARES)))
    for (people, town), n in sorted(rows.items()):
        total = sum(n.values())
        print("{:<24}{}".format("  " + town if town else people, "".join("{:>14}".format("{} ({:.0%})".format(n[k], n[k] / total)) for k in SHARES)))
    faults = 0
    for a, b in pairs(houses):
        if ids[a] == ids[b]:
            faults += 1
            print("twins: {} {} at {} {} and {} {}".format(houses[a].town, ids[a], houses[a].x, houses[a].z, houses[b].x, houses[b].z))
    for (town, _, i, x, z), want in zip(out, fitting(ids, houses, out)):
        if i != want:
            faults += 1
            print("does not fit its house: {} {} at {} {} (its house's age: {})".format(town, i, x, z, want))
    print("{} faults".format(faults))


def assign(towns):
    """The lines with the new ids; how many changed."""
    houses, out = places(towns)
    ids = choose(houses)
    changed = 0
    for (town, line), i in list(zip(((h.town, h.line) for h in houses), ids)) + list(zip(((o[0], o[1]) for o in out), fitting(ids, houses, out))):
        was = towns[town][line]
        towns[town][line] = re.sub(r"^decor \S+", "decor " + i, was)
        changed += towns[town][line] != was
    return changed


def main(argv):
    if argv[:1] not in (["report"], ["assign"]):
        sys.exit(__doc__)
    towns = read()
    if argv[0] == "assign":
        print("{} ids changed".format(assign(towns)))
        if "--dry" not in argv:
            for town, lines in towns.items():
                with open(os.path.join(REGIONS, town, "region.map"), "w", encoding="utf-8") as f:
                    f.write("\n".join(lines))
    report(towns)


if __name__ == "__main__":
    main(sys.argv[1:])
