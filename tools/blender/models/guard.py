"""Procedural player character: the guard, the dig's escort (plan character-select).

    MCP:  p = ".../tools/blender/models/guard.py"; g = {"__file__": p, "__name__": "guard"}
          exec(open(p).read(), g); g["build"]()          # then g["export"]()
    CLI:  blender -b --python tools/blender/models/guard.py -- [--export]

A sturdier build than the archeologist: a leather jerkin with shoulder guards over a linen shirt, a red sash, wide
trousers into boots, leather bracers, a headcloth held by a double cord, a heavy moustache, a sling coiled on the hip.
The rig, poses and clips are the archeologist's (humanoid_player.py); files guard*.md3, the same list.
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
from humanoid_player import HAT_PIVOT, side_name  # noqa: E402

NAME = "guard"
CLIPS, CLIMB, CROUCH_CLIPS, DRAG_CLIPS = hp.clip_lists(NAME)
REVIEW_VIEW = hp.REVIEW_VIEW

COL = {
    "skin": (0.40, 0.23, 0.13),
    "shirt": (0.66, 0.63, 0.55),
    "jerkin": (0.22, 0.12, 0.055),
    "jerkin_dark": (0.12, 0.06, 0.025),
    "sash": (0.46, 0.08, 0.05),
    "trousers": (0.20, 0.19, 0.13),
    "boot": (0.08, 0.045, 0.02),
    "leather": (0.13, 0.07, 0.03),
    "cloth": (0.74, 0.71, 0.63),
    "cloth_red": (0.50, 0.10, 0.07),
    "cord": (0.03, 0.025, 0.02),
    "hair": (0.03, 0.02, 0.015),
    "brass": (0.60, 0.45, 0.15),
    "rope": (0.45, 0.36, 0.22),
    "white": (0.85, 0.83, 0.78),
    "black": (0.01, 0.008, 0.006),
}

SECTIONS = pp.torso_sections(sx=1.1, sy=1.08, chest=1.06)


def materials():
    specs = {k: ("solid", k) for k in COL}
    specs["headcloth"] = ("stripes", "v", 0.06, [(8, "cloth"), (1, "cloth_red"), (1, "cloth")])
    specs["drape"] = ("stripes", "u", 0.1, [(8, "cloth"), (1, "cloth_red"), (1, "cloth")])
    specs["trousers"] = ("stripes", "u", 1.0, [(46, "trousers"), (4, "jerkin_dark"), (46, "trousers"), (4, "jerkin_dark")])
    return pp.material_set(NAME, specs, COL)


def build_body(b, M):
    pp.torso(b, M["shirt"], SECTIONS)
    pp.neck(b, M["skin"], 1.0, M["shirt"])
    for s in (1, -1):
        pp.legs(b, M["trousers"], s, bottom=0.34, sx=1.18)
        pp.shin_wrap(b, M["boot"], s, top=0.37, bottom=0.08, r=0.056)
        pp.foot(b, M["boot"], M["leather"], s)
        pp.arm(b, M["shirt"], s, sx=1.1)
        pp.fist(b, M["skin"], s)


def build_gear(b, M):
    # Jerkin: the trunk once more, a little out, from the hips to under the collar, and a skirt of it over the hips.
    rows = [r for r in SECTIONS if 0.9 <= r[0] <= 1.42]
    keys = [((0, y, z), rx + 0.014, ry + 0.014) for z, rx, ry, y in rows]
    b.add(tube(keys, sub=2, n=20, ref=pp.FWD, caps=(False, False)), M["jerkin"], pp.torso_weights())
    rx, ry, y = pp.torso_at(SECTIONS, 0.93)
    pp.skirt(b, M["jerkin"], [(0.95, rx + 0.016, ry + 0.016, y), (0.86, rx + 0.024, ry + 0.022, y), (0.76, rx + 0.032, ry + 0.028, y)], 0.92, 0.74, 0.7)
    rx, ry, y = pp.torso_at(SECTIONS, 1.42)
    b.add(tube([((0, y, 1.405), rx + 0.016, ry + 0.016), ((0, y, 1.43), rx * 0.86, ry * 0.9)], sub=1, n=20, ref=pp.FWD, caps=(False, False)),
          M["jerkin_dark"], "chest")
    # Sash: wide, red, knotted on the left hip, the ends hanging.
    pp.belt(b, M["sash"], SECTIONS, 0.955, h=0.075, grow=0.03)
    knot = V((-0.17, 0.07, 0.95))
    b.add(ellipsoid(knot, (0.03, 0.03, 0.035), n=10, rings=5), M["sash"], "pelvis")
    for dx in (0.0, 0.035):
        b.add(tube([(knot + V((dx, 0.0, -0.01)), 0.022, 0.008), (knot + V((dx - 0.01, 0.01, -0.12)), 0.026, 0.007), (knot + V((dx - 0.02, 0.012, -0.2)), 0.024, 0.006)],
                   sub=2, n=8, ref=V((1, 0, 0))), M["sash"], pp.skirt_weights(0.92, 0.74, 0.5))
    for s in (1, -1):
        # Shoulder guards: a curved plate on each upper arm.
        sh = V((0.2 * s, -0.012, 1.42))
        b.add(ellipsoid(sh, (0.082, 0.088, 0.06), n=14, rings=6), M["jerkin"], side_name("upperarm", s))
        b.add(ellipsoid(sh + V((0.005 * s, 0, -0.03)), (0.084, 0.09, 0.03), n=14, rings=4), M["jerkin_dark"], side_name("upperarm", s))
        # Bracers.
        pp.forearm_band(b, M["leather"], s, 1.09, 0.95, 0.056, 0.047)
    # Sling: a coil of cord on the right hip, the pouch at its end.
    for k in range(3):
        c = V((0.225 + 0.006 * k, 0.03, 0.84 - 0.005 * k))
        loop = [c + V((0, 0.05 * math.cos(2 * math.pi * i / 14), 0.06 * math.sin(2 * math.pi * i / 14))) for i in range(14)]
        b.add(loft(loop, [(0.006, 0.006)] * 14, n=5, ref=V((1, 0, 0)), closed=True), M["rope"], "pelvis")
    b.add(ellipsoid(V((0.232, 0.03, 0.765)), (0.018, 0.03, 0.022), n=8, rings=4), M["leather"], "pelvis")


def build_head(b, M):
    pp.head(b, M, "skin", jaw=1.08, nose=1.1)
    pp.moustache(b, M["hair"], droop=0.03, r=1.5)


HEAD_C = V((0, -0.012, HAT_PIVOT.z))  # the head's centre, final coordinates


def build_hat(b, M):
    """Headcloth: a dome over the crown down to the brows, a drape over the neck and shoulders held by a double cord."""
    b.add(ellipsoid(HEAD_C, (0.098, 0.115, 0.095), n=20, rings=10), M["headcloth"], "hat", "head")

    def back(th, a):  # the front pulled in behind the face, folds round the back
        return (1.0 - 0.45 * a * max(0.0, math.sin(th)) ** 1.5) * (1.0 + 0.03 * a * math.cos(9 * th))

    drape = [(HEAD_C + V((0, 0.0, -0.005)), 0.097, 0.112, 0.0), (HEAD_C + V((0, -0.012, -0.08)), 0.11, 0.118, 0.8),
             (HEAD_C + V((0, -0.03, -0.17)), 0.135, 0.118, 1.0), (HEAD_C + V((0, -0.045, -0.25)), 0.16, 0.112, 1.0),
             (HEAD_C + V((0, -0.05, -0.3)), 0.165, 0.108, 1.0)]
    w = chain_weights([HEAD_C + V((0, 0, 0.2)), HEAD_C + V((0, 0, -0.1)), V((0, 0, 1.3))], ["hat", "chest"], 0.1)
    b.add(tube(drape, sub=2, n=36, ref=pp.FWD, shape=back, caps=(False, False)), M["drape"], w, "head")
    for dz in (0.012, 0.03):
        ring = [HEAD_C + V((0.1 * math.cos(2 * math.pi * i / 24), -0.004 + 0.117 * math.sin(2 * math.pi * i / 24), dz)) for i in range(24)]
        b.add(loft(ring, [(0.009, 0.009)] * 24, n=6, ref=pp.UP, closed=True), M["cord"], "hat", "head")


LOOK = hp.Look(NAME, materials, build_body, build_gear, build_head, build_hat, hat_drops=False)


def build(bake=True, tex_path=None):
    return hp.build(LOOK, bake, tex_path)


def export(models_dir=None):
    hp.export(LOOK, models_dir)


if __name__ == "__main__" and "--" in sys.argv:
    hp.main(LOOK, HERE)
