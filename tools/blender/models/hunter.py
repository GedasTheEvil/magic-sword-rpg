"""Procedural player character: the hunter (plan character-select).

    MCP:  p = ".../tools/blender/models/hunter.py"; g = {"__file__": p, "__name__": "hunter"}
          exec(open(p).read(), g); g["build"]()          # then g["export"]()
    CLI:  blender -b --python tools/blender/models/hunter.py -- [--export]

A lighter build than the archeologist: a belted linen tunic, a short hooded cloak (the hood down), a quiver of arrows
on the back, a leather bracer on the bow arm, wrapped shins and soft shoes, a cloth headband, a knife on the hip.
The rig, poses and clips are the archeologist's (humanoid_player.py); files hunter*.md3, the same list.
"""

import importlib
import math
import os
import sys

from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import humanoid_player as hp  # noqa: E402
import player_parts as pp  # noqa: E402

importlib.reload(common)
importlib.reload(hp)
importlib.reload(pp)
from common import chain_weights, ellipsoid, loft, tube  # noqa: E402
from humanoid_player import HAT_PIVOT  # noqa: E402

NAME = "hunter"
CLIPS, CLIMB, CROUCH_CLIPS, DRAG_CLIPS = hp.clip_lists(NAME)
REVIEW_VIEW = hp.REVIEW_VIEW

COL = {
    "skin": (0.46, 0.28, 0.17),
    "tunic": (0.30, 0.31, 0.17),
    "tunic_dark": (0.20, 0.21, 0.11),
    "cloak": (0.30, 0.20, 0.11),
    "cloak_dark": (0.20, 0.13, 0.07),
    "trousers": (0.20, 0.14, 0.08),
    "wrap": (0.52, 0.46, 0.33),
    "wrap_dark": (0.40, 0.35, 0.24),
    "shoe": (0.24, 0.15, 0.08),
    "leather": (0.13, 0.07, 0.03),
    "quiver": (0.28, 0.15, 0.07),
    "shaft": (0.55, 0.42, 0.25),
    "fletch": (0.62, 0.58, 0.50),
    "band": (0.42, 0.10, 0.06),
    "hair": (0.10, 0.06, 0.03),
    "brass": (0.60, 0.45, 0.15),
    "white": (0.85, 0.83, 0.78),
    "black": (0.01, 0.008, 0.006),
}

SECTIONS = pp.torso_sections(sx=0.94, sy=0.95)


def materials():
    specs = {k: ("solid", k) for k in COL}
    specs["wraps"] = ("stripes", "v", 0.03, [(3, "wrap"), (1, "wrap_dark")])
    return pp.material_set(NAME, specs, COL)


def build_body(b, M):
    pp.torso(b, M["tunic"], SECTIONS)
    pp.neck(b, M["skin"], 1.0, M["tunic_dark"])
    rx, ry, y = pp.torso_at(SECTIONS, 0.93)
    pp.skirt(b, M["tunic"], [(0.97, rx + 0.006, ry + 0.006, y), (0.88, rx + 0.016, ry + 0.016, y), (0.78, rx + 0.026, ry + 0.024, y)], 0.94, 0.76, 0.8)
    for s in (1, -1):
        pp.legs(b, M["trousers"], s, bottom=0.40, sx=0.95)
        pp.shin_wrap(b, M["wraps"], s, top=0.44, bottom=0.09, r=0.05)
        pp.foot(b, M["shoe"], M["leather"], s, low=True)
        pp.arm(b, M["skin"], s, sx=0.92)
        pp.arm(b, M["tunic"], s, sx=1.0, bottom=1.1)
        pp.fist(b, M["skin"], s)


def build_gear(b, M):
    pp.belt(b, M["leather"], SECTIONS, 0.94, h=0.032, grow=0.012, buckle=M["brass"])
    pp.forearm_band(b, M["leather"], -1, 1.1, 0.95, 0.05, 0.043)  # bracer on the bow arm
    # Knife in its sheath on the right hip.
    b.add(tube([(V((0.165, 0.06, 0.95)), 0.016, 0.01), (V((0.17, 0.07, 0.86)), 0.02, 0.012), (V((0.172, 0.075, 0.77)), 0.01, 0.007)], sub=2, n=8,
               ref=V((1, 0, 0))), M["leather"], "pelvis")
    b.add(tube([(V((0.163, 0.058, 0.95)), 0.012, 0.012), (V((0.162, 0.056, 1.03)), 0.012, 0.012)], sub=1, n=8, ref=V((1, 0, 0))), M["quiver"], "pelvis")
    # Short cloak over the shoulders and the back, open in front (the arms reach forward through it).
    def back(th, a):
        return 1.0 - 0.6 * a * max(0.0, math.sin(th) + 0.15) ** 1.2

    cloak = []
    for z, grow, a in ((1.5, 0.02, 0.0), (1.45, 0.045, 0.6), (1.38, 0.06, 1.0), (1.2, 0.07, 1.0), (1.02, 0.08, 1.0)):
        rx, ry, y = pp.torso_at(SECTIONS, z)
        rx = max(rx, 0.1) + grow + (0.04 if 1.36 < z < 1.47 else 0.0)
        cloak.append(((0, y - 0.01, z), rx, ry + grow, a))
    b.add(tube(cloak, sub=2, n=24, ref=pp.FWD, shape=back, caps=(False, False)), M["cloak"], pp.torso_weights())
    # The hood, down, lying on the back of the neck.
    b.add(ellipsoid(V((0, -0.11, 1.44)), (0.1, 0.05, 0.075), n=14, rings=6), M["cloak_dark"], "chest")
    b.add(ellipsoid(V((0, -0.13, 1.38)), (0.06, 0.03, 0.06), n=10, rings=5), M["cloak_dark"], "chest")
    # Clasp on the chest.
    b.add(ellipsoid(V((0, 0.1, 1.46)), (0.016, 0.006, 0.016), n=8, rings=4, axis=pp.FWD), M["brass"], "chest")
    # Quiver on the back, from the left hip up over the right shoulder; its strap across the chest.
    pp.strap(b, M["leather"], SECTIONS, 1.2, 0.24, grow=0.05, width=0.02, tilt=-1.0)
    lo, hi = V((-0.09, -0.19, 0.98)), V((0.11, -0.17, 1.5))
    d = (hi - lo).normalized()
    b.add(tube([(lo, 0.042, 0.035), (lo + d * 0.06, 0.05, 0.042), (hi - d * 0.04, 0.052, 0.044), (hi, 0.05, 0.042)], sub=2, n=12, ref=V((0, 1, 0)),
               caps=(True, False)), M["quiver"], "chest")
    b.add(tube([(hi - d * 0.03, 0.055, 0.047), (hi, 0.055, 0.047)], sub=1, n=12, ref=V((0, 1, 0)), caps=(False, False)), M["leather"], "chest")
    for i, (ox, oy) in enumerate(((-0.02, 0.01), (0.015, -0.01), (0.0, 0.02), (0.025, 0.012), (-0.015, -0.015))):
        base = hi + V((ox, oy, 0)) - d * 0.05
        top = base + d * (0.14 + 0.02 * (i % 2))
        b.add(tube([(base, 0.004, 0.004), (top, 0.004, 0.004)], sub=1, n=5, ref=V((0, 1, 0))), M["shaft"], "chest")
        b.add(tube([(top - d * 0.06, 0.003, 0.016), (top - d * 0.02, 0.003, 0.014), (top, 0.002, 0.004)], sub=1, n=4, ref=V((1, 0, 0))), M["fletch"], "chest")


def build_head(b, M):
    pp.head(b, M, "skin", jaw=0.97)
    pp.hair_cap(b, M["hair"], low=1.805, r=(0.097, 0.108, 0.1), back=0.008)
    pp.hair_cap(b, M["hair"], low=1.74, r=(0.09, 0.09, 0.08), back=0.03)


def build_hat(b, M):
    """Cloth headband round the brow, knotted at the back, the ends hanging."""
    c = V((0, -0.008, HAT_PIVOT.z + 0.02))
    b.add(tube([(c + V((0, 0, -0.012)), 0.1, 0.12), (c + V((0, 0, 0.012)), 0.099, 0.118)], sub=1, n=24, ref=pp.FWD, caps=(False, False)), M["band"], "hat", "head")
    knot = c + V((0, -0.125, 0))
    b.add(ellipsoid(knot, (0.016, 0.012, 0.016), n=8, rings=4), M["band"], "hat", "head")
    for s in (1, -1):
        tail = [(knot + V((0.005 * s, -0.004, -0.01)), 0.012, 0.003), (knot + V((0.02 * s, -0.02, -0.06)), 0.013, 0.003), (knot + V((0.03 * s, -0.03, -0.11)), 0.011, 0.003)]
        b.add(tube(tail, sub=2, n=6, ref=V((0, 1, 0))), M["band"], chain_weights([c + V((0, 0, 0.2)), c, V((0, 0, 1.4))], ["hat", "neck"], 0.06), "head")


LOOK = hp.Look(NAME, materials, build_body, build_gear, build_head, build_hat, hat_drops=False)


def build(bake=True, tex_path=None):
    return hp.build(LOOK, bake, tex_path)


def export(models_dir=None):
    hp.export(LOOK, models_dir)


if __name__ == "__main__" and "--" in sys.argv:
    hp.main(LOOK, HERE)
