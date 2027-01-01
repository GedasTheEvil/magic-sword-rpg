"""Paint the errand's gifts' inventory pictures (plan errand-gifts): the piece of amber, the bajoras' clay pot, empty and
with embers.

    python3 tools/textures/gifts.py

    media/textures/inventory/misc/amber_gift.png    64 x 64 RGBA (1 x 1 grid cell)
    media/textures/inventory/quest/clay_pot.png     128 x 128 RGBA (2 x 2): black clay, a lid, a rope handle
    media/textures/inventory/quest/fire_pot.png     128 x 128 RGBA (2 x 2): the same pot open, embers glowing in it

Once written the PNGs are the source: repaint them by hand and the game shows them without a rebuild; run this again only
to start one over (it overwrites what it writes).
"""

import math
import os
import random

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "media", "textures", "inventory")
SS = 4  # supersampling


def finish(pic, path):
    pic.resize((pic.width // SS, pic.height // SS), Image.LANCZOS).save(os.path.join(OUT, path))
    print("wrote", path)


def shadow_of(mask, by):
    dark = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    dark.paste((0, 0, 0, 130), mask=ImageChops.offset(mask, by, by))
    return dark.filter(ImageFilter.GaussianBlur(by))


def amber():
    n, rng = 64 * SS, random.Random(4)
    half = [(0.0, 24), (0.7, 22), (1.4, 25), (2.1, 20), (2.9, 24), (3.6, 21), (4.3, 23), (5.0, 19), (5.7, 23)]
    mask = Image.new("L", (n, n), 0)
    ImageDraw.Draw(mask).polygon(
        [(n / 2 + r * SS * math.cos(a) * 1.05, n / 2 + r * SS * math.sin(a) * 0.9) for a, r in half], fill=255
    )
    mask = mask.filter(ImageFilter.GaussianBlur(4 * SS)).point(lambda v: 255 if v > 120 else 0)
    deep = mask.filter(ImageFilter.GaussianBlur(5 * SS)).load()
    body = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    px, inside = body.load(), mask.load()
    for y in range(n):
        for x in range(n):
            if not inside[x, y]:
                continue
            # Light from the upper left goes through the piece and gathers at the lower right.
            glow = max(0.0, min(1.0, 0.35 + ((x + y) / n - 1) * 0.9))
            edge = 1 - max(0.0, (deep[x, y] - 110) / 145)
            veil = 0.08 * math.sin(x / n * 23 + math.sin(y / n * 9) * 3)
            k = 0.62 + 0.55 * glow - 0.42 * edge + veil
            px[x, y] = tuple(max(0, min(255, int(v * k))) for v in (246, 152, 34)) + (255,)
    d = ImageDraw.Draw(body)
    for _ in range(14):  # bubbles
        x, y, r = rng.randrange(20 * SS, 44 * SS), rng.randrange(22 * SS, 42 * SS), rng.uniform(0.5, 1.3) * SS
        d.ellipse((x - r, y - r, x + r, y + r), outline=(255, 214, 120, 190), width=SS // 2)
    cx, cy = 36 * SS, 35 * SS  # the gnat
    ink = (58, 26, 8, 255)
    d.ellipse((cx - 3 * SS, cy - SS, cx + 3 * SS, cy + SS), fill=ink)
    for k in (-1, 0, 1):
        d.line((cx + k * SS, cy, cx + k * 3 * SS, cy + 4 * SS), fill=ink, width=SS // 2)
    d.line((cx, cy, cx - 4 * SS, cy - 4 * SS), fill=ink, width=SS // 2)
    d.line((cx + SS, cy, cx + 3 * SS, cy - 4 * SS), fill=ink, width=SS // 2)
    shine = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    ImageDraw.Draw(shine).ellipse((18 * SS, 16 * SS, 32 * SS, 23 * SS), fill=(255, 246, 214, 210))
    body = Image.alpha_composite(body, shine.filter(ImageFilter.GaussianBlur(1.6 * SS)))
    finish(Image.alpha_composite(shadow_of(mask, 2 * SS), body), "misc/amber_gift.png")


def half_width(y):
    """The pot's half width at y (picture pixels): the neck, the belly, the foot."""
    if y < 48:
        return 27
    t = (y - 48) / 68
    return 27 + 22 * math.sin(math.pi * min(1.0, t * 0.98)) ** 0.8 - 5 * t


def pot(name, lit):
    n, rng = 128 * SS, random.Random(9)
    mask = Image.new("L", (n, n), 0)
    m = ImageDraw.Draw(mask)
    cx = n // 2
    for y in range(40 * SS, 116 * SS):
        w = half_width(y / SS) * SS
        m.line((cx - w, y, cx + w, y), fill=255)
    m.ellipse((cx - 30 * SS, 33 * SS, cx + 30 * SS, 47 * SS), fill=255)
    pic = shadow_of(mask, 3 * SS)
    d = ImageDraw.Draw(pic)
    d.arc((cx - 32 * SS, 4 * SS, cx + 32 * SS, 88 * SS), 188, 352, fill=(92, 72, 44), width=4 * SS)  # the rope
    for a in range(190, 351, 6):
        x, y = cx + 30 * SS * math.cos(math.radians(a)), 46 * SS + 40 * SS * math.sin(math.radians(a))
        d.line((x - 2 * SS, y - 2 * SS, x + SS, y + 2 * SS), fill=(158, 130, 86), width=SS)
    clay = (92, 80, 72)
    for y in range(40 * SS, 116 * SS):
        w = half_width(y / SS) * SS
        for x in range(int(cx - w), int(cx + w) + 1, 2):
            t = (x - cx) / w
            k = 0.5 + 0.75 * math.exp(-(((t + 0.38) / 0.42) ** 2)) - 0.25 * t * t + 0.03 * math.sin(y / SS * 1.9)
            d.line((x, y, x + 1, y), fill=tuple(max(0, min(255, int(v * k))) for v in clay))
    for row in range(2):  # the pattern pressed in with a cord
        for k in range(-6, 7):
            y = (62 + row * 7) * SS
            t = k / 7.6
            x = cx + half_width(y / SS) * SS * math.sin(t * math.pi / 2)
            d.line((x - 2 * SS, y - 2 * SS, x + 2 * SS, y + 2 * SS), fill=(38, 32, 28), width=SS + SS // 2)
    rim = (cx - 30 * SS, 33 * SS, cx + 30 * SS, 47 * SS)
    d.ellipse(rim, fill=(112, 98, 88), outline=(48, 40, 36), width=SS)
    if not lit:
        d.ellipse((cx - 28 * SS, 28 * SS, cx + 28 * SS, 43 * SS), fill=(84, 73, 66), outline=(44, 37, 33), width=SS)
        d.ellipse((cx - 20 * SS, 29 * SS, cx + 6 * SS, 36 * SS), fill=(112, 99, 90))
        d.ellipse((cx - 7 * SS, 21 * SS, cx + 7 * SS, 33 * SS), fill=(98, 85, 77), outline=(44, 37, 33), width=SS)
        return finish(pic, f"quest/{name}.png")
    inner = (cx - 26 * SS, 35 * SS, cx + 26 * SS, 46 * SS)
    d.ellipse(inner, fill=(60, 18, 8))
    hole = Image.new("L", (n, n), 0)
    ImageDraw.Draw(hole).ellipse(inner, fill=255)
    coals = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    c = ImageDraw.Draw(coals)
    for _ in range(60):
        x, y, r = rng.randrange(cx - 25 * SS, cx + 25 * SS), rng.randrange(35 * SS, 46 * SS), rng.uniform(2, 4) * SS
        hot = rng.random()
        c.ellipse((x - r, y - r * 0.6, x + r, y + r * 0.6), fill=(255, int(70 + 130 * hot), int(16 + 50 * hot), 255))
        c.arc((x - r, y - r * 0.6, x + r, y + r * 0.6), 180, 340, fill=(92, 60, 48, 255), width=SS)
    pic.paste(coals, mask=ImageChops.multiply(hole, coals.getchannel("A")))
    glow = Image.new("RGBA", (n, n), (255, 120, 30, 0))
    halo = Image.new("L", (n, n), 0)
    ImageDraw.Draw(halo).ellipse((cx - 30 * SS, 14 * SS, cx + 30 * SS, 46 * SS), fill=120)
    glow.putalpha(halo.filter(ImageFilter.GaussianBlur(7 * SS)))
    return finish(Image.alpha_composite(pic, glow), f"quest/{name}.png")


if __name__ == "__main__":
    amber()
    pot("clay_pot", False)
    pot("fire_pot", True)
