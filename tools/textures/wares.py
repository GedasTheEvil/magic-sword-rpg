"""Paint the trade goods' inventory pictures (plan slavic-shops): a cake of beeswax and a crock of honey.

    python3 tools/textures/wares.py

    media/textures/inventory/misc/beeswax.png   128 x 64 RGBA (2 x 1 grid cells)
    media/textures/inventory/misc/honey.png     128 x 128 RGBA (2 x 2 grid cells)

Once written a PNG is the source: repaint it by hand and the game shows it without a rebuild; run this again only to
start it over (it overwrites them).
"""

import os
import random

from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "media", "textures", "inventory", "misc", "%s.png")
SS = 4  # supersampling


def box(*v):
    return [c * SS for c in v]


def shaded(size, mask_of, colour, rng, grain):
    """A round body lit from the upper left, its surface mottled."""
    w, h = size[0] * SS, size[1] * SS
    mask = Image.new("L", (w, h), 0)
    mask_of(ImageDraw.Draw(mask))
    l, t, r, b = mask.getbbox()
    pic = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    px, inside = pic.load(), mask.load()
    for y in range(t, b):
        for x in range(l, r):
            if not inside[x, y]:
                continue
            u, v = (x - l) / (r - l), (y - t) / (b - t)
            light = 1.25 - 0.75 * ((u - 0.32) ** 2 + 0.6 * (v - 0.3) ** 2) * 2.2 + rng.uniform(-grain, grain)
            px[x, y] = tuple(int(max(0, min(255, c * light))) for c in colour) + (255,)
    return pic


def over(pic, layer):
    pic.alpha_composite(layer)


def beeswax(rng):
    size = (128, 64)
    wax = (222, 170, 58)
    pic = Image.new("RGBA", (size[0] * SS, size[1] * SS), (0, 0, 0, 0))

    def side(d):
        d.ellipse(box(8, 22, 120, 60), fill=255)
        d.rectangle(box(8, 24, 120, 41), fill=255)

    over(pic, shaded(size, side, (184, 128, 40), rng, 0.13))
    over(pic, shaded(size, lambda d: d.ellipse(box(8, 6, 120, 42), fill=255), wax, rng, 0.11))
    d = ImageDraw.Draw(pic)
    d.ellipse(box(8, 6, 120, 42), outline=(150, 100, 30, 255), width=SS)
    d.ellipse(box(38, 15, 90, 31), outline=(196, 142, 44, 255), width=SS)  # where it sank as it cooled
    d.arc(box(16, 10, 108, 36), 180, 250, fill=(250, 214, 120, 255), width=2 * SS)
    return pic.filter(ImageFilter.GaussianBlur(SS)).resize(size, Image.LANCZOS)


def honey(rng):
    size = (128, 128)
    clay = (150, 86, 52)
    pic = Image.new("RGBA", (size[0] * SS, size[1] * SS), (0, 0, 0, 0))

    def body(d):
        d.ellipse(box(18, 36, 110, 122), fill=255)
        d.rectangle(box(40, 28, 88, 50), fill=255)

    over(pic, shaded(size, body, clay, rng, 0.07))
    over(pic, shaded(size, lambda d: d.ellipse(box(28, 10, 100, 40), fill=255), (214, 200, 166), rng, 0.06))  # the cloth
    d = ImageDraw.Draw(pic)
    d.line(box(36, 33, 92, 33), fill=(92, 62, 34, 255), width=4 * SS)  # tied with cord
    d.line(box(84, 34, 92, 48), fill=(92, 62, 34, 255), width=2 * SS)
    d.chord(box(36, 22, 92, 54), 20, 160, fill=(232, 164, 28, 255))  # honey run over the rim and down
    for x0, y1 in ((48, 62), (62, 78), (73, 56)):
        d.line(box(x0, 38, x0, y1), fill=(232, 164, 28, 255), width=6 * SS)
        d.ellipse(box(x0 - 4, y1 - 4, x0 + 4, y1 + 4), fill=(232, 164, 28, 255))
        d.line(box(x0 - 1, 40, x0 - 1, y1 - 3), fill=(255, 214, 110, 255), width=SS)
    d.arc(box(26, 46, 102, 114), 130, 205, fill=(206, 140, 100, 255), width=3 * SS)
    return pic.filter(ImageFilter.SMOOTH).resize(size, Image.LANCZOS)


def main():
    for name, paint in (("beeswax", beeswax), ("honey", honey)):
        out = OUT % name
        paint(random.Random(7)).save(out)
        print("wrote %s" % os.path.relpath(out, ROOT))


if __name__ == "__main__":
    main()
