"""Paint the spells' pictures (plan magic-normal-spells, design.md Magic): an icon per spell and the inventory pictures
of the items that teach them (spell books and rune stones).

    python3 tools/textures/spells.py [--only icons|items] [ID...]

    media/textures/spells/<icon>.png        64 x 64 RGBA: a spell's icon (spells.tsv's icon, default its id): a
                                            disc in its school's colour with the effect's sign; the spellbook, the
                                            buffs over the view
    media/textures/inventory/<id>.png       64 x 64 RGBA (one grid cell): every items/books.tsv row that teaches a
                                            spell (a book in its school's colour, the sign on its cover) and every
                                            items/runes.tsv row (a grey stone, the sign cut in, coloured)

Reads content/tables/spells.tsv and the item tables. Once written the PNGs are the source: repaint them by hand and
the game shows them without a rebuild; run this again only to start one over (it overwrites what it writes).
"""

import math
import os
import sys

from PIL import Image, ImageDraw

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
TABLES = os.path.join(ROOT, "content", "tables")
SPELLS_OUT = os.path.join(ROOT, "media", "textures", "spells")
ITEMS_OUT = os.path.join(ROOT, "media", "textures", "inventory")

S = 64
SS = 4  # supersampling: drawn at S * SS, then scaled down

# A school's colours: the disc, its dark rim.
SCHOOLS = {
    "fire": ((214, 84, 30), (110, 30, 10)),
    "air": ((120, 180, 230), (40, 80, 130)),
    "water": ((40, 110, 200), (15, 45, 100)),
    "earth": ((140, 104, 60), (70, 48, 22)),
    "spirit": ((235, 210, 120), (130, 100, 30)),
    "mind": ((160, 90, 200), (70, 30, 100)),
    "body": ((200, 60, 70), (100, 20, 30)),
    "light": ((250, 245, 200), (150, 140, 80)),
    "dark": ((70, 60, 90), (20, 15, 30)),
}
WHITE = (250, 246, 236)
INK = (40, 26, 14)


def read_tsv(path):
    """The rows of a table as dicts (header by name), comments and empty lines left out."""
    header, rows = None, []
    with open(path, encoding="utf-8") as f:
        for line in f.read().splitlines():
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            cells = [c.strip() for c in line.split("\t")]
            if header is None:
                header = cells
            else:
                rows.append(dict(zip(header, cells + [""] * (len(header) - len(cells)))))
    return rows


def finish(pic, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    pic.resize((S, S), Image.LANCZOS).save(path)
    print("wrote", os.path.relpath(path, ROOT))


# ---------------------------------------------------------------- the effects' signs, in a box (x0, y0, size)


def sign(d, effect, x0, y0, size, colour, width):
    """The effect's sign drawn in the square at (x0, y0) of side size."""
    def p(u, v):
        return (x0 + u * size, y0 + v * size)

    def line(points, w=width):
        d.line([p(u, v) for u, v in points], fill=colour, width=int(w), joint="curve")

    def disc(u, v, r, fill=colour):
        cx, cy = p(u, v)
        d.ellipse([cx - r * size, cy - r * size, cx + r * size, cy + r * size], fill=fill)

    def ring(u, v, r, w=width):
        cx, cy = p(u, v)
        d.ellipse([cx - r * size, cy - r * size, cx + r * size, cy + r * size], outline=colour, width=int(w))

    def poly(points):
        d.polygon([p(u, v) for u, v in points], fill=colour)

    if effect == "light":  # a sun: a disc and its rays
        disc(0.5, 0.5, 0.16)
        for k in range(8):
            a = k * math.pi / 4
            line([(0.5 + 0.25 * math.cos(a), 0.5 + 0.25 * math.sin(a)), (0.5 + 0.4 * math.cos(a), 0.5 + 0.4 * math.sin(a))])
    elif effect == "resist":  # a shield
        poly([(0.2, 0.15), (0.8, 0.15), (0.8, 0.5), (0.5, 0.88), (0.2, 0.5)])
    elif effect == "bolt":  # a streak to the top right, its head a ball
        line([(0.15, 0.85), (0.6, 0.4)], width * 1.4)
        line([(0.25, 0.9), (0.55, 0.6)], width * 0.8)
        line([(0.1, 0.7), (0.4, 0.45)], width * 0.8)
        disc(0.68, 0.32, 0.17)
    elif effect == "far_sight":  # an eye
        d.chord([*p(0.08, 0.25), *p(0.92, 0.95)], 200, 340, fill=colour)
        d.chord([*p(0.08, 0.05), *p(0.92, 0.75)], 20, 160, fill=colour)
        disc(0.5, 0.5, 0.12, fill=INK)
    elif effect == "feather_fall":  # a feather
        line([(0.25, 0.9), (0.75, 0.1)], width * 0.7)
        for k in range(5):
            t = 0.2 + k * 0.14
            u, v = 0.25 + 0.5 * t, 0.9 - 0.8 * t
            line([(u, v), (u - 0.2, v - 0.05)], width * 0.6)
            line([(u, v), (u + 0.05, v + 0.18)], width * 0.6)
    elif effect == "sparks":  # a zigzag and three balls
        line([(0.15, 0.8), (0.35, 0.5), (0.3, 0.45), (0.5, 0.2)], width)
        for u, v in ((0.62, 0.3), (0.75, 0.52), (0.6, 0.72)):
            disc(u, v, 0.09)
    elif effect in ("max_health", "heal"):  # a heart; heal adds a cross
        disc(0.36, 0.38, 0.17)
        disc(0.64, 0.38, 0.17)
        poly([(0.2, 0.45), (0.8, 0.45), (0.5, 0.85)])
        if effect == "heal":
            line([(0.5, 0.28), (0.5, 0.6)], width * 0.7)
            d.line([p(0.36, 0.44), p(0.64, 0.44)], fill=INK, width=int(width * 0.7))
            d.line([p(0.5, 0.3), p(0.5, 0.58)], fill=INK, width=int(width * 0.7))
    elif effect == "stone_skin":  # stones stacked
        for u, v, r in ((0.32, 0.68, 0.18), (0.68, 0.68, 0.18), (0.5, 0.36, 0.18)):
            cx, cy = p(u, v)
            d.rounded_rectangle([cx - r * size, cy - r * 0.8 * size, cx + r * size, cy + r * 0.8 * size], radius=size * 0.06, fill=colour)
    elif effect == "tremor":  # the ground cracked
        line([(0.1, 0.6), (0.9, 0.6)], width)
        line([(0.5, 0.6), (0.42, 0.75), (0.55, 0.85), (0.47, 0.95)], width * 0.7)
        line([(0.25, 0.4), (0.3, 0.25)], width * 0.6)
        line([(0.5, 0.42), (0.5, 0.2)], width * 0.6)
        line([(0.75, 0.4), (0.7, 0.25)], width * 0.6)
    elif effect == "see_life":  # an eye with a heart for its pupil
        d.chord([*p(0.08, 0.25), *p(0.92, 0.95)], 200, 340, fill=colour)
        d.chord([*p(0.08, 0.05), *p(0.92, 0.75)], 20, 160, fill=colour)
        disc(0.44, 0.47, 0.07, fill=INK)
        disc(0.56, 0.47, 0.07, fill=INK)
        d.polygon([p(0.37, 0.5), p(0.63, 0.5), p(0.5, 0.65)], fill=INK)
    elif effect == "bless":  # a star of eight points
        pts = []
        for k in range(16):
            a = k * math.pi / 8 - math.pi / 2
            r = 0.42 if k % 2 == 0 else 0.17
            pts.append((0.5 + r * math.cos(a), 0.5 + r * math.sin(a)))
        poly(pts)
    elif effect == "turn_undead":  # a skull
        disc(0.5, 0.42, 0.28)
        poly([(0.34, 0.6), (0.66, 0.6), (0.62, 0.82), (0.38, 0.82)])
        disc(0.4, 0.42, 0.08, fill=INK)
        disc(0.6, 0.42, 0.08, fill=INK)
        d.polygon([p(0.47, 0.6), p(0.53, 0.6), p(0.5, 0.52)], fill=INK)
    elif effect == "cure_fear":  # calm waves
        for v in (0.32, 0.52, 0.72):
            d.arc([*p(0.1, v - 0.12), *p(0.5, v + 0.12)], 180, 360, fill=colour, width=int(width * 0.8))
            d.arc([*p(0.5, v - 0.12), *p(0.9, v + 0.12)], 0, 180, fill=colour, width=int(width * 0.8))
    elif effect == "max_mana":  # a drop and a star
        poly([(0.5, 0.12), (0.72, 0.55), (0.28, 0.55)])
        disc(0.5, 0.6, 0.22)
        disc(0.44, 0.58, 0.06, fill=WHITE)
    elif effect == "cure_weak":  # an arrow up
        poly([(0.5, 0.1), (0.82, 0.45), (0.62, 0.45), (0.62, 0.88), (0.38, 0.88), (0.38, 0.45), (0.18, 0.45)])
    else:  # a burst (mind_blast and anything new)
        pts = []
        for k in range(14):
            a = k * math.pi / 7
            r = 0.44 if k % 2 == 0 else 0.2
            pts.append((0.5 + r * math.cos(a), 0.5 + r * math.sin(a)))
        poly(pts)


def effect_of(spell):
    """The effect's sign to draw: the bolt of Mind Blast is a burst."""
    if spell["effect"] == "bolt" and spell["school"] == "mind":
        return "burst"
    return spell["effect"]


# ---------------------------------------------------------------- the pictures


def icon(spell):
    n = S * SS
    pic = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    fill, rim = SCHOOLS[spell["school"]]
    d.ellipse([2 * SS, 2 * SS, n - 3 * SS, n - 3 * SS], fill=rim)
    d.ellipse([5 * SS, 5 * SS, n - 6 * SS, n - 6 * SS], fill=fill)
    sign(d, effect_of(spell), 14 * SS, 14 * SS, 36 * SS, WHITE, 4 * SS)
    return pic


def book(spell):
    n = S * SS
    pic = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    fill, rim = SCHOOLS[spell["school"]]
    d.rectangle([14 * SS, 6 * SS, 56 * SS, 60 * SS], fill=WHITE, outline=(150, 140, 120), width=SS)  # the pages
    d.rounded_rectangle([8 * SS, 3 * SS, 52 * SS, 59 * SS], radius=3 * SS, fill=rim)  # the cover
    d.rounded_rectangle([11 * SS, 5 * SS, 50 * SS, 57 * SS], radius=2 * SS, fill=fill)
    d.rectangle([8 * SS, 3 * SS, 14 * SS, 59 * SS], fill=rim)  # the spine
    sign(d, effect_of(spell), 17 * SS, 15 * SS, 30 * SS, WHITE, 3 * SS)
    return pic


def rune(spell):
    n = S * SS
    pic = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    fill, rim = SCHOOLS[spell["school"]]
    stone = [(10, 20), (22, 6), (46, 5), (58, 22), (56, 50), (40, 60), (16, 57), (6, 40)]
    d.polygon([(x * SS, y * SS) for x, y in stone], fill=(118, 116, 110), outline=(60, 58, 54))
    d.polygon([(x * SS, y * SS) for x, y in [(14, 22), (24, 10), (44, 9), (52, 22), (34, 20)]], fill=(140, 138, 132))
    sign(d, effect_of(spell), 16 * SS, 14 * SS, 32 * SS, rim, 4 * SS)
    sign(d, effect_of(spell), 17 * SS, 15 * SS, 30 * SS, fill, 3 * SS)
    return pic


def main(args):
    only = None
    if args[:1] == ["--only"]:
        only, args = args[1], args[2:]
    wanted = set(args)
    spells = {s["id"]: s for s in read_tsv(os.path.join(TABLES, "spells.tsv"))}
    if only in (None, "icons"):
        for s in spells.values():
            if not wanted or s["id"] in wanted:
                finish(icon(s), os.path.join(SPELLS_OUT, (s.get("icon") or s["id"]) + ".png"))
    if only in (None, "items"):
        for kind, draw in (("books", book), ("runes", rune)):
            for item in read_tsv(os.path.join(TABLES, "items", kind + ".tsv")):
                spell = spells.get(item.get("teaches", ""))
                if spell is None or (wanted and item["id"] not in wanted):
                    continue
                finish(draw(spell), os.path.join(ITEMS_OUT, (item.get("picture") or item["id"]) + ".png"))


if __name__ == "__main__":
    main(sys.argv[1:])
