"""Paint the inventory pictures of what the strangers left at Vilkakalnis (plan vilkakalnis-region): a strap with a buckle,
a scroll in signs nobody here reads.

    python3 tools/textures/clues.py

    media/textures/inventory/quest/foreign_buckle.png    64 x 64 RGBA (1 x 1 grid cell)
    media/textures/inventory/quest/foreign_scroll.png    64 x 128 RGBA (1 x 2): a dark roll, rust red signs in columns

Once written the PNGs are the source: repaint them by hand and the game shows them without a rebuild; run this again only
to start one over (it overwrites them). Helpers: tools/textures/gifts.py.
"""

import math
import random

from PIL import Image, ImageDraw

from gifts import SS, finish, shadow_of


def buckle():
    n, s = 64 * SS, SS
    body = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    d.polygon([(2 * s, 24 * s), (31 * s, 23 * s), (31 * s, 41 * s), (4 * s, 42 * s), (7 * s, 36 * s), (2 * s, 31 * s)], fill=(62, 34, 20))
    for k in range(6):  # the stitches along the strap
        for y in (26.5, 38):
            d.line(((8 + 4 * k) * s, y * s, (10 + 4 * k) * s, y * s), fill=(150, 116, 70), width=s)
    cx, cy, r = 42 * s, 32 * s, 15 * s
    for k in range(120):  # a snake that bites its tail: thin at the tail, thick at the neck
        a = -0.35 + 2 * math.pi * k / 120
        w = (2.0 + 2.6 * k / 120) * s
        x, y = cx + r * math.cos(a), cy + r * math.sin(a)
        light = 0.72 + 0.45 * max(0.0, -0.6 * math.cos(a) - 0.8 * math.sin(a)) + (0.12 if k % 6 < 3 else 0.0)
        d.ellipse((x - w, y - w, x + w, y + w), fill=tuple(int(c * light) for c in (176, 128, 58)))
    hx, hy = cx + r * math.cos(-0.45), cy + r * math.sin(-0.45)
    d.ellipse((hx - 6 * s, hy - 5 * s, hx + 6 * s, hy + 5 * s), fill=(188, 140, 66))
    d.ellipse((hx - s, hy - 3 * s, hx + 2 * s, hy), fill=(130, 16, 14))
    d.line((27 * s, 32 * s, 56 * s, 33 * s), fill=(120, 86, 40), width=3 * s)
    d.line((27 * s, 31 * s, 56 * s, 32 * s), fill=(206, 164, 92), width=s)
    finish(Image.alpha_composite(shadow_of(body.getchannel("A"), 2 * s), body), "quest/foreign_buckle.png")


def scroll():
    w, h, s = 64 * SS, 128 * SS, SS
    rng = random.Random(77)
    body = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    edge = [((9 + rng.uniform(-0.8, 0.8)) * s, y * s) for y in range(16, 113, 4)]
    edge += [((55 + rng.uniform(-0.8, 0.8)) * s, y * s) for y in range(112, 15, -4)]
    d.polygon(edge, fill=(142, 112, 78))
    for _ in range(900):  # the skin's grain
        x, y, t = rng.uniform(11, 53) * s, rng.uniform(17, 111) * s, rng.uniform(-16, 14)
        d.ellipse((x, y, x + 1.4 * s, y + 1.4 * s), fill=tuple(int(c + t) for c in (142, 112, 78)))
    ink = (104, 22, 16)
    for col in range(4):  # signs in columns: hooks, rings, strokes
        x = (17 + 10 * col) * s
        for row in range(9 if col < 3 else 5):
            y, kind = (25 + 9.4 * row) * s, rng.randrange(4)
            if kind == 0:
                d.arc((x - 3 * s, y - 3 * s, x + 3 * s, y + 3 * s), 30, 300, fill=ink, width=int(1.4 * s))
            elif kind == 1:
                d.ellipse((x - 2.6 * s, y - 2.6 * s, x + 2.6 * s, y + 2.6 * s), outline=ink, width=int(1.3 * s))
                d.line((x - 4.5 * s, y + s, x + 4.5 * s, y - s), fill=ink, width=int(1.2 * s))
            elif kind == 2:
                d.line([(x - 3 * s, y - 3 * s), (x + 3 * s, y - 2 * s), (x - 2 * s, y + 3 * s)], fill=ink, width=int(1.4 * s))
            else:
                d.line((x, y - 3.5 * s, x, y + 3.5 * s), fill=ink, width=int(1.4 * s))
                d.arc((x - s, y - 3 * s, x + 4 * s, y + 2 * s), 270, 90, fill=ink, width=int(1.2 * s))
    for y0, y1 in ((7, 19), (109, 121)):  # the rolled ends on dark sticks
        for y in range(y0 * s, y1 * s):
            t = (y - y0 * s) / ((y1 - y0) * s)
            k = 0.55 + 0.6 * math.sin(math.pi * min(1.0, t * 1.15)) ** 0.8
            d.line((8 * s, y, 56 * s, y), fill=tuple(int(c * k) for c in (148, 118, 82)))
        d.rectangle((3 * s, (y0 + 3) * s, 8 * s, (y1 - 3) * s), fill=(38, 26, 22))
        d.rectangle((56 * s, (y0 + 3) * s, 61 * s, (y1 - 3) * s), fill=(38, 26, 22))
    finish(Image.alpha_composite(shadow_of(body.getchannel("A"), 2 * s), body), "quest/foreign_scroll.png")


if __name__ == "__main__":
    buckle()
    scroll()
