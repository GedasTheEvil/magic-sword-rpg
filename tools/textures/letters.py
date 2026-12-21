"""Paint the readable letters' and books' inventory pictures (plans invitation-letter, letters-runes): a folded
parchment, its seal; a prayer book.

    python3 tools/textures/letters.py

    media/textures/inventory/quest/invitation_letter.png   64 x 128 RGBA (1 x 2 grid cells): the duke's letter of
                                                            invitation, folded parchment under a red wax seal with
                                                            the duke's sign, a mounted rider (our own drawing)
    media/textures/inventory/quest/order_letter.png        64 x 128 RGBA (1 x 2): a commander's letter in Germanic
                                                            (plan letters-runes), under a black seal with a cross
    media/textures/inventory/quest/prayer_book.png         128 x 128 RGBA (2 x 2): a small Latin prayer book, dark
                                                            leather, a gilt cross, a brass clasp

Once written the PNGs are the source: repaint them by hand and the game shows them without a rebuild; run this again
only to start one over (it overwrites what it writes).
"""

import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "media", "textures", "inventory", "quest")

SS = 4  # supersampling: drawn at 4 times the size, then scaled down
W, H = 64, 128
PARCHMENT = (226, 205, 160)
PARCHMENT_DARK = (178, 150, 102)
INK = (60, 40, 24)
WAX = (160, 28, 24)
WAX_DARK = (96, 14, 12)
WAX_LIGHT = (214, 82, 64)


def letter(name="invitation_letter", wax=(WAX, WAX_DARK, WAX_LIGHT), seal=None):
    w, h = W * SS, H * SS
    pic = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    s = SS
    # The folded sheet: a tall rectangle, its folds as darker bands, a shadow under it.
    x0, y0, x1, y1 = 8 * s, 6 * s, 56 * s, 122 * s
    shadow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rectangle((x0 + 3 * s, y0 + 3 * s, x1 + 3 * s, y1 + 3 * s), fill=(0, 0, 0, 110))
    pic = Image.alpha_composite(pic, shadow.filter(ImageFilter.GaussianBlur(3 * s)))
    d = ImageDraw.Draw(pic)
    d.rectangle((x0, y0, x1, y1), fill=PARCHMENT, outline=PARCHMENT_DARK, width=2 * s)
    rng = random.Random(7)
    for _ in range(900):  # the parchment's grain
        x, y = rng.randrange(x0, x1), rng.randrange(y0, y1)
        t = rng.uniform(-18, 10)
        c = tuple(max(0, min(255, int(v + t))) for v in PARCHMENT)
        d.ellipse((x, y, x + s, y + s), fill=c)
    third = (y1 - y0) / 3
    for k in (1, 2):  # the folds: a shaded line, a lit one under it
        y = int(y0 + k * third)
        d.line((x0, y, x1, y), fill=PARCHMENT_DARK, width=2 * s)
        d.line((x0, y + 2 * s, x1, y + 2 * s), fill=(240, 226, 190), width=s)
    for k in range(5):  # a few lines of writing showing on the top fold
        y = int(y0 + 8 * s + k * 6 * s)
        d.line((x0 + 6 * s, y, x1 - 6 * s - rng.randrange(0, 14) * s, y), fill=INK + (150,), width=s)
    WAX, WAX_DARK, WAX_LIGHT = wax  # noqa: N806  (the seal's colours)
    # The seal: a wax disc on the middle fold, a ribbon under it.
    cx, cy, r = (x0 + x1) // 2, int(y0 + 1.5 * third), 15 * s
    d.polygon([(cx - 6 * s, cy), (cx - 12 * s, cy + 30 * s), (cx - 4 * s, cy + 25 * s), (cx, cy)], fill=WAX_DARK)
    d.polygon([(cx + 6 * s, cy), (cx + 12 * s, cy + 30 * s), (cx + 4 * s, cy + 25 * s), (cx, cy)], fill=WAX_DARK)
    blob = []
    for a in range(18):  # the wax's uneven edge
        rr = r + rng.uniform(-1.5, 1.5) * s
        blob.append((cx + rr * math.cos(a / 18 * math.tau), cy + rr * math.sin(a / 18 * math.tau)))
    d.polygon(blob, fill=WAX, outline=WAX_DARK)
    d.ellipse((cx - r + 4 * s, cy - r + 4 * s, cx + r - 4 * s, cy + r - 4 * s), outline=WAX_DARK, width=s)
    u = s * 0.9
    if seal is not None:
        seal(d, cx, cy, u, WAX_LIGHT)
        return finish(pic, name)
    # The duke's sign pressed in: a rider on a horse, raised sword (sketched in the darker wax).
    horse = [(-8, 2), (-6, -1), (4, -1), (7, -4), (9, -3), (7, 0), (6, 2), (6, 7), (4, 7), (4, 3), (-4, 3), (-4, 7),
             (-6, 7), (-6, 3)]
    d.polygon([(cx + x * u, cy + y * u) for x, y in horse], fill=WAX_DARK)
    d.ellipse((cx - 2 * u, cy - 7 * u, cx + 1 * u, cy - 4 * u), fill=WAX_DARK)  # the rider's head
    d.line((cx - 1 * u, cy - 4 * u, cx - 1 * u, cy - 1 * u), fill=WAX_DARK, width=int(2 * u))
    d.line((cx, cy - 4 * u, cx + 4 * u, cy - 10 * u), fill=WAX_DARK, width=int(u))  # the sword
    d.arc((cx - r + 2 * s, cy - r + 2 * s, cx + r - 2 * s, cy + r - 2 * s), 200, 300, fill=WAX_LIGHT, width=s)
    return finish(pic, name)


def finish(pic, name):
    w, h = pic.size
    out = pic.resize((w // SS, h // SS), Image.LANCZOS)
    path = os.path.join(OUT, name + ".png")
    os.makedirs(OUT, exist_ok=True)
    out.save(path)
    print("wrote", os.path.relpath(path, ROOT))


def cross_seal(d, cx, cy, u, colour):
    """A plain cross pressed in the wax (plan letters-runes: the Order's commander)."""
    d.line((cx, cy - 8 * u, cx, cy + 8 * u), fill=colour, width=int(3 * u))
    d.line((cx - 7 * u, cy - 2 * u, cx + 7 * u, cy - 2 * u), fill=colour, width=int(3 * u))


def prayer_book():
    s = SS
    n = 128 * s
    pic = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    shadow = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    x0, y0, x1, y1 = 26 * s, 14 * s, 102 * s, 114 * s
    ImageDraw.Draw(shadow).rectangle((x0 + 4 * s, y0 + 4 * s, x1 + 4 * s, y1 + 4 * s), fill=(0, 0, 0, 120))
    pic = Image.alpha_composite(pic, shadow.filter(ImageFilter.GaussianBlur(3 * s)))
    d = ImageDraw.Draw(pic)
    d.rectangle((x0 + 6 * s, y0 + 3 * s, x1 + 2 * s, y1 - 3 * s), fill=(236, 226, 200))  # the pages' edge
    leather, dark, gilt = (92, 46, 30), (52, 24, 14), (212, 176, 88)
    d.rounded_rectangle((x0, y0, x1 - 4 * s, y1), 4 * s, fill=leather, outline=dark, width=2 * s)
    d.rectangle((x0, y0, x0 + 9 * s, y1), fill=dark)  # the spine
    for y in (y0 + 14 * s, y1 - 16 * s):  # the spine's bands
        d.rectangle((x0, y, x0 + 9 * s, y + 3 * s), fill=gilt)
    d.rectangle((x0 + 16 * s, y0 + 8 * s, x1 - 12 * s, y1 - 8 * s), outline=gilt, width=s)  # a gilt frame
    cx, cy = (x0 + x1) // 2 + 2 * s, (y0 + y1) // 2 - 6 * s
    d.rectangle((cx - 3 * s, cy - 24 * s, cx + 3 * s, cy + 28 * s), fill=gilt)  # the cross
    d.rectangle((cx - 16 * s, cy - 12 * s, cx + 16 * s, cy - 6 * s), fill=gilt)
    d.rectangle((x1 - 8 * s, cy + 6 * s, x1 + 4 * s, cy + 16 * s), fill=(176, 140, 60), outline=dark, width=s)  # clasp
    finish(pic, "prayer_book")


if __name__ == "__main__":
    letter()
    letter("order_letter", ((40, 36, 34), (14, 12, 12), (96, 90, 86)), cross_seal)
    prayer_book()
