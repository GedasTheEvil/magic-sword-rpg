"""The rune sticks' inventory pictures (plan rune-stick-looks, design/magic.md Spell scrolls), rendered from the sticks
of tools/blender/models/rune_sticks.py.

    python3 tools/rune_sticks.py [--force] [NAME...]   renders what is missing of all 20 (--force: all of them; NAMEs:
                                                        these, always, e.g. rune_stick_fire_expert), then the sheet
    python3 tools/rune_sticks.py --sheet               the sheet alone

One look per school and rank: the school's wood (WOODS in the Blender script), the school's symbol (the spellbook's,
tools/textures/spells.py `school_sign`) in its colour on a flat peeled face, the signs of the school's rune stone of
the same rank (tools/rune_stones.py SIGNS) cut above and below it; the rank in the finish and the end rings. Paints
each stick's face mask, renders the sticks headless in Blender 5 in one run and fits them into 64 x 128 (1 x 2 cells):
media/textures/inventory/magic/rune_stick_<school>[_<rank>].png, the normal one without its rank. The sheet:
tests/out/rune_sticks.png, the sticks by school and rank, at their size and at the grid's (not shipped).
`batch` and `grid_sheet` serve tools/spell_scrolls.py too.
"""

import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "tools", "textures"))
import media_paths  # noqa: E402
import runes  # noqa: E402
import spells  # noqa: E402
from rune_stones import RANKS, SIGNS, SMALL  # noqa: E402
from ui_icons import RENDER, fit  # noqa: E402

SCRIPT = os.path.join(ROOT, "tools", "blender", "models", "rune_sticks.py")
OUT = os.path.join(ROOT, "media", "textures", "inventory", "magic")
SHEET = os.path.join(ROOT, "tests", "out", "rune_sticks.png")
CELL = 64
# The sticks there are (scrolls.tsv; design/magic.md): a stick where a stone is, so the elements up to grandmaster
# (their items plan magic-grandmaster), body up to expert (Cure Poison), spirit and mind normal only.
TOP = {"fire": "grandmaster", "air": "grandmaster", "water": "grandmaster", "earth": "grandmaster", "body": "expert",
       "spirit": "normal", "mind": "normal"}
STICKS = [(s, r) for s, top in TOP.items() for r in RANKS[:RANKS.index(top) + 1]]
FACE_W, FACE_H = 0.5, 1.6  # the face's mask over the stick in Blender (rune_sticks.py MASK_W, MASK_H)
MASK_W, MASK_H = round(1024 * FACE_W / FACE_H), 1024
# A rank's face, in fractions of the mask (y down): the symbol's middle and size (of the width), the signs' middles
# and size. The stone's signs of the rank, one more each rank.
LAYOUTS = {
    "normal": (0.5, 0.84, [], 0),
    "expert": (0.4, 0.8, [0.77], 0.6),
    "master": (0.5, 0.76, [0.17, 0.83], 0.58),
    "grandmaster": (0.42, 0.74, [0.13, 0.72, 0.9], 0.52),
}


def name(school, rank):
    return f"rune_stick_{school}" + ("" if rank == "normal" else f"_{rank}")


def parse(n):
    """(school, rank) of a stick's or scroll's picture name: rune_stick_fire, scroll_air_master."""
    parts = n.split("_")
    rank = parts[-1] if parts[-1] in RANKS else "normal"
    return (parts[-2] if rank != "normal" else parts[-1]), rank


def mask(school, rank):
    """The face's mask: red the symbol, green the signs, blue both blurred (the cuts' depth), alpha the symbol's
    outline (wider than the symbol, under it)."""
    cy, size, places, sign_size = LAYOUTS[rank]
    w, h = MASK_W, MASK_H
    white, clear = (255, 255, 255, 255), (0, 0, 0, 0)
    symbol = Image.new("RGBA", (w, h), clear)
    s = size * w
    spells.school_sign(ImageDraw.Draw(symbol), school, w / 2 - s / 2, cy * h - s / 2, s, white, round(s * 0.1),
                       hole=clear)
    signs = Image.new("RGBA", (w, h), clear)
    scale = sign_size * w / runes.CELL
    for y, sign in zip(places, SIGNS[school]):
        half = runes.CELL * scale / 2
        runes.draw_sign(ImageDraw.Draw(signs), sign, w / 2 - half, y * h - half, scale, white, round(8 * scale))
    red, green = symbol.getchannel("A"), signs.getchannel("A")
    depth = Image.merge("RGB", (red, green, red)).convert("L").point(lambda v: 255 if v else 0)
    depth = depth.filter(ImageFilter.GaussianBlur(w / 300))
    outline = red.filter(ImageFilter.MaxFilter(2 * round(w / 90) + 1))
    return Image.merge("RGBA", (red, green, depth, outline))


def batch(script, names, masks, size, force, label):
    """Renders the names whose picture is missing (all with force) in one Blender run: masks(name) is the mask, size
    the picture's (w, h) in pixels; fits each into it. Returns the names rendered."""
    todo = [n for n in names if force or not os.path.exists(media_paths.placed(os.path.join(OUT, n + ".png")))]
    if not todo:
        print(f"no {label} missing (--force makes them again)")
        return todo
    with tempfile.TemporaryDirectory() as tmp:
        mask_dir, out = os.path.join(tmp, "masks"), os.path.join(tmp, "out")
        os.makedirs(mask_dir)
        os.makedirs(out)
        for n in todo:
            masks(n).save(os.path.join(mask_dir, n + ".png"))
        subprocess.run([RENDER, "-b", "--factory-startup", "--python-exit-code", "1", "--python", script, "--", out,
                        mask_dir, "--only", ",".join(todo)], check=True, stdout=subprocess.DEVNULL)
        for n in todo:
            path = media_paths.placed(os.path.join(OUT, n + ".png"))
            fit(Image.open(os.path.join(out, n + ".png")).convert("RGBA"), *size).save(path)
            print(f"wrote {os.path.relpath(path, ROOT)}")
    return todo


def grid_sheet(path, schools, cells, size, name_of):
    """The pictures by school (rows) and rank (columns), each at its size and at the grid's beside it, on the grid's
    grey. cells: the (school, rank) there are."""
    w, h = size
    small = (w * SMALL // (2 * CELL), h * SMALL // (2 * CELL))
    cell_w, cell_h, left = w + small[0] + 16, h + 18, 60
    pic = Image.new("RGB", (left + len(RANKS) * cell_w, 16 + len(schools) * cell_h), (58, 56, 54))
    d = ImageDraw.Draw(pic)
    font = ImageFont.load_default()
    for c, rank in enumerate(RANKS):
        d.text((left + c * cell_w + 4, 2), rank, fill=(220, 200, 160), font=font)
    for r, school in enumerate(schools):
        y = 16 + r * cell_h
        d.text((4, y + h // 2), school, fill=(220, 200, 160), font=font)
        for c, rank in enumerate(RANKS):
            picture = media_paths.placed(os.path.join(OUT, name_of(school, rank) + ".png"))
            if (school, rank) not in cells or not os.path.exists(picture):
                continue
            item = Image.open(picture).convert("RGBA")
            x = left + c * cell_w
            pic.paste(item, (x, y), item)
            shrunk = item.resize(small, Image.LANCZOS)
            pic.paste(shrunk, (x + w + 4, y + (h - small[1]) // 2), shrunk)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    pic.save(path)
    print(f"wrote {os.path.relpath(path, ROOT)}")


def main(args, script, known, masks, size, sheet, label):
    """The shared command line: [--sheet] [--force] [NAME...]."""
    flags = {a for a in args if a.startswith("--")}
    names = [a for a in args if not a.startswith("--")]
    if flags - {"--sheet", "--force"}:
        sys.exit("usage: [--sheet] [--force] [NAME...]")
    unknown = [n for n in names if n not in known]
    if unknown:
        sys.exit(f"no such {label}: " + ", ".join(unknown))
    if "--sheet" not in flags or names:
        batch(script, names or known, masks, size, "--force" in flags or bool(names), label)
    sheet()
    return 0


def sheet():
    grid_sheet(SHEET, list(TOP), STICKS, (CELL, 2 * CELL), name)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:], SCRIPT, [name(s, r) for s, r in STICKS], lambda n: mask(*parse(n)), (CELL, 2 * CELL),
                  sheet, "rune stick"))
