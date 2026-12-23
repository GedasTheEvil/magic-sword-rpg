"""Paint the furs' inventory pictures (plans kernave-districts, slavic-shops): a winter pelt laid flat, hair by hair.

    python3 tools/textures/fur.py [sable_fur|fox_fur]...

    media/textures/inventory/misc/sable_fur.png   128 x 192 RGBA (2 x 3 grid cells)
    media/textures/inventory/misc/fox_fur.png     the same, red with a white-tipped tail

Once written the PNG is the source: repaint it by hand and the game shows it without a rebuild; run this again only to
start it over (it overwrites it: all of them, or the ones named).
"""

import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "media", "textures", "inventory", "misc", "%s.png")
# Per fur: the skin under the hair, the hair's colour, the colour of the tail's last part (None: the hair's).
FURS = {
    "sable_fur": ((38, 26, 20), (92, 68, 54), None),
    "fox_fur": ((110, 48, 18), (188, 92, 36), (236, 226, 208)),
}
SS = 4  # supersampling
W, H = 128 * SS, 192 * SS

# The pelt's half outline (x from the spine, y down), in the picture's 128 x 192: the head, a fore leg, the flank, a
# hind leg, the root of the tail; the tail is drawn apart.
HALF = [(0, 8), (5, 9), (9, 14), (12, 11), (15, 14), (13, 21), (12, 28), (18, 34), (33, 36), (46, 32), (50, 37),
        (44, 45), (30, 52), (28, 66), (31, 84), (31, 100), (30, 112), (40, 122), (50, 134), (46, 140), (34, 136),
        (20, 130), (8, 131), (0, 132)]
TAIL = [(0, 126), (7, 130), (10, 146), (9, 164), (4, 178), (0, 184)]


def outline(half):
    cx = W / 2
    pts = [(cx + x * SS, y * SS) for x, y in half]
    return pts + [(2 * cx - x, y) for x, y in reversed(pts)]


def paint(name):
    skin, hair, tip = FURS[name]
    rng = random.Random(7)
    mask = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(mask)
    d.polygon(outline(HALF), fill=255)
    d.polygon(outline(TAIL), fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(3 * SS)).point(lambda v: 255 if v > 110 else 0)
    # How deep inside the pelt a hair starts: the middle of the back is darker, the flanks catch the light.
    deep = mask.filter(ImageFilter.GaussianBlur(7 * SS)).load()
    inside = mask.load()
    pic = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    pic.paste(skin + (255,), mask=mask)
    d = ImageDraw.Draw(pic)
    hairs = []
    while len(hairs) < 26000:
        x, y = rng.uniform(0, W - 1), rng.uniform(0, H - 1)
        if inside[int(x), int(y)]:
            hairs.append((y, x))
    hairs.sort(reverse=True)  # from the tail up: a hair lies over those behind it
    for y, x in hairs:
        side = (x - W / 2) / (W / 2)
        lean = side * 0.9 + rng.gauss(0, 0.22)  # the hair runs back and outwards
        length = rng.uniform(5, 10) * SS * (0.7 if y < 34 * SS else 1.0)
        spine = math.exp(-((side / 0.13) ** 2))
        light = 0.55 + 0.75 * (1 - deep[int(x), int(y)] / 255) - 0.3 * spine + rng.gauss(0, 0.2)
        light += 0.45 * math.exp(-(((side + 0.2) / 0.09) ** 2))  # the sheen along the left of the back
        light = max(0.25, min(1.7, light))
        base = tip if tip and y > 164 * SS else hair
        colour = tuple(int(min(255, c * light)) for c in base) + (255,)
        d.line([(x, y), (x + math.sin(lean) * length, y + math.cos(lean) * length)], fill=colour, width=SS // 2 + 1)
    for s in (-1, 1):  # the ears' pale edge
        d.arc([W / 2 + (s * 12 - 4) * SS, 11 * SS, W / 2 + (s * 12 + 4) * SS, 20 * SS], 180, 360,
              fill=(168, 134, 96, 255), width=SS)
    pic = pic.resize((W // SS, H // SS), Image.LANCZOS)
    out = OUT % name
    os.makedirs(os.path.dirname(out), exist_ok=True)
    pic.save(out)
    print("wrote %s" % os.path.relpath(out, ROOT))


def main():
    for name in sys.argv[1:] or FURS:
        paint(name)


if __name__ == "__main__":
    main()
