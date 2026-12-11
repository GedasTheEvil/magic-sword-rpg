"""Paint the first version of the UI's pictures (plan party-ui, docs/ui.md): per skin the panel (the party bar's and
the screens' ground), the field (tiles, tooltips, labels), the band (the trim along the bar's top) and the spellbook
button's icon; the condition icons and the placeholder portraits, shared by every skin.

    python3 tools/textures/ui.py [--skin birch|wood-iron|all] [--only name,name]

Skins (bin/game --ui-skin NAME; a file a skin lacks comes from birch):
    birch      birch bark, linen, a red-and-white woven ornament band (the complete set)
    wood-iron  dark oak planks, an iron band with rivets, an iron-bound book (no field: birch's linen); the default

Once written, the PNGs are the source: repaint them by hand (any editor) and the game shows them without a rebuild.
Run this again only to start one over (--only bark,portraits ...); it overwrites what it writes.

    media/textures/ui/<skin>/panel.png      256 x 256, tiles both ways (PANEL_TILE canvas units a side, ui_draw.h)
    media/textures/ui/<skin>/field.png      128 x 128, tiles both ways (FIELD_TILE)
    media/textures/ui/<skin>/band.png       128 x 32, tiles along its length; its height fills the band
    media/textures/ui/<skin>/spellbook.png  64 x 64 RGBA: the button's icon
    media/textures/ui/conditions.png   64 x 64 a cell, RGBA, one row in CONDITION_NAMES' order (good: empty)
    media/textures/portraits/<class>_<sex>.png  128 x 128: a placeholder per tier 1 class and sex (plan portraits
                                       paints the real ones); a character's `portrait` id in party_default.tsv names it
"""

import math
import os
import random
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
UI = os.path.join(ROOT, "media", "textures", "ui")
PORTRAITS = os.path.join(ROOT, "media", "textures", "portraits")
FONT = os.path.join(ROOT, "media", "fonts", "DejaVuSansCondensed-Bold.ttf")

RED = (174, 28, 23)
RED_DARK = (115, 15, 13)
WHITE = (247, 242, 230)
INK = (61, 36, 18)

# conditions.tsv's colours, in CONDITION_NAMES' order (src/rules/party_tables.h).
CONDITIONS = [
    ("good", None),
    ("weak", "#c0c040"),
    ("afraid", "#c0a040"),
    ("poisoned", "#60c000"),
    ("diseased", "#a08040"),
    ("cursed", "#a040c0"),
    ("insane", "#c04080"),
    ("paralysed", "#8080c0"),
    ("unconscious", "#c08000"),
    ("dead", "#c00000"),
    ("stoned", "#808080"),
]

# The tier 1 classes (classes.tsv) and their placeholder colours.
CLASSES = {
    "warrior": (140, 51, 36),
    "hunter": (61, 112, 48),
    "seer": (54, 84, 153),
    "witch": (107, 54, 133),
    "herbalist": (128, 112, 41),
}


def periodic_noise(n, seed, power, sx=1.0, sy=1.0):
    """Tileable noise, mean 0, std 1; sx > 1 stretches the features along x."""
    rng = np.random.default_rng(seed)
    f = np.fft.fft2(rng.standard_normal((n, n)))
    fy = np.fft.fftfreq(n)[:, None] * n * sy
    fx = np.fft.fftfreq(n)[None, :] * n / sx
    r = np.sqrt(fx * fx + fy * fy)
    r[0, 0] = 1
    out = np.real(np.fft.ifft2(f / r**power))
    return (out - out.mean()) / out.std()


def skin_path(skin, name):
    return os.path.join(UI, skin, name + ".png")


def save(img, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path)
    print("wrote", os.path.relpath(path, ROOT))


def bark():
    n = 256
    base = np.array([222, 217, 204], np.float32)
    shade = periodic_noise(n, 1, 1.3, sx=4.0)[..., None] * 9 + periodic_noise(n, 2, 0.6)[..., None] * 3
    img = np.clip(base + shade, 0, 255)
    pic = Image.fromarray(img.astype(np.uint8), "RGB")
    d = ImageDraw.Draw(pic)
    rnd = random.Random(7)
    for _ in range(120):  # lenticels: short dark dashes across the bark, wrapped round the edges
        x, y = rnd.uniform(0, n), rnd.uniform(0, n)
        length, thick = rnd.uniform(4, 22), rnd.uniform(1, 2.6)
        grey = rnd.randint(70, 110)
        for ox in (-n, 0, n):
            for oy in (-n, 0, n):
                d.rectangle([x + ox, y + oy, x + ox + length, y + oy + thick], fill=(grey, grey - 6, grey - 10))
    save(pic, skin_path("birch", "panel"))


def linen():
    n = 128
    y, x = np.mgrid[0:n, 0:n].astype(np.float32)
    weave = np.sin(x * math.pi / 2) * np.sin(y * math.pi / 2)  # a thread every 2 px, over and under
    slub = periodic_noise(n, 3, 0.9, sx=6.0) * 0.5 + periodic_noise(n, 4, 0.9, sy=6.0) * 0.5
    v = weave * 5 + slub * 4
    img = np.clip(np.array([244, 239, 224], np.float32) + v[..., None], 0, 255)
    save(Image.fromarray(img.astype(np.uint8), "RGB"), skin_path("birch", "field"))


def diamond(d, cx, cy, r, fill):
    d.polygon([(cx - r, cy), (cx, cy - r), (cx + r, cy), (cx, cy + r)], fill=fill)


def ornament():
    w, h = 128, 32
    pic = Image.new("RGB", (w, h), RED)
    d = ImageDraw.Draw(pic)
    d.rectangle([0, h - 6, w, h], fill=RED_DARK)
    d.rectangle([0, 3, w, 4], fill=WHITE)
    d.rectangle([0, h - 5, w, h - 4], fill=WHITE)
    for i in range(4):  # a motif every 32 px: a white diamond, a red heart, a white eye; small crosses between
        cx, cy = 16 + i * 32, h / 2
        diamond(d, cx, cy, 9, WHITE)
        diamond(d, cx, cy, 5, RED)
        diamond(d, cx, cy, 2, WHITE)
        bx = cx + 16
        for dx, dy in ((0, 0), (-3, 0), (3, 0), (0, -3), (0, 3)):
            diamond(d, bx + dx, cy + dy, 1.5, WHITE)
    save(pic, skin_path("birch", "band"))


def spellbook():
    s = 64
    pic = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    d.rectangle([14, 8, 52, 56], fill=WHITE)  # the pages' edge
    d.rectangle([12, 6, 48, 56], fill=RED, outline=RED_DARK, width=2)
    d.rectangle([12, 6, 17, 56], fill=(92, 59, 33))  # the spine
    diamond(d, 32, 31, 10, WHITE)
    diamond(d, 32, 31, 5, RED)
    save(pic, skin_path("birch", "spellbook"))


def conditions():
    s = 64
    pic = Image.new("RGBA", (s * len(CONDITIONS), s), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    font = ImageFont.truetype(FONT, 34)
    for i, (name, colour) in enumerate(CONDITIONS):
        if colour is None:
            continue
        x = i * s
        d.ellipse([x + 3, 3, x + s - 4, s - 4], fill=WHITE)
        d.ellipse([x + 8, 8, x + s - 9, s - 9], fill=colour)
        d.text((x + s / 2, s / 2), name[0].upper(), font=font, fill=WHITE, anchor="mm")
    save(pic, os.path.join(UI, "conditions.png"))


def portrait(cls, colour, sex):
    s = 128
    top = np.array([244, 239, 224], np.float32)
    bottom = top * 0.7 + np.array(colour, np.float32) * 0.3
    t = np.linspace(0, 1, s, dtype=np.float32)[:, None, None]
    img = Image.fromarray((top * (1 - t) + bottom * t).repeat(s, axis=1).astype(np.uint8), "RGB")
    d = ImageDraw.Draw(img)
    dark = tuple(int(c * 0.65) for c in colour)
    cx = s / 2
    if sex == "female":  # long hair behind the head and down to the shoulders
        d.ellipse([cx - 32, s * 0.12, cx + 32, s * 0.62], fill=dark)
        d.rectangle([cx - 32, s * 0.38, cx + 32, s * 0.74], fill=dark)
    d.ellipse([cx - 54, s * 0.66, cx + 54, s * 1.3], fill=colour)  # shoulders
    d.rectangle([cx - 10, s * 0.52, cx + 10, s * 0.72], fill=colour)  # neck
    d.ellipse([cx - 22, s * 0.17, cx + 22, s * 0.6], fill=colour)  # head
    save(img, os.path.join(PORTRAITS, f"{cls}_{sex}.png"))


def portraits():
    for cls, colour in CLASSES.items():
        for sex in ("male", "female"):
            portrait(cls, colour, sex)


# ---------------------------------------------------------------- wood-iron: dark oak and iron

OAK = np.array([66, 42, 24], np.float32)
IRON = np.array([78, 80, 84], np.float32)


def oak_planks():
    n = 256
    grain = periodic_noise(n, 11, 1.1, sx=12.0) * 10 + periodic_noise(n, 12, 0.7, sx=5.0) * 4
    rings = np.sin(np.linspace(0, 2 * math.pi * 9, n, dtype=np.float32)[:, None] + periodic_noise(n, 13, 1.4, sx=8.0) * 2)
    v = grain + rings * 5
    img = OAK + v[..., None] * np.array([1.0, 0.75, 0.5], np.float32)
    plank = 64
    shade = np.ones((n, 1), np.float32)
    for k in range(n // plank):  # each plank a little lighter or darker, a dark seam between them
        shade[k * plank : (k + 1) * plank] = 1.0 + (k * 37 % 7 - 3) * 0.04
    img = img * shade[..., None]
    for k in range(n // plank):
        img[k * plank : k * plank + 2] *= 0.35
        img[k * plank + 2] *= 1.25  # the next plank's lit edge
    pic = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB")
    save(pic, skin_path("wood-iron", "panel"))


def iron_band():
    w, h = 128, 32
    y = np.linspace(0, 1, h, dtype=np.float32)[:, None]
    bevel = np.where(y < 0.15, 1.35, np.where(y > 0.85, 0.6, 1.0 - (y - 0.5) * 0.25))
    pits = np.zeros((h, w), np.float32)
    pits[:, :] = periodic_noise(128, 21, 0.5)[:h, :w] * 6
    img = IRON[None, None, :] * bevel[..., None] + pits[..., None]
    rust = np.clip(periodic_noise(128, 22, 1.2)[:h, :w] - 1.2, 0, None)[..., None] * np.array([40, 10, -10], np.float32)
    img = img + rust
    pic = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB")
    d = ImageDraw.Draw(pic)
    for i in range(4):  # a rivet every 32 px: a dark rim, the head, a highlight up left
        cx, cy = 16 + i * 32, h / 2
        d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=(34, 34, 36))
        d.ellipse([cx - 6, cy - 6, cx + 5, cy + 5], fill=(112, 114, 118))
        d.ellipse([cx - 4, cy - 4, cx - 1, cy - 1], fill=(176, 178, 182))
    save(pic, skin_path("wood-iron", "band"))


def iron_spellbook():
    s = 64
    pic = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(pic)
    d.rectangle([14, 8, 52, 56], fill=(226, 214, 186))  # the pages' edge
    d.rectangle([12, 6, 48, 56], fill=(92, 50, 28), outline=(40, 22, 12), width=2)  # leather
    d.rectangle([12, 6, 17, 56], fill=(60, 32, 18))  # the spine
    iron, dark = (120, 122, 128), (44, 44, 48)
    for x0, y0, sx, sy in ((48, 6, -1, 1), (48, 56, -1, -1), (17, 6, 1, 1), (17, 56, 1, -1)):  # corner fittings
        d.polygon([(x0, y0), (x0 + 10 * sx, y0), (x0, y0 + 10 * sy)], fill=iron, outline=dark)
    d.rectangle([24, 24, 42, 38], fill=iron, outline=dark, width=2)  # the clasp plate
    d.ellipse([30, 28, 36, 34], fill=dark)
    save(pic, skin_path("wood-iron", "spellbook"))


SKINS = {
    "birch": {"panel": bark, "field": linen, "band": ornament, "spellbook": spellbook},
    "wood-iron": {"panel": oak_planks, "band": iron_band, "spellbook": iron_spellbook},
}
SHARED = {"conditions": conditions, "portraits": portraits}


def main(argv):
    skin = argv[argv.index("--skin") + 1] if "--skin" in argv else "all"
    only = argv[argv.index("--only") + 1].split(",") if "--only" in argv else None
    for name in SKINS if skin == "all" else [skin]:
        for part, paint in SKINS[name].items():
            if only is None or part in only:
                paint()
    if skin == "all":
        for part, paint in SHARED.items():
            if only is None or part in only:
                paint()


if __name__ == "__main__":
    main(sys.argv[1:])
