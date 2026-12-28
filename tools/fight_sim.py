#!/usr/bin/env python3
"""How often a party wins an indoor map, where it loses and how many rests it needs (plan fight-sim): many tries by the
game's own fight rules, a seed each.

    tools/fight_sim.py MAP [--play tests/play/PLAN.txt | --level N] [--seeds 100]
    tools/fight_sim.py MAP --play ... --fights den --rested     one fight alone, the party fresh, no rest
    tools/fight_sim.py MAP --play ... --list                    the party and the map's fights, nothing played

It is a yardstick, not a player: compare two maps, two parties or a change with it. It reports, it does not judge: not in
`make check`. For the experience, the gold and a quick estimate of the danger: tools/balance.py.

The fights: the map's `monster` lines in one sector or within 8 m on foot of each other are one, in the order of the way
from the entrance; the peaceful and the timid are left alone. --fights names others: a fight's name, or the beginning of `id`s; A+B is one fight.
Taken for granted: every door is open from the start (secret and locked ones too) and every spell mark struck, so
monsters may see and come through; no trap goes off; a fight only a lift or an upper floor leads to is left out (it says
so).

The party: of a play script (its party and hour; where it stands, `cleared`, `health` and `mana` are not read), or the
default four at --level in gear of tools/balance.py's report, without spells. It sets out whole.

The bot walks to each fight in turn and stops where it sees an enemy; it lets them come for 1.5 s, then goes at the
nearest, also at an archer who shoots from the next room. Everybody acts as soon as they can: the healing spell on the worst hurt under half health, else the quick spell
(else the first missile spell known) at what resists it less than 50 %, else the weapon. It rests under 70 % health or
with somebody unconscious before a fight, under 50 % in one when no enemy is after it or within 8 m: out by the entrance,
eight hours, back in at no cost; the dead stay dead, the living monsters are whole again.
It does not retreat, use doors or corners, drink, read scrolls, cast blessings or area spells, train, loot or count food.
A player can do all that. Unfinished: a fight over 400 s, or more than 8 rests.

The same seed gives the same result. Outdoor regions are not simulated.
The program is bin/fightsim (tools/fightsim/), run on a few cores through tools/load_gate.sh.
"""

import argparse
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from balance import aligned  # noqa: E402

PROGRAM = ROOT / "bin" / "fightsim"
JOBS = 4
ENDS = ("won", "lost", "unfinished")
MEMBER_HEADER = ("member", "class", "level", "health", "mana", "armour", "skill points")
FIGHT_HEADER = ("fight", "way m", "came", "lost", "unfin.", "health after", "rests", "seconds", "monsters")


def indoor_maps(content=ROOT / "content"):
    return sorted(p.parent.name for p in content.glob("maps/*/*/indoor.map") if p.parent.parent.name != "test")


def chunks(first, seeds, parts):
    """[(first seed, how many)] of `parts` near equal shares, the empty ones left out."""
    out = []
    for k in range(parts):
        count = seeds // parts + (k < seeds % parts)
        if count:
            out.append((first, count))
        first += count
    return out


def parse(text):
    """bin/fightsim's lines: {"members", "fights", "left": [cells], "tries": [{seed, end, dead, rounds: [...]}]}."""
    out = {"members": [], "fights": [], "left": [], "tries": []}
    for line in text.splitlines():
        kind, *cells = line.split("\t")
        if kind == "try":
            out["tries"].append({"seed": int(cells[0]), "end": cells[1], "dead": int(cells[2]), "rounds": []})
        elif kind == "round":
            out["tries"][-1]["rounds"].append(
                {"fight": cells[1], "rests": int(cells[2]), "health": float(cells[3]), "down": int(cells[4]),
                 "seconds": float(cells[5])})
        else:
            out[{"member": "members", "fight": "fights", "left": "left"}[kind]].append(cells)
    return out


def mean(values):
    values = list(values)
    return sum(values) / len(values) if values else 0.0


def percent(share):
    return f"{share * 100:.0f} %"


def spread(counts):
    return ", ".join(f"{k}: {n}" for k, n in sorted(counts.items()))


def party_lines(members, scripted):
    rows = [[*m[:6], f"{m[6]} of {m[7]}"] for m in members]
    out = aligned(MEMBER_HEADER, rows)
    for m in members:
        if scripted and int(m[6]) > int(m[7]):
            out.append(f"WARNING: {m[0]}'s skills cost {m[6]} points, level {m[2]} gives {m[7]}: stronger than a real one")
    return out


def fight_lines(fights, tries):
    rows = []
    for k, (name, way, _, what) in enumerate(fights):
        came = [t for t in tries if len(t["rounds"]) > k]
        ended = Counter(t["end"] for t in came if len(t["rounds"]) == k + 1)
        passed = [t["rounds"][k] for t in came if len(t["rounds"]) > k + 1 or t["end"] == "won"]
        rows.append([name, way, str(len(came)), str(ended["lost"]), str(ended["unfinished"]),
                     percent(mean(r["health"] for r in passed)) if passed else "-",
                     f"{mean(t['rounds'][k]['rests'] for t in came):.2f}" if came else "-",
                     f"{mean(r['seconds'] for r in passed):.0f}" if passed else "-", what])
    lines = aligned(FIGHT_HEADER, rows)
    at = lines[0].index("seconds") + len("seconds") + 2  # the last column is text: to the left
    return [line[:at] + line[at:].lstrip() for line in lines]


def seed_lines(tries):
    out = []
    for t in tries:
        out.append(f"seed {t['seed']}: {t['end']}" + (f", {t['dead']} dead" if t["dead"] else ""))
        out += [f"  {r['fight']}: health {percent(r['health'])}, {r['down']} down, {r['rests']} rests, {r['seconds']:.0f} s"
                for r in t["rounds"]]
    return out


def layout(data, scripted=False, verbose=False):
    tries = data["tries"]
    out = party_lines(data["members"], scripted) + [""]
    out += [f"NOT PLAYED: {name} ({what}): no way there on foot" for name, what in data["left"]]
    if not data["fights"]:
        return out + ["no fight on this map"]
    if not tries:
        return out + aligned(("fight", "way m", "count"), [f[:3] for f in data["fights"]])
    if verbose:
        out += seed_lines(tries) + [""]
    ends = Counter(t["end"] for t in tries)
    out.append(f"{len(tries)} tries: " + ", ".join(f"{ends[e]} {e}" for e in ENDS)
               + f" ({percent(ends['won'] / len(tries))} won)")
    if won := [t for t in tries if t["end"] == "won"]:
        out += ["of the won:",
                f"  members down at once, the most: {spread(Counter(max(r['down'] for r in t['rounds']) for t in won))}",
                f"  dead at the end: {spread(Counter(t['dead'] for t in won))}",
                f"  health at the end: {percent(mean(t['rounds'][-1]['health'] for t in won))}",
                f"  rests: {spread(Counter(sum(r['rests'] for r in t['rounds']) for t in won))}"]
    return out + [""] + fight_lines(data["fights"], tries) + [
        "health after and seconds: of those who went on; monsters may come to an earlier fight than their own"]


def simulate(arguments, first, seeds, jobs):
    """The parsed lines of all seeds; exits with the program's error."""
    def run(part):
        gate = [ROOT / "tools" / "load_gate.sh", "run", "nice", "-n", "10"] if part[1] else []
        return subprocess.run([*gate, PROGRAM, *arguments, "--first", str(part[0]), "--seeds", str(part[1])],
                              capture_output=True, text=True)

    parts = chunks(first, seeds, jobs) or [(first, 0)]
    with ThreadPoolExecutor(len(parts)) as pool:
        runs = list(pool.map(run, parts))
    for r in runs:
        if r.returncode:
            sys.stderr.write(r.stderr)
            sys.exit(r.returncode)
    data = parse(runs[0].stdout)
    for r in runs[1:]:
        data["tries"] += parse(r.stdout)["tries"]
    return data


def number(least):
    def read(text):
        if int(text) < least:
            raise argparse.ArgumentTypeError(f"{least} or more")
        return int(text)
    return read


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("map", metavar="MAP", help="an indoor map's name, or its directory")
    party = p.add_mutually_exclusive_group()
    party.add_argument("--play", metavar="SCRIPT", help="the party of a play script")
    party.add_argument("--level", type=number(1), default=1, help="else the plain default party at this level (1)")
    p.add_argument("--seeds", type=number(1), default=100, help="tries (100)")
    p.add_argument("--first", type=number(1), default=1, help="the first seed (1)")
    p.add_argument("--fights", metavar="A,B+C", help="only these, in this order")
    p.add_argument("--rested", action="store_true",
                   help="the party fresh, no rests, all monsters but those of --fights dead")
    p.add_argument("--no-magic", action="store_true", help="no spells, so no healing either")
    p.add_argument("--entrance", metavar="ID", help="where it comes in (the map's first)")
    p.add_argument("--jobs", type=number(1), default=JOBS, help=f"cores at most ({JOBS})")
    p.add_argument("--list", action="store_true", help="only the party and the fights")
    p.add_argument("-v", "--verbose", action="store_true", help="every seed's fights too")
    a = p.parse_args(argv)
    if "/" not in a.map and a.map not in indoor_maps():
        p.error(f"no indoor map {a.map} (one of {', '.join(indoor_maps())})")
    if not PROGRAM.exists():
        p.error("no bin/fightsim: run make first")
    arguments = [a.map, *(["--play", a.play] if a.play else ["--level", str(a.level)])]
    arguments += ["--fights", a.fights] if a.fights else []
    arguments += ["--entrance", a.entrance] if a.entrance else []
    arguments += ["--rested"] * a.rested + ["--no-magic"] * a.no_magic
    data = simulate(arguments, a.first, 0 if a.list else a.seeds, a.jobs)
    print(f"{a.map}, " + (f"the party of {a.play}" if a.play else f"the plain party at level {a.level}")
          + ("" if a.list else f", seeds {a.first} to {a.first + a.seeds - 1}")
          + (", rested" if a.rested else "") + (", no magic" if a.no_magic else ""))
    print("\n".join(layout(data, bool(a.play), a.verbose)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
