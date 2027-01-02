"""The party's portraits (plan portraits, design.md Party): 24 faces, 12 men and 12 women (content/tables/portraits.tsv: the portrait sets the sex; 0 to 7 the variety faces, 8 to 15 the Baltic ones, plan baltic-faces; 16 to 19 the Germanic, plan germanic-faces; 20 to 23 the Slavic, plan slavic-faces), each with its
expressions. Rendered in Blender from the paper doll's figures (tools/blender/models/portrait_bust.py: the same MPFB
body, hair and clothes as the doll, a close-up of the head and shoulders, the expression made by MPFB's expression
targets and a tilt of the head), then finished here: a painted backdrop, the looks that are colour (hurt's red edge,
sick's green, dead's grey, stoned's stone and cracks), a brushy filter, and down to the bar's size.

    python3 tools/portraits.py [--only N,...] [--looks a,b] [--sheet tmp/portraits.png] [--samples N] [--threads N] [--no-render]
    python3 tools/portraits.py --npcs [--only id,...] [--sheet tmp/npcs.png] [--samples N] [--no-render]

Writes media/textures/portraits/<n>/<look>.png (SIZE x SIZE, n 0 to 23): the expressions (EXPRESSIONS, src/rules/
portrait.h's) and the idle frames (IDLE, plan living-portraits: a blink, a turned head, a yawn; --looks idle: all of
them). With --sheet, a contact sheet: a row a portrait, a column a look, and the first one at the party bar's size.
The renders stay in tmp/portraits/ (--no-render reuses them). A character's `portrait` (party_default.tsv) is n. Our
own faces: never copy a face from another game.

--npcs (plan village-npcs): the village's people instead (tools/blender/models/villagers.py, their bodies and looks),
their neutral face only, framed and finished as the party's: media/textures/npcs/<id>.png (renders in tmp/portraits/
npcs/).
"""

import argparse
import math
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT = os.path.join(ROOT, "media", "textures", "portraits")
RENDERS = os.path.join(ROOT, "tmp", "portraits")
RENDER = os.path.join(ROOT, "tools", "render.sh")  # Blender 5, one render at a time (plan gate-renders)
SIZE = 192  # the PNG's side: the bar's face box is 15.5 of the canvas' 100 (about 170 pixels at 1080 lines)
SS = 3  # supersampling
S = SIZE * SS  # the render's and the canvas' side
NPC_OUT = os.path.join(ROOT, "media", "textures", "npcs")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import media_paths  # noqa: E402  (plan media-groups: files in group folders)

NPC_RENDERS = os.path.join(RENDERS, "npcs")
EXPRESSIONS = ["neutral", "hurt", "afraid", "sick", "unconscious", "dead", "stoned"]
# The idle frames (plan living-portraits), src/rules/portrait.h's IDLE_FRAME_NAMES: finished as the neutral face.
IDLE = ["blink_half", "blink", "look_left_half", "look_left", "look_right_half", "look_right", "look_up", "look_down",
        "look_up_left", "look_up_right", "yawn_1", "yawn_2", "yawn_3"]


def c(hexcode):
    """A colour from #rrggbb, floats 0 to 1."""
    h = hexcode.lstrip("#")
    return np.array([int(h[i : i + 2], 16) / 255 for i in (0, 2, 4)], np.float32)


# ---------------------------------------------------------------- the faces

# Each: skin, eye (iris) and hair colours, its hair style, beard, the brows' thickness (brow), clothes (cloth, trim),
# the backdrop (bg), headgear (a scarf has a band of the trim's colour round it unless scarf_band=False, its `tie` "chin": under the chin, else at the nape; a veil, over a
# `wimple` when it names one) and earrings; `habit` (a long robe for a man too), the Order's `mark` on the chest (its
# colour), an embroidered `collar` in the trim's colour, a `belt` (its colour). The walkers' robes (villagers.py;
# plans monk-walker, orthodox-priest-walker, vaidila-walker): `hem` its height, `hem_band` its band's, `sleeve` where the
# fitted sleeve ends, `sleeves` (paper_doll.SLEEVES) loose ones over it, `undersleeve`, `cowl`, `rope`, `neck_band`,
# `cross`, `front_band`, `tassels`, `barefoot`, `mark_z`, `mark_size`, headgear `cap` and `straw_wreath`; `scene`: a picture instead of the plain backdrop `bg` (`scene`; NPCs). The bodies' build (sex, age, race, head
# shape): tools/blender/models/doll_body.py's MACROS, the same order. (age, width, jaw, scar, freckles: the painted
# faces' before the rendered ones, plan portraits; unused.) `female` is added below from portraits.tsv.
FACES = [
    dict(  # 0: a young man, short brown hair, stubble, a green tunic
        skin="#e2b48f", eye="#4a6a3a", hair="#5a3a22", hair_style="short", hair_asset="culturalibre_hair_02", beard="stubble", age=0.15, width=1.0,
        jaw=0.42, brow=1.1, cloth="#3f5a2e", trim="#a08850", bg="#6f8a9c",
    ),
    dict(  # 1: a young woman, red braids, freckles, a blue dress
        skin="#f0c9a8", eye="#3a6a8a", hair="#a8441c", hair_style="braids", hair_asset="elvs_braided_rows", beard=None, age=0.1, width=0.94,
        jaw=0.3, brow=0.7, cloth="#2f4f86", trim="#e0d6b8", bg="#a88a5c", freckles=True,
    ),
    dict(  # 2: an old man, bald, a long grey beard, a scar over the eye, a brown robe
        skin="#c98e66", eye="#5a4a30", hair="#c8c4bc", hair_style="bald", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", age=0.9, width=1.02,
        jaw=0.4, brow=1.2, cloth="#5c3e26", trim="#b09060", bg="#4e5a6a", scar="eye",
    ),
    dict(  # 3: a woman, dark skin, a wrapped headscarf, gold earrings
        skin="#7a4a30", eye="#2a1a10", hair="#1a1210", hair_style="hidden", beard=None, age=0.35, width=0.95,
        jaw=0.32, brow=0.85, cloth="#8a2a24", trim="#d8a840", bg="#c0a070", headgear="scarf",
        earrings=True, scarf="#c86a1c",
    ),
    dict(  # 4: a man, short black hair, a black beard
        skin="#c08a62", eye="#3a2a1a", hair="#231912", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", age=0.4, width=1.06,
        jaw=0.5, brow=1.3, cloth="#5a5a60", trim="#8a6a3a", bg="#7a5a48",
    ),
    dict(  # 5: an old woman, silver hair in a bun, a purple shawl
        skin="#e6c2a6", eye="#5a6a7a", hair="#d4d2cc", hair_style="bun", hair_asset="rehmanpolanski_hair_bun_brown", beard=None, age=0.85, width=0.93,
        jaw=0.3, brow=0.75, cloth="#5a2e6a", trim="#c8b890", bg="#5c6e58",
    ),
    dict(  # 6: a young man, dark skin, short black curls, a scar on the cheek, leather
        skin="#5e3a26", eye="#2a1a10", hair="#141010", hair_style="curls", hair_asset="afro01", beard=None, age=0.2, width=1.02,
        jaw=0.46, brow=1.0, cloth="#6a4a2a", trim="#3a2a1a", bg="#8c9aa8", scar="cheek",
    ),
    dict(  # 7: a woman, blonde hair, a green hunter's hood
        skin="#d9a982", eye="#3a5a4a", hair="#d8b060", hair_style="long", beard=None, age=0.3, width=0.96,
        jaw=0.33, brow=0.8, cloth="#4a3a24", trim="#8a7a50", bg="#9a6a4a", headgear="hood",
        hood="#3a5a2a",
    ),
    # ---- Baltic (plan baltic-faces, design.md Looks of the peoples): fair skin, flaxen to light brown hair (one red),
    # light eyes; the men in white linen shirts with a woven red trim, the women in linen and wool dresses
    dict(  # 8: a young man, flaxen hair, a linen shirt
        skin="#e8b896", eye="#5a86aa", hair="#c8a464", hair_style="short", hair_asset="short04", beard=None, brow=0.9,
        cloth="#e9e4d6", trim="#9a2a20", bg="#6a8296",
    ),
    dict(  # 9: a man, dark blonde hair and a short beard, a linen shirt
        skin="#deaa86", eye="#6e7e88", hair="#9a7a4c", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.15,
        cloth="#e9e4d6", trim="#9a2a20", bg="#7a6448",
    ),
    dict(  # 10: a man, broad face, light brown hair, stubble, a linen shirt
        skin="#dcaa88", eye="#6a7a5c", hair="#7a5a38", hair_style="short", hair_asset="culturalibre_hair_02", beard="stubble", brow=1.2,
        cloth="#e9e4d6", trim="#3e4a6a", bg="#5e6a58",
    ),
    dict(  # 11: an old man, white hair, a long white beard, a linen shirt
        skin="#d8a888", eye="#6a8094", hair="#dcd8ce", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.3,
        cloth="#e9e4d6", trim="#7a3a2a", bg="#56606c",
    ),
    dict(  # 12: a young woman, flaxen braids, an undyed linen dress
        skin="#ecc09c", eye="#4e82aa", hair="#c9a35c", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.7,
        cloth="#c8b88a", trim="#9a2a20", bg="#7c8c9a",
    ),
    dict(  # 13: a woman, light brown hair, a moss green dress
        skin="#e4b492", eye="#6a7a5a", hair="#8a6640", hair_style="long", hair_asset="culturalibre_hair_01", beard=None, brow=0.8,
        cloth="#5a6a48", trim="#c8b88a", bg="#9a7a58",
    ),
    dict(  # 14: a woman, red hair in a bun, a woad blue dress
        skin="#eebe9c", eye="#76848c", hair="#a24a22", hair_style="bun", hair_asset="rehmanpolanski_hair_bun_brown", beard=None, brow=0.75,
        cloth="#3e4a6a", trim="#e9e4d6", bg="#8a7060",
    ),
    dict(  # 15: an old woman, white hair under a linen headscarf, a brown wool dress
        skin="#dcae90", eye="#6a84a0", hair="#d8d4cc", hair_style="hidden", beard=None, brow=0.75,
        cloth="#7a5a3c", trim="#6a4a30", bg="#646a5a", headgear="scarf", scarf="#cfc3a4", scarf_band=False,
    ),
    # ---- Germanic (plan germanic-faces, design.md Looks of the peoples): fair, blonde to red-brown hair, light eyes;
    # the Order's dress: a white or a dark habit (`habit`: long for a man too) with the Order's mark on the chest
    # (`mark`: its colour), a wimple and veil for a woman (headgear "veil")
    dict(  # 16: a young man, blonde, a white habit with the dark mark
        skin="#e6b898", eye="#5e86a8", hair="#c4a060", hair_style="short", hair_asset="short04", beard=None, brow=0.95,
        cloth="#e4e0d6", trim="#2c2c32", bg="#5a6878", habit=True, mark="#26262c",
    ),
    dict(  # 17: a grown man, tonsured, red-brown hair, stubble, a dark habit with the white mark: the Missionary
        skin="#dcaa8a", eye="#6a7a88", hair="#7a4428", hair_style="tonsure", hair_asset="short02", beard="stubble", brow=1.2,
        cloth="#38302c", trim="#241e1a", bg="#7a6a50", habit=True, mark="#e4e0d6",
    ),
    dict(  # 18: a young woman, a white wimple and a black veil, a dark grey habit
        skin="#eec4a2", eye="#5a7e9e", hair="#b8925a", hair_style="hidden", beard=None, brow=0.7,
        cloth="#4a4a52", trim="#2a2a30", bg="#7e8a96", headgear="veil", veil="#26262c", wimple="#ece8de",
        mark="#e4e0d6",
    ),
    dict(  # 19: a grown woman, a white linen veil, a slate dress with the mark
        skin="#e2b494", eye="#6e8a78", hair="#a86a3a", hair_style="hidden", beard=None, brow=0.8,
        cloth="#565c6a", trim="#2c2c32", bg="#8a7458", headgear="veil", veil="#e2dccc", mark="#e4e0d6",
    ),
    # ---- Slavic (plan slavic-faces, design.md Looks of the peoples): fair to light olive skin, light to dark brown
    # hair, grey, blue or brown eyes; linen with red embroidery at the collar (`collar`: the band round the neck and
    # the slit beside it), the cuffs and the hem, a woven red belt (`belt`)
    dict(  # 20: a young man, light brown hair, a linen shirt, red embroidery
        skin="#e0b090", eye="#7a8590", hair="#8a6a44", hair_style="short", hair_asset="culturalibre_hair_02", beard=None, brow=1.0,
        cloth="#e6dfcc", trim="#b0281e", bg="#6a7a5a", collar=True, belt="#b0281e",
    ),
    dict(  # 21: a grown man, dark brown hair and a full beard, a linen shirt, red embroidery
        skin="#d6a482", eye="#5a4430", hair="#4a3220", hair_style="short", hair_asset="short02", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.3,
        cloth="#e6dfcc", trim="#b0281e", bg="#7a5a44", collar=True, belt="#8a2a1e",
    ),
    dict(  # 22: a young woman, light brown braids, a linen dress, red embroidery
        skin="#eabe9c", eye="#5a7aa0", hair="#9a7448", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.75,
        cloth="#e6dfcc", trim="#b0281e", bg="#8a9a7a", collar=True, belt="#b0281e",
    ),
    dict(  # 23: a grown woman, dark brown hair under a red headscarf, a linen dress, red embroidery
        skin="#dcac8a", eye="#6a7078", hair="#4e3624", hair_style="hidden", beard=None, brow=0.8,
        cloth="#e6dfcc", trim="#b0281e", bg="#5e6a78", headgear="scarf", scarf="#a8281e", tie="chin", scarf_band=False,
        collar=True, belt="#8a2a1e",
    ),
]


PEOPLES = ("baltic", "germanic", "slavic")  # plan baltic-faces: a face's people, or "" (a variety face)


def read_table(path=None):
    """content/tables/portraits.tsv (plans portrait-sex-name, baltic-faces): each portrait's sex, the one source of a
    face's `female` (also the creation screen's sex), and its people ("" for a variety face). Returns (sex, people) by
    portrait number."""
    path = path or os.path.join(ROOT, "content", "tables", "portraits.tsv")
    rows = {}
    with open(path, encoding="utf-8") as f:
        lines = [x.rstrip("\n") for x in f if x.strip() and not x.startswith("#")]
    if lines[0].split("\t") != ["portrait", "sex", "people"]:
        raise ValueError(f"{path}: the header is portrait<TAB>sex<TAB>people")
    for x in lines[1:]:
        cells = x.split("\t") + [""]
        n, sex, people = cells[0], cells[1], cells[2]
        if sex not in ("male", "female") or (people and people not in PEOPLES) or int(n) in rows:
            raise ValueError(f"{path}: bad row '{x}'")
        rows[int(n)] = (sex, people)
    if sorted(rows) != list(range(len(FACES))):
        raise ValueError(f"{path}: needs a row for each of the {len(FACES)} portraits")
    return [rows[n] for n in range(len(FACES))]


def read_sex_table(path=None):
    """The sexes by portrait number (read_table)."""
    return [sex for sex, _ in read_table(path)]


for _face, (_sex, _people) in zip(FACES, read_table()):
    _face["female"] = _sex == "female"
    _face["people"] = _people


# ---------------------------------------------------------------- the canvas

YY, XX = np.mgrid[0:S, 0:S].astype(np.float32)
XX = (XX + 0.5) / S
YY = (YY + 0.5) / S


def noise(seed, sigma, sx=1.0, sy=1.0):
    """Smooth noise about -1 to 1: a random field blurred by sigma (canvas fractions; sx, sy stretch it)."""
    rng = np.random.default_rng(seed)
    f = ndimage.gaussian_filter(rng.standard_normal((S, S)).astype(np.float32), (sigma * S * sy, sigma * S * sx),
                                mode="wrap")
    return f / (f.std() * 2.5 + 1e-6)


class Canvas:
    """The picture being made: a float RGB image, S x S."""

    def __init__(self):
        self.img = np.zeros((S, S, 3), np.float32)


SCENE_BLUR, SCENE_LIGHT = 0.006, 0.3  # a scene behind a face: its blur (canvas fractions) and its mean brightness


def scene(p, spec):
    """A picture behind an NPC (`scene`, the user 2027-01-02) instead of the plain backdrop: a name in media/textures/
    interiors/ or a path in media/textures/ ("doll/room"); or dict(name=, at=(x, y) the crop's middle, size= its side as
    a share of the picture's height). Blurred a little, every scene brought to one mean brightness (`light`): the face stays in front."""
    spec = {"name": spec} if isinstance(spec, str) else spec
    name = spec["name"] if "/" in spec["name"] else "interiors/" + spec["name"]
    img = Image.open(os.path.join(ROOT, "media", "textures", name + ".png")).convert("RGB")
    side = min(spec.get("size", 0.8) * img.height, img.width, img.height)
    x, y = (min(max(c_ * full - side / 2, 0), full - side) for c_, full in zip(spec.get("at", (0.5, 0.45)), img.size))
    img = img.crop((round(x), round(y), round(x + side), round(y + side))).resize((S, S), Image.LANCZOS)
    img = img.filter(ImageFilter.GaussianBlur(spec.get("blur", SCENE_BLUR) * S))
    a = np.asarray(img, np.float32) / 255
    p.img = np.clip(a ** (np.log(spec.get("light", SCENE_LIGHT)) / np.log(np.clip(a.mean(), 0.02, 0.9))), 0, 1)


def backdrop(p, face, look, seed):
    if face.get("scene"):
        scene(p, face["scene"])
        return
    bg = c(face["bg"])
    if look == "dead":
        bg = bg * 0.45 + np.array([0.1, 0.1, 0.12])
    glow = np.exp(-(((XX - 0.42) / 0.55) ** 2 + ((YY - 0.32) / 0.5) ** 2))
    n1 = noise(seed, 0.05) * 0.06 + noise(seed + 1, 0.012) * 0.025
    v = 0.45 + 0.6 * glow + n1
    p.img = bg[None, None, :] * v[..., None]
    # brush marks: diagonal strokes in the backdrop
    marks = noise(seed + 2, 0.004, sx=8, sy=1)
    marks = ndimage.rotate(marks, 35, reshape=False, mode="reflect")
    p.img *= (1 + 0.05 * marks)[..., None]


def finish(p, face, look, seed):
    img = p.img
    lum = img @ np.array([0.3, 0.59, 0.11], np.float32)
    if look == "stoned":
        grain = noise(seed + 90, 0.003) * 0.06 + noise(seed + 91, 0.0008) * 0.05 + noise(seed + 92, 0.03) * 0.08
        stone = np.array([0.72, 0.7, 0.66], np.float32)
        v = np.clip(lum * 1.1 + grain, 0, 1)
        img = v[..., None] * stone[None, None, :] + 0.05
        # cracks: random walks
        rng = np.random.default_rng(seed + 93)
        crack = Image.new("L", (S, S), 0)
        d = ImageDraw.Draw(crack)
        for _ in range(5):
            x, y = rng.uniform(0.2, 0.8) * S, rng.uniform(0.15, 0.9) * S
            a = rng.uniform(0, 2 * math.pi)
            pts = [(x, y)]
            for _ in range(14):
                a += rng.normal(0, 0.6)
                x += math.cos(a) * S * 0.018
                y += math.sin(a) * S * 0.018
                pts.append((x, y))
            d.line(pts, fill=255, width=max(1, S // 220))
        cm = np.asarray(crack.filter(ImageFilter.GaussianBlur(0.6)), np.float32)[..., None] / 255
        img = img * (1 - 0.6 * cm)
        img += np.asarray(crack.filter(ImageFilter.GaussianBlur(2.5)), np.float32)[..., None] / 255 * 0.0
    elif look == "dead":
        grey = lum[..., None] * np.array([0.82, 0.88, 0.98], np.float32)[None, None, :]
        img = img * 0.25 + grey * 0.75
        img *= 0.85
    elif look == "unconscious":
        img = img * 0.7 + lum[..., None] * 0.3
        img *= 0.85
    elif look == "hurt":
        edge = np.clip(np.hypot(XX - 0.5, YY - 0.5) * 1.6, 0, 1) ** 2.5
        img = img * (1 - edge[..., None] * 0.6) + np.array([0.8, 0.05, 0.03])[None, None, :] * (edge[..., None] * 0.6)
    elif look == "afraid":
        img = img * 0.85 + lum[..., None] * 0.15
    elif look == "sick":
        img = img * 0.75 + lum[..., None] * np.array([0.22, 0.27, 0.2], np.float32)[None, None, :]
    # a soft vignette and a painted grain
    vig = 1 - 0.35 * np.clip(np.hypot(XX - 0.5, YY - 0.45) * 1.5, 0, 1) ** 3
    img = img * vig[..., None]
    img *= (1 + noise(seed + 95, 0.0015) * 0.025)[..., None]
    p.img = img


# ---------------------------------------------------------------- one portrait


def render(which, looks, samples, threads=None):
    """The busts in RENDERS/<n>/<look>.png (RGBA, S x S), by Blender."""
    cmd = [RENDER, *(["-t", str(threads)] if threads is not None else []), "-b", "--python",
           os.path.join(ROOT, "tools", "blender", "models", "portrait_bust.py"), "--", "--out", RENDERS, "--only", ",".join(str(n) for n in which), "--looks", ",".join(looks),
           "--samples", str(samples), "--size", str(S)]
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)


def villagers():
    """The village's people (tools/blender/models/villagers.py: plain data)."""
    sys.path.insert(0, os.path.join(ROOT, "tools", "blender", "models"))
    import villagers as v  # noqa: PLC0415
    return v.ROSTER


def compose(n, look, face=None, renders=RENDERS, seed=None):
    """Portrait n's look: its bust on the backdrop, finished, brushed, SIZE square. A villager: its face, its id as
    n."""
    face = face or FACES[n]
    seed = 1000 + n * 37 if seed is None else seed
    p = Canvas()
    backdrop(p, face, look, seed)
    bust = Image.open(os.path.join(renders, str(n), look + ".png")).convert("RGBA")
    bust = bust.filter(ImageFilter.ModeFilter(face.get("dabs", 5)))  # flat dabs of colour: a brushed look
    a = np.asarray(bust, np.float32) / 255
    p.img = p.img * (1 - a[..., 3:]) + a[..., :3] * a[..., 3:]
    finish(p, face, look, seed)
    img = Image.fromarray((np.clip(p.img, 0, 1) * 255 + 0.5).astype(np.uint8), "RGB")
    img = img.resize((SIZE, SIZE), Image.LANCZOS)
    return img.filter(ImageFilter.UnsharpMask(radius=1.0, percent=40, threshold=2))


def sheet(pictures, path):
    """A contact sheet: a row a portrait, a column a look; on the right, the first at the bar's size."""
    small = 96
    rows = len(pictures)
    cols = max(len(row) for row in pictures)
    w = cols * (SIZE + 4) + small + 8
    img = Image.new("RGB", (w, rows * (SIZE + 4)), (40, 30, 24))
    for r, row in enumerate(pictures):
        for k, pic in enumerate(row):
            img.paste(pic, (k * (SIZE + 4), r * (SIZE + 4)))
        img.paste(row[0].resize((small, small), Image.LANCZOS), (cols * (SIZE + 4) + 4, r * (SIZE + 4)))
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    img.save(path)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--only", help="portraits by number, comma separated")
    ap.add_argument("--looks", help="expressions and idle frames, comma separated; idle: the idle frames (default all)")
    ap.add_argument("--sheet", help="also write a contact sheet here")
    ap.add_argument("--samples", type=int, default=48, help="Cycles samples a render")
    ap.add_argument("--threads", type=int, default=None, help="Blender's threads (default: tools/render.sh's 4; 0: all cores)")
    ap.add_argument("--no-render", action="store_true", help="reuse the renders in tmp/portraits")
    ap.add_argument("--no-write", action="store_true", help="only the sheet")
    ap.add_argument("--npcs", action="store_true", help="the village's people (villagers.py), neutral only")
    args = ap.parse_args()
    if args.npcs:
        npcs(args)
        return
    which = [int(x) for x in args.only.split(",")] if args.only else list(range(len(FACES)))
    looks = args.looks.split(",") if args.looks else EXPRESSIONS + IDLE
    looks = [x for look in looks for x in (IDLE if look == "idle" else [look])]
    if not args.no_render:
        render(which, looks, args.samples, args.threads)
    pictures = []
    for n in which:
        row = []
        for look in looks:
            pic = compose(n, look)
            row.append(pic)
            if not args.no_write:
                d = os.path.join(OUT, str(n))
                os.makedirs(d, exist_ok=True)
                pic.save(os.path.join(d, f"{look}.png"), optimize=True)
        pictures.append(row)
        print(f"portrait {n}: {', '.join(looks)}")
    if args.sheet:
        sheet(pictures, args.sheet)


def npcs(args):
    roster = villagers()
    which = args.only.split(",") if args.only else list(roster)
    if not args.no_render:
        cmd = [RENDER, "-b", "--python", os.path.join(ROOT, "tools", "blender", "models", "portrait_bust.py"), "--",
               "--npcs", "--out", NPC_RENDERS, "--only", ",".join(which), "--samples", str(args.samples),
               "--size", str(S)]
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    pictures = []
    for k, vid in enumerate(which):
        seed = 5000 + sum(ord(ch) * (i + 1) for i, ch in enumerate(vid))
        pic = compose(vid, "neutral", roster[vid]["face"], NPC_RENDERS, seed)
        if not args.no_write:
            os.makedirs(NPC_OUT, exist_ok=True)
            pic.save(media_paths.placed(os.path.join(NPC_OUT, vid + ".png")), optimize=True)
        pictures.append([pic])
        print("npc", vid)
    if args.sheet:
        sheet(pictures, args.sheet)


if __name__ == "__main__":
    main()
