"""The rune stones' inventory pictures (plan rune-stone-looks, design/magic.md Learning), rendered from the stones of
tools/blender/models/rune_stones.py.

    python3 tools/rune_stones.py [NAME...]           renders them (all 25, or the NAMEs: rune_fire_expert, ...)
    python3 tools/rune_stones.py --sheet [NAME...]   the sheet alone, or after rendering the NAMEs

One look per school and rank: the school's symbol (the spellbook's, tools/textures/spells.py `school_sign`) large in
its colour, the rank's signs (SIGNS, drawn by tools/textures/runes.py) cut below it, one more each rank. Paints each
stone's face mask, renders the stones headless in Blender 5 and fits them into 128 x 128 (2 x 2 cells):
media/textures/inventory/magic/rune_<school>_<rank>.png. --sheet: tests/out/rune_stones.png, the stones by school and
rank, at 128 pixels and at the grid's size in a small window (not shipped).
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
from ui_icons import RENDER, fit  # noqa: E402

SCRIPT = os.path.join(ROOT, "tools", "blender", "models", "rune_stones.py")
OUT = os.path.join(ROOT, "media", "textures", "inventory", "magic")
SHEET = os.path.join(ROOT, "tests", "out", "rune_stones.png")
SIZE = 128
SMALL = 72  # two grid cells in a 1280 x 720 window
MASK = 1024
RANKS = ("normal", "expert", "master", "grandmaster")
# The signs beside the symbol, fixed per school (never per spell): each rank keeps the lower one's and adds one. No
# moon (on a Baltic item a moon is light; the dark moon is the Saturnians'), few strokes only.
SIGNS = {
    "fire": ("fire_cross", "sun", "ugniavijas"),
    "air": ("bird", "winds_cross", "sky_fork"),
    "water": ("rain_straight", "rain_hill", "time_waves"),
    "earth": ("land_crossed", "grain", "tree"),
    "body": ("snake", "grass"),
    "spirit": ("bird", "star"),
    "mind": ("odd_eye", "time_knot"),
}
# The stones there are (the user, 2026-12-30; design/magic.md): the elements up to grandmaster, the self schools up to
# master (their grandmaster spells come from books only).
STONES = [(school, rank) for school in SIGNS for rank in RANKS[:len(SIGNS[school]) + 1]]
# A rank's face, in fractions of the mask (y down): the symbol's middle and size, the signs' middles and size.
LAYOUTS = {
    "normal": ((0.5, 0.5), 0.60, [], 0),
    "expert": ((0.5, 0.36), 0.46, [(0.5, 0.775)], 0.25),
    "master": ((0.5, 0.37), 0.44, [(0.31, 0.75), (0.69, 0.75)], 0.26),
    "grandmaster": ((0.5, 0.42), 0.38, [(0.25, 0.69), (0.5, 0.80), (0.75, 0.69)], 0.23),
}


def name(school, rank):
    return f"rune_{school}_{rank}"


def mask(school, rank):
    """The face's mask: red the symbol, green the signs, blue both blurred (the cuts' depth)."""
    (cx, cy), size, places, sign_size = LAYOUTS[rank]
    white, clear = (255, 255, 255, 255), (0, 0, 0, 0)
    symbol = Image.new("RGBA", (MASK, MASK), clear)
    s = size * MASK
    spells.school_sign(ImageDraw.Draw(symbol), school, cx * MASK - s / 2, cy * MASK - s / 2, s, white, round(s * 0.1),
                       hole=clear)
    signs = Image.new("RGBA", (MASK, MASK), clear)
    scale = sign_size * MASK / runes.CELL
    for (x, y), sign in zip(places, SIGNS[school]):
        half = runes.CELL * scale / 2
        runes.draw_sign(ImageDraw.Draw(signs), sign, x * MASK - half, y * MASK - half, scale, white, round(7 * scale))
    red, green = symbol.getchannel("A"), signs.getchannel("A")
    depth = Image.merge("RGB", (red, green, red)).convert("L").point(lambda v: 255 if v else 0)
    depth = depth.filter(ImageFilter.GaussianBlur(MASK / 300))
    return Image.merge("RGB", (red, green, depth))


def render(names):
    with tempfile.TemporaryDirectory() as tmp:
        masks, out = os.path.join(tmp, "masks"), os.path.join(tmp, "out")
        os.makedirs(masks)
        os.makedirs(out)
        for n in names:
            _, school, rank = n.split("_")
            mask(school, rank).save(os.path.join(masks, n + ".png"))
        subprocess.run([RENDER, "-b", "--factory-startup", "--python-exit-code", "1", "--python", SCRIPT, "--", out, masks,
                        "--only", ",".join(names)], check=True, stdout=subprocess.DEVNULL)
        for n in names:
            path = media_paths.placed(os.path.join(OUT, n + ".png"))
            fit(Image.open(os.path.join(out, n + ".png")).convert("RGBA"), SIZE, SIZE).save(path)
            print(f"wrote {os.path.relpath(path, ROOT)}")


def sheet():
    """The stones by school (rows) and rank (columns), each at 128 pixels and at SMALL beside it, on the grid's grey."""
    cell_w, cell_h, left = SIZE + SMALL + 12, SIZE + 18, 60
    schools = list(SIGNS)
    pic = Image.new("RGB", (left + len(RANKS) * cell_w, 16 + len(schools) * cell_h), (58, 56, 54))
    d = ImageDraw.Draw(pic)
    font = ImageFont.load_default()
    for c, rank in enumerate(RANKS):
        d.text((left + c * cell_w + 4, 2), rank, fill=(220, 200, 160), font=font)
    for r, school in enumerate(schools):
        y = 16 + r * cell_h
        d.text((4, y + SIZE // 2), school, fill=(220, 200, 160), font=font)
        for c, rank in enumerate(RANKS):
            path = media_paths.placed(os.path.join(OUT, name(school, rank) + ".png"))
            if (school, rank) not in STONES or not os.path.exists(path):
                continue
            stone = Image.open(path).convert("RGBA")
            x = left + c * cell_w
            pic.paste(stone, (x, y), stone)
            small = stone.resize((SMALL, SMALL), Image.LANCZOS)
            pic.paste(small, (x + SIZE + 4, y + (SIZE - SMALL) // 2), small)
    os.makedirs(os.path.dirname(SHEET), exist_ok=True)
    pic.save(SHEET)
    print(f"wrote {os.path.relpath(SHEET, ROOT)}")


def main(args):
    want_sheet = args[:1] == ["--sheet"]
    names = args[1:] if want_sheet else args
    known = [name(s, r) for s, r in STONES]
    unknown = [n for n in names if n not in known]
    if unknown:
        sys.exit("no such stone: " + ", ".join(unknown) + " (tools/rune_stones.py STONES)")
    if names or not want_sheet:
        render(names or known)
    if want_sheet:
        sheet()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
