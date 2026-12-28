"""Paint the inventory picture of Butvilė's wedding brooch (plan bandit-camp): an open ring of silver, a grass snake's head at each end, a pin across.

    python3 tools/textures/brooch.py

    media/textures/inventory/quest/wedding_brooch.png    64 x 64 RGBA (1 x 1 grid cell)

Once written the PNG is the source: repaint it by hand and the game shows it without a rebuild; run this again only to start
it over (it overwrites it). Helpers: tools/textures/gifts.py.
"""

import math

from PIL import Image, ImageDraw

from gifts import SS, finish, shadow_of

SILVER = (188, 192, 196)


def tone(k):
    return tuple(max(0, min(255, int(c * k))) for c in SILVER) + (255,)


def dot(d, x, y, r, k):
    d.ellipse((x - r, y - r, x + r, y + r), fill=tone(k))


def brooch():
    n, s = 64 * SS, SS
    body = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    cx, cy, r = 32 * s, 31 * s, 20 * s
    gap = 0.42  # half the opening at the foot, radians
    steps = 260
    for rim, less, k in ((5.0, 0.0, 0.42), (4.2, 0.4, 0.85), (2.2, 1.3, 1.22)):  # its dark edge, its body, its lit back
        for i in range(steps + 1):
            a = math.pi / 2 + gap + (2 * math.pi - 2 * gap) * i / steps
            band = 0.72 if (i // 9) % 2 else 1.0  # twisted, as a snake's scales
            x, y = cx + r * math.cos(a) - less * 0.6 * s, cy + r * math.sin(a) - less * 0.8 * s
            shade = 1.0 - 0.22 * (math.cos(a) * 0.6 + math.sin(a) * 0.8)
            dot(d, x, y, rim * s, k * shade * (band if less else 1.0))
    for side in (-1, 1):  # the two heads, turned to each other
        a = math.pi / 2 + side * gap
        x, y = cx + r * math.cos(a), cy + r * math.sin(a)
        for rx, ry, k in ((7.2, 5.8, 0.42), (6.2, 4.8, 0.95)):
            d.ellipse((x - rx * s, y - ry * s, x + rx * s, y + ry * s), fill=tone(k))
        d.ellipse((x - 4 * s, y - 3.6 * s, x + 1 * s, y - 0.6 * s), fill=tone(1.25))
        d.ellipse((x + (side * 2.4 - 1.1) * s, y - 1.1 * s, x + (side * 2.4 + 1.1) * s, y + 1.1 * s), fill=(214, 158, 46, 255))  # a yellow eye: the žaltys
    d.line((9 * s, 14 * s, 57 * s, 40 * s), fill=tone(0.4), width=int(4.4 * s))  # the pin
    d.line((9 * s, 13.6 * s, 57 * s, 39.6 * s), fill=tone(1.1), width=int(2.4 * s))
    dot(d, 14.5 * s, 16.8 * s, 4.6 * s, 0.45)
    dot(d, 14.2 * s, 16.4 * s, 3.6 * s, 1.05)
    finish(Image.alpha_composite(shadow_of(body.getchannel("A"), 2 * s), body), "quest/wedding_brooch.png")


if __name__ == "__main__":
    brooch()
