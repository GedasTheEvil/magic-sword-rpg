"""Draw the world map (plan world-map): the whole world as one hand-drawn paper map.

    python3 tools/textures/world_map.py [--out FILE]

    media/textures/ui/world_map.png     2016 x 1008: the game shows it at half this size in a 1280 x 720 window

The script is the source: a new place is a row of PLACES (its picture a function of the pen), a new land's name a row of
LANDS, a road a row of ROADS; then run it again. It is the same picture every time (fixed seeds). It stops when a name
or a picture overlaps another one or leaves the frame, when a road runs through a lake, when a font is missing or lacks a letter.
Needs pycairo, numpy, scipy, Pillow, and the fonts P052 and Z003 (Debian: fonts-urw-base35).
"""

import argparse
import math
import os
import random
import subprocess
import sys

import cairo
import numpy as np
from PIL import Image
from scipy import ndimage

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "media", "textures", "ui", "world_map.png")
W, H = 2016, 1008
FRAME = 50  # the woven border's width

INK = (0.20, 0.12, 0.07)
RED = (0.55, 0.14, 0.09)
PAPER = (0.90, 0.83, 0.67)
LIGHT = (0.95, 0.90, 0.77)
WOOD = (0.70, 0.52, 0.33)
THATCH = (0.80, 0.66, 0.40)
STONE = (0.80, 0.77, 0.70)
ROOF = (0.66, 0.31, 0.21)
SPRUCE = (0.40, 0.50, 0.35)
LEAF = (0.56, 0.61, 0.35)
SOIL = (0.76, 0.69, 0.47)
WATER = (0.56, 0.68, 0.68)
PLACE_FONT = ("P052", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
LAND_FONT = ("Z003", cairo.FONT_SLANT_ITALIC, cairo.FONT_WEIGHT_NORMAL)

# The coast from the north edge to the south edge, the sea west of it.
COAST = [(700, -60), (690, 60), (722, 130), (790, 205), (800, 270), (745, 318), (680, 300), (630, 235), (560, 215),
         (500, 262), (462, 340), (428, 430), (420, 520), (440, 600), (398, 668), (345, 720), (322, 800), (335, 880),
         (300, 960), (290, 1070)]
ISLANDS = [[(520, 95), (570, 78), (612, 100), (606, 138), (560, 152), (524, 132)]]
LAKES = [  # the outline's centre and radii
    (1440, 400, 62, 30), (1130, 575, 26, 13), (905, 700, 30, 15), (1240, 330, 24, 11), (1700, 250, 34, 15),
    (1640, 700, 26, 12)]
RIVERS = [  # from the source to the mouth
    [(1010, 960), (965, 890), (930, 800), (905, 705), (900, 640), (880, 590), (886, 530), (840, 500), (770, 545),
     (700, 560), (640, 590), (560, 566), (490, 580), (425, 575)],
    [(1700, 250), (1590, 285), (1510, 340), (1440, 400), (1370, 420), (1290, 385), (1240, 330), (1170, 320),
     (1100, 330), (1000, 318), (900, 290), (790, 262)],
    [(1970, 520), (1860, 560), (1760, 660), (1640, 700), (1560, 770), (1500, 850), (1510, 1010)],
    [(760, 1010), (700, 930), (600, 870), (500, 855), (420, 880), (320, 860)],
]
ROADS = [  # from, to, the side it bends to first (1: right of the way, -1: left)
    ("Laumkiemis", "Kernavė", 1), ("Kernavė", "Medvėgalis", 1), ("Kernavė", "Ritterburg", 1),
    ("Kernavė", "Belozersk", -1), ("Laumkiemis", "Vilkakalnis", 1)]
LANDS = [  # the name's lines, their centre, size
    (["Lands of", "the Order"], 1290, 142, 56), (["Lands of", "the Order"], 530, 748, 56),
    (["The Free Baltic Lands"], 658, 640, 56), (["The Slavic Lands"], 1590, 585, 56), (["Pagirys"], 1050, 838, 48)]
FORESTS = [  # centre, radii, how much of it is spruce
    (880, 110, 90, 60, 0.9), (1180, 235, 110, 50, 0.8), (1530, 140, 130, 65, 0.9), (1800, 170, 130, 90, 0.95),
    (760, 400, 90, 80, 0.4), (520, 380, 60, 70, 0.4), (1180, 460, 90, 70, 0.6), (790, 740, 90, 60, 0.3),
    (1170, 850, 120, 90, 0.4), (880, 900, 80, 60, 0.6), (1380, 560, 90, 60, 0.5), (1800, 440, 120, 70, 0.8),
    (440, 930, 90, 35, 0.3), (640, 920, 50, 40, 0.5), (1420, 640, 60, 40, 0.5), (1700, 800, 80, 45, 0.3),
    (590, 330, 60, 40, 0.5), (1330, 270, 60, 30, 0.8)]
HILLS = [  # the middle of the foot, half the width, the height: the nearer stand over the farther
    (482, 486, 30, 18), (1086, 632, 32, 20), (1130, 645, 36, 22), (1222, 552, 36, 20),
    (1262, 565, 30, 16), (1745, 330, 46, 32), (1800, 322, 40, 24), (1880, 300, 44, 30),
    (1915, 318, 38, 22), (1770, 344, 40, 22), (762, 862, 34, 20), (725, 872, 32, 16), (386, 780, 34, 20),
    (1440, 250, 36, 22), (1482, 262, 36, 20), (1600, 235, 34, 18), (815, 176, 30, 16),
    (846, 186, 28, 14), (1890, 640, 40, 26), (1862, 668, 40, 22),
    (1360, 230, 30, 16), (1420, 806, 30, 16)]


def noise(rng, cells, shape=(H, W)):
    """Smooth noise, -1 to 1, `cells` cells across the height."""
    rows, cols = cells + 3, int(cells * shape[1] / shape[0]) + 3
    big = ndimage.zoom(rng.uniform(-1, 1, (rows, cols)), (shape[0] / (rows - 2), shape[1] / (cols - 2)), order=3)
    return big[:shape[0], :shape[1]]


def curve(points, closed=False, step=5.0):
    """A smooth line through the points (Catmull-Rom), a point about every `step`."""
    p = [np.array(q, float) for q in points]
    p = [p[-1], *p, p[0], p[1]] if closed else [2 * p[0] - p[1], *p, 2 * p[-1] - p[-2]]
    out = []
    for a, b, c, d in zip(p, p[1:], p[2:], p[3:]):
        n = max(2, int(np.hypot(*(c - b)) / step))
        for k in range(n):
            t = k / n
            bend, twist = 2 * a - 5 * b + 4 * c - d, 3 * b - a - 3 * c + d
            out.append(0.5 * (2 * b + (c - a) * t + bend * t**2 + twist * t**3))
    if not closed:
        out.append(p[-2])
    return [tuple(q) for q in out]


def ragged(points, rnd, size, closed=False):
    """The line with a coast's bends: midpoints pushed aside, again and again."""
    pts = list(points) + ([points[0]] if closed else [])
    while size > 1.2:
        out = [pts[0]]
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            length = math.hypot(bx - ax, by - ay)
            push = rnd.uniform(-1, 1) * min(size, length * 0.24)
            if length > 6:
                out.append(((ax + bx) / 2 - (by - ay) / length * push, (ay + by) / 2 + (bx - ax) / length * push))
            out.append((bx, by))
        pts, size = out, size * 0.62
    return pts[:-1] if closed else pts


class Pen:
    """Ink and wash on a cairo surface, by a hand that is not quite steady."""

    def __init__(self, surface, seed):
        self.c = cairo.Context(surface)
        self.c.set_line_join(cairo.LINE_JOIN_ROUND)
        self.c.set_line_cap(cairo.LINE_CAP_ROUND)
        self.rnd = random.Random(seed)

    def path(self, points, closed=False):
        self.c.new_path()
        for q in points:
            self.c.line_to(*q)
        if closed:
            self.c.close_path()

    def wash(self, points, colour, alpha=1.0):
        self.path(points, True)
        self.c.set_source_rgba(*colour, alpha)
        self.c.fill()

    def line(self, points, width=2.0, colour=INK, alpha=1.0, wobble=0.6, taper=False):
        """A pen stroke: its width swells, its course wavers."""
        pts = []
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            n = max(1, int(math.hypot(bx - ax, by - ay) / 5))
            pts += [(ax + (bx - ax) * k / n, ay + (by - ay) * k / n) for k in range(n)]
        pts.append(points[-1])
        a, b, f = self.rnd.uniform(0, 7), self.rnd.uniform(0, 7), self.rnd.uniform(0.25, 0.45)
        pts = [(x + wobble * math.sin(a + i * f), y + wobble * math.sin(b + i * f * 1.3))
               for i, (x, y) in enumerate(pts)]
        left, right = [], []
        for i, (x, y) in enumerate(pts):
            (px, py), (qx, qy) = pts[max(0, i - 1)], pts[min(len(pts) - 1, i + 1)]
            d = math.hypot(qx - px, qy - py) or 1.0
            w = width / 2 * (0.85 + 0.25 * math.sin(b + i * 0.31))
            if taper:
                w *= 0.25 + 0.75 * math.sin(math.pi * (0.08 + 0.84 * i / max(1, len(pts) - 1)))
            left.append((x - (qy - py) / d * w, y + (qx - px) / d * w))
            right.append((x + (qy - py) / d * w, y - (qx - px) / d * w))
        self.wash(left + right[::-1], colour, alpha)

    def shape(self, points, colour, width=2.0, alpha=1.0, wobble=0.5):
        self.wash(points, colour, alpha)
        self.line([*points, points[0]], width, wobble=wobble)

    def hatch(self, points, step=5.0, slope=0.6, alpha=0.5, width=1.1):
        """Shading: slanted strokes over the shape."""
        xs, ys = [q[0] for q in points], [q[1] for q in points]
        self.c.save()
        self.path(points, True)
        self.c.clip()
        x, high = min(xs) - 5, max(ys) - min(ys)
        while x < max(xs) + high * slope:
            self.line([(x, min(ys)), (x - high * slope, max(ys))], width, alpha=alpha, wobble=0.3)
            x += step * self.rnd.uniform(0.8, 1.2)
        self.c.restore()


# ---- the land's small signs: (x, y) is the middle of the foot ----


def spruce(p, x, y, s=1.0):
    h, w = 34 * s, 10 * s
    outline = [(x, y - h)]
    for side in (1, -1):
        rows = [(0.45, 0.62), (0.25, 0.62), (0.75, 0.32), (0.3, 0.32), (1.0, 0.06)]
        part = [(x + side * w * dx, y - h * dy) for dx, dy in rows]
        outline = outline + part if side == 1 else outline + part[::-1]
    p.line([(x, y), (x, y - 4)], 2.4)
    tone = p.rnd.uniform(-0.04, 0.04)
    p.shape(outline, tuple(v + tone for v in SPRUCE), 1.5, wobble=0.4)
    p.hatch([(x, y - h), (x + w, y - h * 0.06), (x, y - h * 0.06)], 3.2, 0.5, 0.6)


def oak(p, x, y, s=1.0):
    r = 11 * s
    p.line([(x, y), (x, y - 9 * s)], 3.0)
    n, start = 7, p.rnd.uniform(0, 1)
    cy = y - 9 * s - r * 0.75
    crown = []
    for k in range(n):
        for j in range(5):
            a = 2 * math.pi * (k + j / 5 + start) / n
            q = r * (0.86 + 0.2 * math.sin(math.pi * j / 5))
            crown.append((x + q * 1.12 * math.cos(a), cy + q * 0.9 * math.sin(a)))
    tone = p.rnd.uniform(-0.04, 0.04)
    p.shape(crown, tuple(v + tone for v in LEAF), 1.5, wobble=0.3)
    p.hatch([(x + r * 0.15, cy - r * 0.6), (x + r, cy - r * 0.2), (x + r * 0.9, cy + r * 0.6), (x, cy + r * 0.8)],
            3.4, 0.5, 0.55)


def hill(p, x, y, w, h, colour=SOIL):
    top = curve([(x - w, y), (x - w * 0.62, y - h * 0.5), (x - w * 0.1, y - h), (x + w * 0.4, y - h * 0.66),
                 (x + w, y)])
    p.wash(top, colour, 0.6)
    p.line(top, 2.2, taper=True)
    for k in range(6):  # the shaded side
        t = 0.05 + k * 0.15
        a = (x + w * t, y - h * (0.93 - 0.72 * t))
        p.line([a, (a[0] + w * 0.10, a[1] + h * 0.42 * (1.1 - t))], 1.3, alpha=0.75, taper=True)


def grass(p, x, y):
    for dx in (-5, 0, 5):
        p.line([(x + dx * 0.5, y), (x + dx, y - 7 + abs(dx) * 0.4)], 1.2, alpha=0.6, wobble=0.1)


# ---- buildings ----


def house(p, x, y, w=22, wall=8, roof=13, colour=THATCH, walls=WOOD):
    """A gabled house seen from its long side, its gable left."""
    g = w * 0.36
    p.shape([(x - w / 2, y), (x - w / 2, y - wall), (x - w / 2 + g / 2, y - wall - roof), (x - w / 2 + g, y - wall),
             (x - w / 2 + g, y)], LIGHT, 1.5, wobble=0.2)
    p.shape([(x - w / 2 + g, y), (x - w / 2 + g, y - wall), (x + w / 2, y - wall), (x + w / 2, y)],
            walls, 1.5, wobble=0.2)
    slope = [(x - w / 2 + g / 2, y - wall - roof), (x + w / 2 - g / 3, y - wall - roof), (x + w / 2 + 2, y - wall),
             (x - w / 2 + g, y - wall)]
    p.shape(slope, colour, 1.6, wobble=0.2)
    p.hatch(slope, 4, -0.35, 0.45)
    p.line([(x + w * 0.2, y), (x + w * 0.2, y - wall * 0.6)], 2.6, wobble=0)


def tower(p, x, y, w, h, roof, colour, top, merlons=False):
    body = [(x - w / 2, y), (x - w / 2, y - h), (x + w / 2, y - h), (x + w / 2, y)]
    p.shape(body, colour, 1.7, wobble=0.3)
    p.hatch([(x + w * 0.1, y), (x + w * 0.1, y - h), (x + w / 2, y - h), (x + w / 2, y)], 3.4, 0.4, 0.5)
    p.line([(x - w * 0.12, y - h * 0.62), (x - w * 0.12, y - h * 0.62 - 5)], 2.4, wobble=0)
    if merlons:
        for k in range(3):
            mx = x - w / 2 + w * (k + 0.5) / 3
            p.shape([(mx - w * 0.11, y - h), (mx - w * 0.11, y - h - 5), (mx + w * 0.11, y - h - 5),
                     (mx + w * 0.11, y - h)], colour, 1.3, wobble=0)
    if roof:
        cap = [(x - w / 2 - 3, y - h), (x, y - h - roof), (x + w / 2 + 3, y - h)]
        p.shape(cap, top, 1.7, wobble=0.2)
        p.hatch([cap[1], cap[2], (x, y - h)], 3.2, 0.4, 0.55)


def palisade(p, x0, y0, x1, y1, high=13, sag=0.0):
    n = max(3, int(abs(x1 - x0) / 6))
    for k in range(n + 1):
        t = k / n
        x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t + sag * math.sin(math.pi * t)
        q = high + p.rnd.uniform(-1, 1)
        p.shape([(x - 3, y), (x - 3, y - q), (x, y - q - 4), (x + 3, y - q), (x + 3, y)], WOOD, 1.2, wobble=0)


def flag(p, x, y, colour=RED, high=20):
    p.line([(x, y), (x, y - high)], 1.6, wobble=0.1)
    p.shape([(x, y - high), (x + 15, y - high + 4), (x, y - high + 9)], colour, 1.2, wobble=0.2)


def fort_hill(p, x, y, w, h):
    """A piliakalnis: steep sides, a flat top."""
    mound = curve([(x - w, y), (x - w * 0.8, y - h * 0.35), (x - w * 0.6, y - h * 0.94), (x - w * 0.4, y - h),
                   (x + w * 0.4, y - h), (x + w * 0.6, y - h * 0.94), (x + w * 0.8, y - h * 0.35), (x + w, y)], step=3)
    p.wash(mound, (0.70, 0.68, 0.43))
    p.line(mound, 2.2)
    for k in range(17):
        t = -0.72 + k * 0.092
        a = (x + w * t * 0.82, y - h * 0.84)
        p.line([a, (a[0] + w * t * 0.2, a[1] + h * p.rnd.uniform(0.3, 0.6))], 1.2, alpha=0.65, taper=True)


def kernave(p, x, y):
    """The duke's city: the castle on its mound among the lower mounds, the town below."""
    fort_hill(p, x - 62, y - 14, 44, 30)
    house(p, x - 64, y - 44, 30, 9, 14, WOOD)
    fort_hill(p, x + 64, y - 14, 44, 32)
    palisade(p, x + 42, y - 45, x + 88, y - 45, 9)
    house(p, x + 64, y - 45, 26, 13, 13, THATCH)
    fort_hill(p, x, y - 8, 52, 54)
    tower(p, x - 28, y - 60, 15, 24, 15, WOOD, ROOF)
    tower(p, x + 28, y - 60, 15, 24, 15, WOOD, ROOF)
    tower(p, x, y - 62, 24, 36, 20, WOOD, ROOF)
    flag(p, x, y - 116)
    palisade(p, x - 36, y - 58, x + 36, y - 58, 11, 4)
    for dx, dy in ((-84, 0), (-56, 4), (-28, 1), (2, 5), (32, 1), (60, 5), (88, 1)):
        house(p, x + dx, y + dy)


def laumkiemis(p, x, y):
    """A village: thatched houses, a sweep well, a big oak."""
    oak(p, x + 6, y - 24, 2.0)
    house(p, x - 34, y - 16, 30, 9, 16)
    house(p, x + 44, y - 15, 28, 9, 15)
    house(p, x - 52, y + 4, 32, 10, 17)
    house(p, x + 2, y + 6, 34, 10, 17)
    house(p, x + 56, y + 5, 30, 9, 16)
    p.line([(x + 28, y + 6), (x + 28, y - 16)], 2.2, wobble=0.1)
    p.line([(x + 18, y - 24), (x + 42, y - 6)], 1.8, wobble=0.1)


def medvegalis(p, x, y):
    """A pagan hill fort: a ring of logs on a high mound, the grove's fire before it."""
    fort_hill(p, x, y, 84, 56)
    house(p, x - 14, y - 58, 40, 12, 18)
    tower(p, x + 30, y - 57, 16, 30, 14, WOOD, THATCH)
    palisade(p, x - 46, y - 52, x + 48, y - 52, 13, 5)
    house(p, x - 70, y + 6, 26)
    house(p, x + 70, y + 5, 26)
    p.shape([(x - 11, y + 7), (x - 8, y), (x + 8, y), (x + 11, y + 7)], STONE, 1.4, wobble=0.2)
    p.shape(curve([(x - 9, y), (x - 11, y - 11), (x - 5, y - 16), (x - 1, y - 32), (x + 5, y - 18), (x + 11, y - 12),
                   (x + 9, y)], step=3), (0.95, 0.60, 0.20), 1.6, wobble=0.1)
    p.wash([(x - 5, y - 1), (x - 4, y - 8), (x, y - 16), (x + 4, y - 8), (x + 5, y - 1)], RED)


def ritterburg(p, x, y):
    """The Order's town: a stone castle with tall towers, the church's spire."""
    tower(p, x - 58, y - 4, 20, 52, 26, STONE, ROOF)
    tower(p, x + 24, y - 8, 28, 74, 0, STONE, ROOF, True)
    flag(p, x + 24, y - 87, LIGHT)
    tower(p, x - 20, y - 8, 18, 60, 42, STONE, ROOF)
    p.line([(x - 20, y - 109), (x - 20, y - 122)], 1.8, wobble=0)
    p.line([(x - 25, y - 117), (x - 15, y - 117)], 1.8, wobble=0)
    tower(p, x + 66, y - 4, 20, 48, 26, STONE, ROOF)
    wall = [(x - 66, y), (x - 66, y - 26), (x + 74, y - 26), (x + 74, y)]
    p.shape(wall, STONE, 1.8, wobble=0.3)
    for k in range(12):
        mx = x - 60 + k * 11.7
        p.shape([(mx - 3, y - 26), (mx - 3, y - 32), (mx + 3, y - 32), (mx + 3, y - 26)], STONE, 1.2, wobble=0)
    for row in range(3):
        for k in range(9):
            bx = x - 58 + k * 15 + (row % 2) * 7
            p.line([(bx, y - 6 - row * 7), (bx + 6, y - 6 - row * 7)], 1.0, alpha=0.5, wobble=0)
    gate = [(x - 4, y), (x - 4, y - 13), (x + 3, y - 19), (x + 10, y - 13), (x + 10, y)]
    p.shape(gate, INK, 1.4, wobble=0)
    house(p, x - 82, y + 6, 24, 8, 14, ROOF, LIGHT)
    house(p, x + 92, y + 6, 24, 8, 14, ROOF, LIGHT)


def onion(p, x, y, s, colour):
    dome = curve([(x - 5 * s, y), (x - 9 * s, y - 7 * s), (x - 4 * s, y - 14 * s), (x, y - 22 * s),
                  (x + 4 * s, y - 14 * s), (x + 9 * s, y - 7 * s), (x + 5 * s, y)], step=2)
    p.shape(dome, colour, 1.6, wobble=0.1)
    p.hatch([(x + s, y), (x + s, y - 18 * s), (x + 9 * s, y - 7 * s), (x + 5 * s, y)], 3, 0.4, 0.6)
    p.line([(x, y - 22 * s), (x, y - 31 * s)], 1.6, wobble=0)
    p.line([(x - 3.5 * s, y - 28 * s), (x + 3.5 * s, y - 28 * s)], 1.6, wobble=0)


def belozersk(p, x, y):
    """A Slavic prince's town: log walls and towers, the church's domes over them."""
    gold = (0.80, 0.62, 0.28)
    house(p, x - 40, y - 18, 38, 16, 18, WOOD)
    house(p, x + 46, y - 18, 34, 14, 16, WOOD)
    p.shape([(x - 18, y - 10), (x - 18, y - 48), (x + 20, y - 48), (x + 20, y - 10)], LIGHT, 1.7, wobble=0.2)
    for dx in (-13, 15):
        p.shape([(x + dx - 4, y - 48), (x + dx - 4, y - 56), (x + dx + 4, y - 56), (x + dx + 4, y - 48)], LIGHT, 1.4)
        onion(p, x + dx, y - 56, 0.9, gold)
    p.shape([(x - 5, y - 48), (x - 5, y - 66), (x + 7, y - 66), (x + 7, y - 48)], LIGHT, 1.5)
    onion(p, x + 1, y - 66, 1.35, gold)
    wall = [(x - 78, y), (x - 78, y - 21), (x + 80, y - 21), (x + 80, y)]
    p.shape(wall, WOOD, 1.8, wobble=0.3)
    for k in (1, 2, 3):
        p.line([(x - 78, y - 21 + k * 5.2), (x + 80, y - 21 + k * 5.2)], 1.0, alpha=0.6)
    for dx in (-80, 1, 82):
        tower(p, x + dx, y + 3, 22, 32, 18, WOOD, (0.58, 0.44, 0.30))


def vilkakalnis(p, x, y):
    """A fort on its hill with its village."""
    fort_hill(p, x - 4, y - 6, 74, 48)
    tower(p, x - 38, y - 52, 15, 24, 14, WOOD, THATCH)
    house(p, x - 6, y - 53, 38, 13, 17, WOOD)
    tower(p, x + 30, y - 52, 18, 36, 16, WOOD, THATCH)
    flag(p, x + 30, y - 103)
    palisade(p, x - 44, y - 48, x + 38, y - 48, 12, 4)
    for dx, dy in ((-66, 2), (-36, 6), (24, 6), (54, 1), (80, 6)):
        house(p, x + dx, y + dy, 25, 8, 14)


PLACES = [  # name, its picture, the foot of the picture, the box it takes (left, up, right, down)
    ("Kernavė", kernave, 985, 462, (108, 138, 108, 8)),
    ("Laumkiemis", laumkiemis, 1050, 740, (74, 68, 76, 10)),
    ("Medvėgalis", medvegalis, 622, 480, (88, 104, 88, 12)),
    ("Ritterburg", ritterburg, 985, 215, (96, 124, 108, 10)),
    ("Belozersk", belozersk, 1580, 428, (94, 112, 96, 8)),
    ("Vilkakalnis", vilkakalnis, 1290, 730, (84, 126, 98, 10)),
]
PLACE_SIZE = 38


# ---- the empty parts' pictures ----


def placed(points, x, y, s, flip=False):
    return [(x + (-q[0] if flip else q[0]) * s, y + q[1] * s) for q in points]


def beast(p, x, y, s, flip, colour, body, far_legs, lines):
    """An animal from its outline (about 100 units long, its nose left), hatched along its belly."""
    for leg in far_legs:
        p.shape(placed(leg, x, y, s, flip), tuple(v * 0.75 for v in colour), 1.5, wobble=0.2)
    outline = placed(curve(body, True, 3), x, y, s, flip)
    p.shape(outline, colour, 2.0, wobble=0.2)
    p.c.save()
    p.path(outline, True)
    p.c.clip()
    low = max(q[1] for q in body)
    p.hatch(placed([(20, low * 0.5), (95, low * 0.42), (95, low), (20, low)], x, y, s, flip), 4.2, 0.5, 0.5)
    p.c.restore()
    for pts, width in lines:
        p.line(placed(curve(pts, step=2), x, y, s, flip), width, wobble=0.1)


def aurochs(p, x, y, s=1.0, flip=False):
    body = [(3, 43), (8, 30), (17, 21), (33, 10), (55, 17), (82, 15), (92, 24), (93, 42), (89, 57), (91, 79), (84, 79),
            (81, 60), (74, 51), (50, 56), (43, 60), (43, 79), (36, 79), (33, 57), (26, 52), (17, 46), (8, 49)]
    beast(p, x, y, s, flip, (0.52, 0.36, 0.25), body,
          [[(46, 50), (48, 76), (53, 76), (54, 50)], [(72, 48), (74, 76), (79, 76), (80, 48)]],
          [([(16, 23), (7, 20), (3, 11), (8, 3)], 3.4), ([(20, 21), (17, 14), (15, 7), (20, 0)], 3.0),
           ([(92, 24), (97, 36), (95, 52), (97, 58)], 2.2), ([(13, 32), (15, 33)], 3.0), ([(21, 24), (27, 27)], 3.0)])


def elk(p, x, y, s=1.0, flip=False):
    body = [(1, 31), (4, 24), (13, 16), (20, 15), (29, 22), (38, 17), (60, 25), (80, 25), (87, 35), (85, 50), (82, 66),
            (84, 91), (78, 91), (76, 68), (68, 53), (50, 56), (42, 58), (41, 73), (42, 91), (36, 91), (34, 60),
            (27, 49), (19, 37), (14, 43), (12, 35), (5, 36)]
    beast(p, x, y, s, flip, (0.60, 0.44, 0.30), body,
          [[(44, 52), (47, 88), (51, 88), (51, 52)], [(69, 50), (71, 88), (75, 88), (76, 50)]],
          [([(10, 23), (12, 24)], 2.8), ([(87, 33), (90, 40)], 2.6)])
    antler = [(17, 15), (15, 6), (6, 5), (7, -2), (13, 1), (13, -8), (19, -1), (23, -11), (27, -2), (34, -9), (34, 0),
              (41, -2), (35, 7), (24, 9), (20, 15)]
    p.shape(placed(antler, x, y, s, flip), THATCH, 1.7, wobble=0.2)


def waves(p, x, y, n, width=22):
    for k in range(n):
        q = x + k * width
        p.line(curve([(q, y), (q + width * 0.3, y - 5), (q + width * 0.6, y - 1), (q + width * 0.8, y + 1)], step=3),
               1.6, alpha=0.7, taper=True)


def ship(p, x, y, s=1.0):
    """A cog under its square sail."""
    def at(points):
        return placed(points, x, y, s)
    p.line(at([(0, 2), (0, -92)]), 3.2)
    p.line(at([(0, -90), (-54, -8)]), 1.2, alpha=0.8)
    p.line(at([(0, -90), (54, -10)]), 1.2, alpha=0.8)
    sail = curve([(-36, -80), (0, -83), (36, -80)], step=3) + curve([(40, -50), (34, -24)], step=3) \
        + curve([(0, -16), (-34, -24)], step=3) + curve([(-28, -50), (-36, -80)], step=3)
    p.shape(at(sail), LIGHT, 2.0)
    for k in (-20, 20):
        p.line(at(curve([(k, -81), (k * 1.25 + 4, -50), (k, -19)], step=4)), 1.0, alpha=0.5)
    sun(p, x + 3 * s, y - 50 * s, 13 * s, RED)
    p.line(at([(-41, -81), (41, -81)]), 3.0)
    flag(p, x, y - 88 * s, RED, 18 * s)
    hull = curve([(-62, -22), (-54, 4), (-34, 18), (0, 22), (36, 18), (56, 2), (64, -26)], step=4) \
        + curve([(52, -18), (30, -4), (0, 0), (-30, -4), (-50, -14), (-62, -22)], step=4)
    p.shape(at(hull), WOOD, 2.2)
    for k in (6, 12):
        p.line(at(curve([(-52 + k, k - 6), (0, k), (54 - k, k - 8)], step=5)), 1.2, alpha=0.7)
    p.shape(at([(42, -14), (44, -34), (68, -38), (64, -24)]), WOOD, 1.8)
    for dx, dy, n in ((-84, 20, 8), (-66, 29, 6), (-40, 38, 4)):
        waves(p, x + dx * s, y + dy * s, n)


def sun(p, x, y, r, colour):
    p.c.save()
    p.c.set_source_rgb(*colour)
    p.c.arc(x, y, r * 0.42, 0, 2 * math.pi)
    p.c.fill()
    p.c.set_line_width(r * 0.16)
    for k in range(8):
        a = math.pi * k / 4
        p.c.move_to(x + r * 0.58 * math.cos(a), y + r * 0.58 * math.sin(a))
        p.c.line_to(x + r * math.cos(a), y + r * math.sin(a))
        p.c.stroke()
    p.c.restore()


def serpent(p, x, y, s=1.0):
    """The žaltys of the sea, crowned, its coils out of the water."""
    skin = (0.47, 0.55, 0.40)

    def coil(cx, r, thick):
        out = [(cx + r * math.cos(a), -r * 1.15 * math.sin(a)) for a in np.linspace(math.pi, 0, 16)]
        inn = [(cx + (r - thick) * math.cos(a), -(r - thick) * 1.05 * math.sin(a)) for a in np.linspace(0, math.pi, 14)]
        p.shape(placed(out + inn, x, y, s), skin, 2.0, wobble=0.2)
        for a in np.linspace(0.35, math.pi - 0.35, 8):
            p.line(placed([(cx + (r - 1) * math.cos(a), -(r - 1) * 1.15 * math.sin(a)),
                           (cx + (r - thick * 0.55) * math.cos(a), -(r - thick * 0.55) * 1.1 * math.sin(a))], x, y, s),
                   1.2, alpha=0.7, wobble=0)
    coil(14, 23, 13)
    coil(56, 17, 10)
    p.shape(placed(curve([(80, 0), (84, -14), (94, -22), (90, -10), (89, 0)], step=3), x, y, s), skin, 1.8, wobble=0.1)
    neck = curve([(-22, 0), (-24, -22), (-34, -38), (-30, -54), (-40, -62), (-56, -58), (-68, -50), (-64, -45),
                  (-50, -46), (-46, -38), (-42, -22), (-38, 0)], step=3)
    p.shape(placed(neck, x, y, s), skin, 2.0, wobble=0.2)
    for k in range(4):
        p.line(placed([(-24 - k * 2.6, -8 - k * 9), (-31 - k * 2.0, -7 - k * 9)], x, y, s), 1.2, alpha=0.7, wobble=0)
    p.line(placed([(-49, -54), (-47, -54)], x, y, s), 3.4, wobble=0)
    p.line(placed([(-68, -48), (-78, -44), (-84, -48)], x, y, s), 1.6, RED, wobble=0.1)
    p.line(placed([(-78, -44), (-84, -40)], x, y, s), 1.6, RED, wobble=0.1)
    p.shape(placed([(-48, -62), (-51, -74), (-45, -68), (-41, -77), (-37, -68), (-31, -72), (-34, -60)], x, y, s),
            (0.82, 0.64, 0.28), 1.6, wobble=0)
    for dx, dy, n in ((-60, 5, 8), (-44, 13, 6)):
        waves(p, x + dx * s, y + dy * s, n)


def compass(p, x, y, r):
    c = p.c
    c.set_source_rgba(*LIGHT, 0.75)
    c.arc(x, y, r, 0, 2 * math.pi)
    c.fill()
    for q, width in ((r, 3), (r * 0.93, 1.2), (r * 0.62, 1.2)):
        c.set_source_rgb(*INK)
        c.set_line_width(width)
        c.arc(x, y, q, 0, 2 * math.pi)
        c.stroke()
    for k in range(72):
        a = 2 * math.pi * k / 72
        c.move_to(x + r * 0.93 * math.cos(a), y + r * 0.93 * math.sin(a))
        c.line_to(x + r * math.cos(a), y + r * math.sin(a))
    c.stroke()
    for turn, reach, wide in ((22.5, 0.6, 0.12), (45, 0.76, 0.15), (0, 0.98, 0.19)):
        for k in range(8 if turn == 22.5 else 4):
            a = math.radians(turn + k * (45 if turn == 22.5 else 90))
            for side in (-1, 1):
                b = a + side * math.pi / (8 if turn == 22.5 else 4)
                tri = [(x, y), (x + r * reach * math.cos(a), y + r * reach * math.sin(a)),
                       (x + r * wide * math.cos(b), y + r * wide * math.sin(b))]
                p.wash(tri, (RED if turn == 0 else INK) if side == 1 else LIGHT)
                p.path(tri, True)
                c.set_source_rgb(*INK)
                c.set_line_width(1.2)
                c.stroke()
    p.wash([(x + r * 0.13 * math.cos(a), y + r * 0.13 * math.sin(a)) for a in np.linspace(0, 6.283, 24)], LIGHT)
    sun(p, x, y, r * 0.13, RED)
    # North: a small spear head over the ring.
    p.shape([(x, y - r * 1.24), (x + 8, y - r * 1.09), (x, y - r * 1.03), (x - 8, y - r * 1.09)], RED, 1.6, wobble=0)


def cartouche(p, x, y, w, h, title):
    """The title on an unrolled birch-bark sheet."""
    for side in (-1, 1):  # the rolled ends behind it
        e = x + side * w / 2
        p.shape(curve([(e - side * 26, y - h / 2 + 12), (e + side * 22, y - h / 2 + 18), (e + side * 14, y),
                       (e + side * 24, y + h / 2 + 12), (e - side * 26, y + h / 2 + 10)], step=4), THATCH, 2.2)
        p.hatch([(e - side * 4, y - h / 2 + 10), (e + side * 26, y - h / 2 + 10), (e + side * 26, y + h / 2 + 14),
                 (e - side * 4, y + h / 2 + 14)], 5, 0.1, 0.35)
    sheet = curve([(x - w / 2, y - h / 2 + 5), (x - w / 4, y - h / 2 - 2), (x, y - h / 2 + 3),
                   (x + w / 4, y - h / 2 - 2), (x + w / 2, y - h / 2 + 5)], step=5)
    sheet += [(q[0], q[1] + h) for q in sheet][::-1]
    p.shape(sheet, LIGHT, 2.6)
    p.line([(x + (q[0] - x) * 0.955, y + (q[1] - y) * 0.87) for q in [*sheet, sheet[0]]], 1.4, RED)
    for text, size, dy in title:
        text_at(p, text, x, y + dy, size, LAND_FONT if size > 40 else PLACE_FONT, INK, halo=False)


def border(p):
    """A woven sash round the map: red lozenges on linen, suns in the corners."""
    c = p.c
    c.set_fill_rule(cairo.FILL_RULE_EVEN_ODD)
    c.rectangle(0, 0, W, H)
    c.rectangle(FRAME, FRAME, W - 2 * FRAME, H - 2 * FRAME)
    c.set_source_rgb(*LIGHT)
    c.fill()
    c.set_fill_rule(cairo.FILL_RULE_WINDING)

    def lozenge(x, y, rx, ry, colour):
        p.wash([(x - rx, y), (x, y - ry), (x + rx, y), (x, y + ry)], colour)

    mid = FRAME / 2 + 1
    for along, across in ((W, H), (H, W)):
        n = round((along - 2 * FRAME) / 44)
        cell = (along - 2 * FRAME) / n
        for edge in (mid, across - mid):
            for k in range(n):
                q = FRAME + cell * (k + 0.5)
                for size, colour in ((15, RED), (9.5, LIGHT), (5, INK)):
                    a, b = (q, edge) if along == W else (edge, q)
                    lozenge(a, b, *((size * 1.25, size) if along == W else (size, size * 1.25)), colour)
                for side in (-1, 1):  # the small triangles between two lozenges
                    a, b = q + cell / 2, edge + side * 15
                    tri = [(a - 9, b), (a + 9, b), (a, b - side * 10)]
                    p.wash(tri if along == W else [(v, u) for u, v in tri], INK)
    for x in (mid, W - mid):
        for y in (mid, H - mid):
            c.set_source_rgb(*RED)
            c.rectangle(x - 21, y - 21, 42, 42)
            c.fill()
            sun(p, x, y, 18, LIGHT)
    for inset, width in ((2, 5), (8, 1.5), (FRAME - 6, 1.5), (FRAME, 4)):
        c.set_source_rgb(*INK)
        c.set_line_width(width)
        c.rectangle(inset, inset, W - 2 * inset, H - 2 * inset)
        c.stroke()


# ---- names ----


def text_size(c, text, size, font):
    c.select_font_face(*font)
    c.set_font_size(size)
    return c.text_extents(text)


def text_at(p, text, x, y, size, font=PLACE_FONT, colour=INK, halo=True):
    """The text centred on (x, y), on a halo of bare paper."""
    c = p.c
    e = text_size(c, text, size, font)
    c.move_to(x - e.width / 2 - e.x_bearing, y + size * 0.3)
    c.text_path(text)
    if halo:
        c.set_source_rgba(*PAPER, 0.85)
        c.set_line_width(size * 0.24)
        c.stroke_preserve()
    c.set_source_rgb(*colour)
    c.fill()


def check_fonts():
    for family in (PLACE_FONT[0], LAND_FONT[0]):
        names = {n for n, *_ in PLACES} | {line for lines, *_ in LANDS for line in lines}
        letters = " ".join(f"{ord(ch):x}" for ch in sorted(set("".join(names)) - {" "}))
        found = subprocess.run(["fc-list", f":family={family}:charset={letters}", "family"], capture_output=True,
                               text=True, check=True).stdout
        if not found.strip():
            sys.exit(f"font {family}: missing, or without a letter of the names (Debian: fonts-urw-base35)")


VIGNETTES = {  # their boxes: left, top, right, bottom
    "cartouche": (72, 72, 500, 212), "ship": (186, 228, 366, 400), "compass": (100, 440, 270, 632),
    "serpent": (92, 730, 262, 850), "aurochs": (1345, 838, 1475, 932), "elk": (1440, 640, 1540, 752)}


def boxes(c):
    """Every name and picture with the box it takes; exits on an overlap or a box outside the frame."""
    out = [(f"the {k}", box) for k, box in VIGNETTES.items()]
    for name, _, x, y, (left, up, right, down) in PLACES:
        out.append((f"{name}'s picture", (x - left, y - up, x + right, y + down)))
        w = text_size(c, name, PLACE_SIZE, PLACE_FONT).width / 2 + 4
        ty = y + down + 24
        out.append((f"{name}'s name", (x - w, ty - 22, x + w, ty + 22)))
    for lines, x, y, size in LANDS:
        w = max(text_size(c, line, size, LAND_FONT).width for line in lines) / 2 + 6
        h = size * 0.9 * len(lines) / 2
        out.append((" ".join(lines), (x - w, y - h, x + w, y + h)))
    bad = [f"{a} overlaps {b}" for i, (a, p) in enumerate(out) for b, q in out[:i]
           if p[0] < q[2] and q[0] < p[2] and p[1] < q[3] and q[1] < p[3]]
    bad += [f"{a} leaves the frame" for a, (x0, y0, x1, y1) in out
            if x0 < FRAME or y0 < FRAME or x1 > W - FRAME or y1 > H - FRAME]
    if bad:
        sys.exit("\n".join(bad))
    return [box for _, box in out]


# ---- the picture ----


def mask_of(polygons, width=0.0):
    """1 inside the polygons (or along the lines, `width` wide)."""
    s = cairo.ImageSurface(cairo.FORMAT_A8, W, H)
    p = Pen(s, 0)
    p.c.set_source_rgba(0, 0, 0, 1)
    for q in polygons:
        p.path(q, not width)
        if width:
            p.c.set_line_width(width)
            p.c.stroke()
        else:
            p.c.fill()
    s.flush()
    return np.ndarray((H, s.get_stride()), np.uint8, s.get_data())[:, :W].astype(np.float32) / 255


def lay(ground, colour, amount):
    return ground + (np.array(colour, np.float32) - ground) * np.clip(amount, 0, 1)[..., None]


def road(a, b, side):
    (ax, ay), (bx, by) = a, b
    d = math.hypot(bx - ax, by - ay)
    bend = d * 0.07 * side
    return curve([a, (ax + (bx - ax) * 0.33 - (by - ay) / d * bend, ay + (by - ay) * 0.33 + (bx - ax) / d * bend),
                  (ax + (bx - ax) * 0.68 + (by - ay) / d * bend, ay + (by - ay) * 0.68 - (bx - ax) / d * bend), b])


def draw():
    check_fonts()
    rng, rnd = np.random.default_rng(1250), random.Random(1250)
    taken = boxes(cairo.Context(cairo.ImageSurface(cairo.FORMAT_A8, 8, 8)))
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)

    coast = ragged(curve(COAST, step=60), rnd, 16)
    islands = [ragged(curve(q, True, 40), rnd, 8, True) for q in ISLANDS]
    round_ = np.linspace(0, 2 * math.pi, 14)[:-1]
    lakes = [ragged([(x + rx * math.cos(a), y + ry * math.sin(a)) for a in round_], rnd, 5, True)
             for x, y, rx, ry in LAKES]
    rivers = [ragged(curve(q, step=22), rnd, 4) for q in RIVERS]
    land = mask_of([[*coast, (W + 60, H + 60), (W + 60, -60)], *islands])
    solid = land > 0.5

    # The washes: the paper, the sea deeper in tone by the coast, a tint per land, a dark haze at the south-east edge.
    ground = np.broadcast_to(np.array(PAPER, np.float32), (H, W, 3)).copy()
    blot = noise(rng, 5) * 0.6 + noise(rng, 14) * 0.4
    out_at_sea = ndimage.distance_transform_edt(~solid)
    ground = lay(ground, WATER, (~solid) * (0.50 + 0.45 * np.exp(-out_at_sea / 38) + 0.16 * blot))

    def tint(x, y, rx, ry):
        return np.clip(1.25 - np.hypot((xx - x) / rx, (yy - y) / ry) + 0.25 * blot, 0, 1)
    order = np.maximum(tint(1090, 90, 520, 190), tint(480, 860, 350, 230))
    ground = lay(ground, (0.83, 0.62, 0.50), solid * 0.55 * order)
    ground = lay(ground, (0.70, 0.73, 0.47), solid * 0.60 * tint(890, 560, 500, 260))
    ground = lay(ground, (0.86, 0.72, 0.42), solid * 0.60 * tint(1690, 470, 380, 360))
    haze = np.clip(1.15 - np.hypot((xx - W) / 330, (yy - H) / 260) + 0.22 * blot, 0, 1)
    ground = lay(ground, (0.45, 0.34, 0.26), haze * 0.75)
    inland = ndimage.distance_transform_edt(solid)
    ground = lay(ground, (0.62, 0.48, 0.30), solid * 0.35 * np.exp(-inland / 12))
    surface = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H)
    data = np.ndarray((H, surface.get_stride() // 4, 4), np.uint8, surface.get_data())
    data[:, :W, :3] = np.clip(ground[..., ::-1] * 255, 0, 255).astype(np.uint8)
    # The lines along the coast, each fainter than the last.
    rings = np.zeros((H, W), np.float32)
    for k, off in enumerate((9, 19, 31, 45)):
        rings = np.maximum(rings, np.clip(1.4 - np.abs(out_at_sea + 2.0 * blot - off), 0, 1) * (0.6 - 0.12 * k))
    lined = lay(ground, INK, rings * ~solid)
    data[:, :W, :3] = np.clip(lined[..., ::-1] * 255, 0, 255).astype(np.uint8)
    surface.mark_dirty()

    p = Pen(surface, 7)
    def stream(river, extra, colour):  # it widens towards the mouth
        p.c.set_source_rgb(*colour)
        for k in range(len(river) - 1):
            p.c.set_line_width(2.5 + 5.5 * k / len(river) + extra)
            p.path(river[k:k + 2])
            p.c.stroke()
    # The banks on land only, then the coast and the lakes' shores, then the water over them: open mouths.
    p.c.save()
    p.path([*coast, (W + 60, H + 60), (W + 60, -60)], True)
    p.c.clip()
    for river in rivers:
        stream(river, 3.0, INK)
    p.c.restore()
    p.line(coast, 3.6, wobble=0.3)
    for island in islands:
        p.line([*island, island[0]], 3.0, wobble=0.3)
    for lake in lakes:
        p.shape(lake, WATER, 2.2)
    for river in rivers:
        stream(river, 0.0, WATER)
    bx, by = LAKES[0][:2]  # the white lake by Belozersk
    p.wash([(bx + (q[0] - bx) * 0.86, by + (q[1] - by) * 0.8) for q in lakes[0]], (0.90, 0.92, 0.88))
    waves(p, bx - 34, by + 2, 3)

    feet = {name: (x, y + 4) for name, _, x, y, _ in PLACES}
    roads = []  # each only between the pictures and names, never over one
    for a, b, side in ROADS:
        roads.append([q for q in road(feet[a], feet[b], side)
                      if not any(x0 - 5 < q[0] < x1 + 5 and y0 - 5 < q[1] < y1 + 5 for x0, y0, x1, y1 in taken)])
        if (mask_of(lakes)[[int(q[1]) for q in roads[-1]], [int(q[0]) for q in roads[-1]]] > 0.5).any():
            sys.exit(f"the road from {a} to {b} runs through a lake: bend it the other way")
    for q in roads:
        p.c.set_dash([11, 9])
        for width, colour, alpha in ((6.5, PAPER, 0.7), (3.4, RED, 0.95)):
            p.c.set_source_rgba(*colour, alpha)
            p.c.set_line_width(width)
            p.path(q)
            p.c.stroke()
        p.c.set_dash([])

    # Where a tree or a hill may stand: on land, clear of the water, the roads, every name and picture.
    free = inland > 12
    free &= mask_of(rivers, 22) < 0.5
    free &= mask_of(lakes) < 0.5
    free &= mask_of(lakes, 14) < 0.5
    free &= mask_of(roads, 18) < 0.5
    for x0, y0, x1, y1 in taken:
        free[max(0, int(y0) - 3):int(y1) + 4, max(0, int(x0) - 3):int(x1) + 4] = False
    free[:FRAME + 4], free[H - FRAME - 4:], free[:, :FRAME + 4], free[:, W - FRAME - 4:] = False, False, False, False

    def clear(x, y, w, h):
        x0, x1, y0, y1 = int(x - w), int(x + w), int(y - h), int(y + 2)
        return x0 >= 0 and y0 >= 0 and x1 < W and y1 < H and bool(free[y0:y1, x0:x1].all())

    hilly = []
    signs = []  # (the foot's y, what draws it): the nearer over the farther
    for x, y, w, h in HILLS:
        if clear(x, y, w, h):
            signs.append((y, lambda x=x, y=y, w=w, h=h: hill(p, x, y, w, h)))
            hilly.append((x, y, w, h))
        else:
            print(f"hill at {x} {y}: no room, left out", file=sys.stderr)
    for x, y, w, h in hilly:
        free[int(y - h):int(y + 3), int(x - w):int(x + w)] = False
    stood = []
    for fx, fy, rx, ry, spruces in FORESTS:
        for _ in range(int(rx * ry / 9)):
            a, q = rnd.uniform(0, 2 * math.pi), math.sqrt(rnd.uniform(0, 1))
            x, y, s = fx + rx * q * math.cos(a), fy + ry * q * math.sin(a), rnd.uniform(0.85, 1.12)
            if clear(x, y, 12, 35) and all(abs(x - u) > 17 or abs(y - v) > 13 for u, v in stood):
                stood.append((x, y))
                tree = spruce if rnd.random() < spruces else oak
                signs.append((y, lambda tree=tree, x=x, y=y, s=s: tree(p, x, y, s)))
    for _ in range(420):
        x, y = rnd.uniform(FRAME, W - FRAME), rnd.uniform(FRAME, H - FRAME)
        if haze[int(y), int(x)] < 0.1 and clear(x, y, 12, 14) and \
                all(abs(x - u) > 34 or abs(y - v) > 30 for u, v in stood):
            stood.append((x, y))
            signs.append((y, lambda x=x, y=y: grass(p, x, y)))
    # The south-east edge: drifts of sand and bare trees under a dark haze, no name.
    for x, y, w, h in ((1900, 800, 46, 26), (1840, 838, 56, 30), (1930, 850, 50, 32), (1780, 878, 50, 26),
                       (1868, 890, 62, 36), (1725, 930, 44, 22), (1810, 938, 60, 32), (1915, 940, 58, 36)):
        signs.append((y, lambda x=x, y=y, w=w, h=h: dune(p, x, y, w * 0.95, h)))
    for x, y in ((1700, 890), (1790, 832), (1862, 948), (1945, 790)):
        signs.append((y, lambda x=x, y=y: bare_tree(p, x, y)))
    for name, picture, x, y, _ in PLACES:
        signs.append((y, lambda picture=picture, x=x, y=y: picture(p, x, y)))
    for _, sign in sorted(signs, key=lambda q: q[0]):
        sign()

    aurochs(p, 1352, 842, 1.12)
    elk(p, 1536, 656, 1.0, True)
    ship(p, 270, 345, 1.05)
    serpent(p, 172, 825, 1.0)
    compass(p, 185, 545, 80)
    cartouche(p, 286, 140, 370, 112, [("A Map of", 30, -28), ("the Baltic Lands", 54, 18)])
    for lines, x, y, size in LANDS:
        for k, line in enumerate(lines):
            text_at(p, line, x, y + (k - (len(lines) - 1) / 2) * size * 0.9, size, LAND_FONT, RED)
    for name, _, x, y, (_, _, _, down) in PLACES:
        text_at(p, name, x, y + down + 24, PLACE_SIZE)
    border(p)
    surface.flush()

    # The paper over it all: its grain, stains, the folds, the darkened edges.
    picture = data[:, :W, 2::-1].astype(np.float32) / 255
    grain = ndimage.gaussian_filter(rng.normal(0, 1, (H, W)), 1.0) * 0.022
    shade = 1 + grain + 0.045 * noise(rng, 9) + 0.03 * noise(rng, 40)
    for k in (1, 2, 3):
        d = np.abs(xx - W * k / 4 + 1.5 * np.sin(yy / 90))
        shade -= 0.10 * np.exp(-d / 1.6) + 0.05 * np.exp(-d / 14)
        shade += 0.05 * np.exp(-np.abs(d - 3) / 2)
    d = np.abs(yy - H / 2 + 1.5 * np.sin(xx / 110))
    shade -= 0.10 * np.exp(-d / 1.6) + 0.05 * np.exp(-d / 14)
    edge = np.minimum(np.minimum(xx, W - xx), np.minimum(yy, H - yy))
    shade -= 0.22 * np.exp(-(edge + 8 * noise(rng, 20)) / 26)
    picture = np.clip(picture * shade[..., None] * np.array([1.0, 0.985, 0.95], np.float32), 0, 1)
    return Image.fromarray((picture * 255).astype(np.uint8), "RGB")


def dune(p, x, y, w, h):
    """A drift of sand: a long windward back, a dark lee side."""
    crest = curve([(x - w, y), (x - w * 0.4, y - h * 0.45), (x + w * 0.15, y - h)], step=4)
    foot = curve([(x + w * 0.15, y - h), (x + w * 0.3, y - h * 0.45), (x + w * 0.12, y)], step=4)
    p.wash(crest + foot, (0.80, 0.64, 0.42))
    lee = foot + curve([(x + w * 0.12, y), (x + w, y), (x + w * 0.55, y - h * 0.35), (x + w * 0.15, y - h)], step=4)
    p.wash(lee, (0.55, 0.40, 0.28))
    p.hatch(lee, 5, 0.7, 0.6)
    p.line(crest + foot, 2.0, taper=True)
    p.line(curve([(x + w * 0.15, y - h), (x + w * 0.55, y - h * 0.35), (x + w, y)], step=4), 2.0, taper=True)


def bare_tree(p, x, y):
    p.line([(x, y), (x + 1, y - 18), (x - 2, y - 32)], 2.4)
    for dx, up, dy in ((-9, 14, 9), (9, 17, 10), (-7, 22, 8), (7, 25, 8)):
        p.line([(x, y - up), (x + dx, y - up - dy)], 1.5)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", default=OUT)
    out = ap.parse_args().out
    # 256 colours are enough for ink and washes on paper: a third of the file.
    few = draw().quantize(256, kmeans=2, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    few.save(out, optimize=True)
    print(f"Wrote {out}, {os.path.getsize(out) // 1024} KB")


if __name__ == "__main__":
    main()
