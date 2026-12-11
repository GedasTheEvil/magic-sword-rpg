"""Procedural player character: the lector priest (plan lector-priest).

    MCP:  p = ".../tools/blender/models/lector.py"; g = {"__file__": p, "__name__": "lector"}
          exec(open(p).read(), g); g["build"]()          # then g["export"]()
    CLI:  blender -b --python tools/blender/models/lector.py -- [--export]

A temple reader (kheri-heb): shaved head, bare chest and arms, a pleated white linen kilt to the knees on a linen
belt, the lector's broad white sash across the chest from the left shoulder to the right hip, a broad collar of
faience and gold beads, gold armlets, sandals, and the ritual book at the left hip: a papyrus roll in a leather case.
No headwear (build_hat adds nothing, hat_drops=False). The kilt follows the thighs towards its hem
(player_parts.skirt_weights), so the walk and the crouch part it. The was-sceptre is a held item (items.py), not part
of the model. The rig, poses and clips are the archeologist's (humanoid_player.py); files lector*.md3, the same list.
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
from common import ellipsoid, loft, tube  # noqa: E402
from humanoid_player import side_name  # noqa: E402

NAME = "lector"
CLIPS, CLIMB, CROUCH_CLIPS, DRAG_CLIPS = hp.clip_lists(NAME)
REVIEW_VIEW = hp.REVIEW_VIEW

COL = {
    "skin": (0.38, 0.22, 0.12),
    "linen": (0.86, 0.84, 0.78),
    "linen_shade": (0.70, 0.68, 0.62),
    "sash": (0.90, 0.88, 0.82),
    "sash_edge": (0.55, 0.12, 0.07),
    "faience": (0.10, 0.48, 0.44),
    "lapis": (0.07, 0.14, 0.45),
    "gold": (0.78, 0.56, 0.16),
    "leather": (0.30, 0.17, 0.07),
    "sole": (0.20, 0.11, 0.05),
    "papyrus": (0.80, 0.72, 0.50),
    "brow": (0.05, 0.035, 0.025),
    "white": (0.85, 0.83, 0.78),
    "black": (0.01, 0.008, 0.006),
}

SECTIONS = pp.torso_sections(sx=0.98, sy=0.98)


def materials():
    specs = {k: ("solid", k) for k in COL}
    specs["kilt"] = ("stripes", "u", 0.025, [(3, "linen"), (1, "linen_shade")])  # the pleats
    specs["sash"] = ("stripes", "v", 0.05, [(1, "sash_edge"), (10, "sash"), (1, "sash_edge")])
    specs["collar"] = ("stripes", "v", 0.03, [(2, "faience"), (1, "gold"), (2, "lapis"), (1, "gold")])
    return pp.material_set(NAME, specs, COL)


def build_body(b, M):
    pp.torso(b, M["skin"], SECTIONS)
    pp.neck(b, M["skin"])
    # The kilt from the waist to the knees, widening a little to its hem.
    rx, ry, y = pp.torso_at(SECTIONS, 0.97)
    rows = [(0.99, rx + 0.008, ry + 0.008, y), (0.9, rx + 0.016, ry + 0.02, y), (0.72, rx + 0.03, ry + 0.034, y + 0.005),
            (0.58, rx + 0.042, ry + 0.046, y + 0.01), (0.45, rx + 0.05, ry + 0.054, y + 0.01)]
    pp.skirt(b, M["kilt"], rows, 0.96, 0.5, 0.95)  # the guide's robe's weights: the crouch parts it
    for s in (1, -1):
        pp.legs(b, M["skin"], s, top=0.62, bottom=0.12, sx=0.82)
        pp.foot(b, M["leather"], M["sole"], s, low=True)
        pp.arm(b, M["skin"], s, sx=0.95)
        pp.fist(b, M["skin"], s)


def build_gear(b, M):
    pp.belt(b, M["linen_shade"], SECTIONS, 0.975, h=0.05, grow=0.018)
    # The lector's sash: broad, white with red edges, from the left shoulder across the chest to the right hip.
    pp.strap(b, M["sash"], SECTIONS, 1.18, 0.25, grow=0.008, width=0.055, tilt=-1.0)
    # The broad collar over the shoulders and the top of the chest.
    ring = [V((0.0, 0.0, 0.0)) for _ in range(28)]
    for i in range(28):
        a = 2 * math.pi * i / 28
        ring[i] = V((0.105 * math.cos(a), 0.004 + 0.092 * math.sin(a), 1.43 - 0.03 * max(0.0, math.sin(a))))
    b.add(loft(ring, [(0.038, 0.006)] * 28, n=6, ref=pp.UP, closed=True), M["collar"], "chest")
    for s in (1, -1):  # gold armlets on the upper arms, bracelets on the wrists
        sh = V((0.222 * s, -0.022, 1.27))
        b.add(tube([(sh + V((0, 0, -0.015)), 0.06, 0.062), (sh + V((0, 0, 0.015)), 0.06, 0.062)], sub=1, n=12, caps=(False, False)), M["gold"],
              side_name("upperarm", s))
        pp.forearm_band(b, M["gold"], s, 0.975, 0.95, 0.043, 0.041)
    # The ritual book on the left hip: a papyrus roll in a leather case on a cord from the belt.
    c = V((-0.2, 0.03, 0.82))
    b.add(tube([(c + V((0, 0, -0.09)), 0.028, 0.028), (c + V((0, 0, 0.09)), 0.028, 0.028)], sub=1, n=12, caps=(True, True)), M["leather"], "pelvis")
    b.add(tube([(c + V((0, 0, 0.09)), 0.022, 0.022), (c + V((0, 0, 0.12)), 0.022, 0.022)], sub=1, n=12, caps=(False, True)), M["papyrus"], "pelvis")
    b.add(ellipsoid(c + V((0.004, 0.0, 0.0)), (0.031, 0.031, 0.012), n=12, rings=4), M["gold"], "pelvis")


def build_head(b, M):
    pp.head(b, M, "skin", jaw=0.98, nose=1.05, brow="brow")


def build_hat(b, M):
    """No headwear: his head is shaved, as a priest's."""


LOOK = hp.Look(NAME, materials, build_body, build_gear, build_head, build_hat, hat_drops=False)


def build(bake=True, tex_path=None):
    return hp.build(LOOK, bake, tex_path)


def export(models_dir=None):
    hp.export(LOOK, models_dir)


if __name__ == "__main__" and "--" in sys.argv:
    hp.main(LOOK, HERE)
