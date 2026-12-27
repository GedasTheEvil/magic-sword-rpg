"""Paint the spells' pictures (plan magic-normal-spells, design.md Magic): an icon per spell, a picture per school,
the spellbook's parchment page and the inventory pictures of the items that teach spells (one per school and rank).

    python3 tools/textures/spells.py [--only icons|schools|book|items] [ID...]

    media/textures/spells/<icon>.png        64 x 64 RGBA: a spell's icon (spells.tsv's icon, default its id): the
                                            effect's sign in its school's colours, outlined, on nothing (no disc);
                                            the spellbook's grid, the buffs over the view
    media/textures/spells/school_<s>.png    128 x 64 RGBA: a school's framed picture, the grid's first cell; its
                                            middle square on the school's bookmark
    media/textures/spells/book/book.png          1024 x 618 RGB: the spellbook's parchment page, its binding left
    media/textures/inventory/<picture>.png  128 x 128 RGBA (2 x 2 grid cells, the user): the picture of the books.tsv and runes.tsv
                                            rows that teach a spell: one per school and rank (book_fire_normal,
                                            rune_fire_normal; design.md Magic), a book in the school's colour, a
                                            grey stone with the school's sign cut in; the rank's marks on it;
                                            scrolls.tsv's (plan spell-scrolls), one per school and look: a scroll
                                            128 x 64 (2 x 1 cells), a rune stick 64 x 128 (1 x 2)

Reads content/tables/spells.tsv and the item tables. Once written the PNGs are the source: repaint them by hand and
the game shows them without a rebuild; run this again only to start one over (it overwrites what it writes).
"""

import math
import os
import random
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
TABLES = os.path.join(ROOT, "content", "tables")
SPELLS_OUT = os.path.join(ROOT, "media", "textures", "spells")
ITEMS_OUT = os.path.join(ROOT, "media", "textures", "inventory")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import media_paths  # noqa: E402  (plan media-groups: files in group folders)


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


ITEM_S = 128  # an item's picture: 2 x 2 inventory cells (the user, 2026-12-19)


def finish(pic, path, size=S):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    pic.resize((size, size), Image.LANCZOS).save(path)
    print("wrote", os.path.relpath(path, ROOT))


# ---------------------------------------------------------------- the effects' signs, in a box (x0, y0, size)


def sign(d, effect, x0, y0, size, colour, width, hole=INK, shine=WHITE):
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
        disc(0.5, 0.5, 0.12, fill=hole)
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
            d.line([p(0.36, 0.44), p(0.64, 0.44)], fill=hole, width=int(width * 0.7))
            d.line([p(0.5, 0.3), p(0.5, 0.58)], fill=hole, width=int(width * 0.7))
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
        disc(0.44, 0.47, 0.07, fill=hole)
        disc(0.56, 0.47, 0.07, fill=hole)
        d.polygon([p(0.37, 0.5), p(0.63, 0.5), p(0.5, 0.65)], fill=hole)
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
        disc(0.4, 0.42, 0.08, fill=hole)
        disc(0.6, 0.42, 0.08, fill=hole)
        d.polygon([p(0.47, 0.6), p(0.53, 0.6), p(0.5, 0.52)], fill=hole)
    elif effect == "cure_fear":  # calm waves
        for v in (0.32, 0.52, 0.72):
            d.arc([*p(0.1, v - 0.12), *p(0.5, v + 0.12)], 180, 360, fill=colour, width=int(width * 0.8))
            d.arc([*p(0.5, v - 0.12), *p(0.9, v + 0.12)], 0, 180, fill=colour, width=int(width * 0.8))
    elif effect == "max_mana":  # a drop and a star
        poly([(0.5, 0.12), (0.72, 0.55), (0.28, 0.55)])
        disc(0.5, 0.6, 0.22)
        disc(0.44, 0.58, 0.06, fill=shine)
    elif effect == "cure_weak":  # an arrow up
        poly([(0.5, 0.1), (0.82, 0.45), (0.62, 0.45), (0.62, 0.88), (0.38, 0.88), (0.38, 0.45), (0.18, 0.45)])
    elif effect == "thunderbolt":  # a jagged stroke from the sky
        poly([(0.58, 0.04), (0.2, 0.54), (0.44, 0.54), (0.28, 0.96), (0.8, 0.4), (0.54, 0.4), (0.78, 0.04)])
    elif effect == "ice_spear":  # a spear of ice, leaf-shaped head at the top right, splinters beside it
        line([(0.1, 0.9), (0.56, 0.44)], width * 1.1)
        poly([(0.94, 0.06), (0.74, 0.5), (0.6, 0.56), (0.44, 0.4), (0.5, 0.26)])
        for u, v in ((0.2, 0.42), (0.62, 0.84)):
            poly([(u, v - 0.12), (u + 0.07, v), (u, v + 0.12), (u - 0.07, v)])
    elif effect == "flying_stone":  # a rock in the air, the wind of its flight behind it
        poly([(0.5, 0.18), (0.76, 0.08), (0.94, 0.3), (0.88, 0.56), (0.62, 0.64), (0.42, 0.44)])
        d.line([p(0.6, 0.3), p(0.74, 0.36), p(0.7, 0.52)], fill=hole, width=int(width * 0.5))
        for u, v, n in ((0.32, 0.44, 0.22), (0.42, 0.6, 0.3), (0.58, 0.74, 0.22)):
            line([(u, v), (u - n, v + n)], width * 0.7)
    elif effect == "blight":  # a cloud of spores with a rotten middle
        for k in range(7):
            a = k * 2 * math.pi / 7
            disc(0.5 + 0.3 * math.cos(a), 0.5 + 0.3 * math.sin(a), 0.1 + 0.035 * (k % 3))
        disc(0.5, 0.5, 0.22)
        for u, v, r in ((0.42, 0.44, 0.07), (0.58, 0.5, 0.05), (0.48, 0.62, 0.05)):
            disc(u, v, r, fill=hole)
    elif effect == "damage":  # a sword upright, a song sounding on both sides of it
        poly([(0.5, 0.03), (0.6, 0.16), (0.58, 0.64), (0.42, 0.64), (0.4, 0.16)])
        poly([(0.27, 0.63), (0.73, 0.63), (0.73, 0.73), (0.27, 0.73)])
        line([(0.5, 0.7), (0.5, 0.92)], width * 1.2)
        for r in (0.27, 0.43):
            d.arc([*p(0.5 - r, 0.36 - r), *p(0.5 + r, 0.36 + r)], 325, 395, fill=colour, width=int(width * 0.9))
            d.arc([*p(0.5 - r, 0.36 - r), *p(0.5 + r, 0.36 + r)], 145, 215, fill=colour, width=int(width * 0.9))
    elif effect == "cure_poisoned":  # a drop struck through
        poly([(0.5, 0.06), (0.74, 0.5), (0.26, 0.5)])
        disc(0.5, 0.62, 0.27)
        d.line([p(0.3, 0.8), p(0.7, 0.42)], fill=hole, width=int(width * 0.9))
    elif effect == "cure_cursed":  # a horned face struck through
        disc(0.5, 0.56, 0.3)
        poly([(0.24, 0.48), (0.08, 0.06), (0.44, 0.3)])
        poly([(0.76, 0.48), (0.92, 0.06), (0.56, 0.3)])
        d.polygon([p(0.3, 0.44), p(0.46, 0.54), p(0.34, 0.58)], fill=hole)
        d.polygon([p(0.7, 0.44), p(0.54, 0.54), p(0.66, 0.58)], fill=hole)
        d.line([p(0.12, 0.92), p(0.9, 0.34)], fill=hole, width=int(width * 2.6))
        line([(0.14, 0.92), (0.9, 0.36)], width)
    elif effect == "cure_paralysed":  # a chain's link broken open
        for a, b in ((0.06, 0.44), (0.56, 0.94)):
            d.rounded_rectangle([*p(a, 0.36), *p(b, 0.64)], radius=size * 0.13, outline=colour, width=int(width * 1.1))
        d.rectangle([*p(0.36, 0.3), *p(0.64, 0.7)], fill=0 if hole == 0 else hole)
        for u in (0.38, 0.5, 0.62):
            line([(u, 0.26), (0.5 + (u - 0.5) * 1.6, 0.08)], width * 0.7)
            line([(u, 0.74), (0.5 + (u - 0.5) * 1.6, 0.92)], width * 0.7)
    elif effect == "ring":  # a hollow ring, its flames all blown one way round
        ring(0.5, 0.5, 0.31, width)
        for k in range(7):
            a = k * 2 * math.pi / 7

            def at(r, turn, a=a):
                return (0.5 + r * math.cos(a + turn), 0.5 + r * math.sin(a + turn))
            poly([at(0.27, -0.3), at(0.4, 0.05), at(0.5, 0.62), at(0.36, 0.42), at(0.27, 0.35)])
        disc(0.5, 0.5, 0.2, fill=hole)
        disc(0.5, 0.5, 0.06)
    elif effect == "burst":  # a streak ending in a jagged blast
        line([(0.05, 0.95), (0.4, 0.6)], width * 1.4)
        pts = []
        for k in range(18):
            a = k * math.pi / 9
            r = (0.4 if k % 4 == 0 else 0.32) if k % 2 == 0 else 0.19
            pts.append((0.6 + r * math.cos(a), 0.4 + r * math.sin(a)))
        poly(pts)
        disc(0.6, 0.4, 0.1, fill=hole)
    elif effect == "coat":  # a blade in a flame
        poly([(0.5, 0.0), (0.66, 0.2), (0.72, 0.36), (0.82, 0.26), (0.92, 0.56), (0.82, 0.84), (0.62, 0.97), (0.38, 0.97),
              (0.18, 0.84), (0.08, 0.56), (0.2, 0.3), (0.3, 0.42), (0.36, 0.2)])
        for shape in ([(0.5, 0.2), (0.58, 0.32), (0.58, 0.68), (0.42, 0.68), (0.42, 0.32)],
                      [(0.3, 0.68), (0.7, 0.68), (0.7, 0.76), (0.3, 0.76)], [(0.45, 0.76), (0.55, 0.76), (0.55, 0.92), (0.45, 0.92)]):
            d.polygon([p(u, v) for u, v in shape], fill=hole)
    elif effect == "haste":  # an hourglass between speed lines
        poly([(0.4, 0.1), (0.94, 0.1), (0.94, 0.2), (0.72, 0.5), (0.94, 0.8), (0.94, 0.9), (0.4, 0.9), (0.4, 0.8), (0.62, 0.5), (0.4, 0.2)])
        for v, n in ((0.28, 0.26), (0.5, 0.4), (0.72, 0.26)):
            line([(0.36 + (0.1 if v == 0.5 else 0), v), (0.36 - n + (0.1 if v == 0.5 else 0), v)], width * 0.9)
        d.polygon([p(0.52, 0.2), p(0.82, 0.2), p(0.67, 0.42)], fill=hole)
    elif effect == "missile_guard":  # an arrow stopped by a curl of wind
        line([(0.03, 0.5), (0.36, 0.5)], width * 0.8)
        poly([(0.3, 0.36), (0.5, 0.5), (0.3, 0.64)])
        line([(0.03, 0.4), (0.12, 0.5), (0.03, 0.6)], width * 0.7)
        for r in (0.3, 0.44):
            d.arc([*p(0.48 - r, 0.5 - r), *p(0.48 + r, 0.5 + r)], 290, 430, fill=colour, width=int(width * 1.1))
    elif effect == "cone":  # a breath widening ahead, flakes in it
        for a in (-26, 0, 26):
            t = math.radians(a - 45)
            line([(0.12 + 0.12 * math.cos(t), 0.88 + 0.12 * math.sin(t)), (0.12 + 0.62 * math.cos(t), 0.88 + 0.62 * math.sin(t))], width * 0.8)
        for u, v, r in ((0.42, 0.14, 0.11), (0.8, 0.2, 0.15), (0.86, 0.58, 0.11)):
            for k in range(3):
                t = k * math.pi / 3
                line([(u - r * math.cos(t), v - r * math.sin(t)), (u + r * math.cos(t), v + r * math.sin(t))], width * 0.5)
    elif effect == "water_walk":  # a bare foot on the waves
        poly([(0.36, 0.3), (0.5, 0.24), (0.66, 0.28), (0.68, 0.42), (0.6, 0.52), (0.62, 0.62), (0.56, 0.7), (0.44, 0.7), (0.38, 0.6), (0.4, 0.48)])
        for u, v, r in ((0.33, 0.19, 0.05), (0.42, 0.13, 0.05), (0.52, 0.1, 0.055), (0.65, 0.12, 0.08)):
            disc(u, v, r)
        for v in (0.8, 0.94):
            line([(0.04 + 0.92 * k / 24, v - 0.045 * math.sin(k * math.pi / 4)) for k in range(25)], width * 0.9)
    elif effect == "hold_soul":  # a bird held by a ring
        ring(0.5, 0.5, 0.45, width * 0.9)
        poly([(0.16, 0.36), (0.4, 0.42), (0.5, 0.3), (0.6, 0.42), (0.84, 0.36), (0.66, 0.6), (0.56, 0.6), (0.62, 0.8), (0.38, 0.8), (0.44, 0.6), (0.34, 0.6)])
    elif effect == "regen":  # a heart, a turning arrow round it
        disc(0.41, 0.44, 0.12)
        disc(0.59, 0.44, 0.12)
        poly([(0.3, 0.49), (0.7, 0.49), (0.5, 0.74)])
        d.arc([*p(0.07, 0.07), *p(0.93, 0.93)], 300, 210, fill=colour, width=int(width))
        poly([(0.58, 0.02), (0.84, 0.1), (0.66, 0.3)])
    elif effect == "slowed":  # a snail
        line([(0.06, 0.86), (0.94, 0.86)], width * 1.3)
        poly([(0.62, 0.9), (0.74, 0.5), (0.86, 0.38), (0.98, 0.5), (0.94, 0.9)])
        line([(0.84, 0.44), (0.76, 0.2)], width * 0.7)
        line([(0.9, 0.44), (0.95, 0.2)], width * 0.7)
        disc(0.76, 0.19, 0.05)
        disc(0.95, 0.19, 0.05)
        disc(0.39, 0.5, 0.34)
        spiral = [(0.39 + r * math.cos(a), 0.5 + r * math.sin(a))
                  for r, a in ((0.02 + 0.23 * k / 40, k * 3.6 * math.pi / 40) for k in range(41))]
        d.line([p(u, v) for u, v in spiral], fill=hole, width=int(width * 0.7), joint="curve")
    elif effect == "stunned":  # a head hanging, stars going round over it
        disc(0.5, 0.7, 0.27)
        for u in (0.4, 0.6):  # its eyes crossed out
            for s in (-1, 1):
                d.line([p(u - 0.06, 0.68 - 0.06 * s), p(u + 0.06, 0.68 + 0.06 * s)], fill=hole, width=int(width * 0.55))
        for u, v, r in ((0.16, 0.36, 0.14), (0.5, 0.18, 0.18), (0.84, 0.36, 0.14)):
            poly([(u + (r if k % 2 == 0 else r * 0.42) * math.cos(k * math.pi / 5 - math.pi / 2),
                   v + (r if k % 2 == 0 else r * 0.42) * math.sin(k * math.pi / 5 - math.pi / 2)) for k in range(10)])
    elif effect in ("frightened", "calmed"):  # a face screaming, its hair on end; a face asleep
        disc(0.5, 0.54, 0.36)
        if effect == "frightened":
            for u in (0.2, 0.35, 0.5, 0.65, 0.8):
                poly([(u - 0.08, 0.34), (u + (u - 0.5) * 0.3, 0.02), (u + 0.08, 0.34)])
            disc(0.36, 0.46, 0.085, fill=hole)
            disc(0.64, 0.46, 0.085, fill=hole)
            d.ellipse([*p(0.4, 0.6), *p(0.6, 0.86)], fill=hole)
        else:
            for u in (0.35, 0.65):
                d.arc([*p(u - 0.1, 0.38), *p(u + 0.1, 0.56)], 10, 170, fill=hole, width=int(width * 0.7))
            d.arc([*p(0.36, 0.5), *p(0.64, 0.76)], 30, 150, fill=hole, width=int(width * 0.7))
    elif effect == "rain":  # balls falling aslant, their tails behind them
        for u, v, r, n in ((0.3, 0.42, 0.1, 0.3), (0.72, 0.36, 0.1, 0.28), (0.5, 0.78, 0.14, 0.44)):
            poly([(u - r, v - r * 0.3), (u + r * 0.3, v - r), (u + n * 0.55, v - n)])
            disc(u, v, r)
        poly([(0.8, 0.94), (0.92, 0.7), (0.84, 0.66), (0.98, 0.42), (0.7, 0.72), (0.78, 0.76)])
    elif effect == "sight":  # flames in a row out of the floor
        d.rectangle([*p(0.04, 0.84), *p(0.96, 0.95)], fill=colour)
        for u, h in ((0.2, 0.46), (0.5, 0.74), (0.8, 0.46)):
            poly([(u - 0.13, 0.8), (u - 0.14, 0.8 - h * 0.45), (u - 0.05, 0.8 - h * 0.35), (u + 0.02, 0.8 - h), (u + 0.13, 0.8 - h * 0.45), (u + 0.13, 0.8)])
    elif effect == "cloak":  # a cloak on its clasp, its hem in flames
        poly([(0.38, 0.12), (0.62, 0.12), (0.76, 0.3), (0.9, 0.8), (0.78, 0.7), (0.7, 0.96), (0.6, 0.74), (0.5, 0.98), (0.4, 0.74), (0.3, 0.96), (0.22, 0.7), (0.1, 0.8), (0.24, 0.3)])
        disc(0.5, 0.2, 0.055, fill=hole)
        d.line([p(0.5, 0.28), p(0.5, 0.68)], fill=hole, width=int(width * 0.6))
    elif effect == "strike":  # four arrows pressing in on a ball
        disc(0.5, 0.5, 0.13)
        for k in range(4):
            a = k * math.pi / 2 + math.pi / 4

            def out(r, side, a=a):
                return (0.5 + r * math.cos(a) - side * math.sin(a), 0.5 + r * math.sin(a) + side * math.cos(a))
            poly([out(0.2, 0), out(0.4, 0.17), out(0.4, 0.07), out(0.62, 0.07), out(0.62, -0.07), out(0.4, -0.07), out(0.4, -0.17)])
    elif effect == "unseen":  # an eye struck through
        d.chord([*p(0.08, 0.25), *p(0.92, 0.95)], 200, 340, fill=colour)
        d.chord([*p(0.08, 0.05), *p(0.92, 0.75)], 20, 160, fill=colour)
        disc(0.5, 0.5, 0.12, fill=hole)
        d.line([p(0.1, 0.9), p(0.9, 0.1)], fill=hole, width=int(width * 2.6))
        line([(0.12, 0.88), (0.88, 0.12)], width)
    elif effect == "way_home":  # a house, a road running to its door
        poly([(0.5, 0.04), (0.9, 0.38), (0.8, 0.38), (0.8, 0.66), (0.2, 0.66), (0.2, 0.38), (0.1, 0.38)])
        d.rectangle([*p(0.42, 0.42), *p(0.58, 0.66)], fill=hole)
        poly([(0.42, 0.72), (0.58, 0.72), (0.66, 0.97), (0.22, 0.97)])
    elif effect == "ice_burst":  # shards of ice flying apart
        for k in range(8):
            a = k * math.pi / 4 + 0.2
            near, far, side = 0.13, 0.47 if k % 2 == 0 else 0.36, 0.085
            poly([(0.5 + near * math.cos(a), 0.5 + near * math.sin(a)),
                  (0.5 + far * 0.62 * math.cos(a) - side * math.sin(a), 0.5 + far * 0.62 * math.sin(a) + side * math.cos(a)),
                  (0.5 + far * math.cos(a), 0.5 + far * math.sin(a)),
                  (0.5 + far * 0.62 * math.cos(a) + side * math.sin(a), 0.5 + far * 0.62 * math.sin(a) - side * math.cos(a))])
        disc(0.5, 0.5, 0.07)
    elif effect == "stone_rain":  # a broken rock, its pieces falling
        poly([(0.2, 0.2), (0.42, 0.05), (0.5, 0.2), (0.44, 0.44), (0.22, 0.46), (0.1, 0.34)])
        poly([(0.56, 0.18), (0.76, 0.06), (0.92, 0.24), (0.86, 0.42), (0.6, 0.46), (0.52, 0.34)])
        for u, v, r in ((0.2, 0.68, 0.09), (0.5, 0.64, 0.11), (0.78, 0.66, 0.09), (0.34, 0.9, 0.08), (0.66, 0.9, 0.09)):
            poly([(u - r, v), (u - r * 0.3, v - r), (u + r, v - r * 0.4), (u + r * 0.7, v + r * 0.8), (u - r * 0.5, v + r * 0.8)])
    elif effect == "cure_stoned":  # a face, half of it still rough stone
        d.chord([*p(0.2, 0.08), *p(0.8, 0.92)], 270, 90, fill=colour)
        poly([(0.46, 0.08), (0.28, 0.12), (0.3, 0.24), (0.14, 0.34), (0.22, 0.5), (0.12, 0.62), (0.28, 0.76), (0.26, 0.88), (0.46, 0.92)])
        disc(0.63, 0.42, 0.06, fill=hole)
        d.line([p(0.54, 0.7), p(0.7, 0.66)], fill=hole, width=int(width * 0.6))
        d.line([p(0.24, 0.42), p(0.4, 0.5), p(0.3, 0.66)], fill=hole, width=int(width * 0.5))
    elif effect == "raise":  # one standing up again, arms raised, in a light from above
        for u, v in ((0.1, 0.34), (0.26, 0.1), (0.5, 0.01), (0.74, 0.1), (0.9, 0.34)):
            line([(u, v), (0.5 + (u - 0.5) * 0.72, 0.42 + (v - 0.42) * 0.72)], width * 0.8)
        disc(0.5, 0.36, 0.11)
        poly([(0.41, 0.5), (0.24, 0.3), (0.18, 0.36), (0.38, 0.64), (0.36, 0.86), (0.64, 0.86), (0.62, 0.64), (0.82, 0.36), (0.76, 0.3), (0.59, 0.5)])
        d.rectangle([*p(0.1, 0.88), *p(0.9, 0.96)], fill=colour)
    elif effect == "share":  # a round loaf cut in four, one quarter handed out
        d.pieslice([*p(0.04, 0.18), *p(0.8, 0.94)], 0, 270, fill=colour)
        d.line([p(0.42, 0.56), p(0.04, 0.56)], fill=hole, width=int(width * 0.8))
        d.line([p(0.42, 0.56), p(0.42, 0.94)], fill=hole, width=int(width * 0.8))
        d.pieslice([*p(0.16, 0.06), *p(0.92, 0.82)], 270, 360, fill=colour)
        for u, v in ((0.24, 0.38), (0.24, 0.74), (0.6, 0.74), (0.68, 0.3)):  # flour on the crust
            disc(u, v, 0.045, fill=hole)
    elif effect == "soul_lash":  # a whip, its end cracking
        line([(0.06, 0.94), (0.26, 0.74)], width * 2.2)
        line([(0.26 + 0.5 * k / 30, 0.74 - 0.52 * k / 30 + 0.17 * math.sin(k * 2 * math.pi / 30)) for k in range(31)], width * 0.9)
        poly([(0.78 + (0.2 if k % 2 == 0 else 0.07) * math.cos(k * math.pi / 5), 0.21 + (0.2 if k % 2 == 0 else 0.07) * math.sin(k * math.pi / 5)) for k in range(10)])
    elif effect == "cure_insane":  # a head, a clear star in it
        disc(0.46, 0.4, 0.34)
        poly([(0.72, 0.3), (0.92, 0.56), (0.8, 0.6), (0.78, 0.78), (0.6, 0.78), (0.6, 0.96), (0.24, 0.96), (0.26, 0.64)])
        d.polygon([p(0.46 + (0.23 if k % 2 == 0 else 0.08) * math.cos(k * math.pi / 4 - math.pi / 2),
                     0.4 + (0.23 if k % 2 == 0 else 0.08) * math.sin(k * math.pi / 4 - math.pi / 2)) for k in range(8)], fill=hole)
    elif effect == "afflict_all":  # a screaming face, the scream going out all round
        disc(0.5, 0.5, 0.27)
        disc(0.4, 0.43, 0.06, fill=hole)
        disc(0.6, 0.43, 0.06, fill=hole)
        d.ellipse([*p(0.42, 0.54), *p(0.58, 0.73)], fill=hole)
        for k in range(10):
            a = k * math.pi / 5 + math.pi / 10
            line([(0.5 + 0.34 * math.cos(a), 0.5 + 0.34 * math.sin(a)), (0.5 + 0.48 * math.cos(a), 0.5 + 0.48 * math.sin(a))], width * 0.9)
    elif effect == "mind_storm":  # a cloud, three strokes out of it
        for u, v, r in ((0.26, 0.34, 0.18), (0.5, 0.24, 0.22), (0.76, 0.34, 0.18)):
            disc(u, v, r)
        d.rectangle([*p(0.24, 0.32), *p(0.78, 0.52)], fill=colour)
        for u, v in ((0.26, 0.86), (0.54, 0.99), (0.82, 0.86)):
            poly([(u - 0.02, 0.54), (u - 0.16, (v + 0.54) / 2 + 0.03), (u - 0.05, (v + 0.54) / 2 + 0.03), (u - 0.13, v), (u + 0.1, (v + 0.54) / 2 - 0.05), (u, (v + 0.54) / 2 - 0.05), (u + 0.1, 0.54)])
    elif effect == "cure_diseased":  # a blotched, spiked blob struck through
        for k in range(8):
            a = k * math.pi / 4 + 0.3
            line([(0.5 + 0.2 * math.cos(a), 0.5 + 0.2 * math.sin(a)), (0.5 + 0.41 * math.cos(a), 0.5 + 0.41 * math.sin(a))], width * 0.7)
            disc(0.5 + 0.41 * math.cos(a), 0.5 + 0.41 * math.sin(a), 0.06)
        disc(0.5, 0.5, 0.28)
        disc(0.4, 0.38, 0.06, fill=hole)
        disc(0.62, 0.62, 0.06, fill=hole)
        d.line([p(0.1, 0.9), p(0.9, 0.1)], fill=hole, width=int(width * 2.4))
        line([(0.12, 0.88), (0.88, 0.12)], width)
    elif effect == "heavy_hand":  # a fist coming down, the ground giving way
        d.rounded_rectangle([*p(0.36, 0.0), *p(0.64, 0.24)], radius=size * 0.03, fill=colour)
        d.rounded_rectangle([*p(0.22, 0.2), *p(0.78, 0.7)], radius=size * 0.1, fill=colour)
        for u in (0.36, 0.5, 0.64):
            d.line([p(u, 0.46), p(u, 0.68)], fill=hole, width=int(width * 0.6))
        d.line([p(0.22, 0.44), p(0.6, 0.44)], fill=hole, width=int(width * 0.6))
        for s in (-1, 1):
            line([(0.5 + s * 0.12, 0.8), (0.5 + s * 0.2, 0.95)], width * 0.8)
            line([(0.5 + s * 0.3, 0.76), (0.5 + s * 0.46, 0.88)], width * 0.8)
    elif effect == "ward":  # a shield with a heart in it
        poly([(0.12, 0.08), (0.88, 0.08), (0.88, 0.5), (0.72, 0.78), (0.5, 0.96), (0.28, 0.78), (0.12, 0.5)])
        disc(0.4, 0.37, 0.13, fill=hole)
        disc(0.6, 0.37, 0.13, fill=hole)
        d.polygon([p(0.28, 0.43), p(0.72, 0.43), p(0.5, 0.74)], fill=hole)
    else:  # a burst (mind_blast and anything new)
        pts = []
        for k in range(14):
            a = k * math.pi / 7
            r = 0.44 if k % 2 == 0 else 0.2
            pts.append((0.5 + r * math.cos(a), 0.5 + r * math.sin(a)))
        poly(pts)


def school_sign(d, school, x0, y0, size, colour, width, hole=INK):
    """A school's own sign in the square at (x0, y0) of side size."""
    def p(u, v):
        return (x0 + u * size, y0 + v * size)

    def poly(points, fill=colour):
        d.polygon([p(u, v) for u, v in points], fill=fill)

    def line(points, w=width):
        d.line([p(u, v) for u, v in points], fill=colour, width=int(w), joint="curve")

    if school == "fire":  # three tongues of flame
        poly([(0.5, 0.05), (0.7, 0.4), (0.78, 0.7), (0.62, 0.95), (0.38, 0.95), (0.22, 0.7), (0.32, 0.45), (0.42, 0.55)])
        poly([(0.2, 0.3), (0.32, 0.6), (0.28, 0.9), (0.12, 0.75)])
        poly([(0.82, 0.25), (0.9, 0.7), (0.74, 0.9), (0.72, 0.55)])
    elif school == "air":  # wind: three curls
        for v, r in ((0.3, 0.6), (0.52, 0.75), (0.74, 0.5)):
            line([(0.08, v), (0.08 + r, v)], width)
            d.arc([*p(0.08 + r - 0.1, v - 0.2), *p(0.08 + r + 0.1, v)], 270, 90 + 360, fill=colour, width=int(width))
    elif school == "water":  # a drop over waves
        poly([(0.5, 0.05), (0.7, 0.4), (0.68, 0.55), (0.5, 0.65), (0.32, 0.55), (0.3, 0.4)])
        for v in (0.78, 0.92):
            pts = [(0.06 + 0.88 * k / 12, v + 0.05 * math.sin(k * math.pi / 3)) for k in range(13)]
            line(pts, width * 0.8)
    elif school == "earth":  # two peaks and a stone
        poly([(0.02, 0.9), (0.35, 0.2), (0.55, 0.6), (0.7, 0.35), (0.98, 0.9)])
        poly([(0.3, 0.9), (0.4, 0.75), (0.6, 0.74), (0.7, 0.9)], fill=hole)
    elif school == "spirit":  # a sun of long and short rays
        for k in range(16):
            a = k * math.pi / 8
            r = 0.47 if k % 2 == 0 else 0.33
            line([(0.5 + 0.18 * math.cos(a), 0.5 + 0.18 * math.sin(a)), (0.5 + r * math.cos(a), 0.5 + r * math.sin(a))], width * 0.7)
        poly([(0.5 + 0.2 * math.cos(k * math.pi / 8), 0.5 + 0.2 * math.sin(k * math.pi / 8)) for k in range(16)])
    elif school == "mind":  # a head in profile, an eye in it
        poly([(0.35, 0.95), (0.35, 0.75), (0.22, 0.62), (0.2, 0.35), (0.35, 0.12), (0.6, 0.08), (0.8, 0.2), (0.85, 0.45),
              (0.92, 0.58), (0.82, 0.62), (0.82, 0.75), (0.66, 0.78), (0.66, 0.95)])
        d.chord([*p(0.42, 0.3), *p(0.72, 0.5)], 0, 360, fill=hole)
    elif school == "body":  # a figure, arms and legs spread
        cx, cy = p(0.5, 0.15)
        d.ellipse([cx - 0.1 * size, cy - 0.1 * size, cx + 0.1 * size, cy + 0.1 * size], fill=colour)
        line([(0.5, 0.25), (0.5, 0.6)], width * 1.4)
        line([(0.12, 0.3), (0.5, 0.36), (0.88, 0.3)], width)
        line([(0.2, 0.95), (0.5, 0.58), (0.8, 0.95)], width)
    else:  # light, dark: a star
        poly([(0.5 + (0.45 if k % 2 == 0 else 0.15) * math.cos(k * math.pi / 4 - math.pi / 2),
               0.5 + (0.45 if k % 2 == 0 else 0.15) * math.sin(k * math.pi / 4 - math.pi / 2)) for k in range(8)])


OWN_SIGN = {"thunderbolt", "ice_spear", "flying_stone", "blight", "ice_burst", "stone_rain", "soul_lash", "mind_storm", "heavy_hand"}  # not their effect's: a school has two bolts


def effect_of(spell):
    """The effect's sign to draw: a spell's own (OWN_SIGN), the bolt of Mind Blast a burst; a cure's by its condition
    (fear, weak, poisoned)."""
    if spell["id"] in OWN_SIGN:
        return spell["id"]
    if spell["effect"] == "bolt" and spell["school"] == "mind":
        return "burst"
    if spell["effect"] == "cure":
        return "cure_" + {"afraid": "fear"}.get(spell.get("condition", ""), spell.get("condition", ""))
    if spell["effect"] == "afflict":  # by the condition it brings (plan monster-conditions)
        return spell["condition"]
    return spell["effect"]


# ---------------------------------------------------------------- the pictures


def lighter(c, t):
    return tuple(int(v + (255 - v) * t) for v in c)


def painted(draw_mask, n, fill, rim, outline=3, shadow=True):
    """A sign as a painted picture on nothing: draw_mask(d) draws it in white on an L image of n x n; filled with a
    gradient from the school's light colour (top) to its colour, outlined in its rim colour, a soft shadow under it."""
    mask = Image.new("L", (n, n), 0)
    draw_mask(ImageDraw.Draw(mask))
    out = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    if shadow:
        sh = mask.filter(ImageFilter.MaxFilter(outline * 2 + 1)).filter(ImageFilter.GaussianBlur(n / 40))
        sh = ImageChops.offset(sh, n // 60, n // 40).point(lambda v: v * 0.45)
        out.paste((20, 12, 6, 255), (0, 0), sh)
    edge = mask.filter(ImageFilter.MaxFilter(outline * 2 + 1))
    out.paste(rim + (255,), (0, 0), edge)
    grad = Image.new("RGBA", (n, n))
    top, bottom = lighter(fill, 0.55), fill
    gd = ImageDraw.Draw(grad)
    for y in range(n):
        t = y / (n - 1)
        gd.line([(0, y), (n, y)], fill=tuple(int(a + (b - a) * t) for a, b in zip(top, bottom)) + (255,))
    out.paste(grad, (0, 0), mask)
    # A highlight: the top left of the fill a little lighter.
    hl = ImageChops.multiply(mask, ImageChops.offset(mask, n // 30, n // 30).point(lambda v: 255 - v))
    out.paste(lighter(fill, 0.85) + (255,), (0, 0), hl.point(lambda v: v * 0.5))
    return out


def icon(spell):
    n = S * SS
    fill, rim = SCHOOLS[spell["school"]]
    return painted(lambda d: sign(d, effect_of(spell), 5 * SS, 5 * SS, 54 * SS, 255, 5 * SS, 0, 0), n, fill, rim, 2 * SS)


def school_picture(school):
    """128 x 64: a gilt frame, inside a dark field of the school's colour with a fine weave, the school's sign big."""
    w, h = 128 * SS, 64 * SS
    fill, rim = SCHOOLS[school]
    pic = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    gold, gold_dark = (196, 160, 82), (110, 82, 34)
    d.rectangle([0, 0, w - 1, h - 1], fill=gold_dark)
    d.rectangle([SS, SS, w - 1 - SS, h - 1 - SS], fill=gold)
    d.rectangle([3 * SS, 3 * SS, w - 1 - 3 * SS, h - 1 - 3 * SS], fill=gold_dark)
    inner = [4 * SS, 4 * SS, w - 1 - 4 * SS, h - 1 - 4 * SS]
    field = tuple(int(v * 0.3 + 30) for v in rim)
    d.rectangle(inner, fill=field)
    weave = tuple(min(255, int(v * 1.25)) for v in field)
    for k in range(-h, w, 4 * SS):
        d.line([(inner[0] + k, inner[1]), (inner[0] + k + h, inner[3])], fill=weave, width=SS)
        d.line([(inner[0] + k + h, inner[1]), (inner[0] + k, inner[3])], fill=weave, width=SS)
    for x, y in ((6, 6), (122, 6), (6, 58), (122, 58)):  # the frame's corner studs
        d.rectangle([(x - 2) * SS, (y - 2) * SS, (x + 2) * SS, (y + 2) * SS], fill=gold)
    side = 52 * SS
    sym = painted(lambda dd: school_sign(dd, school, 0, 0, side, 255, 5 * SS, 0), side, fill, rim, 2 * SS)
    pic.alpha_composite(sym, ((w - side) // 2, (h - side) // 2))
    out = pic.resize((128, 64), Image.LANCZOS)
    return out


def book_page():
    """1024 x 618: an old parchment page, its binding of dark leather and a knot band left, the pages' stacked edges
    at the right and the bottom."""
    w, h = 1024, 618
    rnd = random.Random(7)
    page = Image.new("RGB", (w, h), (226, 212, 178))
    # Blotches: coarse noise blurred, then a fine grain.
    coarse = Image.new("L", (w // 16, h // 16))
    coarse.putdata([rnd.randint(0, 255) for _ in range((w // 16) * (h // 16))])
    coarse = coarse.resize((w, h), Image.BICUBIC).filter(ImageFilter.GaussianBlur(18))
    fine = Image.new("L", (w, h))
    fine.putdata([rnd.randint(110, 145) for _ in range(w * h)])
    dark = Image.new("RGB", (w, h), (176, 150, 104))
    page = Image.composite(dark, page, coarse.point(lambda v: max(0, v - 120) * 1.4))
    page = ImageChops.multiply(page, Image.merge("RGB", [fine.point(lambda v: v + 120)] * 3))
    d = ImageDraw.Draw(page)
    # The edges browned: a frame darkened in steps.
    edge = Image.new("L", (w, h), 0)
    ed = ImageDraw.Draw(edge)
    ed.rectangle([0, 0, w, h], fill=150)
    ed.rectangle([60, 22, w - 30, h - 34], fill=0)
    edge = edge.filter(ImageFilter.GaussianBlur(30))
    page = Image.composite(Image.new("RGB", (w, h), (150, 116, 70)), page, edge)
    d = ImageDraw.Draw(page)
    # The pages' stacked edges.
    for k in range(6):
        y = h - 6 - k * 4
        d.line([(70, y), (w - 8 - k * 3, y)], fill=(160, 136, 98), width=1)
        x = w - 6 - k * 4
        d.line([(x, 10 + k * 2), (x, h - 8 - k * 4)], fill=(160, 136, 98), width=1)
    # The binding: leather, a gilt line, a knot band.
    d.rectangle([0, 0, 52, h], fill=(70, 40, 22))
    for k in range(0, h, 3):
        d.line([(0, k), (52, k)], fill=(62 + rnd.randint(-6, 6), 35, 19))
    d.line([(52, 0), (52, h)], fill=(196, 160, 82), width=3)
    d.line([(14, 0), (14, h)], fill=(140, 108, 50), width=2)
    d.line([(40, 0), (40, h)], fill=(140, 108, 50), width=2)
    for y in range(0, h, 26):  # the knot band: interlaced loops
        d.arc([15, y, 39, y + 26], 300, 60, fill=(196, 160, 82), width=3)
        d.arc([15, y, 39, y + 26], 120, 240, fill=(196, 160, 82), width=3)
        d.line([(20, y + 4), (34, y + 22)], fill=(196, 160, 82), width=2)
        d.line([(34, y + 4), (20, y + 22)], fill=(196, 160, 82), width=2)
    # The page's shade beside the binding.
    shade = Image.new("L", (w, h), 0)
    sd = ImageDraw.Draw(shade)
    for x in range(53, 120):
        sd.line([(x, 0), (x, h)], fill=int(110 * (1 - (x - 53) / 67) ** 2))
    page = Image.composite(Image.new("RGB", (w, h), (90, 66, 36)), page, shade)
    return page


RANK_MARKS = {"normal": 1, "expert": 2, "master": 3, "grandmaster": 4}


def book(school, rank):
    n = S * SS
    pic = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    fill, rim = SCHOOLS[school]
    d.rectangle([14 * SS, 6 * SS, 56 * SS, 60 * SS], fill=WHITE, outline=(150, 140, 120), width=SS)  # the pages
    d.rounded_rectangle([8 * SS, 3 * SS, 52 * SS, 59 * SS], radius=3 * SS, fill=rim)  # the cover
    d.rounded_rectangle([11 * SS, 5 * SS, 50 * SS, 57 * SS], radius=2 * SS, fill=fill)
    d.rectangle([8 * SS, 3 * SS, 14 * SS, 59 * SS], fill=rim)  # the spine
    for k in range(RANK_MARKS[rank]):  # the rank: gilt bands on the spine
        y = (10 + k * 6) * SS
        d.rectangle([8 * SS, y, 14 * SS, y + 2 * SS], fill=(214, 178, 90))
    if rank != "normal":  # plan magic-expert: a gilt line round the cover and gilt corners, seen in the grid
        gold, dark = ((232, 196, 104), (110, 78, 26)) if school != "spirit" else ((150, 96, 34), (84, 50, 14))
        d.rectangle([17 * SS, 7 * SS, 48 * SS, 55 * SS], outline=gold, width=int(1.5 * SS))
        for x, y, u, v in ((50, 5, -1, 1), (50, 57, -1, -1), (15, 5, 1, 1), (15, 57, 1, -1)):
            d.polygon([(x * SS, y * SS), ((x + 10 * u) * SS, y * SS), (x * SS, (y + 10 * v) * SS)], fill=gold, outline=dark)
    if RANK_MARKS[rank] >= 3:  # plan magic-master-teachers: from master up two gilt bands over the whole cover
        for y in (11, 47):
            d.rectangle([8 * SS, y * SS, 52 * SS, (y + 4) * SS], fill=gold, outline=dark, width=SS // 2)
    school_sign(d, school, 18 * SS, 16 * SS, 28 * SS, WHITE, 3 * SS)
    return pic


def rune(school, rank):
    n = S * SS
    pic = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    fill, rim = SCHOOLS[school]
    stone = [(10, 20), (22, 6), (46, 5), (58, 22), (56, 50), (40, 60), (16, 57), (6, 40)]
    d.polygon([(x * SS, y * SS) for x, y in stone], fill=(118, 116, 110), outline=(60, 58, 54))
    d.polygon([(x * SS, y * SS) for x, y in [(14, 22), (24, 10), (44, 9), (52, 22), (34, 20)]], fill=(140, 138, 132))
    if rank != "normal":  # plan magic-expert: a darker stone, the sign in a ring of silver, seen in the grid
        d.polygon([(x * SS, y * SS) for x, y in stone], fill=(88, 91, 99), outline=(34, 34, 38))
        d.polygon([(x * SS, y * SS) for x, y in [(14, 22), (24, 10), (44, 9), (52, 22), (34, 20)]], fill=(112, 116, 125))
        d.ellipse([9 * SS, 8 * SS, 55 * SS, 54 * SS], outline=(40, 40, 46), width=5 * SS)
        d.ellipse([10 * SS, 9 * SS, 54 * SS, 53 * SS], outline=(214, 220, 228), width=int(2.5 * SS))
    school_sign(d, school, 16 * SS, 14 * SS, 32 * SS, rim, 4 * SS)
    school_sign(d, school, 17 * SS, 15 * SS, 30 * SS, fill, 3 * SS)
    for k in range(RANK_MARKS[rank]):  # the rank: notches along the bottom
        x = (22 + k * 7) * SS
        d.line([(x, 52 * SS), (x + 3 * SS, 56 * SS)], fill=(50, 48, 44), width=2 * SS)
    return pic


MARK_GOLD, MARK_DARK = (236, 198, 96), (112, 76, 22)


def scroll(school, rank="normal"):
    """128 x 64 (2 x 1 cells): a rolled parchment tied with a ribbon in the school's colour, its sign on a seal; from
    master up (plan magic-master) gilt rods in the roll, a gilt seal and the rank's gilt bands."""
    pic = Image.new("RGBA", (128 * SS, 64 * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    fill, rim = SCHOOLS[school]
    page, shade, edge = (226, 208, 166), (190, 166, 118), (96, 72, 40)
    d.rounded_rectangle([10 * SS, 15 * SS, 118 * SS, 49 * SS], radius=6 * SS, fill=page, outline=edge, width=SS)
    for k in range(10):  # the roll's round: darker to the bottom
        t = k / 9
        y = (37 + k) * SS
        d.rectangle([12 * SS, y, 116 * SS, y + SS], fill=tuple(int(a + (b - a) * t) for a, b in zip(page, shade)))
    d.line([(14 * SS, 24 * SS), (114 * SS, 22 * SS)], fill=shade, width=SS)  # the loose edge
    for x in (13, 115):  # the rolled ends
        d.ellipse([(x - 6) * SS, 14 * SS, (x + 6) * SS, 50 * SS], fill=shade, outline=edge, width=SS)
        d.ellipse([(x - 3) * SS, 23 * SS, (x + 3) * SS, 41 * SS], fill=page, outline=edge, width=SS)
    d.rectangle([58 * SS, 14 * SS, 70 * SS, 50 * SS], fill=fill, outline=rim, width=SS)  # the ribbon
    d.ellipse([46 * SS, 14 * SS, 82 * SS, 50 * SS], fill=rim)  # the seal
    d.ellipse([48 * SS, 16 * SS, 80 * SS, 48 * SS], fill=fill)
    if RANK_MARKS[rank] >= 3:
        for x, out in ((13, -1), (115, 1)):  # the rods' knobs
            d.rounded_rectangle([(x - 7) * SS, 11 * SS, (x + 7) * SS, 53 * SS], radius=4 * SS, fill=MARK_GOLD, outline=MARK_DARK, width=int(1.5 * SS))
            knob = x + out * 8
            d.ellipse([(knob - 5) * SS, 27 * SS, (knob + 5) * SS, 37 * SS], fill=MARK_GOLD, outline=MARK_DARK, width=int(1.5 * SS))
        for k in range(RANK_MARKS[rank]):
            for x in (26 + k * 6, 98 - k * 6):
                d.rectangle([x * SS, 16 * SS, (x + 3) * SS, 48 * SS], fill=MARK_GOLD, outline=MARK_DARK, width=SS // 2)
        d.ellipse([44 * SS, 12 * SS, 84 * SS, 52 * SS], fill=MARK_GOLD, outline=MARK_DARK, width=int(1.5 * SS))
        d.ellipse([48 * SS, 16 * SS, 80 * SS, 48 * SS], fill=fill, outline=MARK_DARK, width=SS)
    school_sign(d, school, 53 * SS, 21 * SS, 22 * SS, WHITE, 3 * SS, rim)
    return pic


def rune_stick(school, rank="normal"):
    """64 x 128 (1 x 2 cells): a peeled branch, its bark left at the ends, notches and the school's sign cut in it; from
    master up (plan magic-master) dark old wood, the rank's gilt rings at both ends."""
    pic = Image.new("RGBA", (64 * SS, 128 * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    fill, rim = SCHOOLS[school]
    wood, light, bark = (186, 148, 96), (212, 178, 126), (84, 60, 38)
    high = RANK_MARKS[rank] >= 3
    if high:
        wood, light, bark = (104, 74, 50), (134, 100, 70), (48, 32, 20)
    d.rounded_rectangle([17 * SS, 5 * SS, 47 * SS, 123 * SS], radius=8 * SS, fill=bark)
    d.rectangle([19 * SS, 18 * SS, 45 * SS, 110 * SS], fill=wood)
    d.rectangle([22 * SS, 18 * SS, 29 * SS, 110 * SS], fill=light)
    d.ellipse([20 * SS, 6 * SS, 44 * SS, 14 * SS], fill=light, outline=bark, width=SS)  # the cut end
    for y in () if high else (25, 31, 97, 103):  # the notches
        d.line([(20 * SS, y * SS), (44 * SS, (y + 3) * SS)], fill=bark, width=2 * SS)
    for k in range(RANK_MARKS[rank]) if high else ():
        for y in (16 + k * 7, 108 - k * 7):
            d.rounded_rectangle([15 * SS, y * SS, 49 * SS, (y + 4) * SS], radius=2 * SS, fill=MARK_GOLD, outline=MARK_DARK, width=SS)
    if high:  # the sign on a pale scar, or it drowns in the dark wood
        d.rounded_rectangle([17 * SS, 48 * SS, 47 * SS, 80 * SS], radius=6 * SS, fill=(214, 184, 134), outline=bark, width=SS)
        wood = (214, 184, 134)
    school_sign(d, school, 19 * SS, 51 * SS, 26 * SS, rim, 5 * SS, wood)
    school_sign(d, school, 20 * SS, 52 * SS, 24 * SS, fill, 3 * SS, wood)
    for y0, y1 in () if high else ((38, 46), (82, 90)):  # a small rune above and below the sign
        d.line([(26 * SS, y1 * SS), (32 * SS, y0 * SS), (38 * SS, y1 * SS)], fill=rim, width=2 * SS, joint="curve")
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
                finish(icon(s), media_paths.placed(os.path.join(SPELLS_OUT, (s.get("icon") or s["id"]) + ".png")))
    if only in (None, "schools"):
        for school in sorted({s["school"] for s in spells.values()}):
            path = media_paths.placed(os.path.join(SPELLS_OUT, "school_" + school + ".png"))
            school_picture(school).save(path)
            print("wrote", os.path.relpath(path, ROOT))
    if only in (None, "book"):
        path = media_paths.placed(os.path.join(SPELLS_OUT, "book.png"))
        book_page().save(path)
        print("wrote", os.path.relpath(path, ROOT))
    if only in (None, "items"):
        done = set()
        for kind, draw in (("books", book), ("runes", rune)):
            for item in read_tsv(os.path.join(TABLES, "items", kind + ".tsv")):
                spell = spells.get(item.get("teaches", ""))
                picture = item.get("picture") or item["id"]
                if spell is None or picture in done or (wanted and item["id"] not in wanted):
                    continue
                done.add(picture)
                finish(draw(spell["school"], spell.get("rank") or "normal"), media_paths.placed(os.path.join(ITEMS_OUT, picture + ".png")), ITEM_S)
        for item in read_tsv(os.path.join(TABLES, "items", "scrolls.tsv")):
            picture = item["picture"]
            if picture in done or (wanted and item["id"] not in wanted):
                continue
            done.add(picture)
            draw = rune_stick if picture.startswith("rune_stick_") else scroll
            rank = picture.rsplit("_", 1)[1]  # a look of its own from master up: scroll_fire_master
            pic = draw(spells[item["spell"]]["school"], rank if rank in RANK_MARKS else "normal")
            path = media_paths.placed(os.path.join(ITEMS_OUT, picture + ".png"))
            pic.resize((pic.width // SS, pic.height // SS), Image.LANCZOS).save(path)
            print("wrote", os.path.relpath(path, ROOT))


if __name__ == "__main__":
    main(sys.argv[1:])
