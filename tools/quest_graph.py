#!/usr/bin/env python3
"""The quest graph (plan quest-graph): what unlocks what, and the dead ends, from content/.

    tools/quest_graph.py           a tree of the quests, then the notes
    tools/quest_graph.py --dot     the same edges for Graphviz (no notes)

Edges, from the quest that comes first: `needs` (done before this is offered), `during` (offered while that one runs),
`with` (taken together with it), `item ID` (that one rewards or hands over what this goal brings).
Notes: a quest item a goal asks for that no quest, map or shop gives; a rewarded or handed over quest item nothing
uses (a goal, a talk `needs`, a map's `key` lock); a `later` piece; a tier 2 class no quest promotes to (tier 3,
`promote CLASS path`, is not checked). Notes are not errors: an unfinished story has dead ends on purpose (not in `make check`; bin/tablecheck checks the tables).
"""

import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from table import read_tsv  # noqa: E402

CONTENT = Path(__file__).resolve().parent.parent / "content"


def records(path):
    """A table's rows as dicts by column name."""
    header, rows = read_tsv(path.read_text(encoding="utf-8"))
    return [dict(zip(header, r)) for r in rows]


def goal_items(goal):
    """The item ids a goal names (`colours` and `mixes` pieces name none: any reagent or potion does)."""
    words = goal.split()
    if words[:1] in (["bring"], ["show"]):
        return words[1::2]
    if words[:1] == ["raise"]:
        return words[1:2]
    if words[:1] != ["pieces"]:
        return []
    items = []
    for piece in " ".join(words[1:]).split("|"):
        what = piece.split()[1:]
        if what[:1] not in (["later"], ["colours"], ["mixes"]):
            items += what[::2]
    return items


def later_pieces(goal):
    words = goal.split()
    if words[:1] != ["pieces"]:
        return []
    pieces = [p.split() for p in " ".join(words[1:]).split("|")]
    return [p[0] for p in pieces if p[1:] == ["later"]]


class Content:
    """What the tool reads: the quests, people, items, classes, and what maps, shops and talk say of items."""

    def __init__(self, root):
        tables = root / "tables"
        self.quests = records(tables / "quests.tsv")
        self.npcs = {r["id"]: r for r in records(tables / "npcs.tsv")}
        self.classes = records(tables / "classes.tsv")
        self.quest_items = {r["id"] for r in records(tables / "items" / "quest.tsv")}
        self.shop_items = set()
        for shop in records(tables / "shops.tsv"):
            self.shop_items.update(shop.get("stock", "").split()[::2])
        self.map_items = set()
        self.map_keys = set()  # items a chest or a mover takes as its key
        self.walkers = {}  # person: the maps they walk
        self.doors = {}  # building: the maps with a door to it
        for path in sorted(root.glob("maps/*/*/*.map")):
            if path.parent.parent.name == "test":
                continue
            self._read_map(path.parent.name, path.read_text(encoding="utf-8"))
        self.talk_items = set()
        for path in sorted(root.glob("talk/**/*.txt")):
            for line in path.read_text(encoding="utf-8").splitlines():
                if line.startswith("needs "):
                    self.talk_items.update(re.findall(r"\bitem:(\w+)", line))

    def _read_map(self, name, text):
        for line in text.splitlines():
            words = line.split("#")[0].split()
            if not words:
                continue
            self.map_keys.update(b for a, b in zip(words, words[1:]) if a == "key")
            if words[0] == "item" and len(words) > 1:
                self.map_items.add(words[1])
            elif words[0] == "chest" and "holds" in words:
                self.map_items.update(words[words.index("holds") + 1:])
            elif words[0] == "walker" and len(words) > 1:
                self.walkers.setdefault(words[1], set()).add(name)
            elif words[0] == "door" and "screen" in words[:-1]:
                self.doors.setdefault(words[words.index("screen") + 1], set()).add(name)

    def person(self, npc):
        """"id (map)": where the person is found, `?` when no map has them."""
        maps = self.walkers.get(npc, set()) | self.doors.get(self.npcs.get(npc, {}).get("building", ""), set())
        return f"{npc} ({', '.join(sorted(maps)) or '?'})"


def edges(quests):
    """{(from, to): [labels]}, in the table's order of `to`."""
    found = {}

    def add(a, b, label):
        if a != b and label not in found.setdefault((a, b), []):
            found[(a, b)].append(label)

    for q in quests:
        for other in q.get("needs", "").split():
            add(other, q["id"], "needs")
        if q.get("during"):
            add(q["during"], q["id"], "during")
        if q.get("with"):
            add(q["with"], q["id"], "with")
        for item in goal_items(q["goal"]):
            for source in quests:
                if item == source.get("item") or item in source.get("gives", "").split():
                    add(source["id"], q["id"], f"item {item}")
    return found


def notes(content):
    given = content.shop_items | content.map_items
    used = content.talk_items | content.map_keys
    for q in content.quests:
        given.update([q.get("item", "")], q.get("gives", "").split())
        used.update(goal_items(q["goal"]))
        if not q.get("giver"):  # the party has its goal's items from a new game
            given.update(goal_items(q["goal"]))
    out = []
    for q in content.quests:
        for item in dict.fromkeys(goal_items(q["goal"])):
            if item in content.quest_items and item not in given:
                out.append(f"{q['id']}: asks for {item}, which no quest, map or shop gives")
        for item in dict.fromkeys([q.get("item", ""), *q.get("gives", "").split()]):
            if item in content.quest_items and item not in used:
                out.append(f"{q['id']}: gives {item}, which nothing uses")
        out += [f"{q['id']}: piece {name} is later" for name in later_pieces(q["goal"])]
    promoted = {q.get("promote") for q in content.quests}
    out += [f"class {c['id']}: no quest promotes to it"
            for c in content.classes if c["tier"] == "2" and c["id"] not in promoted]
    return out


def details(content, q):
    """The lines under a quest's name."""
    giver = content.person(q["giver"]) if q.get("giver") else "none (the party's from a new game)"
    if q.get("to"):
        giver += f", to {content.person(q['to'])}"
    reward = [f"{q[column]} {unit}" for column, unit in (("experience", "xp"), ("gold", "gold")) if q.get(column)]
    if q.get("item"):
        reward.append(q["item"])
    if q.get("promote"):
        reward.append(f"promote {q['promote']}")
    if q.get("path"):
        reward.append(f"path {q['path']}")
    out = [f"giver: {giver}", f"goal: {q['goal']}", f"reward: {', '.join(reward) or '-'}"]
    taken = [f"{q['advance']} gold"] if q.get("advance") else []
    taken += q.get("gives", "").split()
    if taken:
        out.append(f"when taken: {', '.join(taken)}")
    return out


def tree(content):
    """Each quest once, under the first quest that leads to it; a later edge to it only names it."""
    by_id = {q["id"]: q for q in content.quests}
    all_edges = edges(content.quests)
    out, shown = [], set()

    def show(quest_id, depth, via):
        pad = "    " * depth
        head = f"{pad}{f'[{via}] ' if via else ''}{quest_id}"
        if quest_id in shown:
            out.append(f"{head} (above)")
            return
        shown.add(quest_id)
        q = by_id[quest_id]
        out.append(f"{head}: {q['title']}")
        out.extend(f"{pad}  {line}" for line in details(content, q))
        for (a, b), labels in all_edges.items():
            if a == quest_id and b in by_id:
                show(b, depth + 1, ", ".join(labels))

    led_to = {b for a, b in all_edges if a in by_id}
    for q in content.quests:
        if q["id"] not in led_to:
            show(q["id"], 0, "")
    for q in content.quests:  # only reached round a circle
        if q["id"] not in shown:
            show(q["id"], 0, "")
    return out


def dot(content):
    def quoted(text):
        return '"' + text.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'

    out = ["digraph quests {", "  rankdir=LR;", "  node [shape=box];"]
    for q in content.quests:
        label = "\n".join([f"{q['id']}: {q['title']}", *details(content, q)])
        out.append(f"  {quoted(q['id'])} [label={quoted(label)}];")
    for (a, b), labels in edges(content.quests).items():
        out.append(f"  {quoted(a)} -> {quoted(b)} [label={quoted(', '.join(labels))}];")
    return out + ["}"]


def main(argv):
    parser = argparse.ArgumentParser(description="What unlocks what among the quests, and the dead ends.")
    parser.add_argument("--dot", action="store_true", help="print Graphviz instead of the tree and notes")
    parser.add_argument("--content", type=Path, default=CONTENT, help="the content folder (default: the repo's)")
    args = parser.parse_args(argv)
    try:
        content = Content(args.content)
    except OSError as e:
        print(f"cannot read {e.filename}: {e.strerror}", file=sys.stderr)
        return 1
    if args.dot:
        print("\n".join(dot(content)))
        return 0
    print("\n".join(tree(content)))
    found = notes(content)
    print(f"\nNotes ({len(found)}):")
    print("\n".join(f"  {n}" for n in found) or "  none")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
