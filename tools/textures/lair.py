"""Paint the inventory pictures of the bandits' lair (plan bandit-lair): Rimtautas' chest, corded and sealed, and the captain's note.

    python3 tools/item_pictures.py --force sealed_chest    (the bare chest first, from its model; needs bin/model-viewer)
    python3 tools/textures/lair.py [chest] [note]          (default both; chest paints the cord and the seal onto that picture)

    media/textures/inventory/quest/sealed_chest.png    the size item_pictures.py gave it
    media/textures/inventory/quest/captain_note.png    64 x 64 RGBA (1 x 1 grid cell): a torn strip of birch bark, scratched

Once written the PNGs are the source: repaint them by hand and the game shows them without a rebuild; run this again only to
start one over (it overwrites them). Helpers: tools/textures/gifts.py.
"""

import os
import random
import sys

from PIL import Image, ImageDraw

from gifts import OUT, SS, finish, shadow_of

CHEST = os.path.join(OUT, "quest", "sealed_chest.png")


def chest():
    pic = Image.open(CHEST).convert("RGBA")
    pic = pic.resize((pic.width * SS, pic.height * SS), Image.LANCZOS)
    x0, y0, x1, y1 = pic.getchannel("A").getbbox()
    s, cx, cy = SS, (x0 + x1) // 2, (y0 + y1) // 2
    over = Image.new("RGBA", pic.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(over)
    for a, b in (((cx, y0 - s), (cx, y1 + s)), ((x0 - s, cy), (x1 + s, cy))):  # the cord both ways round
        d.line((*a, *b), fill=(92, 72, 44, 255), width=5 * s)
        d.line((*a, *b), fill=(188, 162, 114, 255), width=3 * s)
    r = 8 * s
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(66, 68, 74, 255))  # the lead seal, a pair of scales on it
    d.ellipse((cx - r + s, cy - r + s, cx + r - 2 * s, cy + r - 2 * s), fill=(138, 142, 150, 255))
    ink = (62, 64, 70, 255)
    d.line((cx, cy - 5 * s, cx, cy + 4 * s), fill=ink, width=s)
    d.line((cx - 4 * s, cy - 3 * s, cx + 4 * s, cy - 3 * s), fill=ink, width=s)
    for x in (cx - 4 * s, cx + 4 * s):
        d.arc((x - 2 * s, cy - 2 * s, x + 2 * s, cy + 2 * s), 0, 180, fill=ink, width=s)
    over.putalpha(Image.composite(over.getchannel("A"), Image.new("L", pic.size, 0), pic.getchannel("A").point(lambda v: 255 if v > 90 else 0)))
    finish(Image.alpha_composite(pic, over), "quest/sealed_chest.png")


def note():
    n, s, rng = 64 * SS, SS, random.Random(23)
    body = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    top = [(x * s, (15 + 0.10 * x + rng.uniform(-1.3, 1.3)) * s) for x in range(5, 60, 5)]
    foot = [(x * s, (42 + 0.10 * x + rng.uniform(-1.6, 1.6)) * s) for x in range(58, 4, -5)]
    d.polygon(top + foot, fill=(214, 172, 122))
    inside = body.getchannel("A")
    d = ImageDraw.Draw(body)
    for _ in range(60):  # the bark's grain, along it
        x, y, w = rng.uniform(5, 50) * s, rng.uniform(15, 48) * s, rng.uniform(3, 12) * s
        d.line((x, y, x + w, y + 0.1 * w), fill=(186, 142, 94), width=s // 2)
    for row in range(5):  # scratched letters, straight strokes alone
        x = 10.0
        while x < (53 if row < 4 else 34):
            y = 20 + 5 * row + 0.1 * x
            d.line((x * s, y * s, (x + rng.uniform(-0.8, 0.8)) * s, (y + 3) * s), fill=(74, 44, 26), width=int(0.8 * s))
            if rng.random() < 0.6:
                d.line((x * s, (y + rng.uniform(0, 2)) * s, (x + 1.8) * s, (y + rng.uniform(0, 3)) * s), fill=(74, 44, 26), width=int(0.8 * s))
            x += 2.4 if rng.random() < 0.8 else 4.4
    body.putalpha(inside)
    finish(Image.alpha_composite(shadow_of(inside, 2 * s), body), "quest/captain_note.png")


if __name__ == "__main__":
    for name in sys.argv[1:] or ("chest", "note"):
        {"chest": chest, "note": note}[name]()
