"""Paint the first version of the UI's pictures (plan party-ui, docs/ui.md): per skin the panel (the party bar's and
the screens' ground), the field (tiles, tooltips, labels), the band (the trim along the bar's top) and the spellbook
button's icon; the condition icons, shared by every skin. The portraits: tools/portraits.py (plan portraits).

    python3 tools/textures/ui.py [--skin birch|wood-iron|all] [--only name,name]

Skins (bin/game --ui-skin NAME; a file a skin lacks comes from birch):
    birch      birch bark, linen, a red-and-white woven ornament band (the complete set)
    wood-iron  dark oak planks, dark stained wood fields, the inventory grid of granite setts, an iron band with
               rivets, an iron-bound book; the default (plan dark-character-screen)

Once written, the PNGs are the source: repaint them by hand (any editor) and the game shows them without a rebuild.
Run this again only to start one over (--only bark,conditions ...); it overwrites what it writes.

    media/textures/ui/<skin>/panel.png      256 x 256, tiles both ways (PANEL_TILE canvas units a side, ui_draw.h)
    media/textures/ui/<skin>/field.png      128 x 128, tiles both ways (FIELD_TILE)
    media/textures/ui/<skin>/grid.png       896 x 576 (64 px a cell), drawn once over the inventory grid; a skin
                                            without it (birch) draws its field with lines
    media/textures/ui/<skin>/stone.png      128 x 128, tiles both ways (STONE_TILE): a button's granite block; a skin
                                            without it (birch) draws its tiles on the field
    media/textures/ui/<skin>/stone-red.png  the same, red granite: the primary button (TileStyle::Red)
    media/textures/ui/<skin>/band.png       128 x 32, tiles along its length; its height fills the band
    media/textures/ui/<skin>/spellbook.png  64 x 64 RGBA: the button's icon
    media/textures/ui/<skin>/chest.png      1040 x 736: an open chest's inside (plan chest-screen), 64 px a cell of the grid
                                            on its floor (src/rules/chest_screen.h)
    media/textures/ui/conditions.png   64 x 64 a cell, RGBA, one row in CONDITION_NAMES' order (good: empty)
"""

import math
import os
import random
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
UI = os.path.join(ROOT, "media", "textures", "ui")
FONT = os.path.join(ROOT, "media", "fonts", "DejaVuSansCondensed-Bold.ttf")

RED = (174, 28, 23)
RED_DARK = (115, 15, 13)
WHITE = (247, 242, 230)
INK = (61, 36, 18)

# conditions.tsv's colours, in CONDITION_NAMES' order (src/world/rule_names.h).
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


# ---------------------------------------------------------------- wood-iron: dark oak and iron

OAK = np.array([66, 42, 24], np.float32)
IRON = np.array([78, 80, 84], np.float32)
FIELD_WOOD = np.array([80, 54, 34], np.float32)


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


def stained_wood():
    """wood-iron's field: smooth dark stained wood, a shade lighter than the panel's oak, fine grain along its length."""
    n = 128
    grain = periodic_noise(n, 31, 1.2, sy=16.0) * 6 + periodic_noise(n, 32, 0.8, sy=6.0) * 2.5
    fibres = periodic_noise(n, 33, 0.3, sy=10.0) * 1.5
    v = grain + fibres
    img = FIELD_WOOD + v[..., None] * np.array([1.0, 0.72, 0.48], np.float32)
    save(Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB"), skin_path("wood-iron", "field"))


# The granite setts (plan dark-character-screen; docs/plan/references/granite-road*.webp): the references' mix,
# darkened well below the photos. Weights: how often each shows.
SETT_COLOURS = [
    ((82, 81, 79), 6),  # grey
    ((64, 63, 62), 5),  # dark grey
    ((76, 76, 70), 2),  # greenish grey
    ((92, 68, 52), 2),  # rust
    ((86, 72, 66), 3),  # pink-brown
    ((80, 58, 50), 2),  # dull red
    ((48, 46, 45), 2),  # near-black
]
JOINT = np.array([30, 27, 24], np.float32)


def sett_grid(cols=14, rows=9, cell=64):
    """The inventory grid, one picture: a cut granite sett a cell, half polished, dark joints on the cell lines."""
    w, h = cols * cell, rows * cell
    rng = np.random.default_rng(41)
    rnd = random.Random(41)
    img = np.zeros((h, w, 3), np.float32)
    # The joints: dark grit.
    grit = rng.standard_normal((h, w)).astype(np.float32)
    img[:] = JOINT + grit[..., None] * 6
    v, u = np.mgrid[0:cell, 0:cell].astype(np.float32)
    u = (u + 0.5) / cell * 2 - 1  # -1..1 across the cell
    v = (v + 0.5) / cell * 2 - 1
    colours = [c for c, _ in SETT_COLOURS]
    weights = [k for _, k in SETT_COLOURS]
    for row in range(rows):
        for col in range(cols):
            base = np.array(rnd.choices(colours, weights)[0], np.float32) * rnd.uniform(0.92, 1.08)
            # The stone's outline: a rounded square, a little uneven (size, offset, corners, a wobbly edge).
            sx, sy = rnd.uniform(0.9, 0.95), rnd.uniform(0.9, 0.95)
            ox, oy = rnd.uniform(-0.025, 0.025), rnd.uniform(-0.025, 0.025)
            p = rnd.uniform(6.0, 10.0)
            uu, vv = (u - ox) / sx, (v - oy) / sy
            wob = np.zeros_like(u)
            for _ in range(4):  # chipped edges
                f, a, ph = rnd.choice((3, 5, 7, 11)), rnd.uniform(0.006, 0.018), rnd.uniform(0, 6.3)
                wob += a * np.sin(f * np.arctan2(vv, uu) + ph)
            d = (np.abs(uu) ** p + np.abs(vv) ** p) ** (1 / p) + wob
            inside = np.clip((1.0 - d) * cell * 0.45, 0, 1)  # anti-aliased edge
            # Rounded top: darker towards the edge, lit from the top left, a soft polished sheen.
            edge = np.clip((1.0 - d) / 0.22, 0, 1)
            shade = 0.72 + 0.28 * np.sqrt(edge)
            gx, gy = np.gradient(d)
            rim = np.clip((-gx * 0.7 + gy * 0.7) * cell * 0.6, -1, 1) * (1 - edge)  # +: faces the light
            sheen = np.exp(-((uu + 0.25) ** 2 + (vv + 0.3) ** 2) * 2.2) * rnd.uniform(0.06, 0.12)
            # Granite: fine grain, dark mica flecks, pale feldspar specks, all low contrast.
            grain = rng.standard_normal((cell, cell)).astype(np.float32)
            grain = (grain + np.roll(grain, 1, 0) + np.roll(grain, 1, 1) + np.roll(grain, (1, 1), (0, 1))) / 4
            mottle = periodic_noise(cell, rnd.randrange(1 << 30), 1.0)  # crystals a few pixels across
            mica = (rng.random((cell, cell)) < 0.06) * rng.uniform(-24, -10, (cell, cell))
            spar = (rng.random((cell, cell)) < 0.03) * rng.uniform(8, 18, (cell, cell))
            stone = base * shade[..., None] + (grain * 6 + mottle * 5 + mica + spar)[..., None]
            stone = stone * (1 + sheen[..., None]) + rim[..., None] * 14
            y0, x0 = row * cell, col * cell
            under = img[y0 : y0 + cell, x0 : x0 + cell]
            img[y0 : y0 + cell, x0 : x0 + cell] = under * (1 - inside[..., None]) + stone * inside[..., None]
    save(Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB"), skin_path("wood-iron", "grid"))


def granite(base, seed, name):
    """A tileable granite surface for the buttons (plan dark-character-screen): the setts' grain, half polished."""
    n = 128
    rng = np.random.default_rng(seed)
    grain = rng.standard_normal((n, n)).astype(np.float32)
    grain = (grain + np.roll(grain, 1, 0) + np.roll(grain, 1, 1) + np.roll(grain, (1, 1), (0, 1))) / 4
    mottle = periodic_noise(n, seed + 1, 1.0) * 5 + periodic_noise(n, seed + 2, 1.6) * 3
    mica = (rng.random((n, n)) < 0.06) * rng.uniform(-26, -12, (n, n))
    spar = (rng.random((n, n)) < 0.03) * rng.uniform(8, 18, (n, n))
    img = np.array(base, np.float32) + (grain * 6 + mottle + mica + spar)[..., None]
    save(Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB"), skin_path("wood-iron", name))


def grey_granite():
    granite((84, 83, 81), 51, "stone")


def red_granite():  # Baltic red granite: the primary button
    granite((112, 52, 42), 61, "stone-red")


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


# The inside of an open chest (plan chest-screen), seen from above its front: the floor under the grid of things, the
# walls leaning in to it, the rim, the lid open behind. The sizes: src/rules/chest_screen.h.
CHEST_W, CHEST_H, CHEST_FLOOR = 1040, 736, (72, 120, 72 + 14 * 64, 120 + 9 * 64)
CHEST_RIM = 20  # the boards' thickness, seen from above
CHEST_LID = 74  # how much of the lid shows behind the box


def boards(w, h, colour, seed, board, across=False, gap=0.42):
    """h x w of wood: boards `board` pixels wide lying along x (`across`: along y), each of its own shade, dark seams."""
    if across:
        return boards(h, w, colour, seed, board, gap=gap).transpose(1, 0, 2)
    n = 1088
    grain = periodic_noise(n, seed, 1.0, sx=1 / 22) * 7 + periodic_noise(n, seed + 1, 0.6, sx=1 / 9) * 3
    wave = np.sin(np.arange(n, dtype=np.float32)[:, None] / 5.5 + periodic_noise(n, seed + 2, 1.7, sx=1 / 6) * 2.4) * 3
    v = (grain + wave)[:h]
    rng = random.Random(seed)
    shade = np.ones((h, 1), np.float32)
    for y0 in range(0, h, board):
        y1 = min(y0 + board, h)
        shade[y0:y1] *= rng.uniform(0.93, 1.07)
        v[y0:y1] = np.roll(v[y0:y1], rng.randrange(n), axis=1)  # no grain runs over a seam
        shade[y0 : y0 + 2] *= gap
        shade[y0 + 2 : y0 + 4] *= 1.14  # the next board's lit edge
        shade[y1 - 3 : y1] *= 0.84
    return (np.array(colour, np.float32) + v[:, :w, None] * np.array([1.0, 0.78, 0.55], np.float32)) * shade[..., None]


def chest(skin, wood, strap, seed):
    x0, y0, x1, y1 = CHEST_FLOOR
    w, h = CHEST_W, CHEST_H
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    wood = np.array(wood, np.float32)
    box = CHEST_LID  # the box's outer top edge
    ix0, iy0, ix1, iy1 = CHEST_RIM, box + CHEST_RIM, w - CHEST_RIM, h - CHEST_RIM  # the rim's inner edge
    img = np.zeros((h, w, 3), np.float32)
    # The lid behind: its inside, leaning back, darker towards the hinges.
    lid = boards(w, box, wood * 0.74, seed + 10, 37)
    img[:box] = lid * (1.0 - 0.45 * (yy[:box] / box) ** 2)[..., None]
    # The rim: the four boards' edges, bright: the light comes from above.
    img[box:] = boards(w, h - box, wood * 1.16, seed + 20, h)
    side = boards(w, h - box, wood * 1.16, seed + 30, w, across=True)
    for part in (xx[box:] < ix0, xx[box:] >= ix1):
        img[box:][part] = side[part]
    # The walls: from the rim's inner edge down to the floor, one deeper the nearer the floor.
    along, up = boards(w, h, wood, seed + 40, 24), boards(w, h, wood, seed + 50, 24, across=True)
    inner = (xx >= ix0) & (xx < ix1) & (yy >= iy0) & (yy < iy1)
    depths = [(xx - ix0) / (x0 - ix0), (ix1 - xx) / (ix1 - x1), (yy - iy0) / (y0 - iy0), (iy1 - yy) / (iy1 - y1)]
    nearest = np.argmin(np.stack(depths), axis=0)
    deep = np.clip(np.min(np.stack(depths), axis=0), 0, 1)
    for k, (texture, light) in enumerate(((up, 0.62), (up, 0.80), (along, 0.70), (along, 0.92))):
        part = inner & (nearest == k)
        img[part] = (texture * (light * (1.0 - 0.42 * deep))[..., None])[part]
    # The floor: a board a row of cells, its middle the lightest, the walls' shadow along its edges.
    floor = boards(x1 - x0, y1 - y0, wood, seed, 64)
    fx = np.minimum(xx - x0, (x1 - xx) * 1.6)[y0:y1, x0:x1]
    fy = np.minimum(yy - y0, (y1 - yy) * 1.6)[y0:y1, x0:x1]
    shadow = 1.0 - 0.34 * np.exp(-np.clip(fx, 0, None) / 16) - 0.34 * np.exp(-np.clip(fy, 0, None) / 14)
    img[y0:y1, x0:x1] = floor * shadow[..., None]
    img *= np.where(inner & (deep > 0.985) & ((xx < x0) | (xx >= x1) | (yy < y0) | (yy >= y1)), 0.55, 1.0)[..., None]  # the corner where wall and floor meet

    pic = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB")
    d = ImageDraw.Draw(pic)
    dark = tuple(int(c * 0.28) for c in wood)
    for box_ in ((0, box, w - 1, h - 1), (ix0, iy0, ix1, iy1)):
        d.rectangle(box_, outline=dark, width=2)
    for corner, foot in (((ix0, iy0), (x0, y0)), ((ix1, iy0), (x1, y0)), ((ix0, iy1), (x0, y1)), ((ix1, iy1), (x1, y1))):
        d.line([corner, foot], fill=dark, width=2)
    d.line([(0, box - 1), (w, box - 1)], fill=dark, width=5)  # the gap at the hinges
    straps(pic, d, strap, box, (ix0, iy0, ix1, iy1))
    save(pic, skin_path(skin, "chest"))


def straps(pic, d, strap, box, inner):
    """Iron bands with rivets, or bands of red and white weave: two over the lid, the rim's corners, the rim's middles."""
    w, h = pic.size
    ix0, iy0, ix1, iy1 = inner
    base, light, low = strap

    def rivet(cx, cy, r=5):
        d.ellipse([cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1], fill=low)
        d.ellipse([cx - r, cy - r, cx + r - 1, cy + r - 1], fill=base)
        d.ellipse([cx - r + 1, cy - r + 1, cx - 1, cy - 1], fill=light)

    def band(x0, y0, x1, y1):
        d.rectangle([x0, y0, x1, y1], fill=base, outline=low, width=2)
        d.line([(x0 + 2, y0 + 2), (x1 - 2, y0 + 2)], fill=light, width=1)
        d.line([(x0 + 2, y0 + 2), (x0 + 2, y1 - 2)], fill=light, width=1)

    for cx in (w // 4, w * 3 // 4):
        band(cx - 17, 0, cx + 17, box - 5)
        for cy in (14, 48):
            rivet(cx, cy)
        band(cx - 12, box - 12, cx + 12, iy0 - 1)  # the hinge
        rivet(cx, box + 9, 4)
        band(cx - 17, iy1 + 1, cx + 17, h - 2)
        rivet(cx - 9, iy1 + 11, 4)
        rivet(cx + 9, iy1 + 11, 4)
    for x, y in ((0, box), (w - 56, box), (0, h - 20), (w - 56, h - 20)):  # the rim's corners
        band(x, y, x + 55, y + 19)
    for x in (0, w - 20):
        band(x, box, x + 19, box + 55)
        band(x, h - 56, x + 19, h - 1)
        for y in (box + 10, box + 42, h - 43, h - 11):
            rivet(x + 10, y, 4)
    for x in (42, w - 43):
        for y in (box + 10, h - 11):
            rivet(x, y, 4)


def oak_chest():
    chest("wood-iron", (132, 96, 62), ((86, 88, 93), (150, 152, 158), (30, 30, 33)), 71)


def birch_chest():
    chest("birch", (186, 152, 108), ((152, 44, 36), (222, 150, 132), (74, 20, 16)), 81)


SKINS = {
    "birch": {"panel": bark, "field": linen, "band": ornament, "spellbook": spellbook, "chest": birch_chest},
    "wood-iron": {
        "panel": oak_planks,
        "field": stained_wood,
        "grid": sett_grid,
        "stone": grey_granite,
        "stone-red": red_granite,
        "band": iron_band,
        "spellbook": iron_spellbook,
        "chest": oak_chest,
    },
}
SHARED = {"conditions": conditions}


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
