"""Procedural player character: the local guide (plan character-select).

    MCP:  p = ".../tools/blender/models/guide.py"; g = {"__file__": p, "__name__": "guide"}
          exec(open(p).read(), g); g["build"]()          # then g["export"]()
    CLI:  blender -b --python tools/blender/models/guide.py -- [--export]

A long robe (galabeya) with wide sleeves to below the knees, light trousers and slippers under it, a wrapped turban, a
scarf round the neck, a satchel on a strap over the left shoulder, a short beard. The robe follows the thighs towards
its hem (player_parts.skirt_weights), so the walk and the crouch part it instead of piercing it.
The rig, poses and clips are the archeologist's (humanoid_player.py); files guide*.md3, the same list.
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
from common import chain_weights, loft, tube  # noqa: E402
from humanoid_player import HAT_PIVOT  # noqa: E402

NAME = "guide"
CLIPS, CLIMB, CROUCH_CLIPS, DRAG_CLIPS = hp.clip_lists(NAME)
REVIEW_VIEW = hp.REVIEW_VIEW

COL = {
    "skin": (0.36, 0.21, 0.12),
    "robe": (0.30, 0.38, 0.44),
    "robe_stripe": (0.24, 0.30, 0.36),
    "robe_edge": (0.18, 0.22, 0.27),
    "trousers": (0.62, 0.59, 0.51),
    "slipper": (0.55, 0.40, 0.16),
    "leather": (0.20, 0.11, 0.05),
    "turban": (0.78, 0.76, 0.70),
    "turban_shade": (0.66, 0.64, 0.58),
    "scarf": (0.55, 0.32, 0.10),
    "scarf_dark": (0.40, 0.20, 0.06),
    "canvas": (0.42, 0.36, 0.22),
    "canvas_dark": (0.30, 0.25, 0.15),
    "beard": (0.12, 0.10, 0.09),
    "brass": (0.60, 0.45, 0.15),
    "white": (0.85, 0.83, 0.78),
    "black": (0.01, 0.008, 0.006),
}

SECTIONS = pp.torso_sections(sx=1.02, sy=1.02)


def materials():
    specs = {k: ("solid", k) for k in COL}
    specs["robe"] = ("stripes", "u", 0.05, [(5, "robe"), (1, "robe_stripe")])
    specs["turban"] = ("stripes", "v", 0.04, [(3, "turban"), (1, "turban_shade")])
    specs["scarf"] = ("stripes", "v", 0.05, [(4, "scarf"), (1, "scarf_dark")])
    return pp.material_set(NAME, specs, COL)


def build_body(b, M):
    pp.torso(b, M["robe"], SECTIONS, grow=0.008)
    pp.neck(b, M["skin"], 1.0, M["robe_edge"])
    # The robe below the waist, widening to a hem under the knees.
    rx, ry, y = pp.torso_at(SECTIONS, 0.93)
    rows = [(1.0, rx + 0.01, ry + 0.01, y), (0.9, rx + 0.018, ry + 0.02, y), (0.75, rx + 0.03, ry + 0.035, y + 0.005),
            (0.6, rx + 0.045, ry + 0.05, y + 0.01), (0.44, rx + 0.06, ry + 0.065, y + 0.01)]
    pp.skirt(b, M["robe"], rows, 0.96, 0.5, 0.95)
    hem = [(0.455, rx + 0.062, ry + 0.067, y + 0.01), (0.43, rx + 0.062, ry + 0.067, y + 0.01)]
    pp.skirt(b, M["robe_edge"], hem, 0.96, 0.5, 0.95)
    for s in (1, -1):
        pp.legs(b, M["trousers"], s, top=0.72, bottom=0.12, sx=0.95)
        pp.foot(b, M["slipper"], M["leather"], s, low=True)
        pp.arm(b, M["robe"], s, sx=1.12, bottom=1.0)
        pp.forearm_band(b, M["robe"], s, 1.06, 0.96, 0.058, 0.068)  # the wide sleeve's mouth
        pp.forearm_band(b, M["skin"], s, 1.0, 0.92, 0.042, 0.038)
        pp.fist(b, M["skin"], s)


def build_gear(b, M):
    # Satchel on a strap over the left shoulder, on the right hip.
    pp.strap(b, M["leather"], [(z, rx + 0.008, ry + 0.008, y) for z, rx, ry, y in SECTIONS], 1.19, 0.27, tilt=-1.0)
    pp.bag(b, M["canvas"], M["canvas_dark"], M["brass"], V((0.225, -0.02, 0.84)), (0.03, 0.085, 0.085))
    # Scarf: round the neck, its ends hanging down the front.
    ring = [V((0.09 * math.cos(2 * math.pi * i / 20), 0.005 + 0.085 * math.sin(2 * math.pi * i / 20), 1.47)) for i in range(20)]
    b.add(loft(ring, [(0.02, 0.03)] * 20, n=8, ref=pp.UP, closed=True), M["scarf"], "chest")
    for s, (dx, length) in ((1, (0.045, 0.32)), (-1, (0.06, 0.26))):
        top = V((dx * s, 0.09, 1.45))
        rows = [(top, 0.032, 0.008), (top + V((0.006 * s, 0.035, -0.12)), 0.034, 0.008), (top + V((0.01 * s, 0.045, -length)), 0.032, 0.008)]
        b.add(tube(rows, sub=2, n=8, ref=V((0, 1, 0))), M["scarf"], chain_weights([V((0, 0, 1.55)), V((0, 0, 1.25)), V((0, 0, 1.0))], ["chest", "spine"], 0.08))


def build_head(b, M):
    pp.head(b, M, "skin", jaw=1.0, nose=1.15, brow="beard")
    pp.beard(b, M["beard"], length=0.03, full=1.0)
    pp.moustache(b, M["beard"], droop=0.012, r=1.2)


def build_hat(b, M):
    """Turban: cloth wound in tilted turns round the head, a little higher at the back, over a dome."""
    c = V((0, -0.012, HAT_PIVOT.z + 0.005))
    b.add(tube([(c + V((0, 0, 0.0)), 0.095, 0.112), (c + V((0, -0.005, 0.07)), 0.09, 0.1), (c + V((0, -0.01, 0.11)), 0.05, 0.06)], sub=2, n=20,
               ref=pp.FWD, caps=(False, True)), M["turban_shade"], "hat", "head")
    turns = [(0.0, 0.1, 0.118, 0.028, 0.02), (0.03, 0.104, 0.12, 0.03, -0.025), (0.058, 0.096, 0.11, 0.028, 0.03), (0.085, 0.074, 0.088, 0.026, -0.03),
             (0.105, 0.04, 0.05, 0.024, 0.0)]
    for z, rx, ry, r, tilt in turns:
        ring = []
        for i in range(32):
            a = 2 * math.pi * i / 32
            ring.append(c + V((rx * math.cos(a), ry * math.sin(a), z + tilt * math.sin(a) * 0.4 - 0.012 * math.sin(a))))
        b.add(loft(ring, [(r, r * 0.8)] * 32, n=8, ref=pp.UP, closed=True), M["turban"], "hat", "head")


LOOK = hp.Look(NAME, materials, build_body, build_gear, build_head, build_hat, hat_drops=False)


def build(bake=True, tex_path=None):
    return hp.build(LOOK, bake, tex_path)


def export(models_dir=None):
    hp.export(LOOK, models_dir)


if __name__ == "__main__" and "--" in sys.argv:
    hp.main(LOOK, HERE)
