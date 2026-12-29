"""Checks the group folders of media/ and content/ (plan media-groups; the rules: docs/development.md, Media groups).
`make check` runs it; no output and exit 0 when all is well.

    python3 -I tools/media_check.py [ROOT]

A grouped folder holds no file of its own, only group folders of its kind's GROUPS (a new group: add it here and to
development.md); a name lies only once below it (code finds a file by its name: src/core/paths.h, tools/media_paths.py);
a model and its texture lie in the same group (media/models/items/weapons/dagger.md3,
media/textures/items/weapons/dagger.png); a building's texture has its normal map beside it
(and, with fieldstones, their edges <name>_e.png), its model its detail map <name>.detail. A new file lands loose in its folder (the tools write there); move it to
its group with git mv."""
import os
import re
import sys

GROUPS = {
    "items": ["weapons", "armour", "jewellery", "alchemy", "magic", "quest", "containers", "food", "misc"],
    "monsters": ["animals", "vermin", "undead", "constructs", "mimics", "plants", "people"],
    "decor": ["buildings", "village", "trees", "plants", "rocks", "dungeons"],
    "cultures": ["baltic", "germanic", "slavic"],
    "parties": ["party"],
    "villages": ["laumkiemis", "kernave", "medvegalis", "belozersk", "ritterburg", "vilkakalnis"],
    "spells": ["fire", "air", "water", "earth", "spirit", "mind", "body", "book"],
    "maps": ["regions", "dungeons", "test"],
}
FOLDERS = {
    "media/textures/inventory": "items", "media/textures/items": "items", "media/models/items": "items",
    "media/sounds/items": "items",
    "media/textures/monsters": "monsters", "media/models/monsters": "monsters", "media/sounds/monsters": "monsters",
    "media/textures/decor": "decor", "media/models/decor": "decor",
    "media/textures/villagers": "cultures", "media/models/villagers": "cultures",
    "media/sounds/characters": "parties",
    "media/textures/npcs": "villages", "content/talk": "villages", "content/texts": "items",
    "media/textures/spells": "spells",
    "content/maps": "maps",
}
# A model folder and its textures' folder: the same name in both lies in the same group.
TWINS = [("media/models/items", "media/textures/items"), ("media/models/monsters", "media/textures/monsters"),
         ("media/models/decor", "media/textures/decor"), ("media/models/villagers", "media/textures/villagers")]

# The groups whose every texture has a normal map <name>_n.png beside it (plan building-normal-maps; docs/modeling.md);
# <name>_e.png: the fieldstones' edges (plan building-detail-textures).
RELIEF = ["media/textures/decor/buildings"]
# The groups whose every model has a detail map <name>.detail beside it (plan building-detail-textures).
DETAILED = ["media/models/decor/buildings"]


def stems(folder):
    """{stem: group} of the files one group below folder."""
    out = {}
    if os.path.isdir(folder):
        for group in sorted(os.listdir(folder)):
            if os.path.isdir(os.path.join(folder, group)):
                for name in os.listdir(os.path.join(folder, group)):
                    out.setdefault(os.path.splitext(name)[0], group)
    return out


def recoloured(name, names):
    """A model's texture in another colour, `<model>_<colour>` (tools/textures/house_colours.py), or its look,
    `<model>_<new|old>[_<paint>]` (plan house-looks; tools/blender/models/looks.py): it shares the model's."""
    colour = name.rpartition("_")[0]
    look = re.sub(r"_(new|old)(_[a-z]+)?$", "", name)
    return any(model != name and model in names and model + "_n" in names for model in (colour, look))


def check(root):
    errors = []
    for rel, kind in FOLDERS.items():
        folder = os.path.join(root, rel)
        if not os.path.isdir(folder):
            continue
        seen = {}
        for name in sorted(os.listdir(folder)):
            path = os.path.join(folder, name)
            if not os.path.isdir(path):
                errors.append(f"{rel}/{name}: not in a group: move it to one of {', '.join(GROUPS[kind])}")
            elif name not in GROUPS[kind]:
                errors.append(f"{rel}/{name}: no group '{name}' for {kind} (tools/media_check.py GROUPS, development.md)")
        for dirpath, dirs, files in os.walk(folder):
            dirs.sort()
            depth = os.path.relpath(dirpath, folder).count(os.sep) + 1 if dirpath != folder else 0
            if depth == 0:
                continue
            names = (files + dirs) if kind != "maps" else (dirs if depth == 1 else [])
            for name in sorted(names):
                where = os.path.relpath(os.path.join(dirpath, name), root)
                if name in seen:
                    errors.append(f"{where}: the name is taken by {seen[name]} (a name lies once below {rel})")
                else:
                    seen[name] = where
    for models, textures in TWINS:
        model_groups, texture_groups = stems(os.path.join(root, models)), stems(os.path.join(root, textures))
        for stem, group in sorted(model_groups.items()):
            other = texture_groups.get(stem)
            if other is not None and other != group:
                errors.append(f"{textures}/{other}/{stem}.png: in group {other}, its model in {group}")
    for rel in RELIEF:
        folder = os.path.join(root, rel)
        names = {os.path.splitext(n)[0] for n in os.listdir(folder)} if os.path.isdir(folder) else set()
        for name in sorted(names):
            kind = {"_n": "a normal map", "_e": "an edge picture"}.get(name[-2:])
            if kind and name[:-2] not in names:
                errors.append(f"{rel}/{name}.png: {kind} without its texture {name[:-2]}.png")
            elif not kind and name + "_n" not in names and not recoloured(name, names):
                errors.append(f"{rel}/{name}.png: no normal map: python3 tools/blender/normal_maps.py SCRIPT {name}")
    for rel in DETAILED:
        folder = os.path.join(root, rel)
        names = set(os.listdir(folder)) if os.path.isdir(folder) else set()
        for name in sorted(names):
            stem, kind = os.path.splitext(name)
            if kind == ".md3" and stem + ".detail" not in names:
                errors.append(f"{rel}/{name}: no detail map: python3 tools/blender/detail_maps.py SCRIPT {stem}")
            elif kind == ".detail" and stem + ".md3" not in names:
                errors.append(f"{rel}/{name}: a detail map without its model {stem}.md3")
    return errors


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    errors = check(root)
    for e in errors:
        print(e, file=sys.stderr)
    if errors:
        print(f"media_check: {len(errors)} error{'s' if len(errors) > 1 else ''}", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
