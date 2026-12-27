"""Procedural forest and bog flora (plan forest-flora): the trees and plants of a Baltic mixed forest, its sacred grove
and its bog, next to trees.py's oak and pine. Static decor, as trees.py: real metres, origin on the ground at the
middle of the trunk's (or clump's) base.

    MCP:  p = ".../tools/blender/models/flora.py"; g = {"__file__": p, "__name__": "flora"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/flora.py -- [--export] [--bake] [--only tree_birch,reeds] [--review OUT_DIR]

Blender space: Z up, metres; the engine draws decor at file scale. No facing: the map's yaw turns them. The trunks
reach below the ground (trees.ROOT_DEPTH, the plants SINK) so they never float on a slope. What each is, its collision
box in decor.tsv (a tree blocks with its trunk only, its crown above the party's 1.8 m):

* tree_oak_old: the sacred grove's oak, ~14 m tall, its crown ~15 m wide; a short, wide gnarled trunk (~2.4 m at the
  ground, buttress roots) splitting at 3.5 m into five crooked limbs that reach out before they rise.
* tree_birch: ~14 m, a slender white trunk with black dashes and a dark fissured foot, leaning a little; a light, airy
  crown of small yellow-green clumps high up, gaps between them.
* tree_birch_young: ~5.5 m, a birch of ten to twenty years, two thin stems from one foot, leafy from 1.5 m up: what grows on fields
  nobody ploughs (plan vilkakalnis-region).
* tree_spruce: ~16 m, dark blue-green, conical, its drooping tiers down to 0.6 m off the ground. Its box is the skirt's
  middle, not only the trunk: the low boughs would brush the camera.
* tree_linden: the village's linden, ~13 m, a straight grey trunk under a dense, rounded dome of a crown.
* tree_dead: a bare, bleached grey trunk for the bog, ~7 m, its top broken off; a few crooked branches, some snapped.
* roots_hanging: tree roots through a cave's ceiling (plan bog-cave), hanging 1.4 m down from z 0, their origin at the ceiling; no box.
* reeds: a clump of reed blades (thin flat ribbons, the tips arching) and a few cattails, ~2 m tall; no box.
* bush_hazel: a hazel bush of the forest floor, ~2 m tall and ~2.6 m wide: stems fanning out of the ground under leafy
  clumps; a low box of its stems (jumped over, not stepped onto).
* fern: a bracken clump, ~0.9 m tall, ~2.4 m wide: fronds arching out from the middle; no box.

Closed, opaque meshes; textures RGB, albedo x ambient occlusion, no metal (trees.py). No normal maps: the engine draws
models without them (only the terrain and the indoor walls have them).

Files: media/models/decor/<name>.md3, media/textures/decor/<name>.png (512; tree_oak_old 1024).
"""

import importlib
import math
import os
import random
import sys

import bpy
from mathutils import Vector as V
from mathutils import noise

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import trees  # noqa: E402

importlib.reload(common)
importlib.reload(trees)
from common import REPO, Builder, ellipsoid, tube  # noqa: E402
from trees import ROOT_DEPTH, colour_ramp, flare, fresh, lumpy, multiply, noise_ramp, normal_z, revolve  # noqa: E402

COLL = "flora_new"
MODELS = ["tree_oak_old", "tree_birch", "tree_spruce", "tree_linden", "tree_dead", "reeds", "bush_hazel", "fern", "roots_hanging", "tree_birch_young"]
TEX_SIZE = {"tree_oak_old": 1024}  # default 512
AO = {"reeds": 0.3, "fern": 0.3, "bush_hazel": 0.5, "roots_hanging": 0.3}  # default 1.2 (trees)
SPACING = 16.0  # spread along X in the scene (bake/review only; export is at the origin)
SINK = 0.12  # the plants' stems below the ground

COL = {
    "old_bark": (0.24, 0.22, 0.19),
    "old_bark_dark": (0.07, 0.07, 0.06),
    "old_bark_pale": (0.40, 0.38, 0.33),
    "moss": (0.20, 0.27, 0.09),
    "old_leaf": (0.17, 0.29, 0.08),
    "old_leaf_pale": (0.30, 0.40, 0.12),
    "old_leaf_dark": (0.05, 0.12, 0.03),
    "birch_bark": (0.88, 0.87, 0.83),
    "birch_mark": (0.08, 0.08, 0.08),
    "birch_leaf": (0.42, 0.56, 0.18),
    "birch_leaf_pale": (0.60, 0.68, 0.27),
    "birch_leaf_dark": (0.22, 0.34, 0.08),
    "spruce_bark": (0.25, 0.18, 0.14),
    "spruce_bark_dark": (0.09, 0.07, 0.05),
    "spruce_bark_pale": (0.40, 0.31, 0.24),
    "spruce_needle": (0.05, 0.16, 0.10),
    "spruce_needle_pale": (0.11, 0.24, 0.14),
    "spruce_needle_dark": (0.02, 0.06, 0.04),
    "linden_bark": (0.30, 0.28, 0.25),
    "linden_bark_dark": (0.13, 0.12, 0.10),
    "linden_bark_pale": (0.44, 0.42, 0.37),
    "linden_leaf": (0.22, 0.38, 0.10),
    "linden_leaf_pale": (0.42, 0.51, 0.17),
    "linden_leaf_dark": (0.08, 0.17, 0.04),
    "dead_bark": (0.44, 0.42, 0.39),
    "dead_bark_dark": (0.18, 0.17, 0.16),
    "dead_bark_pale": (0.63, 0.61, 0.57),
    "reed": (0.33, 0.40, 0.16),
    "reed_dry": (0.58, 0.52, 0.32),
    "cattail": (0.24, 0.14, 0.07),
    "hazel_bark": (0.36, 0.27, 0.20),
    "hazel_bark_dark": (0.16, 0.12, 0.09),
    "hazel_bark_pale": (0.50, 0.40, 0.30),
    "hazel_leaf": (0.20, 0.36, 0.09),
    "hazel_leaf_pale": (0.35, 0.47, 0.14),
    "hazel_leaf_dark": (0.07, 0.15, 0.03),
    "fern": (0.28, 0.48, 0.10),
    "fern_pale": (0.46, 0.60, 0.18),
    "fern_dark": (0.12, 0.24, 0.05),
}


# ---------------------------------------------------------------- materials (noise in object space: metres)


def height_fac(nt, coord, z0, z1):
    """0 at z0 .. 1 at z1 (clamped): the object's height in metres as a factor."""
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(coord.outputs["Object"], sep.inputs[0])
    mr = nt.nodes.new("ShaderNodeMapRange")
    mr.inputs["From Min"].default_value = z0
    mr.inputs["From Max"].default_value = z1
    nt.links.new(sep.outputs["Z"], mr.inputs["Value"])
    return mr.outputs["Result"]


def bark(name, key, furrow=(2.2, (9, 9, 0.8)), moss_to=0.0):
    """trees.py's bark (vertical furrows over a blotchy colour), with moss greening the foot up to moss_to metres."""
    mat, nt = fresh(name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    f = noise_ramp(nt, coord, furrow[0], 6.0, (0.42, 0.0), (0.6, 1.0), stretch=furrow[1], rough=0.65)
    out = colour_ramp(nt, f.outputs["Color"], [(0.0, COL[key + "_dark"]), (0.45, COL[key]), (1.0, COL[key + "_pale"])])
    blotch = noise_ramp(nt, coord, 1.2, 3.0, (0.35, 0.8), (0.65, 1.12))
    out = multiply(nt, out, [blotch.outputs["Color"]])
    if moss_to > 0:
        # Moss: green patches on the foot and the tops of the limbs, fading up the trunk.
        patch = noise_ramp(nt, coord, 1.8, 4.0, (0.45, 0.0), (0.6, 1.0))
        up = colour_ramp(nt, height_fac(nt, coord, 0.0, moss_to), [(0.0, (1.0,) * 3), (1.0, (0.0,) * 3)])
        weight = multiply(nt, patch.outputs["Color"], [up])
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        nt.links.new(weight, mix.inputs["Factor"])
        nt.links.new(out, mix.inputs[6])
        mix.inputs[7].default_value = (*COL["moss"], 1)
        out = mix.outputs[2]
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def birch_bark():
    """White bark, black horizontal dashes (noise squashed along z), the foot dark grey and fissured."""
    mat, nt = fresh("tree_birch_bark")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    dash = noise_ramp(nt, coord, 1.6, 4.0, (0.6, 1.0), (0.68, 0.0), stretch=(1.4, 1.4, 16), rough=0.6)
    out = colour_ramp(nt, dash.outputs["Color"], [(0.0, COL["birch_mark"]), (1.0, COL["birch_bark"])])
    fine = noise_ramp(nt, coord, 8.0, 3.0, (0.3, 0.86), (0.7, 1.05))
    foot = noise_ramp(nt, coord, 2.6, 5.0, (0.42, 0.12), (0.6, 0.5), stretch=(9, 9, 0.8))
    up = height_fac(nt, coord, 0.4, 2.2)
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    nt.links.new(up, mix.inputs["Factor"])
    nt.links.new(foot.outputs["Color"], mix.inputs[6])
    mix.inputs[7].default_value = (1, 1, 1, 1)
    out = multiply(nt, out, [fine.outputs["Color"], mix.outputs[2]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def leaves(name, key, patch_scale, fine_scale):
    """trees.py's leaves: patches of paler and darker green, a fine speckle, the undersides darker."""
    mat, nt = fresh(name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    patch = noise_ramp(nt, coord, patch_scale, 3.0, (0.35, 0.0), (0.65, 1.0))
    out = colour_ramp(nt, patch.outputs["Color"], [(0.0, COL[key + "_dark"]), (0.45, COL[key]), (1.0, COL[key + "_pale"])])
    fine = noise_ramp(nt, coord, fine_scale, 4.0, (0.38, 0.45), (0.62, 1.3), rough=0.75)
    side = colour_ramp(nt, normal_z(nt), [(0.1, (0.45,) * 3), (0.55, (0.85,) * 3), (0.9, (1.08,) * 3)])
    out = multiply(nt, out, [fine.outputs["Color"], side])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def reed_material():
    """Green blades yellowing towards the tips, streaked along their length."""
    mat, nt = fresh("reeds_blade")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    tip = colour_ramp(nt, height_fac(nt, coord, 0.5, 2.0), [(0.0, COL["reed"]), (1.0, COL["reed_dry"])])
    streak = noise_ramp(nt, coord, 3.0, 3.0, (0.3, 0.7), (0.7, 1.15), stretch=(12, 12, 0.5))
    out = multiply(nt, tip, [streak.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def plain(name, key, scale=6.0):
    mat, nt = fresh(name)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    speck = noise_ramp(nt, coord, scale, 4.0, (0.35, 0.7), (0.65, 1.15))
    out = multiply(nt, colour_ramp(nt, speck.outputs["Color"], [(0.0, COL[key]), (1.0, COL[key])]), [speck.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def materials():
    return {
        "old_bark": bark("tree_oak_old_bark", "old_bark", furrow=(1.6, (7, 7, 0.7)), moss_to=2.5),
        "old_leaves": leaves("tree_oak_old_leaves", "old_leaf", 0.7, 4.0),
        "birch_bark": birch_bark(),
        "birch_leaves": leaves("tree_birch_leaves", "birch_leaf", 1.3, 6.0),
        "spruce_bark": bark("tree_spruce_bark", "spruce_bark", furrow=(3.0, (6, 6, 6))),
        "spruce_needles": leaves("tree_spruce_needles", "spruce_needle", 1.2, 7.0),
        "linden_bark": bark("tree_linden_bark", "linden_bark", furrow=(3.0, (10, 10, 0.9))),
        "linden_leaves": leaves("tree_linden_leaves", "linden_leaf", 0.9, 5.0),
        "dead_bark": bark("tree_dead_bark", "dead_bark", furrow=(2.0, (12, 12, 0.6))),
        "reed": reed_material(),
        "cattail": plain("reeds_cattail", "cattail"),
        "hazel_bark": bark("bush_hazel_bark", "hazel_bark", furrow=(4.0, (6, 6, 1.5))),
        "hazel_leaves": leaves("bush_hazel_leaves", "hazel_leaf", 1.6, 7.0),
        "fern": leaves("fern_frond", "fern", 1.8, 9.0),
    }


# ---------------------------------------------------------------- geometry


def gnarl(geo, amp, freq, seed, above=0.0):
    """Push each vertex by a smooth noise vector (lumps of about 1 / freq metres), only above z = above."""
    verts, faces, fuv = geo
    off = V((seed * 5.3, seed * 2.9, seed * 7.1))
    out = []
    for v in verts:
        if v.z < above:
            out.append(v)
            continue
        n = noise.noise_vector(v * freq + off)
        out.append(v + V((n.x, n.y, n.z * 0.3)) * amp)
    return out, faces, fuv


def limb(b, mat, pts, r0, r1, tag="branch", n=6):
    """A branch through pts, its radius tapering from r0 to r1; the tip capped."""
    k = len(pts) - 1
    keys = [(p, r0 + (r1 - r0) * i / k, r0 + (r1 - r0) * i / k) for i, p in enumerate(pts)]
    b.add(tube(keys, sub=2, n=n, ref=V((0, 0, 1)), caps=(False, True)), mat, "root", tag)


def crown(b, mat, blobs, amp=0.2, freq=1.25, n=11, rings=7):
    for k, (c, r) in enumerate(blobs):
        c = V(c)
        b.add(lumpy(ellipsoid(c, r, n=n, rings=rings), c, amp, freq, k + 1), mat, "root", "crown")


def out_dir(yaw_deg):
    a = math.radians(yaw_deg)
    return V((math.cos(a), math.sin(a), 0))


def build_oak_old(b, M):
    rnd = random.Random(23)

    def gnarled(th, a):
        """Buttress roots at the ground (a = 1), lobes and hollows twisting up the trunk."""
        return flare(th, a * 1.6) * (1 + 0.09 * math.sin(5 * th + 7 * a) + 0.06 * math.sin(3 * th - 5 * a))

    keys = [((0, 0, -ROOT_DEPTH), 1.35, 1.35, 1.0), ((0, 0, 0.2), 1.2, 1.2, 0.9), ((0.05, 0, 1.0), 1.0, 1.0, 0.5),
            ((0.12, 0.05, 2.0), 0.92, 0.92, 0.3), ((0.18, 0.08, 3.0), 0.88, 0.88, 0.15), ((0.2, 0.1, 3.9), 0.7, 0.7, 0.0)]
    b.add(gnarl(tube(keys, sub=3, n=16, ref=V((1, 0, 0)), shape=gnarled, caps=(True, True)), 0.12, 0.9, 1, above=-1),
          M["old_bark"], "root", "trunk")
    blobs = []
    # Five crooked limbs: out almost level first, then up, each with a kink and a side branch.
    for k, (yaw, z0, reach, rise) in enumerate(((10, 3.2, 5.2, 3.2), (85, 3.6, 4.6, 3.8), (160, 3.0, 5.4, 2.8),
                                                (230, 3.5, 4.8, 3.5), (300, 3.3, 5.0, 3.0))):
        out = out_dir(yaw + rnd.uniform(-8, 8))
        side = V((-out.y, out.x, 0))
        start = V((0.2, 0.1, z0))
        p1 = start + out * reach * 0.35 + V((0, 0, rise * 0.15)) + side * rnd.uniform(-0.4, 0.4)
        p2 = start + out * reach * 0.7 + V((0, 0, rise * 0.4)) + side * rnd.uniform(-0.6, 0.6)
        end = start + out * reach + V((0, 0, rise))
        tip = end + out * 0.6 + V((0, 0, 1.4))
        b.add(gnarl(tube([(start, 0.5, 0.5), (p1, 0.4, 0.4), (p2, 0.3, 0.3), (end, 0.2, 0.2), (tip, 0.09, 0.09)],
                         sub=3, n=8, ref=V((0, 0, 1)), caps=(False, True)), 0.08, 1.4, k + 3),
              M["old_bark"], "root", "branch")
        s = 1 if k % 2 else -1
        fork = p2 + side * s * 1.6 + V((0, 0, 1.6))
        limb(b, M["old_bark"], [p1, p1 + out * 0.6 + side * s * 1.0 + V((0, 0, 1.0)), fork, fork + side * s * 0.5 + V((0, 0, 1.1))],
             0.2, 0.05)
        blobs.append((end + V((0, 0, 0.9)), (2.6 + rnd.uniform(-0.2, 0.3), 2.5 + rnd.uniform(-0.2, 0.3), 1.9)))
        blobs.append((fork + V((0, 0, 0.9)) + side * s * 0.4, (2.0, 2.0, 1.6)))
    for k in range(5):  # the upper canopy, over the gaps between the limbs, and a top
        a = math.radians(50 + 72 * k + rnd.uniform(-12, 12))
        blobs.append((V((3.2 * math.cos(a), 3.2 * math.sin(a), 9.6 + rnd.uniform(-0.4, 0.4))), (2.6, 2.5, 1.9)))
    blobs.append((V((0.3, 0.1, 9.4)), (3.2, 3.2, 2.2)))
    blobs.append((V((0.2, 0.2, 11.6)), (2.6, 2.6, 1.6)))
    crown(b, M["old_leaves"], blobs, amp=0.22, freq=0.9, n=13, rings=8)


def build_birch(b, M):
    rnd = random.Random(31)
    top = 14.0
    lean = V((0.5, 0.2, 0))
    keys = [((0, 0, -ROOT_DEPTH), 0.26, 0.26, 1.0), ((0, 0, 0.1), 0.22, 0.22, 1.0), ((0.03, 0.01, 1.2), 0.18, 0.18, 0.0)]
    for z in (4.0, 7.5, 10.5, top - 0.6):
        t = z / top
        keys.append((V((0, 0, z)) + lean * t ** 1.3 + V((0.12 * math.sin(z * 0.8), 0, 0)), 0.17 * (1 - t) + 0.025, 0.17 * (1 - t) + 0.025, 0.0))
    b.add(tube(keys, sub=3, n=8, ref=V((1, 0, 0)), shape=lambda th, a: 1 + a * 0.4 * (flare(th, 1.0) - 1), caps=(True, True)),
          M["birch_bark"], "root", "trunk")

    def axis(z):
        t = z / top
        return V((0, 0, z)) + lean * t ** 1.3

    blobs = []
    for k in range(15):  # thin branches angling up, a small airy clump hanging from each tip
        z = 4.8 + k * 0.58 + rnd.uniform(-0.2, 0.2)
        out = out_dir(k * 137.5 + rnd.uniform(-15, 15))
        reach = 1.7 * (1 - (z - 5) / 11) + 0.5
        start = axis(z)
        mid = start + out * reach * 0.5 + V((0, 0, reach * 0.55))
        end = start + out * reach + V((0, 0, reach * 0.9))
        limb(b, M["birch_bark"], [start, mid, end], 0.05, 0.015, n=5)
        blobs.append((end + out * 0.15 - V((0, 0, 0.45)), (0.9 + rnd.uniform(-0.1, 0.15), 0.85 + rnd.uniform(-0.1, 0.15), 1.3)))
    blobs.append((axis(top) - V((0, 0, 0.3)), (0.8, 0.8, 1.2)))
    blobs.append((axis(top - 2.4), (1.1, 1.1, 1.5)))
    crown(b, M["birch_leaves"], blobs, amp=0.25, freq=1.8, n=10, rings=6)


def build_birch_young(b, M):
    rnd = random.Random(37)
    blobs = []
    for k, (top, lean) in enumerate(((5.4, V((0.35, 0.1, 0))), (4.3, V((-0.75, -0.3, 0))))):
        foot = V((0.05 - 0.14 * k, 0.03, 0))

        def axis(z, top=top, lean=lean, foot=foot):
            return foot + V((0, 0, z)) + lean * (z / top) ** 1.2

        keys = [(foot - V((0, 0, ROOT_DEPTH)), 0.075, 0.075, 0.0), (axis(1.0), 0.06, 0.06, 0.0), (axis(top * 0.6), 0.038, 0.038, 0.0), (axis(top - 0.3), 0.014, 0.014, 0.0)]
        b.add(tube(keys, sub=3, n=6, ref=V((1, 0, 0)), caps=(True, True)), M["birch_bark"], "root", "trunk")
        n = 7 - 2 * k
        for j in range(n):
            z = 1.7 + (top - 2.3) * j / (n - 1)
            out = out_dir(k * 60 + j * 137.5 + rnd.uniform(-15, 15))
            reach = 0.75 * (1 - z / top) + 0.25
            end = axis(z) + out * reach + V((0, 0, reach * 0.9))
            limb(b, M["birch_bark"], [axis(z), axis(z) + out * reach * 0.5 + V((0, 0, reach * 0.55)), end], 0.02, 0.008, n=4)
            blobs.append((end - V((0, 0, 0.12)), (0.46 + rnd.uniform(-0.06, 0.08), 0.44 + rnd.uniform(-0.06, 0.08), 0.6)))
        blobs.append((axis(top - 0.15), (0.34, 0.34, 0.6)))
    crown(b, M["birch_leaves"], blobs, amp=0.28, freq=3.2, n=8, rings=5)


def build_spruce(b, M):
    rnd = random.Random(41)
    top = 16.0
    keys = [((0, 0, -ROOT_DEPTH), 0.42, 0.42, 1.0), ((0, 0, 0.1), 0.36, 0.36, 1.0), ((0, 0, 1.0), 0.30, 0.30, 0.0),
            ((0, 0, 6.0), 0.22, 0.22, 0.0), ((0, 0, 11.0), 0.12, 0.12, 0.0), ((0, 0, top - 0.8), 0.04, 0.04, 0.0)]
    b.add(tube(keys, sub=2, n=8, ref=V((1, 0, 0)), shape=lambda th, a: 1 + a * 0.5 * (flare(th, 1.0) - 1), caps=(True, True)),
          M["spruce_bark"], "root", "trunk")
    tiers = 13
    for i in range(tiers):
        t = i / (tiers - 1)
        rim_z = 0.6 + 14.2 * t ** 1.05
        radius = 2.8 * (1 - t) ** 1.05 + 0.3
        height = 1.4 + radius * 0.5 if i < tiers - 1 else top - rim_z
        apex = rim_z + height
        teeth = 11 if radius > 1.6 else 8 if radius > 0.8 else 6
        phase = rnd.uniform(0, 2 * math.pi)
        jag = [rnd.uniform(0.85, 1.15) for _ in range(teeth)]

        def tips(th, teeth=teeth, phase=phase, jag=jag):
            x = (th * teeth / (2 * math.pi)) % 1.0
            tri = 1 - abs(2 * x - 1)
            return (0.74 + 0.36 * tri ** 1.5) * jag[int(th * teeth / (2 * math.pi)) % teeth]

        def droop(th, tips=tips, radius=radius):
            return 0.3 * radius * (tips(th) - 0.74) / 0.36

        profile = [(0.0, apex)]
        for s in (0.25, 0.5, 0.75):
            profile.append((radius * s, apex - height * s ** 1.3))
        profile += [(radius, rim_z), (radius * 0.55, rim_z + height * 0.2), (0.0, rim_z + height * 0.45)]
        b.add(revolve(profile, teeth * 2, tips, droop, twist=phase), M["spruce_needles"], "root", "crown")


def build_linden(b, M):
    rnd = random.Random(53)
    keys = [((0, 0, -ROOT_DEPTH), 0.55, 0.55, 1.0), ((0, 0, 0.15), 0.48, 0.48, 1.0), ((0, 0, 1.0), 0.4, 0.4, 0.0),
            ((0.03, 0, 2.5), 0.36, 0.36, 0.0), ((0.05, 0.02, 4.0), 0.3, 0.3, 0.0), ((0.05, 0.02, 7.5), 0.16, 0.16, 0.0)]
    b.add(tube(keys, sub=2, n=10, ref=V((1, 0, 0)), shape=flare, caps=(True, True)), M["linden_bark"], "root", "trunk")
    blobs = [((0, 0, 8.2), (3.6, 3.6, 3.4))]
    for k in range(6):  # the lower ring: branches out to it from the crown's foot
        out = out_dir(k * 60 + rnd.uniform(-10, 10))
        start = V((0.04, 0.01, 3.6 + 0.25 * k))
        end = start + out * 2.4 + V((0, 0, 2.0))
        limb(b, M["linden_bark"], [start, start + out * 1.2 + V((0, 0, 0.7)), end], 0.16, 0.05)
        blobs.append((end + out * 0.4 + V((0, 0, 0.4)), (2.3 + rnd.uniform(-0.1, 0.2), 2.2 + rnd.uniform(-0.1, 0.2), 1.9)))
    for k in range(5):
        a = math.radians(30 + 72 * k + rnd.uniform(-10, 10))
        blobs.append((V((2.2 * math.cos(a), 2.2 * math.sin(a), 9.9 + rnd.uniform(-0.3, 0.3))), (2.1, 2.0, 1.8)))
    blobs.append((V((0, 0.1, 11.5)), (2.0, 2.0, 1.5)))
    crown(b, M["linden_leaves"], blobs, amp=0.18, freq=1.1, n=12, rings=7)


def build_dead(b, M):
    rnd = random.Random(67)

    def broken(th, a):
        """The root flare at the foot (a = 1); at the top (a = -1) a jagged break, splinters standing up."""
        if a >= 0:
            return flare(th, a) * (1 + 0.06 * math.sin(4 * th + 3 * a))
        return 1 + 0.5 * abs(math.sin(3.5 * th)) * -a

    keys = [((0, 0, -ROOT_DEPTH), 0.42, 0.42, 1.0), ((0, 0, 0.1), 0.38, 0.38, 1.0), ((0.05, 0, 1.2), 0.32, 0.32, 0.3),
            ((0.2, 0.05, 3.5), 0.26, 0.26, 0.0), ((0.45, 0.1, 5.8), 0.2, 0.2, 0.0), ((0.55, 0.12, 6.8), 0.17, 0.17, -1.0)]
    b.add(gnarl(tube(keys, sub=3, n=10, ref=V((1, 0, 0)), shape=broken, caps=(True, True)), 0.05, 1.5, 2), M["dead_bark"],
          "root", "trunk")
    for k, (z, yaw, reach, snapped) in enumerate(((2.6, 30, 1.6, True), (3.4, 150, 2.6, False), (4.2, 260, 2.2, False),
                                                  (4.9, 80, 1.0, True), (5.5, 200, 1.8, False))):
        out = out_dir(yaw + rnd.uniform(-10, 10))
        start = V((0.2 + 0.25 * (z - 3.5) / 2.3, 0.05, z))
        mid = start + out * reach * 0.5 + V((0, 0, reach * 0.35))
        end = start + out * reach + V((0, 0, reach * (0.4 if snapped else 0.9)))
        limb(b, M["dead_bark"], [start, mid, end], 0.13, 0.07 if snapped else 0.03)
        if not snapped:
            side = V((-out.y, out.x, 0)) * (1 if k % 2 else -1)
            limb(b, M["dead_bark"], [mid, mid + side * 0.5 + out * 0.3 + V((0, 0, 0.6)), mid + side * 0.7 + out * 0.4 + V((0, 0, 1.2))],
                 0.05, 0.015, n=5)


def build_reeds(b, M):
    rnd = random.Random(71)
    for k in range(60):
        a = rnd.uniform(0, 2 * math.pi)
        d = 0.65 * math.sqrt(rnd.random())
        out = V((math.cos(a), math.sin(a), 0))
        base = out * d - V((0, 0, SINK))
        h = rnd.uniform(1.3, 2.2)
        lean = out * (0.15 + d * 0.6) + V((rnd.uniform(-0.1, 0.1), rnd.uniform(-0.1, 0.1), 0))
        arch = rnd.random() < 0.4  # a leaf whose tip arches over and down
        mid = base + lean * 0.5 + V((0, 0, h * 0.55))
        top = base + lean + V((0, 0, h))
        pts = [base, mid, top]
        if arch:
            pts.append(top + lean.normalized() * 0.4 + V((0, 0, -0.25)))
        w = rnd.uniform(0.018, 0.028)
        keys = [(p, w * (1 - 0.85 * i / (len(pts) - 1)), 0.004) for i, p in enumerate(pts)]
        ref = V((math.cos(a + 1.5), math.sin(a + 1.5), 0))  # the blade's flat side faces out of the clump
        b.add(tube(keys, sub=2, n=4, ref=ref, caps=(False, True)), M["reed"], "root", "blade")
    for k in range(7):  # cattails: a stiff stem, a brown head, a spike above it
        a = rnd.uniform(0, 2 * math.pi)
        d = 0.45 * math.sqrt(rnd.random())
        base = V((d * math.cos(a), d * math.sin(a), -SINK))
        h = rnd.uniform(1.6, 2.1)
        top = base + V((0.08 * math.cos(a), 0.08 * math.sin(a), h))
        b.add(tube([(base, 0.01, 0.01), (top, 0.008, 0.008), (top + V((0, 0, 0.42)), 0.004, 0.004)], sub=1, n=4, caps=(False, True)),
              M["reed"], "root", "blade")
        b.add(ellipsoid(top + V((0, 0, 0.12)), (0.035, 0.035, 0.13), n=8, rings=5), M["cattail"], "root", "head")


def build_roots_hanging(b, M):
    rnd = random.Random(103)
    for k in range(11):  # each out of the ceiling, wandering down, a thinner one forking off
        a = math.radians(k * 137.5)
        d = 0.75 * math.sqrt(rnd.random())
        thick = 0.055 if k < 4 else rnd.uniform(0.015, 0.03)
        p = V((d * math.cos(a), d * math.sin(a), SINK))
        long = rnd.uniform(1.0, 1.4) if k < 4 else rnd.uniform(0.4, 1.1)
        pts = [p]
        for s in range(4):
            p = p + V((rnd.uniform(-0.16, 0.16), rnd.uniform(-0.16, 0.16), -(long + SINK) / 4))
            pts.append(p)
        limb(b, M["hazel_bark"], pts, thick, 0.006, n=6 if k < 4 else 5)
        for s in (1, 2):
            side = out_dir(rnd.uniform(0, 360))
            limb(b, M["hazel_bark"], [pts[s], pts[s] + side * 0.12 - V((0, 0, 0.15)), pts[s] + side * 0.2 - V((0, 0, 0.4))],
                 thick * 0.45, 0.004, n=4)


def build_hazel(b, M):
    rnd = random.Random(83)
    blobs = []
    for k in range(9):  # stems fanning out of one stool
        out = out_dir(k * 40 + rnd.uniform(-15, 15))
        base = out * 0.15 - V((0, 0, SINK))
        h = rnd.uniform(1.4, 2.0)
        reach = rnd.uniform(0.6, 1.1)
        mid = base + out * reach * 0.4 + V((0, 0, h * 0.5))
        top = base + out * reach + V((0, 0, h))
        limb(b, M["hazel_bark"], [base, mid, top], 0.035, 0.012, tag="stem", n=5)
        if k % 2 == 0:
            blobs.append((top + V((0, 0, -0.05)), (0.75 + rnd.uniform(-0.1, 0.15), 0.7 + rnd.uniform(-0.1, 0.15), 0.55)))
    for k in range(4):  # the lower leaves round the stems
        a = math.radians(20 + 90 * k + rnd.uniform(-15, 15))
        blobs.append((V((0.75 * math.cos(a), 0.75 * math.sin(a), 0.95)), (0.7, 0.65, 0.5)))
    blobs.append((V((0, 0, 1.6)), (0.8, 0.8, 0.55)))
    crown(b, M["hazel_leaves"], blobs, amp=0.25, freq=3.0, n=10, rings=6)


def build_fern(b, M):
    rnd = random.Random(97)
    for k in range(22):
        a = math.radians(k * 137.5 + rnd.uniform(-8, 8))
        out = V((math.cos(a), math.sin(a), 0))
        reach = rnd.uniform(0.8, 1.25)
        h = rnd.uniform(0.55, 0.9)
        pts = [-V((0, 0, SINK)), out * reach * 0.2 + V((0, 0, h * 0.8)), out * reach * 0.55 + V((0, 0, h)),
               out * reach * 0.85 + V((0, 0, h * 0.75)), out * reach * 1.05 + V((0, 0, h * 0.35))]
        widths = [0.01, 0.07, 0.11, 0.07, 0.01]
        keys = [(p, w, 0.008) for p, w in zip(pts, widths)]
        b.add(tube(keys, sub=3, n=6, ref=V((0, 0, 1)), caps=(False, True)), M["fern"], "root", "frond")


BUILDERS = {
    "tree_oak_old": build_oak_old,
    "tree_birch": build_birch,
    "tree_birch_young": build_birch_young,
    "tree_spruce": build_spruce,
    "tree_linden": build_linden,
    "tree_dead": build_dead,
    "reeds": build_reeds,
    "roots_hanging": build_roots_hanging,
    "bush_hazel": build_hazel,
    "fern": build_fern,
}


# ---------------------------------------------------------------- build and export


def build(bake=True, tex_dir=None, only=None):
    """Returns {name: obj}; each obj gets obj["texture"] = image name when baked."""
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    coll = common.clear_collection(COLL)
    M = materials()
    objs = {}
    for k, name in enumerate(MODELS):
        if only and name not in only:
            continue
        b = Builder()
        BUILDERS[name](b, M)
        obj = common.finish_mesh(b, coll, name)
        obj.data.set_sharp_from_angle(angle=math.radians(70))
        obj.location = (k * SPACING, 0, 0)
        common.uv_unwrap(obj, b.tags, boost={"trunk": ((0, 0, 1.5), 1.6), "branch": ((0, 0, 3.0), 1.4)})
        if bake:
            out = tex_dir or bpy.app.tempdir or "/tmp"
            tex = common.bake_texture(obj, os.path.join(out, name + ".png"), TEX_SIZE.get(name, 512), name, ao_distance=AO.get(name, 1.2))
            common.use_baked_material(obj, tex)
            obj["texture"] = tex.name
        objs[name] = obj
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        print("{}: {} verts, {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(
            name, len(obj.data.vertices), common.tri_count(obj), x0, x1, y0, y1, z0, z1))
    return objs


def export(objs, models_dir=None):
    models_dir = models_dir or os.path.join(REPO, "media", "models", "decor")
    os.makedirs(models_dir, exist_ok=True)
    p = os.path.join(REPO, "tools", "blender", "md3_export.py")
    g = {"__file__": p, "__name__": "md3_export"}
    exec(open(p).read(), g)
    for name, obj in objs.items():
        loc = obj.location.copy()
        obj.location = (0, 0, 0)
        bpy.context.view_layer.update()
        g["export_md3"](obj, os.path.join(models_dir, name + ".md3"), 0, 0)
        obj.location = loc
    bpy.context.view_layer.update()


def review(out_dir, objs):
    """Workbench renders of each: front at eye height and from above at 35 degrees, framed on its size."""
    os.makedirs(out_dir, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.resolution_x, scene.render.resolution_y = 480, 480
    cam = bpy.data.objects.get("flora_cam") or bpy.data.objects.new("flora_cam", bpy.data.cameras.new("flora_cam"))
    if cam.name not in scene.collection.objects:
        scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.lens = 35
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = trees.extents(obj)
        size = max(x1 - x0, y1 - y0, z1 - z0)
        target = obj.location + V((0, 0, (z1 + z0) / 2))
        for yaw, elev in ((0, 4), (40, 35)):
            d = V((math.sin(math.radians(yaw)) * math.cos(math.radians(elev)), -math.cos(math.radians(yaw)) * math.cos(math.radians(elev)),
                   math.sin(math.radians(elev))))
            cam.location = target + d * size * 1.7
            cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
            for o in objs.values():
                o.hide_render = o is not obj
            scene.render.filepath = os.path.join(out_dir, "{}_{}_{}.png".format(name, yaw, elev))
            bpy.ops.render.render(write_still=True)
            print("review ->", scene.render.filepath)
    for o in objs.values():
        o.hide_render = False


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor")
    if exporting:
        os.makedirs(tex_dir, exist_ok=True)
    objs = build(bake=exporting or "--bake" in args or "--review" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
