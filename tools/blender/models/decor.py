"""Procedural corridor decorations: fifteen static props scattered along the back wall of empty floor cells, plus the
wall torch (placed separately by the engine, see scatterTorches in src/level/decor_scatter.cpp) and the coffins of the mummy (only at mummy spawn tiles) and the mummy priest (`coffin_large`).

    MCP:  p = ".../tools/blender/models/decor.py"; g = {"__file__": p, "__name__": "decor"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"]()
    CLI:  blender -b --python tools/blender/models/decor.py -- [--export] [--review out.png] [--only web,sand]

Blender space: Z up, 1 unit = 1 tile (the engine draws them at glScale 40 without Centrify, so real sizes
survive). Origin = floor level, horizontal centre of the tile, on the back wall plane; props extend
towards -Y (the camera). The spiderweb is modelled in the upper left corner (x = -0.5, z = 1); the engine
mirrors it for the right corner. The player is ~0.37 tall.

Textures: one 512 PNG per prop (media/textures/decorations/decor_<name>.png) with the lighting baked in (a sun from the
camera side and above, plus ambient occlusion). The engine draws the props textured only, without the toon
pass: they never turn relative to the camera, and the toon ramp would wash out dark details (eye sockets, charcoal).
"""

import importlib
import math
import os
import random
import sys

import bpy
from mathutils import Euler
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402

importlib.reload(common)
from common import REPO, Builder, cone, ellipsoid, lathe, orient, perp, smoothstep, transform, tube  # noqa: E402

COLL = "decor_new"
PROPS = ["web", "pottery", "canopic", "rubble", "sand", "skeleton", "brazier", "lamp", "scrolls", "ushabti", "cat", "jackal", "osiris",
         "thoth_ibis_standing", "thoth_ibis_seated", "thoth_baboon_seated", "thoth_baboon_standing", "sarcophagus", "torch", "coffin",
         "coffin_large", "water_reeds", "water_weed", "water_pads", "water_lotus", "stargate", "stargate_track", "stargate_chevron",
         "dial_device", "shrine_isis", "shrine_montu", "shrine_ptah", "shrine_amun", "shrine_serket", "scales",
         "heap_sand", "heap_guano", "heap_web", "heap_reeds", "heap_ash", "heap_linen", "heap_feathers"]
WATER_PROPS = {"water_reeds", "water_weed", "water_pads", "water_lotus"}  # stand in a basin (BASIN_Z), see build_env
TEX_SIZE = 512
TEX_SIZES = {"stargate": 1024}  # the props larger than the rest
UNLIT = {"stargate_chevron"}  # glowing: baked as its colours, no light (the engine adds it on in its glow)
# Enlargement per prop so it reads next to the player (~0.5 tile tall in game).
# Kept inside x = +-0.42 and y >= -0.43 (the player walks at y = -0.5); the engine's DECOR_JITTER uses the slack.
PROP_SCALE = {"web": 1.2, "pottery": 1.4, "canopic": 1.5, "rubble": 1.3, "skeleton": 1.2, "brazier": 1.35, "lamp": 1.9, "scrolls": 1.6,
              "ushabti": 1.9, "cat": 1.3, "jackal": 1.3, "osiris": 1.4,
              "thoth_ibis_standing": 1.4, "thoth_ibis_seated": 1.4, "thoth_baboon_seated": 1.4, "thoth_baboon_standing": 1.4,
              "sarcophagus": 1.3, "shrine_isis": 1.35,
              "shrine_montu": 1.35, "shrine_ptah": 1.35, "shrine_amun": 1.35, "shrine_serket": 1.35, "scales": 1.35}
# Not enlarged (exact tile units): coffin (the mummy's, placed by the engine at mummy spawn tiles, see mummy.py COFFIN) and
# coffin_large (the mummy priest's, see mummy_priest.py).
SCALE_PIVOT = {"web": (-0.5, 0.0, 1.0)}  # the web grows out of its corner
SPACING = 1.2  # props are spread along X in the scene (bake/review only; export is at the origin)

COL = {
    "silk": (0.82, 0.82, 0.78),
    "spider": (0.03, 0.025, 0.02),
    "terracotta": (0.42, 0.14, 0.06),
    "terracotta_dark": (0.20, 0.07, 0.03),
    "ochre": (0.62, 0.40, 0.12),
    "black": (0.015, 0.01, 0.008),
    "alabaster": (0.80, 0.74, 0.58),
    "lid": (0.70, 0.60, 0.42),
    "blue": (0.04, 0.16, 0.45),
    "sandstone": (0.55, 0.42, 0.25),
    "sandstone_dark": (0.36, 0.26, 0.14),
    "sand": (0.72, 0.56, 0.32),
    "bone": (0.74, 0.68, 0.52),
    "bone_dark": (0.40, 0.34, 0.22),
    "bronze": (0.32, 0.19, 0.07),
    "verdigris": (0.12, 0.30, 0.22),
    "char": (0.03, 0.025, 0.02),
    "ember": (0.35, 0.08, 0.02),
    "wood": (0.30, 0.18, 0.08),
    "ash": (0.36, 0.34, 0.31),
    "papyrus": (0.76, 0.63, 0.38),
    "papyrus_dark": (0.46, 0.34, 0.16),
    "ink": (0.05, 0.04, 0.03),
    "reed": (0.52, 0.40, 0.17),
    "reed_dark": (0.30, 0.21, 0.08),
    "faience": (0.05, 0.40, 0.38),
    "red": (0.42, 0.05, 0.03),
    "date": (0.16, 0.06, 0.03),
    "bread": (0.60, 0.38, 0.15),
    "gold": (0.85, 0.58, 0.10),
    "iron": (0.07, 0.065, 0.06),
    "pitch": (0.05, 0.035, 0.02),
    "linen_burnt": (0.26, 0.17, 0.09),
    "limestone": (0.70, 0.64, 0.51),
    "limestone_fresh": (0.86, 0.82, 0.71),
    "osiris_green": (0.10, 0.28, 0.15),
    "paint_red": (0.50, 0.20, 0.12),
    "paint_blue": (0.18, 0.30, 0.44),
    "eye_white": (0.84, 0.80, 0.70),
    "linen_mummy": (0.55, 0.47, 0.33),
    "linen_mummy_dark": (0.33, 0.26, 0.16),
    "coffin": (0.34, 0.19, 0.08),
    "coffin_dark": (0.22, 0.12, 0.05),
    "coffin_yellow": (0.70, 0.53, 0.17),
    "coffin_black": (0.032, 0.025, 0.020),
    "coffin_black_hi": (0.075, 0.052, 0.034),
    "papyrus_green": (0.22, 0.36, 0.09),
    "papyrus_pale": (0.50, 0.55, 0.20),
    "sheath": (0.42, 0.33, 0.13),
    "weed": (0.10, 0.26, 0.10),
    "weed_dark": (0.04, 0.14, 0.07),
    "pad": (0.10, 0.30, 0.08),
    "pad_vein": (0.20, 0.42, 0.12),
    "lotus_blue": (0.30, 0.42, 0.85),
    "lotus_pale": (0.72, 0.78, 0.95),
    "lotus_gold": (0.90, 0.68, 0.10),
    "gate": (0.46, 0.45, 0.44),
    "gate_dark": (0.20, 0.20, 0.21),
    "gate_light": (0.66, 0.64, 0.60),
    "glyph": (0.80, 0.72, 0.52),
    "chevron_dark": (0.30, 0.08, 0.03),
    "chevron_lit": (1.0, 0.50, 0.12),
    "chevron_core": (1.0, 0.86, 0.55),
    "dome": (0.60, 0.05, 0.03),
    "wall_montu": (0.46, 0.10, 0.06),
    "wall_ptah": (0.10, 0.32, 0.17),
    "wall_amun": (0.70, 0.50, 0.14),
    "wall_serket": (0.07, 0.055, 0.045),
    "skin_male": (0.48, 0.22, 0.10),
    "falcon": (0.26, 0.18, 0.09),
    "falcon_light": (0.72, 0.64, 0.50),
    "ptah_green": (0.18, 0.48, 0.26),
    "lapis": (0.06, 0.14, 0.52),
    "amun_blue": (0.12, 0.26, 0.66),
    "guano": (0.20, 0.16, 0.12),
    "guano_light": (0.42, 0.38, 0.30),
    "ash_light": (0.55, 0.53, 0.50),
    "feather": (0.90, 0.88, 0.82),
    "feather_shade": (0.68, 0.66, 0.60),
    "linen_fresh": (0.78, 0.72, 0.58),
}


def stripes(axis, period, bands, interp="CONSTANT"):
    return ("stripes", axis, period, bands, interp)


def materials():
    specs = {
        "silk": ("solid", "silk"),
        "spider": ("solid", "spider"),
        "clay": ("solid", "terracotta"),
        "clay_in": ("solid", "terracotta_dark"),
        "clay_band": stripes("v", 0.012, [(1, "black"), (2, "ochre"), (1, "black"), (3, "terracotta")]),
        "alabaster": ("solid", "alabaster"),
        "alabaster_band": stripes("v", 0.01, [(1, "blue"), (1, "alabaster"), (1, "blue")]),
        "lid": ("solid", "lid"),
        "wig": stripes("u", 1 / 16, [(1, "blue"), (1, "gold")]),
        "black": ("solid", "black"),
        "stone": ("solid", "sandstone"),
        "stone_dark": ("solid", "sandstone_dark"),
        "sand": ("solid", "sand"),
        "bone": ("solid", "bone"),
        "bone_dark": ("solid", "bone_dark"),
        "bronze": stripes("v", 0.03, [(3, "bronze"), (1, "verdigris")], "LINEAR"),
        "char": stripes("u", 1 / 7, [(3, "char"), (1, "ember")], "LINEAR"),
        "bronze_plain": ("solid", "bronze"),
        "wood": stripes("u", 1 / 9, [(2, "wood"), (1, "reed_dark")], "LINEAR"),
        "ash": ("solid", "ash"),
        "papyrus": stripes("u", 1 / 10, [(4, "papyrus"), (1, "papyrus_dark")], "LINEAR"),
        "papyrus_ink": stripes("v", 0.014, [(1, "ink"), (2, "papyrus"), (1, "papyrus")]),
        "red": ("solid", "red"),
        "reed": stripes("v", 0.008, [(1, "reed"), (1, "reed_dark")], "LINEAR"),
        "faience": stripes("v", 0.009, [(3, "faience"), (1, "ink")]),
        "date": ("solid", "date"),
        "bread": ("solid", "bread"),
        "iron": ("solid", "iron"),
        "pitch": ("solid", "pitch"),
        "linen": stripes("v", 0.012, [(2, "linen_burnt"), (1, "pitch")], "LINEAR"),
        "limestone": ("solid", "limestone"),
        "limestone_fresh": ("solid", "limestone_fresh"),
        "gold": ("solid", "gold"),
        "osiris_green": ("solid", "osiris_green"),
        "regalia": stripes("v", 0.008, [(1, "gold"), (1, "blue")]),
        "paint_red": ("solid", "paint_red"),
        "paint_blue": ("solid", "paint_blue"),
        "plume": stripes("v", 0.01, [(3, "limestone"), (1, "ochre")], "LINEAR"),
        "mane": ("solid", "ochre"),
        "mane_stone": stripes("v", 0.005, [(2, "sandstone"), (1, "sandstone_dark")], "LINEAR"),
        "thoth_wig": stripes("u", 1 / 12, [(1, "paint_blue"), (1, "limestone")]),
        "kilt": stripes("u", 1 / 14, [(2, "eye_white"), (1, "limestone")]),
        "collar": stripes("v", 0.004, [(1, "paint_blue"), (1, "gold"), (1, "paint_red")]),
        "palette": stripes("u", 1 / 6, [(3, "limestone_fresh"), (1, "ink")]),
        "eye_white": ("solid", "eye_white"),
        "wrap": stripes("v", 0.011, [(3, "linen_mummy"), (1, "linen_mummy_dark")], "LINEAR"),
        "wrap_plain": ("solid", "linen_mummy"),
        "coffin": stripes("v", 0.02, [(3, "coffin"), (1, "coffin_dark")], "LINEAR"),
        "coffin_band": stripes("u", 0.008, [(2, "coffin_yellow"), (1, "ink")]),
        "coffin_yellow": ("solid", "coffin_yellow"),
        "coffin_dark": ("solid", "coffin_dark"),
        "coffin_black": stripes("v", 0.02, [(3, "coffin_black"), (1, "coffin_black_hi")], "LINEAR"),
        "coffin_gilt": stripes("u", 0.008, [(2, "gold"), (1, "ink")]),
        "stem": stripes("v", 0.05, [(3, "papyrus_green"), (1, "pad")], "LINEAR"),
        "sheath": ("solid", "sheath"),
        "umbel": stripes("v", 0.04, [(1, "papyrus_green"), (2, "papyrus_pale")], "LINEAR"),
        "weed": stripes("v", 0.06, [(2, "weed"), (1, "pad_vein")], "LINEAR"),
        "weed_dark": ("solid", "weed_dark"),
        "pad": stripes("u", 1 / 14, [(4, "pad"), (1, "pad_vein")], "LINEAR"),
        "sepal": ("solid", "papyrus_green"),
        "lotus": stripes("v", 0.025, [(1, "lotus_pale"), (2, "lotus_blue")], "LINEAR"),
        "bud": stripes("v", 0.03, [(1, "papyrus_green"), (2, "lotus_blue")], "LINEAR"),
        "stamen": ("solid", "lotus_gold"),
        "gate": stripes("u", 1 / 64, [(5, "gate"), (1, "gate_dark")], "LINEAR"),
        "gate_plain": ("solid", "gate"),
        "gate_dark": ("solid", "gate_dark"),
        "gate_light": ("solid", "gate_light"),
        "glyph": ("solid", "glyph"),
        "chevron_dark": ("solid", "chevron_dark"),
        "chevron_lit": ("solid", "chevron_lit"),
        "chevron_core": ("solid", "chevron_core"),
        "dome": ("solid", "dome"),
        "wall_montu": ("solid", "wall_montu"),
        "wall_ptah": ("solid", "wall_ptah"),
        "wall_amun": ("solid", "wall_amun"),
        "wall_serket": ("solid", "wall_serket"),
        "skin_male": ("solid", "skin_male"),
        "falcon": ("solid", "falcon"),
        "falcon_light": ("solid", "falcon_light"),
        "ptah_green": ("solid", "ptah_green"),
        "lapis": ("solid", "lapis"),
        "amun_blue": ("solid", "amun_blue"),
        "shroud": stripes("v", 0.01, [(3, "limestone_fresh"), (1, "eye_white")], "LINEAR"),
        "guano": ("solid", "guano"),
        "guano_lump": ("solid", "guano_light"),
        "ash_heap": ("solid", "ash"),
        "ash_light": ("solid", "ash_light"),
        "ember": stripes("u", 1 / 5, [(3, "char"), (1, "ember")], "LINEAR"),
        "feather": stripes("v", 0.02, [(3, "feather"), (1, "feather_shade")], "LINEAR"),
        "down": ("solid", "feather"),
        "quill": ("solid", "limestone"),
        "linen_heap": ("solid", "linen_fresh"),
        "plume_amun": stripes("v", 0.008, [(1, "paint_red"), (1, "gold"), (1, "lapis")]),
    }
    return {name: common.make_material("decor_" + name, spec, COL) for name, spec in specs.items()}


# ---------------------------------------------------------------- geometry helpers


def rot(x=0.0, y=0.0, z=0.0):
    return Euler((math.radians(x), math.radians(y), math.radians(z)), "XYZ").to_matrix()


def place(geo, r=None, loc=(0, 0, 0)):
    t = V(loc)
    return transform(geo, lambda v: (r @ V(v) if r else V(v)) + t)


def ground(geo, lift=0.0):
    """Shift geo so its lowest point sits at z = lift."""
    low = min(v.z for v in geo[0])
    return transform(geo, lambda v: V(v) + V((0, 0, lift - low)))


def prism(pts, h):
    """Convex polygon pts (x, y) extruded from z = 0 to z = h."""
    n = len(pts)
    verts = [V((x, y, 0.0)) for x, y in pts] + [V((x, y, h)) for x, y in pts]
    c = sum(verts, V()) / len(verts)
    raw = [list(range(n)), list(range(n, 2 * n))] + [[i, (i + 1) % n, n + (i + 1) % n, n + i] for i in range(n)]
    faces, fuv = [], []
    for f in raw:
        fc = sum((verts[i] for i in f), V()) / len(f)
        f2 = orient(verts, f, fc - c)
        faces.append(f2)
        fuv.append([(verts[i].x, verts[i].y + verts[i].z) for i in f2])
    return verts, faces, fuv


def box(sx, sy, sz):
    return place(prism([(-sx / 2, -sy / 2), (sx / 2, -sy / 2), (sx / 2, sy / 2), (-sx / 2, sy / 2)], sz), loc=(0, 0, -sz / 2))


def blob(r, seed, n=5, jitter=0.35):
    """Irregular convex-ish polygon of radius r (x, y) for shards and patches."""
    rnd = random.Random(seed)
    return [(r * (1 - jitter * rnd.random()) * math.cos(2 * math.pi * (k + 0.3 * rnd.random()) / n),
             r * (1 - jitter * rnd.random()) * math.sin(2 * math.pi * (k + 0.3 * rnd.random()) / n)) for k in range(n)]


def rod(a, b, r0, r1=None, n=8, caps=(True, True)):
    a, b = V(a), V(b)
    r1 = r0 if r1 is None else r1
    return tube([(a, r0, r0), (b, r1, r1)], sub=1, n=n, ref=perp((b - a).normalized()), caps=caps)


def curve(points, r, n=6, ref=V((0, 0, 1)), r_end=None):
    pts = [V(p) for p in points]
    r_end = r if r_end is None else r_end
    keys = [(p, r + (r_end - r) * i / (len(pts) - 1), r + (r_end - r) * i / (len(pts) - 1)) for i, p in enumerate(pts)]
    return tube(keys, sub=3, n=n, ref=ref)


def rock(c, r, seed, amp=0.22, n=9, rings=6):
    """Lumpy ellipsoid, flattened where it would go below the floor."""
    rnd = random.Random(seed)
    waves = [(V((rnd.gauss(0, 1), rnd.gauss(0, 1), rnd.gauss(0, 1))).normalized(), rnd.uniform(0, 6.28), rnd.uniform(2.0, 4.5)) for _ in range(4)]
    c = V(c)

    def fn(v):
        d = V(v) - c
        u = V((d.x / r[0], d.y / r[1], d.z / r[2]))
        un = u.normalized() if u.length > 1e-9 else V((0, 0, 1))
        k = 1 + amp * sum(math.sin(fr * un.dot(a) + ph) for a, ph, fr in waves) / len(waves)
        p = c + d * k
        p.z = max(p.z, 0.0)
        return p

    return transform(ellipsoid(c, r, n, rings), fn)


def arc_len(profile):
    vs = [0.0]
    for (r0, z0), (r1, z1) in zip(profile, profile[1:]):
        vs.append(vs[-1] + math.hypot(r1 - r0, z1 - z0))
    return vs


def revolve(b, M, profile, mats, n=16, z_mod=None, r=None, loc=(0, 0, 0), tag="body"):
    for mat, geo in lathe(profile, arc_len(profile), n, mats, z_mod).items():
        b.add(place(geo, r, loc), M[mat], "root", tag)


def revolve_geo(profile, n=16, z_mod=None):
    """Single-material lathe returned as one geo (for ground() before adding)."""
    return lathe(profile, arc_len(profile), n, ["x"] * (len(profile) - 1), z_mod)["x"]


def surface(fn, nu, nv):
    """Grid surface; fn(u, v) -> point, u should run along +x and v along +y so faces point up (+z)."""
    verts = [V(fn(i / nu, j / nv)) for j in range(nv + 1) for i in range(nu + 1)]
    faces, fuv = [], []
    for j in range(nv):
        for i in range(nu):
            a = j * (nu + 1) + i
            faces.append([a, a + 1, a + nu + 2, a + nu + 1])
            fuv.append([(i / nu, j / nv), ((i + 1) / nu, j / nv), ((i + 1) / nu, (j + 1) / nv), (i / nu, (j + 1) / nv)])
    return verts, faces, fuv


def jag(th, seed, depth):
    return depth * (math.sin(3 * th + seed) + 0.6 * math.sin(7 * th + 2 * seed) + 0.4 * math.sin(11 * th + 3 * seed)) / 2


# ---------------------------------------------------------------- props


def build_web(b, M):
    """Corner web in the upper left corner of the back wall, with a small spider."""
    y, r = -0.006, 0.0032
    corner = V((-0.5 + 0.004, y, 1.0 - 0.004))
    angles = [0, 14, 28, 43, 58, 74, 90]  # from the ceiling (+x) down the side wall (-z)
    lengths = [0.30, 0.34, 0.37, 0.38, 0.36, 0.33, 0.29]

    def pt(i, f):
        a = math.radians(angles[i])
        return corner + V((lengths[i] * f * math.cos(a), 0, -lengths[i] * f * math.sin(a)))

    for i in range(len(angles)):
        b.add(rod(pt(i, 0.0), pt(i, 1.0), r, n=3), M["silk"], "root")
    torn = {(5, 3), (6, 3), (6, 4), (7, 3), (7, 4), (3, 1)}
    for k, f in enumerate([0.1, 0.18, 0.27, 0.37, 0.48, 0.6, 0.73, 0.87]):
        for i in range(len(angles) - 1):
            if (k, i) in torn:
                continue
            p, q = pt(i, f), pt(i + 1, f)
            mid = corner + ((p + q) / 2 - corner) * 0.94
            b.add(rod(p, mid, r * 0.8, n=3), M["silk"], "root")
            b.add(rod(mid, q, r * 0.8, n=3), M["silk"], "root")
    # Torn strands hanging down from the hole.
    for i, f, drop in ((3, 0.73, 0.09), (4, 0.87, 0.13)):
        p = pt(i, f)
        b.add(curve([p, p + V((0.01, 0, -drop * 0.5)), p + V((0.006, 0, -drop))], r * 0.8, n=3, ref=V((0, 1, 0))), M["silk"], "root")
    # Spider sitting on the web.
    s = pt(2, 0.45) + V((0, -0.008, 0))
    b.add(ellipsoid(s + V((0, 0, 0.018)), (0.013, 0.009, 0.017), n=8, rings=5), M["spider"], "root")
    b.add(ellipsoid(s, (0.009, 0.007, 0.009), n=8, rings=4), M["spider"], "root")
    for side in (-1, 1):
        for k in range(4):
            a = math.radians(-60 + 40 * k)
            knee = s + V((side * 0.018 * math.cos(a), -0.008, 0.016 * math.sin(a) + 0.004))
            foot = s + V((side * 0.03 * math.cos(a), -0.002, 0.03 * math.sin(a) - 0.004))
            b.add(rod(s, knee, 0.0022, 0.0018, n=4), M["spider"], "root")
            b.add(rod(knee, foot, 0.0018, 0.0012, n=4), M["spider"], "root")


def build_pottery(b, M):
    """Amphora broken open at the shoulder lying along the wall, its neck and shards scattered in front."""
    prof = [(0.0, 0.0), (0.018, 0.0), (0.024, 0.012), (0.05, 0.04), (0.064, 0.08), (0.066, 0.11), (0.058, 0.145), (0.048, 0.165),
            (0.043, 0.165), (0.052, 0.145), (0.059, 0.11), (0.057, 0.08), (0.044, 0.045), (0.0, 0.03)]
    mats = ["clay", "clay", "clay", "clay", "clay_band", "clay", "clay", "clay", "clay_in", "clay_in", "clay_in", "clay_in", "clay_in"]

    def z_mod(th, r, z):
        if z > 0.16:
            return z + jag(th, 1.0, 0.012) - 0.045 * math.exp(-((th - 1.2) / 0.5) ** 2)
        return z

    lie = rot(y=90) @ rot(z=25)
    lie = rot(z=-12) @ lie
    for mat, geo in lathe(prof, arc_len(prof), 20, mats, z_mod).items():
        b.add(place(geo, lie, (-0.12, -0.085, 0.063)), M[mat], "root")
    # Neck with the rim and one handle stub, lying on its side.
    neck = [(0.032, 0.0), (0.024, 0.015), (0.02, 0.045), (0.027, 0.056), (0.03, 0.064), (0.024, 0.066), (0.016, 0.056), (0.015, 0.02),
            (0.025, 0.002), (0.032, 0.0)]
    neck_mats = ["clay", "clay", "clay", "clay_band", "clay", "clay_in", "clay_in", "clay_in", "clay_in"]

    def neck_mod(th, r, z):
        return z + jag(th, 2.5, 0.008) if z < 0.003 else z

    lie2 = rot(z=62) @ rot(y=90)
    for mat, geo in lathe(neck, arc_len(neck), 14, neck_mats, neck_mod).items():
        b.add(place(geo, lie2, (0.13, -0.19, 0.03)), M[mat], "root")
    b.add(place(curve([(0.02, 0, 0.05), (0.045, 0, 0.045), (0.05, 0, 0.02)], 0.006, n=6, ref=V((0, 1, 0))), lie2, (0.13, -0.19, 0.03)), M["clay"], "root")
    # Shards.
    rnd = random.Random(11)
    for k, (x, y, size) in enumerate(((0.02, -0.16, 0.035), (0.07, -0.12, 0.028), (-0.03, -0.22, 0.03), (0.19, -0.1, 0.024), (-0.2, -0.18, 0.022),
                                      (0.09, -0.25, 0.02))):
        geo = prism(blob(size, 20 + k), 0.007)
        geo = place(geo, rot(rnd.uniform(-12, 12), rnd.uniform(-12, 12), rnd.uniform(0, 360)), (x, y, 0.0))
        b.add(ground(geo), M["clay" if k % 3 else "clay_band"], "root")


def canopic_head(kind):
    """Lid of a canopic jar, base at z = 0, facing -Y. Returns [(geo, mat)]."""
    parts = []
    collar = [(0.0, 0.0), (0.033, 0.0), (0.036, 0.006), (0.03, 0.012), (0.0, 0.012)]
    parts.append((revolve_geo(collar, 16), "lid"))
    if kind == "human":
        parts.append((ellipsoid((0, -0.002, 0.04), (0.021, 0.021, 0.027), n=12, rings=6), "lid"))
        parts.append((ellipsoid((0, 0.005, 0.043), (0.027, 0.024, 0.029), n=12, rings=6), "wig"))
    elif kind == "baboon":
        parts.append((ellipsoid((0, 0, 0.036), (0.024, 0.022, 0.024), n=12, rings=6), "lid"))
        parts.append((ellipsoid((0, -0.02, 0.028), (0.012, 0.014, 0.01), n=10, rings=5), "lid"))
    elif kind == "jackal":
        parts.append((ellipsoid((0, 0, 0.034), (0.02, 0.02, 0.022), n=12, rings=6), "black"))
        parts.append((cone(V((0, -0.012, 0.03)), V((0, -1, -0.25)), 0.035, 0.011, n=8), "black"))
        for s in (-1, 1):
            parts.append((cone(V((s * 0.011, 0.002, 0.048)), V((s * 0.2, 0.05, 1)), 0.028, 0.008, n=6), "black"))
    else:  # falcon
        parts.append((ellipsoid((0, 0, 0.036), (0.022, 0.022, 0.024), n=12, rings=6), "lid"))
        parts.append((cone(V((0, -0.018, 0.034)), V((0, -1, -0.8)), 0.018, 0.008, n=6), "black"))
        for s in (-1, 1):
            parts.append((ellipsoid((s * 0.012, -0.016, 0.042), (0.005, 0.004, 0.004), n=6, rings=3), "black"))
    return parts


def canopic_jar():
    prof = [(0.0, 0.0), (0.03, 0.0), (0.034, 0.006), (0.04, 0.04), (0.042, 0.075), (0.036, 0.1), (0.03, 0.108), (0.0, 0.108)]
    mats = ["alabaster", "alabaster", "alabaster", "alabaster_band", "alabaster", "alabaster", "alabaster"]
    return [(geo, mat) for mat, geo in lathe(prof, arc_len(prof), 16, mats).items()]


def build_canopic(b, M):
    """Four canopic jars against the wall; the last one toppled, its falcon lid rolled away."""
    for x, kind, yaw in ((-0.24, "human", 0), (-0.13, "baboon", 8), (-0.02, "jackal", -6)):
        for geo, mat in canopic_jar():
            b.add(place(geo, rot(z=yaw), (x, -0.07, 0)), M[mat], "root")
        for geo, mat in canopic_head(kind):
            b.add(place(geo, rot(z=yaw), (x, -0.07, 0.108)), M[mat], "root")
    tip = rot(z=-20) @ rot(y=95)
    jar = canopic_jar()
    low = min(v.z for geo, _ in jar for v in place(geo, tip)[0])
    for geo, mat in jar:
        b.add(place(geo, tip, (0.08, -0.1, 0.002 - low)), M[mat], "root")
    lid = rot(z=150) @ rot(x=-70)
    low = min(v.z for geo, _ in canopic_head("falcon") for v in place(geo, lid)[0])
    for geo, mat in canopic_head("falcon"):
        b.add(place(geo, lid, (0.24, -0.17, 0.001 - low)), M[mat], "root")


def build_rubble(b, M):
    """Collapsed stones piled against the wall, a fallen dressed block and a patch of dust."""
    b.add(place(prism(blob(0.26, 3, n=9, jitter=0.2), 0.003), rot(z=5), (0.0, -0.1, 0.0)), M["sand"], "root")
    stones = [((-0.08, -0.06, 0.045), (0.075, 0.06, 0.05), 1), ((0.06, -0.05, 0.04), (0.065, 0.05, 0.045), 2), ((-0.01, -0.035, 0.1), (0.05, 0.04, 0.035), 3),
              ((-0.17, -0.12, 0.018), (0.032, 0.026, 0.022), 4), ((0.15, -0.13, 0.015), (0.026, 0.022, 0.018), 5), ((0.02, -0.15, 0.012), (0.022, 0.018, 0.014), 6),
              ((-0.05, -0.2, 0.008), (0.013, 0.012, 0.01), 7), ((0.09, -0.21, 0.008), (0.012, 0.011, 0.009), 8), ((-0.22, -0.05, 0.02), (0.035, 0.03, 0.026), 9),
              ((0.2, -0.2, 0.006), (0.01, 0.009, 0.008), 10), ((-0.12, -0.17, 0.01), (0.016, 0.014, 0.012), 12)]
    for c, r, seed in stones:
        b.add(rock(c, r, seed), M["stone" if seed % 3 else "stone_dark"], "root")
    block = place(box(0.12, 0.07, 0.06), rot(x=6, y=-9, z=22), (0.2, -0.08, 0.0))
    b.add(ground(block), M["stone_dark"], "root")


def build_sand(b, M):
    """Wind-blown sand heaped against the back wall, tapering to nothing at the tile edges."""
    half, depth, height = 0.47, 0.3, 0.085

    def fn(u, v):
        x = -half + 2 * half * u
        reach = depth * (0.78 + 0.22 * math.sin(5.3 * x + 0.7))
        y = -reach * (1 - v)  # v = 0 front edge, v = 1 at the wall
        t = v
        taper = 1 - smoothstep(0.28, half, abs(x))
        h = height * t ** 1.8 * (0.75 + 0.25 * math.sin(6.1 * x + 1.3)) * taper
        h += 0.003 * math.sin(55 * y + 9 * x) * t * taper
        return (x, y, max(h, 0.0))

    b.add(surface(fn, 36, 10), M["sand"], "root")
    for c, r, seed in (((-0.12, -0.14, 0.004), (0.02, 0.016, 0.014), 31), ((0.17, -0.09, 0.012), (0.024, 0.02, 0.016), 32)):
        b.add(rock(c, r, seed), M["stone"], "root")


def build_skeleton(b, M):
    """Remains of an earlier explorer slumped against the wall, one knee up, skull lolling to the side."""
    bone, dark = M["bone"], M["bone_dark"]

    def knob(c, r):
        b.add(ellipsoid(c, (r, r, r), n=8, rings=4), bone, "root")

    def long_bone(a, c, r):
        b.add(rod(a, c, r, n=7), bone, "root")
        knob(a, r * 1.5)
        knob(c, r * 1.5)

    b.add(ellipsoid((0, -0.06, 0.026), (0.036, 0.021, 0.02), n=12, rings=5), bone, "root")
    spine = [V((0, -0.058, 0.045)).lerp(V((0, -0.02, 0.15)), k / 7) for k in range(8)]
    for p in spine:
        b.add(ellipsoid(p, (0.009, 0.008, 0.006), n=8, rings=4), dark, "root")
    for k in range(5):
        z = 0.09 + 0.013 * k
        base = V((0, -0.02 - 0.038 * (1 - (z - 0.045) / 0.105), z))
        w = 0.035 - 0.004 * abs(k - 2.5)
        for s in (-1, 1):
            pts = [base + V((s * w * math.sin(math.radians(a)), -0.05 * (1 - math.cos(math.radians(a))) / 2, -0.012 * a / 150)) for a in (0, 35, 70, 105, 140)]
            b.add(curve(pts, 0.0032, n=5), bone, "root")
    b.add(ellipsoid((0, -0.065, 0.1), (0.006, 0.004, 0.025), n=6, rings=4), bone, "root")
    for s in (-1, 1):
        b.add(rod((s * 0.004, -0.028, 0.152), (s * 0.045, -0.026, 0.152), 0.003, n=5), bone, "root")
    # Skull, built upright facing -Y, then tipped forward and to the side.
    skull = [(ellipsoid((0, 0, 0), (0.025, 0.029, 0.027), n=12, rings=7), bone), (ellipsoid((0, -0.016, -0.014), (0.017, 0.016, 0.012), n=10, rings=5), bone),
             (ellipsoid((0, -0.012, -0.03), (0.016, 0.014, 0.006), n=10, rings=4), bone), (ellipsoid((0, -0.03, -0.012), (0.004, 0.003, 0.005), n=6, rings=3), M["black"])]
    for s in (-1, 1):
        skull.append((ellipsoid((s * 0.01, -0.025, 0.0), (0.0075, 0.005, 0.0065), n=8, rings=4), M["black"]))
    for geo, mat in skull:
        b.add(place(geo, rot(z=-15) @ rot(x=-28, y=24), (0.016, -0.04, 0.19)), mat, "root")
    # Arms hang down, hands on the floor.
    for s in (-1, 1):
        shoulder, elbow, wrist = V((s * 0.048, -0.03, 0.148)), V((s * 0.062, -0.08, 0.075)), V((s * 0.078, -0.135, 0.01))
        long_bone(shoulder, elbow, 0.0045)
        for off in (-0.003, 0.003):
            b.add(rod(elbow + V((off, 0, 0)), wrist + V((off, 0, 0)), 0.0028, n=5), bone, "root")
        knob(wrist, 0.005)
        for f in range(4):
            a = math.radians(-100 + 25 * f) if s > 0 else math.radians(-80 - 25 * f)
            tip = wrist + V((0.028 * math.cos(a), 0.028 * math.sin(a), -0.004))
            b.add(rod(wrist, tip, 0.0018, n=4), bone, "root")
    # Legs: left knee drawn up, right leg stretched out.
    for s, knee, ankle in ((-1, V((-0.05, -0.18, 0.085)), V((-0.058, -0.28, 0.012))), (1, V((0.06, -0.19, 0.014)), V((0.07, -0.31, 0.012)))):
        hip = V((s * 0.026, -0.07, 0.022))
        long_bone(hip, knee, 0.0055)
        long_bone(knee, ankle, 0.0045)
        b.add(ellipsoid(ankle + V((0, -0.022, -0.004)), (0.011, 0.026, 0.006), n=8, rings=4), bone, "root")
    b.add(ellipsoid((-0.02, -0.26, 0.004), (0.004, 0.02, 0.004), n=6, rings=3), bone, "root")


def build_brazier(b, M):
    """Cold bronze tripod brazier: a shallow bowl of ash and charcoal on three legs with lion paws."""
    c = V((0.0, -0.12, 0.0))
    rim_z, rim_r = 0.17, 0.075
    bowl = [(0.0, 0.12), (0.03, 0.12), (0.06, 0.135), (rim_r, 0.16), (rim_r + 0.006, rim_z), (rim_r - 0.004, rim_z), (0.062, 0.158), (0.0, 0.158)]
    revolve(b, M, bowl, ["bronze", "bronze", "bronze", "bronze", "bronze", "ash", "ash"], n=24, loc=c)
    b.add(ellipsoid(c + V((0, 0, 0.116)), (0.012, 0.012, 0.008), n=8, rings=4), M["bronze"], "root")
    for k in range(3):
        a = math.radians(90 + 120 * k)
        d = V((math.cos(a), math.sin(a), 0))
        top = c + d * (rim_r * 0.8) + V((0, 0, 0.14))
        knee = c + d * (rim_r * 1.15) + V((0, 0, 0.07))
        foot = c + d * (rim_r * 1.05) + V((0, 0, 0.012))
        b.add(curve([top, knee, foot], 0.008, n=7, ref=V((0, 0, 1)).cross(d), r_end=0.006), M["bronze_plain"], "root")
        b.add(ellipsoid(foot + d * 0.006 + V((0, 0, -0.004)), (0.012, 0.014, 0.009), n=8, rings=4, axis=V((0, 0, 1)), ref=d), M["bronze_plain"], "root")
    # Charcoal heaped in the ash, a few lumps glowing faintly.
    for k, (dx, dy, r) in enumerate(((0.0, 0.0, 0.022), (0.03, 0.012, 0.016), (-0.028, 0.018, 0.017), (0.014, -0.03, 0.015), (-0.02, -0.024, 0.013),
                                      (0.04, -0.018, 0.011))):
        b.add(rock(c + V((dx, dy, 0.158)), (r, r * 0.9, r * 0.7), 60 + k, amp=0.3, n=7, rings=4), M["char" if k % 3 else "black"], "root")
    # Spilled ash on the floor.
    b.add(place(prism(blob(0.07, 44, n=8, jitter=0.3), 0.002), loc=c + V((0.01, -0.02, 0))), M["ash"], "root")
    for k, (dx, dy) in enumerate(((0.08, -0.06), (-0.07, -0.08))):
        b.add(rock(c + V((dx, dy, 0.004)), (0.008, 0.007, 0.006), 70 + k, n=6, rings=3), M["char"], "root")


def build_lamp(b, M):
    """Offerings: a clay oil lamp with a charred wick, a bowl of dates, flatbread and a small jug."""
    lamp = [(0.0, 0.0), (0.02, 0.0), (0.028, 0.008), (0.027, 0.016), (0.012, 0.021), (0.007, 0.017), (0.0, 0.017)]
    yaw = rot(z=-130)
    revolve(b, M, lamp, ["clay"] * 3 + ["clay_band", "clay", "clay_in"], n=16, r=yaw, loc=(-0.1, -0.12, 0))
    spout_a, spout_b = V((0.018, 0, 0.01)), V((0.046, 0, 0.014))
    b.add(place(rod(spout_a, spout_b, 0.008, 0.006, n=8), yaw, (-0.1, -0.12, 0)), M["clay"], "root")
    b.add(place(rod(spout_b, spout_b + V((0.008, 0, 0.012)), 0.0025, n=5), yaw, (-0.1, -0.12, 0)), M["char"], "root")
    b.add(place(curve([(-0.02, 0, 0.012), (-0.035, 0, 0.02), (-0.028, 0, 0.004)], 0.004, n=5, ref=V((0, 1, 0))), yaw, (-0.1, -0.12, 0)), M["clay"], "root")
    bowl = [(0.0, 0.0), (0.03, 0.0), (0.05, 0.02), (0.055, 0.03), (0.05, 0.03), (0.045, 0.022), (0.025, 0.008), (0.0, 0.008)]
    revolve(b, M, bowl, ["clay", "clay", "clay_band", "clay", "clay_in", "clay_in", "clay_in"], n=20, loc=(0.08, -0.1, 0))
    rnd = random.Random(5)
    for k in range(6):
        a = 2 * math.pi * k / 6 + rnd.uniform(-0.3, 0.3)
        rr = 0.02 if k else 0.0
        c = V((0.08 + rr * math.cos(a), -0.1 + rr * math.sin(a), 0.016 + (0.006 if k == 0 else 0)))
        b.add(place(ellipsoid((0, 0, 0), (0.007, 0.011, 0.006), n=8, rings=4), rot(z=rnd.uniform(0, 180)), c), M["date"], "root")
    bread = [(0.0, 0.0), (0.026, 0.0), (0.028, 0.004), (0.022, 0.008), (0.0, 0.009)]
    revolve(b, M, bread, ["bread"] * 4, n=16, r=rot(x=8), loc=(0.17, -0.17, 0.003))
    jug = [(0.0, 0.0), (0.018, 0.0), (0.025, 0.02), (0.026, 0.04), (0.016, 0.06), (0.011, 0.07), (0.015, 0.08), (0.012, 0.081), (0.008, 0.07), (0.0, 0.066)]
    revolve(b, M, jug, ["clay", "clay", "clay_band", "clay", "clay", "clay", "clay", "clay_in", "clay_in"], n=14, loc=(-0.005, -0.045, 0))


# Tip of the torch head (fire origin in the engine: TORCH_FIRE in src/graphics/dungeon/dungeon_render_decor.cpp).
TORCH_TILT = 10.0  # degrees, top leans out of the wall (towards -Y)
TORCH_BASE, TORCH_TOP = V((0.0, -0.045, 0.40)), V((0.0, -0.085, 0.63))


def build_torch(b, M):
    """Wall torch: an iron bracket on the back wall holding a tilted wooden shaft with a pitch-soaked linen head."""
    tilt = rot(x=TORCH_TILT)
    axis = (TORCH_TOP - TORCH_BASE).normalized()
    b.add(place(box(0.05, 0.012, 0.12), loc=(0, -0.006, 0.50)), M["iron"], "root")
    for z in (0.455, 0.545):
        b.add(ellipsoid((0, -0.013, z), (0.007, 0.004, 0.007), n=8, rings=3), M["iron"], "root")
    ring_c = TORCH_BASE + axis * ((-0.06 - TORCH_BASE.y) / axis.y)
    b.add(rod((0, -0.012, 0.515), ring_c + V((0, 0.016, 0.004)), 0.006, n=6), M["iron"], "root")
    b.add(curve([(0, -0.012, 0.455), (0, -0.03, 0.46), ring_c + V((0, 0.012, -0.012))], 0.005, n=6, ref=V((1, 0, 0))), M["iron"], "root")
    band = [(0.015, -0.012), (0.02, -0.012), (0.02, 0.012), (0.015, 0.012)]
    revolve(b, M, band, ["iron"] * 3, n=16, r=tilt, loc=ring_c)
    b.add(rod(TORCH_BASE, TORCH_TOP, 0.011, 0.014, n=10), M["wood"], "root")
    head = [(0.013, -0.012), (0.022, 0.0), (0.027, 0.03), (0.025, 0.062), (0.016, 0.082), (0.0, 0.09)]
    revolve(b, M, head, ["linen", "linen", "linen", "pitch", "pitch"], n=16, r=tilt, loc=TORCH_TOP)


def scroll(b, M, length, r, r_mat, loc):
    ax = r_mat @ V((1, 0, 0))
    c = V(loc)
    a, e = c - ax * length / 2, c + ax * length / 2
    keys = [(a, r * 1.1, r * 1.1), (a + ax * 0.006, r, r), (e - ax * 0.006, r, r), (e, r * 1.1, r * 1.1)]
    b.add(tube(keys, sub=1, n=12, ref=perp(ax), bulge=(0.002, 0.002)), M["papyrus"], "root")
    b.add(tube([(c - ax * 0.004, r * 1.08, r * 1.08), (c + ax * 0.004, r * 1.08, r * 1.08)], sub=1, n=12, ref=perp(ax)), M["red"], "root")


def build_scrolls(b, M):
    """Papyrus scrolls spilling out of a broken reed basket, one partly unrolled on the floor."""
    basket = [(0.0, 0.0), (0.04, 0.0), (0.046, 0.02), (0.047, 0.065), (0.042, 0.065), (0.041, 0.02), (0.0, 0.006)]

    def rim(th, r, z):
        return z + jag(th, 4.0, 0.01) - 0.02 * math.exp(-((th - 2.0) / 0.6) ** 2) if z > 0.06 else z

    lie = rot(z=-35) @ rot(y=90)
    for mat, geo in lathe(basket, arc_len(basket), 18, ["reed"] * 6, rim).items():
        b.add(place(geo, lie, (0.1, -0.07, 0.047)), M[mat], "root")
    scroll(b, M, 0.13, 0.013, rot(z=12), (-0.13, -0.07, 0.013))
    scroll(b, M, 0.11, 0.011, rot(z=-22), (-0.1, -0.12, 0.011))
    scroll(b, M, 0.12, 0.012, rot(z=4), (-0.12, -0.095, 0.036))
    scroll(b, M, 0.1, 0.011, rot(z=-60), (0.2, -0.14, 0.011))
    # Unrolled sheet: roll at the back, free end curling up towards the camera.
    length, width = 0.15, 0.075
    base = V((0.0, -0.1, 0.0))
    yaw = rot(z=18)

    def sheet(u, v):
        x = -width / 2 + width * u
        s = length * (1 - v)  # v = 1 at the roll
        curl = 0.02 * smoothstep(0.75, 1.0, s / length) ** 2
        return base + yaw @ V((x, -s, 0.002 + curl))

    b.add(surface(sheet, 4, 12), M["papyrus_ink"], "root")
    scroll(b, M, width + 0.01, 0.01, yaw, base + V((0, 0, 0.01)))


def ushabti(part="all"):
    """Mummiform funerary figurine, standing on z = 0, facing -Y. part: all / lower / upper."""
    keys = [((0, 0, 0.0), 0.011, 0.008), ((0, 0, 0.012), 0.012, 0.009), ((0, 0, 0.03), 0.013, 0.01), ((0, 0, 0.046), 0.015, 0.011), ((0, 0, 0.054), 0.012, 0.009),
            ((0, 0, 0.058), 0.008, 0.007)]
    if part == "lower":
        keys = keys[:3] + [((0, 0, 0.034), 0.013, 0.01)]
    elif part == "upper":
        keys = [((0, 0, 0.032), 0.013, 0.01)] + keys[3:]
    parts = [(tube([(V(p), rx, ry) for p, rx, ry in keys], sub=2, n=10, bulge=(0.002, 0.002)), "faience")]
    if part != "lower":
        parts.append((ellipsoid((0, 0.002, 0.066), (0.012, 0.011, 0.013), n=10, rings=5), "black"))
        parts.append((ellipsoid((0, -0.006, 0.064), (0.007, 0.006, 0.009), n=8, rings=4), "faience"))
        for s in (-1, 1):
            parts.append((rod((s * 0.008, -0.009, 0.042), (-s * 0.004, -0.012, 0.036), 0.003, n=5), "faience"))
    return parts


def build_ushabti(b, M):
    """Five faience ushabti: two still standing, two fallen over, one broken in half."""

    def add(parts, r, loc, lie=False):
        geos = [(place(geo, r), mat) for geo, mat in parts]
        low = min(v.z for geo, _ in geos for v in geo[0]) if lie else 0.0
        for geo, mat in geos:
            b.add(place(geo, None, V(loc) + V((0, 0, -low))), M[mat], "root")

    add(ushabti(), rot(z=5), (-0.2, -0.05, 0))
    add(ushabti(), rot(z=-10), (-0.12, -0.06, 0))
    add(ushabti(), rot(z=30) @ rot(x=-90), (-0.02, -0.13, 0), lie=True)
    add(ushabti(), rot(z=-75) @ rot(x=-90, y=15), (0.07, -0.07, 0), lie=True)
    add(ushabti("lower"), rot(z=12), (0.18, -0.05, 0))
    add(ushabti("upper"), rot(z=140) @ rot(x=-90), (0.2, -0.15, 0), lie=True)


# ---------------------------------------------------------------- statues and the mummy


def add_parts(b, M, parts, r=None, loc=(0, 0, 0), lie=False, scale=1.0):
    """Add [(geo, mat)] rotated by r, then moved to loc; lie = drop the lowest point onto the floor first."""
    geos = [(place(transform(geo, lambda v: V(v) * scale), r), mat) for geo, mat in parts]
    low = min(v.z for geo, _ in geos for v in geo[0]) if lie else 0.0
    for geo, mat in geos:
        b.add(place(geo, None, V(loc) + V((0, 0, -low))), M[mat], "root")


def ring(c, axis, rx, ry, thick, n=16):
    """Closed band (collar, bracelet) of radii rx, ry around axis through c."""
    c, axis = V(c), V(axis).normalized()
    u = perp(axis)
    w = axis.cross(u)
    pts = [c + u * (rx * math.cos(2 * math.pi * k / n)) + w * (ry * math.sin(2 * math.pi * k / n)) for k in range(n)]
    return tube([(p, thick, thick) for p in pts], sub=1, n=6, ref=axis, closed=True)


def snap(c, r, seed):
    """Fresh break surface: a rough lump of bright stone where a part broke off."""
    return rock(c, r, seed, amp=0.35, n=8, rings=4), "limestone_fresh"


def chips(b, M, spots, seed, mat="limestone"):
    for k, (x, y, size) in enumerate(spots):
        b.add(rock((x, y, size * 0.5), (size, size * 0.85, size * 0.6), seed + k, amp=0.3, n=7, rings=4), M[mat], "root")


def slab(pts, h, r=None, loc=(0, 0, 0)):
    """Convex polygon pts (x, y) from z = 0 to h, rotated and moved."""
    return place(prism(pts, h), r, loc)


def cat_statue(broken=True):
    """Seated Bastet cat on z = 0, facing -Y, with a gold collar and earring. broken: the left ear snapped off.
    Returns [(geo, mat)]."""
    s = "limestone"
    parts = [
        (ellipsoid((0, 0.018, 0.042), (0.044, 0.05, 0.042), n=14, rings=7), s),
        (tube([((0, 0.02, 0.03), 0.036, 0.036), ((0, 0.0, 0.1), 0.03, 0.028), ((0, -0.012, 0.15), 0.021, 0.02)], sub=3, n=14, ref=V((0, -1, 0))), s),
        (ellipsoid((0, -0.016, 0.172), (0.027, 0.023, 0.021), n=14, rings=7), s),
        (ellipsoid((0, -0.035, 0.162), (0.01, 0.009, 0.008), n=10, rings=5), s),
        (ellipsoid((0, -0.044, 0.166), (0.0035, 0.0025, 0.0025), n=6, rings=3), "black"),
        (curve([(0.0, 0.066, 0.01), (0.045, 0.04, 0.008), (0.052, -0.01, 0.007), (0.036, -0.045, 0.007)], 0.007, n=7), s),
        (ring((0, -0.006, 0.138), (0, -0.25, 1), 0.024, 0.023, 0.0024), "gold"),
        (ellipsoid((0, -0.031, 0.127), (0.005, 0.003, 0.007), n=8, rings=4), "gold"),
        # A hairline crack down the chest.
        (curve([(-0.014, -0.028, 0.125), (-0.004, -0.031, 0.1), (-0.009, -0.032, 0.075), (0.002, -0.033, 0.055)], 0.0012, n=4), "black"),
    ]
    for sx in (-1, 1):
        parts.append((rod((sx * 0.013, -0.018, 0.11), (sx * 0.014, -0.03, 0.008), 0.0085, 0.0065, n=8), s))
        parts.append((ellipsoid((sx * 0.014, -0.037, 0.007), (0.009, 0.013, 0.007), n=8, rings=4), s))
        parts.append((ellipsoid((sx * 0.0105, -0.034, 0.178), (0.006, 0.003, 0.0033), n=8, rings=4), "black"))
        if broken and sx < 0:
            parts.append(snap((-0.015, -0.016, 0.191), (0.008, 0.007, 0.004), 81))
        else:
            parts.append((cone(V((sx * 0.015, -0.014, 0.184)), V((sx * 0.3, 0.1, 1)), 0.034, 0.013, n=6), s))
    parts.append((ring((0.021, -0.02, 0.201), (0, 1, 0), 0.0045, 0.0045, 0.0012, n=10), "gold"))
    return parts


def build_cat(b, M):
    """Bastet: a seated limestone cat on a chipped plinth, one ear snapped off and lying on the floor,
    a small cat figurine toppled beside it."""
    plinth = [(-0.07, -0.05), (0.045, -0.05), (0.068, -0.03), (0.07, 0.05), (-0.07, 0.05)]
    b.add(slab(plinth, 0.035, loc=(-0.07, -0.08, 0)), M["limestone"], "root")
    b.add(slab([(0.043, -0.05), (0.066, -0.028), (0.06, -0.035)], 0.034, loc=(-0.07, -0.08, 0.001)), M["limestone_fresh"], "root")
    add_parts(b, M, cat_statue(), loc=(-0.07, -0.075, 0.035))
    add_parts(b, M, [(cone(V((0, 0, 0)), V((1, 0, 0.1)), 0.03, 0.013, n=6), "limestone"), snap((0.0, 0, 0), (0.005, 0.011, 0.011), 82)],
              rot(z=-35), (0.06, -0.19, 0), lie=True)
    add_parts(b, M, cat_statue(broken=False), rot(z=-20) @ rot(y=95), (0.17, -0.1, 0), lie=True, scale=0.45)
    chips(b, M, ((0.01, -0.16, 0.008), (0.035, -0.135, 0.006), (-0.02, -0.18, 0.005), (0.1, -0.24, 0.004)), 90)


def jackal_statue(broken=True):
    """Anubis as a black jackal lying on z = 0 along X, head towards -X, gold collar and eyes (Tutankhamun's shrine
    guardian). broken: the ear on the camera side (-Y) snapped off. Returns [(geo, mat)]."""
    k = "black"
    ax, up = V((1, 0, 0)), V((0, 0, 1))
    parts = [
        (ellipsoid((0.02, 0, 0.036), (0.028, 0.034, 0.075), n=14, rings=8, axis=ax, ref=up), k),
        (ellipsoid((0.066, 0, 0.034), (0.034, 0.034, 0.04), n=12, rings=6, axis=ax, ref=up), k),
        (ellipsoid((-0.045, 0, 0.046), (0.026, 0.04, 0.032), n=12, rings=6, axis=ax, ref=up), k),
        (rod((-0.05, 0, 0.055), (-0.076, 0, 0.1), 0.017, 0.013, n=10), k),
        (ellipsoid((-0.083, 0, 0.11), (0.018, 0.019, 0.024), n=12, rings=6, axis=ax, ref=up), k),
        (ellipsoid((-0.1, 0, 0.104), (0.012, 0.012, 0.018), n=10, rings=5, axis=V((-1, 0, -0.3)), ref=up), k),
        (cone(V((-0.108, 0, 0.101)), V((-1, 0, -0.35)), 0.03, 0.011, n=8), k),
        (curve([(0.1, 0, 0.03), (0.128, 0, 0.014), (0.138, -0.012, 0.005)], 0.008, n=6, ref=V((0, 1, 0)), r_end=0.005), k),
        (ring((-0.063, 0, 0.078), (-0.026, 0, 0.045), 0.018, 0.017, 0.0026), "gold"),
    ]
    for sy in (-1, 1):
        parts.append((rod((-0.05, sy * 0.014, 0.014), (-0.125, sy * 0.014, 0.008), 0.008, 0.007, n=8), k))
        parts.append((ellipsoid((-0.13, sy * 0.014, 0.007), (0.009, 0.007, 0.012), n=8, rings=4, axis=ax, ref=up), k))
        parts.append((rod((0.075, sy * 0.031, 0.008), (0.03, sy * 0.031, 0.006), 0.007, 0.006, n=8), k))
        parts.append((ellipsoid((-0.092, sy * 0.0155, 0.117), (0.0025, 0.004, 0.0028), n=6, rings=3), "gold"))
        if broken and sy < 0:
            parts.append((rock((-0.078, -0.009, 0.126), (0.009, 0.007, 0.004), 83, amp=0.35, n=8, rings=4), "wood"))
        else:
            parts.append((cone(V((-0.078, sy * 0.009, 0.122)), V((0.12, sy * 0.12, 1)), 0.044, 0.0105, n=6), k))
    return parts


def build_jackal(b, M):
    """Anubis couchant on a black shrine chest with gold trim and djed pillars; the cornice split at one corner, the jackal's
    ear broken off and lying at the foot of the shrine."""
    y = -0.08
    b.add(place(box(0.29, 0.13, 0.012), loc=(0, y, 0.006)), M["black"], "root")
    b.add(place(box(0.27, 0.115, 0.094), loc=(0, y, 0.059)), M["black"], "root")
    b.add(place(box(0.276, 0.12, 0.008), loc=(0, y, 0.11)), M["gold"], "root")
    cornice = [(-0.13, -0.065), (0.145, -0.065), (0.145, 0.065), (-0.145, 0.065), (-0.145, -0.045)]
    b.add(slab(cornice, 0.014, loc=(0, y, 0.114)), M["black"], "root")
    b.add(slab([(-0.145, -0.045), (-0.13, -0.065), (-0.141, -0.06)], 0.013, loc=(0, y, 0.1145)), M["wood"], "root")
    front = y - 0.0575
    for x in (-0.09, -0.03, 0.03, 0.09):  # djed pillars in gold on the front
        b.add(rod((x, front - 0.001, 0.02), (x, front - 0.001, 0.088), 0.005, 0.0045, n=6), M["gold"], "root")
        for z in (0.07, 0.078, 0.086):
            b.add(ellipsoid((x, front - 0.002, z), (0.011, 0.002, 0.0022), n=8, rings=3), M["gold"], "root")
    add_parts(b, M, jackal_statue(), loc=(0.0, y, 0.128))
    add_parts(b, M, [(cone(V((0, 0, 0)), V((1, 0, 0.1)), 0.044, 0.0105, n=6), "black")], rot(z=25), (-0.2, -0.17, 0), lie=True)
    add_parts(b, M, [(box(0.035, 0.026, 0.013), "black")], rot(x=8, z=30), (-0.17, -0.2, 0), lie=True)
    chips(b, M, ((-0.155, -0.16, 0.005), (-0.12, -0.185, 0.004)), 95, "black")


def osiris_statue():
    """Osiris standing mummiform on z = 0, facing -Y, broken across the shins. Returns (stump, upper, crown) as
    [(geo, mat)] each; the upper part starts at the break (z = 0 there) and has lost its atef crown."""
    s = "limestone"
    stump = [
        (place(box(0.09, 0.085, 0.03), loc=(0, 0, 0.015)), s),
        (tube([((0, 0, 0.03), 0.022, 0.02), ((0, 0, 0.07), 0.024, 0.02), ((0, 0, 0.135), 0.028, 0.022)], sub=3, n=14, ref=V((0, -1, 0))), s),
        (ellipsoid((0, -0.019, 0.04), (0.018, 0.012, 0.011), n=10, rings=5), s),
        snap((0, 0, 0.136), (0.027, 0.021, 0.007), 71),
    ]
    upper = [
        (tube([((0, 0, 0.0), 0.027, 0.021), ((0, 0, 0.07), 0.03, 0.023), ((0, 0, 0.12), 0.037, 0.026), ((0, 0, 0.155), 0.041, 0.025),
               ((0, 0, 0.172), 0.03, 0.02), ((0, 0, 0.18), 0.012, 0.011)], sub=3, n=14, ref=V((0, -1, 0))), s),
        (ellipsoid((0, -0.017, 0.158), (0.034, 0.011, 0.02), n=14, rings=5), "regalia"),
        snap((0, 0, 0.0), (0.028, 0.021, 0.007), 72),
        (ellipsoid((0, -0.002, 0.195), (0.017, 0.017, 0.021), n=12, rings=6), "osiris_green"),
        (curve([(0, -0.016, 0.182), (0, -0.021, 0.169), (0.0, -0.018, 0.156)], 0.0045, n=6), "regalia"),
        snap((0, 0, 0.215), (0.012, 0.011, 0.004), 73),
        (curve([(0.012, -0.034, 0.1), (-0.012, -0.037, 0.148), (-0.03, -0.036, 0.182), (-0.042, -0.034, 0.186), (-0.045, -0.033, 0.174)], 0.0034, n=6), "regalia"),
        (rod((-0.012, -0.034, 0.1), (0.03, -0.037, 0.166), 0.003, n=6), "regalia"),
    ]
    for k in range(3):
        top = V((0.03 + 0.003 * k, -0.037, 0.166))
        upper.append((curve([top, top + V((0.008 + 0.004 * k, -0.002, -0.012)), top + V((0.01 + 0.006 * k, -0.001, -0.03))], 0.0022, n=4), "regalia"))
    for sx in (-1, 1):
        upper.append((rod((sx * 0.036, -0.012, 0.13), (sx * 0.012, -0.03, 0.12), 0.009, 0.008, n=8), s))
        upper.append((ellipsoid((sx * 0.011, -0.031, 0.118), (0.009, 0.008, 0.01), n=8, rings=4), "osiris_green"))
        upper.append((ellipsoid((sx * 0.007, -0.0175, 0.2), (0.0045, 0.002, 0.0022), n=6, rings=3), "black"))
    crown = [
        (revolve_geo([(0.0, 0.0), (0.016, 0.0), (0.018, 0.02), (0.015, 0.05), (0.009, 0.075), (0.006, 0.085), (0.0, 0.086)], 14), s),
        (ellipsoid((0, 0, 0.089), (0.007, 0.007, 0.007), n=8, rings=4), "gold"),
    ]
    for sx in (-1, 1):
        crown.append((ellipsoid((sx * 0.021, 0, 0.048), (0.004, 0.009, 0.042), n=8, rings=6), "plume"))
        crown.append((curve([(sx * 0.012, -0.006, 0.006), (sx * 0.03, -0.01, 0.01), (sx * 0.034, -0.008, -0.004)], 0.003, n=5), "gold"))
    return stump, upper, crown


def build_osiris(b, M):
    """Osiris toppled: the shins still stand on their base, the body lies on its side beside them, crook and flail
    still in its green hands; the atef crown has rolled off."""
    stump, upper, crown = osiris_statue()
    add_parts(b, M, stump, rot(z=4), (-0.2, -0.07, 0))
    add_parts(b, M, upper, rot(z=-6) @ rot(y=86), (-0.13, -0.14, 0), lie=True)
    add_parts(b, M, crown, rot(z=25) @ rot(y=-100), (0.19, -0.13, 0), lie=True)
    chips(b, M, ((-0.14, -0.2, 0.008), (-0.1, -0.23, 0.005), (-0.26, -0.15, 0.006), (0.08, -0.22, 0.004)), 100)


def moon_crown():
    """Thoth's crown: a gold disc in an upturned crescent moon, on a short stand. Base at z = 0, facing -Y."""
    parts = [(revolve_geo([(0.0, 0.0), (0.009, 0.0), (0.008, 0.008), (0.0, 0.008)], 12), "gold")]
    arc = []
    for k in range(11):
        a = math.radians(200 + 140 * k / 10)
        arc.append((0.022 * math.cos(a), 0.0, 0.03 + 0.022 * math.sin(a)))
    parts.append((curve(arc, 0.0045, n=6, ref=V((0, -1, 0))), "limestone"))
    parts.append((ellipsoid((0, 0, 0.032), (0.016, 0.004, 0.016), n=14, rings=5, axis=V((0, -1, 0)), ref=V((0, 0, 1))), "gold"))
    return parts


def ibis_head(neck, broken_beak=False):
    """Ibis head on a long neck from `neck` (the top of the shoulders), the curved beak towards -Y and down, a striped
    wig whose lappets hang on the chest. Returns ([(geo, mat)], crown top point). broken_beak: snapped half way."""
    n = V(neck)
    head = n + V((0, -0.004, 0.05))
    parts = [
        (curve([n, n + V((0, -0.002, 0.025)), head + V((0, 0.004, -0.006))], 0.011, n=10, r_end=0.009), "limestone"),
        (ellipsoid(head, (0.014, 0.017, 0.013), n=12, rings=6), "limestone"),
        (ellipsoid(n + V((0, 0.006, 0.03)), (0.022, 0.016, 0.026), n=12, rings=6), "thoth_wig"),
    ]
    for sx in (-1, 1):
        parts.append((place(box(0.01, 0.006, 0.026), loc=n + V((sx * 0.016, -0.012, 0.008))), "thoth_wig"))
        parts.append((ellipsoid(head + V((sx * 0.012, -0.007, 0.003)), (0.0035, 0.0035, 0.0035), n=6, rings=3), "black"))
    beak = [head + V((0, -0.014, -0.002)), head + V((0, -0.03, -0.008)), head + V((0, -0.045, -0.02)), head + V((0, -0.053, -0.036))]
    if broken_beak:
        parts.append((curve(beak[:2], 0.0045, n=6, r_end=0.0038), "black"))
        parts.append(snap(beak[1], (0.004, 0.004, 0.003), 120))
    else:
        parts.append((curve(beak, 0.0045, n=6, r_end=0.0012), "black"))
    return parts, head + V((0, 0.002, 0.012))


def ibis_figure(seated, broken_beak):
    """Thoth as an ibis-headed man facing -Y on z = 0, palette and reed pen in hand: striding on a base, or seated on
    a block throne with the palette on his knees. Returns ([(geo, mat)], crown top point)."""
    s = "limestone"
    parts = []
    if seated:
        parts.append((place(box(0.075, 0.07, 0.07), loc=(0, 0.01, 0.035)), "stone"))  # the throne
        parts.append((place(box(0.077, 0.004, 0.01), loc=(0, -0.026, 0.06)), "paint_blue"))
        hip = 0.075
        for sx in (-1, 1):
            parts.append((rod((sx * 0.014, 0.0, hip), (sx * 0.014, -0.05, hip + 0.004), 0.012, 0.01, n=8), "kilt"))
            parts.append((rod((sx * 0.014, -0.05, hip), (sx * 0.014, -0.052, 0.012), 0.009, 0.007, n=8), s))
            parts.append((place(box(0.016, 0.026, 0.008), loc=(sx * 0.014, -0.058, 0.004)), s))
        parts.append((place(box(0.05, 0.024, 0.005), rot(x=-8), (0, -0.04, hip + 0.016)), "palette"))  # palette on the knees
        torso0 = hip
    else:
        parts.append((place(box(0.07, 0.09, 0.022), loc=(0, -0.01, 0.011)), "stone"))
        for sx, fy in ((-1, -0.03), (1, 0.008)):  # striding: the left foot forward
            parts.append((rod((sx * 0.012, 0.0, 0.11), (sx * 0.011, fy, 0.03), 0.011, 0.008, n=8), s))
            parts.append((place(box(0.016, 0.03, 0.008), loc=(sx * 0.011, fy - 0.008, 0.026)), s))
        parts.append((tube([((0, 0, 0.095), 0.03, 0.022), ((0, 0, 0.125), 0.024, 0.018)], sub=1, n=12), "kilt"))
        torso0 = 0.12
    t0 = torso0
    parts.append((tube([((0, 0, t0), 0.023, 0.017), ((0, 0, t0 + 0.04), 0.026, 0.017), ((0, 0, t0 + 0.07), 0.03, 0.016)], sub=2, n=12), s))
    parts.append((ellipsoid((0, -0.011, t0 + 0.062), (0.026, 0.006, 0.01), n=12, rings=4), "collar"))
    sh = t0 + 0.068
    for sx in (-1, 1):
        shoulder, elbow = V((sx * 0.032, 0.0, sh)), V((sx * 0.034, -0.008, sh - 0.04))
        hand = V((sx * 0.016, -0.04, sh - 0.05)) if seated else V((sx * 0.02, -0.032, sh - 0.045))
        parts.append((rod(shoulder, elbow, 0.009, 0.008, n=8), s))
        parts.append((rod(elbow, hand, 0.008, 0.007, n=8), s))
        parts.append((ellipsoid(hand, (0.007, 0.007, 0.008), n=8, rings=4), s))
        if sx > 0:  # the reed pen
            parts.append((rod(hand + V((0, -0.002, -0.006)), hand + V((0.004, -0.012, 0.03)), 0.0018, n=5), "reed"))
    if not seated:  # the palette in the left hand
        parts.append((place(box(0.012, 0.006, 0.05), rot(x=-10), (-0.022, -0.04, sh - 0.05)), "palette"))
    head, top = ibis_head((0, 0, sh + 0.004), broken_beak)
    return parts + head, top


def baboon_figure(standing):
    """Thoth as a baboon facing -Y on z = 0: squatting on a plinth, hands on the knees, the mane a cape over the
    shoulders; or upright, both forepaws raised in adoration. Dark sandstone, unlike the limestone gods. Returns
    ([(geo, mat)], crown top point)."""
    s = "stone"
    parts = []
    if standing:
        parts.append((place(box(0.07, 0.07, 0.02), loc=(0, -0.005, 0.01)), "stone"))
        for sx in (-1, 1):
            parts.append((rod((sx * 0.015, 0.0, 0.085), (sx * 0.02, -0.008, 0.045), 0.013, 0.011, n=8), s))
            parts.append((rod((sx * 0.02, -0.008, 0.045), (sx * 0.017, 0.0, 0.024), 0.01, 0.008, n=8), s))
            parts.append((ellipsoid((sx * 0.017, -0.012, 0.024), (0.009, 0.016, 0.005), n=8, rings=4), s))
        body = V((0, 0.002, 0.12))
        parts.append((ellipsoid(body, (0.027, 0.022, 0.045), n=14, rings=7), s))
        parts.append((curve([(0, 0.02, 0.08), (0.01, 0.045, 0.06), (0.03, 0.05, 0.028)], 0.006, n=6, r_end=0.004), s))  # tail
        cape_c, shoulders = body + V((0, 0.002, 0.03)), body + V((0, 0, 0.038))
    else:
        parts.append((place(box(0.085, 0.075, 0.035), loc=(0, 0.0, 0.0175)), "stone"))
        parts.append((place(box(0.087, 0.004, 0.008), loc=(0, -0.038, 0.028)), "paint_blue"))
        base = 0.035
        body = V((0, 0.004, base + 0.045))
        parts.append((ellipsoid(body, (0.03, 0.026, 0.042), n=14, rings=7), s))
        for sx in (-1, 1):  # knees drawn up in front, the feet under them
            parts.append((ellipsoid((sx * 0.02, -0.026, base + 0.03), (0.011, 0.02, 0.022), n=10, rings=5), s))
            parts.append((ellipsoid((sx * 0.02, -0.03, base + 0.004), (0.01, 0.016, 0.005), n=8, rings=4), s))
        cape_c, shoulders = body + V((0, 0.0, 0.03)), body + V((0, 0, 0.036))
    parts.append((ellipsoid(cape_c, (0.036, 0.03, 0.024), n=14, rings=6), "mane_stone"))
    parts.append((ellipsoid(cape_c + V((0, -0.01, -0.012)), (0.03, 0.02, 0.016), n=12, rings=5), "mane_stone"))
    for sx in (-1, 1):
        shoulder = shoulders + V((sx * 0.028, -0.004, -0.006))
        if standing:  # raised forepaws, palms to the front; the right one broken off at the elbow
            elbow = shoulder + V((sx * 0.012, -0.018, 0.02))
            parts.append((rod(shoulder, elbow, 0.009, 0.008, n=8), s))
            if sx > 0:
                parts.append(snap(elbow, (0.008, 0.008, 0.006), 121))
            else:
                paw = elbow + V((0.0, -0.006, 0.03))
                parts.append((rod(elbow, paw, 0.008, 0.007, n=8), s))
                parts.append((ellipsoid(paw + V((0, -0.002, 0.008)), (0.008, 0.004, 0.01), n=8, rings=4), s))
        else:  # hands on the knees
            hand = V((sx * 0.02, -0.04, shoulders.z - 0.04))
            parts.append((curve([shoulder, shoulder + V((sx * 0.006, -0.02, -0.02)), hand], 0.008, n=8, r_end=0.007), s))
            parts.append((ellipsoid(hand, (0.008, 0.008, 0.006), n=8, rings=4), s))
    head = shoulders + V((0, -0.008, 0.026))
    parts.append((ellipsoid(head, (0.018, 0.017, 0.017), n=12, rings=6), s))
    parts.append((ellipsoid(head + V((0, -0.013, 0.008)), (0.017, 0.007, 0.005), n=10, rings=4), s))  # the brow
    muzzle = [head + V((0, -0.01, -0.002)), head + V((0, -0.026, -0.008)), head + V((0, -0.04, -0.013))]
    parts.append((curve(muzzle, 0.011, n=10, r_end=0.008), s))  # long, like a dog's
    for sx in (-1, 1):
        parts.append((ellipsoid(muzzle[-1] + V((sx * 0.003, -0.007, 0.002)), (0.0022, 0.0015, 0.0018), n=6, rings=3), "black"))
        parts.append((ellipsoid(head + V((sx * 0.008, -0.015, 0.003)), (0.0035, 0.002, 0.0025), n=6, rings=3), "black"))
        parts.append((ellipsoid(head + V((sx * 0.017, 0.004, 0.006)), (0.004, 0.003, 0.005), n=6, rings=3), s))
    return parts, head + V((0, 0.0, 0.018))


def build_thoth_ibis_standing(b, M):
    """Thoth striding, ibis-headed, palette and pen in hand; his beak snapped, the moon crown fallen in front."""
    parts, _ = ibis_figure(seated=False, broken_beak=True)
    add_parts(b, M, parts, rot(z=-40), (-0.04, -0.07, 0))
    add_parts(b, M, moon_crown(), rot(z=20) @ rot(x=80), (0.1, -0.16, 0), lie=True)
    add_parts(b, M, [(curve([(0, 0, 0), (0, -0.015, -0.01), (0, -0.022, -0.026)], 0.004, n=6, r_end=0.0012), "black")],
              rot(z=60) @ rot(x=70), (-0.11, -0.18, 0), lie=True)
    chips(b, M, ((0.05, -0.2, 0.004), (-0.07, -0.21, 0.005)), 122)


def build_thoth_ibis_seated(b, M):
    """Thoth enthroned, ibis-headed, the palette on his knees, the moon crown still on his head; a corner of the
    throne broken off."""
    parts, top = ibis_figure(seated=True, broken_beak=False)
    parts += [(place(geo, None, top), mat) for geo, mat in moon_crown()]
    add_parts(b, M, parts, rot(z=-35), (0.0, -0.07, 0))
    chips(b, M, ((0.07, -0.17, 0.008), (0.1, -0.13, 0.005), (-0.08, -0.19, 0.004)), 123)


def build_thoth_baboon_seated(b, M):
    """The baboon of Thoth squatting on his plinth, hands on the knees; the moon crown broken off and lying in front."""
    parts, _ = baboon_figure(standing=False)
    add_parts(b, M, parts, rot(z=-15), (0.0, -0.06, 0))
    add_parts(b, M, moon_crown(), rot(z=-25) @ rot(x=-75), (-0.1, -0.17, 0), lie=True)
    chips(b, M, ((0.07, -0.18, 0.005), (0.09, -0.15, 0.004)), 124)


def build_thoth_baboon_standing(b, M):
    """The baboon of Thoth upright, forepaws raised to the rising sun, the moon crown on his head; one forearm broken
    off and lying at his feet."""
    parts, top = baboon_figure(standing=True)
    parts += [(place(geo, None, top), mat) for geo, mat in moon_crown()]
    add_parts(b, M, parts, rot(z=-20), (0.0, -0.06, 0))
    paw = [(rod((0, 0, 0), (0, 0, 0.03), 0.008, 0.007, n=8), "limestone"), (ellipsoid((0, 0, 0.038), (0.008, 0.004, 0.01), n=8, rings=4), "limestone")]
    add_parts(b, M, paw, rot(z=50) @ rot(x=88), (0.09, -0.17, 0), lie=True)
    chips(b, M, ((-0.07, -0.18, 0.005), (0.06, -0.21, 0.004)), 125)


def vault_lid(length):
    """Vaulted coffin lid along X from x = 0 to length, flat underside at z = 0."""
    h = [(0.0, -0.066), (0.0, 0.066), (-0.012, 0.066), (-0.026, 0.05), (-0.034, 0.025), (-0.036, 0.0), (-0.034, -0.025), (-0.026, -0.05), (-0.012, -0.066)]
    return place(prism(h, length), rot(y=90))


def build_sarcophagus(b, M):
    """A commoner's plain box coffin against the wall, painted wedjat eyes on the side, its lid cracked in two: one half
    slid askew, the other leaning at the end. Its mummy lies in front, the wrappings torn, one bony hand reaching out."""
    y, half, depth, height = -0.072, 0.21, 0.115, 0.096
    x0 = -0.03
    b.add(place(box(2 * half, depth, height), loc=(x0, y, height / 2)), M["coffin"], "root")
    b.add(place(box(2 * half - 0.024, depth - 0.024, 0.002), loc=(x0, y, height)), M["pitch"], "root")
    front = y - depth / 2 - 0.0012
    b.add(place(box(2 * half - 0.01, 0.002, 0.016), loc=(x0, front, height - 0.013)), M["coffin_band"], "root")
    for x in (-0.12, 0.02, 0.12):
        b.add(place(box(0.012, 0.002, height - 0.03), loc=(x0 + x, front, (height - 0.03) / 2 + 0.004)), M["coffin_band"], "root")
    for ex in (-0.205, -0.16):  # wedjat eyes near the head end
        c = V((x0 + ex + 0.02, front - 0.0012, 0.046))
        b.add(ellipsoid(c, (0.014, 0.0015, 0.0065), n=12, rings=4, axis=V((0, 0, 1)), ref=V((0, 1, 0))), M["eye_white"], "root")
        b.add(ellipsoid(c + V((0, -0.0012, 0)), (0.005, 0.0012, 0.0052), n=8, rings=3), M["black"], "root")
        b.add(curve([c + V((-0.016, -0.001, 0.009)), c + V((0, -0.001, 0.014)), c + V((0.017, -0.001, 0.01))], 0.0016, n=4), M["black"], "root")
        b.add(curve([c + V((-0.003, -0.001, -0.006)), c + V((-0.004, -0.001, -0.018)), c + V((-0.011, -0.001, -0.022))], 0.0014, n=4), M["black"], "root")
        b.add(curve([c + V((0.004, -0.001, -0.006)), c + V((0.012, -0.001, -0.02)), c + V((0.02, -0.001, -0.017)), c + V((0.018, -0.001, -0.011))], 0.0014, n=4),
              M["black"], "root")
    # Lid: the head half slid towards the head end and askew, the foot half leaning against the foot end.
    b.add(place(vault_lid(0.25), rot(z=-5), (x0 - half - 0.05, y - 0.004, height)), M["coffin"], "root")
    foot = place(vault_lid(0.17), None, (-0.17, 0, 0))  # from x = -0.17 to 0: stood on its end at x = 0, leaning back
    b.add(place(foot, rot(z=-10) @ rot(y=68), (x0 + half + 0.045, y - 0.01, 0.0)), M["coffin"], "root")
    b.add(rock((x0 - half + 0.2, y, height + 0.004), (0.01, 0.05, 0.006), 110, amp=0.4, n=7, rings=3), M["coffin_dark"], "root")

    # Mummy on its back along X, head towards -X, face turned to the camera.
    my = -0.205
    keys = [(0.19, 0.011, 0.016), (0.165, 0.013, 0.017), (0.11, 0.018, 0.022), (0.07, 0.017, 0.023), (0.01, 0.022, 0.032), (-0.03, 0.024, 0.038),
            (-0.07, 0.022, 0.035), (-0.115, 0.026, 0.04), (-0.145, 0.022, 0.041), (-0.168, 0.011, 0.014)]
    b.add(tube([((x, my, rz * 0.95), rz, ry) for x, rz, ry in keys], sub=2, n=12), M["wrap"], "root")
    b.add(ellipsoid((0.196, my, 0.022), (0.016, 0.012, 0.013), n=8, rings=4), M["wrap"], "root")
    b.add(ellipsoid((-0.188, my - 0.004, 0.02), (0.02, 0.019, 0.023), n=12, rings=6, axis=V((1, 0, 0)), ref=V((0, 0, 1))), M["wrap_plain"], "root")
    face = V((-0.19, my - 0.019, 0.022))  # torn wrapping: dark shrunken face with empty sockets
    b.add(ellipsoid(face, (0.012, 0.004, 0.011), n=10, rings=4), M["pitch"], "root")
    for sx in (-1, 1):
        b.add(ellipsoid(face + V((0.0045 * sx, -0.003, 0.003)), (0.003, 0.002, 0.0028), n=6, rings=3), M["black"], "root")
    b.add(ellipsoid(face + V((0, -0.003, -0.006)), (0.005, 0.002, 0.0015), n=6, rings=3), M["bone"], "root")
    # Left arm over the chest, right arm reaching out towards the camera with a bony hand.
    b.add(curve([(-0.14, my + 0.02, 0.05), (-0.11, my - 0.005, 0.068), (-0.08, my - 0.02, 0.062)], 0.009, n=8), M["wrap"], "root")
    shoulder, elbow, wrist = V((-0.14, my - 0.035, 0.03)), V((-0.115, my - 0.075, 0.014)), V((-0.085, my - 0.1, 0.008))
    b.add(curve([shoulder, elbow, wrist], 0.009, n=8, r_end=0.007), M["wrap"], "root")
    b.add(ellipsoid(wrist + V((0.008, -0.004, 0)), (0.008, 0.006, 0.004), n=8, rings=4), M["bone_dark"], "root")
    for f in range(4):
        a = math.radians(-70 + 22 * f)
        knuckle = wrist + V((0.012 * math.cos(a) + 0.008, 0.012 * math.sin(a), 0.002))
        tip = knuckle + V((0.014 * math.cos(a), 0.014 * math.sin(a), -0.004))
        b.add(rod(wrist + V((0.008, -0.004, 0)), knuckle, 0.0016, n=4), M["bone"], "root")
        b.add(rod(knuckle, tip, 0.0014, 0.001, n=4), M["bone"], "root")
    # Loose strips: one trailing back over the coffin edge (it came out of there), two frayed on the floor.
    strip = [(0.08, y + 0.02, height - 0.004), (0.085, front + 0.004, height + 0.004), (0.09, front - 0.004, height - 0.03),
             (0.1, front - 0.008, 0.004), (0.115, my + 0.012, 0.004), (0.13, my, 0.02)]
    b.add(tube([(V(p), 0.007, 0.0015) for p in strip], sub=3, n=6, ref=V((0, -1, 0.3))), M["wrap_plain"], "root")
    for pts in (((0.02, my - 0.03, 0.02), (0.03, my - 0.06, 0.003), (0.07, my - 0.09, 0.0015), (0.1, my - 0.1, 0.0015)),
                ((-0.05, my - 0.034, 0.025), (-0.045, my - 0.055, 0.003), (-0.02, my - 0.08, 0.0015))):
        b.add(tube([(V(p), 0.006, 0.0014) for p in pts], sub=3, n=6, ref=V((0, 0, 1))), M["wrap_plain"], "root")


# The mummy's coffin (mummy.py COFFIN): interior x +-0.30, y -0.22..-0.06 (centre -0.14 = the dormant mummy's body
# centre), inner floor z = 0.012, walls 0.016 thick, rim z = 0.08. Head end (headrest, painted eyes) at -X.
COFFIN = {"half_x": 0.30, "y0": -0.22, "y1": -0.06, "wall": 0.016, "floor": 0.012, "rim": 0.08}
COFFIN_HEADREST = (-0.19, 0.036)  # x of the headrest under the dormant mummy's head, its height above the inner floor
# The mummy priest's (the mummy boss) larger coffin (mummy_priest.py MummyPriest.coffin), around the same body centre
# y = -0.14, so the engine's MUMMY_COFFIN_DEPTH fits both.
COFFIN_LARGE = {"half_x": 0.33, "y0": -0.23, "y1": -0.05, "wall": 0.018, "floor": 0.012, "rim": 0.09}
COFFIN_LARGE_HEADREST = (-0.196, 0.046)
# Per coffin: interior, headrest, materials, painted bands (x), wedjat eyes (x, height), the leaning lid's y, gilding.
COFFIN_STYLE = {
    "coffin": {"c": COFFIN, "headrest": COFFIN_HEADREST, "wood": "coffin", "band": "coffin_band", "bands": (-0.15, 0.0, 0.15),
               "eyes": (-0.27, -0.215), "eye_z": 0.04, "lid_y": -0.026, "gilt": False},
    "coffin_large": {"c": COFFIN_LARGE, "headrest": COFFIN_LARGE_HEADREST, "wood": "coffin_black", "band": "coffin_gilt",
                     "bands": (-0.25, -0.125, 0.125, 0.25), "eyes": (-0.295, -0.235), "eye_z": 0.052, "lid_y": -0.014, "gilt": True},
}


def build_coffin(b, M, style="coffin"):
    """The mummy's coffin: a commoner's painted box against the wall, empty and open, its lid shoved off and leaning
    against the wall behind it, torn wrappings hanging over the front rim where the mummy climbed out.
    style "coffin_large": the mummy priest's, larger, black with resin and gilded: gold rim caps, gold bands and
    eyes, a gold ankh in the middle of the front."""
    st = COFFIN_STYLE[style]
    c, wood, gilt = st["c"], M[st["wood"]], st["gilt"]
    hx, w, rim, fl = c["half_x"], c["wall"], c["rim"], c["floor"]
    yc, hy = (c["y0"] + c["y1"]) / 2, (c["y1"] - c["y0"]) / 2
    ox, oy = hx + w, hy + w
    b.add(place(box(2 * ox, 2 * oy, fl), loc=(0, yc, fl / 2)), wood, "root")
    for sy in (-1, 1):  # front and back walls
        b.add(place(box(2 * ox, w, rim), loc=(0, yc + sy * (hy + w / 2), rim / 2)), wood, "root")
    for sx in (-1, 1):  # end walls
        b.add(place(box(w, 2 * hy, rim), loc=(sx * (hx + w / 2), yc, rim / 2)), wood, "root")
    if gilt:  # gold caps along the rim
        cap = 0.006
        for sy in (-1, 1):
            b.add(place(box(2 * ox + 0.004, w + 0.004, cap), loc=(0, yc + sy * (hy + w / 2), rim + cap / 2)), M["gold"], "root")
        for sx in (-1, 1):
            b.add(place(box(w + 0.004, 2 * hy, cap), loc=(sx * (hx + w / 2), yc, rim + cap / 2)), M["gold"], "root")
    # Pitch-black inside (resin poured over the body), a little proud of the boards.
    e = 0.0008
    b.add(place(box(2 * hx, 2 * hy, 0.001), loc=(0, yc, fl + 0.0005)), M["pitch"], "root")
    for sy in (-1, 1):
        b.add(place(box(2 * hx, 0.001, rim - fl - 0.004), loc=(0, yc + sy * (hy - e), (rim + fl) / 2 - 0.002)), M["pitch"], "root")
    for sx in (-1, 1):
        b.add(place(box(0.001, 2 * hy, rim - fl - 0.004), loc=(sx * (hx - e), yc, (rim + fl) / 2 - 0.002)), M["pitch"], "root")
    # Headrest (wooden pillow: foot, column, curved top) under the head.
    hr_x, hr_h = st["headrest"]
    b.add(place(box(0.03, 0.05, 0.004), loc=(hr_x, yc, fl + 0.002)), M["coffin_dark"], "root")
    b.add(place(box(0.012, 0.016, hr_h), loc=(hr_x, yc, fl + hr_h / 2)), M["coffin_dark"], "root")
    cradle = [(V((hr_x, yc + 0.034 * math.sin(a), fl + hr_h + 0.012 * (1 - math.cos(a)))), 0.012, 0.0025) for a in (-1.2, -0.6, 0.0, 0.6, 1.2)]
    b.add(tube(cradle, sub=2, n=6, ref=V((0, 0, 1))), M["coffin_dark"], "root")

    # Painted front: a band under the rim, vertical bands, wedjat eyes near the head end.
    front = c["y0"] - w - 0.0012
    band, line = M[st["band"]], M["gold" if gilt else "black"]
    b.add(place(box(2 * ox - 0.01, 0.002, 0.014), loc=(0, front, rim - 0.011)), band, "root")
    for x in st["bands"]:
        b.add(place(box(0.012, 0.002, rim - 0.026), loc=(x, front, (rim - 0.026) / 2 + 0.004)), band, "root")
    for ex in st["eyes"]:
        ce = V((ex, front - 0.0012, st["eye_z"]))
        b.add(ellipsoid(ce, (0.014, 0.0015, 0.0065), n=12, rings=4, axis=V((0, 0, 1)), ref=V((0, 1, 0))), M["eye_white"], "root")
        b.add(ellipsoid(ce + V((0, -0.0012, 0)), (0.005, 0.0012, 0.0052), n=8, rings=3), M["black"], "root")
        b.add(curve([ce + V((-0.016, -0.001, 0.009)), ce + V((0, -0.001, 0.014)), ce + V((0.017, -0.001, 0.01))], 0.0016, n=4), line, "root")
        b.add(curve([ce + V((-0.003, -0.001, -0.006)), ce + V((-0.004, -0.001, -0.018)), ce + V((-0.011, -0.001, -0.022))], 0.0014, n=4), line, "root")
        b.add(curve([ce + V((0.004, -0.001, -0.006)), ce + V((0.012, -0.001, -0.02)), ce + V((0.02, -0.001, -0.017)), ce + V((0.018, -0.001, -0.011))], 0.0014, n=4),
              line, "root")
    if gilt:  # a gold ankh in the middle of the front
        y = front - 0.0015
        loop = [V((0.011 * math.sin(2 * math.pi * i / 12), y, 0.068 + 0.014 * math.cos(2 * math.pi * i / 12))) for i in range(12)]
        b.add(tube([(p, 0.0022, 0.0022) for p in loop], sub=2, n=5, closed=True), M["gold"], "root")
        b.add(place(box(0.032, 0.0025, 0.0045), loc=(0, y, 0.0515)), M["gold"], "root")
        b.add(place(box(0.0055, 0.0025, 0.036), loc=(0, y, 0.031)), M["gold"], "root")

    # Lid shoved off: stood on the back wall, leaning against the tomb wall, slid towards the foot end and askew.
    length = 2 * ox + 0.01
    lid = transform(vault_lid(length), lambda v: V((v.x - length / 2, v.y * oy / 0.066, v.z)))
    lean = rot(z=1.5) @ rot(y=-4) @ rot(x=78)
    lid_at = (0.045, st["lid_y"], rim + oy * math.sin(math.radians(78)) + 0.004)
    b.add(place(lid, lean, lid_at), wood, "root")
    lid_band = transform(place(box(length - 0.03, 0.022, 0.003), loc=(0, 0, 0.036)), lambda v: V(v))
    b.add(place(lid_band, lean, lid_at), band, "root")

    # Torn wrappings over the front rim: from the inner floor, over the rim, down the front, frayed on the floor.
    y_in, y_out = c["y0"] + 0.01, c["y0"] - w
    for x0, dx, end in ((0.04, 0.012, -0.30), (-0.09, -0.01, -0.27)):
        pts = [(x0 - dx, y_in + 0.03, fl + 0.003), (x0 - dx * 0.5, y_in, rim * 0.6), (x0, c["y0"] - w / 2, rim + 0.003), (x0 + dx * 0.3, y_out - 0.003, rim - 0.006),
               (x0 + dx * 0.7, y_out - 0.004, rim * 0.4), (x0 + dx, y_out - 0.01, 0.003), (x0 + dx * 1.6, end, 0.0015)]
        b.add(tube([(V(p), 0.007, 0.0015) for p in pts], sub=3, n=6, ref=V((0, -1, 0.4))), M["wrap_plain"], "root")


# ---------------------------------------------------------------- water props
# Plants in half water cells (plan water-decorations). Modelled at their real height, not enlarged: the basin floor
# lies WATER_BASIN_DEPTH and the surface WATER_SURFACE below the row's floor (src/sim/model/render_config.h, 40 units
# a tile). The engine sways the standing ones (x sheared by the height over the basin floor) and bobs the floating
# ones (decorSway / decorBob in src/graphics/dungeon/dungeon_render_decor.cpp).

BASIN_Z = -15.0 / 40
SURFACE_Z = -3.0 / 40
PAD_Z = SURFACE_Z + 0.004  # floating leaves, just over the surface


def pad(c, r, yaw, seed, notch=0.3, cup=0.012):
    """A floating lotus leaf: a disc with its V slit, the rim turned up a little."""
    rnd = random.Random(seed)
    wob = [rnd.uniform(0, 6.28) for _ in range(2)]
    c = V(c)

    def fn(u, v):
        th = notch / 2 + (2 * math.pi - notch) * u
        rr = r * v * (1 + 0.04 * math.sin(5 * th + wob[0]))
        a = th + math.radians(yaw)
        return c + V((rr * math.cos(a), rr * math.sin(a) * 0.9, cup * v ** 3 + 0.003 * math.sin(3 * th + wob[1]) * v))

    return surface(fn, 18, 3)


def petal(base, direction, length, width, lift, cup=0.35):
    """A pointed lotus petal from base along direction (horizontal angle, degrees), rising by lift (degrees), cupped."""
    yaw, up = math.radians(direction), math.radians(lift)
    along = V((math.cos(yaw) * math.cos(up), math.sin(yaw) * math.cos(up), math.sin(up)))
    side = V((-math.sin(yaw), math.cos(yaw), 0.0))
    normal = side.cross(along).normalized()
    base = V(base)

    def fn(u, v):
        w = width * math.sin(math.pi * min(1.0, v * 0.85 + 0.15)) * (1 - v) ** 0.35
        s = (u - 0.5) * 2
        return base + along * (length * v) + side * (w * s) + normal * (cup * w * (1 - s * s))

    return surface(fn, 4, 6)


def lotus_flower(b, M, c, size=1.0):
    """Blue lotus (Nymphaea caerulea): a star of pointed petals in two rings, a gold heart, on a short stem."""
    c = V(c)
    b.add(rod(c + V((0, 0, -0.08)), c, 0.006 * size, n=5), M["stem"], "root")
    b.add(ellipsoid(c + V((0, 0, 0.004 * size)), (0.012 * size, 0.012 * size, 0.008 * size), n=8, rings=4), M["sepal"], "root")
    for k in range(5):  # green sepals, flat out
        b.add(petal(c, 18 + 72 * k, 0.052 * size, 0.014 * size, 8, 0.2), M["sepal"], "root")
    for k in range(8):  # outer petals, open
        b.add(petal(c + V((0, 0, 0.004 * size)), 45 * k, 0.06 * size, 0.014 * size, 32), M["lotus"], "root")
    for k in range(7):  # inner ring, more upright
        b.add(petal(c + V((0, 0, 0.007 * size)), 25 + 51.4 * k, 0.045 * size, 0.011 * size, 58), M["lotus"], "root")
    b.add(ellipsoid(c + V((0, 0, 0.016 * size)), (0.011 * size, 0.011 * size, 0.01 * size), n=8, rings=4), M["stamen"], "root")


def build_water_reeds(b, M):
    """Papyrus: a clump of triangular stems rising out of the basin, each crowned by its umbel of fine rays."""
    rnd = random.Random(41)
    stems = [(-0.1, -0.12, 0.66, -8), (-0.03, -0.08, 0.78, 3), (0.05, -0.15, 0.6, 10), (0.11, -0.07, 0.7, 14), (-0.16, -0.06, 0.52, -16),
             (0.0, -0.2, 0.5, 2), (0.15, -0.17, 0.44, 20), (-0.07, -0.22, 0.4, -6)]
    for k, (x, y, top, lean) in enumerate(stems):
        base = V((x * 0.5, y * 0.6 - 0.03, BASIN_Z))
        tip = V((x + math.sin(math.radians(lean)) * 0.12, y, top - 0.38))
        mid = base.lerp(tip, 0.55) + V((0.01 * rnd.uniform(-1, 1), 0, 0))
        b.add(tube([(base, 0.011, 0.011), (mid, 0.008, 0.008), (tip, 0.005, 0.005)], sub=3, n=3, caps=(False, True)), M["stem"], "root")
        b.add(tube([(base, 0.016, 0.016), (base + V((0, 0, 0.06)), 0.013, 0.013), (base + V((0, 0, 0.1)), 0.009, 0.009)], sub=1, n=5,
                   caps=(False, False)), M["sheath"], "root")
        # The umbel: rays bursting up and out, drooping at the tips.
        rays = 22
        for r in range(rays):
            a = 2 * math.pi * (r + rnd.random() * 0.5) / rays
            rise = rnd.uniform(0.3, 1.0)  # the outer rays droop
            spread = rnd.uniform(0.09, 0.15) * (1.15 - 0.3 * rise)
            out = V((math.cos(a), math.sin(a) * 0.75, 0.0))
            p1 = tip + out * spread * 0.5 + V((0, 0, 0.06 * rise + 0.015))
            p2 = tip + out * spread + V((0, 0, 0.07 * rise - 0.03))
            b.add(tube([(tip, 0.004, 0.004), (p1, 0.0035, 0.0035), (p2, 0.002, 0.002)], sub=2, n=3, caps=(False, False)), M["umbel"], "root")
        b.add(cone(tip - V((0, 0, 0.01)), V((0, 0, 1)), 0.035, 0.009, n=5), M["sheath"], "root")
    # A broken stem lying on the water, a few blades at the foot.
    b.add(rod((0.2, -0.3, PAD_Z), (0.02, -0.33, PAD_Z + 0.002), 0.005, n=3), M["sheath"], "root")
    for k in range(6):
        a = math.radians(-60 + 24 * k)
        foot = V((-0.12 + 0.05 * k, -0.1 - 0.02 * (k % 2), BASIN_Z))
        b.add(tube([(foot, 0.007, 0.002), (foot + V((math.sin(a) * 0.05, -0.02, 0.18)), 0.006, 0.002),
                    (foot + V((math.sin(a) * 0.13, -0.05, 0.3 + 0.03 * (k % 3))), 0.001, 0.001)], sub=3, n=4, ref=V((0, 1, 0)), caps=(False, False)),
              M["stem"], "root")


def build_water_weed(b, M):
    """Pondweed on the basin floor: ribbons waving up, all under the surface, and a few pebbles."""
    rnd = random.Random(52)
    top = SURFACE_Z - 0.03
    for k in range(16):
        x = rnd.uniform(-0.28, 0.28)
        y = rnd.uniform(-0.32, -0.05)
        h = rnd.uniform(0.14, top - BASIN_Z)
        bend = rnd.uniform(-0.08, 0.08)
        base = V((x, y, BASIN_Z))
        keys = [(base, 0.009, 0.002), (base + V((bend * 0.3, 0, h * 0.35)), 0.011, 0.002), (base + V((bend * 0.8, 0.01, h * 0.75)), 0.008, 0.002),
                (base + V((bend, 0.0, h)), 0.001, 0.001)]
        b.add(tube(keys, sub=3, n=4, ref=V((0, 1, 0)), caps=(False, False)), M["weed" if k % 3 else "weed_dark"], "root")
    for k, (x, y) in enumerate(((-0.2, -0.2), (0.05, -0.28), (0.22, -0.12), (-0.05, -0.12))):
        b.add(place(rock((0, 0, 0), (0.025, 0.02, 0.016), 60 + k), loc=(x, y, BASIN_Z)), M["stone_dark"], "root")


def build_water_pads(b, M):
    """Lotus leaves afloat, one still rolled up as it comes out of the water."""
    for c, r, yaw, seed in (((-0.14, -0.2, PAD_Z), 0.1, 30, 1), ((0.09, -0.27, PAD_Z), 0.085, 200, 2), ((0.1, -0.09, PAD_Z), 0.07, 110, 3),
                            ((-0.27, -0.33, PAD_Z), 0.05, 300, 4)):
        b.add(pad(c, r, yaw, seed), M["pad"], "root")
    curl = V((-0.02, -0.08, PAD_Z))
    b.add(tube([(curl - V((0, 0, 0.03)), 0.008, 0.008), (curl + V((0, 0, 0.03)), 0.014, 0.008), (curl + V((0.01, 0, 0.06)), 0.004, 0.004)], sub=2, n=6),
          M["pad"], "root")


def build_water_lotus(b, M):
    """Leaves afloat with a blue lotus in bloom over them and a closed bud (Nefertem's flower)."""
    for c, r, yaw, seed in (((-0.12, -0.18, PAD_Z), 0.1, 60, 5), ((0.14, -0.24, PAD_Z), 0.08, 250, 6), ((0.02, -0.33, PAD_Z), 0.06, 150, 7)):
        b.add(pad(c, r, yaw, seed), M["pad"], "root")
    lotus_flower(b, M, (0.02, -0.17, SURFACE_Z + 0.08), 1.7)
    bud = V((0.17, -0.1, SURFACE_Z + 0.06))
    b.add(rod(bud - V((0, 0, 0.09)), bud, 0.005, n=5), M["stem"], "root")
    b.add(ellipsoid(bud + V((0, 0, 0.022)), (0.012, 0.012, 0.03), n=8, rings=5), M["bud"], "root")


# ---------------------------------------------------------------- the Stargate (plan stargate-chamber)
# A ring of our own design that evokes it: no logo, no ripped asset. The engine's GATE_CENTRE_Y / GATE_CENTRE_Z
# (dungeon_render_decor.cpp) are GATE_Z and -GATE_Y; it turns the track round that centre and draws the lit chevron,
# modelled at the top, at each chevron k, CHEVRON_STEP * (k + 1) clockwise from the top.

GATE_Y, GATE_Z = -0.16, 0.48  # the ring's back face and its centre's height
GATE_R_IN, GATE_R_OUT = 0.335, 0.45
GATE_DEPTH = 0.075  # the lips' front, in front of the back face
GROOVE = (0.36, 0.405, 0.055)  # the track's groove: inner, outer radius, its floor's depth
CHEVRONS = 7
CHEVRON_STEP = 360.0 / CHEVRONS
TRACK_SIGNS = 39


def on_gate(geo, deg):
    """geo built at the top of the ring, turned deg counter-clockwise (as seen) round the ring's axis."""
    a = math.radians(deg)
    ca, sa = math.cos(a), math.sin(a)

    def fn(v):
        x, z = v.x, v.z - GATE_Z
        return V((x * ca - z * sa, v.y, GATE_Z + x * sa + z * ca))

    return transform(geo, fn)


def gate_revolve(b, M, profile, mats, n=96):
    """A lathe round the ring's axis (towards the camera): profile (radius, depth in front of the back face)."""
    revolve(b, M, profile, mats, n=n, r=rot(x=90), loc=(0, GATE_Y, GATE_Z))


def chevron_v(depth, lit):
    """A chevron's V at the top of the ring pointing in, its face depth in front of the back face, and a lamp at
    its tip. Returns [(geo, mat)]."""
    y = GATE_Y - depth
    parts = []
    top = GATE_Z + GATE_R_OUT + 0.03
    tip = GATE_Z + GATE_R_OUT - 0.035
    for s in (-1, 1):
        a, c = V((s * 0.04, y, top)), V((s * 0.006, y, tip))
        parts.append((tube([(a, 0.009, 0.007), (c, 0.008, 0.007)], sub=1, n=6, ref=V((0, -1, 0))), "chevron_lit" if lit else "chevron_dark"))
    parts.append((ellipsoid((0, y - 0.004, tip - 0.006), (0.011, 0.006, 0.011), n=10, rings=4, axis=V((0, -1, 0)), ref=V((0, 0, 1))),
                  "chevron_core" if lit else "chevron_dark"))
    return parts


def build_stargate(b, M):
    """The ring: a grey stone band on a stepped base, its front a groove between two lips where the track turns,
    seven chevron housings round the rim, each with a dark V; the inner face plain, the back dark."""
    gate_revolve(b, M, [(GATE_R_IN, 0.0), (GATE_R_OUT, 0.0), (GATE_R_OUT, GATE_DEPTH - 0.015), (GATE_R_OUT - 0.01, GATE_DEPTH),
                        (GROOVE[1], GATE_DEPTH), (GROOVE[1], GROOVE[2]), (GROOVE[0], GROOVE[2]), (GROOVE[0], GATE_DEPTH),
                        (GATE_R_IN + 0.01, GATE_DEPTH), (GATE_R_IN, GATE_DEPTH - 0.015), (GATE_R_IN, 0.0)],
                 ["gate_dark", "gate", "gate_light", "gate", "gate_dark", "gate_dark", "gate_dark", "gate", "gate_light", "gate_plain"])
    for k in range(CHEVRONS):
        deg = -CHEVRON_STEP * (k + 1)
        housing = place(prism([(-0.05, 0.0), (0.05, 0.0), (0.035, 0.07), (-0.035, 0.07)], GATE_DEPTH + 0.02), r=rot(x=90),
                        loc=(0, GATE_Y + 0.005, GATE_Z + GATE_R_OUT - 0.035))
        b.add(on_gate(housing, deg), M["gate_light"], "root")
        for geo, mat in chevron_v(GATE_DEPTH + 0.02, False):
            b.add(on_gate(geo, deg), M[mat], "root")
    # The base: a stepped stone plinth the ring stands in.
    b.add(place(box(0.62, 0.2, 0.05), loc=(0, GATE_Y - 0.03, 0.025)), M["stone"], "root")
    b.add(place(box(0.46, 0.16, 0.03), loc=(0, GATE_Y - 0.03, 0.065)), M["stone_dark"], "root")
    for s in (-1, 1):  # two feet hugging the ring's foot
        foot = place(prism([(0.0, 0.0), (0.12, 0.0), (0.04, 0.16)], 0.12), r=rot(x=90), loc=(0, GATE_Y + 0.02, 0.0))
        b.add(transform(foot, lambda v, s=s: V((s * (0.17 + v.x), v.y, v.z))), M["gate"], "root")


def build_stargate_track(b, M):
    """The ring's inner track, in its groove: a band of thirty-nine signs, each of a few raised strokes, and the
    lines between them. The engine turns it round the ring's axis."""
    r0, r1, d = GROOVE[0] + 0.002, GROOVE[1] - 0.002, GROOVE[2]
    gate_revolve(b, M, [(r0, d - 0.004), (r1, d - 0.004), (r1, d + 0.012), (r0, d + 0.012), (r0, d - 0.004)],
                 ["gate_dark", "gate_light", "gate_light", "gate_light"], n=117)
    rnd = random.Random(7)
    y = GATE_Y - d - 0.013
    mid = (r0 + r1) / 2
    for k in range(TRACK_SIGNS):
        deg = 360.0 * k / TRACK_SIGNS
        line = place(box(0.003, 0.004, r1 - r0), loc=(0.0, y, GATE_Z + mid))
        b.add(on_gate(place(line, None, (0, 0, 0)), deg + 180.0 / TRACK_SIGNS), M["gate_dark"], "root")
        for _ in range(rnd.randint(2, 3)):  # a sign: a few strokes
            w, h = rnd.uniform(0.004, 0.016), rnd.uniform(0.004, 0.02)
            x, z = rnd.uniform(-0.008, 0.008), rnd.uniform(-0.01, 0.01)
            stroke = place(box(w, 0.004, h), loc=(x, y, GATE_Z + mid + z))
            b.add(on_gate(stroke, deg), M["glyph"], "root")


def build_stargate_chevron(b, M):
    """A lit chevron (baked unlit): the V and its lamp glowing orange, just in front of a dark one, at the top."""
    for geo, mat in chevron_v(GATE_DEPTH + 0.026, True):
        b.add(geo, M[mat], "root")


def build_dial_device(b, M):
    """The dial device: a tapering stone pedestal, its round top tilted to the camera, two rings of nineteen sign keys
    round a red dome."""
    y0 = -0.3
    revolve(b, M, [(0.0, 0.0), (0.085, 0.0), (0.085, 0.02), (0.06, 0.04), (0.05, 0.17), (0.07, 0.19), (0.0, 0.19)],
            ["stone_dark", "stone_dark", "gate", "gate", "gate_light", "gate"], n=24, loc=(0, y0, 0))
    tilt = rot(x=35)  # its face to the camera
    top = V((0, y0, 0.205))

    def put(geo):
        return place(geo, tilt, top)

    b.add(put(revolve_geo([(0.0, -0.02), (0.12, -0.02), (0.125, 0.0), (0.0, 0.0)], n=40)), M["gate"], "root")
    for ring_r, count, size in ((0.1, 19, 0.016), (0.068, 19, 0.012)):
        for k in range(count):
            a = 2 * math.pi * (k + 0.5 * (ring_r < 0.09)) / count
            key = place(box(size, size * 1.2, 0.012), r=rot(z=math.degrees(a)), loc=(ring_r * math.cos(a), ring_r * math.sin(a), 0.006))
            b.add(put(key), M["glyph" if (k * 7) % 3 else "gate_light"], "root")
    b.add(put(ellipsoid((0, 0, 0.0), (0.04, 0.04, 0.03), n=18, rings=6)), M["dome"], "root")


def isis_statue():
    """Isis seated on a block throne on z = 0, facing -Y, hands on her knees: white linen sheath, yellow skin, a blue
    and gold wig, the throne sign of her name on her head. Returns [(geo, mat)]."""
    skin, dress = "coffin_yellow", "limestone_fresh"
    y = 0.0
    parts = [
        (place(box(0.062, 0.05, 0.068), loc=(0, y + 0.012, 0.034)), "paint_red"),  # the throne
        (place(box(0.066, 0.012, 0.11), loc=(0, y + 0.034, 0.055)), "paint_red"),  # its low back
        (tube([((0, y, 0.07), 0.022, 0.018), ((0, y - 0.002, 0.1), 0.017, 0.013), ((0, y - 0.002, 0.135), 0.022, 0.015),
               ((0, y - 0.001, 0.15), 0.025, 0.014)], sub=3, n=12, ref=V((0, -1, 0))), dress),
        (rod((0, y, 0.15), (0, y - 0.001, 0.163), 0.0065, n=8), skin),  # neck
        (ellipsoid((0, y - 0.004, 0.176), (0.0125, 0.0135, 0.015), n=12, rings=6), skin),
        (ellipsoid((0, y + 0.003, 0.178), (0.016, 0.015, 0.018), n=12, rings=6), "thoth_wig"),
        (ring((0, y - 0.002, 0.149), (0, -0.2, 1), 0.02, 0.013, 0.0028), "collar"),
        (place(box(0.02, 0.016, 0.008), loc=(0, y + 0.002, 0.199)), "gold"),  # the throne sign: seat ...
        (place(box(0.008, 0.016, 0.02), loc=(0.006, y + 0.002, 0.209)), "gold"),  # ... and its back
    ]
    for sx in (-1, 1):
        x = sx * 0.012
        parts += [
            (rod((x, y + 0.004, 0.074), (x, y - 0.05, 0.074), 0.011, 0.009, n=8), dress),  # thigh
            (rod((x, y - 0.052, 0.074), (x, y - 0.054, 0.008), 0.0085, 0.007, n=8), dress),  # shin
            (ellipsoid((x, y - 0.06, 0.004), (0.006, 0.011, 0.004), n=8, rings=4), skin),  # foot
            (rod((sx * 0.024, y, 0.143), (sx * 0.027, y - 0.012, 0.1), 0.0055, 0.005, n=6), skin),  # upper arm
            (rod((sx * 0.027, y - 0.012, 0.1), (sx * 0.014, y - 0.044, 0.085), 0.005, 0.0045, n=6), skin),  # forearm
            (ellipsoid((sx * 0.013, y - 0.05, 0.084), (0.005, 0.008, 0.003), n=6, rings=3), skin),  # hand
            (rod((sx * 0.011, y - 0.006, 0.172), (sx * 0.013, y - 0.01, 0.14), 0.0048, 0.004, n=6), "thoth_wig"),  # lappet
            (ellipsoid((sx * 0.0048, y - 0.0165, 0.178), (0.003, 0.0015, 0.0016), n=6, rings=3), "black"),  # eye
        ]
    return parts


def wing(sx, z, length, tiers=3):
    """A wing of Isis on the back wall (the plane y = y0 faces -Y): feather rows from the shoulder at x = 0 out
    to sx * length, the lower rows longer. Returns [(geo, mat)], flat slabs to be moved onto the wall."""
    up = rot(x=90)  # slab (x, y) -> wall (x, z), its thickness towards the camera
    parts = []
    for k in range(tiers):
        top = z - 0.013 * k
        reach = length * (0.55 + 0.45 * k / max(1, tiers - 1))
        drop = 0.012 + 0.012 * k
        pts = [(0.0, top), (sx * reach, top + 0.02 - 0.006 * k), (sx * reach, top + 0.02 - 0.006 * k - drop * 0.6),
               (0.0, top - drop)]
        if sx < 0:
            pts.reverse()
        parts.append((slab(pts, 0.004 + 0.001 * (tiers - k), up), ("gold", "paint_red", "regalia")[k % 3]))
    return parts


def naos(b, M, wall, emblem):
    """A shrine's naos (plans shrine-of-isis, shrines-of-the-gods): a small limestone naos on a plinth, open to the
    camera, its cornice and torus moulding painted, the back wall painted in the god's colour (`wall`, a material) with
    the god's emblem on it (`emblem`: [(geo, mat)] on the wall plane y = 0, its relief towards -Y, z from the floor).
    In front an offering table with loaves, dates and a faience cup. The god's statue goes in at STATUE_Y, NAOS_FLOOR."""
    stone, stone_hi = "limestone", "limestone_fresh"
    b.add(place(box(0.36, 0.23, 0.05), loc=(0, -0.115, 0.025)), M["stone_dark"], "root")  # plinth
    b.add(place(box(0.3, 0.2, 0.012), loc=(0, -0.105, 0.056)), M[stone], "root")  # the naos's floor
    z0, z1, w, d = NAOS_FLOOR, 0.34, 0.14, 0.2
    b.add(place(box(2 * w, 0.014, z1 - z0), loc=(0, -0.007, (z0 + z1) / 2)), M[stone], "root")  # back wall
    b.add(place(box(2 * w - 0.03, 0.002, z1 - z0 - 0.02), loc=(0, -0.015, (z0 + z1) / 2)), M[wall], "root")
    for sx in (-1, 1):
        b.add(place(box(0.016, d, z1 - z0), loc=(sx * (w - 0.008), -d / 2, (z0 + z1) / 2)), M[stone], "root")  # side wall
        b.add(place(box(0.024, 0.02, z1 - z0), loc=(sx * (w - 0.012), -d + 0.01, (z0 + z1) / 2)), M[stone_hi], "root")  # jamb
        b.add(rod((sx * w, -d, z0), (sx * w, -d, z1), 0.008, n=8), M["regalia"], "root")  # torus moulding
    add_parts(b, M, emblem, loc=(0, -0.016, 0))
    b.add(rod((-w, -d, z1), (w, -d, z1), 0.008, n=8), M["regalia"], "root")
    # The cavetto cornice: a band that leans out, under a flat top.
    cornice = [(-w - 0.01, -d - 0.002), (w + 0.01, -d - 0.002), (w + 0.01, 0.0), (-w - 0.01, 0.0)]
    b.add(slab(cornice, 0.012, loc=(0, 0, z1 + 0.004)), M["regalia"], "root")
    flare = [(-w - 0.025, -d - 0.022), (w + 0.025, -d - 0.022), (w + 0.025, 0.0), (-w - 0.025, 0.0)]
    b.add(slab(flare, 0.016, loc=(0, 0, z1 + 0.016)), M[stone], "root")
    # The offering table (a hotep slab on a stand) before the shrine.
    ty = -0.27
    b.add(rod((0, ty, 0.0), (0, ty, 0.07), 0.02, 0.016, n=12), M[stone], "root")
    b.add(place(box(0.13, 0.08, 0.012), loc=(0, ty, 0.076)), M[stone_hi], "root")
    for k, x in enumerate((-0.04, -0.015)):
        b.add(ellipsoid((x, ty + 0.01, 0.091), (0.014, 0.011, 0.008), n=10, rings=5), M["bread"], "root")
    for k in range(4):
        b.add(ellipsoid((0.022 + 0.008 * (k % 2), ty - 0.012 + 0.009 * (k // 2), 0.087 + 0.005 * (k == 3)),
                        (0.005, 0.004, 0.004), n=6, rings=3), M["date"], "root")
    b.add(revolve_geo_at((0.045, ty + 0.008, 0.082), [(0.0, 0.0), (0.006, 0.0), (0.011, 0.016), (0.0105, 0.017), (0.0, 0.004)]),
          M["faience"], "root")
    chips(b, M, ((-0.15, -0.26, 0.004), (0.16, -0.28, 0.005)), 110)


NAOS_FLOOR = 0.062  # the naos's floor, where the statue stands
STATUE_Y = -0.075  # the statue's place, between the back wall and the opening
EMBLEM_X, EMBLEM_Z = 0.085, 0.245  # the emblem pair beside the statue's head, on the back wall


def relief(pts, thick=0.004):
    """A flat convex slab on the wall plane: pts (x, z), its thickness towards -Y (the camera)."""
    return slab(pts, thick, rot(x=90))


def disc(c, r, thick=0.003):
    """A round relief on the wall plane, centre c (x, z)."""
    return ellipsoid((c[0], -thick, c[1]), (r, thick, r), n=16, rings=6)


def emblem_pair(fn):
    """fn(sx) -> [(geo, mat)] around (0, 0) on the wall plane; one each side of the statue, mirrored by sx."""
    parts = []
    for sx in (-1, 1):
        parts += [(place(geo, loc=(sx * EMBLEM_X, 0, EMBLEM_Z)), mat) for geo, mat in fn(sx)]
    return parts


def sun_emblem(sx):
    """Montu's sun disc, a uraeus rearing at its foot."""
    arc = [(0.029 * math.cos(math.radians(a)), -0.004, 0.029 * math.sin(math.radians(a))) for a in range(200, 345, 15)]
    return [(disc((0, 0), 0.026, 0.004), "gold"), (disc((0, 0), 0.016, 0.0055), "paint_red"),
            (curve(arc, 0.003, ref=V((0, -1, 0))), "regalia"),
            (ellipsoid((0.028, -0.006, -0.004), (0.004, 0.003, 0.006), n=8, rings=4), "regalia")]


def djed_emblem(sx):
    """Ptah's djed pillar: a shaft on a flared foot, four crossbars and a capital on top."""
    parts = [(relief([(-0.006, -0.045), (0.006, -0.045), (0.006, 0.02), (-0.006, 0.02)]), "gold"),
             (relief([(-0.012, -0.05), (0.012, -0.05), (0.007, -0.042), (-0.007, -0.042)], 0.005), "gold"),
             (relief([(-0.01, 0.044), (0.01, 0.044), (0.01, 0.052), (-0.01, 0.052)], 0.005), "gold")]
    for k in range(4):
        z = 0.022 + 0.0055 * k
        parts.append((relief([(-0.018, z), (0.018, z), (0.018, z + 0.0035), (-0.018, z + 0.0035)], 0.006), "lapis"))
    return parts


def ram_emblem(sx):
    """Amun's ram: a head in profile looking to the statue, its horn curled behind the eye."""
    f = -sx  # the muzzle points to the middle
    parts = [(ellipsoid((-f * 0.004, -0.003, 0.002), (0.015, 0.003, 0.012), n=12, rings=6), "amun_blue"),
             (ellipsoid((f * 0.014, -0.003, -0.006), (0.012, 0.003, 0.008), n=12, rings=6, axis=V((f * 0.5, 0, 1))), "amun_blue"),
             (ellipsoid((f * 0.003, -0.0065, 0.004), (0.0025, 0.0015, 0.0025), n=6, rings=3), "black")]
    horn = []
    for k in range(13):
        t = k / 12
        a = math.radians(90 + f * 400 * t)  # from the crown back, down and round
        r = 0.016 * (1 - 0.65 * t)
        horn.append((-f * 0.008 + r * math.cos(a), -0.006, 0.002 + r * math.sin(a)))
    parts.append((curve(horn, 0.0038, n=6, ref=V((0, -1, 0)), r_end=0.0018), "gold"))
    return parts


def scorpion_emblem(sx):
    """Serket's scorpion, head up: claws raised, four legs a side, the tail curled under it."""
    parts = [(ellipsoid((0, -0.003, 0.012), (0.009, 0.003, 0.011), n=12, rings=6), "gold"),
             (ellipsoid((0, -0.003, -0.003), (0.008, 0.003, 0.007), n=12, rings=6), "gold")]
    tail = [(0, -0.003, -0.008), (0, -0.003, -0.02), (0.002 * sx, -0.003, -0.032), (0.01 * sx, -0.003, -0.04),
            (0.017 * sx, -0.003, -0.034), (0.016 * sx, -0.003, -0.026)]
    parts.append((curve(tail, 0.004, n=6, ref=V((0, -1, 0)), r_end=0.0022), "gold"))
    parts.append((ellipsoid((0.013 * sx, -0.003, -0.023), (0.002, 0.002, 0.004), n=6, rings=3), "paint_red"))  # sting
    for s in (-1, 1):
        parts.append((curve([(s * 0.005, -0.003, 0.02), (s * 0.012, -0.003, 0.027), (s * 0.014, -0.003, 0.035)], 0.0022, n=5,
                            ref=V((0, -1, 0))), "gold"))
        parts.append((ellipsoid((s * 0.015, -0.003, 0.041), (0.0045, 0.0025, 0.007), n=8, rings=4), "gold"))  # claw
        for k in range(4):
            z = 0.014 - 0.006 * k
            parts.append((rod((s * 0.006, -0.003, z), (s * 0.017, -0.003, z - 0.004 - 0.002 * k), 0.0014, n=5), "gold"))
    return parts


def standing_legs(skin, stride):
    """Two legs from the hips (z 0.1) to the feet on z = 0, facing -Y; the left one (+X) forward by `stride`."""
    parts = []
    for sx in (-1, 1):
        x, fy = sx * 0.011, -stride if sx > 0 else 0.0
        knee = (x, fy * 0.5 - 0.003, 0.052)
        parts += [(rod((x, 0, 0.1), knee, 0.0105, 0.008, n=8), skin), (rod(knee, (x, fy, 0.008), 0.0075, 0.006, n=8), skin),
                  (ellipsoid((x, fy - 0.006, 0.004), (0.0055, 0.011, 0.004), n=8, rings=4), skin)]
    return parts


def montu_statue():
    """Montu striding, falcon-headed: red-brown skin, a white kilt, a blue and gold wig, the sun disc between two tall
    plumes on his head; his right hand (-X) holds a khopesh up, the left hangs. Base on z = 0, facing -Y."""
    skin = "skin_male"
    parts = standing_legs(skin, 0.03)
    parts += [
        (tube([((0, 0, 0.072), 0.027, 0.02), ((0, 0, 0.1), 0.021, 0.016), ((0, 0, 0.116), 0.019, 0.015)], sub=2, n=12,
              ref=V((0, -1, 0))), "kilt"),
        (tube([((0, 0, 0.114), 0.018, 0.013), ((0, -0.001, 0.145), 0.025, 0.015), ((0, 0, 0.162), 0.028, 0.013)], sub=3,
              n=12, ref=V((0, -1, 0))), skin),
        (rod((0, 0, 0.16), (0, -0.001, 0.176), 0.0068, n=8), skin),
        (ring((0, -0.001, 0.161), (0, -0.2, 1), 0.021, 0.013, 0.003), "collar"),
    ]
    head = V((0, -0.003, 0.188))
    parts += [
        (ellipsoid(head, (0.0125, 0.0145, 0.014), n=12, rings=6), "falcon"),
        (ellipsoid(head + V((0, 0.006, 0.002)), (0.016, 0.014, 0.017), n=12, rings=6), "thoth_wig"),
        (curve([head + V((0, -0.012, 0.0)), head + V((0, -0.02, -0.004)), head + V((0, -0.021, -0.011))], 0.0045, n=6,
               r_end=0.0012), "coffin_yellow"),  # the hooked beak
    ]
    for sx in (-1, 1):
        parts += [
            (ellipsoid(head + V((sx * 0.009, -0.009, 0.002)), (0.0032, 0.003, 0.0032), n=6, rings=3), "falcon_light"),
            (ellipsoid(head + V((sx * 0.0105, -0.0105, 0.002)), (0.0018, 0.0016, 0.0018), n=6, rings=3), "black"),
            (rod((sx * 0.012, -0.006, 0.188), (sx * 0.014, -0.01, 0.158), 0.005, 0.004, n=6), "thoth_wig"),  # lappet
        ]
    # The crown: the sun disc, a uraeus in front, two tall plumes behind it.
    crown = head + V((0, 0.002, 0.027))
    parts += [
        (ellipsoid(crown, (0.014, 0.004, 0.014), n=14, rings=6), "gold"),
        (curve([head + V((0, -0.012, 0.012)), head + V((0, -0.015, 0.02)), head + V((0, -0.014, 0.027))], 0.0028, n=5), "regalia"),
    ]
    for sx in (-1, 1):
        parts.append((ellipsoid(crown + V((sx * 0.006, 0.006, 0.019)), (0.005, 0.004, 0.022), n=8, rings=6), "plume"))
    # The left arm hangs, the right one holds the khopesh up before the chest, its blade curving out.
    parts += [(rod((0.027, 0, 0.158), (0.031, 0, 0.125), 0.0058, 0.005, n=6), skin),
              (rod((0.031, 0, 0.125), (0.029, -0.004, 0.095), 0.005, 0.0045, n=6), skin),
              (ellipsoid((0.029, -0.005, 0.089), (0.005, 0.005, 0.007), n=6, rings=3), skin),
              (rod((-0.027, 0, 0.158), (-0.033, -0.004, 0.126), 0.0058, 0.005, n=6), skin),
              (rod((-0.033, -0.004, 0.126), (-0.034, -0.03, 0.135), 0.005, 0.0045, n=6), skin),
              (ellipsoid((-0.034, -0.035, 0.136), (0.0055, 0.006, 0.006), n=6, rings=3), skin)]
    h = V((-0.034, -0.036, 0.136))
    parts += [(rod(h + V((0, 0, -0.01)), h + V((0, 0, 0.012)), 0.0028, n=6), "black"),
              (rod(h + V((0, 0, 0.012)), h + V((0, 0, 0.03)), 0.0026, n=6), "gold"),
              (tube([(h + V((0, 0, 0.03)), 0.003, 0.0016), (h + V((-0.005, 0, 0.045)), 0.006, 0.0016),
                     (h + V((-0.017, 0, 0.053)), 0.0075, 0.0016), (h + V((-0.029, 0, 0.049)), 0.006, 0.0016),
                     (h + V((-0.035, 0, 0.04)), 0.0015, 0.0012)], sub=3, n=8, ref=V((0, -1, 0))), "gold")]  # the sickle blade
    return parts


def ptah_statue():
    """Ptah standing mummiform on a low pedestal: a white shroud, green face and hands, a blue skullcap, a straight
    beard; his hands hold the was-djed sceptre before him (an ankh and a djed under the was's head). Faces -Y."""
    skin, cap = "ptah_green", "lapis"
    parts = [
        (place(box(0.05, 0.06, 0.012), loc=(0, -0.005, 0.006)), "limestone_fresh"),  # the pedestal
        (tube([((0, 0, 0.012), 0.02, 0.018), ((0, 0, 0.06), 0.022, 0.018), ((0, 0, 0.12), 0.026, 0.019),
               ((0, -0.001, 0.15), 0.027, 0.018), ((0, 0, 0.162), 0.022, 0.014)], sub=3, n=14, ref=V((0, -1, 0))), "shroud"),
        (ellipsoid((0, -0.012, 0.016), (0.014, 0.012, 0.005), n=10, rings=4), "shroud"),  # the feet under the shroud
        (rod((0, 0, 0.16), (0, -0.001, 0.172), 0.0066, n=8), skin),
        (ring((0, -0.001, 0.158), (0, -0.2, 1), 0.021, 0.014, 0.0032), "collar"),
        (ellipsoid((0, 0.008, 0.162), (0.007, 0.006, 0.012), n=8, rings=4), "gold"),  # the menat behind the neck
    ]
    head = V((0, -0.003, 0.184))
    parts += [
        (ellipsoid(head, (0.0125, 0.0135, 0.0145), n=12, rings=6), skin),
        (ellipsoid(head + V((0, 0.002, 0.005)), (0.0135, 0.0145, 0.0115), n=12, rings=6), cap),  # the skullcap
        (rod(head + V((0, -0.012, -0.011)), head + V((0, -0.013, -0.03)), 0.0032, 0.0034, n=6), "regalia"),  # the beard
    ]
    for sx in (-1, 1):
        parts.append((ellipsoid(head + V((sx * 0.0048, -0.0125, -0.001)), (0.003, 0.0015, 0.0017), n=6, rings=3), "black"))
        parts.append((ellipsoid((sx * 0.007, -0.025, 0.128), (0.0065, 0.006, 0.0075), n=6, rings=3), skin))  # the fists
    # The was-djed sceptre, upright before him: a forked foot, the shaft, an ankh, a djed, the was's head.
    y = -0.031
    parts += [(rod((0, y, 0.014), (0, y, 0.122), 0.0026, n=6), "gold"),
              (rod((0, y, 0.014), (-0.004, y, 0.006), 0.002, n=5), "gold"), (rod((0, y, 0.014), (0.004, y, 0.006), 0.002, n=5), "gold"),
              (rod((0, y, 0.122), (0, y, 0.136), 0.0024, n=6), "gold"),
              (rod((-0.007, y, 0.136), (0.007, y, 0.136), 0.0022, n=5), "gold"),
              (ring((0, y, 0.1435), (0, 1, 0), 0.005, 0.0068, 0.0019, n=12), "gold"),
              (curve([(0, y, 0.15), (0, y, 0.154), (0.005, y, 0.157), (0.009, y, 0.154)], 0.0022, n=5, ref=V((0, -1, 0))), "gold")]
    for k in range(3):
        parts.append((rod((-0.0055, y, 0.124 + 0.0035 * k), (0.0055, y, 0.124 + 0.0035 * k), 0.0017, n=5), "lapis"))
    return parts


def seated_body(skin, dress, kilt=None):
    """A figure seated on a block throne on z = 0, facing -Y, hands on the knees (Isis's pose, isis_statue). kilt: a
    man's, his chest bare (skin) over it. Returns ([(geo, mat)], the head's centre)."""
    y = 0.0
    torso = [((0, y, 0.07), 0.022, 0.018), ((0, y - 0.002, 0.1), 0.017, 0.013), ((0, y - 0.002, 0.135), 0.022, 0.015),
             ((0, y - 0.001, 0.15), 0.025, 0.014)]
    parts = [(place(box(0.062, 0.05, 0.068), loc=(0, y + 0.012, 0.034)), "paint_red"),
             (place(box(0.066, 0.012, 0.11), loc=(0, y + 0.034, 0.055)), "paint_red")]
    if kilt:
        parts += [(tube(torso[:2], sub=2, n=12, ref=V((0, -1, 0))), kilt), (tube(torso[1:], sub=3, n=12, ref=V((0, -1, 0))), skin)]
    else:
        parts.append((tube(torso, sub=3, n=12, ref=V((0, -1, 0))), dress))
    head = V((0, y - 0.004, 0.176))
    parts += [(rod((0, y, 0.15), (0, y - 0.001, 0.163), 0.0065, n=8), skin), (ellipsoid(head, (0.0125, 0.0135, 0.015), n=12, rings=6), skin),
              (ring((0, y - 0.002, 0.149), (0, -0.2, 1), 0.02, 0.013, 0.0028), "collar")]
    leg = kilt or dress
    for sx in (-1, 1):
        x = sx * 0.012
        parts += [
            (rod((x, y + 0.004, 0.074), (x, y - 0.05, 0.074), 0.011, 0.009, n=8), leg),  # thigh
            (rod((x, y - 0.052, 0.074), (x, y - 0.054, 0.008), 0.0085, 0.007, n=8), skin if kilt else dress),  # shin
            (ellipsoid((x, y - 0.06, 0.004), (0.006, 0.011, 0.004), n=8, rings=4), skin),  # foot
            (rod((sx * 0.024, y, 0.143), (sx * 0.027, y - 0.012, 0.1), 0.0055, 0.005, n=6), skin),  # upper arm
            (rod((sx * 0.027, y - 0.012, 0.1), (sx * 0.014, y - 0.044, 0.085), 0.005, 0.0045, n=6), skin),  # forearm
            (ellipsoid((sx * 0.013, y - 0.05, 0.084), (0.005, 0.008, 0.003), n=6, rings=3), skin),  # hand
            (ellipsoid((sx * 0.0048, y - 0.0165, 0.178), (0.003, 0.0015, 0.0016), n=6, rings=3), "black"),  # eye
        ]
    return parts, head


def amun_statue():
    """Amun seated like Isis: blue skin, a white kilt, a straight beard, the flat red crown with two tall plumes; an
    ankh in his right hand on the knee. Base on z = 0, facing -Y."""
    parts, head = seated_body("amun_blue", None, "kilt")
    parts += [(rod(head + V((0, -0.011, -0.011)), head + V((0, -0.012, -0.03)), 0.0032, 0.0034, n=6), "regalia")]  # beard
    top = head + V((0, 0.001, 0.011))
    parts += [(revolve_geo_at(top, [(0.0, 0.0), (0.013, 0.0), (0.015, 0.012), (0.0, 0.012)], 14), "paint_red")]  # the crown
    for sx in (-1, 1):
        parts.append((place(box(0.009, 0.004, 0.05), loc=top + V((sx * 0.0055, 0.002, 0.012 + 0.025))), "plume_amun"))
        parts.append((rod(top + V((sx * 0.012, -0.008, 0.0)), top + V((sx * 0.013, -0.006, -0.03)), 0.0045, 0.0038, n=6), "lapis"))
    a = V((-0.013, -0.056, 0.084))  # the ankh in his right hand, upright before the knee
    parts += [(rod(a + V((0, 0, -0.02)), a + V((0, 0, 0.01)), 0.0022, n=5), "gold"),
              (rod(a + V((-0.008, 0, 0.01)), a + V((0.008, 0, 0.01)), 0.0022, n=5), "gold"),
              (ring(a + V((0, 0, 0.019)), (0, 1, 0), 0.0055, 0.0075, 0.0019, n=12), "gold")]
    return parts


def serket_statue():
    """Serket standing: a white sheath dress, yellow skin, a blue and white wig, her scorpion on her head (its back
    to the camera, head up); her right hand holds an ankh down, her left lies on her breast. Base
    on z = 0, facing -Y."""
    skin = "coffin_yellow"
    parts = [
        (tube([((0, 0, 0.006), 0.016, 0.014), ((0, 0, 0.05), 0.019, 0.016), ((0, 0, 0.1), 0.022, 0.016),
               ((0, -0.001, 0.14), 0.022, 0.015), ((0, 0, 0.155), 0.025, 0.014)], sub=3, n=14, ref=V((0, -1, 0))), "limestone_fresh"),
        (rod((0, 0, 0.154), (0, -0.001, 0.168), 0.0063, n=8), skin),
        (ring((0, -0.001, 0.154), (0, -0.2, 1), 0.02, 0.013, 0.0028), "collar"),
    ]
    for sx in (-1, 1):
        parts.append((ellipsoid((sx * 0.008, -0.016, 0.005), (0.0055, 0.01, 0.004), n=8, rings=4), skin))  # feet
    head = V((0, -0.004, 0.181))
    parts += [(ellipsoid(head, (0.0122, 0.013, 0.0145), n=12, rings=6), skin),
              (ellipsoid(head + V((0, 0.007, 0.002)), (0.0158, 0.0145, 0.0175), n=12, rings=6), "thoth_wig")]
    for sx in (-1, 1):
        parts.append((rod((sx * 0.011, -0.006, 0.18), (sx * 0.012, -0.009, 0.15), 0.0048, 0.004, n=6), "thoth_wig"))
        parts.append((ellipsoid(head + V((sx * 0.0047, -0.0123, 0.002)), (0.003, 0.0015, 0.0016), n=6, rings=3), "black"))
    # Her right arm (-X) down, the ankh hanging from the hand; the left across the breast.
    parts += [(rod((-0.024, 0, 0.15), (-0.028, 0, 0.118), 0.0055, 0.005, n=6), skin),
              (rod((-0.028, 0, 0.118), (-0.026, -0.004, 0.09), 0.005, 0.0045, n=6), skin),
              (ellipsoid((-0.026, -0.005, 0.085), (0.0045, 0.0045, 0.006), n=6, rings=3), skin),
              (rod((0.024, 0, 0.15), (0.028, -0.008, 0.12), 0.0055, 0.005, n=6), skin),
              (rod((0.028, -0.008, 0.12), (0.002, -0.021, 0.132), 0.005, 0.0045, n=6), skin),
              (ellipsoid((-0.001, -0.022, 0.133), (0.006, 0.004, 0.0045), n=6, rings=3), skin)]
    a = V((-0.026, -0.006, 0.07))
    parts += [(rod(a + V((0, 0, -0.022)), a + V((0, 0, 0.01)), 0.0022, n=5), "gold"),
              (rod(a + V((-0.008, 0, -0.001)), a + V((0.008, 0, -0.001)), 0.0022, n=5), "gold"),
              (ring(a + V((0, 0, 0.012)), (0, 1, 0), 0.0055, 0.0075, 0.0019, n=12), "gold")]
    # The scorpion on her head, seen from above as on her crowns: head up, the claws raised, the tail curled under.
    s = head + V((0, -0.004, 0.029))
    parts += [(place(transform(geo, lambda v: V(v) * 0.45), loc=s), mat) for geo, mat in scorpion_emblem(1)]
    return parts


def build_shrine_isis(b, M):
    """The Shrine of Isis (plan shrine-of-isis): the naos's back wall blue; Isis spreads her wings behind her seated
    statue. The player prays here."""
    naos(b, M, "paint_blue", wing(-1, 0.255, 0.11) + wing(1, 0.255, 0.11))
    add_parts(b, M, isis_statue(), loc=(0, STATUE_Y, NAOS_FLOOR), scale=1.15)


def build_shrine_montu(b, M):
    """The Shrine of Montu (plan shrines-of-the-gods): a red back wall with a sun disc each side, Montu striding with
    his khopesh."""
    naos(b, M, "wall_montu", emblem_pair(sun_emblem))
    add_parts(b, M, montu_statue(), loc=(0, STATUE_Y, NAOS_FLOOR), scale=0.97)


def build_shrine_ptah(b, M):
    """The Shrine of Ptah (plan shrines-of-the-gods): a green back wall with a djed pillar each side, Ptah standing
    mummiform with his sceptre."""
    naos(b, M, "wall_ptah", emblem_pair(djed_emblem))
    add_parts(b, M, ptah_statue(), loc=(0, STATUE_Y, NAOS_FLOOR), scale=1.15)


def build_shrine_amun(b, M):
    """The Shrine of Amun (plan shrines-of-the-gods): an ochre back wall with a blue ram's head each side, Amun seated
    in his tall plumes."""
    naos(b, M, "wall_amun", emblem_pair(ram_emblem))
    add_parts(b, M, amun_statue(), loc=(0, STATUE_Y, NAOS_FLOOR), scale=0.97)


def build_shrine_serket(b, M):
    """The Shrine of Serket (plan shrines-of-the-gods): a black back wall with a gold scorpion each side, Serket
    standing with her scorpion on her head."""
    naos(b, M, "wall_serket", emblem_pair(scorpion_emblem))
    add_parts(b, M, serket_statue(), loc=(0, STATUE_Y, NAOS_FLOOR), scale=1.05)


def osiris_enthroned():
    """Osiris seated on his throne (plan weighing-of-the-heart): green skin, wrapped in white linen to the neck, the
    atef crown (the white crown between two plumes), crook and flail crossed on his chest. Base on z = 0, facing -Y."""
    parts, head = seated_body("osiris_green", "kilt")
    parts += [(rod(head + V((0, -0.011, -0.011)), head + V((0, -0.013, -0.03)), 0.0032, 0.0036, n=6), "regalia")]  # beard
    top = head + V((0, 0.001, 0.009))
    parts.append((revolve_geo_at(top, [(0.0, 0.0), (0.013, 0.0), (0.014, 0.014), (0.011, 0.03), (0.006, 0.042),
                                       (0.0, 0.045)], 14), "limestone_fresh"))  # the white crown
    parts.append((ellipsoid(top + V((0, 0, 0.047)), (0.0045, 0.0045, 0.0045), n=8, rings=4), "gold"))
    for sx in (-1, 1):
        parts.append((ellipsoid(top + V((sx * 0.017, 0.002, 0.026)), (0.0035, 0.006, 0.026), n=8, rings=6), "plume"))
    chest = head + V((0, -0.018, -0.05))
    parts.append((curve([chest + V((0.012, -0.004, -0.018)), chest + V((-0.01, -0.006, 0.012)), chest + V((-0.016, -0.006, 0.02)),
                         chest + V((-0.021, -0.005, 0.016))], 0.0024, n=6), "regalia"))  # the crook
    parts.append((rod(chest + V((-0.012, -0.004, -0.018)), chest + V((0.014, -0.006, 0.014)), 0.0022, n=6), "regalia"))  # the flail
    for k in range(3):
        tip = chest + V((0.015 + 0.002 * k, -0.006, 0.014))
        parts.append((curve([tip, tip + V((0.006 + 0.002 * k, -0.002, -0.01)), tip + V((0.008 + 0.003 * k, -0.001, -0.024))], 0.0016, n=4),
                      "regalia"))
    return parts


def build_scales(b, M):
    """The scales of the judgment (plan weighing-of-the-heart): a balance on a stand, the heart in the left pan, the
    feather of Maat in the right, level; Thoth beside it with his pen; Osiris enthroned behind on a dais. The player is
    weighed here (interact)."""
    # The dais of the judge, back right, and Osiris on it.
    b.add(place(box(0.15, 0.12, 0.03), loc=(0.15, -0.07, 0.015)), M["stone_dark"], "root")
    b.add(place(box(0.152, 0.004, 0.01), loc=(0.15, -0.131, 0.024)), M["paint_blue"], "root")
    add_parts(b, M, osiris_enthroned(), rot(z=-12), (0.15, -0.06, 0.03), scale=1.15)
    # The balance: a post on a stepped base, a beam with a plumb line, two pans on cords.
    bx, by = -0.04, -0.2
    b.add(place(box(0.09, 0.07, 0.016), loc=(bx, by, 0.008)), M["stone"], "root")
    b.add(place(box(0.06, 0.05, 0.014), loc=(bx, by, 0.023)), M["limestone"], "root")
    top = 0.255
    b.add(rod((bx, by, 0.03), (bx, by, top), 0.006, 0.005, n=10), M["wood"], "root")
    b.add(ellipsoid((bx, by, top + 0.012), (0.009, 0.009, 0.012), n=10, rings=5), M["gold"], "root")  # the finial
    b.add(ellipsoid((bx, by - 0.003, top + 0.035), (0.0035, 0.0025, 0.016), n=8, rings=5), M["plume"], "root")  # Maat's feather
    half = 0.105
    b.add(rod((bx - half, by, top), (bx + half, by, top), 0.0045, n=8), M["gold"], "root")
    b.add(rod((bx, by - 0.007, top - 0.004), (bx, by - 0.007, top - 0.06), 0.0011, n=4), M["black"], "root")  # the plumb line
    b.add(ellipsoid((bx, by - 0.007, top - 0.064), (0.004, 0.004, 0.006), n=8, rings=4), M["gold"], "root")
    pan_z = 0.15
    for sx in (-1, 1):
        x = bx + sx * half
        b.add(ellipsoid((x, by, top), (0.006, 0.006, 0.006), n=8, rings=4), M["gold"], "root")
        for k in range(3):  # three cords to the rim
            a = 2 * math.pi * (k + 0.25) / 3
            rim = V((x + 0.03 * math.cos(a), by + 0.03 * math.sin(a), pan_z + 0.006))
            b.add(rod((x, by, top - 0.004), rim, 0.0009, n=4), M["black"], "root")
        b.add(revolve_geo_at((x, by, pan_z), [(0.0, -0.004), (0.02, -0.002), (0.033, 0.006), (0.031, 0.007), (0.0, 0.0)], n=18),
              M["gold"], "root")
    # The heart (an ib jar, red) in the left pan; the feather upright in the right.
    hx = bx - half
    b.add(ellipsoid((hx, by, pan_z + 0.017), (0.013, 0.011, 0.014), n=12, rings=6), M["paint_red"], "root")
    b.add(rod((hx, by, pan_z + 0.028), (hx, by, pan_z + 0.035), 0.007, 0.008, n=10), M["paint_red"], "root")
    for sx in (-1, 1):  # its lugs
        b.add(ellipsoid((hx + sx * 0.012, by, pan_z + 0.028), (0.004, 0.003, 0.0035), n=6, rings=3), M["paint_red"], "root")
    fx = bx + half
    feather = [(fx, by, pan_z + 0.004), (fx + 0.002, by, pan_z + 0.03), (fx + 0.006, by, pan_z + 0.055), (fx + 0.014, by, pan_z + 0.068)]
    b.add(curve(feather, 0.0065, n=8, r_end=0.004, ref=V((0, -1, 0))), M["plume"], "root")
    # Thoth, ibis-headed, to the left of the balance, turned to it, pen raised to write the verdict.
    parts, crown = ibis_figure(seated=False, broken_beak=False)
    turn, at = rot(z=-35), V((-0.22, -0.15, 0))
    add_parts(b, M, parts, turn, at, scale=1.15)
    add_parts(b, M, moon_crown(), turn, at + turn @ (crown * 1.15), scale=1.15)


# ---------------------------------------------------------------- landing heaps (plan soft-landing)
# A soft heap at the foot of a drop shaft, one per zone look: placed only (the decor layer), never scattered. Unlike the
# other props it spans the whole cell, under the player (who stands at y = -0.5): highest at the back wall (HEAP_BACK),
# low where the feet land (they sink in a little), gone at the front edge. Exact tile units, not enlarged.
HEAP_HALF, HEAP_DEPTH, HEAP_BACK, HEAP_FRONT = 0.48, 0.86, 0.2, 0.02


def heap_height(x, v, seed, back=HEAP_BACK):
    """Height of the mound at x, v (0 at the front edge, 1 at the wall): a drift sloping down to the camera, tapering at
    the sides, with a lumpy top."""
    taper = 1 - smoothstep(HEAP_HALF * 0.55, HEAP_HALF, abs(x))
    rise = smoothstep(0.0, 0.35, v)
    slope = HEAP_FRONT + (back - HEAP_FRONT) * v ** 2.2
    lumps = 1 + 0.18 * math.sin(7.3 * x + seed) * math.sin(5.1 * v + 0.7 * seed) + 0.08 * math.sin(17 * x + 2.3 * seed)
    return max(slope * rise * taper * lumps, 0.0)


def heap_surface(seed, back=HEAP_BACK, nu=28, nv=14):
    def fn(u, v):
        x = -HEAP_HALF + 2 * HEAP_HALF * u
        reach = HEAP_DEPTH * (0.9 + 0.1 * math.sin(4.7 * x + seed))
        return (x, -reach * (1 - v), heap_height(x, v, seed, back))

    return surface(fn, nu, nv)


def heap_point(x, y, seed, back=HEAP_BACK):
    """A point on the mound's top at (x, y): v from y over the depth."""
    v = 1 + y / HEAP_DEPTH
    return V((x, y, heap_height(x, max(min(v, 1.0), 0.0), seed, back)))


def heap_spots(n, seed, y_min=-0.75):
    rnd = random.Random(seed)
    return [(rnd.uniform(-HEAP_HALF * 0.8, HEAP_HALF * 0.8), rnd.uniform(y_min, -0.04), rnd) for _ in range(n)]


def build_heap_sand(b, M):
    """Drifted sand down the shaft foot, a few stones and grit of the fallen rubble in it."""
    b.add(heap_surface(41), M["sand"], "root")
    for x, y, rnd in heap_spots(7, 42):
        p = heap_point(x, y, 41)
        s = rnd.uniform(0.012, 0.03)
        b.add(rock((p.x, p.y, p.z - s * 0.4), (s, s * 0.8, s * 0.7), rnd.randrange(1000)), M["stone" if rnd.random() < 0.6 else "stone_dark"], "root")


def build_heap_guano(b, M):
    """A heap of bat guano, dark and crumbly, paler crusted lumps on top."""
    b.add(heap_surface(43, back=0.22), M["guano"], "root")
    for x, y, rnd in heap_spots(22, 44):
        p = heap_point(x, y, 43, 0.22)
        s = rnd.uniform(0.01, 0.024)
        b.add(rock((p.x, p.y, p.z - s * 0.5), (s, s * 0.9, s * 0.6), rnd.randrange(1000), amp=0.35, n=7, rings=4), M["guano_lump" if rnd.random() < 0.5 else "guano"], "root")


def build_heap_ash(b, M):
    """A grey heap of ash, charred lumps and a dull ember or two half buried in it."""
    b.add(heap_surface(45, back=0.18), M["ash_heap"], "root")
    for x, y, rnd in heap_spots(9, 46):
        p = heap_point(x, y, 45, 0.18)
        s = rnd.uniform(0.012, 0.028)
        b.add(rock((p.x, p.y, p.z - s * 0.5), (s * 1.3, s, s * 0.6), rnd.randrange(1000), amp=0.3, n=7, rings=4), M["ember" if rnd.random() < 0.35 else "char"], "root")
    for x, y, rnd in heap_spots(10, 146):  # paler drifts of fresh ash
        p = heap_point(x, y, 45, 0.18)
        s = rnd.uniform(0.03, 0.06)
        b.add(rock((p.x, p.y, p.z - s * 0.35), (s * 1.4, s, s * 0.3), rnd.randrange(1000), amp=0.2, n=8, rings=4), M["ash_light"], "root")


def build_heap_web(b, M):
    """A web net slung across the shaft foot: anchored low on the side walls, sagging in the middle where the player sinks
    into it; a few loose strands down to the floor."""
    r = 0.0035
    nx, ny = 12, 6

    def net(i, j):
        x = -0.5 + i / nx
        y = -0.06 - 0.74 * j / ny
        sag = 1 - (2 * x) ** 2  # 0 at the walls, 1 in the middle
        depth = 1 - abs(2 * j / ny - 1) * 0.35
        return V((x, y, 0.26 - 0.2 * sag * depth))

    for j in range(ny + 1):
        for i in range(nx):
            b.add(rod(net(i, j), net(i + 1, j), r, n=3), M["silk"], "root")
    for i in range(1, nx):
        for j in range(ny):
            if (i + j) % 3 == 0:
                continue
            b.add(rod(net(i, j), net(i, j + 1), r * 0.85, n=3), M["silk"], "root")
    # Diagonal threads from the wall anchors, and strands hanging down.
    for j in (0, 2, 4, 6):
        b.add(rod(net(0, j), net(3, min(j + 1, ny)), r * 0.8, n=3), M["silk"], "root")
        b.add(rod(net(nx, j), net(nx - 3, max(j - 1, 0)), r * 0.8, n=3), M["silk"], "root")
    for i, j, drop in ((4, 2, 0.06), (7, 4, 0.05), (9, 1, 0.08)):
        p = net(i, j)
        b.add(curve([p, p + V((0.008, 0, -drop * 0.5)), p + V((0.004, 0, -drop))], r * 0.8, n=3, ref=V((0, 1, 0))), M["silk"], "root")
    # The anchors: a tuft of silk where the net meets each wall.
    for side in (-1, 1):
        for j in (0, 3, 6):
            c = net(0 if side < 0 else nx, j) + V((-side * 0.01, 0, 0))
            b.add(ellipsoid(c, (0.012, 0.03, 0.02), n=6, rings=3), M["silk"], "root")


def mat_slab(b, M, c, w, d, yaw, tilt, seed):
    """A woven reed mat lying on the heap: a thin slab, a little bent."""
    def fn(u, v):
        x = (u - 0.5) * w
        y = (v - 0.5) * d
        z = 0.006 * math.sin(3.1 * u + seed) + 0.004 * math.sin(4 * v + 2 * seed)
        return (x, y, z)

    geo = surface(fn, 6, 4)
    b.add(place(geo, rot(x=tilt, z=yaw), c), M["reed"], "root")


def build_heap_reeds(b, M):
    """Reed mats piled on a low heap of chaff, rolled mats and linen bundles on them."""
    b.add(heap_surface(47, back=0.12), M["reed"], "root")
    rnd = random.Random(48)
    for k in range(6):
        x, y = rnd.uniform(-0.3, 0.3), rnd.uniform(-0.6, -0.12)
        p = heap_point(x, y, 47, 0.12)
        mat_slab(b, M, p + V((0, 0, 0.006 + 0.004 * k)), rnd.uniform(0.26, 0.38), rnd.uniform(0.16, 0.24), rnd.uniform(-35, 35), rnd.uniform(-8, 8), k)
    for x, y, yaw in ((-0.26, -0.1, 10), (0.22, -0.2, -15)):  # rolled mats
        p = heap_point(x, y, 47, 0.12)
        d = V((math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0)) * 0.13
        b.add(rod(p - d + V((0, 0, 0.03)), p + d + V((0, 0, 0.03)), 0.03, n=10), M["reed"], "root")
    for x, y in ((0.05, -0.08), (-0.1, -0.3), (0.3, -0.42)):  # linen bundles
        p = heap_point(x, y, 47, 0.12)
        b.add(ellipsoid(p + V((0, 0, 0.03)), (0.06, 0.045, 0.035), n=10, rings=5), M["wrap"], "root")


def build_heap_linen(b, M):
    """A pile of linen wrappings: a soft mound of cloth with loose bands draped over it."""
    b.add(heap_surface(49, back=0.17), M["linen_heap"], "root")
    rnd = random.Random(50)
    for k in range(14):
        x0, y0 = rnd.uniform(-0.38, 0.38), rnd.uniform(-0.7, -0.05)
        a = rnd.uniform(0, math.pi)
        dx, dy = math.cos(a) * 0.1, math.sin(a) * 0.07
        pts = []
        for t in (-1.0, -0.33, 0.33, 1.0):
            x = max(min(x0 + dx * t, 0.46), -0.46)
            y = max(min(y0 + dy * t, -0.02), -0.82)
            p = heap_point(x, y, 49, 0.17)
            pts.append(p + V((0, 0, 0.006 + 0.004 * math.sin(3 * t + k))))
        b.add(tube([(p, 0.026, 0.006) for p in pts], sub=2, n=6, ref=V((0, 0, 1))), M["wrap_plain" if k % 3 else "wrap"], "root")


def feather(b, M, base, yaw, pitch, length, seed):
    """An ostrich plume: a quill and a broad soft vane drooping to its tip."""
    w = length * 0.4

    def fn(u, v):
        s = u  # along the quill
        x = (v - 0.5) * w * math.sin(math.pi * min(s * 1.15, 1.0)) * (1 + 0.15 * math.sin(9 * v + seed))
        z = -0.06 * length * s * s + 0.012 * abs(v - 0.5)
        return (s * length, x, z)

    r = rot(y=-pitch, z=yaw)
    b.add(place(surface(fn, 6, 3), r, base), M["feather"], "root")
    b.add(place(surface(lambda u, v: fn(u, 1 - v), 6, 3), r, base + V((0, 0, -0.002))), M["feather"], "root")
    b.add(place(rod((0, 0, 0.003), (length * 0.9, 0, -0.05 * length * 0.8 + 0.003), 0.0025, 0.001, n=3), r, base), M["quill"], "root")


def build_heap_feathers(b, M):
    """A heap of white ostrich feathers, Maat's, on a low mound of down."""
    b.add(heap_surface(51, back=0.14), M["down"], "root")
    rnd = random.Random(52)
    for k in range(22):
        x, y = rnd.uniform(-0.34, 0.26), rnd.uniform(-0.7, -0.06)
        p = heap_point(x, y, 51, 0.14)
        feather(b, M, p + V((0, 0, 0.012)), rnd.uniform(-60, 60) + (180 if k % 2 else 0), rnd.uniform(-6, 10), rnd.uniform(0.18, 0.26), k)


def revolve_geo_at(loc, profile, n=14):
    return place(revolve_geo(profile, n), loc=loc)


BUILDERS = {
    "web": build_web,
    "pottery": build_pottery,
    "canopic": build_canopic,
    "rubble": build_rubble,
    "sand": build_sand,
    "skeleton": build_skeleton,
    "brazier": build_brazier,
    "lamp": build_lamp,
    "scrolls": build_scrolls,
    "ushabti": build_ushabti,
    "cat": build_cat,
    "jackal": build_jackal,
    "osiris": build_osiris,
    "thoth_ibis_standing": build_thoth_ibis_standing,
    "thoth_ibis_seated": build_thoth_ibis_seated,
    "thoth_baboon_seated": build_thoth_baboon_seated,
    "thoth_baboon_standing": build_thoth_baboon_standing,
    "sarcophagus": build_sarcophagus,
    "torch": build_torch,
    "coffin": build_coffin,
    "coffin_large": lambda b, M: build_coffin(b, M, "coffin_large"),
    "water_reeds": build_water_reeds,
    "water_weed": build_water_weed,
    "water_pads": build_water_pads,
    "water_lotus": build_water_lotus,
    "stargate": build_stargate,
    "stargate_track": build_stargate_track,
    "stargate_chevron": build_stargate_chevron,
    "dial_device": build_dial_device,
    "shrine_isis": build_shrine_isis,
    "shrine_montu": build_shrine_montu,
    "shrine_ptah": build_shrine_ptah,
    "shrine_amun": build_shrine_amun,
    "shrine_serket": build_shrine_serket,
    "scales": build_scales,
    "heap_sand": build_heap_sand,
    "heap_guano": build_heap_guano,
    "heap_web": build_heap_web,
    "heap_reeds": build_heap_reeds,
    "heap_ash": build_heap_ash,
    "heap_linen": build_heap_linen,
    "heap_feathers": build_heap_feathers,
}


# ---------------------------------------------------------------- texture


def bake_lit(obj, out_path, size=TEX_SIZE, lit=True):
    """Bake colour x light (sun from the camera side and above, sky for ambient occlusion) into one PNG; not lit: the
    colours only."""
    import numpy as np

    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 96
    if scene.world is None:
        scene.world = bpy.data.worlds.new("World")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (1, 1, 1, 1)
    scene.world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.45
    sun = bpy.data.objects.get("decor_sun")
    if sun is None:
        sun = bpy.data.objects.new("decor_sun", bpy.data.lights.new("decor_sun", "SUN"))
        scene.collection.objects.link(sun)
    sun.data.energy = 0.75
    sun.data.angle = math.radians(10)
    sun.rotation_euler = (math.radians(50), 0, 0)  # shines towards +Y (into the wall) and down

    img = bpy.data.images.new(obj.name + "_bake", size, size, alpha=False)
    for m in obj.data.materials:
        node = m.node_tree.nodes.get("bake_target") or m.node_tree.nodes.new("ShaderNodeTexImage")
        node.name = "bake_target"
        node.image = img
        m.node_tree.nodes.active = node
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.bake(type="DIFFUSE", pass_filter={"COLOR", "DIRECT", "INDIRECT"} if lit else {"COLOR"}, margin=6, use_clear=True)
    for m in obj.data.materials:
        m.node_tree.nodes.remove(m.node_tree.nodes["bake_target"])
    px = np.clip(np.array(img.pixels[:]), 0.0, 1.0)
    tex = bpy.data.images.get(obj.name + "_tex") or bpy.data.images.new(obj.name + "_tex", size, size, alpha=False)
    tex.pixels = px.tolist()
    tex.filepath_raw = common.placed(out_path)
    tex.file_format = "PNG"
    tex.save()
    bpy.data.images.remove(img)
    return tex


# ---------------------------------------------------------------- entry points


def build_env(coll):
    """Floor and back wall under the whole line-up: occluders for the AO bake and a backdrop for reviews. A water prop's
    stretch of floor is the basin's, down at BASIN_Z."""
    verts, faces = [], []
    for k, name in enumerate(PROPS):
        x0 = (k - (len(PROPS) - 1) / 2 - 0.5) * SPACING
        x1 = x0 + SPACING
        z = BASIN_Z if name in WATER_PROPS else 0.0
        n = len(verts)
        verts += [(x0, -1.0, z), (x1, -1.0, z), (x1, 0, z), (x0, 0, z), (x0, 0, 1.2), (x1, 0, 1.2)]
        faces += [[n, n + 1, n + 2, n + 3], [n + 3, n + 2, n + 5, n + 4]]
    mesh = bpy.data.meshes.new("decor_env")
    mesh.from_pydata(verts, [], faces)
    obj = bpy.data.objects.new("decor_env", mesh)
    coll.objects.link(obj)
    return obj


def build(bake=True, tex_dir=None, only=None):
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    coll = common.clear_collection(COLL)
    env = bpy.data.meshes.get("decor_env")
    if env:
        bpy.data.meshes.remove(env)
    M = materials()
    build_env(coll)
    objs = {}
    for k, name in enumerate(PROPS):
        if only and name not in only:
            continue
        b = Builder()
        BUILDERS[name](b, M)
        pivot = V(SCALE_PIVOT.get(name, (0, 0, 0)))
        b.verts = [pivot + (V(v) - pivot) * PROP_SCALE.get(name, 1.0) for v in b.verts]
        obj = common.finish_mesh(b, coll, "decor_" + name)
        obj.data.set_sharp_from_angle(angle=math.radians(50))
        obj.location.x = (k - (len(PROPS) - 1) / 2) * SPACING
        common.uv_unwrap(obj, b.tags)
        if bake:
            tex = bake_lit(obj, os.path.join(tex_dir or bpy.app.tempdir or "/tmp", "decor_%s.png" % name), TEX_SIZES.get(name, TEX_SIZE),
                           name not in UNLIT)
            common.use_baked_material(obj, tex)
        xs = [v.co.x for v in obj.data.vertices]
        print("decor_{}: {} verts, {} tris, x {:.2f}..{:.2f}, y >= {:.2f}, z <= {:.2f}".format(
            name, len(xs), common.tri_count(obj), min(xs), max(xs), min(v.co.y for v in obj.data.vertices), max(v.co.z for v in obj.data.vertices)))
        objs[name] = obj
    return objs


def export(objs, models_dir=None):
    models_dir = models_dir or os.path.join(REPO, "media", "models", "decorations")
    p = os.path.join(REPO, "tools", "blender", "md3_export.py")
    g = {"__file__": p, "__name__": "md3_export"}
    exec(open(p).read(), g)
    for name, obj in objs.items():
        x = obj.location.x
        obj.location.x = 0.0
        bpy.context.view_layer.update()
        g["export_md3"](obj, os.path.join(models_dir, "decor_%s.md3" % name), 0, 0)
        obj.location.x = x
    bpy.context.view_layer.update()


def review(path, objs):
    """Front view of the line-up (the game camera looks straight at the back wall)."""
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE"
    n = len(objs)
    rows = (n + 4) // 5
    scene.render.resolution_x, scene.render.resolution_y = 1500, 390 * rows
    if scene.world is None:
        scene.world = bpy.data.worlds.new("World")
    scene.world.color = (0.25, 0.25, 0.25)
    for o in list(scene.collection.objects):
        if o.name.startswith("review_"):
            bpy.data.objects.remove(o)
    sun = bpy.data.objects.new("review_sun", bpy.data.lights.new("review_sun", "SUN"))
    sun.data.energy = 3.0
    sun.rotation_euler = (math.radians(60), 0, math.radians(-20))
    scene.collection.objects.link(sun)
    cam = bpy.data.objects.new("review_cam", bpy.data.cameras.new("review_cam"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.type = "ORTHO"
    # Grid of cells: 5 per row, each 1 tile wide. Stack rows by moving props temporarily.
    saved = {name: o.location.copy() for name, o in objs.items()}
    for i, (name, o) in enumerate(objs.items()):
        o.location = (i % 5 - 2, 0, -1.3 * (i // 5))
    cam.data.ortho_scale = 5.0
    tilt = math.radians(80)
    centre = V((0, 0, 0.5 - 0.65 * (rows - 1)))
    cam.rotation_euler = (tilt, 0, 0)
    cam.location = centre - V((0, math.sin(tilt), -math.cos(tilt))) * 6
    env = bpy.data.objects.get("decor_env")
    env.hide_render = True
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    env.hide_render = False
    for name, o in objs.items():
        o.location = saved[name]


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    objs = build(bake=exporting or "--bake" in args, tex_dir=os.path.join(REPO, "media", "textures", "decorations") if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "decor.blend"))
