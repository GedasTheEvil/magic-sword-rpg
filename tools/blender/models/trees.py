"""Procedural outdoor trees (plan map-outdoor): an oak (broadleaf) and a pine (conifer), static decor of the outdoor
region.

    MCP:  p = ".../tools/blender/models/trees.py"; g = {"__file__": p, "__name__": "trees"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/trees.py -- [--export] [--bake] [--only oak,pine] [--review OUT_DIR]

Blender space: Z up, real sizes in metres. The engine draws decor at file scale (the header's ";unit=" restores the
metres, md3.py), not normalized: what is printed here is what stands in the world. Origin at the centre of the trunk's
base, the ground at z = 0 (game y = 0); the trunk reaches ROOT_DEPTH below it so it never floats on a slope. No facing:
both trees are round (the -Y side is the front only by name), so the engine may turn them to any yaw.

Static: one frame, no rig, no clips. Closed, opaque meshes (no alpha cards: the game draws models opaque and a model
texture's alpha is a metal mask; these textures are RGB, no metal).

The oak (tree_oak): ~9 m tall, crown ~7 m wide. A tapering trunk with a root flare, four main branches curving up and out
into a crown of lumpy blobs (ellipsoids displaced by Perlin noise).
The pine (tree_pine): ~12 m tall, ~5 m wide. A straight tapering trunk, bare low down, then stacked drooping tiers of
needles (closed surfaces of revolution, the rim cut into jagged drooping tips, each tier turned its own way).
The apple tree (tree_apple, plan map-items): ~5 m tall, ~6 m wide, low and broad on a short leaning trunk, its crown over the
party's head. Its apples (tree_apple_fruit) are a model of their own at the same origin: the game draws them while some are left.

Files: media/models/decor/tree_<name>.md3, media/textures/decor/tree_<name>.png (512 RGB, albedo x ambient occlusion like
the items: bark in grey-brown furrows, needles and leaves in varied greens, darker underneath and in the hollows; no baked
light, the engine lights them).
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

importlib.reload(common)
from common import REPO, Builder, ellipsoid, orient, tube  # noqa: E402

COLL = "trees_new"
TREES = ["oak", "pine", "apple", "apple_fruit"]
TEX_SIZE = 512
TEX_SIZES = {"apple_fruit": 128}  # the others: TEX_SIZE
ROOT_DEPTH = 0.3  # the trunk goes this far below the ground
SPACING = 12.0  # trees are spread along X in the scene (bake/review only; export is at the origin)

COL = {
    "oak_bark": (0.21, 0.18, 0.14),
    "oak_bark_dark": (0.09, 0.08, 0.06),
    "oak_bark_pale": (0.33, 0.30, 0.25),
    "oak_leaf": (0.20, 0.33, 0.09),
    "oak_leaf_pale": (0.34, 0.44, 0.14),
    "oak_leaf_dark": (0.07, 0.15, 0.04),
    "pine_bark": (0.34, 0.20, 0.12),
    "pine_bark_dark": (0.13, 0.08, 0.05),
    "pine_bark_pale": (0.50, 0.33, 0.20),
    "pine_needle": (0.09, 0.22, 0.10),
    "pine_needle_pale": (0.18, 0.32, 0.13),
    "pine_needle_dark": (0.03, 0.09, 0.05),
    "apple_bark": (0.24, 0.20, 0.165),
    "apple_bark_dark": (0.10, 0.08, 0.065),
    "apple_bark_pale": (0.40, 0.36, 0.30),
    "apple_leaf": (0.19, 0.34, 0.10),
    "apple_leaf_pale": (0.35, 0.47, 0.19),
    "apple_leaf_dark": (0.07, 0.16, 0.05),
    "apple_red": (0.66, 0.07, 0.035),
    "apple_red_pale": (0.78, 0.52, 0.10),
    "apple_red_dark": (0.45, 0.03, 0.025),
}


# ---------------------------------------------------------------- materials (noise in object space: metres)


def noise_ramp(nt, coord, scale, detail, lo, hi, stretch=(1, 1, 1), rough=0.5):
    """A grey factor from noise: lo = (position, grey), hi = (position, grey)."""
    new, link = nt.nodes.new, nt.links.new
    mp = new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = stretch
    link(coord.outputs["Object"], mp.inputs["Vector"])
    tex = new("ShaderNodeTexNoise")
    tex.inputs["Scale"].default_value = scale
    tex.inputs["Detail"].default_value = detail
    tex.inputs["Roughness"].default_value = rough
    link(mp.outputs["Vector"], tex.inputs["Vector"])
    ramp = new("ShaderNodeValToRGB")
    re = ramp.color_ramp.elements
    re[0].position, re[0].color = lo[0], (lo[1],) * 3 + (1,)
    re[1].position, re[1].color = hi[0], (hi[1],) * 3 + (1,)
    link(tex.outputs["Fac"], ramp.inputs["Fac"])
    return ramp


def colour_ramp(nt, fac, stops):
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    els = ramp.color_ramp.elements
    (p0, c0), (p1, c1) = stops[0], stops[-1]
    els[0].position, els[0].color = p0, (*c0, 1)
    els[1].position, els[1].color = p1, (*c1, 1)
    for p, c in stops[1:-1]:
        els.new(p).color = (*c, 1)
    nt.links.new(fac, ramp.inputs["Fac"])
    return ramp.outputs["Color"]


def multiply(nt, out, factors):
    for f in factors:
        m = nt.nodes.new("ShaderNodeVectorMath")
        m.operation = "MULTIPLY"
        nt.links.new(out, m.inputs[0])
        nt.links.new(f, m.inputs[1])
        out = m.outputs[0]
    return out


def normal_z(nt):
    """The normal's z remapped to 0 (facing down) .. 1 (facing up)."""
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(geo.outputs["Normal"], sep.inputs[0])
    remap = nt.nodes.new("ShaderNodeMath")
    remap.operation = "MULTIPLY_ADD"
    remap.inputs[1].default_value = 0.5
    remap.inputs[2].default_value = 0.5
    nt.links.new(sep.outputs["Z"], remap.inputs[0])
    return remap.outputs[0]


def fresh(name):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    nt = mat.node_tree
    for node in list(nt.nodes):
        if node.type not in ("OUTPUT_MATERIAL", "BSDF_PRINCIPLED"):
            nt.nodes.remove(node)
    nt.nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.9
    return mat, nt


def bark_material(kind):
    """Vertical furrows (noise stretched along z) over a blotchy grey-brown, the ridges paler."""
    mat, nt = fresh("tree_%s_bark" % kind)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    furrow = noise_ramp(nt, coord, 2.2, 6.0, (0.42, 0.0), (0.6, 1.0), stretch=(9, 9, 0.8), rough=0.65)
    out = colour_ramp(nt, furrow.outputs["Color"], [(0.0, COL[kind + "_bark_dark"]), (0.45, COL[kind + "_bark"]), (1.0, COL[kind + "_bark_pale"])])
    blotch = noise_ramp(nt, coord, 1.2, 3.0, (0.35, 0.8), (0.65, 1.12))
    out = multiply(nt, out, [blotch.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def leaf_material(kind, leaf, patch_scale, fine_scale):
    """Varied greens: big patches of paler and darker leaves, a fine leafy speckle, the undersides darker."""
    mat, nt = fresh("tree_%s_leaves" % kind)
    coord = nt.nodes.new("ShaderNodeTexCoord")
    patch = noise_ramp(nt, coord, patch_scale, 3.0, (0.35, 0.0), (0.65, 1.0))
    out = colour_ramp(nt, patch.outputs["Color"], [(0.0, COL[leaf + "_dark"]), (0.45, COL[leaf]), (1.0, COL[leaf + "_pale"])])
    fine = noise_ramp(nt, coord, fine_scale, 4.0, (0.38, 0.45), (0.62, 1.3), rough=0.75)
    side = colour_ramp(nt, normal_z(nt), [(0.1, (0.45,) * 3), (0.55, (0.85,) * 3), (0.9, (1.08,) * 3)])
    out = multiply(nt, out, [fine.outputs["Color"], side])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def fruit_material():
    """Red apples with a yellow cheek, each its own shade."""
    mat, nt = fresh("tree_apple_fruit")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    cheek = noise_ramp(nt, coord, 7.0, 1.0, (0.35, 0.0), (0.68, 1.0))
    out = colour_ramp(nt, cheek.outputs["Color"], [(0.0, COL["apple_red_dark"]), (0.5, COL["apple_red"]), (1.0, COL["apple_red_pale"])])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def materials():
    return {
        "oak_bark": bark_material("oak"),
        "oak_leaves": leaf_material("oak", "oak_leaf", 0.9, 4.5),
        "pine_bark": bark_material("pine"),
        "pine_needles": leaf_material("pine", "pine_needle", 1.1, 6.0),
        "apple_bark": bark_material("apple"),
        "apple_leaves": leaf_material("apple", "apple_leaf", 1.2, 6.5),
        "apple_fruit": fruit_material(),
    }


# ---------------------------------------------------------------- geometry


def lumpy(geo, centre, amp, freq, seed, flat=0.75):
    """Displace a blob radially from centre by Perlin noise (lumps of about 1 / freq metres); the underside flattened."""
    verts, faces, fuv = geo
    c = V(centre)
    off = V((seed * 13.1, seed * 7.7, seed * 3.3))
    out = []
    for v in verts:
        d = v - c
        if d.z < 0:
            d.z *= flat
        p = v * freq + off
        k = 1 + amp * noise.noise(p) + amp * 0.5 * noise.noise(p * 2.3 + off)
        out.append(c + d * k)
    return out, faces, fuv


def revolve(profile, n, radius_k=None, droop=None, twist=0.0):
    """A closed surface of revolution round Z from a clockwise (r, z) profile (r = 0 ends are single points).

    radius_k(th) -> multiplier of the rim (applied by (r / r_max)^2), droop(th) -> drop of the rim in metres (the same
    weight). Returns (verts, faces, uvs) with the faces turned outwards."""
    r_max = max(r for r, _ in profile)
    verts, rings = [], []
    for r, z in profile:
        if r <= 1e-6:
            rings.append([len(verts)] * n)
            verts.append(V((0, 0, z)))
            continue
        ring = []
        w = (r / r_max) ** 2
        for j in range(n):
            th = 2 * math.pi * j / n + twist
            k = 1 + ((radius_k(th) if radius_k else 1.0) - 1) * w
            dz = (droop(th) if droop else 0.0) * w
            ring.append(len(verts))
            verts.append(V((r * k * math.cos(th), r * k * math.sin(th), z - dz)))
        rings.append(ring)
    faces, fuv = [], []
    for i in range(len(profile) - 1):
        (r0, z0), (r1, z1) = profile[i], profile[i + 1]
        nr, nz = -(z1 - z0), r1 - r0  # outward for a clockwise profile
        for j in range(n):
            j2 = (j + 1) % n
            quad = [rings[i][j], rings[i][j2], rings[i + 1][j2], rings[i + 1][j]]
            uv = [(j / n, i), ((j + 1) / n, i), ((j + 1) / n, i + 1), (j / n, i + 1)]
            face, fu = [], []
            for idx, u in zip(quad, uv):
                if idx not in face:
                    face.append(idx)
                    fu.append(u)
            th = 2 * math.pi * (j + 0.5) / n + twist
            f = orient(verts, face, V((nr * math.cos(th), nr * math.sin(th), nz)))
            faces.append(f)
            fuv.append(fu if f is face else fu[::-1])
    return verts, faces, fuv


def flare(th, a):
    """Root flare: four buttress lobes, a = 1 at the ground, 0 a metre up."""
    return 1 + a * (0.22 * max(0.0, math.cos(2 * th + 0.4)) ** 3 + 0.12 * max(0.0, math.cos(3 * th + 1.3)) ** 3)


def build_oak(b, M):
    rnd = random.Random(7)
    # Trunk: flared at the ground, tapering, leaning a little, running up into the middle of the crown.
    keys = [((0, 0, -ROOT_DEPTH), 0.64, 0.64, 1.0), ((0, 0, 0.15), 0.55, 0.55, 1.0), ((0.02, 0, 0.9), 0.45, 0.45, 0.0),
            ((0.08, 0.03, 2.0), 0.39, 0.39, 0.0), ((0.12, 0.05, 3.0), 0.30, 0.30, 0.0), ((0.1, 0.0, 4.4), 0.18, 0.18, 0.0)]
    b.add(tube(keys, sub=2, n=10, ref=V((1, 0, 0)), shape=flare, caps=(True, True)), M["oak_bark"], "root", "trunk")
    # Main branches: from the top of the trunk, out and up into the crown's side blobs.
    blobs = [((0.1, 0.0, 6.0), (2.3, 2.3, 1.9))]
    for k, (yaw, z0, reach, rise) in enumerate(((25, 2.5, 2.1, 2.3), (120, 2.8, 1.9, 2.0), (205, 2.3, 2.2, 2.2), (295, 3.0, 1.8, 2.5))):
        a = math.radians(yaw)
        out = V((math.cos(a), math.sin(a), 0))
        start = V((0.1, 0.02, z0))
        mid = start + out * reach * 0.45 + V((0, 0, rise * 0.35))
        end = start + out * reach + V((0, 0, rise))
        tip = end + out * 0.5 + V((0, 0, 0.9))
        b.add(tube([(start, 0.2, 0.2), (mid, 0.16, 0.16), (end, 0.11, 0.11), (tip, 0.06, 0.06)], sub=2, n=6, ref=V((0, 0, 1)),
                   caps=(False, True)), M["oak_bark"], "root", "branch")
        # A side twig from the mid of the branch: more limbs to see under the crown.
        twig = mid + out * 0.3 + V((0, 0, 0.2))
        side = V((-out.y, out.x, 0)) * (1 if k % 2 else -1)
        b.add(tube([(mid, 0.09, 0.09), (twig + side * 0.8 + V((0, 0, 0.5)), 0.06, 0.06), (twig + side * 1.2 + V((0, 0, 1.3)), 0.035, 0.035)],
                   sub=2, n=5, ref=V((0, 0, 1)), caps=(False, True)), M["oak_bark"], "root", "branch")
        blobs.append((end + out * 0.15 + V((0, 0, 0.5)), (1.5 + rnd.uniform(-0.1, 0.2), 1.45 + rnd.uniform(-0.1, 0.2), 1.2)))
    for k in range(4):  # the upper ring, between the branch blobs, and a top
        a = math.radians(70 + 90 * k + rnd.uniform(-15, 15))
        blobs.append((V((1.5 * math.cos(a), 1.5 * math.sin(a), 7.0 + rnd.uniform(-0.3, 0.3))), (1.35, 1.3, 1.1)))
    blobs.append((V((0.2, 0.1, 7.7)), (1.5, 1.5, 1.1)))
    for k, (c, r) in enumerate(blobs):
        geo = ellipsoid(c, r, n=11, rings=7)
        b.add(lumpy(geo, c, 0.2, 1.25, k + 1), M["oak_leaves"], "root", "crown")


def build_pine(b, M):
    rnd = random.Random(11)
    top = 12.0
    keys = [((0, 0, -ROOT_DEPTH), 0.38, 0.38, 1.0), ((0, 0, 0.1), 0.32, 0.32, 1.0), ((0, 0, 1.0), 0.27, 0.27, 0.0),
            ((0, 0, 5.0), 0.21, 0.21, 0.0), ((0, 0, 9.0), 0.12, 0.12, 0.0), ((0, 0, top - 0.8), 0.05, 0.05, 0.0)]
    b.add(tube(keys, sub=2, n=8, ref=V((1, 0, 0)), shape=lambda th, a: 1 + a * 0.5 * (flare(th, 1.0) - 1), caps=(True, True)),
          M["pine_bark"], "root", "trunk")
    tiers = 9
    for i in range(tiers):
        t = i / (tiers - 1)
        rim_z = 3.0 + 7.9 * t ** 0.95
        radius = 2.0 * (1 - t) ** 0.9 + 0.35
        height = 0.9 + radius * 0.55 if i < tiers - 1 else top - rim_z
        apex = rim_z + height
        teeth = 9 if radius > 1.2 else 7
        phase = rnd.uniform(0, 2 * math.pi)
        jag = [rnd.uniform(0.85, 1.15) for _ in range(teeth)]

        def tips(th, teeth=teeth, phase=phase, jag=jag):
            """Sawtooth rim: sharp tips between notches, each tip its own length."""
            x = (th * teeth / (2 * math.pi)) % 1.0
            tri = 1 - abs(2 * x - 1)  # 0 notch .. 1 tip
            return (0.72 + 0.4 * tri ** 1.5) * jag[int(th * teeth / (2 * math.pi)) % teeth]

        def droop(th, tips=tips, radius=radius):
            return 0.18 * radius * (tips(th) - 0.72) / 0.4

        n = teeth * 2
        # Clockwise profile: the apex, the top surface sagging down to the rim (drooping boughs), the underside back
        # up to the trunk.
        profile = [(0.0, apex)]
        for s in (0.25, 0.5, 0.75):
            profile.append((radius * s, apex - height * s ** 1.5))
        profile += [(radius, rim_z), (radius * 0.6, rim_z + height * 0.18), (0.0, rim_z + height * 0.42)]
        b.add(revolve(profile, n, tips, droop, twist=phase), M["pine_needles"], "root", "crown")


def apple_crown():
    """The crown's lumps (verts, faces, uvs) and their middles, the same for the tree and its apples."""
    rnd = random.Random(23)
    blobs = [(V((0.1, 0.05, 3.9)), (1.55, 1.5, 0.95))]
    for k in range(6):  # a broad ring, hanging a little lower outside
        a = math.radians(60 * k + rnd.uniform(-10, 10))
        out = rnd.uniform(1.65, 1.95)
        blobs.append((V((out * math.cos(a), out * math.sin(a), 3.05 + rnd.uniform(-0.12, 0.2))),
                      (1.15 + rnd.uniform(-0.1, 0.15), 1.1 + rnd.uniform(-0.1, 0.1), 0.85)))
    return [(c, lumpy(ellipsoid(c, r, n=12, rings=7), c, 0.24, 1.7, k + 31)) for k, (c, r) in enumerate(blobs)]


def build_apple(b, M):
    keys = [((0, 0, -ROOT_DEPTH), 0.34, 0.34, 1.0), ((0, 0, 0.1), 0.28, 0.28, 1.0), ((0.03, 0, 0.6), 0.20, 0.20, 0.0),
            ((0.10, 0.03, 1.2), 0.185, 0.185, 0.0), ((0.12, 0.05, 1.7), 0.17, 0.17, 0.0), ((0.06, 0.05, 3.2), 0.08, 0.08, 0.0)]
    b.add(tube(keys, sub=2, n=10, ref=V((1, 0, 0)), shape=flare, caps=(True, True)), M["apple_bark"], "root", "trunk")
    for yaw, z0, reach, rise in ((15, 1.45, 1.7, 1.4), (88, 1.6, 1.5, 1.5), (160, 1.4, 1.75, 1.45), (232, 1.55, 1.6, 1.4), (305, 1.5, 1.7, 1.55)):
        a = math.radians(yaw)
        out = V((math.cos(a), math.sin(a), 0))
        start = V((0.11, 0.04, z0))
        mid = start + out * reach * 0.5 + V((0, 0, rise * 0.38))
        end = start + out * reach + V((0, 0, rise))
        b.add(tube([(start, 0.11, 0.11), (mid, 0.085, 0.085), (end, 0.04, 0.04)], sub=3, n=6, ref=V((0, 0, 1)), caps=(False, True)),
              M["apple_bark"], "root", "branch")
    for _, geo in apple_crown():
        b.add(geo, M["apple_leaves"], "root", "crown")


def build_apple_fruit(b, M):
    """Apples on the outside of the crown, most on its lower half, where they are seen from the ground."""
    rnd = random.Random(41)
    crown = apple_crown()
    hung = []
    spots = [(c, v) for c, geo in crown for v in geo[0]]
    rnd.shuffle(spots)
    for c, v in spots:
        buried = any((v - other).length < 0.95 for other, _ in crown if other != c)
        if v.z < 2.2 or v.z > 4.1 or buried or any((v - h).length < 0.38 for h in hung):
            continue
        hung.append(v)
        r = rnd.uniform(0.055, 0.068)
        p = v + (v - c).normalized() * r * 0.45 - V((0, 0, r * 0.3))
        b.add(ellipsoid(p, (r, r, r * 0.9), n=7, rings=5), M["apple_fruit"], "root", "fruit")
        if len(hung) == 60:
            break


BUILDERS = {"oak": build_oak, "pine": build_pine, "apple": build_apple, "apple_fruit": build_apple_fruit}


# ---------------------------------------------------------------- build and export


def extents(obj):
    vs = obj.data.vertices
    return tuple((min(v.co[a] for v in vs), max(v.co[a] for v in vs)) for a in range(3))


def build(bake=True, tex_dir=None, only=None):
    """Returns {tree: obj}; each obj gets obj["texture"] = image name when baked."""
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    coll = common.clear_collection(COLL)
    M = materials()
    objs = {}
    for k, name in enumerate(TREES):
        if only and name not in only:
            continue
        b = Builder()
        BUILDERS[name](b, M)
        obj = common.finish_mesh(b, coll, "tree_" + name)
        obj.data.set_sharp_from_angle(angle=math.radians(70))
        obj.location = (k * SPACING, 0, 0)
        common.uv_unwrap(obj, b.tags, boost={"trunk": ((0, 0, 1.5), 1.6), "branch": ((0, 0, 3.0), 1.4)})
        if bake:
            out = tex_dir or bpy.app.tempdir or "/tmp"
            tex = common.bake_texture(obj, os.path.join(out, "tree_%s.png" % name), TEX_SIZES.get(name, TEX_SIZE), "tree_" + name, ao_distance=1.2)
            common.use_baked_material(obj, tex)
            obj["texture"] = tex.name
        objs[name] = obj
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = extents(obj)
        print("tree_{}: {} verts, {} tris, x {:.2f}..{:.2f}, y {:.2f}..{:.2f}, z {:.2f}..{:.2f} (m)".format(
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
        g["export_md3"](obj, os.path.join(models_dir, "tree_%s.md3" % name), 0, 0)
        obj.location = loc
    bpy.context.view_layer.update()


def review(out_dir, objs):
    """Workbench renders of each tree: front at eye height (1.7 m) and from above at 35 degrees."""
    os.makedirs(out_dir, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    scene.render.resolution_x, scene.render.resolution_y = 480, 560
    cam = bpy.data.objects.get("trees_cam") or bpy.data.objects.new("trees_cam", bpy.data.cameras.new("trees_cam"))
    if cam.name not in scene.collection.objects:
        scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.lens = 35
    for name, obj in objs.items():
        (x0, x1), _, (z0, z1) = extents(obj)
        target = obj.location + V((0, 0, (z1 + z0) / 2))
        for yaw, elev in ((0, 4), (40, 35)):
            d = V((math.sin(math.radians(yaw)) * math.cos(math.radians(elev)), -math.cos(math.radians(yaw)) * math.cos(math.radians(elev)),
                   math.sin(math.radians(elev))))
            cam.location = target + d * (z1 - z0) * 1.9
            cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
            for o in objs.values():
                o.hide_render = o is not obj
            scene.render.filepath = os.path.join(out_dir, "tree_{}_{}_{}.png".format(name, yaw, elev))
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
