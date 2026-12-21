"""Paint the rune signs (plan letters-runes, game-lore.md Runes) and the rune items' inventory pictures.

    python3 tools/textures/runes.py [--only signs|items]

    media/textures/runes/signs.png                  512 x 64n RGBA: the signs' atlas, a 64 x 64 cell per row of
                                                    content/tables/rune_signs.tsv in its order, 8 a row: white
                                                    strokes on nothing (the info box tints them in its ink)
    media/textures/inventory/<group>/rune_staff.png     64 x 192 RGBA (1 x 3 grid cells): a staff of ash, signs cut
                                                        along it
    media/textures/inventory/<group>/painted_cloth.png  128 x 128 RGBA (2 x 2): a linen cloth, signs painted in red

Each sign is a few cut strokes, straight lines and sharp angles (carved with a knife, not written), our own drawing
after Baltic folk signs (the sun, the fire, the tree of life, the grass snake's zigzag); a few are letters borrowed
from the neighbours. A rune_signs.tsv row without a drawing here is an error. Once written the PNGs are the source:
repaint them by hand and the game shows them without a rebuild; run this again only to start one over (it
overwrites what it writes; a new sign row: run it again, the atlas grows).
"""

import os
import random
import sys

from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
TABLES = os.path.join(ROOT, "content", "tables")
SIGNS_OUT = os.path.join(ROOT, "media", "textures", "runes", "signs.png")
ITEMS_OUT = os.path.join(ROOT, "media", "textures", "inventory", "quest")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import media_paths  # noqa: E402  (plan media-groups: files in group folders)

CELL = 64  # a sign's cell, the game's RUNE_SIGN_PIXELS
COLUMNS = 8  # the game's RUNE_SIGN_COLUMNS
SS = 4  # supersampling: drawn at SS times the size, then scaled down

# The signs on a 64 x 64 grid (y down): each a list of strokes, a stroke a polyline; a closed one repeats its first
# point.
SIGNS = {
    "sun": [[(32, 14), (50, 32), (32, 50), (14, 32), (32, 14)],
            [(32, 13), (32, 5)], [(51, 32), (59, 32)], [(32, 51), (32, 59)], [(13, 32), (5, 32)],
            [(42, 22), (49, 15)], [(42, 42), (49, 49)], [(22, 42), (15, 49)], [(22, 22), (15, 15)]],
    "moon": [[(42, 6), (22, 16), (16, 32), (22, 48), (42, 58)], [(42, 6), (30, 20), (28, 32), (30, 44), (42, 58)]],
    "star": [[(32, 6), (32, 58)], [(10, 19), (54, 45)], [(54, 19), (10, 45)]],
    "fire": [[(12, 56), (52, 56)], [(12, 56), (16, 30), (25, 42), (32, 8), (39, 42), (48, 30), (52, 56)]],
    "water": [[(6, 22), (14, 14), (22, 22), (30, 14), (38, 22), (46, 14), (54, 22), (58, 18)],
              [(6, 44), (14, 36), (22, 44), (30, 36), (38, 44), (46, 36), (54, 44), (58, 40)]],
    "wind": [[(6, 16), (40, 16), (50, 6)], [(6, 32), (48, 32), (58, 22)], [(6, 48), (38, 48), (48, 58)]],
    "earth": [[(32, 6), (58, 32), (32, 58), (6, 32), (32, 6)], [(20, 20), (44, 44)], [(44, 20), (20, 44)]],
    "tree": [[(32, 6), (32, 58)], [(20, 22), (32, 10), (44, 22)], [(16, 36), (32, 22), (48, 36)],
             [(12, 50), (32, 34), (52, 50)]],
    "grass": [[(12, 58), (6, 30)], [(12, 58), (20, 34)], [(32, 58), (26, 14)], [(32, 58), (40, 24)],
              [(52, 58), (46, 30)], [(52, 58), (58, 36)]],
    "grain": [[(32, 58), (32, 6)], [(20, 10), (32, 20), (44, 10)], [(20, 22), (32, 32), (44, 22)],
              [(22, 34), (32, 42), (42, 34)]],
    "snake": [[(30, 58), (20, 50), (42, 42), (20, 34), (42, 26), (30, 18)],
              [(30, 18), (24, 10), (32, 4), (40, 12), (30, 18)]],
    "horse": [[(18, 58), (24, 28), (30, 12), (28, 4)], [(30, 12), (36, 12), (56, 30), (48, 36), (36, 26), (40, 58)],
              [(36, 18), (40, 20)]],
    "elk": [[(32, 30), (38, 42), (32, 58), (26, 42), (32, 30)],
            [(28, 34), (14, 24), (8, 8)], [(14, 24), (18, 8)], [(20, 29), (26, 14)],
            [(36, 34), (50, 24), (56, 8)], [(50, 24), (46, 8)], [(44, 29), (38, 14)]],
    "bird": [[(6, 18), (32, 36), (58, 18)], [(32, 36), (32, 56)], [(24, 56), (32, 48), (40, 56)], [(32, 36), (32, 26)]],
    "axe": [[(22, 58), (36, 8)], [(33, 16), (54, 8), (54, 34), (28, 26)]],
    "spear": [[(32, 58), (32, 26)], [(32, 4), (41, 17), (32, 28), (23, 17), (32, 4)], [(24, 46), (40, 46)]],
    "bow": [[(22, 6), (38, 20), (38, 44), (22, 58)], [(22, 6), (22, 58)], [(8, 32), (54, 32)],
            [(46, 24), (56, 32), (46, 40)]],
    "house": [[(12, 58), (12, 32), (32, 12), (52, 32), (52, 58), (12, 58)], [(32, 12), (42, 4)], [(32, 12), (22, 4)],
              [(27, 58), (27, 42), (37, 42), (37, 58)]],
    "latin_r": [[(20, 58), (20, 6), (40, 6), (48, 16), (40, 28), (20, 28)], [(32, 28), (48, 58)]],
    "cyrillic_zhe": [[(32, 6), (32, 58)], [(10, 6), (32, 32), (10, 58)], [(54, 6), (32, 32), (54, 58)]],
    "norse_arrow": [[(32, 6), (32, 58)], [(14, 26), (32, 6), (50, 26)]],
    "odd_eye": [[(6, 32), (32, 16), (58, 32), (32, 48), (6, 32)], [(32, 25), (39, 32), (32, 39), (25, 32), (32, 25)],
                [(32, 48), (26, 60)]],
}


def read_tsv(path):
    rows, header = [], None
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            cells = line.split("\t")
            if header is None:
                header = cells
            else:
                rows.append(dict(zip(header, cells)))
    return rows


def draw_sign(d, sign, x0, y0, scale, colour, width):
    """The sign's strokes at (x0, y0), its 64 grid scaled by scale."""
    for stroke in SIGNS[sign]:
        points = [(x0 + x * scale, y0 + y * scale) for x, y in stroke]
        d.line(points, fill=colour, width=width, joint="curve")
        r = width / 2  # the stroke's ends cut square-ish, not left thin
        for x, y in (points[0], points[-1]):
            d.rectangle((x - r + 1, y - r + 1, x + r - 1, y + r - 1), fill=colour)


def signs_atlas(ids):
    rows = (len(ids) + COLUMNS - 1) // COLUMNS
    n = CELL * SS
    pic = Image.new("RGBA", (COLUMNS * n, rows * n), (255, 255, 255, 0))
    d = ImageDraw.Draw(pic)
    for i, sign in enumerate(ids):
        x, y = i % COLUMNS * n, i // COLUMNS * n
        draw_sign(d, sign, x, y, SS, (255, 255, 255, 255), 5 * SS)
    return pic.resize((COLUMNS * CELL, rows * CELL), Image.LANCZOS)


def rune_staff():
    w, h = 64 * SS, 192 * SS
    pic = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    shadow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    x0, x1, y0, y1 = 20 * SS, 44 * SS, 6 * SS, 186 * SS
    ImageDraw.Draw(shadow).rounded_rectangle((x0 + 3 * SS, y0 + 3 * SS, x1 + 3 * SS, y1 + 3 * SS), 8 * SS,
                                             fill=(0, 0, 0, 110))
    pic = Image.alpha_composite(pic, shadow.filter(ImageFilter.GaussianBlur(3 * SS)))
    d = ImageDraw.Draw(pic)
    d.rounded_rectangle((x0, y0, x1, y1), 8 * SS, fill=(196, 160, 112), outline=(98, 70, 40), width=2 * SS)
    d.rectangle((x0 + 3 * SS, y0 + 4 * SS, x0 + 7 * SS, y1 - 4 * SS), fill=(214, 182, 136))  # the lit side
    rng = random.Random(3)
    for _ in range(40):  # the grain
        y = rng.randrange(y0 + 8 * SS, y1 - 8 * SS)
        x = rng.randrange(x0 + 4 * SS, x1 - 4 * SS)
        d.line((x, y, x, y + rng.randrange(6, 20) * SS), fill=(176, 140, 94), width=SS)
    for k, sign in enumerate(("sun", "horse", "tree", "snake", "grain", "latin_r")):  # cut in, dark
        draw_sign(d, sign, 22 * SS, (14 + k * 28) * SS, SS * 20 / 64, (74, 48, 26), 2 * SS)
    d.rectangle((x0, y1 - 22 * SS, x1, y1 - 18 * SS), fill=(120, 30, 26))  # a red band near the foot
    return pic.resize((64, 192), Image.LANCZOS)


def painted_cloth():
    n = 128 * SS
    pic = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    shadow = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    x0, y0, x1, y1 = 12 * SS, 10 * SS, 116 * SS, 112 * SS
    ImageDraw.Draw(shadow).rectangle((x0 + 3 * SS, y0 + 3 * SS, x1 + 3 * SS, y1 + 3 * SS), fill=(0, 0, 0, 110))
    pic = Image.alpha_composite(pic, shadow.filter(ImageFilter.GaussianBlur(3 * SS)))
    d = ImageDraw.Draw(pic)
    d.rectangle((x0, y0, x1, y1), fill=(232, 222, 196), outline=(170, 156, 124), width=SS)
    rng = random.Random(5)
    for y in range(y0, y1, 3 * SS):  # the weave
        d.line((x0, y, x1, y), fill=(220, 208, 180), width=SS)
    for x in range(x0 + 2 * SS, x1, 6 * SS):  # the fringe at the foot
        d.line((x, y1, x + rng.randrange(-1, 2) * SS, y1 + 8 * SS), fill=(200, 188, 156), width=SS)
    red = (168, 36, 28)
    for x in range(x0 + 4 * SS, x1 - 4 * SS, 8 * SS):  # a woven band of zigzag at the top
        d.line((x, y0 + 10 * SS, x + 4 * SS, y0 + 5 * SS, x + 8 * SS, y0 + 10 * SS), fill=red, width=SS * 2)
    for k, sign in enumerate(("moon", "water", "elk", "bow", "cyrillic_zhe", "star")):
        cx, cy = x0 + (14 + k % 3 * 32) * SS, y0 + (20 + k // 3 * 38) * SS
        draw_sign(d, sign, cx, cy, SS * 28 / 64, red, 3 * SS)
    return pic.resize((128, 128), Image.LANCZOS)


def save(pic, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    pic.save(path)
    print("wrote", os.path.relpath(path, ROOT))


def main(args):
    only = args[1] if args[:1] == ["--only"] else None
    if only in (None, "signs"):
        ids = [r["id"] for r in read_tsv(os.path.join(TABLES, "rune_signs.tsv"))]
        missing = [i for i in ids if i not in SIGNS]
        if missing:
            sys.exit("rune_signs.tsv: no drawing for " + ", ".join(missing) + " (tools/textures/runes.py SIGNS)")
        save(signs_atlas(ids), SIGNS_OUT)
    if only in (None, "items"):
        save(rune_staff(), media_paths.placed(os.path.join(ITEMS_OUT, "rune_staff.png")))
        save(painted_cloth(), media_paths.placed(os.path.join(ITEMS_OUT, "painted_cloth.png")))


if __name__ == "__main__":
    main(sys.argv[1:])
