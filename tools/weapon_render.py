#!/usr/bin/env python3
"""Weapons from Blender in one batch: model, texture and picture of a whole range (swords, axes, spears, bows ...).

    tools/weapon_render.py --skill sword              what is missing of the skill's weapons, then their sheet
    tools/weapon_render.py iron_sword steel_sword     the same for these rows
      --force      make again what is there: models, textures and pictures
      --pictures   pictures only, always made again (after a change of WEAPONS or RANGED)
      --sheet OUT  the sheet (default tmp/weapon_render.png): every chosen weapon side by side, its name, attack bonus, cells
      --sheet-only no render
      --samples N  Cycles samples of a picture (default 64)

One Blender run makes all models, one all pictures: starting Blender for each weapon costs far more than the weapon.
A new weapon needs first, else the tool says what is missing and renders nothing:

* its row in content/tables/items/melee.tsv or ranged.tsv, with its `model`;
* a build_<model> in tools/blender/models/items.py, named in ITEMS and BUILDERS, or in a range's own script whose BUILDERS,
  COL and SPECS items.py takes in (swords.py; shared blades, guards and pommels: weapon_parts.py);
* its line in WEAPONS (in the hand) or RANGED (on the back) of tools/blender/models/paper_doll.py: model, length, grip.

A row without a model is built in paper_doll.py itself (the axe, the staff): a picture only. New files go into the group
folder `weapons`; the row's doll_offset is written. Look at the sheet after each run. Armour, shields and all else worn
is fitted to the bodies: tools/paper_doll.py.
"""

import argparse
import ast
import os
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import media_paths  # noqa: E402
import paper_doll  # noqa: E402

ROOT = paper_doll.ROOT
MODELS = os.path.join(ROOT, "tools", "blender", "models")
GROUP = "weapons"
FONT = os.path.join(ROOT, "media", "fonts", "DejaVuSansCondensed-Bold.ttf")


def read_weapons(items_dir=paper_doll.ITEMS):
    """{id: {column: cell}} of melee.tsv and ranged.tsv, in the tables' order."""
    rows = {}
    for name in ("melee.tsv", "ranged.tsv"):
        header = None
        with open(os.path.join(items_dir, name), encoding="utf-8") as f:
            for line in f.read().split("\n"):
                if not line.strip() or line.lstrip().startswith("#"):
                    continue
                cells = line.split("\t")
                if header is None:
                    header = cells
                    continue
                rows[cells[0]] = dict(zip(header, cells + [""] * (len(header) - len(cells))))
    return rows


def dict_keys(path, name):
    """The string keys of the module-level dict `name` of a Blender script (read as text: no Blender here), with those of
    another script's it takes in (`**swords.BUILDERS`)."""
    with open(path, encoding="utf-8") as f:
        tree = ast.parse(f.read())
    for node in tree.body:
        if isinstance(node, ast.Assign) and any(isinstance(t, ast.Name) and t.id == name for t in node.targets) \
                and isinstance(node.value, ast.Dict):
            keys = {k.value for k in node.value.keys if isinstance(k, ast.Constant)}
            for key, value in zip(node.value.keys, node.value.values):
                if key is None and isinstance(value, ast.Attribute) and isinstance(value.value, ast.Name):
                    keys |= dict_keys(os.path.join(os.path.dirname(path), value.value.id + ".py"), value.attr)
            return keys
    raise SystemExit(f"{path}: no dict {name}")


def choose(rows, ids, skill):
    """The ids chosen, and what is wrong with the choice."""
    errors = [f"{i}: no row in melee.tsv or ranged.tsv" for i in ids if i not in rows]
    chosen = [i for i in rows if i in ids or (skill and rows[i]["skill"] == skill)]
    if skill and not any(r["skill"] == skill for r in rows.values()):
        errors.append(f"--skill {skill}: no weapon has it ({', '.join(sorted({r['skill'] for r in rows.values()}))})")
    return chosen, errors


def unregistered(rows, chosen, placed, builders):
    """What the Blender scripts do not know yet of the chosen weapons."""
    errors = []
    for i in chosen:
        if i not in placed:
            errors.append(f"{i}: not in WEAPONS or RANGED (tools/blender/models/paper_doll.py)")
        model = rows[i]["model"]
        if model and model not in builders:
            errors.append(f"{i}: no builder of the model {model} in BUILDERS (tools/blender/models/items.py)")
    return errors


def files(row, root=ROOT):
    """The weapon's model, its texture (None without a model) and its picture, wherever they lie now."""
    media = os.path.join(root, "media")
    model, texture = row["model"], row["texture"] or row["model"]
    return (media_paths.placed(os.path.join(media, "models", "items", model + ".md3")) if model else None,
            media_paths.placed(os.path.join(media, "textures", "items", texture + ".png")) if model else None,
            media_paths.placed(os.path.join(media, "textures", "inventory", (row["picture"] or row["id"]) + ".png")))


def work(rows, chosen, force, pictures, root=ROOT):
    """The models and the weapons' pictures to make. A new model means a new picture of every chosen weapon with it."""
    models, shots = [], []
    for i in chosen:
        model, texture, picture = files(rows[i], root)
        if model and not pictures and (force or not (os.path.exists(model) and os.path.exists(texture))):
            if rows[i]["model"] not in models:
                models.append(rows[i]["model"])
        if force or pictures or rows[i]["model"] in models or not os.path.exists(picture):
            shots.append(i)
    return models, shots


def into_group(path):
    """A new file lands loose in its folder: into the group's (tools/media_check.py)."""
    folder, name = os.path.split(path)
    if path and os.path.exists(path) and os.path.basename(folder) != GROUP and os.path.basename(folder) in ("items", "inventory"):
        os.makedirs(os.path.join(folder, GROUP), exist_ok=True)
        os.rename(path, os.path.join(folder, GROUP, name))


def stamp(path):
    return os.stat(path).st_mtime_ns if path and os.path.exists(path) else 0


def make(rows, models, shots, samples):
    """Runs Blender (once for the models, once for the pictures); a file it did not write is an error."""
    of_models = [i for i in rows if rows[i]["model"] in models]
    before = {p: stamp(p) for i in of_models for p in files(rows[i])[:2]}
    if models:
        print(f"models: {', '.join(models)}", flush=True)
        run = subprocess.run([paper_doll.RENDER, "-b", "--python-exit-code", "1", "--python", os.path.join(MODELS, "items.py"), "--",
                              "--export", "--only", ",".join(models)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        old = [p for p, t in before.items() if stamp(p) == t]
        if run.returncode or old:
            print("\n".join(run.stdout.split("\n")[-30:]))
            raise SystemExit("weapon_render.py: Blender failed" + (": not written: " + ", ".join(old) if old else ""))
        for path in before:
            into_group(path)
    if shots:
        print(f"pictures: {', '.join(shots)}", flush=True)
        before = {i: stamp(files(rows[i])[2]) for i in shots}
        paper_doll.main(["--only", ",".join(shots), "--samples", str(samples)])
        old = [i for i in shots if stamp(files(rows[i])[2]) == before[i]]
        if old:
            raise SystemExit("weapon_render.py: no picture written of " + ", ".join(old))
        for i in shots:
            into_group(files(rows[i])[2])


def sheet(rows, chosen, out):
    """The chosen weapons side by side at the pictures' own size, standing on one line."""
    pictures = [(rows[i], Image.open(files(rows[i])[2]).convert("RGBA")) for i in chosen if os.path.exists(files(rows[i])[2])]
    if not pictures:
        print("no pictures: no sheet")
        return
    font, column = ImageFont.truetype(FONT, 13), 150
    top = max(p.height for _, p in pictures)
    widths = [max(column, p.width + 20) for _, p in pictures]
    board = Image.new("RGB", (sum(widths), top + 70), (96, 88, 78))
    draw = ImageDraw.Draw(board)
    x = 0
    for (row, picture), width in zip(pictures, widths):
        board.paste(picture, (x + (width - picture.width) // 2, 10 + top - picture.height), picture)
        cells = f"{picture.width // paper_doll.CELL} x {picture.height // paper_doll.CELL}"
        for line, text in enumerate((row["name"], f"{int(row['attack'] or 0):+d}   {row['damage']}", cells)):
            draw.text((x + width // 2, top + 18 + 16 * line), text, font=font, anchor="mt", fill=(240, 232, 214))
        x += width
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    board.save(out)
    print("sheet", out)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("ids", nargs="*")
    ap.add_argument("--skill")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--pictures", action="store_true")
    ap.add_argument("--sheet", default=os.path.join(ROOT, "tmp", "weapon_render.png"))
    ap.add_argument("--sheet-only", action="store_true")
    ap.add_argument("--samples", type=int, default=64)
    args = ap.parse_args(argv)
    if not args.ids and not args.skill:
        ap.error("name weapons, or a --skill")
    rows = read_weapons()
    chosen, errors = choose(rows, args.ids, args.skill)
    if not errors and not args.sheet_only:
        doll = os.path.join(MODELS, "paper_doll.py")
        errors = unregistered(rows, chosen, dict_keys(doll, "WEAPONS") | dict_keys(doll, "RANGED"),
                              dict_keys(os.path.join(MODELS, "items.py"), "BUILDERS"))
    if errors:
        print("\n".join(errors), file=sys.stderr)
        return 2
    if not args.sheet_only:
        models, shots = work(rows, chosen, args.force, args.pictures)
        if not models and not shots:
            print("nothing missing (--force or --pictures makes them again)")
        make(rows, models, shots, args.samples)
    sheet(rows, chosen, args.sheet)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
