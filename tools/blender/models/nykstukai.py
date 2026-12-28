"""The nykštukai (plan nykstukai): the little people of the abandoned fort, a family of three on one skinned model. An
MPFB human (villager.py's rig, weights and bake) bent into a small broad build by `warped`: short legs, a wide trunk, a
big head; felt, leather, a long beard.

    CLI:  tools/render.sh -b --python tools/blender/models/nykstukai.py -- --export [--samples N] [--size PX]
          tools/render.sh -b --python tools/blender/models/nykstukai.py -- --export --only smith   (one texture; the UVs
              come out anew, so all three after any change to the mesh)
          NYK=fighter tools/render.sh -b --python tools/blender/render_sheet.py -- tools/blender/models/nykstukai.py OUT
              "walk@180:0,4,8" "att@120:0,5,8,11"   (review; no bake; yaw 180 is the front)

One mesh carries the gear of all three (GEAR), each set in its own rectangle of the UVs (RECTS). A tier's texture paints
its own set and leaves the others' rectangles clear: the .glb is alpha-tested (the beard's cards need that anyway), so
they are cut away in the picture and in the shadow. The tiers (TIERS):
  digger   media/textures/monsters/people/nykstukas.png: a pointed felt cap, a sack on the back, a pick.
  fighter  nykstukas_fighter.png: an iron cap with a nose guard, a fur on the shoulders, iron scales, an axe, a round
           shield.
  smith    nykstukas_smith.png: bald, a leather apron, a coil of copper wire, a hammer, a pan of embers on a stick,
           which he flings ("att_ranged").

Writes media/models/monsters/people/nykstukas.glb. Joints: villager.KEEP_BONES; the gear hangs rigid on the wrists, the
left forearm, the spine.

Blender space: as villager.py (built facing -Y at doll_body.HEIGHT, the rig turned and scaled at the end: exported it
faces +Y, `facing` 0, its feet on the floor at the origin). TALL is the height of the bare head, metres.

Clips (bog_dead.py's pose dicts and `blend`; the game plays 12.5 frames a second):
  walk  the reference: a waddle, the weapon carried upright.  run  a chase or a flight.  idle  the weight shifts.
  att   the right hand's weapon struck down from over the head.  die (once): on its back.
  att_ranged (once): the left arm swung from behind the hip; it lets go at villager.SHOT_LOOSE.
"""

import argparse
import math
import os
import random
import sys
from types import SimpleNamespace

import bmesh
import bpy
from mathutils import Matrix
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "blender"))
sys.path.insert(0, HERE)

import bog_dead as bd  # noqa: E402
import common  # noqa: E402
import doll_body  # noqa: E402
import doll_hair  # noqa: E402
import paper_doll as pd  # noqa: E402
import villager as vg  # noqa: E402
from bl_ext.blender_org.mpfb.services.humanservice import HumanService  # noqa: E402

CATEGORY = "monsters/people"
NAME = "nykstukas"
TEXTURES = os.path.join(REPO, "media", "textures", "monsters", "people")
TALL = 1.1
# The body's vertices by part (the rest as built): each collapsed on its own, so thin layers keep their distance.
PART_VERTS = {"skin": 1700, "tunic": 700, "tunic_skirt": 260, "hem": 130, "cuffs": 130, "trousers": 260,
              "shoes": 460, "boot_cuffs": 110}
CLIPS = [("walk", "", 12), ("run", "_run", 8), ("idle", "_idle", 32), ("att", "_att", 14), ("die", "_die", 20),
         ("att_ranged", "_att_ranged", vg.SHOT_FRAMES)]
REVIEW_VIEW = {"target": (0, 0, 0.62), "ortho": 1.6, "res": (440, 440)}

FACE = dict(skin="#d2bcaa", hair="#8d8a84", eye="#5a6a72", hair_style="none", brow=1.3, age=0.86)
MACROS = dict(gender=1.0, age=0.84, muscle=0.85, weight=0.72, lines=1.0, targets={
    "nose/nose-volume-incr": 0.9, "nose/nose-scale-horiz-incr": 0.8, "nose/nose-point-width-incr": 0.8,
    "head/head-round": 0.4, "cheek/l-cheek-bones-incr": 0.8, "cheek/r-cheek-bones-incr": 0.8,
    "eyebrows/eyebrows-trans-forward": 0.8,
    "arms/measure-upperarm-circ-incr": 0.8, "arms/l-lowerarm-muscle-incr": 1.0, "arms/r-lowerarm-muscle-incr": 1.0,
    "hands/l-hand-scale-incr": 0.8, "hands/r-hand-scale-incr": 0.8,
    "hands/l-hand-fingers-diameter-incr": 0.8, "hands/r-hand-fingers-diameter-incr": 0.8})
BEARD, HAIR = "elvs_scruffy_beard1", "short02"

# Colours per tier: cloth and leather (a main one, a dark one in blotches, light specks), beard, soot on the skin.
TIERS = {
    "digger": dict(texture=NAME, tunic=("#82704f", "#5a4931", "#9a8867"), trousers=("#5c5040", "#3c3428"),
                   boots=("#4a3524", "#2a1d13"), belt=("#33241a", "#1c130d"), beard="#8a8176", soot=0.15),
    "fighter": dict(texture=NAME + "_fighter", tunic=("#863528", "#5a2016", "#9a4c3b"), trousers=("#4a4b4e", "#303135"),
                    boots=("#3a2c22", "#211811"), belt=("#5a4128", "#33241a"), beard="#4b4542", soot=0.05,
                    chest=lambda: scales_material("scales")),
    "smith": dict(texture=NAME + "_smith", tunic=("#66727c", "#434d55", "#7f8b95"), trousers=("#3a3128", "#241e18"),
                  boots=("#2e2620", "#191410"), belt=("#33241a", "#1c130d"), beard="#a19d94", soot=0.28),
}
CARDS_V = 1.0 - vg.CARD_STRIP
# The UV rectangles (u, v, width, height): the body and each tier's gear; the beard's and the hair's tiles in the strip.
RECTS = {"body": (0.0, 0.0, 1.0, 0.495), "digger": (0.0, 0.505, 0.3075, 0.24), "fighter": (0.3175, 0.505, 0.365, 0.24),
         "smith": (0.6925, 0.505, 0.3075, 0.24)}
# What is cleared of a tier the texture is not for: its whole cell (from and to in u; in v from the body to the strip), on
# a grid of 1/32, so that no opaque sliver beside it blurs away in the mipmaps (tests/unit/mipmap_audit_test.cpp).
CELLS = {"digger": (0.0, 0.3125), "fighter": (0.3125, 0.6875), "smith": (0.6875, 1.0)}
CELLS_V = 0.5


# ---------------------------------------------------------------- the body


def ramp(a, b, x):
    return pd.smoothstep(a, b, x)


def warped(coords, eye, crotch):
    """A grown man's body (HEIGHT tall, its eyes' and crotch's heights) bent into a nykštukas': the legs shortened, the
    trunk broad, the head big on hardly any neck."""
    legs, wide, deep, big = 0.60, 1.34, 1.28, 1.40
    pivot = V((0, 0.0, eye - 0.15))
    drop = 0.055  # the neck shortened
    out = []
    for c in coords:
        head = ramp(eye - 0.21, eye - 0.13, c.z) if abs(c.x) < 0.16 else 0.0
        side = 1.0 if c.x >= 0 else -1.0
        ax = abs(c.x)
        x = side * (ax * wide if ax < 0.19 else 0.19 * wide + (ax - 0.19) * 1.02)
        z = c.z if c.z > crotch or ax > 0.36 else crotch - (crotch - c.z) * legs
        if ax > 0.36:  # the hands of the A pose hang beside the legs
            z = c.z
        trunk = V((x, c.y * deep, z))
        skull = V((c.x * big, c.y * big, pivot.z + (c.z - pivot.z) * big - drop))
        out.append(trunk.lerp(skull, head))
    return out


class SmallBody(vg.WalkerBody):
    """villager.WalkerBody, its mesh warped before the rig is fitted to it."""

    def __init__(self, macros):  # noqa: PLW0231
        h = HumanService.create_human(macro_detail_dict=doll_body.macro_dict(**macros))
        doll_body.load_targets(h, doll_body.face_targets(macros))
        coords = doll_body.coords_of(h)
        height, lo = doll_body.body_height(h, coords)
        k = vg.HEIGHT / height
        coords = [(c - V((0, 0, lo))) * k for c in coords]
        eyes = [i for i, w in enumerate(doll_body.weights_of(h, ("helper-r-eye", "helper-l-eye"), exact=True)) if w > 0.5]
        coords = warped(coords, sum(coords[i].z for i in eyes) / len(eyes), 0.86)
        h.shape_key_clear()
        for v, c in zip(h.data.vertices, coords):
            v.co = c
        height, lo = doll_body.body_height(h, coords)
        k = vg.HEIGHT / height
        h.data.transform(Matrix.Diagonal(V((k, k, k))).to_4x4() @ Matrix.Translation(V((0, 0, -lo))))
        h.data.update()
        self.ref = h
        h.name = "villager_body"
        self.ref_coords = doll_body.coords_of(h)
        self.rig = HumanService.add_builtin_rig(h, "default")
        for m in list(h.modifiers):
            if m.type == "MASK":
                h.modifiers.remove(m)
        h.hide_render = True
        self.eye_verts = [[i for i, w in enumerate(self.weights("helper-%s-eye" % s)) if w > 0.5] for s in "rl"]
        self.neck_pivot = self.rig.pose.bones["head"].head.copy()


# ---------------------------------------------------------------- materials


def scales_material(name):
    """Iron scales sewn in rows on leather."""
    return pd.material(name, pd.hexc("#66686b"), rough=0.5, noise=0.45, scale=26, bump=0.3,
                       brick=(pd.hexc("#2c2824"), 21.0, 0.75, 0.5), upright=True)


def sooty(mat, amount):
    """The material's colour darkened in patches by soot and earth."""
    nt = mat.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    link = bsdf.inputs["Base Color"].links[0]
    n = nt.nodes.new("ShaderNodeTexNoise")
    n.inputs["Scale"].default_value, n.inputs["Detail"].default_value = 11.0, 6.0
    r = nt.nodes.new("ShaderNodeMapRange")
    r.inputs["From Min"].default_value, r.inputs["From Max"].default_value = 0.42, 0.66
    r.inputs["To Min"].default_value, r.inputs["To Max"].default_value = 1.0, 1.0 - amount
    nt.links.new(n.outputs["Fac"], r.inputs["Value"])
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type, mix.blend_type = "RGBA", "MULTIPLY"
    mix.inputs["Factor"].default_value = 1.0
    nt.links.new(link.from_socket, mix.inputs["A"])
    nt.links.new(r.outputs["Result"], mix.inputs["B"])
    nt.links.new(mix.outputs["Result"], bsdf.inputs["Base Color"])
    return mat


def body_materials(tier, kind):
    """The tier's materials by the names of the body's slots."""
    t = kind.tiers[tier]
    face = dict(kind.face, hair=t["beard"])
    out = {"skin": sooty(pd.skin_material("skin_" + tier, face, 1.0), t["soot"])}
    for part in ("tunic", "trousers", "boots", "belt"):
        out[part] = bd.mottled("%s_%s" % (part, tier), t[part], 5.0, 110.0, 0.9)
    out["chest"] = t["chest"]() if "chest" in t else out["tunic"]
    out["trim"] = bd.mottled("trim_" + tier, (t["belt"][0], t["belt"][1]), 30.0, 120.0, 0.9)
    return out


def flat(name, colours, scale=14.0, fine=90.0):
    return bd.mottled(name, colours, scale, fine, 0.8)


# ---------------------------------------------------------------- the body's clothes


def wear(src, name, slot, keep, grow, smooth=2, fill=False):
    ob = doll_body.region(src, keep, 0, name, grow=grow, fill=fill, smooth=smooth)
    ob["slot"] = slot
    return ob


def hang(ob, waist, hem, wider=0.05):
    """A skirt hung wider towards its hem: room for the knees."""
    for v in ob.data.vertices:
        out = V((v.co.x, v.co.y, 0))
        v.co += out.normalized() * wider * pd.smoothstep(waist, hem, v.co.z)


def clothes(src, objs, over_knee=0.02, wider=0.05):
    """The tunic to `over_knee` metres over the knee and `wider` at its hem, its belt, trousers, boots: the belt's height."""
    W, J = pd.W, pd.J
    tights, skirt, arms, legs = W["tights"], W["skirt"], W["arms"], W["legs"]
    hands = [a + b for a, b in zip(W["handR"], W["handL"])]
    waist = (J["l_hip"].z + J["neck"].z) * 0.5 - 0.12
    hem = J["l_kn"].z + over_knee
    ankle = J["l_an"].z

    def sleeve(i, co, end):
        s = "r" if co.x < 0 else "l"
        return arms[i] < 0.5 or hands[i] < 0.3 and pd.forearm_t(i, co, s) < end

    def neck_ok(co):
        a = J["neck"]
        return math.hypot(co.x - a.x, co.y - a.y) > 0.13 or co.z < a.z + 0.03

    def top(i, co):
        return tights[i] > 0.5 and legs[i] < 0.5 and neck_ok(co) and sleeve(i, co, 0.72)
    tunic = wear(src, "tunic", "tunic", top, 0.02)
    orig = tunic.data.attributes["orig"].data
    tunic["chest"] = [p.index for p in tunic.data.polygons if max(arms[orig[i].value] for i in p.vertices) < 0.5]
    objs.append(tunic)
    skirt_ob = wear(src, "tunic_skirt", "tunic", lambda i, co: skirt[i] > 0.5 and co.z > hem, 0.03)
    hang(skirt_ob, waist, hem, wider)
    objs.append(skirt_ob)
    objs.append(wear(src, "hem", "trim", lambda i, co: skirt[i] > 0.5 and hem < co.z < hem + 0.06, 0.036))
    hang(objs[-1], waist, hem, wider)
    objs.append(wear(src, "cuffs", "trim", lambda i, co: tights[i] > 0.5 and arms[i] > 0.5 and sleeve(i, co, 0.74)
                     and pd.forearm_t(i, co, "r" if co.x < 0 else "l") > 0.5, 0.026))
    objs.append(wear(src, "trousers", "trousers", lambda i, co: tights[i] > 0.5 and arms[i] < 0.3
                     and ankle < co.z < waist, 0.01))
    shaft = ankle + 0.6 * (J["l_kn"].z - ankle)
    boots = wear(src, "shoes", "boots", lambda i, co: tights[i] > 0.5 and arms[i] < 0.3 and co.z < shaft, 0.026, fill=True)
    pd.remesh(boots, 0.007, 4)
    objs.append(boots)
    cuff = wear(src, "boot_cuffs", "belt", lambda i, co: tights[i] > 0.5 and arms[i] < 0.3
                and shaft - 0.05 < co.z < shaft + 0.02, 0.036)
    objs.append(cuff)
    pts = [v.co for v in src.data.vertices if (tights[v.index] > 0.5 or skirt[v.index] > 0.5) and arms[v.index] < 0.3
           and hands[v.index] < 0.3 and abs(v.co.z - waist) < 0.03]
    front, back = min(q.y for q in pts), max(q.y for q in pts)
    rx, ry, cy = max(abs(q.x) for q in pts) + 0.03, (back - front) / 2 + 0.03, (back + front) / 2
    p = pd.Parts()
    p.loft([(waist - 0.035, rx, ry, cy), (waist + 0.035, rx, ry, cy)], power=2.2)
    p.box((0, cy - ry - 0.008, waist), (0.09, 0.02, 0.085))
    belt = p.obj("sash", None, smooth=False)
    belt["slot"] = "belt"
    objs.append(belt)
    return waist


# ---------------------------------------------------------------- the gear


def mesh_object(name, verts, faces, mats, index=None):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], faces)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    for m in mats:
        me.materials.append(m)
    for k, p in enumerate(me.polygons):
        p.use_smooth = True
        if index:
            p.material_index = index[k]
    return ob


class Skull:
    """The head as a cap sees it: how far out it goes from its upright axis at a height and an angle."""

    def __init__(self, src, eye):
        pts = [v.co for v in src.data.vertices if pd.W["body"][v.index] > 0.5 and v.co.z > eye.z + 0.02]
        self.top = max(p.z for p in pts)
        self.cy = (min(p.y for p in pts) + max(p.y for p in pts)) / 2
        polys = [tuple(p.vertices) for p in src.data.polygons if all(pd.W["body"][i] > 0.5 for i in p.vertices)]
        self.bvh = BVHTree.FromPolygons([v.co for v in src.data.vertices], polys)

    def out(self, a, z):
        d = V((math.sin(a), -math.cos(a), 0))  # 0 the face's front
        hit = self.bvh.ray_cast(V((0, self.cy, z)) + d * 0.6, -d, 0.6)[0]
        return (hit - V((0, self.cy, z))).length if hit else 0.02


def cap(name, skull, brim, grow, mat, crown=0.03, n=22, rows=6, tip=None):
    """A cap on the skull from `brim`(angle) up to its top; `tip`: (rings, way) a cone on from there."""
    verts, faces = [], []
    for j in range(rows):
        t = j / (rows - 1) * 0.93
        for k in range(n):
            a = 2 * math.pi * k / n
            z0 = brim(a)
            z = z0 + (skull.top - z0) * math.sin(t * math.pi / 2)
            r = skull.out(a, z) + grow
            verts.append(V((math.sin(a) * r, skull.cy - math.cos(a) * r, z + crown * t)))
    ring = rows
    if tip:
        centre = sum(verts[-n:], V()) / n
        last = [v - centre for v in verts[-n:]]
        for at, size in tip:
            verts += [centre + V(at) + d * size for d in last]
            ring += 1
    for j in range(ring - 1):
        for k in range(n):
            faces.append((j * n + k, j * n + (k + 1) % n, (j + 1) * n + (k + 1) % n, (j + 1) * n + k))
    faces.append(tuple(range((ring - 1) * n, ring * n)))
    ob = mesh_object(name, verts, faces, [mat])
    pd.thicken(ob, 0.006)
    return ob


def rolled(name, skull, brim, grow, minor, mat, n=22):
    """A rolled edge along a cap's brim."""
    verts, faces = [], []
    for k in range(n):
        a = 2 * math.pi * k / n
        z = brim(a)
        r = skull.out(a, z) + grow
        d = V((math.sin(a), -math.cos(a), 0))
        for m in range(6):
            b = 2 * math.pi * m / 6
            verts.append(V((0, skull.cy, z)) + d * (r + minor * math.cos(b)) + V((0, 0, 1.6 * minor * math.sin(b))))
    for k in range(n):
        for m in range(6):
            q = (k + 1) % n
            faces.append((k * 6 + m, k * 6 + (m + 1) % 6, q * 6 + (m + 1) % 6, q * 6 + m))
    return mesh_object(name, verts, faces, [mat])


def haft(p, length, below, r=0.017):
    """A stick along Z, the fist at the origin, `below` metres of it under it."""
    p.limb((0, 0, -below), (0, 0, length - below), r, r * 0.9, seg=7, ends=False)


def bar(name, line, mat, n=4):
    """A forged bar along `line`: (x, z, half thickness in x-z across, half thickness in y)."""
    verts, faces = [], []
    for k, (x, z, w, t) in enumerate(line):
        a = line[max(0, k - 1)]
        b = line[min(len(line) - 1, k + 1)]
        d = V((b[0] - a[0], 0, b[1] - a[1])).normalized()
        across = V((-d.z, 0, d.x))
        c = V((x, 0, z))
        verts += [c + across * w, c + V((0, t, 0)), c - across * w, c - V((0, t, 0))]
    for k in range(len(line) - 1):
        for m in range(n):
            faces.append((k * n + m, k * n + (m + 1) % n, (k + 1) * n + (m + 1) % n, (k + 1) * n + m))
    faces += [tuple(range(n)), tuple(range(len(verts) - n, len(verts)))]
    ob = mesh_object(name, verts, faces, [mat])
    for q in ob.data.polygons:
        q.use_smooth = False
    return ob


# A tool's own frame: Z up its haft from the fist, X the way it strikes.


def pick(wood, iron):
    p = pd.Parts()
    haft(p, 0.88, 0.26)
    top = 0.57
    line = []
    for k in range(9):
        t = k / 4 - 1  # -1 to 1: the back spike, the front one
        thick = 0.034 * (1 - abs(t) ** 1.6) + 0.004
        line.append((t * (0.34 if t > 0 else 0.27), top + 0.02 - 0.13 * t * t, thick, thick * 0.9))
    q = pd.Parts()
    q.limb((0, 0, top - 0.05), (0, 0, top + 0.06), 0.033, 0.03, seg=7, ends=False)
    return [p.obj("pick_haft", wood), bar("pick_head", line, iron), q.obj("pick_eye", iron)]


def axe(wood, iron, edge):
    p = pd.Parts()
    haft(p, 0.78, 0.2)
    z = 0.5
    # The outline of a bearded blade (x, z), the edge its last points; a wedge in y.
    top = [(0.0, z + 0.045), (0.09, z + 0.05), (0.17, z + 0.09), (0.215, z + 0.12)]
    low = [(0.0, z - 0.035), (0.08, z - 0.04), (0.13, z - 0.11), (0.17, z - 0.17)]
    verts, faces, index = [], [], []
    for (x0, z0), (x1, z1), t in zip(top, low, (0.026, 0.018, 0.012, 0.001)):
        verts += [V((x0, t, z0)), V((x1, t, z1)), V((x1, -t, z1)), V((x0, -t, z0))]
    for k in range(3):
        for m in range(4):
            faces.append((k * 4 + m, k * 4 + (m + 1) % 4, k * 4 + 4 + (m + 1) % 4, k * 4 + 4 + m))
            index.append(1 if k == 2 else 0)
    faces.append((0, 1, 2, 3))
    index.append(0)
    blade = mesh_object("axe_blade", verts, faces, [iron, edge])
    for q in blade.data.polygons:
        q.use_smooth = False
        q.material_index = 1 if min(blade.data.vertices[i].co.x for i in q.vertices) > 0.12 else 0
    s = pd.Parts()
    s.box((-0.012, 0, z), (0.075, 0.058, 0.1))
    return [p.obj("axe_haft", wood), blade, s.obj("axe_socket", iron, smooth=False)]


def hammer(wood, iron):
    p = pd.Parts()
    haft(p, 0.66, 0.18)
    q = pd.Parts()
    q.box((0.03, 0, 0.45), (0.2, 0.1, 0.1))
    q.box((0.145, 0, 0.45), (0.05, 0.125, 0.125))
    q.box((-0.1, 0, 0.45), (0.09, 0.05, 0.085))
    return [p.obj("hammer_haft", wood), q.obj("hammer_head", iron, smooth=False)]


def ember_pan(wood, iron, embers):
    """An iron basket of embers on a stick."""
    p = pd.Parts()
    haft(p, 0.5, 0.16)
    q = pd.Parts()
    base, high, n = 0.34, 0.15, 7
    q.loft([(base - 0.03, 0.03, 0.03, 0), (base, 0.062, 0.062, 0), (base + 0.02, 0.075, 0.075, 0)], n=n, power=2.0)
    for k in range(n):
        a = 2 * math.pi * k / n
        c, s = math.cos(a), math.sin(a)
        q.limb((c * 0.07, s * 0.07, base), (c * 0.105, s * 0.105, base + high), 0.009, 0.009, seg=4, ends=False)
    q.torus((0, 0, base + high * 0.95), 0.1, 0.01, seg=12)
    e = pd.Parts()
    rng = random.Random(4)
    for k in range(9):
        a = k * 2.4
        r = 0.055 * math.sqrt(k / 9)
        e.ellipsoid((r * math.cos(a), r * math.sin(a), base + 0.06 + rng.uniform(0, 0.06) * (1 - r / 0.08)),
                    (0.036, 0.034, 0.03), rot=Matrix.Rotation(a, 4, "Z"), seg=6)
    return [p.obj("pan_stick", wood), q.obj("pan", iron, smooth=False), e.obj("embers", embers, smooth=False)]


def shield(wood, field, iron, r=0.3):
    """A round shield, its front along X: planks painted in four quarters, an iron rim and boss."""
    verts, faces, index = [], [], []
    n = 20
    rows = ((0.0, 0.036), (0.45 * r, 0.032), (r, 0.0))
    for rr, x in rows[1:]:
        verts += [V((x, rr * math.cos(2 * math.pi * k / n), rr * math.sin(2 * math.pi * k / n))) for k in range(n)]
    verts += [V((rows[0][1], 0, 0)), V((-0.016, 0, 0))]
    verts += [V((-0.016, r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n))) for k in range(n)]
    back = 2 * n + 2
    for k in range(n):
        q = (k + 1) % n
        painted = 1 if (k * 4 // n) % 2 else 2
        faces += [(k, q, n + q, n + k), (2 * n, q, k), (n + k, n + q, back + q, back + k), (2 * n + 1, back + k, back + q)]
        index += [painted, painted, 0, 0]
    me = bpy.data.meshes.new("shield")
    me.from_pydata([tuple(v) for v in verts], [], faces)
    board = bpy.data.objects.new("shield", me)
    bpy.context.scene.collection.objects.link(board)
    for m in (wood, field[0], field[1]):
        me.materials.append(m)
    for p, k in zip(me.polygons, index):
        p.material_index = k
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me)
    bm.free()
    q = pd.Parts()
    q.torus((0, 0, 0), r, 0.016, rot=Matrix.Rotation(math.pi / 2, 4, "Y"), seg=n)
    q.ellipsoid((0.035, 0, 0), (0.055, 0.075, 0.075), seg=10)
    return [board, q.obj("shield_iron", iron)]


def gear(src, skull, eye, waist, poser):
    """Every tier's gear, placed: {tier: [objects]}, {object: the bone it is rigid on}."""
    W, J = pd.W, pd.J
    tights, skirt, arms = W["tights"], W["skirt"], W["arms"]
    out, rigid = {"digger": [], "fighter": [], "smith": []}, {}
    wood = flat("haft_wood", ("#6b4a2c", "#3f2a18"), 30.0)
    iron = flat("iron", ("#6a6c70", "#3b3d42", "#8b8d90"), 22.0)
    dark_iron = flat("dark_iron", ("#4a4a4e", "#2a2a2e", "#66666a"), 22.0)
    edge = flat("edge", ("#b4b8bb", "#85898d"), 40.0)

    def give(tier, obs, bone=None):
        for o in obs if isinstance(obs, list) else [obs]:
            out[tier].append(o)
            if bone:
                rigid[o] = bone
    # --- on the head
    felt = flat("felt_cap", ("#8a8473", "#625d4e", "#a19a86"), 9.0)

    def brim(front, back):
        return lambda a: eye.z + front + (back - front) * pd.smoothstep(0.5, 1.6, min(a, 2 * math.pi - a))
    low = brim(0.075, -0.01)
    give("digger", cap("felt", skull, low, 0.024, felt, tip=(((0, 0.02, 0.06), 0.72), ((0, 0.07, 0.12), 0.46),
                                                              ((0, 0.14, 0.145), 0.26), ((0, 0.2, 0.12), 0.1))), "head")
    give("digger", rolled("felt_roll", skull, low, 0.032, 0.018, flat("felt_dark", ("#4b473c", "#33302a"), 9.0)), "head")
    level = brim(0.085, 0.015)
    give("fighter", cap("iron_cap", skull, level, 0.022, iron, crown=0.05, tip=(((0, 0, 0.03), 0.45), ((0, 0, 0.05), 0.12))),
         "head")
    give("fighter", rolled("iron_band", skull, level, 0.028, 0.014, dark_iron), "head")
    guard = pd.Parts()
    y = skull.cy - skull.out(0.0, eye.z + 0.085) - 0.03
    guard.box((0, y, eye.z + 0.04), (0.034, 0.016, 0.15), rot=Matrix.Rotation(math.radians(8), 4, "X"))
    give("fighter", guard.obj("nose_guard", dark_iron, smooth=False), "head")
    # --- on the body
    sack = pd.Parts()
    back = max(v.co.y for v in src.data.vertices if tights[v.index] > 0.5 and arms[v.index] < 0.3
               and abs(v.co.z - J["neck"].z + 0.25) < 0.05)
    z = J["neck"].z - 0.24
    sack.ellipsoid((0.0, back + 0.04, z), (0.21, 0.12, 0.23), seg=12)
    sack.ellipsoid((0.03, back + 0.05, z + 0.23), (0.07, 0.06, 0.06), seg=8)
    give("digger", sack.obj("sack", flat("sackcloth", ("#9a8763", "#6f5d3f", "#b09d78"), 8.0)), "spine02")
    rope = pd.Parts()
    rope.torus((0.03, back + 0.05, z + 0.185), 0.06, 0.014, seg=10)
    give("digger", rope.obj("sack_rope", flat("rope", ("#5a4630", "#3a2c1c"), 40.0)), "spine02")

    def lump(co):
        return 0.05 + 0.022 * bd.rough_at(co, 16.0, 3)
    mantle = doll_body.region(src, lambda i, co: tights[i] > 0.5 and co.z > J["neck"].z - 0.17
                              and abs(co.x) < abs(J["l_sh"].x) + 0.1, 0, "fur_mantle", fill=False, smooth=2)
    for v in mantle.data.vertices:
        v.co += v.normal * lump(v.co)
    mantle.data.materials.append(flat("mantle_fur", ("#4b3a2b", "#2a1f17", "#75604a"), 26.0, 160.0))
    give("fighter", mantle)
    # The apron: the tunic's front again, chest to shin, over it.
    normals = [v.normal.copy() for v in src.data.vertices]
    leather = flat("apron", ("#7a5030", "#4c301a", "#8f6540"), 6.0)
    knee = J["l_kn"].z
    bib = doll_body.region(src, lambda i, co: tights[i] > 0.5 and arms[i] < 0.3 and abs(co.x) < 0.17 and co.y < 0
                           and waist - 0.07 < co.z < J["neck"].z - 0.12 and normals[i].y < -0.2, 0, "apron_bib", grow=0.06,
                           fill=False, smooth=3)
    fall = doll_body.region(src, lambda i, co: skirt[i] > 0.5 and normals[i].y < -0.12 and knee - 0.08 < co.z < waist + 0.06,
                            0, "tunic_skirt_apron", grow=0.06, fill=False, smooth=3)
    hang(fall, waist, knee)
    for o in (bib, fall):
        o.data.materials.append(leather)
        give("smith", o)
    # A coil of copper wire over the left shoulder, down to the right hip.
    copper = flat("copper", ("#b0683a", "#743c1e", "#d18a56"), 60.0)
    surf = bd.Surface(src)
    coil = pd.Parts()
    a0, a1 = V((J["l_sh"].x * 0.62, 0, J["neck"].z)), V((-J["l_sh"].x * 0.75, 0, waist + 0.02))
    mid, half = (a0 + a1) / 2, (a0 - a1) / 2
    for turn in range(3):
        ring = []
        for k in range(16):
            b = 2 * math.pi * k / 16
            q = mid + half * math.cos(b) * 1.05 + V((0, 0.27 * math.sin(b), 0)) + V((0.02, 0, 0.03)) * (turn - 1)
            ring.append(surf.out(q, 0.075 + 0.006 * (turn % 2)))
        for p0, p1 in zip(ring, ring[1:] + ring[:1]):
            coil.limb(p0, p1, 0.014, 0.014, seg=4, ends=False)
    give("smith", coil.obj("wire_coil", copper), "spine02")
    # --- in the hands: placed in the carrying pose, taken back to the bones' rest
    poser.put(carry())
    tools = {"digger": pick(wood, iron), "fighter": axe(wood, iron, edge), "smith": hammer(wood, dark_iron)}
    for tier, obs in tools.items():
        for o in obs:
            o.data.transform(poser.grip("R"))
        vg.to_rest(poser.rig, "wrist.R", obs)
        give(tier, obs, "wrist.R")
    ember = pd.material("embers", pd.hexc("#ff7a1e"), rough=0.9, noise=0.75, scale=26)
    pan = ember_pan(wood, dark_iron, ember)
    for o in pan:
        o.data.transform(poser.grip("L"))
    vg.to_rest(poser.rig, "wrist.L", pan)
    give("smith", pan, "wrist.L")
    fore = poser.rig.pose.bones["lowerarm02.L"]
    ahead = V((0.42, -1.0, 0.06)).normalized()
    middle = fore.head.lerp(fore.tail, 0.75) + V((0.02, 0, -0.02))
    reach = max((poser.rig.pose.bones["finger%d-2.L" % f].head - middle).dot(ahead) for f in range(1, 6))
    turn = V((1, 0, 0)).rotation_difference(ahead).to_matrix().to_4x4()
    board = shield(wood, (flat("paint_dark", ("#2b2a2c", "#18181a", "#403c3a"), 12.0),
                          flat("paint_ochre", ("#b98a35", "#8a6322", "#cda45a"), 12.0)), dark_iron)
    for o in board:
        o.data.transform(Matrix.Translation(middle + ahead * (reach + 0.05)) @ turn)
    vg.to_rest(poser.rig, "lowerarm02.L", board)
    give("fighter", board, "lowerarm02.L")
    vg.reset(poser.rig)
    return out, rigid


# ---------------------------------------------------------------- poses


class Poser(bd.Poser):
    """bog_dead's, the fists closed, each forearm turned so that what the fist holds points along `wr`, `wl` (the
    chest's frame)."""

    def __init__(self, rig):
        super().__init__(rig)
        vg.reset(rig)
        for s in "LR":
            doll_body.curl(rig, s, 1.05)
        self.fingers = {pb.name: pb.rotation_quaternion.copy() for pb in rig.pose.bones if "finger" in pb.name}

    def up(self, s):
        """The way a stick in the fist points: from the little finger to the forefinger."""
        b = self.rig.pose.bones
        return (b["finger2-1." + s].head - b["finger5-1." + s].head).normalized()

    def grip(self, s):
        """The matrix from a tool's own frame (Z up its haft, X the way it strikes) into the fist, as posed."""
        b = self.rig.pose.bones
        z = self.up(s)
        fore = (b["wrist." + s].tail - b["wrist." + s].head).normalized()
        x = (fore - z * fore.dot(z)).normalized()
        m = Matrix((x, z.cross(x), z)).transposed().to_4x4()
        fist = sum((b["finger%d-%s.%s" % (f, j, s)].head for f in (2, 3, 4, 5) for j in ("1", "3")), V()) / 8
        return Matrix.Translation(fist) @ m

    def put(self, p):
        super().put(p)
        rig = self.rig
        chest = (rig.pose.bones["spine02"].matrix @ rig.data.bones["spine02"].matrix_local.inverted()).to_3x3()
        for s, key in (("L", "wl"), ("R", "wr")):
            pb = rig.pose.bones["lowerarm02." + s]
            axis = (pb.tail - pb.head).normalized()
            want, now = chest @ V(p[key]), self.up(s)
            want, now = want - axis * want.dot(axis), now - axis * now.dot(axis)
            if want.length > 1e-3 and now.length > 1e-3:
                doll_body.turn(rig, "lowerarm02." + s,
                               Matrix.Rotation(math.atan2(now.cross(want).dot(axis), now.dot(want)), 4, axis))


SINK = -0.03  # the pelvis under its height at rest: the knees never lock


def carry(w=0.0, breath=0.0):
    """Standing ready: the weapon upright before the right shoulder, the left forearm across; `w` -1 to 1 the sway."""
    return dict(bd.pose_of(root=(0.02 * w, 0.0, SINK - 0.006 * abs(w)), lean=3.0, spine=4.0 + 1.5 * breath, bend=2.0 * w,
                           nod=-4.0 - breath, turn=8.0 * w, fl=(0.02, -0.03, 0), fr=(-0.02, 0.03, 0),
                           al=(0.42, -0.2, -1), bl=(-0.35, -1.0, 0.12 + 0.03 * breath),
                           ar=(-0.42, -0.12, -1), br=(-0.12, -1.0, 0.18 + 0.03 * breath)),
                wl=(0.1, -0.15, 1.0), wr=(-0.12, -0.22, 1.0))


def step(poser, t, gait, sink, bounce, stance, base=None):
    """The legs of a round: feet, pelvis, hips' yaw and roll; the rest as `base` has it (carry)."""
    c = 2 * math.pi
    p = dict(base or carry())
    vg.STANCE = stance
    p["root"] = (0.035 * math.cos(c * t), 0.0, -gait.drop_low - sink + bounce * (0.5 + 0.5 * math.cos(2 * c * t)))
    p["yaw"] = -9 * math.cos(c * (t - 0.7))
    p["roll"] = 4.5 * math.cos(c * t)
    p["twist"] = -p["yaw"] * 1.1
    p["bend"] = -2.5 * math.cos(c * t)
    for s, shift, foot, pitch in (("L", stance / 2, "fl", "pl"), ("R", stance / 2 + 0.5, "fr", "pr")):
        ankle, turn = gait.foot_at(s, t + shift)
        p[foot] = tuple(ankle - gait.ankle_flat(s, 0.0))
        p[pitch] = math.degrees(turn)
    return p


def walk(poser, t):
    p = step(poser, t, poser.walk_gait, 0.0, 0.02, 0.6)
    swing = math.cos(2 * math.pi * (t - 0.2))
    p["al"], p["bl"] = (0.42, -0.2 - 0.1 * swing, -1), (-0.35, -1.0, 0.1 + 0.08 * swing)
    p["ar"], p["br"] = (-0.42, -0.1 + 0.1 * swing, -1), (-0.12, -1.0, 0.16 - 0.08 * swing)
    return p


def run(poser, t):
    p = step(poser, t, poser.run_gait, 0.01, 0.05, 0.42)
    swing = math.cos(2 * math.pi * (t - 0.2))
    p.update(lean=14.0, spine=6.0, nod=-16.0)
    p["al"], p["bl"] = (0.45, -0.15 - 0.3 * swing, -1), (-0.3, -1.0, 0.2 + 0.2 * swing)
    p["ar"], p["br"] = (-0.45, -0.05 + 0.3 * swing, -1), (-0.1, -1.0, 0.3 - 0.2 * swing)
    return p


def idle(poser, t):
    return carry(math.sin(2 * math.pi * t), math.sin(4 * math.pi * t))


def att(poser, t):
    base = carry()
    base.update(fl=(0.04, -0.12, 0), fr=(-0.04, 0.1, 0), root=(0, 0, SINK - 0.03))
    up = dict(base, lean=-6.0, spine=-10.0, twist=-16.0, nod=2.0, root=(0, 0.05, SINK - 0.02),
              ar=(-0.45, -0.35, 1.0), br=(0.05, 0.25, 1.0), wr=(0.0, 1.0, 0.35), al=(0.45, -0.6, -0.8), bl=(-0.2, -1.0, 0.1))
    down = dict(base, lean=10.0, spine=14.0, twist=14.0, nod=-22.0, root=(0, -0.08, SINK - 0.07),
                ar=(-0.12, -1.0, 0.25), br=(0.1, -1.0, 0.1), wr=(0.05, -1.0, 0.6), al=(0.5, 0.1, -1), bl=(-0.1, -1.0, 0.0))
    return bd.blend([(0.0, base), (0.4, up), (0.46, up), (0.6, down), (0.72, down), (1.0, base)], t)


def fling(poser, t):
    base = carry()
    base.update(fl=(0.03, 0.08, 0), fr=(-0.03, -0.1, 0), root=(0, 0, SINK - 0.02))
    back = dict(base, lean=-4.0, spine=-4.0, twist=32.0, nod=0.0, turn=-22.0, root=(0, 0.06, SINK - 0.03),
                al=(0.75, 0.75, -0.7), bl=(0.75, 0.3, 0.35), wl=(0.2, 0.3, 1.0))
    out = dict(base, lean=12.0, spine=10.0, twist=-26.0, nod=-10.0, turn=18.0, root=(0, -0.08, SINK - 0.05),
               al=(0.1, -1.0, 0.05), bl=(-0.1, -1.0, 0.25), wl=(0.0, -1.0, 0.35), ar=(-0.5, 0.35, -1))
    loose = vg.SHOT_LOOSE
    return bd.blend([(0.0, base), (loose - 0.24, back), (loose - 0.14, back), (loose + 0.03, out), (loose + 0.12, out),
                     (1.0, base)], t)


def die(poser, t):
    base = carry()
    g = poser.gait
    hz = g.hip["L"].z
    legs = g.leg * 0.985
    struck = dict(base, spine=-14.0, lean=-8.0, nod=-14.0, root=(0, 0.06, SINK - 0.05), al=(0.8, -0.5, -0.3),
                  ar=(-0.8, -0.4, -0.3), bl=(0.3, -1.0, 0.3), br=(-0.3, -1.0, 0.3))
    sit = dict(base, root=(0, 0.3, 0.2 - hz), lean=-30.0, spine=10.0, nod=6.0, fl=(0.08, -0.12, 0.0), fr=(-0.1, -0.18, 0.0),
               pl=-14.0, pr=-24.0, al=(0.8, 0.2, -0.6), ar=(-0.9, 0.2, -0.5), bl=(0.6, -0.6, -0.2), br=(-0.7, -0.6, 0.0))
    lying = dict(base, root=(0, 0.42, 0.26 - hz), lean=-86.0, spine=-2.0, nod=8.0, turn=24.0, tilt=6.0,
                 fl=(0.1, 0.42 - legs, -0.02), fr=(-0.14, 0.42 - legs * 0.97, -0.02), pl=-58.0, pr=-58.0,
                 al=(0.9, 0.12, -0.35), ar=(-0.95, 0.12, 0.1), bl=(0.8, 0.02, -0.6), br=(-0.75, 0.02, 0.6),
                 wl=(0.6, 0.0, 0.8), wr=(-0.7, 0.0, 0.7))
    return bd.blend([(0.0, base), (0.2, struck), (0.5, sit), (0.8, lying), (1.0, lying)], t)


POSES = {"walk": walk, "run": run, "idle": idle, "att": att, "die": die, "att_ranged": fling}


def make_clips(rig, poser, clips, poses):
    rig.animation_data_create()
    for name, _, frames in clips:
        action = bpy.data.actions.new(name)
        rig.animation_data.action = action
        loop = name not in ("die", "att_ranged")
        for f in range(frames + 1 if loop else frames):
            poser.put(poses[name](poser, (f % frames) / frames if loop else f / (frames - 1)))
            vg.key_all(rig, f)


# ---------------------------------------------------------------- build


def hang_beard(card, src, eye, longer=2.1):
    """The beard grown long and broad from the chin down, laid over the tunic: no strand of it inside the chest."""
    surf = bd.Surface(src)
    chin = eye.z - 0.14
    for v in card.data.vertices:
        d = chin - v.co.z
        if d > 0:
            v.co.x *= 1.0 + 0.9 * pd.smoothstep(0.0, 0.12, d) - 0.5 * pd.smoothstep(0.12, 0.3, d)
            v.co.z = chin - d * longer
        if v.co.z < eye.z - 0.16:
            v.co = surf.out(v.co, 0.05)


def cards_of(body, src, eye):
    posed = [v.co.copy() for v in src.data.vertices]
    turn = body.head_turn().to_3x3()

    def drop(co):  # the crown is bald (a cap sits on it), nothing hangs over the face
        d = co - eye
        return d.z > 0.0 or d.y < 0.075
    out = []
    for asset, cut in ((BEARD, None), (HAIR, drop)):
        out.append(doll_hair.fitted(asset, body.ref_coords, posed, turn, (0.5, 0.5, 0.5), asset, cut))
        print("CARDS", asset, len(out[-1].data.vertices))
    hang_beard(out[0], src, eye)
    return out


def tiles_for(cards, look, size):
    """The cards' tiles in the look's beard colour; those of its `bare` assets left clear (no such beard, no hair)."""
    colour = pd.hexc(look["beard"])[:3]
    out = []
    for c in cards:
        asset = doll_hair.find(c.name)
        mh = doll_hair.Mhclo()
        mh.load(asset)
        c.data.materials[0] = doll_hair.material("%s_%s" % (c.name, look["texture"]), mh.material, colour)
        out.append(doll_hair.tile(c, int(size * vg.CARD_STRIP), vg.CARD_ALPHA))
        if c.name in look.get("bare", ()):
            out[-1][..., 3] = 0.0
    return out


def lift_edges(a, halo=2):
    """The cards' alpha with a floor (still cut away) in the `halo` texels round each strand: the mipmaps keep the beard's
    coverage, the picture up close is the same."""
    import numpy as np

    near = a > vg.CARD_ALPHA
    for _ in range(halo):
        grown = near.copy()
        grown[1:] |= near[:-1]
        grown[:-1] |= near[1:]
        grown[:, 1:] |= near[:, :-1]
        grown[:, :-1] |= near[:, 1:]
        near = grown
    return np.where(near & (a <= vg.CARD_ALPHA), np.maximum(a, 0.2), a)


def clear_others(path, tier, size, cells, cells_v, halo):
    """The other tiers' cells of the texture made see-through; the cards' edges lifted for the mipmaps."""
    import numpy as np

    path = common.placed(path)
    img = bpy.data.images.load(path, check_existing=False)
    px = np.empty(size * size * 4, np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(size, size, 4)
    for name, (left, right) in cells.items():
        if name != tier:
            px[int(cells_v * size):int(CARDS_V * size), int(left * size):int(right * size), 3] = 0.0
    px[int(CARDS_V * size):, :, 3] = lift_edges(px[int(CARDS_V * size):, :, 3], halo)
    img.pixels.foreach_set(px.ravel())
    img.filepath_raw = path
    img.file_format = "PNG"
    img.save()


def copy_of(o):
    c = o.copy()
    c.data = o.data.copy()
    bpy.context.scene.collection.objects.link(c)
    return c


# What `build` makes a family of: the names, looks, builders and poses. outlaws.py has two of its own.
KIND = SimpleNamespace(
    name=NAME, tiers=TIERS, face=FACE, macros=MACROS, body=SmallBody, clothes=clothes, gear=gear, cards=cards_of,
    poser=Poser, clips=CLIPS, poses=POSES, part_verts=PART_VERTS, rects=RECTS, cells=CELLS, cells_v=CELLS_V, tall=TALL,
    feet_in=1.0, walk_reach=0.19, run_reach=0.25, keep_bones=vg.KEEP_BONES, lines=1.0, halo=2)


def build(bake=True, tier=None, export=False, samples=24, size=1024, only=None, kind=KIND):
    """bake False: the review of `tier` (NYK) alone, its gear, unbaked materials."""
    tier = tier or os.environ.get("NYK", next(iter(kind.tiers)))
    pd.setup_scene(samples)
    pd._MATS.clear()
    body = kind.body(kind.macros)
    vg.init_parts(body)
    rig = body.rig
    src = body.posed(body.ref_coords, "src")
    W, J = pd.W, pd.J
    head = pd.Head(src)
    eye = head.frame.translation.copy()
    hands = [a + b for a, b in zip(W["handR"], W["handL"])]
    print("JOINTS", {k: tuple(round(x, 3) for x in v) for k, v in J.items()}, "EYE", tuple(round(x, 3) for x in eye))

    def bare(i, co):
        if W["body"][i] < 0.5:
            return False
        return (hands[i] > 0.2 or co.z > J["neck"].z - 0.08 and W["arms"][i] < 0.3
                or W["arms"][i] > 0.5 and pd.forearm_t(i, co, "r" if co.x < 0 else "l") > 0.5)
    skin = doll_body.region(src, bare, 0, "skin", fill=False)
    pd.paint_skin(skin, head, dict(kind.face), doll_body.people_of(kind.macros), kind.lines)
    skin["slot"] = "skin"
    objs = [skin]
    waist = kind.clothes(src, objs)
    eyes = []
    pd.eye_objects(head, kind.face, eyes)
    body.last_rest = body.ref_coords
    marks = []
    pd.brow_objects(head, kind.face, marks, body.ref_coords)
    feet = [v.co for v in next(o for o in objs if o.name == "shoes").data.vertices if v.co.x > 0 and v.co.z < 0.12]
    ankle = rig.data.bones["foot.L"].head_local
    vg.SHOE.update(sole=min(p.z for p in feet), back=max(p.y for p in feet) - ankle.y, front=ankle.y - min(p.y for p in feet))
    vg.FEET_IN, vg.LIFT = kind.feet_in, 0.05
    poser = kind.poser(rig)
    vg.REACH = kind.walk_reach
    poser.walk_gait = vg.Gait(rig)
    vg.REACH = kind.run_reach
    poser.run_gait = vg.Gait(rig)
    skull = Skull(src, eye)
    kit, rigid = kind.gear(src, skull, eye, waist, poser)
    cards = kind.cards(body, src, eye)
    bpy.data.objects.remove(src)
    everything = [o for obs in kit.values() for o in obs]
    vg.skin_to_rig(objs + eyes + everything + cards, body, rigid)
    for o in everything:  # what the collapse of the body's helpers left too fine
        most = 260 if o.name.startswith(("fur", "tunic_skirt")) else 160
        if o not in rigid and len(o.data.vertices) > most:
            m = o.modifiers.new("decimate", "DECIMATE")
            m.ratio = most / len(o.data.vertices)
            pd.apply_mods(o)
    slots = {}
    for o in objs:  # the slots' names: the tiers' materials take their places
        name = o["slot"]
        slots.setdefault(name, bpy.data.materials.new("slot_" + name))
        o.data.materials.clear()
        o.data.materials.append(slots[name])
        if o.get("chest"):
            slots.setdefault("chest", bpy.data.materials.new("slot_chest"))
            o.data.materials.append(slots["chest"])
            for k in o["chest"]:
                o.data.polygons[k].material_index = 1
        g = o.vertex_groups.new(name="face_detail")
        near = [v.index for v in o.data.vertices if (v.co - eye).length < 0.17 and v.co.y < eye.y + 0.05 or v.co.z > eye.z]
        g.add(near, vg.FACE_KEEP, "REPLACE")
        if o is skin:
            fists = [v.index for v in o.data.vertices if v.co.z < J["neck"].z - 0.2]
            g.add(fists, 0.25, "REPLACE")
    parts = [copy_of(o) for o in objs + eyes]
    for o, c in zip(objs, parts):
        if o.name in kind.part_verts:
            vg.decimate(c, kind.part_verts[o.name], "face_detail" if o is skin else None)
    high = vg.join_all(objs + eyes, "high")
    low = vg.join_all(parts, kind.name)
    high = vg.join_all([high] + marks, "high")
    body.ref.hide_viewport = True
    looks = {t: body_materials(t, kind) for t in kind.tiers}
    names = [m.name for m in high.data.materials]

    def dress(ob, t):
        for k, name in enumerate(names):
            if name.startswith("slot_"):
                ob.data.materials[k] = looks[t][name[5:]]
    sets = {t: vg.join_all([copy_of(o) for o in obs], "gear_" + t) for t, obs in kit.items()}
    for t, o in sets.items():
        print("GEAR", t, len(o.data.vertices), "vertices", sum(len(p.vertices) - 2 for p in o.data.polygons), "triangles")
    if not bake:
        dress(low, tier)
        tiles_for(cards, kind.tiers[tier], 256)
        for c in [c for c in cards if c.name in kind.tiers[tier].get("bare", ())]:
            cards.remove(c)
            bpy.data.objects.remove(c)
        low = vg.join_all([low, sets[tier]] + cards, kind.name)
        for t, o in sets.items():
            if t != tier:
                bpy.data.objects.remove(o)
    else:
        neck = J["neck"].z
        common.uv_unwrap(low, [1 if v.co.z > neck else 0 for v in low.data.vertices], boost={1: (eye, 1.7)})
        layer = low.data.uv_layers.active.name
        vg.uv_into(low, *kind.rects["body"])
        for t, o in sets.items():
            for old in list(o.data.uv_layers):
                o.data.uv_layers.remove(old)
            common.uv_unwrap(o, [0] * len(o.data.vertices))
            u, v, w, h = kind.rects[t]  # a margin inside: nothing of the neighbours along its edge
            vg.uv_into(o, u + 0.007, v + 0.007, w - 0.014, h - 0.014, layer)
        for k, c in enumerate(cards):
            vg.uv_into(c, k * vg.CARD_STRIP, CARDS_V, vg.CARD_STRIP, vg.CARD_STRIP, layer)
        low = vg.join_all([low] + list(sets.values()), kind.name)
        for t in kind.tiers if bake is True else ():
            if only and t != only:
                continue
            worn = copy_of(high)
            dress(worn, t)
            worn = vg.join_all([worn] + [copy_of(o) for o in kit[t]], "high_" + t)
            path = os.path.join(TEXTURES, kind.tiers[t]["texture"] + ".png")
            vg.bake(worn, low, path, size, samples, tiles_for(cards, kind.tiers[t], size))
            clear_others(path, t, size, kind.cells, kind.cells_v, kind.halo)
            bpy.data.objects.remove(worn)
        low = vg.join_all([low] + cards, kind.name)
    for o in [high] + everything:
        bpy.data.objects.remove(o)
    low.vertex_groups.remove(low.vertex_groups["face_detail"])
    print("MODEL %s: %d vertices, %d triangles" % (kind.name, len(low.data.vertices),
                                                    sum(len(p.vertices) - 2 for p in low.data.polygons)))
    low.parent = rig
    low.modifiers.new("Armature", "ARMATURE").object = rig
    make_clips(rig, poser, kind.clips, kind.poses)
    k = kind.tall / vg.HEIGHT
    rig.rotation_euler = (0, 0, math.pi)
    rig.scale = (k, k, k)
    rig.animation_data.action = bpy.data.actions["walk"]
    doll_body._update()
    vg.WALK_FRAMES = kind.clips[0][2]
    vg.report(low, rig, bpy.data.actions["walk"], kind.name, k, 2 * poser.walk_gait.reach / 0.6)
    print("PACE walk %.2f run %.2f m/s at 12.5 frames a second" % (2 * poser.walk_gait.reach / 0.6 * k * 12.5 / kind.clips[0][2],
                                                                    2 * poser.run_gait.reach / 0.42 * k * 12.5 / kind.clips[1][2]))
    if export:
        common.export_glb(low, rig, kind.name, kind.clips, CATEGORY, keep=kind.keep_bones, alpha_cutoff=vg.CARD_ALPHA)
    return low, rig


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--export", action="store_true")
    ap.add_argument("--only", choices=TIERS)
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--size", type=int, default=1024)
    args = ap.parse_args(argv)
    build(export=args.export, samples=args.samples, size=args.size, only=args.only)


if __name__ == "__main__":
    main()
