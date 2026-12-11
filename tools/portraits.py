"""The party's portraits (plan portraits, design.md Party): 8 painted faces, tied to no class or sex, each with its
expressions, drawn procedurally (soft masks, shaded skin, strand-textured hair) on a supersampled canvas.

    python3 tools/portraits.py [--only N,...] [--sheet tmp/portraits.png]

Writes media/textures/portraits/<n>/<expression>.png (SIZE x SIZE, n 0 to 7; the expressions in EXPRESSIONS'
order, src/rules/portrait.h's) and, with --sheet, a contact sheet: a row a portrait, a column an expression, and the
neutral faces at the party bar's size. A character's `portrait` (party_default.tsv) is n. Our own faces: never copy
a face from another game.
"""

import argparse
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT = os.path.join(ROOT, "media", "textures", "portraits")
SIZE = 192  # the PNG's side: the bar's face box is 15.5 of the canvas' 100 (about 170 pixels at 1080 lines)
SS = 3  # supersampling
S = SIZE * SS
ZOOM = 1.3  # local units to the canvas: the head fills the frame, MM's crop
EXPRESSIONS = ["neutral", "hurt", "afraid", "sick", "unconscious", "dead", "stoned"]


def c(hexcode):
    """A colour from #rrggbb, floats 0 to 1."""
    h = hexcode.lstrip("#")
    return np.array([int(h[i : i + 2], 16) / 255 for i in (0, 2, 4)], np.float32)


# ---------------------------------------------------------------- the faces

# Each: skin, eye (iris) and hair colours, its hair style, beard, age (0 young to 1 old), the build of the face
# (width, jaw: the chin's width), clothes, backdrop, and extras (scar, freckles, headgear, earrings).
FACES = [
    dict(  # 0: a young man, short brown hair, stubble, a green tunic
        skin="#e2b48f", eye="#4a6a3a", hair="#5a3a22", hair_style="short", beard="stubble", age=0.15, width=1.0,
        jaw=0.42, brow=1.1, cloth="#3f5a2e", trim="#a08850", bg="#6f8a9c", female=False,
    ),
    dict(  # 1: a young woman, red braids, freckles, a blue dress
        skin="#f0c9a8", eye="#3a6a8a", hair="#a8441c", hair_style="braids", beard=None, age=0.1, width=0.94,
        jaw=0.3, brow=0.7, cloth="#2f4f86", trim="#e0d6b8", bg="#a88a5c", female=True, freckles=True,
    ),
    dict(  # 2: an old man, bald, a long grey beard, a scar over the eye, a brown robe
        skin="#c98e66", eye="#5a4a30", hair="#c8c4bc", hair_style="bald", beard="long", age=0.9, width=1.02,
        jaw=0.4, brow=1.2, cloth="#5c3e26", trim="#b09060", bg="#4e5a6a", female=False, scar="eye",
    ),
    dict(  # 3: a woman, dark skin, a wrapped headscarf, gold earrings
        skin="#7a4a30", eye="#2a1a10", hair="#1a1210", hair_style="hidden", beard=None, age=0.35, width=0.95,
        jaw=0.32, brow=0.85, cloth="#8a2a24", trim="#d8a840", bg="#c0a070", female=True, headgear="scarf",
        earrings=True, scarf="#c86a1c",
    ),
    dict(  # 4: a man in a steel helmet, a black beard
        skin="#c08a62", eye="#3a2a1a", hair="#3a2618", hair_style="hidden", beard="full", age=0.4, width=1.06,
        jaw=0.5, brow=1.3, cloth="#5a5a60", trim="#8a6a3a", bg="#7a5a48", female=False, headgear="helmet",
    ),
    dict(  # 5: an old woman, silver hair in a bun, a purple shawl
        skin="#e6c2a6", eye="#5a6a7a", hair="#d4d2cc", hair_style="bun", beard=None, age=0.85, width=0.93,
        jaw=0.3, brow=0.75, cloth="#5a2e6a", trim="#c8b890", bg="#5c6e58", female=True,
    ),
    dict(  # 6: a young man, dark skin, short black curls, a scar on the cheek, leather
        skin="#5e3a26", eye="#2a1a10", hair="#141010", hair_style="curls", beard=None, age=0.2, width=1.02,
        jaw=0.46, brow=1.0, cloth="#6a4a2a", trim="#3a2a1a", bg="#8c9aa8", female=False, scar="cheek",
    ),
    dict(  # 7: a woman, blonde hair, a green hunter's hood
        skin="#d9a982", eye="#3a5a4a", hair="#d8b060", hair_style="long", beard=None, age=0.3, width=0.96,
        jaw=0.33, brow=0.8, cloth="#4a3a24", trim="#8a7a50", bg="#9a6a4a", female=True, headgear="hood",
        hood="#3a5a2a",
    ),
]

# What an expression does to the face: eyes open (0 shut, 1 normal, above wide), the brows' inner and outer ends
# (up below 0), the mouth (curve: a smile above 0; open; teeth), the head's tilt in degrees and the skin.
EXPRESSION_LOOK = {
    "neutral": dict(eye=1.0, brow_in=0.0, brow_out=0.0, curve=0.15, open=0.0, teeth=False, tilt=0, squint=False),
    "hurt": dict(eye=0.0, brow_in=0.022, brow_out=-0.004, curve=-0.25, open=0.55, teeth=True, tilt=-7, squint=True),
    "afraid": dict(eye=1.35, brow_in=-0.028, brow_out=0.006, curve=-0.35, open=0.6, teeth=False, tilt=0, squint=False),
    "sick": dict(eye=0.5, brow_in=-0.012, brow_out=0.004, curve=-0.55, open=0.0, teeth=False, tilt=4, squint=False),
    "unconscious": dict(eye=0.0, brow_in=0.0, brow_out=0.006, curve=-0.1, open=0.25, teeth=False, tilt=14,
                        squint=False),
    "dead": dict(eye=0.0, brow_in=0.0, brow_out=0.01, curve=-0.35, open=0.35, teeth=False, tilt=18, squint=False),
    "stoned": dict(eye=1.0, brow_in=0.004, brow_out=0.0, curve=0.0, open=0.0, teeth=False, tilt=0, squint=False),
}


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


def smoothstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


class Painter:
    """Paints layers onto a float RGB canvas. Shapes are in local units (canvas fractions around an origin), moved by
    the current transform (the head's tilt): a mask is a polygon or a stroke, drawn supersampled and blurred."""

    def __init__(self):
        self.img = np.zeros((S, S, 3), np.float32)
        self.origin = (0.5, 0.5)
        self.angle = 0.0
        self.zoom = ZOOM

    def at(self, origin, angle_deg=0.0):
        self.origin = origin
        self.angle = math.radians(angle_deg)

    def tp(self, pts):
        """Local points to canvas pixels."""
        ca, sa = math.cos(self.angle), math.sin(self.angle)
        ox, oy = self.origin
        z = self.zoom
        return [((ox + (x * ca - y * sa) * z) * S, (oy + (x * sa + y * ca) * z) * S) for x, y in pts]

    def local(self):
        """The local coordinates of every pixel."""
        ca, sa = math.cos(self.angle), math.sin(self.angle)
        dx, dy = (XX - self.origin[0]) / self.zoom, (YY - self.origin[1]) / self.zoom
        return dx * ca + dy * sa, -dx * sa + dy * ca

    def _mask(self, draw_fn, soft):
        soft *= self.zoom
        im = Image.new("L", (S, S), 0)
        draw_fn(ImageDraw.Draw(im))
        if soft > 0:
            im = im.filter(ImageFilter.GaussianBlur(soft * S))
        return np.asarray(im, np.float32) / 255.0

    def poly(self, pts, soft=0.004):
        p = self.tp(pts)
        return self._mask(lambda d: d.polygon(p, fill=255), soft)

    def stroke(self, pts, width, soft=0.003):
        p = self.tp(pts)
        w = max(1, int(width * S * self.zoom))

        def draw(d):
            d.line(p, fill=255, width=w, joint="curve")
            r = w / 2
            for x, y in (p[0], p[-1]):
                d.ellipse([x - r, y - r, x + r, y + r], fill=255)

        return self._mask(draw, soft)

    def ellipse(self, cx, cy, rx, ry, rot=0.0, soft=0.004, n=72):
        r = math.radians(rot)
        pts = []
        for i in range(n):
            t = 2 * math.pi * i / n
            x, y = rx * math.cos(t), ry * math.sin(t)
            pts.append((cx + x * math.cos(r) - y * math.sin(r), cy + x * math.sin(r) + y * math.cos(r)))
        return self.poly(pts, soft)

    def fill(self, mask, colour, alpha=1.0):
        m = (mask * alpha)[..., None]
        col = colour if np.ndim(colour) == 3 else np.asarray(colour, np.float32)[None, None, :]
        self.img = self.img * (1 - m) + col * m

    def multiply(self, mask, colour, amount=1.0):
        m = (mask * amount)[..., None]
        self.img = self.img * (1 - m + m * np.asarray(colour, np.float32)[None, None, :])

    def add(self, mask, colour, amount=1.0):
        self.img = self.img + (mask * amount)[..., None] * np.asarray(colour, np.float32)[None, None, :]


def bezier(p0, p1, p2, n=24):
    """A quadratic curve's points."""
    out = []
    for i in range(n + 1):
        t = i / n
        a, b, cc = (1 - t) ** 2, 2 * (1 - t) * t, t * t
        out.append((a * p0[0] + b * p1[0] + cc * p2[0], a * p0[1] + b * p1[1] + cc * p2[1]))
    return out


def lit(local_u, local_v, rx, ry, light=(-0.55, -0.6, 0.75)):
    """Lambert light on an ellipsoid (rx, ry: its half axes), lit from the upper left front; 0 to 1."""
    u, v = local_u / rx, local_v / ry
    z = np.sqrt(np.clip(1 - u * u - v * v, 0.0, 1.0))
    n = np.stack([u, v, z], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True) + 1e-6
    lx, ly, lz = light
    ln = math.sqrt(lx * lx + ly * ly + lz * lz)
    return np.clip((n[..., 0] * lx + n[..., 1] * ly + n[..., 2] * lz) / ln, 0, 1), z


def shade(base, light, shadow_tint, lo=0.42, hi=1.12):
    """A colour field: base from shadow (tinted) to light."""
    base = np.asarray(base, np.float32)
    dark = base * lo * np.asarray(shadow_tint, np.float32)
    bright = np.minimum(base * hi, 1.0)
    return dark[None, None, :] * (1 - light[..., None]) + bright[None, None, :] * light[..., None]


def strands(seed, along=0.06, across=0.0025, angle=0.0):
    """Hair: noise stretched along the strands (angle in degrees from vertical)."""
    f = noise(seed, across, sx=1.0, sy=along / across)
    if angle:
        f = ndimage.rotate(f, angle, reshape=False, mode="reflect")
    return f


# ---------------------------------------------------------------- the head's outline

HEAD_TOP, CHIN = -0.30, 0.245  # local y of the crown and the chin; the eyes on 0


def face_outline(face, scale=1.0, n=40):
    """The face's outline (cranium and jaw), local points clockwise from the top."""
    rx = 0.205 * face["width"] * scale
    jaw = face["jaw"]
    pts = []
    for i in range(n + 1):  # the cranium: the upper half of an ellipse, its middle a little above the eyes
        t = math.pi + math.pi * i / n
        pts.append((rx * math.cos(t), -0.03 - (HEAD_TOP + 0.03) * scale * math.sin(t)))
    for i in range(1, n + 1):  # the right cheek down to the chin
        s = i / n
        hw = rx * ((1 - s**2.2) + jaw * s**2.2) * (1 - 0.06 * math.sin(s * math.pi))
        pts.append((hw, -0.03 + (CHIN + 0.03) * scale * s))
    pts.append((0.0, -0.03 + (CHIN + 0.045) * scale))
    for i in range(n, 0, -1):
        s = i / n
        hw = rx * ((1 - s**2.2) + jaw * s**2.2) * (1 - 0.06 * math.sin(s * math.pi))
        pts.append((-hw, -0.03 + (CHIN + 0.03) * scale * s))
    return pts


# ---------------------------------------------------------------- the parts


def backdrop(p, face, look, seed):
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


def body(p, face, seed, origin):
    """Shoulders, the collar and the neck, untilted below the head's place."""
    p.at(origin)
    cloth = c(face["cloth"])
    trim = c(face["trim"])
    shoulders = p.poly([(-0.62, 0.52), (-0.42, 0.33), (-0.17, 0.27), (0.0, 0.265), (0.17, 0.27), (0.42, 0.33),
                        (0.62, 0.52)], soft=0.006)
    lu, lv = p.local()
    light, _ = lit(lu + 0.05, lv - 0.48, 0.55, 0.3)
    folds = noise(seed + 3, 0.006, sx=1, sy=5) * 0.12
    col = shade(cloth, np.clip(light * 0.85 + 0.2 + folds, 0, 1), (0.8, 0.85, 1.0), lo=0.4, hi=1.15)
    p.fill(shoulders, col)
    # the neck, shaded under the jaw
    neck = p.poly([(-0.085, 0.12), (0.085, 0.12), (0.1, 0.32), (-0.1, 0.32)], soft=0.004)
    skin = c(face["skin"])
    nl, _ = lit(lu, lv - 0.2, 0.12, 0.3)
    p.fill(neck, shade(skin, nl * 0.8 + 0.1, (1.0, 0.75, 0.7)))
    p.multiply(p.ellipse(0.0, 0.17, 0.12, 0.07, soft=0.02) * neck, (0.45, 0.35, 0.35), 0.8)
    # the collar: an opening and a trim band
    collar = p.stroke(bezier((-0.13, 0.27), (0.0, 0.4), (0.13, 0.27)), 0.03, soft=0.003)
    p.fill(collar, shade(trim, np.clip(light + 0.2, 0, 1), (0.8, 0.8, 0.9)))
    p.multiply(p.stroke(bezier((-0.15, 0.285), (0.0, 0.43), (0.15, 0.285)), 0.012, soft=0.006), (0.3, 0.3, 0.3), 0.6)


def back_hair(p, face, seed):
    """Hair behind the head and shoulders."""
    style = face["hair_style"]
    hair = c(face["hair"])
    if style in ("long", "braids"):
        lu, lv = p.local()
        if style == "long":
            m = p.poly([(-0.24, -0.1), (-0.27, 0.12), (-0.25, 0.36), (-0.12, 0.42), (0.12, 0.42), (0.25, 0.36),
                        (0.27, 0.12), (0.24, -0.1)], soft=0.008)
        else:
            m = p.ellipse(0.0, -0.05, 0.23, 0.26, soft=0.006)
        s = strands(seed + 10, angle=0)
        light, _ = lit(lu + 0.03, lv + 0.02, 0.3, 0.45)
        col = shade(hair, np.clip(light * 0.6 + 0.15 + s * 0.25, 0, 1), (0.7, 0.6, 0.6), lo=0.3, hi=1.1)
        p.fill(m, col)


def head(p, face, look, seed, tint):
    """The face: skin shaded on an ellipsoid, ears, eye sockets, cheeks, nose and lips' shading."""
    skin = c(face["skin"]) * tint
    outline = face_outline(face)
    m = p.poly(outline, soft=0.0035)
    lu, lv = p.local()
    rx = 0.205 * face["width"]
    light, z = lit(lu, lv - 0.0, rx * 1.05, 0.29)
    # ears behind the face's edge
    for side in (-1, 1):
        ear = p.ellipse(side * rx * 0.98, 0.035, 0.03, 0.055, rot=side * 8, soft=0.004)
        el, _ = lit(lu - side * rx, lv - 0.035, 0.035, 0.06)
        p.fill(ear, shade(skin, el * 0.7 + 0.1, (1.0, 0.65, 0.6)))
        p.multiply(p.ellipse(side * rx * 1.0, 0.04, 0.012, 0.03, rot=side * 8, soft=0.006) * ear, (0.6, 0.4, 0.35),
                   0.7)
    tex = noise(seed + 20, 0.01) * 0.03 + noise(seed + 21, 0.002) * 0.02
    col = shade(skin, np.clip(light * 0.95 + 0.08 + tex, 0, 1), (1.0, 0.72, 0.68), lo=0.5, hi=1.1)
    p.fill(m, col)
    face_mask = m
    # the far edge darker (form), a warm rim on the near cheek
    p.multiply(face_mask * smoothstep(0.35, 0.0, z), (0.6, 0.45, 0.42), 0.5)
    # eye sockets
    for side in (-1, 1):
        p.multiply(p.ellipse(side * 0.075, -0.012, 0.06, 0.035, soft=0.018) * face_mask, (0.72, 0.58, 0.55), 0.55)
    # the brow ridge's light, the cheeks' blush and light
    p.add(p.ellipse(-0.06, -0.075, 0.06, 0.018, soft=0.015) * face_mask, (1, 0.95, 0.85), 0.06)
    for side in (-1, 1):
        blush = 0.22 if face["female"] else 0.12
        if look in ("sick", "dead", "stoned"):
            blush = 0.0
        p.fill(p.ellipse(side * 0.095, 0.075, 0.045, 0.03, soft=0.025) * face_mask, (0.85, 0.35, 0.3), blush)
        p.add(p.ellipse(side * 0.1 - 0.015, 0.045, 0.03, 0.015, soft=0.02) * face_mask, (1, 0.95, 0.9),
              0.08 if side < 0 else 0.03)
    # the nose: the bridge's light, a shadow down its right side and under it, the nostrils
    p.add(p.stroke([(-0.006, -0.02), (-0.008, 0.07)], 0.012, soft=0.008) * face_mask, (1, 0.95, 0.88), 0.12)
    p.multiply(p.stroke([(0.018, 0.0), (0.026, 0.07)], 0.014, soft=0.01) * face_mask, (0.68, 0.5, 0.45), 0.55)
    p.add(p.ellipse(-0.004, 0.083, 0.014, 0.01, soft=0.006) * face_mask, (1, 0.9, 0.85), 0.1)
    p.multiply(p.ellipse(0.004, 0.103, 0.034, 0.012, soft=0.01) * face_mask, (0.6, 0.42, 0.38), 0.6)
    for side in (-1, 1):
        p.fill(p.ellipse(side * 0.014, 0.096, 0.007, 0.004, soft=0.003) * face_mask, skin * 0.3, 0.85)
        p.multiply(p.stroke(bezier((side * 0.022, 0.07), (side * 0.03, 0.088), (side * 0.02, 0.098)), 0.005,
                            soft=0.004) * face_mask, (0.55, 0.4, 0.35), 0.6)
    # the chin's light and the shadow under the lower lip
    p.add(p.ellipse(-0.01, 0.21, 0.035, 0.018, soft=0.015) * face_mask, (1, 0.95, 0.9), 0.06)
    p.multiply(p.ellipse(0.0, 0.18, 0.03, 0.008, soft=0.008) * face_mask, (0.7, 0.55, 0.5), 0.5)
    # age: lines at the eyes' corners, from the nose to the mouth, on the forehead
    age = face["age"]
    if age > 0.5:
        a = (age - 0.5) * 2
        line = (0.5, 0.35, 0.3)
        for side in (-1, 1):
            p.multiply(p.stroke(bezier((side * 0.04, 0.075), (side * 0.07, 0.13), (side * 0.065, 0.165)), 0.005,
                                soft=0.004) * face_mask, line, 0.6 * a)
            for k in range(3):
                p.multiply(p.stroke([(side * 0.125, -0.01 + k * 0.012), (side * 0.155, -0.02 + k * 0.016)], 0.003,
                                    soft=0.002) * face_mask, line, 0.5 * a)
            p.multiply(p.stroke(bezier((side * 0.045, 0.025), (side * 0.075, 0.04), (side * 0.105, 0.025)), 0.004,
                                soft=0.004) * face_mask, line, 0.45 * a)
        for k in range(3):
            y = -0.15 + k * 0.022
            p.multiply(p.stroke(bezier((-0.08, y), (0.0, y - 0.01), (0.08, y)), 0.004, soft=0.004) * face_mask, line,
                       0.35 * a)
    return face_mask


def eyes(p, face, e, look, face_mask):
    """Eyes, lids and brows by the expression."""
    iris = c(face["eye"])
    skin = c(face["skin"])
    stone = look == "stoned"
    open_ = e["eye"]
    for side in (-1, 1):
        cx, cy = side * 0.075, -0.005
        w = 0.036
        if open_ > 0.05:
            h_up = 0.016 * open_ + 0.002
            h_dn = 0.011 * min(open_, 1.2) + 0.002
            shape = (bezier((cx - w, cy), (cx - side * 0.004 + 0.0, cy - h_up * 2.1), (cx + w, cy - 0.002), n=20)
                     + bezier((cx + w, cy - 0.002), (cx, cy + h_dn * 2.0), (cx - w, cy), n=20)[1:])
            white = p.poly(shape, soft=0.0015)
            sclera = np.array([0.93, 0.9, 0.86]) if look != "sick" else np.array([0.9, 0.86, 0.7])
            p.fill(white, sclera)
            p.multiply(p.ellipse(cx, cy - 0.01, w, 0.012, soft=0.008) * white, (0.6, 0.55, 0.55), 0.6)
            # iris and pupil, looking a little to the viewer's left; afraid: small pupils
            ix = cx - 0.003
            ir = 0.0145
            if not stone:
                p.fill(p.ellipse(ix, cy, ir, ir, soft=0.0012) * white, iris)
                p.multiply(p.ellipse(ix, cy + 0.006, ir, ir * 0.6, soft=0.004) * white, iris * 1.6 + 0.2, 0.35)
                p.fill(p.ellipse(ix, cy, ir * 1.02, ir * 1.02, soft=0.0012) * white
                       * (1 - p.ellipse(ix, cy, ir * 0.8, ir * 0.8, soft=0.002)), iris * 0.4, 0.7)
                pr = 0.004 if look == "afraid" else 0.0065
                p.fill(p.ellipse(ix, cy, pr, pr, soft=0.0012) * white, (0.04, 0.03, 0.03))
                p.fill(p.ellipse(ix - 0.005, cy - 0.005, 0.0035, 0.003, soft=0.001) * white, (1, 1, 1), 0.9)
            # the upper lid's line and lashes, the lid's crease
            lid = bezier((cx - w * 1.05, cy + 0.001), (cx - side * 0.004, cy - h_up * 2.15), (cx + w * 1.08, cy - 0.001))
            p.fill(p.stroke(lid, 0.0065 if face["female"] else 0.005, soft=0.0015) * face_mask, skin * 0.18, 0.95)
            crease = bezier((cx - w * 0.9, cy - h_up - 0.008), (cx, cy - h_up * 2.2 - 0.012),
                            (cx + w * 0.95, cy - h_up - 0.006))
            p.multiply(p.stroke(crease, 0.004, soft=0.003) * face_mask, (0.6, 0.45, 0.4), 0.6)
            low = bezier((cx - w * 0.9, cy + 0.002), (cx, cy + h_dn * 2.1), (cx + w, cy))
            p.multiply(p.stroke(low, 0.003, soft=0.002) * face_mask, (0.6, 0.45, 0.4), 0.5)
        else:
            # shut: a curved lid line, down for asleep, a creased squeeze for hurt
            if e["squint"]:
                for k, dy in enumerate((-0.006, 0.0, 0.007)):
                    pts = bezier((cx - w, cy + dy * 0.4), (cx, cy + dy - 0.01), (cx + w, cy + dy * 0.4))
                    p.fill(p.stroke(pts, 0.006 if k == 1 else 0.0035, soft=0.002) * face_mask, skin * 0.25,
                           0.95 if k == 1 else 0.6)
                p.multiply(p.ellipse(cx + side * 0.04, cy, 0.016, 0.012, soft=0.008) * face_mask, (0.6, 0.45, 0.4), 0.6)
            else:
                pts = bezier((cx - w, cy - 0.001), (cx, cy + 0.012), (cx + w, cy - 0.001))
                p.fill(p.stroke(pts, 0.006, soft=0.0018) * face_mask, skin * 0.22, 0.95)
                p.multiply(p.stroke(bezier((cx - w * 0.9, cy - 0.012), (cx, cy - 0.022), (cx + w, cy - 0.01)), 0.004,
                                    soft=0.003) * face_mask, (0.6, 0.45, 0.4), 0.5)
        if look in ("sick", "dead"):
            p.multiply(p.ellipse(cx, cy + 0.02, 0.034, 0.012, soft=0.008) * face_mask, (0.55, 0.45, 0.6), 0.6)
        # the brow: a thick tapered stroke from the inner to the outer end
        bi, bo = e["brow_in"], e["brow_out"]
        thick = 0.011 * face["brow"]
        inner = (side * 0.03, -0.045 + bi)
        mid = (side * 0.075, -0.062 + (bi + bo) * 0.4 - (0.004 if open_ > 1.1 else 0))
        outer = (side * 0.118, -0.047 + bo)
        hair = c(face["hair"]) if face["hair_style"] not in ("hidden",) else c(face["hair"])
        if face["hair_style"] == "bald":
            hair = c("#8a8078")
        brow_col = hair * 0.75 + skin * 0.1
        pts = bezier(inner, mid, outer, n=16)
        for k in range(len(pts) - 1):  # tapered: thick at the inner end
            t = k / (len(pts) - 1)
            seg = p.stroke([pts[k], pts[k + 1]], thick * (1.0 - 0.6 * t), soft=0.0025)
            p.fill(seg * face_mask, brow_col, 0.9)
        if bi > 0.01:  # a frown: creases between the brows
            p.multiply(p.stroke([(side * 0.01, -0.06), (side * 0.016, -0.035)], 0.004, soft=0.003) * face_mask,
                       (0.6, 0.45, 0.4), 0.7)
        if bi < -0.015:  # raised: forehead lines
            p.multiply(p.stroke(bezier((side * 0.02, -0.1), (side * 0.05, -0.11), (side * 0.08, -0.1)), 0.004,
                                soft=0.003) * face_mask, (0.65, 0.5, 0.45), 0.4)


def mouth(p, face, e, look, face_mask):
    skin = c(face["skin"])
    lip = skin * np.array([0.82, 0.55, 0.52]) if not face["female"] else skin * np.array([0.85, 0.48, 0.48])
    if look in ("dead", "sick"):
        lip = skin * np.array([0.7, 0.62, 0.7])
    cy = 0.148
    w = 0.05 if e["open"] < 0.3 else 0.045
    curve = e["curve"] * 0.012
    op = e["open"] * 0.03
    left, right = (-w, cy - curve), (w, cy - curve)
    if op > 0.002:
        top = bezier(left, (0.0, cy - op * 0.6 - 0.004), right)
        bot = bezier(right, (0.0, cy + op * 1.4 + curve * 1.5), left)
        hole = p.poly(top + bot[1:], soft=0.002)
        p.fill(hole * face_mask, (0.2, 0.06, 0.05))
        if e["teeth"]:
            teeth = p.poly(bezier(left, (0.0, cy - op * 0.6 - 0.002), right) +
                           bezier(right, (0.0, cy + op * 0.5), left)[1:], soft=0.0015) * hole
            p.fill(teeth, (0.9, 0.86, 0.78))
            p.multiply(p.stroke([(-w, cy), (w, cy)], 0.002, soft=0.001) * teeth, (0.6, 0.55, 0.5), 0.6)
        p.fill(p.stroke(top, 0.009, soft=0.002) * face_mask, lip)
        p.fill(p.stroke(bot, 0.011, soft=0.002) * face_mask, lip * 1.08)
    else:
        upper = p.poly(bezier(left, (-0.02, cy - 0.016), (0.0, cy - 0.011)) + bezier((0.0, cy - 0.011),
                       (0.02, cy - 0.016), right)[1:] + bezier(right, (0.0, cy + curve * 1.0), left)[1:], soft=0.002)
        lower = p.poly(bezier(left, (0.0, cy + curve * 1.0), right) + bezier(right, (0.0, cy + 0.024), left)[1:],
                       soft=0.002)
        p.fill(upper * face_mask, lip * 0.9)
        p.fill(lower * face_mask, lip * 1.05)
        p.add(p.ellipse(-0.008, cy + 0.011, 0.016, 0.004, soft=0.004) * face_mask, (1, 0.9, 0.9), 0.15)
        p.fill(p.stroke(bezier(left, (0.0, cy + curve * 1.0), right), 0.004, soft=0.0015) * face_mask,
               skin * 0.25, 0.9)
        for x in (left, right):
            p.multiply(p.ellipse(x[0], x[1], 0.006, 0.004, soft=0.003) * face_mask, (0.5, 0.35, 0.3), 0.6)


def front_hair(p, face, seed):
    """Hair over the cranium: its style's cap and fringe, strand-textured, a sheen on the crown."""
    style = face["hair_style"]
    if style in ("hidden",):
        return
    hair = c(face["hair"])
    lu, lv = p.local()
    rx = 0.205 * face["width"]
    if style == "bald":  # a fringe of hair round the back of the head above the ears
        for side in (-1, 1):
            m = p.poly([(side * (rx - 0.01), -0.11), (side * (rx + 0.015), -0.08), (side * (rx + 0.012), 0.03),
                        (side * (rx - 0.012), 0.0), (side * (rx - 0.02), -0.06)], soft=0.006)
            s = strands(seed + 30 + side, along=0.02, across=0.002, angle=side * 20)
            p.fill(m, shade(hair, np.clip(0.5 + s * 0.4, 0, 1), (0.8, 0.8, 0.8)), 0.95)
        # a sheen on the scalp
        p.add(p.ellipse(-0.06, -0.21, 0.05, 0.03, rot=-20, soft=0.02), (1, 0.95, 0.9), 0.18)
        return
    if style == "curls":
        cap = p.poly([(-rx - 0.012, -0.03)] + [(math.cos(t) * (rx + 0.022), -0.045 + math.sin(t) * 0.28)
                                             for t in np.linspace(math.pi, 2 * math.pi, 30)] +
                     [(rx + 0.012, -0.03), (rx - 0.01, -0.07), (0.07, -0.135), (0.0, -0.14), (-0.07, -0.135),
                      (-rx + 0.01, -0.07)], soft=0.004)
        light, _ = lit(lu, lv + 0.12, rx + 0.03, 0.2)
        curls = noise(seed + 40, 0.004)
        curls = np.sin(curls * 9.0) * 0.5 + 0.5
        p.fill(cap, shade(hair, np.clip(light * 0.5 + curls * 0.5, 0, 1), (0.9, 0.85, 0.85), lo=0.5, hi=2.6))
        return
    # a cap of hair to the hairline, its parting on the viewer's left
    if style == "short":
        hairline = [(rx + 0.008, -0.03), (rx - 0.012, -0.09), (0.1, -0.135), (0.0, -0.145), (-0.08, -0.15),
                    (-rx + 0.012, -0.085), (-rx - 0.008, -0.03)]
        top_r = 0.30
    elif style == "bun":
        hairline = [(rx + 0.005, 0.0), (rx - 0.01, -0.09), (0.08, -0.15), (0.0, -0.16), (-0.08, -0.15),
                    (-rx + 0.01, -0.09), (-rx - 0.005, 0.0)]
        top_r = 0.3
    else:  # long, braids: a centre parting, the hair down over the temples
        hairline = [(rx + 0.02, 0.06), (rx - 0.005, -0.04), (0.1, -0.13), (0.01, -0.16), (-0.1, -0.13),
                    (-rx + 0.005, -0.04), (-rx - 0.02, 0.06)]
        top_r = 0.3
    crown = [(math.cos(t) * (rx + 0.018), -0.03 + math.sin(t) * top_r) for t in np.linspace(math.pi, 2 * math.pi, 30)]
    cap = p.poly([hairline[-1]] + crown + hairline, soft=0.004)
    light, _ = lit(lu + 0.02, lv + 0.1, rx + 0.03, 0.26)
    s_l = strands(seed + 50, along=0.05, across=0.0022, angle=35)
    s_r = strands(seed + 51, along=0.05, across=0.0022, angle=-35)
    s = np.where(lu < -0.02, s_l, s_r)
    sheen = np.exp(-(((lu + 0.05) / 0.08) ** 2 + ((lv + 0.2) / 0.04) ** 2))
    col = shade(hair, np.clip(light * 0.6 + 0.1 + s * 0.3, 0, 1), (0.8, 0.7, 0.7), lo=0.35, hi=1.25)
    col = col + (sheen * 0.25)[..., None]
    p.fill(cap, col)
    if style == "bun":
        bun = p.ellipse(0.0, -0.31, 0.085, 0.06, soft=0.004)
        bl, _ = lit(lu, lv + 0.31, 0.09, 0.07)
        sb = strands(seed + 52, along=0.02, across=0.002, angle=80)
        p.fill(bun, shade(hair, np.clip(bl * 0.7 + 0.15 + sb * 0.3, 0, 1), (0.8, 0.7, 0.7), lo=0.35, hi=1.2))
    if style == "long":  # locks over the shoulders in front
        for side in (-1, 1):
            outer_edge = bezier((side * (rx + 0.03), -0.02), (side * (rx + 0.07), 0.18), (side * (rx + 0.05), 0.4))
            inner_edge = bezier((side * (rx - 0.005), 0.4), (side * (rx - 0.005), 0.2), (side * (rx - 0.025), 0.0))
            lock = p.poly(outer_edge + [(side * (rx + 0.02), 0.43)] + inner_edge, soft=0.007)
            ll, _ = lit(lu - side * (rx + 0.02), lv - 0.15, 0.05, 0.3)
            p.fill(lock, shade(hair, np.clip(ll * 0.6 + 0.15 + strands(seed + 53 + side) * 0.3, 0, 1),
                               (0.8, 0.7, 0.7), lo=0.35, hi=1.2))
    if style == "braids":
        for side in (-1, 1):
            for k in range(7):
                y = 0.04 + k * 0.045
                x = side * (rx + 0.01 + k * 0.006)
                knot = p.ellipse(x, y, 0.028, 0.026, rot=side * 30, soft=0.003)
                kl, _ = lit(lu - x, lv - y, 0.03, 0.03)
                p.fill(knot, shade(hair, np.clip(kl * 0.8 + 0.1, 0, 1), (0.8, 0.6, 0.6), lo=0.35, hi=1.2))
                p.multiply(p.stroke([(x - 0.02 * side, y + 0.02), (x + 0.02 * side, y - 0.005)], 0.003, soft=0.002)
                           * knot, (0.4, 0.3, 0.3), 0.6)
            tie = p.ellipse(side * (rx + 0.054), 0.36, 0.018, 0.008, soft=0.002)
            p.fill(tie, c(face["trim"]))


def beard(p, face, e, seed):
    kind = face["beard"]
    if kind is None:
        return
    hair = c(face["hair"])
    rx = 0.205 * face["width"]
    lu, lv = p.local()
    cy = 0.148
    op = e["open"] * 0.03
    jaw = [pt for pt in face_outline(face, scale=1.0) if pt[1] > 0.02]
    if kind == "stubble":
        m = p.poly(jaw + [(-rx * 0.9, 0.02), (-0.06, 0.12), (-0.03, 0.115), (0.03, 0.115), (0.06, 0.12),
                          (rx * 0.9, 0.02)], soft=0.02)
        dots = (noise(seed + 60, 0.0015) > 0.15).astype(np.float32)
        p.fill(m * 0.14, hair * 0.7)
        p.fill(m * dots * 0.15, hair * 0.5)
        return
    if kind == "long":
        bottom = [(rx * 0.75, 0.2), (0.12, 0.38), (0.05, 0.5), (0.0, 0.52), (-0.05, 0.5), (-0.12, 0.38),
                  (-rx * 0.75, 0.2)]
    else:
        bottom = [(rx * 0.85, 0.18), (0.1, 0.29), (0.0, 0.31), (-0.1, 0.29), (-rx * 0.85, 0.18)]
    shape = ([(rx + 0.008, -0.02), (rx + 0.01, 0.1)] + bottom + [(-rx - 0.01, 0.1), (-rx - 0.008, -0.02),
             (-rx + 0.03, -0.02), (-0.07, 0.11), (-0.03, 0.11), (0.03, 0.11), (0.07, 0.11), (rx - 0.03, -0.02)])
    m = p.poly(shape, soft=0.005)
    # the mouth's hole through it
    m *= 1 - p.ellipse(0.0, cy + 0.006 + op * 0.4, 0.05, 0.016 + op, soft=0.004)
    light, _ = lit(lu + 0.02, lv - 0.2, rx + 0.02, 0.3)
    s = strands(seed + 61, along=0.035, across=0.0022)
    col = shade(hair, np.clip(light * 0.6 + 0.15 + s * 0.35, 0, 1), (0.8, 0.7, 0.7), lo=0.35, hi=1.2)
    p.fill(m, col)
    # the moustache over the upper lip
    must = p.poly([(-0.075, cy + 0.02), (-0.06, cy - 0.01), (-0.02, cy - 0.028), (0.0, cy - 0.022), (0.02, cy - 0.028),
                   (0.06, cy - 0.01), (0.075, cy + 0.02), (0.04, cy), (0.0, cy - 0.005), (-0.04, cy)], soft=0.003)
    s2 = strands(seed + 62, along=0.012, across=0.0018, angle=60)
    p.fill(must, shade(hair, np.clip(light * 0.6 + 0.1 + s2 * 0.35, 0, 1), (0.8, 0.7, 0.7), lo=0.35, hi=1.15))


def extras(p, face, look, face_mask, seed):
    skin = c(face["skin"])
    if face.get("freckles"):
        rng = np.random.default_rng(seed + 70)
        for _ in range(40):
            x, y = rng.normal(0, 0.06), rng.normal(0.06, 0.025)
            p.fill(p.ellipse(x, y, 0.0035, 0.003, soft=0.0015) * face_mask, skin * 0.65, 0.5)
    scar = face.get("scar")
    if scar == "eye":
        pts = [(0.05, -0.11), (0.075, -0.05), (0.1, 0.03), (0.11, 0.07)]
    elif scar == "cheek":
        pts = [(-0.14, 0.03), (-0.11, 0.07), (-0.08, 0.1)]
    else:
        pts = None
    if pts:
        p.fill(p.stroke(pts, 0.009, soft=0.003) * face_mask, skin * np.array([1.1, 0.75, 0.75]), 0.8)
        p.multiply(p.stroke(pts, 0.003, soft=0.002) * face_mask, (0.55, 0.35, 0.35), 0.8)
        for k in range(len(pts) - 1):  # stitches
            (x0, y0), (x1, y1) = pts[k], pts[k + 1]
            mx, my = (x0 + x1) / 2, (y0 + y1) / 2
            dx, dy = y1 - y0, -(x1 - x0)
            ln = math.hypot(dx, dy) or 1
            dx, dy = dx / ln * 0.009, dy / ln * 0.009
            p.multiply(p.stroke([(mx - dx, my - dy), (mx + dx, my + dy)], 0.002, soft=0.001) * face_mask,
                       (0.6, 0.4, 0.4), 0.6)


def headgear(p, face, seed):
    kind = face.get("headgear")
    rx = 0.205 * face["width"]
    lu, lv = p.local()
    if kind == "helmet":
        steel = c("#9aa0a8")
        dome = [(math.cos(t) * (rx + 0.03), -0.06 + math.sin(t) * 0.27) for t in np.linspace(math.pi, 2 * math.pi, 40)]
        m = p.poly(dome + [(rx + 0.03, -0.04), (-rx - 0.03, -0.04)], soft=0.003)
        light, _ = lit(lu, lv + 0.1, rx + 0.04, 0.3, light=(-0.6, -0.7, 0.5))
        spec = light**12
        col = shade(steel, np.clip(light * 0.9, 0, 1), (0.6, 0.7, 0.9), lo=0.25, hi=1.1)
        col = col + spec[..., None] * 0.6
        brushed = noise(seed + 80, 0.002, sx=8, sy=1) * 0.04
        col = col * (1 + brushed)[..., None]
        p.fill(m, col)
        # the rim band with rivets, the nasal bar
        band = p.poly([(-rx - 0.035, -0.09), (rx + 0.035, -0.09), (rx + 0.035, -0.045), (-rx - 0.035, -0.045)],
                      soft=0.002)
        bl, _ = lit(lu, lv + 0.07, rx + 0.05, 0.12)
        p.fill(band, shade(c("#7a6a50"), np.clip(bl * 0.9, 0, 1), (0.7, 0.7, 0.8), lo=0.3, hi=1.2))
        for k in range(-3, 4):
            x = k * 0.055
            p.fill(p.ellipse(x, -0.068, 0.007, 0.007, soft=0.0015), (0.85, 0.8, 0.65))
        nasal = p.poly([(-0.014, -0.09), (0.014, -0.09), (0.011, 0.065), (-0.011, 0.065)], soft=0.002)
        nl = np.clip(0.7 - (lu + 0.004) * 30, 0.1, 1)
        p.fill(nasal, shade(steel, nl, (0.6, 0.7, 0.9), lo=0.3, hi=1.1))
        p.multiply(p.stroke([(0.018, -0.03), (0.018, 0.07)], 0.01, soft=0.006), (0.5, 0.45, 0.45), 0.5)
        p.add(p.ellipse(-0.08, -0.2, 0.04, 0.025, rot=-25, soft=0.012), (1, 1, 1), 0.25)
    elif kind in ("scarf", "hood"):
        cloth = c(face["scarf"] if kind == "scarf" else face["hood"])
        if kind == "scarf":
            top = [(math.cos(t) * (rx + 0.045), -0.07 + math.sin(t) * 0.30) for t in np.linspace(math.pi, 2 * math.pi, 40)]
            m = p.poly([(-rx - 0.03, 0.03)] + top + [(rx + 0.03, 0.03), (rx - 0.01, -0.06), (0.06, -0.13),
                                                    (-0.06, -0.13), (-rx + 0.01, -0.06)], soft=0.003)
            light, _ = lit(lu, lv + 0.12, rx + 0.06, 0.3)
            folds = np.sin((lu * 1.0 + lv * 0.6) * 90 + noise(seed + 81, 0.02) * 3) * 0.5 + 0.5
            col = shade(cloth, np.clip(light * 0.7 + folds * 0.3, 0, 1), (0.7, 0.6, 0.7), lo=0.35, hi=1.15)
            p.fill(m, col)
            # a band of pattern along the brow
            band = p.stroke(bezier((-rx + 0.005, -0.06), (0.0, -0.17), (rx - 0.005, -0.06)), 0.03, soft=0.002)
            pat = (np.sin(lu * 260) > 0.2).astype(np.float32)
            p.fill(band, c(face["trim"]) * 0.9)
            p.fill(band * pat, c(face["cloth"]) * 0.9, 0.8)
            # a knot at the side
            p.fill(p.ellipse(rx + 0.03, -0.17, 0.04, 0.03, rot=30, soft=0.003),
                   shade(cloth, np.clip(lit(lu - rx - 0.03, lv + 0.17, 0.05, 0.04)[0], 0, 1), (0.7, 0.6, 0.7),
                         lo=0.35, hi=1.15))
        else:  # the hood: round the face, over the shoulders, dark inside
            outer = [(math.cos(t) * (rx + 0.09), -0.03 + math.sin(t) * 0.35) for t in np.linspace(math.pi, 2 * math.pi, 40)]
            m = p.poly([(-rx - 0.2, 0.42)] + [(-rx - 0.09, 0.15)] + outer + [(rx + 0.09, 0.15), (rx + 0.2, 0.42),
                                                                           (0.12, 0.42), (rx + 0.02, 0.2)] +
                       [(math.cos(t) * (rx + 0.025), -0.02 + math.sin(t) * 0.24)
                        for t in np.linspace(2 * math.pi, math.pi, 30)] + [(-rx - 0.02, 0.2), (-0.12, 0.42)],
                       soft=0.004)
            light, _ = lit(lu + 0.02, lv + 0.05, rx + 0.12, 0.4)
            folds = noise(seed + 82, 0.006, sx=1, sy=3) * 0.2
            col = shade(cloth, np.clip(light * 0.85 + folds + 0.05, 0, 1), (0.7, 0.75, 0.8), lo=0.3, hi=1.2)
            p.fill(m, col)
            edge = [(math.cos(t) * (rx + 0.03), -0.02 + math.sin(t) * 0.245) for t in np.linspace(math.pi, 2 * math.pi, 30)]
            p.multiply(p.stroke(edge, 0.012, soft=0.006), (0.4, 0.4, 0.4), 0.5)
    if face.get("earrings"):
        for side in (-1, 1):
            x = side * rx * 1.0
            ring = p.stroke([(x + 0.012 * math.cos(t), 0.11 + 0.016 * math.sin(t))
                             for t in np.linspace(0, 2 * math.pi, 24)], 0.005, soft=0.0015)
            p.fill(ring, (0.85, 0.65, 0.2))
            p.add(p.ellipse(x - 0.008, 0.1, 0.003, 0.003, soft=0.002), (1, 1, 0.8), 0.5)


def hood_back(p, face):
    """The hood's dark inside behind the head."""
    if face.get("headgear") != "hood":
        return
    rx = 0.205 * face["width"]
    m = p.poly([(math.cos(t) * (rx + 0.06), -0.02 + math.sin(t) * 0.33) for t in np.linspace(0, 2 * math.pi, 60)],
               soft=0.01)
    p.fill(m, c(face["hood"]) * 0.18)


# ---------------------------------------------------------------- the expressions' finish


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


def sweat(p, face_mask):
    for x, y in ((-0.13, -0.11), (0.14, -0.06), (0.11, -0.14)):
        drop = p.poly([(x, y - 0.018)] + [(x + 0.008 * math.cos(t), y + 0.008 * math.sin(t))
                                          for t in np.linspace(0, math.pi, 12)], soft=0.0015)
        p.fill(drop, (0.75, 0.85, 0.9), 0.7)
        p.add(p.ellipse(x - 0.003, y + 0.001, 0.002, 0.003, soft=0.001), (1, 1, 1), 0.7)


def cut(p, face_mask):
    """A fresh cut for the hurt face."""
    pts = [(-0.13, -0.1), (-0.09, -0.08), (-0.06, -0.075)]
    p.fill(p.stroke(pts, 0.006, soft=0.002) * face_mask, (0.6, 0.05, 0.04), 0.9)
    p.fill(p.stroke([(-0.095, -0.078), (-0.1, -0.03)], 0.004, soft=0.002) * face_mask, (0.6, 0.05, 0.04), 0.7)


# ---------------------------------------------------------------- one portrait


def paint(n, look):
    face = FACES[n]
    e = EXPRESSION_LOOK[look]
    seed = 1000 + n * 37
    p = Painter()
    backdrop(p, face, look, seed)
    tilt = e["tilt"] * (1 if n % 2 == 0 else -1)
    base = (0.5, 0.49)  # the head's origin (between the eyes), untilted
    pivot = (base[0], base[1] + 0.31 * ZOOM)
    # the head turns about the neck: its origin placed around the pivot
    ca, sa = math.cos(math.radians(tilt)), math.sin(math.radians(tilt))
    hx, hy = 0.0, -0.31 * ZOOM
    origin = (pivot[0] + hx * ca - hy * sa, pivot[1] + hx * sa + hy * ca)
    p.at(origin, tilt)
    hood_back(p, face)
    back_hair(p, face, seed)
    body(p, face, seed, (base[0], base[1] + 0.06 * ZOOM))
    p.at(origin, tilt)
    tint = np.ones(3, np.float32)
    if look == "sick":
        tint = np.array([0.84, 0.95, 0.78], np.float32)
    elif look == "afraid":
        tint = np.array([1.02, 1.0, 0.98], np.float32)
    elif look == "dead":
        tint = np.array([0.85, 0.9, 0.95], np.float32)
    face_mask = head(p, face, look, seed, tint)
    face_c = dict(face, skin="#%02x%02x%02x" % tuple(int(min(1, v) * 255) for v in c(face["skin"]) * tint))
    extras(p, face_c, look, face_mask, seed)
    eyes(p, face_c, e, look, face_mask)
    mouth(p, face_c, e, look, face_mask)
    beard(p, face_c, e, seed)
    front_hair(p, face_c, seed)
    headgear(p, face_c, seed)
    if look == "hurt":
        cut(p, face_mask)
    if look in ("sick", "afraid"):
        sweat(p, face_mask)
    finish(p, face, look, seed)
    img = Image.fromarray((np.clip(p.img, 0, 1) * 255 + 0.5).astype(np.uint8), "RGB")
    img = img.resize((SIZE, SIZE), Image.LANCZOS)
    return img.filter(ImageFilter.UnsharpMask(radius=1.0, percent=40, threshold=2))


def sheet(pictures, path):
    """A contact sheet: a row a portrait, a column an expression; on the right, neutral at the bar's size."""
    small = 96
    rows = len(pictures)
    cols = len(EXPRESSIONS)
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
    ap.add_argument("--looks", help="expressions, comma separated (default all)")
    ap.add_argument("--sheet", help="also write a contact sheet here")
    ap.add_argument("--no-write", action="store_true", help="only the sheet")
    args = ap.parse_args()
    which = [int(x) for x in args.only.split(",")] if args.only else range(len(FACES))
    looks = args.looks.split(",") if args.looks else EXPRESSIONS
    pictures = []
    for n in which:
        row = []
        for look in looks:
            pic = paint(n, look)
            row.append(pic)
            if not args.no_write:
                d = os.path.join(OUT, str(n))
                os.makedirs(d, exist_ok=True)
                pic.save(os.path.join(d, f"{look}.png"), optimize=True)
        pictures.append(row)
        print(f"portrait {n}: {', '.join(looks)}")
    if args.sheet:
        sheet(pictures, args.sheet)


if __name__ == "__main__":
    main()
