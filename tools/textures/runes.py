"""Paint the rune signs (plan letters-runes, game-lore.md Runes) and the rune items' inventory pictures.

    python3 tools/textures/runes.py [--only signs|items] [ID...]
    python3 tools/textures/runes.py --sheet

    media/textures/runes/signs/<id>.png             64 x 64 RGBA, one per row of content/tables/rune_signs.tsv:
                                                    white strokes on nothing (the info box tints them in its ink);
                                                    IDs: only those (a new row: draw it, the others stay as they are)
    media/textures/inventory/<group>/rune_staff.png     64 x 192 RGBA (1 x 3 grid cells): a staff of ash, signs cut
                                                        along it
    media/textures/inventory/<group>/painted_cloth.png  128 x 128 RGBA (2 x 2): a linen cloth, signs painted in red
    --sheet: tests/out/rune_signs.png, every sign file on a dark ground with its id under it (a preview, not shipped)

Each sign is a few cut strokes (carved with a knife, not written). The first 22 are our own drawings after Baltic folk
signs (the sun, the fire, the tree of life, the grass snake's zigzag), a few letters borrowed from the neighbours; the
rest (plan baltic-folk-signs) are the real Baltic folk signs by group (sun, moon, star, light, fire, sky, land, time,
rain, winds), drawn after the reference sheet, not traced. Never a right-angle hooked cross, nor a sign that could pass
for one: the ugniavijas is drawn only in the user's corrected form. A rune_signs.tsv row without a drawing here is an
error. Once written the PNGs are the source: repaint them by hand and the game shows them without a rebuild; run this
again only to start one over (it overwrites what it writes).
"""

import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
TABLES = os.path.join(ROOT, "content", "tables")
SIGNS_OUT = os.path.join(ROOT, "media", "textures", "runes", "signs")  # <id>.png
SHEET_OUT = os.path.join(ROOT, "tests", "out", "rune_signs.png")
ITEMS_OUT = os.path.join(ROOT, "media", "textures", "inventory", "quest")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import media_paths  # noqa: E402  (plan media-groups: files in group folders)

CELL = 64  # a sign's cell, the game's RUNE_SIGN_PIXELS
SS = 4  # supersampling: drawn at SS times the size, then scaled down


# The parts of a sign beyond a plain stroke (plan baltic-folk-signs): ("fill", points) a solid shape, ("thin", points)
# a stroke at 3/5 the width (hatching, fringes, petals), ("cut", points) a thin stroke cut out of a filled part.
def arc(cx, cy, r, a0, a1, n=None):
    """A polyline along the circle from angle a0 to a1 (degrees, y down: 90 is straight down)."""
    n = n or max(6, int(abs(a1 - a0) / 7.5))
    return [(round(cx + r * math.cos(math.radians(a0 + (a1 - a0) * k / n)), 2),
             round(cy + r * math.sin(math.radians(a0 + (a1 - a0) * k / n)), 2)) for k in range(n + 1)]


def ring(cx, cy, r):
    return arc(cx, cy, r, 0, 360, 48)


def disc(cx, cy, r):
    return ("fill", arc(cx, cy, r, 0, 360, 32))


def ray(cx, cy, angle, r0, r1):
    a = math.radians(angle)
    return [(cx + r0 * math.cos(a), cy + r0 * math.sin(a)), (cx + r1 * math.cos(a), cy + r1 * math.sin(a))]


def rays(cx, cy, n, r0, r1, start=0):
    return [ray(cx, cy, start + k * 360 / n, r0, r1) for k in range(n)]


def lens(cx, cy, angle, r0, r1, half):
    """A petal from r0 to r1 along angle, half its width at the middle: a closed polyline."""
    a = math.radians(angle)
    ux, uy, vx, vy = math.cos(a), math.sin(a), -math.sin(a), math.cos(a)
    side = [(cx + ux * (r0 + (r1 - r0) * t) + vx * half * math.sin(math.pi * t) * s,
             cy + uy * (r0 + (r1 - r0) * t) + vy * half * math.sin(math.pi * t) * s)
            for s in (1, -1) for t in ([k / 8 for k in range(9)] if s == 1 else [1 - k / 8 for k in range(9)])]
    return side + [side[0]]


def crescent(cx, cy, r, facing, inset):
    """A solid crescent bulging toward facing (degrees): the circle's edge less the same circle moved back by inset."""
    f = math.radians(facing)
    bx, by = cx - inset * math.cos(f), cy - inset * math.sin(f)
    outer = arc(cx, cy, r, facing - 80, facing + 80, 24)
    inner = arc(bx, by, r, facing + 62, facing - 62, 20)
    return ("fill", outer + inner)


def spiral(cx, cy, r0, r1, turns, start=0):
    n = int(turns * 40)
    return [(cx + (r0 + (r1 - r0) * k / n) * math.cos(math.radians(start + 360 * turns * k / n)),
             cy + (r0 + (r1 - r0) * k / n) * math.sin(math.radians(start + 360 * turns * k / n))) for k in range(n + 1)]


def s_curve(cx, cy, r, slant=0.0):
    """An S of two arcs of radius r, centred at (cx, cy), its top leant right by slant per pixel up."""
    top = arc(cx, cy - r, r, -30, -270, 16)
    foot = arc(cx, cy + r, r, -90, 150, 16)[1:]
    return [(x + (cy - y) * slant, y) for x, y in top + foot]


def whirl(cx, cy, n, r0, r1, bend):
    """n arms from r0 out to r1, each turning by bend degrees on its way out."""
    return [[(cx + (r0 + (r1 - r0) * t) * math.cos(math.radians(k * 360 / n + bend * t)),
              cy + (r0 + (r1 - r0) * t) * math.sin(math.radians(k * 360 / n + bend * t)))
             for t in (j / 10 for j in range(11))] for k in range(n)]


def hatch(polygon, step, angle, kind="thin"):
    """Parallel strokes step apart at angle (degrees), clipped to the convex polygon."""
    a = math.radians(angle)
    dx, dy, nx, ny = math.cos(a), math.sin(a), -math.sin(a), math.cos(a)
    offsets = [x * nx + y * ny for x, y in polygon]
    lines = []
    o = min(offsets) + step / 2
    while o < max(offsets):
        ts = []
        for (x0, y0), (x1, y1) in zip(polygon, polygon[1:] + polygon[:1]):
            p0, p1 = x0 * nx + y0 * ny - o, x1 * nx + y1 * ny - o
            if (p0 < 0) != (p1 < 0):
                u = p0 / (p0 - p1)
                ts.append((x0 + (x1 - x0) * u) * dx + (y0 + (y1 - y0) * u) * dy)
        if len(ts) >= 2:
            t0, t1 = min(ts) + 1.5, max(ts) - 1.5
            if t1 > t0:
                lines.append((kind, [(o * nx + t0 * dx, o * ny + t0 * dy), (o * nx + t1 * dx, o * ny + t1 * dy)]))
        o += step
    return lines


def box(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)]


def thin(parts):
    return [("thin", p) for p in parts]


def ugniavijas():
    """The user's corrected fire whirl (docs/plan/references/ungviavijas.png): a straight cross, each arm with one short
    slanted stroke at its end, all four turning the same way, the hooks open. Never right-angle bends."""
    arms = [[(32, 8), (32, 56)], [(8, 32), (56, 32)]]
    hooks = []
    for k, (ex, ey) in enumerate(((32, 8), (56, 32), (32, 56), (8, 32))):
        vx, vy = 9, 11  # the top arm's stroke, down and right; each next arm turns it a quarter clockwise
        for _ in range(k):
            vx, vy = -vy, vx
        hooks.append([(ex, ey), (ex + vx, ey + vy)])
    return arms + hooks


# The signs on a 64 x 64 grid (y down): each a list of strokes, a stroke a polyline; a closed one repeats its first
# point (or a part above).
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
    # The real Baltic folk signs (plan baltic-folk-signs), by group in the reference sheet's order.
    "sun_disc": [ring(32, 32, 22)],
    "sun_rays": [ring(32, 32, 11)] + rays(32, 32, 8, 16, 27),
    "sun_cross_rays": [ring(32, 32, 9), [(32, 5), (32, 59)], [(5, 32), (59, 32)]] + rays(32, 32, 4, 13, 23, 45)
    + thin(rays(32, 32, 8, 13, 19, 22.5)),
    "sun_fringed": [ring(32, 32, 10)]
    + [[(32 + 15 * c - 10 * s, 32 + 15 * s + 10 * c), (32 + 15 * c + 10 * s, 32 + 15 * s - 10 * c)]
       for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1))]
    + [("thin", [(32 + 15 * c + k * s, 32 + 15 * s - k * c), (32 + 26 * c + k * s, 32 + 26 * s - k * c)])
       for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1)) for k in (-8, -3, 3, 8)],
    "sun_blazing": [ring(32, 32, 11), disc(32, 32, 4)]
    + [("fill", [(32 + r * math.cos(math.radians(a + d)), 32 + r * math.sin(math.radians(a + d)))
                 for r, d in ((15, -9), (27, -13), (27, 13), (15, 9))]) for a in range(0, 360, 45)],
    "moon_face": [ring(32, 32, 22), disc(24, 26, 3), disc(40, 26, 3), [(32, 29), (32, 35)], arc(32, 32, 11, 25, 155)],
    "moon_halves": [arc(28, 32, 20, 90, 270), [(28, 12), (28, 52)], arc(36, 32, 20, -90, 90), [(36, 12), (36, 52)]],
    "moon_crescents": [crescent(30, 32, 21, 180, 8), crescent(34, 32, 21, 0, 8)],
    "moon_full": [ring(32, 32, 21), crescent(32, 32, 21, 0, 9)],
    "moon_boat": [crescent(32, 22, 22, 90, 9)],
    "star_cross": [[(32, 8), (32, 56)], [(8, 32), (56, 32)]],
    "star_petal": [lens(32, 32, a, 4, 26, 6) for a in (0, 90, 180, 270)] + thin([[(32, 2), (32, 62)], [(2, 32), (62, 32)]]),
    "star_cross_bar": [[(32, 8), (32, 56)], [(8, 32), (56, 32)], [(24, 8), (40, 8)], [(24, 56), (40, 56)],
                       [(8, 24), (8, 40)], [(56, 24), (56, 40)], [(27, 18), (37, 18)], [(27, 46), (37, 46)],
                       [(18, 27), (18, 37)], [(46, 27), (46, 37)]],
    "star_diamond": [[(32, 17), (47, 32), (32, 47), (17, 32), (32, 17)], [(10, 10), (54, 54)], [(54, 10), (10, 54)],
                     [(10, 18), (10, 10), (18, 10)], [(46, 10), (54, 10), (54, 18)], [(54, 46), (54, 54), (46, 54)],
                     [(18, 54), (10, 54), (10, 46)]],
    "star_eight": rays(32, 32, 8, 0, 25),
    "light_cross": [ring(32, 32, 23), [(32, 9), (32, 55)], [(9, 32), (55, 32)]],
    "light_wheel": [ring(32, 32, 23), ring(32, 32, 11), [(32, 9), (32, 55)], [(9, 32), (55, 32)]],
    "light_wheel6": [ring(32, 32, 23), ring(32, 32, 5)] + rays(32, 32, 6, 5, 23, -90),
    "light_wheel8": [ring(32, 32, 23), ring(32, 32, 5)] + rays(32, 32, 8, 5, 23),
    "light_full": [disc(32, 32, 25), ("cut", ring(32, 32, 19)), ("cut", ring(32, 32, 5))]
    + [("cut", r) for r in rays(32, 32, 8, 5, 19, 22.5)],
    "fire_cross": [[(26, 8), (38, 8), (38, 26), (56, 26), (56, 38), (38, 38), (38, 56), (26, 56), (26, 38), (8, 38),
                    (8, 26), (26, 26), (26, 8)]],
    "ugniavijas": ugniavijas(),
    "fire_whirl": whirl(32, 32, 8, 5, 25, 55),
    "fire_ring": [ring(32, 32, 25), disc(32, 32, 3)] + whirl(32, 32, 3, 6, 18, 120),
    "sky_roof": [[(10, 44), (32, 22), (54, 44)]],
    "sky_fork": [[(12, 52), (32, 32), (52, 52)], [(32, 32), (32, 10)]],
    "sky_dew": [[(10, 52), (32, 30), (54, 52)], disc(32, 14, 3.5), disc(21, 21, 3.5), disc(43, 21, 3.5)],
    "sky_double": [[(10, 40), (32, 18), (54, 40)], [(14, 54), (32, 36), (50, 54)]],
    "sky_tree": [[(32, 22), (32, 38)], [(14, 56), (32, 38), (50, 56)], [(20, 26), (32, 34), (44, 26)], disc(32, 10, 3.5),
                 disc(21, 15, 3), disc(43, 15, 3)],
    "land_field": [box(12, 12, 52, 52)],
    "land_crossed": [box(12, 12, 52, 52), [(12, 12), (52, 52)], [(52, 12), (12, 52)]],
    "land_star": [box(12, 12, 52, 52), [(12, 12), (52, 52)], [(52, 12), (12, 52)], [(32, 12), (32, 52)],
                  [(12, 32), (52, 32)]],
    "land_plots": [box(12, 12, 52, 52), [(32, 12), (32, 52)], [(12, 32), (52, 32)], disc(22, 22, 3.5), disc(42, 22, 3.5),
                   disc(22, 42, 3.5), disc(42, 42, 3.5)],
    "land_ploughed": [box(12, 12, 52, 52)] + hatch([(12, 12), (52, 12), (52, 52), (12, 52)], 7, 45)
    + hatch([(12, 12), (52, 12), (52, 52), (12, 52)], 7, -45),
    "time_spiral": [spiral(32, 32, 2, 23, 2.6, 90)],
    "time_s": [s_curve(32, 32, 11)],
    "time_knot": [arc(30, 47, 23, -165, -15), arc(30, 17, 23, 165, 15)],
    "time_link": [arc(19, 32, 13, 35, 325), arc(45, 32, 13, -145, 145)],
    "time_waves": [s_curve(14 + 18 * k, 32, 7, 0.35) for k in range(3)],
    "rain_straight": hatch([(12, 10), (52, 10), (52, 54), (12, 54)], 6, 90),
    "rain_slant": hatch([(12, 12), (52, 12), (52, 52), (12, 52)], 6, -50),
    "rain_storm": hatch([(4, 18), (60, 18), (60, 46), (4, 46)], 6, -60) + hatch([(4, 18), (60, 18), (60, 46), (4, 46)], 6, 60),
    "rain_hill": [[(6, 52), (32, 16), (58, 52), (6, 52)]] + hatch([(6, 52), (32, 16), (58, 52)], 6, 90),
    "winds_cross": [[(32, 6), (32, 58)], [(6, 32), (58, 32)]]
    + [[(32 + 26 * c - 7 * s, 32 + 26 * s + 7 * c), (32 + 18 * c, 32 + 18 * s), (32 + 26 * c + 7 * s, 32 + 26 * s - 7 * c)]
       for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1))],
    "winds_diamond": [("fill", [(32 + 5 * c, 32 + 5 * s), (32 + 14 * c - 8 * s, 32 + 14 * s + 8 * c),
                                (32 + 25 * c, 32 + 25 * s), (32 + 14 * c + 8 * s, 32 + 14 * s - 8 * c)])
                      for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1))],
    "winds_star": [disc(32, 32, 6)] + rays(32, 32, 4, 9, 27) + rays(32, 32, 4, 9, 19, 45)
    + [[(32 + 21 * c - 6 * s, 32 + 21 * s + 6 * c), (32 + 21 * c + 6 * s, 32 + 21 * s - 6 * c)]
       for c, s in ((1, 0), (0, 1), (-1, 0), (0, -1))],
    "winds_flower": [disc(32, 32, 4)] + thin([lens(32, 32, a, 7, 26, 6) for a in range(0, 360, 45)]),
    "winds_rosette": [ring(32, 32, 10), disc(32, 32, 3.5),
                      [(32 + (26 if k % 2 == 0 else 15) * math.cos(math.radians(k * 22.5)),
                        32 + (26 if k % 2 == 0 else 15) * math.sin(math.radians(k * 22.5))) for k in range(17)]],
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
    """The sign's parts at (x0, y0), its 64 grid scaled by scale."""
    for part in SIGNS[sign]:
        kind, stroke = part if isinstance(part, tuple) else ("line", part)
        points = [(x0 + x * scale, y0 + y * scale) for x, y in stroke]
        if kind == "fill":
            d.polygon(points, fill=colour)
            continue
        ink = colour[:3] + (0,) if kind == "cut" else colour
        w = width if kind == "line" else max(1, round(width * 3 / 5))
        d.line(points, fill=ink, width=w, joint="curve")
        r = w / 2  # the stroke's ends cut square-ish, not left thin
        for x, y in (points[0], points[-1]):
            d.rectangle((x - r + 1, y - r + 1, x + r - 1, y + r - 1), fill=ink)


def sign_picture(sign):
    """One sign, 64 x 64: white strokes on nothing."""
    n = CELL * SS
    pic = Image.new("RGBA", (n, n), (255, 255, 255, 0))
    draw_sign(ImageDraw.Draw(pic), sign, 0, 0, SS, (255, 255, 255, 255), 5 * SS)
    return pic.resize((CELL, CELL), Image.LANCZOS)


def sheet(ids):
    """Every sign file on a dark ground, its id under it, 8 a row."""
    columns, w, h = 8, 112, 92
    pic = Image.new("RGB", (columns * w, (len(ids) + columns - 1) // columns * h), (34, 30, 26))
    d = ImageDraw.Draw(pic)
    font = ImageFont.load_default()
    for i, sign in enumerate(ids):
        x, y = i % columns * w, i // columns * h
        path = os.path.join(SIGNS_OUT, sign + ".png")
        if os.path.exists(path):
            pic.paste(Image.open(path).convert("RGBA"), (x + (w - CELL) // 2, y + 6), Image.open(path).convert("RGBA"))
        else:
            d.text((x + 8, y + 30), "no file", fill=(220, 80, 60), font=font)
        tw = d.textlength(sign, font=font)
        d.text((x + (w - tw) / 2, y + 74), sign, fill=(220, 200, 160), font=font)
    return pic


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
    ids = [r["id"] for r in read_tsv(os.path.join(TABLES, "rune_signs.tsv"))]
    if args[:1] == ["--sheet"]:
        save(sheet(ids), SHEET_OUT)
        return
    only = args[1] if args[:1] == ["--only"] else None
    if only in (None, "signs"):
        missing = [i for i in ids if i not in SIGNS]
        if missing:
            sys.exit("rune_signs.tsv: no drawing for " + ", ".join(missing) + " (tools/textures/runes.py SIGNS)")
        wanted = args[2:] if only else []
        unknown = [i for i in wanted if i not in ids]
        if unknown:
            sys.exit("not in rune_signs.tsv: " + ", ".join(unknown))
        for sign in wanted or ids:
            save(sign_picture(sign), os.path.join(SIGNS_OUT, sign + ".png"))
    if only in (None, "items"):
        save(rune_staff(), media_paths.placed(os.path.join(ITEMS_OUT, "rune_staff.png")))
        save(painted_cloth(), media_paths.placed(os.path.join(ITEMS_OUT, "painted_cloth.png")))


if __name__ == "__main__":
    main(sys.argv[1:])
