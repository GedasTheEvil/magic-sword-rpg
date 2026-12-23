"""Farm animals (plan village-animals): the cow and the goat on one quadruped build, and the old giant bear
(plan promotion-quests), each its own skinned
media/models/monsters/animals/<name>.glb (plan skeletal-models) and texture media/textures/monsters/animals/<name>.png.

    CLI:  blender -b --python tools/blender/models/farm_animals.py -- [--export | --export-glb] [--only cow,goat]
          --export bakes the textures and writes the .glb files; --export-glb writes the .glb files alone.
    Review: ANIMAL=goat blender -b --python tools/blender/render_sheet.py -- tools/blender/models/farm_animals.py \\
          /tmp/goat "goat_walk@90:0,4,8" "goat_idle@60:0,20,40" "goat_die@90:0,12,23"

Blender space: Z up, real metres (the game scales the model to its row's size), the animal faces +Y (monsters.tsv
`facing` 0, as the rat), its right side +X, its hooves on the floor at z 0.
Rig: root, hips, chest, neck, head, a tail chain, and per leg upper, lower and foot. Every frame is posed from numbers:
the body, neck and head as rigid turns round their pivots, the legs by two-bone IK toward foot targets (planted on
the floor, or carried in body space), the tail an FK chain swaying. The pose is then lifted so its lowest body or leg
vertex touches the floor.
Clips (the engine plays about 14 frames a second; a loop's key N is key 0, frames 0..N-1 exported; the clip set
`animal`, model_info.h ANIMAL_CLIPS):
  walk  two cycles of a lateral-sequence walk (hind left, fore left, hind right, fore right), in place: a foot slides
        back STRIDE on the floor in its stance and swings forward lifted; the body bobs and rolls a little, the head
        nods with the steps. A cycle carries the body STRIDE metres in CYCLE frames.
  idle  the cow and the goat graze: look about, lower the head to the grass, crop and chew, raise it again; the bear breathes,
        swings its head and sniffs the wind. Starts and ends in the walk's frame 0 head.
  att   the bear alone (the clip set of a fighting monster): it rears on its hind legs, strikes down with its right
        forepaw, then its left, and comes down.
  die   once, the last frame held (the corpse): the legs buckle, it drops and rolls onto its side, the legs stiff.
The dogs, the donkey and the wolf are made from a ready-made set (animal_set.py, plan animal-models).
"""

import math
import os
import sys

import bpy
from mathutils import Matrix
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402

import importlib  # noqa: E402

importlib.reload(common)
from common import REPO, Builder, chain_weights, ellipsoid, smoothstep, tube  # noqa: E402

UP, FWD = V((0, 0, 1)), V((0, 1, 0))
MODELS_DIR = os.path.join(REPO, "media", "models", "monsters", "animals")
TEX_DIR = os.path.join(REPO, "media", "textures", "monsters", "animals")
REVIEW_VIEW = {"target": (0, 0, 0.7), "ortho": 3.0, "res": (560, 340)}

# The body's lines along it, rump (0) to chest (1): u, back line, belly line (half heights from the middle), half width.
PROFILE = [(0.0, 0.5, -0.3, 0.3), (0.05, 0.85, -0.65, 0.72), (0.15, 1.0, -0.86, 0.94), (0.3, 0.97, -0.98, 1.0), (0.5, 0.94, -1.08, 1.04),
           (0.7, 1.0, -1.0, 1.0), (0.85, 1.08, -0.92, 0.9), (0.95, 0.98, -0.62, 0.68), (1.0, 0.62, -0.25, 0.32)]

BEAR_PROFILE = [(0.0, 0.42, -0.35, 0.4), (0.05, 0.78, -0.7, 0.76), (0.15, 0.98, -0.88, 0.98), (0.3, 1.0, -1.0, 1.04), (0.5, 0.95, -1.08, 1.05),
                (0.7, 1.1, -1.02, 1.0), (0.82, 1.3, -0.95, 0.94), (0.92, 1.12, -0.75, 0.78), (1.0, 0.7, -0.4, 0.45)]


# Per animal: the body (rump y, chest y, middle height, half width, half height), the legs (hind and fore x, y and
# joint height; upper, lower and foot radii), the neck base and the head joint, the head's rest pitch, the tail (base,
# segments, length, root and tip radius, elevation at root and tip in degrees), the walk (stride metres, frames a
# cycle) and the texture size. Colours: coat back, side and belly, a patch colour (none: no patches), hoof,
# nose, horn, inner ear.
SPECS = {
    "cow": dict(
        body=(-0.95, 0.85, 1.0, 0.32, 0.36), hind=(0.2, -0.62, 0.95), fore=(0.2, 0.55, 0.92),
        legr=(0.13, 0.058, 0.066), neck0=(0, 0.66, 1.1), head0=(0, 1.12, 1.22), hpitch=-40, hscale=1.1, neckr=(0.17, 0.2, 0.13, 0.15),
        tail=((0, -0.97, 1.26), 10, 0.85, 0.035, 0.018, -55, -88), tuft=0.06, stride=0.7, cycle=16, tex=1024, verts=2600,
        walk_frames=32, idle_frames=64, die_frames=24, view={"target": (0, 0, 0.75), "ortho": 3.2},
        col=dict(back=(0.36, 0.13, 0.06), side=(0.46, 0.18, 0.08), belly=(0.62, 0.34, 0.2), patch=(0.86, 0.83, 0.78),
                 hoof=(0.08, 0.06, 0.05), nose=(0.62, 0.38, 0.36), horn=(0.82, 0.76, 0.62), ear=(0.6, 0.36, 0.3),
                 eye=(0.02, 0.015, 0.012), udder=(0.78, 0.52, 0.48), tuft=(0.12, 0.06, 0.03))),
    "goat": dict(
        body=(-0.42, 0.38, 0.56, 0.15, 0.17), hind=(0.085, -0.28, 0.53), fore=(0.085, 0.25, 0.51),
        legr=(0.07, 0.026, 0.03), neck0=(0, 0.28, 0.63), head0=(0, 0.5, 0.8), hpitch=-30, neckr=(0.075, 0.09, 0.055, 0.06),
        tail=((0, -0.43, 0.66), 4, 0.12, 0.028, 0.012, 50, 70), tuft=0.0, stride=0.42, cycle=12, tex=512, verts=2000,
        walk_frames=24, idle_frames=56, die_frames=24, view={"target": (0, 0, 0.45), "ortho": 1.7},
        col=dict(back=(0.72, 0.7, 0.66), side=(0.8, 0.78, 0.74), belly=(0.86, 0.84, 0.8), patch=None,
                 hoof=(0.14, 0.12, 0.1), nose=(0.36, 0.3, 0.28), horn=(0.42, 0.38, 0.32), ear=(0.7, 0.55, 0.5),
                 eye=(0.4, 0.28, 0.05), beard=(0.62, 0.6, 0.56))),
    "bear": dict(
        body=(-0.95, 0.72, 0.84, 0.4, 0.4), hind=(0.24, -0.66, 0.76), fore=(0.25, 0.46, 0.8),
        legr=(0.23, 0.115, 0.125), hoof=False, claws=True, neck0=(0, 0.58, 0.98), head0=(0, 0.98, 0.98), hpitch=-14, hscale=1.5,
        neckr=(0.29, 0.33, 0.2, 0.21), tail=((0, -0.96, 1.0), 3, 0.12, 0.05, 0.03, -40, -70), tuft=0.0, stride=0.9, cycle=20, tex=1024,
        verts=3000, walk_frames=40, idle_frames=64, att_frames=28, die_frames=28, graze=False, prof=BEAR_PROFILE, view={"target": (0, 0, 1.0), "ortho": 3.8},
        col=dict(back=(0.1, 0.056, 0.03), side=(0.125, 0.068, 0.036), belly=(0.06, 0.034, 0.02), patch=None, hoof=(0.07, 0.045, 0.03),
                 nose=(0.02, 0.016, 0.014), muzzle=(0.21, 0.135, 0.08), ear=(0.1, 0.06, 0.035), eye=(0.02, 0.012, 0.008),
                 claw=(0.3, 0.25, 0.18), shag=None)),
}


# ---------------------------------------------------------------- math helpers


def frame(origin, y, x_hint):
    """4x4 matrix: Y along y, X = x_hint made perpendicular, origin as translation."""
    y = V(y).normalized()
    x = (V(x_hint) - V(x_hint).dot(y) * y).normalized()
    m = Matrix((x, y, x.cross(y))).transposed().to_4x4()
    m.translation = origin
    return m


def solve_leg(hip, foot, a, b, bend):
    """Two-bone IK: knee position, the leg plane normal and the reached foot position."""
    d = foot - hip
    c = min(max(d.length, abs(a - b) + 1e-3), (a + b) * 0.999)
    d.normalize()
    e = (bend - bend.dot(d) * d).normalized()
    ca = (a * a + c * c - b * b) / (2 * a * c)
    knee = hip + a * (ca * d + math.sqrt(max(0.0, 1 - ca * ca)) * e)
    return knee, d.cross(e), hip + d * c


def rot_about(pivot, rot3):
    return Matrix.Translation(pivot) @ rot3.to_4x4() @ Matrix.Translation(-pivot)


def euler(pitch=0.0, roll=0.0, yaw=0.0):
    """Degrees. pitch: nose up (+), roll: right side down (+), yaw: turn left (+)."""
    return Matrix.Rotation(math.radians(yaw), 3, "Z") @ Matrix.Rotation(math.radians(roll), 3, "Y") @ Matrix.Rotation(math.radians(pitch), 3, "X")


class Skin:
    """numpy linear blend skinning of the vertices whose tag is not left out, for the floor contact."""

    def __init__(self, b, rest, leave_out):
        import numpy as np

        self.np = np
        keep = [i for i, t in enumerate(b.tags) if t not in leave_out]
        self.bones = sorted({n for i in keep for n in b.weights[i]})
        col = {n: j for j, n in enumerate(self.bones)}
        self.P = np.array([[*b.verts[i], 1.0] for i in keep])
        self.W = np.zeros((len(keep), len(self.bones)))
        for r, i in enumerate(keep):
            tot = sum(b.weights[i].values())
            for n, w in b.weights[i].items():
                self.W[r, col[n]] = w / tot
        self.inv = {n: rest[n].inverted() for n in self.bones}

    def lowest(self, mats):
        np = self.np
        z = np.zeros(len(self.P))
        for j, n in enumerate(self.bones):
            row = np.array((mats[n] @ self.inv[n])[2])
            z += self.W[:, j] * (self.P @ row)
        return float(z.min())


def key_bones(rig, mats):
    """Keys every bone's pose from its armature-space matrix."""
    for b in rig.data.bones:
        pose = mats[b.name]
        if b.parent:
            rel = b.parent.matrix_local.inverted() @ b.matrix_local
            basis = rel.inverted() @ mats[b.parent.name].inverted() @ pose
        else:
            basis = b.matrix_local.inverted() @ pose
        pb = rig.pose.bones[b.name]
        pb.matrix_basis = basis


def insert_keys(rig, frame_no):
    for pb in rig.pose.bones:
        pb.keyframe_insert("rotation_quaternion", frame=frame_no)
        pb.keyframe_insert("location", frame=frame_no)
        pb.keyframe_insert("scale", frame=frame_no)


def interpolate(keys, frame_no, rest):
    """The numbers at frame_no between key frames [(frame, {name: value})], each key over rest, eased."""
    full = [(f, dict(rest, **over)) for f, over in keys]
    for (f0, p0), (f1, p1) in zip(full, full[1:]):
        if f0 <= frame_no <= f1:
            t = smoothstep(f0, f1, frame_no)
            return {k: p0[k] + (p1[k] - p0[k]) * t for k in p0}
    return full[-1][1]


# ---------------------------------------------------------------- the organic skin


def mark_hard(b, fn):
    """Adds parts with fn(); their vertices stay as built (thin or sharp parts: ears, horns, hooves, eyes), the others
    are joined into one remeshed skin (organic)."""
    first = len(b.verts)
    fn()
    if not hasattr(b, "hard"):
        b.hard = set()
    b.hard.update(range(first, len(b.verts)))


def _apply(ob):
    bpy.context.view_layer.objects.active = ob
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    ob.select_set(True)
    for mod in list(ob.modifiers):
        bpy.ops.object.modifier_apply(modifier=mod.name)


def _copy_keeping(src, keep, name):
    """A copy of src with only the vertices whose index is in keep."""
    import bmesh

    ob = src.copy()
    ob.data = src.data.copy()
    ob.name = ob.data.name = name
    src.users_collection[0].objects.link(ob)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.index not in keep], context="VERTS")
    bm.to_mesh(ob.data)
    bm.free()
    return ob


def organic(high, hard, voxel, verts, name):
    """The low mesh the game draws, as (soft, rigid): the soft parts of high joined into one surface (voxel remesh),
    smoothed (volume kept) and decimated to about `verts`, its bone weights taken from high's nearest faces; the hard
    parts as built (rigid, None without any). finish() unwraps, bakes and joins them."""
    n = len(high.data.vertices)
    soft_src = _copy_keeping(high, set(range(n)) - hard, name + "_soft_src")
    soft = _copy_keeping(high, set(range(n)) - hard, name)
    soft.vertex_groups.clear()
    r = soft.modifiers.new("remesh", "REMESH")
    r.mode, r.voxel_size, r.use_smooth_shade = "VOXEL", voxel, True
    sm = soft.modifiers.new("smooth", "LAPLACIANSMOOTH")
    sm.iterations, sm.lambda_factor, sm.use_volume_preserve = 10, 0.8, True
    _apply(soft)
    d = soft.modifiers.new("decimate", "DECIMATE")
    d.decimate_type, d.use_collapse_triangulate = "COLLAPSE", True
    d.ratio = min(1.0, verts / max(1, len(soft.data.vertices)))
    _apply(soft)
    for g in soft_src.vertex_groups:
        soft.vertex_groups.new(name=g.name)
    t = soft.modifiers.new("weights", "DATA_TRANSFER")
    t.object, t.use_vert_data, t.data_types_verts = soft_src, True, {"VGROUP_WEIGHTS"}
    t.vert_mapping, t.layers_vgroup_select_src, t.layers_vgroup_select_dst = "POLYINTERP_NEAREST", "ALL", "NAME"
    _apply(soft)
    # Each face takes the material of the nearest source face: baked on the low mesh's own smooth normals (the coat's
    # shading follows them), not cast from the crossing source parts.
    from mathutils.bvhtree import BVHTree

    tree = BVHTree.FromObject(soft_src, bpy.context.evaluated_depsgraph_get())
    soft.data.materials.clear()
    for m in soft_src.data.materials:
        soft.data.materials.append(m)
    src_mats = [p.material_index for p in soft_src.data.polygons]
    soft.data.polygons.foreach_set("material_index", [src_mats[tree.find_nearest(p.center)[2]] for p in soft.data.polygons])
    for uv in list(soft.data.uv_layers):
        soft.data.uv_layers.remove(uv)
    soft.data.shade_smooth()
    bpy.data.objects.remove(soft_src)
    rigid = _copy_keeping(high, hard, name + "_hard") if hard else None
    if rigid:
        for uv in list(rigid.data.uv_layers):
            if uv.name != "pattern":
                rigid.data.uv_layers.remove(uv)
    high.hide_render = high.hide_viewport = True
    return soft, rigid


def finish(soft, rigid, path, size, reach, bake=True, preview=None):
    """One UV map over both parts (smart project), the texture baked (bake_from) or a preview material, the parts
    joined into soft, at most 4 weights a vertex."""
    objs = [soft] + ([rigid] if rigid else [])
    for o in objs:
        uv = o.data.uv_layers.new(name="UVMap")
        o.data.uv_layers.active = uv
        uv.active_render = True
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = soft
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.004, area_weight=0.0, scale_to_bounds=True)
    bpy.ops.object.mode_set(mode="OBJECT")
    if bake:
        bake_from(soft, rigid, path, size, reach)
    if rigid:
        for o in bpy.context.view_layer.objects:
            o.select_set(False)
        rigid.select_set(True)
        soft.select_set(True)
        bpy.context.view_layer.objects.active = soft
        bpy.ops.object.join()
    for uv in list(soft.data.uv_layers):
        if uv.name != "UVMap":
            soft.data.uv_layers.remove(uv)
    bpy.context.view_layer.objects.active = soft
    bpy.ops.object.vertex_group_limit_total(limit=4)
    bpy.ops.object.vertex_group_normalize_all(lock_active=False)
    return soft


def bake_from(soft, rigid, path, size, reach):
    """Their materials' albedo times AO into one RGB PNG on the shared UVs (reach: the occlusion's distance); both get
    the baked material."""
    import numpy as np

    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device, scene.cycles.samples = "CPU", 48
    if scene.world is None:
        scene.world = bpy.data.worlds.new("World")
    scene.world.light_settings.distance = reach * 6
    objs = [soft] + ([rigid] if rigid else [])
    images = {}
    for kind in ("DIFFUSE", "AO"):
        img = bpy.data.images.new("bake_" + kind, size, size, alpha=False)
        mats = {m for o in objs for m in o.data.materials}
        for m in mats:
            node = m.node_tree.nodes.get("bake_target") or m.node_tree.nodes.new("ShaderNodeTexImage")
            node.name, node.image = "bake_target", img
            m.node_tree.nodes.active = node
        kw = {"pass_filter": {"COLOR"}} if kind == "DIFFUSE" else {}
        for k, o in enumerate(objs):
            for x in bpy.context.view_layer.objects:
                x.select_set(False)
            o.select_set(True)
            bpy.context.view_layer.objects.active = o
            bpy.ops.object.bake(type=kind, margin=8, use_clear=k == 0, **kw)
        images[kind] = np.array(img.pixels[:]).reshape(-1, 4)
        for m in mats:
            m.node_tree.nodes.remove(m.node_tree.nodes["bake_target"])
        bpy.data.images.remove(img)
    out = images["DIFFUSE"].copy()
    out[:, :3] = out[:, :3] * (0.5 + 0.5 * images["AO"][:, :1])
    tex = common.save_texture(soft.name + "_tex", out, size, path)
    baked = bpy.data.materials.new(soft.name + "_baked")
    nt = baked.node_tree
    node = nt.nodes.new("ShaderNodeTexImage")
    node.image = tex
    nt.links.new(node.outputs["Color"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    for o in objs:
        o.data.materials.clear()
        o.data.materials.append(baked)
    return tex


# ---------------------------------------------------------------- materials


def coat_material(name, col):
    """Dark back fading to a pale belly (rest-pose normal z), hair streaks along Y, mottling; patches of the patch
    colour where a coarse noise is high (the cow)."""
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    nt = mat.node_tree
    for node in list(nt.nodes):
        if node.type not in ("OUTPUT_MATERIAL", "BSDF_PRINCIPLED"):
            nt.nodes.remove(node)
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Roughness"].default_value = 0.85
    new, link = nt.nodes.new, nt.links.new
    geo = new("ShaderNodeNewGeometry")
    sep = new("ShaderNodeSeparateXYZ")
    link(geo.outputs["Normal"], sep.inputs[0])
    remap = new("ShaderNodeMath")
    remap.operation = "MULTIPLY_ADD"
    remap.inputs[1].default_value = 0.5
    remap.inputs[2].default_value = 0.5
    link(sep.outputs["Z"], remap.inputs[0])
    tone = new("ShaderNodeValToRGB")
    els = tone.color_ramp.elements
    els[0].position, els[0].color = 0.25, (*col["belly"], 1)
    els[1].position, els[1].color = 0.9, (*col["back"], 1)
    els.new(0.55).color = (*col["side"], 1)
    link(remap.outputs[0], tone.inputs["Fac"])
    coord = new("ShaderNodeTexCoord")

    def noise(scale, detail, lo, hi, stretch=(1, 1, 1), rough=0.5):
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

    out = tone.outputs["Color"]
    if col.get("patch"):
        mask = noise(1.4, 2.0, (0.52, 0.0), (0.56, 1.0))
        mix = new("ShaderNodeMix")
        mix.data_type = "RGBA"
        link(mask.outputs["Color"], next(s for s in mix.inputs if s.identifier == "Factor_Float"))
        link(out, next(s for s in mix.inputs if s.identifier == "A_Color"))
        next(s for s in mix.inputs if s.identifier == "B_Color").default_value = (*col["patch"], 1)
        out = next(s for s in mix.outputs if s.identifier == "Result_Color")
    if "shag" in col:  # a bear's long fur: coarse streaks and a grizzled tip here and there
        furs = (noise(5.0, 8.0, (0.32, 0.35), (0.68, 1.75), stretch=(14, 3.0, 9), rough=0.8), noise(2.5, 4.0, (0.35, 0.7), (0.7, 1.35)))
    else:
        furs = ()
    for f in furs or (noise(4.0, 6.0, (0.3, 0.75), (0.7, 1.2), stretch=(12, 2.5, 12), rough=0.7), noise(6.0, 3.0, (0.35, 0.85), (0.65, 1.1))):
        m = new("ShaderNodeVectorMath")
        m.operation = "MULTIPLY"
        link(out, m.inputs[0])
        link(f.outputs["Color"], m.inputs[1])
        out = m.outputs[0]
    link(out, bsdf.inputs["Base Color"])
    return mat


def materials(name, col):
    M = {k: common.make_material(name + "_" + k, ("solid", k), col) for k in col if col[k] is not None and k not in ("back", "side", "belly", "patch")}
    M["coat"] = coat_material(name + "_coat", col)
    return M


# ---------------------------------------------------------------- the animal


def flank(th, a):
    """The body's cross-section: the flanks a little flat, the spine a ridge."""
    return 1.0 - 0.05 * math.cos(2 * th) + 0.03 * max(0.0, math.sin(th)) ** 8


class Animal:
    def __init__(self, name):
        self.name = name
        s = SPECS[name]
        self.s = s
        y0, y1, zm, rx, rz = s["body"]
        self.y0, self.y1, self.zm, self.rx, self.rz = y0, y1, zm, rx, rz
        ln = y1 - y0
        self.hips = V((0, y0 + 0.28 * ln, zm))
        self.chest = V((0, y0 + 0.72 * ln, zm))
        self.neck0, self.head0 = V(s["neck0"]), V(s["head0"])
        self.head_rest = Matrix.Translation(self.head0) @ euler(s["hpitch"]).to_4x4() @ Matrix.Scale(s.get("hscale", 1.0), 4)
        self.legs = []
        for front, (lx, ly, lz) in ((False, s["hind"]), (True, s["fore"])):
            for sd in (1, -1):
                foot_z = s["legr"][2] * 0.9
                d = lz - foot_z
                n = ("F" if front else "H") + (".R" if sd > 0 else ".L")
                # Lateral sequence: hind left, fore left, hind right, fore right.
                phase = {"H.L": 0.0, "F.L": 0.25, "H.R": 0.5, "F.R": 0.75}[n]
                # Three segments: the thigh or upper arm, the shin or forearm, the cannon (standing upright); the
                # hind stifle juts forward and its hock back, the fore elbow back.
                c = (0.34 if front else 0.36) * d
                foot = V((lx * sd, ly + (0.02 if front else -0.03) * ln, foot_z))
                self.legs.append(dict(name=n, s=sd, front=front, hip=V((lx * sd, ly, lz)), foot=foot, c=c, ankle=foot + V((0, 0, c)),
                                      a=(0.35 if front else 0.4) * d, b=(0.35 if front else 0.4) * d, bend=V((0, -1, 0)) if front else V((0, 1, 0)), phase=phase))
        tb, nt, tl, _, _, _, _ = s["tail"]
        self.tail_base, self.nt, self.tail_len = V(tb), nt, tl

    # ------------------------------------------------ geometry

    def rest_leg(self, leg):
        """The rest knee, the leg plane's normal and the ankle (hock or fore knee)."""
        return solve_leg(leg["hip"], leg["ankle"], leg["a"], leg["b"], leg["bend"])

    def build_body(self, b, M):
        """One loft from the rump to the chest, blended over the hips and chest bones."""
        y0, y1, zm, rx, rz = self.y0, self.y1, self.zm, self.rx, self.rz
        ln = y1 - y0
        # Along the body from the rump (0) to the chest (1): the back line and the belly line (in half heights from the
        # middle) and the half width.
        prof = PROFILE
        keys = [((0, y0 + u * ln, zm + (top + bot) / 2 * rz), wx * rx, (top - bot) / 2 * rz) for u, top, bot, wx in prof]
        w = chain_weights([V((0, y0 - 0.1, zm)), self.chest, self.neck0], ["hips", "chest"], blend=0.15 * ln)
        b.add(tube(keys, sub=4, n=28, ref=UP, shape=flank, bulge=(0.02 * ln, 0.02 * ln)), M["coat"], w)

    def build_neck(self, b, M):
        r0x, r0z, r1x, r1z = self.s["neckr"]
        n0, h0 = self.neck0, self.head0
        start = n0 + (n0 - h0).normalized() * 0.15 * (h0 - n0).length
        keys = [(start, r0x, r0z), (n0, r0x, r0z), (n0.lerp(h0, 0.5), (r0x + r1x) / 2, (r0z + r1z) / 2), (h0, r1x, r1z)]
        end = self.head_rest @ V((0, 0.05, 0))
        w = chain_weights([start, n0, h0, end], ["chest", "neck", "head"], blend=0.06 * (h0 - n0).length + 0.02)
        b.add(tube(keys, sub=3, n=16, ref=UP), M["coat"], w, tag="neck")

    def head_part(self, b, geo, mat, hard=False):
        add = lambda: b.add(common.transform(geo, lambda v: self.head_rest @ v), mat, "head", tag="head")  # noqa: E731
        mark_hard(b, add) if hard else add()

    def build_head(self, b, M):
        getattr(self, "head_" + self.name)(b, M)

    def eyes(self, b, M, c, r):
        for sd in (1, -1):
            mark_hard(b, lambda sd=sd: b.add(common.transform(ellipsoid((c[0] * sd, c[1], c[2]), (r, r, r), n=8, rings=5), lambda v: self.head_rest @ v), M["eye"], "head", tag="head"))

    def head_cow(self, b, M):
        hp = self.head_part
        hp(b, ellipsoid((0, 0.12, 0.02), (0.12, 0.13, 0.17), n=16, rings=8, axis=FWD, ref=UP), M["coat"])
        hp(b, tube([((0, 0.18, 0.0), 0.11, 0.12), ((0, 0.34, -0.03), 0.1, 0.1), ((0, 0.46, -0.06), 0.095, 0.085)], sub=2, n=14, ref=UP), M["coat"])
        hp(b, ellipsoid((0, 0.48, -0.065), (0.09, 0.075, 0.035), n=12, rings=5, axis=FWD, ref=UP), M["nose"])
        self.eyes(b, M, (0.11, 0.14, 0.07), 0.025)
        for sd in (1, -1):
            hp(b, ellipsoid((0.17 * sd, 0.04, 0.08), (0.06, 0.02, 0.11), n=10, rings=5, axis=V((sd, -0.2, 0.1)), ref=UP), M["coat"], hard=True)
            hp(b, ellipsoid((0.175 * sd, 0.05, 0.08), (0.045, 0.012, 0.085), n=10, rings=4, axis=V((sd, -0.2, 0.1)), ref=UP), M["ear"], hard=True)
            hp(b, tube([((0.06 * sd, 0.02, 0.12), 0.03, 0.03), ((0.13 * sd, 0.0, 0.16), 0.022, 0.022), ((0.17 * sd, 0.02, 0.24), 0.012, 0.012)],
                       sub=3, n=8, ref=FWD), M["horn"], hard=True)

    def head_goat(self, b, M):
        hp = self.head_part
        hp(b, ellipsoid((0, 0.07, 0.01), (0.065, 0.075, 0.1), n=14, rings=7, axis=FWD, ref=UP), M["coat"])
        hp(b, tube([((0, 0.1, -0.005), 0.055, 0.06), ((0, 0.2, -0.03), 0.045, 0.045), ((0, 0.26, -0.05), 0.035, 0.032)], sub=2, n=12, ref=UP), M["coat"])
        hp(b, ellipsoid((0, 0.272, -0.052), (0.03, 0.025, 0.014), n=10, rings=4, axis=FWD, ref=UP), M["nose"])
        self.eyes(b, M, (0.055, 0.09, 0.04), 0.013)
        hp(b, tube([((0, 0.2, -0.06), 0.02, 0.012), ((0, 0.19, -0.11), 0.016, 0.01), ((0, 0.18, -0.16), 0.004, 0.004)], sub=2, n=8, ref=FWD), M["beard"], hard=True)
        for sd in (1, -1):
            hp(b, ellipsoid((0.09 * sd, 0.04, 0.03), (0.06, 0.012, 0.022), n=10, rings=4, axis=V((sd, 0.1, -0.35)), ref=UP), M["coat"], hard=True)
            hp(b, tube([((0.03 * sd, 0.04, 0.07), 0.018, 0.016), ((0.05 * sd, 0.0, 0.13), 0.015, 0.013), ((0.065 * sd, -0.07, 0.16), 0.011, 0.01),
                        ((0.075 * sd, -0.13, 0.14), 0.004, 0.004)], sub=3, n=8, ref=V((sd, 0, 0))), M["horn"], hard=True)

    def head_bear(self, b, M):
        hp = self.head_part
        hp(b, ellipsoid((0, 0.04, 0.02), (0.125, 0.12, 0.125), n=18, rings=9, axis=FWD, ref=UP), M["coat"])
        for sd in (1, -1):  # the broad cheeks
            hp(b, ellipsoid((0.075 * sd, 0.05, -0.03), (0.07, 0.085, 0.085), n=12, rings=6, axis=FWD, ref=UP), M["coat"])
        hp(b, tube([((0, 0.05, -0.015), 0.1, 0.1), ((0, 0.13, -0.03), 0.078, 0.072)], sub=3, n=14, ref=UP), M["coat"])
        hp(b, tube([((0, 0.12, -0.03), 0.076, 0.07), ((0, 0.19, -0.04), 0.063, 0.056), ((0, 0.225, -0.044), 0.054, 0.05), ((0, 0.25, -0.047), 0.038, 0.036), ((0, 0.26, -0.048), 0.016, 0.016)], sub=3, n=14, ref=UP), M["muzzle"])
        hp(b, ellipsoid((0, 0.25, -0.018), (0.032, 0.024, 0.022), n=10, rings=5, axis=FWD, ref=UP), M["nose"], hard=True)
        self.eyes(b, M, (0.062, 0.128, 0.035), 0.0115)
        for sd in (1, -1):  # round ears, set wide
            hp(b, ellipsoid((0.095 * sd, 0.0, 0.115), (0.043, 0.02, 0.045), n=12, rings=6, axis=UP, ref=FWD), M["coat"])
            hp(b, ellipsoid((0.096 * sd, 0.014, 0.117), (0.028, 0.012, 0.03), n=10, rings=5, axis=UP, ref=FWD), M["ear"], hard=True)

    def build_legs(self, b, M):
        """One loft per leg from inside the body down the thigh, the knee, the hock and the cannon to the fetlock,
        blended over its three bones; a hoof under it."""
        ru, rl, rf = self.s["legr"]
        for leg in self.legs:
            n, hip, ankle, foot = leg["name"], leg["hip"], leg["ankle"], leg["foot"]
            knee, normal, _ = self.rest_leg(leg)
            top = V((hip.x * 0.4, hip.y, hip.z + ru * 0.6))  # deep inside the body: no fold where the thigh leaves the flank
            fet = foot + V((0, 0, rf * 0.9))
            keys = [(top, ru * 0.6, ru * 0.7), (hip, ru * 0.88, ru * 1.05), (hip.lerp(knee, 0.55), ru * 0.75, ru * 0.9), (knee, rl * 1.35, rl * 1.55),
                    (knee.lerp(ankle, 0.5), rl * 1.05, rl * 1.2), (ankle, rl * 0.95, rl * 1.15), (ankle.lerp(fet, 0.5), rl * 0.75, rl * 0.85),
                    (fet, rl * 0.9, rl * 0.95), (foot, rf * 0.8, rf * 0.85)]
            w = chain_weights([top, knee, ankle, foot], ["upper" + n, "lower" + n, "cannon" + n], blend=rl * 1.5)
            b.add(tube(keys, sub=3, n=14, ref=normal), M["coat"], w, tag="leg")
            if self.s.get("hoof", True):
                mark_hard(b, lambda: b.add(tube([(foot + V((0, 0, rf * 0.2)), rf * 0.85, rf * 0.9), (V((foot.x, foot.y + rf * 0.15, 0.003)), rf * 1.05, rf * 1.15)],
                                                sub=1, n=12, ref=FWD), M["hoof"], "foot" + n, tag="leg"))
            else:
                b.add(ellipsoid(V((foot.x, foot.y + rf * 0.45, rf * 0.5)), (rf * 0.95, rf * 0.5, rf * 1.35), n=12, rings=6, axis=FWD, ref=UP),
                      M["hoof"], "foot" + n, tag="leg")
                if self.s.get("claws"):
                    for k in range(5):
                        x = foot.x + (k - 2) * rf * 0.36
                        y = foot.y + rf * (1.62 - 0.09 * (k - 2) ** 2)
                        mark_hard(b, lambda x=x, y=y: b.add(tube([((x, y, rf * 0.42), 0.014, 0.014), ((x, y + 0.045, rf * 0.34), 0.01, 0.011), ((x, y + 0.075, rf * 0.1), 0.003, 0.003)],
                                                                 sub=2, n=6, ref=UP), M["claw"], "foot" + n, tag="leg"))

    def build_extras(self, b, M):
        if self.name == "bear":
            # Shoulder and haunch muscles on the body's bones: the legs' folds lie under them.
            for leg in self.legs:
                front, h = leg["front"], leg["hip"]
                b.add(ellipsoid(h + V((-0.03 * leg["s"], 0.02 if front else -0.03, 0.02 if front else 0.0)), (0.2, 0.27, 0.33) if front else (0.2, 0.3, 0.31), n=18, rings=10),
                      M["coat"], "chest" if front else "hips")
        if self.name == "cow":
            b.add(ellipsoid((0, -0.42, self.zm - self.rz * 0.92), (0.12, 0.12, 0.13), n=12, rings=6), M["udder"], "hips")
            for sx in (1, -1):
                for sy in (1, -1):
                    c = V((0.045 * sx, -0.42 + 0.05 * sy, self.zm - self.rz * 0.92 - 0.11))
                    mark_hard(b, lambda c=c: b.add(tube([(c, 0.014, 0.014), (c + V((0, 0, -0.05)), 0.01, 0.01)], sub=1, n=6, ref=FWD), M["udder"], "hips"))

    def tail_radius(self, u):
        _, _, _, r0, r1, _, _ = self.s["tail"]
        return r0 + (r1 - r0) * u

    def build_tail(self, b, M, joints):
        keys = [(j, self.tail_radius(k / self.nt), self.tail_radius(k / self.nt)) for k, j in enumerate(joints)]
        bones = ["tail%02d" % k for k in range(self.nt)]
        mark_hard(b, lambda: b.add(tube(keys, sub=3, n=10, ref=UP), M["coat"], chain_weights(joints, bones, blend=0.02), tag="tail"))
        if self.s["tuft"]:
            t = self.s["tuft"]
            d = (joints[-1] - joints[-2]).normalized()
            mark_hard(b, lambda: b.add(ellipsoid(joints[-1] + d * t * 0.6, (t * 0.7, t * 0.7, t * 1.5), n=10, rings=6, axis=d, ref=FWD), M["tuft"], bones[-1],
                                       tag="tail"))

    def tail_points(self, T, p):
        _, _, _, _, _, el0, el1 = self.s["tail"]
        R = T.to_3x3()
        pts = [T @ self.tail_base]
        seg = self.tail_len / self.nt
        for k in range(self.nt):
            u = k / max(1, self.nt - 1)
            el = math.radians(el0 + (el1 - el0) * u + p["tlift"] * (1 - u))
            yaw = math.radians(p["tsway"] * math.sin(2 * math.pi * (p["tphase"] - 0.08 * k)) * (0.3 + 0.7 * u))
            d = V((math.sin(yaw) * math.cos(el), -math.cos(yaw) * math.cos(el), math.sin(el)))
            pts.append(pts[-1] + (R @ d) * seg)
        return pts

    # ------------------------------------------------ rig

    def build_rig(self, coll, tail):
        arm = bpy.data.armatures.new(self.name + "_rig")
        rig = bpy.data.objects.new(self.name + "_rig", arm)
        coll.objects.link(rig)
        arm.display_type = "STICK"
        for o in bpy.context.view_layer.objects:
            o.select_set(False)
        bpy.context.view_layer.objects.active = rig
        rig.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        eb = arm.edit_bones

        def bone(name, head, tail_, x_axis, parent):
            e = eb.new(name)
            e.head, e.tail = V(head), V(tail_)
            e.align_roll(V(x_axis).cross((e.tail - e.head).normalized()))
            if parent:
                e.parent = eb[parent]

        X = (1, 0, 0)
        ln = self.y1 - self.y0
        bone("root", (0, 0, 0), (0, 0.3 * ln, 0), X, None)
        bone("hips", self.hips, self.hips + V((0, 0.2 * ln, 0)), X, "root")
        bone("chest", self.chest, self.chest + V((0, 0.2 * ln, 0)), X, "hips")
        bone("neck", self.neck0, self.head0, X, "chest")
        bone("head", self.head0, self.head_rest @ V((0, 0.2, 0)), X, "neck")
        for k in range(self.nt):
            bone("tail%02d" % k, tail[k], tail[k + 1], X, "hips" if k == 0 else "tail%02d" % (k - 1))
        for leg in self.legs:
            knee, normal, foot = self.rest_leg(leg)
            n = leg["name"]
            bone("upper" + n, leg["hip"], knee, normal, "chest" if leg["front"] else "hips")
            bone("lower" + n, knee, leg["ankle"], normal, "upper" + n)
            bone("cannon" + n, leg["ankle"], leg["foot"], normal, "lower" + n)
            bone("foot" + n, leg["foot"], leg["foot"] + V((0, 0.06, 0)), X, "cannon" + n)
        bpy.ops.object.mode_set(mode="OBJECT")
        for pb in rig.pose.bones:
            pb.rotation_mode = "QUATERNION"
        return rig

    # ------------------------------------------------ poses

    REST = dict(x=0.0, y=0.0, z=0.0, pitch=0.0, roll=0.0, yaw=0.0, flex_p=0.0, flex_y=0.0, np=0.0, ny=0.0, hp=0.0, hy=0.0, hr=0.0,
                tsway=0.0, tphase=0.0, tlift=0.0, plant=1.0, fplant=1.0, fdrop=0.0, hdrop=0.0, fout=0.0)

    def gait(self, leg, t):
        """Walk: foot position (armature space) for gait phase t; the stance takes DUTY of the cycle."""
        duty, S = 0.7, self.s["stride"]
        ph = (t + leg["phase"]) % 1.0
        base = leg["foot"]
        if ph < duty:  # stance: the foot slides back under the moving body, the cannon upright
            return base + V((0, S * (0.5 - ph / duty), 0)), 0.0
        k = (ph - duty) / (1 - duty)  # swing: lifted, the hoof trailing the folded cannon
        lift = math.sin(math.pi * k)
        return base + V((0, S * (smoothstep(0, 1, k) - 0.5), (0.15 * leg["c"] + 0.1 * S) * lift)), 45.0 * lift

    def walk_params(self, t):
        p = dict(self.REST)
        cycles = self.s["walk_frames"] / self.s["cycle"]
        w = 2 * math.pi * cycles * t
        ln = self.y1 - self.y0
        p.update(z=0.012 * ln * math.cos(2 * w), roll=1.5 * math.sin(w), yaw=1.0 * math.cos(w), pitch=0.6 * math.sin(2 * w),
                 flex_y=-2 * math.cos(w), np=2.5 * math.sin(2 * w + 0.8), hp=-1.5 * math.sin(2 * w + 0.8), ny=2 * math.cos(w),
                 tsway=10, tphase=cycles * t)
        p["feet"] = {leg["name"]: self.gait(leg, cycles * t) for leg in self.legs}
        return p

    def idle_params(self, f, frames):
        if self.s.get("graze", True):
            # Look about, lower the head to the grass, crop and chew, raise it; the head ends where it began.
            down = smoothstep(0.16, 0.32, f / frames) * (1 - smoothstep(0.8, 0.96, f / frames))
            look = math.sin(2 * math.pi * f / frames) * (1 - down)
            crop = math.sin(2 * math.pi * f * 5 / frames) * down
            reach = 68 if self.name == "cow" else 58
            p = dict(self.REST, np=-reach * down + 2 * crop, hp=-25 * down + 3 * crop, ny=12 * look + 4 * crop * down, hy=6 * look,
                     hr=3 * crop, fdrop=0.02 * down, tsway=8, tphase=2 * f / frames)
        else:  # the bear breathes, swings its low head from side to side and lifts the nose to the wind.
            w = 2 * math.pi * f / frames
            sniff = max(0.0, math.sin(w - 0.6)) ** 2
            p = dict(self.REST, z=0.008 * math.sin(3 * w), flex_y=2 * math.sin(w), np=-10 + 22 * sniff + 1.5 * math.sin(6 * w) * sniff, hp=-4 + 10 * sniff,
                     ny=16 * math.sin(w + 0.4), hy=8 * math.sin(w + 0.9), hr=4 * math.sin(w), tsway=4, tphase=f / frames)
        return p

    def att_params(self, f, frames):
        """The bear's blows: up on the hind legs, the right forepaw down and across, the left one, down on all fours."""
        u = f / frames
        up = smoothstep(0.0, 0.28, u) * (1 - smoothstep(0.72, 0.98, u))
        p = dict(self.REST, pitch=44 * up, y=0.12 * up, z=0.06 * up, np=-20 * up, hp=-14 * up, tlift=20 * up)
        blows = {"F.R": 0.36, "F.L": 0.58}
        side = sum((1 if n == "F.R" else -1) * math.exp(-(((u - at) / 0.09) ** 2)) for n, at in blows.items())
        p.update(flex_y=14 * side, hr=8 * side, ny=-6 * side)
        T, C, _, _ = self.body_mats(p)
        p["feet"] = {}
        for leg in self.legs:
            if not leg["front"]:
                p["feet"][leg["name"]] = (leg["foot"], 0.0)
                continue
            at = blows[leg["name"]]
            lift = smoothstep(at - 0.2, at - 0.06, u) * (1 - smoothstep(at - 0.03, at + 0.07, u))
            hit = smoothstep(at - 0.03, at + 0.05, u) * (1 - smoothstep(at + 0.08, at + 0.2, u))
            reach = leg["a"] + leg["b"] + leg["c"]
            hang = leg["foot"] + V((0, 0.35 * reach, 0.3 * reach))
            raised = leg["foot"] + V((0.12 * leg["s"], 0.62 * reach, 0.85 * reach))
            struck = leg["foot"] + V((-0.2 * leg["s"], 0.75 * reach, 0.18 * reach))
            air = C @ hang.lerp(raised, lift).lerp(struck, hit)
            p["feet"][leg["name"]] = (leg["foot"].lerp(air, smoothstep(0.0, 0.5, up)), -35.0 * up)
        return p

    def die_keys(self, frames):
        e = frames - 1
        return [
            (0, {}),
            (int(e * 0.2), dict(z=-0.08 * self.zm, pitch=4, np=-10, hp=-10, fplant=1.0, plant=0.9, tlift=10)),
            (int(e * 0.45), dict(z=-0.3 * self.zm, roll=-25, pitch=-3, np=-20, hp=-15, ny=10, plant=0.4, fplant=0.4, tlift=-10)),
            (int(e * 0.7), dict(z=-0.45 * self.zm, roll=-80, x=-0.15 * self.zm, np=-5, ny=15, hp=-10, hr=-10, plant=0.0, fplant=0.0, fout=0.6, tlift=-25)),
            (int(e * 0.85), dict(z=-0.5 * self.zm, roll=-92, x=-0.2 * self.zm, np=8, ny=10, hp=-5, hr=-15, plant=0.0, fplant=0.0, fout=0.9, tlift=-30)),
            (e, dict(z=-0.5 * self.zm, roll=-90, x=-0.2 * self.zm, np=10, ny=8, hp=-3, hr=-18, plant=0.0, fplant=0.0, fout=1.0, tlift=-30)),
        ]

    def body_mats(self, p):
        T = Matrix.Translation(V((p["x"], p["y"], p["z"]))) @ rot_about(self.hips, euler(p["pitch"], p["roll"], p["yaw"]))
        C = T @ rot_about(self.chest, euler(p["flex_p"], 0, p["flex_y"]))
        N = C @ rot_about(self.neck0, euler(p["np"], 0, p["ny"]))
        H = N @ rot_about(self.head0, euler(p["hp"], p["hr"], p["hy"]))
        return T, C, N, H

    def pose_matrices(self, rest, p):
        T, C, N, H = self.body_mats(p)
        mats = {"root": rest["root"], "hips": T @ rest["hips"], "chest": C @ rest["chest"], "neck": N @ rest["neck"], "head": H @ rest["head"]}
        for leg in self.legs:
            n = leg["name"]
            B = C if leg["front"] else T
            R = B.to_3x3()
            knee0, normal0, ankle0 = self.rest_leg(leg)
            foot0 = leg["foot"]
            hip = B @ leg["hip"]
            if "feet" in p:
                foot, tilt = p["feet"][n]
                t = math.radians(tilt)
                ankle = foot + V((0, math.sin(t), math.cos(t))) * leg["c"]
            else:
                w = p["fplant"] if leg["front"] else p["plant"]
                # Free: the leg as at rest in body space, spread stiff (fout); planted: upright on the floor (drop:
                # the knee folding down).
                spread = V((leg["s"] * p["fout"] * 0.25 * leg["a"], 0, p["fout"] * 0.25 * leg["a"]))
                drop = p["fdrop"] if leg["front"] else p["hdrop"]
                foot = foot0.lerp(B @ (foot0 + spread), 1 - w)
                ankle = (foot0 + V((0, 0, leg["c"] - drop))).lerp(B @ (leg["ankle"] + spread), 1 - w)
            knee, normal, ankle = solve_leg(hip, ankle, leg["a"], leg["b"], R @ leg["bend"])
            mats["upper" + n] = frame(hip, knee - hip, normal) @ frame(leg["hip"], knee0 - leg["hip"], normal0).inverted() @ rest["upper" + n]
            mats["lower" + n] = frame(knee, ankle - knee, normal) @ frame(knee0, ankle0 - knee0, normal0).inverted() @ rest["lower" + n]
            cannon = frame(ankle, foot - ankle, normal) @ frame(ankle0, foot0 - ankle0, normal0).inverted()
            mats["cannon" + n] = cannon @ rest["cannon" + n]
            mats["foot" + n] = cannon @ rest["foot" + n]
        return mats, T

    def key_frame(self, rig, skin, p, frame_no):
        bones = rig.data.bones
        rest = {b.name: b.matrix_local.copy() for b in bones}
        mats, T = self.pose_matrices(rest, p)
        S = Matrix.Translation(V((0, 0, -skin.lowest(mats))))
        mats = {n: S @ m for n, m in mats.items()}
        pts = self.tail_points(S @ T, p)
        xh = (S @ T).to_3x3() @ V((1, 0, 0))
        for k in range(self.nt):
            n = "tail%02d" % k
            h0, t0 = bones[n].head_local, bones[n].tail_local
            mats[n] = frame(pts[k], pts[k + 1] - pts[k], xh) @ frame(h0, t0 - h0, V((1, 0, 0))).inverted() @ rest[n]
        key_bones(rig, mats)
        insert_keys(rig, frame_no)

    def clips(self):
        n, s = self.name, self.s
        att = [(n + "_att", "_att", s["att_frames"])] if "att_frames" in s else []
        return [(n + "_walk", "", s["walk_frames"]), (n + "_idle", "_idle", s["idle_frames"])] + att + [(n + "_die", "_die", s["die_frames"])]

    def make_actions(self, rig, b):
        rest = {bn.name: bn.matrix_local.copy() for bn in rig.data.bones}
        stand = Skin(b, rest, ("tail", "head", "neck"))
        lying = Skin(b, rest, ("tail",))
        rig.animation_data_create()
        acts = {}
        for name, suffix, frames in self.clips():
            act = bpy.data.actions.get(name)
            if act:
                bpy.data.actions.remove(act)
            act = bpy.data.actions.new(name)
            act.use_fake_user = True
            rig.animation_data.action = act
            die = suffix == "_die"
            last = frames - 1 if die else frames  # loops: key N = key 0
            keys = self.die_keys(frames) if die else None
            for f in range(last + 1):
                if suffix == "":
                    p = self.walk_params(f / frames)
                elif suffix == "_idle":
                    p = self.idle_params(f, frames)
                elif suffix == "_att":
                    p = self.att_params(f, frames)
                else:
                    p = interpolate(keys, f, self.REST)
                    p["tphase"] = 0.0
                self.key_frame(rig, lying if die else stand, p, f)
            acts[name] = act
        return acts


# ---------------------------------------------------------------- entry points


def build(bake=True, name=None, tex_path=None):
    """The animal: its parts built (the high mesh, with their materials), the organic low mesh the game draws, the
    texture baked from the one onto the other, the rig and the clips."""
    global REVIEW_VIEW
    name = name or os.environ.get("ANIMAL", "cow")
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    a = Animal(name)
    REVIEW_VIEW = dict(SPECS[name]["view"], res=(560, 340))
    coll = common.clear_collection(name + "_new")
    M = materials(name, SPECS[name]["col"])
    tail = a.tail_points(Matrix(), dict(Animal.REST))
    rig = a.build_rig(coll, tail)
    b = Builder()
    b.hard = set()
    a.build_body(b, M)
    a.build_neck(b, M)
    a.build_head(b, M)
    a.build_legs(b, M)
    a.build_extras(b, M)
    a.build_tail(b, M, tail)
    high = common.finish_mesh(b, coll, name + "_high")
    ln = a.y1 - a.y0
    soft, rigid = organic(high, b.hard, 0.009 * ln, SPECS[name]["verts"], name + "_new")
    obj = finish(soft, rigid, tex_path or os.path.join(bpy.app.tempdir or "/tmp", name + "_preview.png"), SPECS[name]["tex"], 0.03 * ln, bake,
                 M["coat"])
    common.rig_object(obj, rig)
    acts = a.make_actions(rig, b)
    rig.animation_data.action = acts[name + "_walk"]
    scene = bpy.context.scene
    scene.frame_start, scene.frame_end = 0, SPECS[name]["walk_frames"] - 1
    scene.frame_set(0)
    print("{}: {} verts, {} tris".format(name, len(obj.data.vertices), common.tri_count(obj)))
    return obj, rig


def export(name):
    a = Animal(name)
    common.export_glb(bpy.data.objects[name + "_new"], bpy.data.objects[name + "_rig"], name, a.clips(), "monsters", MODELS_DIR)


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    only = next((a.split("=", 1)[1] for a in args if a.startswith("--only=")), None)
    if "--only" in args:
        only = args[args.index("--only") + 1]
    names = only.split(",") if only else list(SPECS)
    if "--export" in args:
        for n in names:
            build(name=n, tex_path=os.path.join(TEX_DIR, n + ".png"))
            export(n)
    elif "--export-glb" in args:
        for n in names:
            build(bake=False, name=n)
            export(n)
    else:
        for n in names:
            build(bake=False, name=n)
