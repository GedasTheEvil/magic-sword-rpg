"""Paint the inventory pictures of what the nykštukai carry (plan nykstukai): a rough garnet in its rock, a polished one,
a few foreign coins; and a lump of the black iron of the old mine (plan vilkakalnis-mine).

    python3 tools/textures/hoard.py

    media/textures/inventory/misc/{rough_garnet,garnet,foreign_coins,black_iron}.png    64 x 64 RGBA each (1 x 1 grid cell)

Once written the PNGs are the source: repaint them by hand and the game shows them without a rebuild; run this again only
to start one over (it overwrites them). Helpers: tools/textures/gifts.py.
"""

import math
import random

from PIL import Image, ImageDraw, ImageFilter

from gifts import SS, finish, shadow_of

N = 64 * SS


def tone(colour, k):
    return tuple(max(0, min(255, int(c * k))) for c in colour) + (255,)


def facets(outline, centre, colour, rng, d, light=(-0.6, -0.8)):
    """A crystal: flat faces from its outline to a smaller one inside, each lit by the way it looks."""
    cx, cy = centre
    inner = [(cx + (x - cx) * 0.45, cy + (y - cy) * 0.45) for x, y in outline]
    for k, p in enumerate(outline):
        q, qi, pi = outline[(k + 1) % len(outline)], inner[(k + 1) % len(outline)], inner[k]
        mx, my = (p[0] + q[0]) / 2 - cx, (p[1] + q[1]) / 2 - cy
        r = math.hypot(mx, my) or 1
        d.polygon([p, q, qi, pi], fill=tone(colour, 0.75 + 0.55 * (mx * light[0] + my * light[1]) / r + rng.uniform(-0.08, 0.08)))
    d.polygon(inner, fill=tone(colour, 1.2))


def ring(cx, cy, rx, ry, n, rng, rough=0.1, turn=0.0):
    return [(cx + rx * (1 + rng.uniform(-rough, rough)) * math.cos(2 * math.pi * k / n + turn),
             cy + ry * (1 + rng.uniform(-rough, rough)) * math.sin(2 * math.pi * k / n + turn)) for k in range(n)]


def rough_garnet():
    rng = random.Random(8)
    body = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    facets(ring(32 * SS, 34 * SS, 25 * SS, 21 * SS, 9, rng), (32 * SS, 34 * SS), (92, 86, 82), rng, d)
    for _ in range(90):  # the rock's grain
        x, y, r = rng.uniform(12, 52) * SS, rng.uniform(18, 50) * SS, rng.uniform(0.3, 0.9) * SS
        if body.getpixel((int(x), int(y)))[3]:
            d.ellipse((x - r, y - r, x + r, y + r), fill=tone((92, 86, 82), rng.choice((0.6, 1.5))))
    for cx, cy, r in ((30, 32, 11.5), (43, 41, 5.5), (19, 41, 4)):
        facets(ring(cx * SS, cy * SS, r * SS, r * SS, 7, rng, 0.06, rng.uniform(0, 1)), (cx * SS, cy * SS), (158, 22, 34), rng, d)
    finish(Image.alpha_composite(shadow_of(body.getchannel("A"), 2 * SS), body), "misc/rough_garnet.png")


def garnet():
    mask = Image.new("L", (N, N), 0)
    ImageDraw.Draw(mask).ellipse((13 * SS, 16 * SS, 51 * SS, 48 * SS), fill=255)
    body = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    px, inside = body.load(), mask.load()
    for y in range(N):
        for x in range(N):
            if inside[x, y]:
                u, v = (x / SS - 32) / 19, (y / SS - 32) / 16
                r = math.hypot(u, v)
                glow = max(0.0, 1 - math.hypot(u - 0.35, v - 0.4) * 1.3)  # the light gathered on the far side
                k = 0.95 - 0.55 * r ** 3 - 0.2 * (u + v) * 0.5
                px[x, y] = (min(255, int(150 * k + 105 * glow)), int(16 * k + 58 * glow), int(30 * k + 26 * glow), 255)
    shine = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    ImageDraw.Draw(shine).ellipse((20 * SS, 20 * SS, 32 * SS, 27 * SS), fill=(255, 232, 226, 225))
    body = Image.alpha_composite(body, shine.filter(ImageFilter.GaussianBlur(1.2 * SS)))
    finish(Image.alpha_composite(shadow_of(mask, 2 * SS), body), "misc/garnet.png")


def coin(rng, r, tilt):
    """An eight-sided silver coin, a ring in its middle, signs round it, on its own picture."""
    n = int(2 * r + 4 * SS)
    pic = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    c = n / 2
    silver = (176, 178, 172)
    for less, off, k in ((0, 0, 0.55), (1.2, -0.2, 1.15), (2.2, 0.2, 0.92)):
        d.regular_polygon((c + off * SS, c + off * SS, r - less * SS), 8, fill=tone(silver, k))
    for k in range(4):  # signs no one here can read
        a = k * math.pi / 2 + 0.35
        x, y = c + 0.62 * r * math.cos(a), c + 0.62 * r * math.sin(a)
        for _ in range(3):
            dx, dy = rng.uniform(-1, 1) * 0.16 * r, rng.uniform(-1, 1) * 0.16 * r
            d.line((x - dx, y - dy, x + dx, y + dy), fill=tone(silver, 0.45), width=int(0.8 * SS))
    h = 0.26 * r
    d.ellipse((c - h, c - h, c + h, c + h), fill=tone(silver, 1.1), outline=tone(silver, 0.5), width=int(0.9 * SS))
    return pic.rotate(tilt, Image.BICUBIC)


def foreign_coins():
    rng = random.Random(3)
    body = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    for x, y, tilt in ((21, 22, 10), (43, 24, 50), (24, 43, 75), (40, 41, 30)):
        c = coin(rng, 12.5 * SS, tilt)
        layer = Image.new("RGBA", (N, N), (0, 0, 0, 0))
        layer.alpha_composite(c, (int(x * SS - c.width / 2), int(y * SS - c.height / 2)))
        body = Image.alpha_composite(body, shadow_of(layer.getchannel("A"), SS))
        body = Image.alpha_composite(body, layer)
    finish(body, "misc/foreign_coins.png")


def black_iron():
    rng = random.Random(14)
    c = (32 * SS, 34 * SS)
    outline = ring(*c, 24 * SS, 19 * SS, 11, rng, 0.12)
    body = Image.new("RGBA", (N, N), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    facets(outline, c, (58, 60, 72), rng, d)
    body = body.filter(ImageFilter.GaussianBlur(1.6 * SS))  # it ran once: no sharp edge on it
    d = ImageDraw.Draw(body)
    for x, y, r in ((24, 29, 5), (37, 27, 4.2), (44, 36, 3.6), (31, 39, 4.6), (19, 38, 3), (39, 44, 2.6)):  # dents as of thumbs
        d.ellipse(((x - r) * SS, (y - 0.7 * r) * SS, (x + r) * SS, (y + 0.7 * r) * SS), fill=tone((58, 60, 72), 0.55))
        d.arc(((x - r) * SS, (y - 0.7 * r) * SS, (x + r) * SS, (y + 0.7 * r) * SS), 20, 160, fill=tone((58, 60, 72), 2.3), width=SS)
    body = body.filter(ImageFilter.GaussianBlur(0.5 * SS))
    finish(Image.alpha_composite(shadow_of(body.getchannel("A"), 2 * SS), body), "misc/black_iron.png")


if __name__ == "__main__":
    rough_garnet()
    garnet()
    foreign_coins()
    black_iron()
