"""The bog's dead (plan bog-dead): the first undead, a family of three from the bog Raganų raistas. MPFB humans as the
walkers are (villager.py's body, weights, decimate and bake), drowned: bog-dark skin, rags torn by noise, weed.

    CLI:  blender -b --python tools/blender/models/bog_dead.py -- --id drowned --export [--samples N] [--size PX]
          blender -b --python tools/blender/models/bog_dead.py -- --all --export
          blender -b --python tools/blender/models/bog_dead.py -- --id drowned --export-glb   (the .glb alone, no bake)
          BOG=bog_walker blender -b --python tools/blender/render_sheet.py -- tools/blender/models/bog_dead.py OUT
              "walk@180:0,4,8" "rise@110:0,8,14,20,29"   (review; no bake; yaw 180 is the front)

Per id (SPECS):
  drowned     a gaunt man, his skin tanned by the peat, rust-red wet hair, the rags of a linen tunic and breeches, a
              rope round his neck, some weed.
  bog_walker  a big one long dead, overgrown: moss on whatever looks up, weed all over, a mane of it, roots grown out
              of its back.
  bog_ghost   a drowned woman, pale: a long torn shift that ends in tatters instead of feet, long loose hair. The game
              draws it see-through and floating (monsters.tsv `opacity`, `hover`).

Writes media/models/monsters/undead/<id>.glb and media/textures/monsters/undead/<id>.png (1024 square, RGBA: the hair
cards' tiles in the top strip). Joints: villager.KEEP_BONES.

Blender space: as villager.py (built facing -Y at doll_body.HEIGHT, the rig turned and scaled at the end: exported it
faces +Y, `facing` 0, its feet on the floor at the origin).

Clips (key frames of a pose dict, mixed by `blend`; about 12.5 frames a second in the game):
  walk  the reference: a shuffle, one leg dragged, the arms hanging forward (the ghost: a drift, leaning, trailing).
  idle  a slow sway.  att: both arms up and clawed down.  die (once): the knees go, then on its face.
  rise  (once; not the ghost) lying on its back half in the mud, an arm up, sits up, crouches, stands. The game sets its
        frame by how far the monster has risen (Monster::risen): frame 0 is also how it lies.
"""

import argparse
import math
import os
import random
import sys

import bmesh
import bpy
from mathutils import Matrix, noise
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "blender"))
sys.path.insert(0, HERE)

import common  # noqa: E402
import doll_body  # noqa: E402
import doll_hair  # noqa: E402
import paper_doll as pd  # noqa: E402
import villager as vg  # noqa: E402

CATEGORY = "monsters/undead"
TEXTURES = os.path.join(REPO, "media", "textures", "monsters", "undead")
LOOP_WALK, LOOP_IDLE, LOOP_ATT, DIE, RISE = 14, 32, 16, 20, 30
CLIPS = [("walk", "", LOOP_WALK), ("idle", "_idle", LOOP_IDLE), ("att", "_att", LOOP_ATT), ("die", "_die", DIE),
         ("rise", "_rise", RISE)]
REVIEW_VIEW = {"target": (0, 0, 0.95), "ortho": 2.1, "res": (420, 480)}
GAUNT = {"cheek/l-cheek-volume-decr": 1.0, "cheek/r-cheek-volume-decr": 1.0, "cheek/l-cheek-inner-decr": 0.8,
         "cheek/r-cheek-inner-decr": 0.8, "cheek/l-cheek-bones-incr": 0.6, "cheek/r-cheek-bones-incr": 0.6,
         "eyes/l-eye-push1-in": 0.9, "eyes/r-eye-push1-in": 0.9, "eyes/l-eye-bag-incr": 0.6,
         "eyes/r-eye-bag-incr": 0.6, "expression/units/caucasian/mouth-open": 0.55,
         "expression/units/caucasian/eye-left-opened-up": 0.4, "expression/units/caucasian/eye-right-opened-up": 0.4}

SPECS = {
    "drowned": dict(
        macros=dict(gender=1.0, age=0.68, muscle=0.4, weight=0.2, targets=dict(GAUNT)),
        height=1.76, verts=3300, reach=0.33, lift=0.03, lean=13, seed=3,
        skin=("#50381f", "#2b2618", "#6a4e30"), eye="#e6ecd0",
        hair=("cortu_shaggy_green_hair", "#41200f"), cloth=("#675a3c", "#35331f"), breeches=("#3a3122", "#211f14"),
        hem=0.44, tear=0.5, weed=30, weed_colour=("#414e1f", "#222c13"), noose=True),
    "bog_walker": dict(
        macros=dict(gender=1.0, age=0.6, muscle=0.85, weight=0.62, targets=dict(GAUNT, **{"head/head-square": 0.6})),
        height=2.0, verts=3000, reach=0.33, lift=0.035, lean=20, seed=11,
        skin=("#4a3b28", "#2c2d1c", "#66523a"), eye="#ecec9c",
        hair=("cortu_shaggy_green_hair", "#2f3716"), cloth=("#4e4630", "#2e2e1e"), breeches=("#3a3324", "#22241a"),
        hem=0.7, tear=0.3, weed=64, weed_colour=("#434f20", "#222c13"), moss=("#434f1e", "#252d12", "#5a6428"), roots=True),
    "bog_ghost": dict(
        macros=dict(gender=0.0, age=0.5, muscle=0.35, weight=0.3, cupsize=0.45, firmness=0.5, targets=dict(GAUNT)),
        height=1.72, verts=3300, reach=0.3, lift=0.0, lean=10, seed=5,
        skin=("#a3b4b2", "#6f8587", "#c0ccc6"), eye="#eef6f0",
        hair=("long01", "#aebdb8"), cloth=("#b4c2bf", "#728a8e"), weed=10, weed_colour=("#6f8a74", "#4b645a"),
        ghost=True),
}


# ---------------------------------------------------------------- materials


def mottled(name, colours, scale=9.0, fine=70.0, rough=0.6):
    """`colours`: the main one, a dark one in large blotches, optionally a light one in fine specks."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Roughness"].default_value = rough
    at = nt.nodes.new("ShaderNodeTexCoord").outputs["Object"]

    def mask(size, lo, hi):
        n = nt.nodes.new("ShaderNodeTexNoise")
        n.inputs["Scale"].default_value = size
        n.inputs["Detail"].default_value = 5.0
        nt.links.new(at, n.inputs["Vector"])
        r = nt.nodes.new("ShaderNodeMapRange")
        r.inputs["From Min"].default_value, r.inputs["From Max"].default_value = lo, hi
        nt.links.new(n.outputs["Fac"], r.inputs["Value"])
        return r.outputs["Result"]

    def mix(a, colour, fac):
        x = nt.nodes.new("ShaderNodeMix")
        x.data_type = "RGBA"
        nt.links.new(fac, x.inputs["Factor"])
        if isinstance(a, tuple):
            x.inputs["A"].default_value = a
        else:
            nt.links.new(a, x.inputs["A"])
        x.inputs["B"].default_value = colour
        return x.outputs["Result"]
    out = mix(pd.hexc(colours[0]), pd.hexc(colours[1]), mask(scale, 0.45, 0.62))
    if len(colours) > 2:
        out = mix(out, pd.hexc(colours[2]), mask(fine, 0.55, 0.75))
    dark = tuple(c * 0.45 for c in pd.hexc(colours[1])[:3]) + (1.0,)
    out = mix(out, dark, mask(fine * 0.45, 0.6, 0.72))
    nt.links.new(out, bsdf.inputs["Base Color"])
    return m


# ---------------------------------------------------------------- parts


def rough_at(co, k, seed):
    """Noise at the point, about -1 to 1, `k` waves a metre."""
    return noise.noise(co * k + V((seed * 7.3, seed * 3.1, seed * 1.7)))


def rag(src, name, mat, keep, grow, seed, holes=0.3):
    """A garment of the body's helpers (paper_doll.cloth_region), full of holes, its edges left torn."""
    ob = doll_body.region(src, lambda i, co: keep(i, co) and rough_at(co, 9.0, seed) < holes, 0, name, grow=grow,
                          fill=False, smooth=1)
    ob.data.materials.append(mat)
    return ob


def torn(co, seed, depth):
    """How much higher a hem is torn at the point's side."""
    a = math.atan2(co.y, co.x)
    p = V((math.cos(a), math.sin(a), 0))
    return depth * (0.5 + 0.6 * noise.noise(p * 2.2 + V((seed, 0, 0))) + 0.7 * noise.noise(p * 7.0 + V((0, seed, 0))))


def rags(spec, src, objs):
    W = pd.W
    tights, skirt, arms, legs = W["tights"], W["skirt"], W["arms"], W["legs"]
    hands = [a + b for a, b in zip(W["handR"], W["handL"])]
    seed = spec["seed"]
    cloth = mottled("rag_cloth", spec["cloth"], 6.0, 90.0, 0.9)

    def neck_ok(co):
        a = pd.J["neck"]
        r = math.hypot(co.x - a.x, co.y - a.y)
        return r > 0.115 or co.z < 1.4 or co.z < 1.49 + 0.05 * min(0.0, (co.y - a.y) / max(r, 1e-6))

    def top(i, co):
        if tights[i] < 0.5 or legs[i] > 0.5 or hands[i] > 0.3 or not neck_ok(co):
            return False
        if spec.get("ghost"):  # long sleeves, torn at the wrists
            for side in "RL":
                if W["fore" + side][i] > 0.2:
                    return pd.forearm_t(i, co, side.lower()) < 0.55 + 0.4 * rough_at(co, 14.0, seed)
            return True
        if co.z > 1.3 + 1.1 * (co.x + 0.12) + 0.05 * rough_at(co, 20.0, seed):  # torn off its right shoulder
            return False
        if arms[i] > 0.5:  # one sleeve gone, the other torn above the elbow
            return co.x > 0 and W["foreL"][i] < 0.1 and rough_at(co, 12.0, seed) < 0.15
        return True
    if spec.get("ghost"):
        objs.append(rag(src, "tunic", cloth, top, 0.012, seed, 2.0))
        gown = doll_body.region(src, lambda i, co: skirt[i] > 0.5 and co.z > 0.26 + torn(co, seed, 0.16), 0,
                                "tunic_skirt", grow=0.02, fill=False, smooth=1)
        gown.data.materials.append(cloth)
        objs.append(gown)
        return
    objs.append(rag(src, "tunic", cloth, top, 0.012, seed))
    objs.append(rag(src, "tunic_skirt", cloth,
                    lambda i, co: skirt[i] > 0.5 and co.z > spec["hem"] + torn(co, seed, spec["tear"]), 0.016, seed + 1,
                    0.36))
    breeches = mottled("rag_breeches", spec["breeches"], 7.0, 90.0, 0.9)
    objs.append(rag(src, "breeches", breeches,
                    lambda i, co: tights[i] > 0.5 and arms[i] < 0.3
                    and (0.2 if co.x > 0 else 0.42) + 0.16 * abs(rough_at(co, 11.0, seed)) < co.z < 1.06, 0.007,
                    seed + 2, 0.34))


def moss(spec, src, objs):
    """Moss grown on whatever looks up: the skin's faces lifted by a noise, thickest on the shoulders and the head."""
    mat = mottled("moss", spec["moss"], 14.0, 120.0, 0.95)
    normals = [v.normal.copy() for v in src.data.vertices]
    seed = spec["seed"]
    W = pd.W

    def depth(i, co):
        up = normals[i].z * 0.55 + (0.35 if co.z > 1.3 else 0.0) + max(0.0, normals[i].y) * 0.4
        return up + 0.75 * rough_at(co, 6.0, seed) - (0.42 if co.z > 0.45 else 9.0)

    ob = doll_body.region(src, lambda i, co: (W["tights"][i] > 0.5 or (W["body"][i] > 0.5 and co.z > 1.62
                                                                       and normals[i].y > 0.1))
                          and depth(i, co) > 0 and W["handR"][i] + W["handL"][i] < 0.3, 0, "moss", fill=False, smooth=2)
    orig = ob.data.attributes["orig"].data
    for v in ob.data.vertices:
        i = orig[v.index].value
        d = depth(i, src.data.vertices[i].co)
        v.co += normals[i] * (0.012 + 0.04 * pd.smoothstep(0.0, 0.5, d) + 0.02 * rough_at(v.co, 24.0, seed))
    ob.data.materials.append(mat)
    m = ob.modifiers.new("decimate", "DECIMATE")
    m.ratio = min(1.0, 900 / max(1, len(ob.data.vertices)))
    pd.apply_mods(ob)
    ob.data.attributes.remove(ob.data.attributes["orig"])  # averaged by the collapse: the weights by the nearest vertex
    for p in ob.data.polygons:
        p.use_smooth = True
    objs.append(ob)


class Surface:
    """The body the strands hang on: its helpers' tights, the arms and the trunk apart."""

    def __init__(self, src):
        W = pd.W
        self.src = src
        verts = src.data.vertices
        self.arm = [a > 0.5 for a in W["arms"]]
        self.ids = [i for i, w in enumerate(W["tights"]) if w > 0.5]
        self.tree = {}
        for k in (False, True):
            ids = [i for i in self.ids if self.arm[i] == k]
            self.tree[k] = KDTree(len(ids))
            for i in ids:
                self.tree[k].insert(verts[i].co, i)
            self.tree[k].balance()
        polys = [tuple(p.vertices) for p in src.data.polygons if all(W["tights"][i] > 0.5 for i in p.vertices)]
        self.bvh = BVHTree.FromPolygons([v.co for v in verts], polys)

    def out(self, p, by):
        """The point pushed out to `by` over the body."""
        co, n, _, d = self.bvh.find_nearest(p)
        return p if co is None or ((p - co).dot(n) > by) else co + n * by


def strands(spec, src, name="weed"):
    """Weed hanging on it: ribbons of one row of quads each, down from a point of the body (on an arm along it),
    lying over the rags. Low-poly already: joined to the decimated model as they are."""
    surf = Surface(src)
    rng = random.Random(spec["seed"])
    verts = src.data.vertices
    W, J = pd.W, pd.J
    hands = [a + b for a, b in zip(W["handR"], W["handL"])]
    starts = [i for i in surf.ids if hands[i] < 0.2 and verts[i].co.z > 0.8
              and (surf.arm[i] or verts[i].co.z > 1.25 or 0.95 < verts[i].co.z < 1.08)]
    bm = bmesh.new()
    orig = bm.verts.layers.int.new("orig")
    used = []
    for _ in range(4000):
        if len(used) >= spec["weed"]:
            break
        i = rng.choice(starts)
        co = verts[i].co
        if any((co - u).length < 0.05 for u in used):
            continue
        used.append(co)
        arm = surf.arm[i]
        down = V((0, 0, -1))
        if arm:
            s = "r" if co.x < 0 else "l"
            along = (J[s + "_wr"] - J[s + "_sh"]).normalized()
            down = (along * 0.85 + down * 0.5).normalized()
        length = rng.uniform(0.18, 0.34) if arm else rng.uniform(0.3, 0.62)
        width = rng.uniform(0.009, 0.02)
        n = verts[i].normal
        side = down.cross(n)
        side = side.normalized() if side.length > 0.1 else V((1, 0, 0))
        steps = 5
        drift = rng.uniform(-0.25, 0.25)
        row = []
        p = co + n * 0.02
        for k in range(steps + 1):
            t = k / steps
            q = surf.out(p, 0.024 + 0.008 * math.sin(k * 2.1 + i))
            w = width * (1.0 - 0.75 * t) * (1.0 + 0.4 * math.sin(k * 1.9 + i * 0.7))
            _, near, _ = surf.tree[arm].find(q)
            pair = [bm.verts.new(q - side * w), bm.verts.new(q + side * w)]
            for v in pair:
                v[orig] = near
            row.append(pair)
            p = q + (down + side * (drift * math.sin(t * 4.0))).normalized() * (length / steps)
        for a, b in zip(row, row[1:]):
            bm.faces.new((a[0], a[1], b[1], b[0]))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mottled(name, spec["weed_colour"], 25.0, 160.0, 0.5))
    for p in me.polygons:
        p.use_smooth = True
    return ob


def tatters(spec, src, gown):
    """The ghost's hem: long pointed strips on from the gown's torn edge, down past the floor's height."""
    rng = random.Random(spec["seed"])
    verts = src.data.vertices
    bm = bmesh.new()
    bm.from_mesh(gown.data)
    orig = bm.verts.layers.int.get("orig")
    edge = [v for v in bm.verts if v.is_boundary and v.co.z < 0.6]
    edge.sort(key=lambda v: math.atan2(v.co.y, v.co.x))
    spans = [(edge[k].co.copy(), edge[(k + 3) % len(edge)].co.copy(), edge[k][orig]) for k in range(0, len(edge), 3)]
    bm.free()
    out = bmesh.new()
    layer = out.verts.layers.int.new("orig")
    for a, b, near in spans:
        if (a - b).length > 0.25:
            continue
        mid = (a + b) / 2
        away = V((mid.x, mid.y, 0)).normalized()
        end = rng.uniform(-0.12, 0.16)
        steps, row = 4, []
        for k in range(steps + 1):
            t = k / steps
            c = mid.lerp(V((mid.x, mid.y, end)) + away * 0.05 * math.sin(3 * t + near), t) + V((0, 0, 0.04 * (1 - t)))
            half = (b - a) / 2 * (1.35 * (1 - t) ** 0.7 + 0.04)
            pair = [out.verts.new(c - half), out.verts.new(c + half)]
            for v in pair:
                v[layer] = near
            row.append(pair)
        for p, q in zip(row, row[1:]):
            out.faces.new((p[0], p[1], q[1], q[0]))
    me = bpy.data.meshes.new("hem_tatters")
    out.to_mesh(me)
    out.free()
    ob = bpy.data.objects.new("hem_tatters", me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(gown.data.materials[0])
    for p in me.polygons:
        p.use_smooth = True
    assert verts
    return ob


def noose(spec, objs):
    """A rope round the neck, its end hanging on the chest (the bog's old dead were given to it)."""
    a = pd.J["neck"]
    p = pd.Parts()
    p.torus(V((a.x, a.y - 0.012, a.z + 0.02)), 0.075, 0.009, rot=Matrix.Rotation(0.3, 4, "X"), seg=20)
    rope = p.obj("noose", mottled("rope", ("#7a6440", "#40351f"), 60.0, 160.0, 0.9))
    objs.append(rope)
    return rope


def roots(spec, src):
    """Roots grown out of its back and shoulders: crooked tapering tubes, rigid on the spine."""
    rng = random.Random(spec["seed"] + 1)
    mat = mottled("root", ("#5a4630", "#2e2618"), 30.0, 120.0, 0.9)
    objs = []
    for x, z, lean in ((-0.13, 1.42, -0.5), (0.1, 1.46, 0.35), (0.02, 1.3, 0.05), (-0.2, 1.47, -0.9),
                       (0.17, 1.34, 0.8)):
        pts = [v.co for v in src.data.vertices if pd.W["tights"][v.index] > 0.5 and abs(v.co.x - x) < 0.04
               and abs(v.co.z - z) < 0.05]
        if not pts:
            continue
        y = max(p.y for p in pts) - 0.03
        p, d = V((x, y, z)), V((lean * 0.5, 0.75, 0.75)).normalized()
        length = rng.uniform(0.26, 0.42)
        bm = bmesh.new()
        rings = []
        for k in range(6):
            t = k / 5
            r = 0.017 * (1 - t) + 0.003
            u = d.orthogonal().normalized()
            w = d.cross(u)
            rings.append([bm.verts.new(p + (u * math.cos(a) + w * math.sin(a)) * r)
                          for a in (0, 1.2566, 2.5133, 3.7699, 5.0265)])
            d = (d + V((rng.uniform(-0.45, 0.45), rng.uniform(-0.3, 0.2), rng.uniform(-0.1, 0.55)))).normalized()
            p = p + d * (length / 5)
        for a, b in zip(rings, rings[1:]):
            for j in range(5):
                bm.faces.new((a[j], a[(j + 1) % 5], b[(j + 1) % 5], b[j]))
        me = bpy.data.meshes.new("root")
        bm.to_mesh(me)
        bm.free()
        ob = bpy.data.objects.new("root", me)
        bpy.context.scene.collection.objects.link(ob)
        me.materials.append(mat)
        for q in me.polygons:
            q.use_smooth = True
        objs.append(ob)
    return objs


def eyes(spec, head, objs):
    """Clouded eyeballs, no pupils: pale in the dark face."""
    p = pd.Parts()
    for c, r in pd.BODY.eyes(head.src):
        p.sphere(c, r * 0.97, seg=14)
    objs.append(p.obj("eye_part", pd.material("dead_eye", pd.hexc(spec["eye"]), rough=0.3)))


def parted(co, eyes_at):
    """Whether the hair's point hangs over the face (cut away: the dead eyes show)."""
    d = co - eyes_at
    return d.y < 0.02 and abs(d.x + 0.012) < 0.046 and d.z < 0.045


# ---------------------------------------------------------------- poses


REST = dict(root=(0, 0, 0), lean=0.0, yaw=0.0, roll=0.0,  # the pelvis: metres off its rest, degrees (lean forward > 0)
            spine=0.0, twist=0.0, bend=0.0,  # the spine over the pelvis: forward, about its axis, sideways
            nod=0.0, turn=0.0, tilt=0.0,  # the head
            fl=(0.0, 0.0, 0.0), fr=(0.0, 0.0, 0.0), pl=0.0, pr=0.0,  # the ankles off their stand, the feet's pitch
            al=(0.15, 0.0, -1.0), ar=(-0.15, 0.0, -1.0),  # the upper arms', the forearms' ways in the chest's frame
            bl=(0.1, -0.2, -1.0), br=(-0.1, -0.2, -1.0))


def pose_of(**kw):
    return dict(REST, **kw)


def mixed(a, b, t):
    out = {}
    for k, x in a.items():
        y = b[k]
        out[k] = tuple(p + (q - p) * t for p, q in zip(x, y)) if isinstance(x, tuple) else x + (y - x) * t
    return out


def blend(keys, t):
    """The pose at t of the keys [(t, pose)], eased from one to the next."""
    for (t0, a), (t1, b) in zip(keys, keys[1:]):
        if t <= t1:
            return mixed(a, b, pd.smoothstep(t0, t1, t))
    return keys[-1][1]


class Poser:
    """Puts a pose dict on the rig."""

    def __init__(self, rig):
        self.rig = rig
        self.gait = vg.Gait(rig)
        vg.reset(rig)
        for s in "LR":  # the fingers half closed, the same in every frame (gltf_export.fold_bones)
            doll_body.curl(rig, s, 0.42)
        self.fingers = {pb.name: pb.rotation_quaternion.copy() for pb in rig.pose.bones if "finger" in pb.name}

    def leg(self, s, ankle, foot, fwd):
        rig, g = self.rig, self.gait
        hip = rig.pose.bones["upperleg01." + s].head.copy()
        l1, l2 = g.thigh[s], g.shin[s]
        d = ankle - hip
        dist = max(abs(l1 - l2) + 0.02, min(d.length, (l1 + l2) * 0.9995))
        u = d.normalized()
        a = (l1 * l1 - l2 * l2 + dist * dist) / (2 * dist)
        h = math.sqrt(max(0.0, l1 * l1 - a * a))
        pole = fwd - u * fwd.dot(u)
        knee = hip + u * a + pole.normalized() * h
        end = hip + u * dist
        for b in ("upperleg01.", "upperleg02."):
            doll_body.aim(rig, b + s, knee - hip)
        for b in ("lowerleg01.", "lowerleg02."):
            doll_body.aim(rig, b + s, end - knee)
        doll_body.aim(rig, "foot." + s, vg.rot_x(foot) @ g.foot[s])

    def put(self, p):
        rig, g = self.rig, self.gait
        rad = math.radians
        vg.reset(rig)
        for name, q in self.fingers.items():
            rig.pose.bones[name].rotation_quaternion = q
        root = rig.pose.bones["root"]
        c = (g.hip["L"] + g.hip["R"]) / 2  # turned about the hips' middle
        turn = (Matrix.Rotation(rad(p["yaw"]), 4, "Z") @ Matrix.Rotation(rad(p["lean"]), 4, "X")
                @ Matrix.Rotation(rad(p["roll"]), 4, "Y"))
        root.matrix = Matrix.Translation(c + V(p["root"])) @ turn @ Matrix.Translation(-c) @ root.matrix
        doll_body._update()
        side, up = turn.to_3x3() @ V((1, 0, 0)), turn.to_3x3() @ V((0, 0, 1))
        front = turn.to_3x3() @ V((0, -1, 0))
        spine = Matrix.Identity(3)
        for b in ("spine04", "spine03", "spine02"):
            for axis, angle in ((side, p["spine"]), (up, p["twist"]), (front, p["bend"])):
                r = Matrix.Rotation(rad(angle / 3), 4, axis)
                doll_body.turn(rig, b, r)
                spine = r.to_3x3() @ spine
        chest = spine @ turn.to_3x3()
        for b, k in (("neck01", 0.5), ("head", 0.5)):
            for axis, angle in ((chest @ V((1, 0, 0)), p["nod"]), (chest @ V((0, 0, 1)), p["turn"]),
                                (chest @ V((0, -1, 0)), p["tilt"])):
                doll_body.turn(rig, b, Matrix.Rotation(rad(angle * k), 4, axis))
        for s, foot, pitch in (("L", "fl", "pl"), ("R", "fr", "pr")):
            self.leg(s, g.ankle_flat(s, 0.0) + V(p[foot]), rad(p[pitch]), front if abs(p["lean"]) > 45 else
                     (front + V((0, -0.6, 0))).normalized())
        for s, upper, fore in (("L", "al", "bl"), ("R", "ar", "br")):
            for b in ("clavicle.", ):
                assert rig.pose.bones[b + s]
            for b in ("upperarm01.", "upperarm02."):
                doll_body.aim(rig, b + s, chest @ V(p[upper]))
            for b in ("lowerarm01.", "lowerarm02.", "wrist."):
                doll_body.aim(rig, b + s, chest @ V(p[fore]))


STAND_DROP = -0.045  # the pelvis lower than at rest: the knees never lock


def stand(spec, w=0.0, breath=0.0):
    """The dead's stand: bent, the head hanging aside, the arms loose in front; `w` -1 to 1 the sway."""
    lean = spec["lean"]
    return pose_of(root=(0.02 * w, 0.02, STAND_DROP - 0.006 * abs(w)), lean=lean * 0.35, yaw=2 * w, spine=lean + 2 * breath,
                   bend=4 + 2.5 * w, twist=3 * w, nod=6 - lean + 5 * breath, tilt=14 + 4 * w, turn=9 * w,
                   fl=(0.03, -0.05, 0), fr=(-0.03, 0.06, 0),
                   al=(0.2, -0.32 - 0.03 * w, -1), ar=(-0.16, -0.18 + 0.03 * w, -1),
                   bl=(0.02, -0.62 - 0.05 * breath, -1), br=(-0.02, -0.4 + 0.05 * breath, -1))


def dead_walk(spec, poser, t):
    g, c = poser.gait, 2 * math.pi
    bob = 0.5 + 0.5 * math.cos(2 * c * t)
    p = stand(spec, math.cos(c * t))
    left = 0.8 + 0.2 * math.cos(c * (t - 0.2))
    p["root"] = (0.035 * math.cos(c * t), 0.0, -g.drop_low - 0.012 + (g.drop_low - 0.05) * bob * 0.7)
    p["yaw"] = -7 * math.cos(c * (t - 0.7))
    p["roll"] = 3 * math.cos(c * t)
    p["twist"] = -p["yaw"] * 1.2
    p["bend"] = 5 + 5 * math.cos(c * (t + 0.08))
    p["tilt"] = 16 + 7 * math.cos(c * (t - 0.12))
    for s, shift, foot, pitch in (("L", 0.3, "fl", "pl"), ("R", 0.8, "fr", "pr")):
        ankle, turn = g.foot_at(s, t + shift)
        p[foot] = tuple(ankle - g.ankle_flat(s, 0.0))
        p[pitch] = math.degrees(turn)
    p["al"] = (0.2, -0.5 * left, -1)
    p["bl"] = (0.0, -1.05 * left, -0.75)
    p["ar"] = (-0.18, -0.2 - 0.18 * math.cos(c * (t - 0.75)), -1)
    p["br"] = (-0.02, -0.45 - 0.2 * math.cos(c * (t - 0.8)), -1)
    return p


def dead_idle(spec, poser, t):
    return stand(spec, math.sin(2 * math.pi * t), math.sin(4 * math.pi * t))


def dead_att(spec, poser, t):
    base = stand(spec)
    base.update(fl=(0.03, -0.2, 0), fr=(-0.03, 0.17, 0), root=(0, 0.0, -0.075))
    up = dict(base, spine=-6.0, lean=-2.0, nod=-14.0, tilt=4.0, root=(0, 0.05, -0.065),
              al=(0.35, -0.75, 0.75), ar=(-0.35, -0.9, 0.55), bl=(-0.1, -0.7, 1.0), br=(0.05, -0.85, 0.8))
    down = dict(base, spine=spec["lean"] + 14.0, lean=12.0, nod=-22.0, tilt=8.0, root=(0, -0.09, -0.1),
                al=(0.1, -1.0, -0.35), ar=(-0.05, -1.0, -0.45), bl=(-0.25, -1.0, -0.5), br=(0.2, -1.0, -0.65))
    return blend([(0.0, base), (0.42, up), (0.62, down), (0.74, down), (1.0, base)], t)


def dead_die(spec, poser, t):
    base = stand(spec)
    hip = poser.gait.hip["L"].z - poser.gait.ankle["L"].z  # the pelvis over the ankles
    struck = dict(base, spine=-10.0, nod=-26.0, root=(0, 0.05, -0.08), al=(0.6, -0.5, -0.6), ar=(-0.6, -0.4, -0.6))
    shin = poser.gait.shin["L"]
    knees = pose_of(root=(0, -0.02, 0.0 - hip + poser.gait.thigh["L"] * 0.94 - 0.02), lean=6.0, spine=24.0, nod=24.0,
                    tilt=10.0, fl=(0.03, shin * 0.93, 0.0), fr=(-0.03, shin * 0.96, 0.0), pl=135.0, pr=135.0,
                    al=(0.3, -0.1, -1), ar=(-0.3, -0.1, -1), bl=(0.2, -0.4, -1), br=(-0.2, -0.4, -1))
    low = 0.165 - poser.gait.hip["L"].z
    legs = poser.gait.leg * 0.985
    flat = pose_of(root=(0, -0.42, low), lean=86.0, spine=4.0, nod=-8.0, turn=58.0,
                   fl=(0.06, -0.42 + legs, 0.04), fr=(-0.09, -0.42 + legs * 0.99, 0.04), pl=140.0, pr=140.0,
                   al=(0.75, -0.12, 0.55), ar=(-0.9, -0.1, -0.35), bl=(0.1, -0.12, 1.0), br=(-0.3, -0.12, -1.0))
    falling = mixed(knees, flat, 0.5)
    falling.update(root=(0, -0.2, (knees["root"][2] + low) / 2 + 0.07), al=(0.5, -0.8, 0.3), ar=(-0.6, -0.7, -0.2))
    return blend([(0.0, base), (0.16, struck), (0.44, knees), (0.52, knees), (0.72, falling), (0.88, flat),
                  (1.0, flat)], t)


def dead_rise(spec, poser, t):
    hz = poser.gait.hip["L"].z
    legs = poser.gait.leg * 0.985
    lying = pose_of(root=(0, 0.45, 0.075 - hz), lean=-89.0, spine=3.0, nod=6.0, turn=22.0, tilt=0.0,
                    fl=(0.05, 0.45 - legs, -0.035), fr=(-0.08, 0.45 - legs, -0.035), pl=-62.0, pr=-62.0,
                    al=(0.42, 0.02, -1), ar=(-0.5, 0.02, -1), bl=(0.25, -0.02, -1), br=(-0.15, -0.05, -1))
    reach = dict(lying, spine=12.0, nod=22.0, turn=6.0, al=(0.2, -1.0, 0.1), bl=(0.0, -1.0, 0.25),
                 root=(0, 0.45, 0.085 - hz))
    sitting = pose_of(root=(0, 0.4, 0.11 - hz), lean=-28.0, spine=44.0, nod=18.0, tilt=10.0,
                      fl=(0.06, -0.24, 0.0), fr=(-0.06, -0.3, 0.0), pl=-14.0, pr=-24.0,
                      al=(0.3, -0.8, -0.7), ar=(-0.45, 0.5, -0.8), bl=(0.0, -1.0, -0.4), br=(-0.25, 0.25, -1.0))
    crouch = pose_of(root=(0, 0.2, 0.4 - hz), lean=30.0, spine=42.0, nod=2.0, tilt=12.0,
                     fl=(0.04, -0.1, 0.0), fr=(-0.04, 0.05, 0.0), pl=0.0, pr=16.0,
                     al=(0.25, -0.75, -0.8), ar=(-0.25, -0.7, -0.8), bl=(0.1, -0.7, -0.8), br=(-0.1, -0.6, -0.9))
    half = mixed(crouch, stand(spec), 0.62)
    half.update(spine=46.0, pr=0.0)
    return blend([(0.0, lying), (0.24, reach), (0.5, sitting), (0.7, crouch), (0.86, half), (1.0, stand(spec))], t)


def ghost_float(spec, w=0.0, breath=0.0):
    """The ghost hangs: the feet trail under it, together, the arms a little open."""
    return pose_of(root=(0.03 * w, 0.0, 0.02 * breath), lean=3.0, yaw=4 * w, spine=5.0 + 2 * breath, bend=3 * w,
                   nod=9.0, tilt=11.0 + 4 * w, turn=6 * w, fl=(-0.02, 0.1, 0.05), fr=(0.02, 0.16, 0.06), pl=35.0, pr=35.0,
                   al=(0.42, -0.2, -1), ar=(-0.42, -0.24, -1),
                   bl=(0.3 + 0.05 * breath, -0.75, -0.8), br=(-0.3 - 0.05 * breath, -0.7, -0.85))


def ghost_walk(spec, poser, t):
    w, b = math.sin(2 * math.pi * t), math.cos(2 * math.pi * t)
    p = ghost_float(spec, 0.7 * w, b)
    p.update(lean=17.0, spine=8.0 + 2 * b, nod=-10.0, fl=(-0.02 + 0.02 * w, 0.34 + 0.05 * b, 0.12),
             fr=(0.02 + 0.02 * w, 0.4 - 0.05 * b, 0.14), pl=55.0, pr=55.0, al=(0.3, -0.65, -0.8), ar=(-0.3, -0.7, -0.75),
             bl=(0.05, -1.0, -0.15 + 0.1 * w), br=(-0.05, -1.0, -0.15 - 0.1 * w))
    return p


def ghost_idle(spec, poser, t):
    return ghost_float(spec, math.sin(2 * math.pi * t), math.sin(4 * math.pi * t))


def ghost_att(spec, poser, t):
    base = ghost_walk(spec, poser, 0.0)
    open_ = dict(base, lean=-8.0, spine=-12.0, nod=-20.0, tilt=0.0, al=(0.9, -0.5, 0.5), ar=(-0.9, -0.5, 0.5),
                 bl=(0.5, -0.7, 0.9), br=(-0.5, -0.7, 0.9), root=(0, 0.08, 0.05))
    grasp = dict(base, lean=28.0, spine=16.0, nod=-24.0, tilt=0.0, al=(0.15, -1.0, 0.05), ar=(-0.15, -1.0, 0.0),
                 bl=(-0.18, -1.0, 0.0), br=(0.18, -1.0, -0.05), root=(0, -0.16, 0.0))
    return blend([(0.0, base), (0.42, open_), (0.62, grasp), (0.76, grasp), (1.0, base)], t)


def ghost_die(spec, poser, t):
    base = ghost_float(spec)
    hz = poser.gait.hip["L"].z
    back = dict(base, lean=-14.0, spine=-18.0, nod=-34.0, tilt=0.0, al=(0.9, -0.2, 0.2), ar=(-0.9, -0.2, 0.2),
                bl=(0.8, -0.2, 0.6), br=(-0.8, -0.2, 0.6), root=(0, 0.05, 0.04))
    sink = pose_of(root=(0, 0.05, 0.36 - hz), lean=8.0, spine=34.0, nod=30.0, tilt=8.0, fl=(0.0, 0.34, 0.08),
                   fr=(0.0, 0.38, 0.08), pl=70.0, pr=70.0, al=(0.35, -0.4, -0.9), ar=(-0.35, -0.4, -0.9),
                   bl=(0.1, -0.7, -0.7), br=(-0.1, -0.7, -0.7))
    legs = poser.gait.leg * 0.97
    heap = pose_of(root=(0, -0.3, 0.1 - hz), lean=84.0, spine=6.0, nod=-4.0, turn=50.0, fl=(0.0, -0.3 + legs, 0.09),
                   fr=(-0.03, -0.32 + legs, 0.09), pl=75.0, pr=75.0, al=(0.8, -0.1, 0.4), ar=(-0.75, -0.1, 0.6),
                   bl=(0.35, -0.1, 0.9), br=(0.1, -0.1, 1.0))
    return blend([(0.0, base), (0.25, back), (0.6, sink), (0.92, heap), (1.0, heap)], t)


POSES = {"walk": dead_walk, "idle": dead_idle, "att": dead_att, "die": dead_die, "rise": dead_rise}
GHOST_POSES = {"walk": ghost_walk, "idle": ghost_idle, "att": ghost_att, "die": ghost_die}


def make_clips(spec, rig):
    poser = Poser(rig)
    rig.animation_data_create()
    out = []
    for name, suffix, frames in CLIPS:
        fn = (GHOST_POSES if spec.get("ghost") else POSES).get(name)
        if fn is None:
            continue
        action = bpy.data.actions.new(name)
        rig.animation_data.action = action
        loop = name not in ("die", "rise")
        for f in range(frames + 1 if loop else frames):
            poser.put(fn(spec, poser, (f % frames) / frames if loop else f / (frames - 1)))
            vg.key_all(rig, f)
        out.append((name, suffix, frames))
    return out


# ---------------------------------------------------------------- build


def build(bake=True, vid=None, export=False, samples=24, size=1024):
    vid = vid or os.environ.get("BOG", "drowned")
    spec = SPECS[vid]
    pd.setup_scene(samples)
    pd._MATS.clear()
    body = vg.WalkerBody(spec["macros"])
    vg.init_parts(body)
    rig = body.rig
    src = body.posed(body.ref_coords, "src")
    W, J = pd.W, pd.J
    head = pd.Head(src)
    ghost = spec.get("ghost")
    # the bare body; the ghost's below the gown's waist is left out: nothing under the hem
    skin = doll_body.region(src, lambda i, co: W["body"][i] > 0.5 and not (ghost and co.z < 1.05 and W["arms"][i] < 0.4),
                            0, "skin", fill=False)
    skin.data.materials.append(mottled("dead_skin", spec["skin"], 7.0, 60.0, 0.45))
    objs = [skin]
    eyes(spec, head, objs)
    body.last_rest = body.ref_coords
    rags(spec, src, objs)
    rigid, late = {}, []  # late: low-poly as built, joined after the decimate
    if spec.get("moss"):
        moss(spec, src, late)  # its lumps kept: decimated on its own
    if spec.get("noose"):
        rigid[noose(spec, objs)] = "neck01"
    if spec.get("roots"):
        for o in roots(spec, src):
            rigid[o] = "spine02"
            late.append(o)
    late.append(strands(spec, src))
    if ghost:
        late.append(tatters(spec, src, next(o for o in objs if o.name == "tunic_skirt")))
    asset, colour = spec["hair"]
    card = doll_hair.fitted(asset, body.last_rest, [v.co.copy() for v in src.data.vertices],
                            body.head_turn().to_3x3(), pd.hexc(colour)[:3], asset,
                            None if ghost else lambda co: parted(co, head.frame.translation))
    print("HAIR", asset, len(card.data.vertices))
    feet = [src.data.vertices[i].co for i, w in enumerate(W["body"]) if w > 0.5 and src.data.vertices[i].co.x > 0
            and src.data.vertices[i].co.z < 0.12]
    ankle = rig.data.bones["foot.L"].head_local
    vg.SHOE.update(sole=min(p.z for p in feet), back=max(p.y for p in feet) - ankle.y,
                   front=ankle.y - min(p.y for p in feet))
    vg.REACH, vg.LIFT, vg.FEET_IN = spec["reach"], spec["lift"], 0.78
    vg.STRIKE_PITCH, vg.OFF_PITCH = math.radians(-5), math.radians(24)
    bpy.data.objects.remove(src)
    vg.skin_to_rig(objs + late + [card], body, rigid)
    eyes_at = head.frame.translation
    for o in objs:
        g = o.vertex_groups.new(name="face_detail")
        ids = [v.index for v in o.data.vertices if (v.co - eyes_at).length < 0.12 and v.co.y < eyes_at.y + 0.04]
        g.add(ids, vg.FACE_KEEP, "REPLACE")
        hands = [v.index for v in o.data.vertices if o is skin and W["handR"][o.data.attributes["orig"].data[v.index].value]
                 + W["handL"][o.data.attributes["orig"].data[v.index].value] > 0.5]
        g.add(hands, 0.35, "REPLACE")
    high = vg.join_all(objs, "high")
    low = high.copy()
    low.data = high.data.copy()
    low.name = vid
    bpy.context.scene.collection.objects.link(low)
    vg.decimate(low, spec["verts"], "face_detail")
    copies = []
    for o in late:
        c = o.copy()
        c.data = o.data.copy()
        bpy.context.scene.collection.objects.link(c)
        copies.append(c)
    high = vg.join_all([high] + late, "high")
    low = vg.join_all([low] + copies, vid)
    body.ref.hide_viewport = True
    if bake:
        neck = J["neck"].z - 0.04
        common.uv_unwrap(low, [1 if v.co.z > neck else 0 for v in low.data.vertices],
                         boost={1: (head.frame.translation, 1.9)})
        vg.uv_into(low, 0.0, 0.0, 1.0, 1.0 - vg.CARD_STRIP)
        vg.uv_into(card, 0.0, 1.0 - vg.CARD_STRIP, vg.CARD_STRIP, vg.CARD_STRIP, low.data.uv_layers.active.name)
        if bake != "uv":
            tile = doll_hair.tile(card, int(size * vg.CARD_STRIP), vg.CARD_ALPHA)
            vg.bake(high, low, os.path.join(TEXTURES, vid + ".png"), size, samples, [tile])
    low = vg.join_all([low, card], vid)
    low.vertex_groups.remove(low.vertex_groups["face_detail"])
    print("MODEL %s: %d vertices, %d triangles" % (vid, len(low.data.vertices),
                                                    sum(len(p.vertices) - 2 for p in low.data.polygons)))
    high.hide_render = high.hide_viewport = True
    low.parent = rig
    low.modifiers.new("Armature", "ARMATURE").object = rig
    clips = make_clips(spec, rig)
    k = spec["height"] / vg.HEIGHT
    rig.rotation_euler = (0, 0, math.pi)
    rig.scale = (k, k, k)
    rig.animation_data.action = bpy.data.actions["walk"]
    doll_body._update()
    vg.report(low, rig, bpy.data.actions["walk"], vid, k, 2 * spec["reach"] / vg.STANCE)
    print("SPEED %s %.2f m/s at 12.5 frames a second" % (vid, 2 * spec["reach"] / vg.STANCE * k * 12.5 / LOOP_WALK))
    if export:
        common.export_glb(low, rig, vid, clips, CATEGORY, keep=vg.KEEP_BONES, alpha_cutoff=vg.CARD_ALPHA)
    return low, rig


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--id")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--export", action="store_true")
    ap.add_argument("--export-glb", action="store_true")
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--size", type=int, default=1024)
    args = ap.parse_args(argv)
    for vid in SPECS if args.all else [args.id]:
        build(bake="uv" if args.export_glb else True, vid=vid, export=args.export or args.export_glb,
              samples=args.samples, size=args.size)


if __name__ == "__main__":
    main()
