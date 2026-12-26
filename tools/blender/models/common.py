"""Shared helpers for procedural game models (see baboon.py for a complete example).

Model scripts do: sys.path.insert(0, HERE); import common; importlib.reload(common)
"""

import json
import math
import os

import bpy
from mathutils import Vector as V

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))


def placed(path):
    """Where to write path: the file of that name already in a group folder below its folder (plan media-groups,
    tools/media_paths.py), else path."""
    import sys
    sys.path.insert(0, os.path.join(REPO, "tools"))
    import media_paths
    return media_paths.placed(path)


# ---------------------------------------------------------------- geometry helpers


def _cr(p0, p1, p2, p3, t):
    """Catmull-Rom interpolation, works for floats and Vectors."""
    return 0.5 * ((2 * p1) + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (3 * p1 - p0 - 3 * p2 + p3) * t * t * t)


def loft(path, secs, n=12, ref=V((0, 1, 0)), closed=False, caps=(True, True), bulge=(0.0, 0.0)):
    """Sweep sections along path. secs[i] = (rx, ry[, shape(theta)->k[, shear]]).

    Ring frame: t = tangent, nrm = ref made perpendicular to t, side = nrm x t.
    rx runs along side, ry along nrm. Returns (verts, faces, face_uvs); the uv is the
    'pattern' space: u = angle / 2pi, v = arc length in metres.
    """
    path = [V(p) for p in path]
    m = len(path)
    arc = [0.0]
    for i in range(1, m):
        arc.append(arc[-1] + (path[i] - path[i - 1]).length)
    verts, faces, fuv = [], [], []
    tangents = []
    for i, c in enumerate(path):
        if closed:
            t = path[(i + 1) % m] - path[i - 1]
        else:
            t = path[min(i + 1, m - 1)] - path[max(i - 1, 0)]
        t.normalize()
        tangents.append(t)
        r = ref(i) if callable(ref) else ref
        nrm = (r - r.dot(t) * t).normalized()
        side = nrm.cross(t)
        sec = secs[i]
        rx, ry = sec[0], sec[1]
        shape = sec[2] if len(sec) > 2 else None
        shear = sec[3] if len(sec) > 3 else 0.0
        for j in range(n):
            th = 2 * math.pi * j / n
            k = shape(th) if shape else 1.0
            cs, sn = math.cos(th), math.sin(th)
            verts.append(c + side * (rx * cs * k) + nrm * (ry * sn * k + shear * rx * cs))
    seg = m if closed else m - 1
    total = arc[-1] + ((path[0] - path[-1]).length if closed else 0.0)
    for i in range(seg):
        i2 = (i + 1) % m
        v0, v1 = arc[i], (arc[i2] if i2 else total)
        for j in range(n):
            j2 = (j + 1) % n
            faces.append([i * n + j, i * n + j2, i2 * n + j2, i2 * n + j])
            fuv.append([(j / n, v0), ((j + 1) / n, v0), ((j + 1) / n, v1), (j / n, v1)])
    if not closed:
        for end in (0, 1):
            if not caps[end]:
                continue
            i = 0 if end == 0 else m - 1
            ring = [i * n + j for j in range(n)]
            centre = sum((verts[r] for r in ring), V()) / n
            centre += tangents[i] * (bulge[end] if end else -bulge[end])
            ci = len(verts)
            verts.append(centre)
            for j in range(n):
                a, b = ring[j], ring[(j + 1) % n]
                faces.append([ci, b, a] if end == 0 else [ci, a, b])
                fuv.append([(0.5, arc[i]), ((j + 1) / n, arc[i]), (j / n, arc[i])] if end == 0 else [(0.5, arc[i]), (j / n, arc[i]), ((j + 1) / n, arc[i])])
    return verts, faces, fuv


def tube(keys, sub=2, n=12, ref=V((0, 1, 0)), shape=None, caps=(True, True), bulge=(0.0, 0.0), closed=False):
    """Loft through key sections (pos, rx, ry[, a]) with Catmull-Rom smoothing.

    shape(theta, a) -> radius multiplier, where a is interpolated between keys.
    """
    keys = [(V(k[0]), k[1], k[2], k[3] if len(k) > 3 else 0.0) for k in keys]
    m = len(keys)
    path, secs = [], []

    def sec(rx, ry, a):
        return (max(rx, 0.001), max(ry, 0.001), (lambda th, a=a: shape(th, a)) if shape else None)

    for i in range(m if closed else m - 1):
        if closed:
            idx = [(i - 1) % m, i, (i + 1) % m, (i + 2) % m]
        else:
            idx = [max(i - 1, 0), i, min(i + 1, m - 1), min(i + 2, m - 1)]
        k = [keys[j] for j in idx]
        for s in range(sub):
            t = s / sub
            path.append(_cr(k[0][0], k[1][0], k[2][0], k[3][0], t))
            secs.append(sec(*(_cr(k[0][c], k[1][c], k[2][c], k[3][c], t) for c in (1, 2, 3))))
    if not closed:
        path.append(keys[-1][0])
        secs.append(sec(keys[-1][1], keys[-1][2], keys[-1][3]))
    return loft(path, secs, n, ref, closed, caps, bulge)


def ellipsoid(c, r, n=10, rings=6, axis=V((0, 0, 1)), ref=V((0, 1, 0))):
    """Ellipsoid with radii r = (side, ref, axis) around centre c."""
    c, axis = V(c), V(axis).normalized()
    path, secs = [], []
    for i in range(1, rings):
        phi = math.pi * i / rings
        path.append(c - axis * (math.cos(phi) * r[2]))
        secs.append((r[0] * math.sin(phi), r[1] * math.sin(phi)))
    b = r[2] * (1 - math.cos(math.pi / rings))
    return loft(path, secs, n, ref, caps=(True, True), bulge=(b, b))


def orient(verts, face, expected):
    a, b, c = (verts[i] for i in face[:3])
    return face if (b - a).cross(c - a).dot(expected) >= 0 else face[::-1]


def cone(base, direction, length, r, n=6):
    d = V(direction).normalized()
    ref = V((0, 0, 1)) if abs(d.z) < 0.9 else V((1, 0, 0))
    return tube([(base - d * 0.01, r, r), (base + d * length * 0.5, r * 0.55, r * 0.55), (base + d * length, 0.002, 0.002)],
                sub=1, n=n, ref=ref, caps=(True, False))


def perp(d):
    ref = V((0, 0, 1)) if abs(d.z) < 0.9 else V((1, 0, 0))
    return (ref - ref.dot(d) * d).normalized()


def lathe(profile, vs, n, mats, z_mod=None):
    """Revolve (r, z) profile around Z. Face normals follow the profile's right-hand side.

    mats[i] names the material of profile segment i. Returns {mat: (verts, faces, uvs)}.
    """
    verts = []
    for r, z in profile:
        for j in range(n):
            th = 2 * math.pi * j / n
            zz = z_mod(th, r, z) if z_mod else z
            verts.append(V((r * math.cos(th), r * math.sin(th), zz)))
    out = {}
    for i in range(len(profile) - 1):
        (r0, z0), (r1, z1) = profile[i], profile[i + 1]
        nr, nz = z1 - z0, -(r1 - r0)
        faces, fuv = out.setdefault(mats[i], (verts, [], []))[1:]
        for j in range(n):
            j2 = (j + 1) % n
            th = 2 * math.pi * (j + 0.5) / n
            expected = V((nr * math.cos(th), nr * math.sin(th), nz))
            face = [i * n + j, i * n + j2, (i + 1) * n + j2, (i + 1) * n + j]
            uv = [(j / n, vs[i]), ((j + 1) / n, vs[i]), ((j + 1) / n, vs[i + 1]), (j / n, vs[i + 1])]
            f = orient(verts, face, expected) if (r0 > 1e-6 or r1 > 1e-6) else face
            faces.append(f)
            fuv.append(uv if f is face else uv[::-1])
    return out


def transform(geo, fn):
    verts, faces, fuv = geo
    return [fn(v) for v in verts], faces, fuv


def smoothstep(e0, e1, x):
    t = min(max((x - e0) / (e1 - e0), 0.0), 1.0)
    return t * t * (3 - 2 * t)


def chain_weights(joints, bones, blend=0.05):
    """Weight function for a tube along a bone chain; blends across joints."""
    joints = [V(j) for j in joints]

    def fn(co):
        best = None
        for k in range(len(bones)):
            a, b = joints[k], joints[k + 1]
            ab = b - a
            L = ab.length
            t = min(max((co - a).dot(ab) / (L * L), 0.0), 1.0)
            d = (co - (a + ab * t)).length
            if best is None or d < best[0]:
                best = (d, k, t * L, L)
        _, k, s, L = best
        if s < blend and k > 0:
            a = 0.5 + 0.5 * s / blend
            return {bones[k]: a, bones[k - 1]: 1 - a}
        if L - s < blend and k < len(bones) - 1:
            a = 0.5 + 0.5 * (L - s) / blend
            return {bones[k]: a, bones[k + 1]: 1 - a}
        return {bones[k]: 1.0}

    return fn


class Builder:
    """Accumulates parts into one mesh: faces, pattern uvs, material and bone weights."""

    def __init__(self):
        self.verts, self.faces, self.fuv, self.fmat, self.weights, self.tags = [], [], [], [], [], []
        self.mats = []

    def add(self, geo, mat, weights, tag="body"):
        verts, faces, fuv = geo
        base = len(self.verts)
        if mat not in self.mats:
            self.mats.append(mat)
        mi = self.mats.index(mat)
        self.verts.extend(verts)
        for f, uv in zip(faces, fuv):
            self.faces.append([base + i for i in f])
            self.fuv.append(uv)
            self.fmat.append(mi)
        if isinstance(weights, str):
            weights = {weights: 1.0}
        wf = weights if callable(weights) else (lambda co, w=weights: w)
        self.weights.extend(wf(v) for v in verts)
        self.tags.extend([tag] * len(verts))


# ---------------------------------------------------------------- materials


class Metal(tuple):
    """A palette colour that is metal (plan metallic-shading): used as a plain (r, g, b), but bake_texture writes its
    strength (0..1, 1 all metal) to the texture's alpha, as 1 - strength, and the game's shader shines it."""

    def __new__(cls, rgb, strength=1.0):
        colour = super().__new__(cls, rgb)
        colour.strength = strength
        return colour


def metal(rgb, strength=1.0):
    """A metal palette entry: "gold": metal((0.85, 0.60, 0.16))."""
    return Metal(rgb, strength)


def make_material(name, spec, palette):
    """spec: ("solid", colour) or ("stripes", "u"|"v", period, [(width, colour), ...][, "LINEAR"]); colours index palette.

    A spec with a metal colour (metal()) keeps its metal strengths on the material, for bake_texture's mask."""
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    colours = [spec[1]] if spec[0] == "solid" else [c for _, c in spec[3]]
    strengths = {c: getattr(palette[c], "strength", 0.0) for c in colours}
    if any(strengths.values()):
        mat["metal_mask"] = json.dumps([list(spec), strengths])
    elif "metal_mask" in mat:
        del mat["metal_mask"]
    nt = mat.node_tree
    for node in list(nt.nodes):
        if node.type not in ("OUTPUT_MATERIAL", "BSDF_PRINCIPLED"):
            nt.nodes.remove(node)
    bsdf = nt.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.6
    if spec[0] == "solid":
        bsdf.inputs["Base Color"].default_value = (*palette[spec[1]], 1.0)
        return mat
    _, axis, period, bands = spec[:4]
    uv = nt.nodes.new("ShaderNodeUVMap")
    uv.uv_map = "pattern"
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    mul = nt.nodes.new("ShaderNodeMath")
    mul.operation = "MULTIPLY"
    mul.inputs[1].default_value = 1.0 / period
    fract = nt.nodes.new("ShaderNodeMath")
    fract.operation = "FRACT"
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.interpolation = spec[4] if len(spec) > 4 else "CONSTANT"
    els = ramp.color_ramp.elements
    while len(els) > 1:
        els.remove(els[-1])
    total = sum(w for w, _ in bands)
    els[0].position = 0.0
    els[0].color = (*palette[bands[0][1]], 1.0)
    pos = bands[0][0] / total
    for w, c in bands[1:]:
        els.new(pos).color = (*palette[c], 1.0)
        pos += w / total
    nt.links.new(uv.outputs["UV"], sep.inputs[0])
    nt.links.new(sep.outputs["X" if axis == "u" else "Y"], mul.inputs[0])
    nt.links.new(mul.outputs[0], fract.inputs[0])
    nt.links.new(fract.outputs[0], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])
    return mat


def finish_mesh(b, coll, name):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([tuple(v) for v in b.verts], [], b.faces)
    pattern = mesh.uv_layers.new(name="pattern")
    flat = [c for uvs in b.fuv for uv in uvs for c in uv]
    pattern.data.foreach_set("uv", flat)
    mesh.polygons.foreach_set("material_index", b.fmat)
    for m in b.mats:
        mesh.materials.append(m)
    mesh.shade_smooth()
    mesh.validate()
    obj = bpy.data.objects.new(name, mesh)
    coll.objects.link(obj)
    groups = {}
    for i, w in enumerate(b.weights):
        for bone, val in w.items():
            if val <= 0:
                continue
            if bone not in groups:
                groups[bone] = obj.vertex_groups.new(name=bone)
            groups[bone].add([i], val, "REPLACE")
    obj["tags"] = sorted(set(b.tags))
    return obj


def uv_unwrap(obj, tags, boost=None):
    """Smart-project the final UV map. boost = {tag: (centre, factor)} scales tagged parts up
    during projection so they get more texels."""
    mesh = obj.data
    uv = mesh.uv_layers.new(name="UVMap")
    mesh.uv_layers.active = uv
    uv.active_render = True
    orig = [v.co.copy() for v in mesh.vertices]
    boost = boost or {}
    for i, v in enumerate(mesh.vertices):
        if tags[i] in boost:
            c, k = boost[tags[i]]
            v.co = V(c) + (v.co - V(c)) * k
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.004, area_weight=0.0, scale_to_bounds=True)
    bpy.ops.object.mode_set(mode="OBJECT")
    for v, co in zip(mesh.vertices, orig):
        v.co = co


def metal_palette(palette):
    """The palette in grey: each colour its metal strength (0 for a plain colour). For a script's own node material:
    built again on this palette, it is the material's mask; name it in the material's "metal_mask_material"."""
    return {k: (getattr(c, "strength", 0.0),) * 3 for k, c in palette.items()}


def _metal_mask_material(mat):
    """The material in grey: its metal strength per colour (make_material, or its "metal_mask_material"), black for no
    metal."""
    if "metal_mask_material" in mat:
        return bpy.data.materials[mat["metal_mask_material"]]
    if "metal_mask" not in mat:
        return make_material("metal_mask_none", ("solid", "none"), {"none": (0.0, 0.0, 0.0)})
    spec, strengths = json.loads(mat["metal_mask"])
    return make_material(mat.name + "_metal_mask", spec, {c: (s, s, s) for c, s in strengths.items()})


def fill_black(obj, out, size, reach=6):
    """The bake paints a texel only where a face covers its middle: a UV island under a texel wide stays pure black, and
    its face shows so in the game (plan building-black-faces). Gives every such texel of a face the mean colour of its
    material's painted ones, and spreads it `reach` texels into the black round it, as the bake's margin. `out`: the bake,
    size x size x RGBA floats, any shape, no lit colour in it pure black. Changed in place; returns the texels filled."""
    import numpy as np

    px = np.asarray(out).reshape(size, size, -1)
    mesh = obj.data
    mesh.calc_loop_triangles()
    uv = np.array([d.uv for d in mesh.uv_layers.active.data])
    painted, holes = {}, {}
    for tri in mesh.loop_triangles:
        a, b, c = uv[list(tri.loops)] * size
        steps = min(4096, int(2 * max(np.abs(b - a).max(), np.abs(c - a).max(), np.abs(c - b).max())) + 2)
        across = min(steps, int(2 * abs((b - a)[0] * (c - a)[1] - (b - a)[1] * (c - a)[0]) / max(1e-6, max(
            np.linalg.norm(b - a), np.linalg.norm(c - a), np.linalg.norm(c - b)))) + 2)  # two points a texel of its height
        corner = [a, b, c]
        sides = [np.linalg.norm(corner[(k + 2) % 3] - corner[(k + 1) % 3]) for k in range(3)]
        k = int(np.argmax(sides))  # the corner over the longest side
        top, left, right = corner[k], corner[(k + 1) % 3], corner[(k + 2) % 3]
        t = np.linspace(0, 1, steps)[:, None, None]
        s = np.linspace(0, 1, across)[None, :, None]
        spots = ((left + (right - left) * t) * (1 - s) + top * s).reshape(-1, 2)
        at = np.unique(np.floor(np.clip(spots, 0, size - 1)).astype(int), axis=0)
        black = (px[at[:, 1], at[:, 0], :3] == 0).all(axis=1)
        if black.any():
            holes.setdefault(tri.material_index, []).append(at[black])
        if not black.all():
            painted.setdefault(tri.material_index, []).append(px[at[~black, 1], at[~black, 0], :3])
    done = np.zeros((size, size), bool)
    empty = (px[..., :3] == 0).all(axis=2)
    for index, spots in holes.items():
        if index not in painted:
            print("fill_black: no painted texel of", mesh.materials[index].name)
            continue
        for at in spots:
            px[at[:, 1], at[:, 0], :3] = np.concatenate(painted[index]).mean(axis=0)
            done[at[:, 1], at[:, 0]] = True
    filled = int(done.sum())
    for _ in range(reach):
        for axis, step in ((0, 1), (0, -1), (1, 1), (1, -1)):
            grown = np.roll(done, step, axis) & empty & ~done
            px[grown, :3] = np.roll(px[..., :3], step, axis)[grown]
            done |= grown
    return filled


def bake_texture(obj, out_path, size=1024, prefix="model", ao_distance=0.15):
    """Albedo x ambient occlusion to a PNG, RGB; RGBA when a material has metal (metal()): alpha 1 - metal strength."""
    import numpy as np

    scene = bpy.context.scene
    engine = scene.render.engine
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 64
    if scene.world is None:
        scene.world = bpy.data.worlds.new("World")
    scene.world.light_settings.distance = ao_distance

    col = bpy.data.images.new(prefix + "_bake_col", size, size, alpha=False)
    ao = bpy.data.images.new(prefix + "_bake_ao", size, size, alpha=False)
    for m in obj.data.materials:
        node = m.node_tree.nodes.get("bake_target") or m.node_tree.nodes.new("ShaderNodeTexImage")
        node.name = "bake_target"
        m.node_tree.nodes.active = node
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    for img, kind in ((col, "DIFFUSE"), (ao, "AO")):
        for m in obj.data.materials:
            m.node_tree.nodes["bake_target"].image = img
        kw = {"pass_filter": {"COLOR"}} if kind == "DIFFUSE" else {}
        bpy.ops.object.bake(type=kind, margin=6, use_clear=True, **kw)
    c = np.array(col.pixels[:]).reshape(-1, 4)
    a = np.array(ao.pixels[:]).reshape(-1, 4)[:, :1]
    out = c.copy()
    out[:, :3] = c[:, :3] * (0.45 + 0.55 * a)
    fill_black(obj, out, size)
    for m in obj.data.materials:
        m.node_tree.nodes.remove(m.node_tree.nodes["bake_target"])
    bpy.data.images.remove(col)
    bpy.data.images.remove(ao)
    tex = save_texture(prefix + "_tex", out, size, out_path, bake_metal_mask(obj, size, prefix))
    scene.render.engine = engine
    return tex


def relief(nt, *parts):
    """The material's relief for bake_normals (plan building-normal-maps): the sum of (height socket, metres) in a bump
    node that is not linked to the shader, so the colour bake stays as it was. Without a call the surface bakes smooth."""
    height = None
    for socket, metres in parts:
        n = nt.nodes.new("ShaderNodeMath")
        n.operation = "MULTIPLY_ADD"
        nt.links.new(socket, n.inputs[0])
        n.inputs[1].default_value = metres
        n.inputs[2].default_value = 0.0
        if height is not None:
            nt.links.new(height, n.inputs[2])
        height = n.outputs[0]
    bump = nt.nodes.new("ShaderNodeBump")
    bump.name = "relief"
    bump.inputs["Strength"].default_value = 1.0
    bump.inputs["Distance"].default_value = 1.0
    nt.links.new(height, bump.inputs["Height"])


def joints(nt, brick, width):
    """A height for relief() from a brick texture node: 1 on its bricks, 0 in the joints, their edges rounded over `width`
    metres (a joint as thin as the painted one is lost between two texels)."""
    n = nt.nodes.new("ShaderNodeTexBrick")
    n.offset = brick.offset
    for key in ("Scale", "Brick Width", "Row Height"):
        n.inputs[key].default_value = brick.inputs[key].default_value
    n.inputs["Mortar Size"].default_value = width
    n.inputs["Mortar Smooth"].default_value = 1.0
    nt.links.new(brick.inputs["Vector"].links[0].from_socket, n.inputs["Vector"])
    inv = nt.nodes.new("ShaderNodeMath")
    inv.operation = "SUBTRACT"
    inv.inputs[0].default_value = 1.0
    nt.links.new(n.outputs["Fac"], inv.inputs[1])
    return inv.outputs[0]


def row_steps(nt, uv, row):
    """A height for relief(): each row of `row` metres rises along v from 0 to 1, then drops (tiles lapped down a slope)."""
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(uv, sep.inputs[0])
    div = nt.nodes.new("ShaderNodeMath")
    div.operation = "DIVIDE"
    div.inputs[1].default_value = row
    nt.links.new(sep.outputs["Y"], div.inputs[0])
    fract = nt.nodes.new("ShaderNodeMath")
    fract.operation = "FRACT"
    nt.links.new(div.outputs[0], fract.inputs[0])
    return fract.outputs[0]


def along(nt, height, axis):
    """height for relief(), faded to nothing where the surface faces along `axis` ("x", "y", "z")."""
    coord = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(coord.outputs["Normal"], sep.inputs[0])
    size = nt.nodes.new("ShaderNodeMath")
    size.operation = "ABSOLUTE"
    nt.links.new(sep.outputs[axis.upper()], size.inputs[0])
    fade = nt.nodes.new("ShaderNodeMapRange")
    for key, value in (("From Min", 0.5), ("From Max", 0.8), ("To Min", 1.0), ("To Max", 0.0)):
        fade.inputs[key].default_value = value
    nt.links.new(size.outputs[0], fade.inputs["Value"])
    mul = nt.nodes.new("ShaderNodeMath")
    mul.operation = "MULTIPLY"
    nt.links.new(height, mul.inputs[0])
    nt.links.new(fade.outputs["Result"], mul.inputs[1])
    return mul.outputs[0]


def bake_normals(obj, out_path, size, prefix="model"):
    """The materials' relief() as a tangent-space normal map on obj's UVMap (u right, v up: the game's mappedNormal), an
    RGB PNG. The geometry's own shape is not in it: the mesh has that."""
    import numpy as np

    scene = bpy.context.scene
    engine = scene.render.engine
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 32
    img = bpy.data.images.new(prefix + "_bake_normal", size, size, alpha=False)
    img.colorspace_settings.name = "Non-Color"
    for m in obj.data.materials:
        nt = m.node_tree
        node = nt.nodes.new("ShaderNodeTexImage")
        node.name = "bake_target"
        node.image = img
        nt.nodes.active = node
        if "relief" in nt.nodes:
            nt.links.new(nt.nodes["relief"].outputs["Normal"], nt.nodes["Principled BSDF"].inputs["Normal"])
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.bake(type="NORMAL", normal_space="TANGENT", margin=6, use_clear=True)
    flat = np.array(img.pixels[:]).reshape(-1, 4)
    flat[flat[:, 2] < 0.05, :3] = (0.5, 0.5, 1.0)  # what no face covers
    img.pixels = flat.ravel().tolist()
    img.filepath_raw = out_path
    img.file_format = "PNG"
    img.save()
    for m in obj.data.materials:
        nt = m.node_tree
        nt.nodes.remove(nt.nodes["bake_target"])
        for link in list(nt.nodes["Principled BSDF"].inputs["Normal"].links):
            nt.links.remove(link)
    bpy.data.images.remove(img)
    scene.render.engine = engine


# The detail layers (plan building-detail-textures): number, the metres (or, for a pattern, the cells) a picture covers
# along u and v. The same table as src/render/detail.cpp and tools/textures/details.py.
DETAIL = {"wood": (1, (0.8, 1.6)), "plank": (2, (5, 1.6)), "brick": (3, (4, 8)), "header": (4, (5, 10)), "stone": (5, (0.8, 0.8)),
          "tile": (6, (4, 4)), "plaster": (7, (1.0, 1.0)), "rock": (8, (0.8, 0.8)),
          "paint": (9, (0.8, 1.6)),  # on wood, its grain faint through it
          "clay": (10, (0.8, 0.8)), "shingle": (11, (4, 4)), "straw": (12, (0.8, 1.2)), "turf": (13, (0.8, 0.8)), "cloth": (14, (0.4, 0.4)),
          "iron": (15, (0.8, 0.8))}  # iron: clay's picture, fainter
EDGE_REACH = 0.3  # a fieldstone's distance to its edge where the edge picture is white, in its Voronoi texture's units


def detail(mat, layer, axis=None, cell=None, joint=None, body=None, rows=None):
    """The material's tiling detail from close by (plan building-detail-textures), for detail_maps.py: a layer of DETAIL.
    cell: the size of a brick, shingle or tile (width, height) or a board's width, metres; axis: the grain's (wood), or the one the
    boards' seams step along (plank; None: the "pattern" uv's u); joint, body: the linear colours of the joints and of
    what lies between them; rows: shingles laid out by the object's x and y, their rows along this axis (None: by the "pattern" uv).
    A material without a call has none (glass, water)."""
    mat["detail"] = json.dumps({"layer": layer, "axis": axis, "cell": cell, "joint": joint, "body": body, "rows": rows})


def bake_edges(obj, out_path, size, prefix="model"):
    """The fieldstones' distance to their edges (the node named "edge" of their material) on obj's UVMap, a grey PNG: 0
    in the joint, white from EDGE_REACH on and on every other material. A distance stays sharp when it is stretched,
    a painted joint does not."""
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 16
    img = bpy.data.images.new(prefix + "_bake_edge", size, size, alpha=False)
    img.colorspace_settings.name = "Non-Color"
    for m in obj.data.materials:
        nt = m.node_tree
        node = nt.nodes.new("ShaderNodeTexImage")
        node.image = img
        nt.nodes.active = node
        glow = nt.nodes.new("ShaderNodeEmission")
        if "edge" in nt.nodes:
            div = nt.nodes.new("ShaderNodeMath")
            div.operation = "DIVIDE"
            div.inputs[1].default_value = EDGE_REACH
            nt.links.new(nt.nodes["edge"].outputs["Distance"], div.inputs[0])
            nt.links.new(div.outputs[0], glow.inputs["Color"])
        nt.links.new(glow.outputs[0], next(n for n in nt.nodes if n.type == "OUTPUT_MATERIAL").inputs["Surface"])
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.bake(type="EMIT", margin=6, use_clear=True)
    img.filepath_raw = out_path
    img.file_format = "PNG"
    img.save()


def bake_metal_mask(obj, size, prefix):
    """The metal strength per pixel (0..1, flat) of obj, the active and only selected object, baked with Cycles in a
    second pass over its materials in grey (_metal_mask_material); None when no material has metal."""
    import numpy as np

    if not any("metal_mask" in m or "metal_mask_material" in m for m in obj.data.materials):
        return None
    mask = bpy.data.images.new(prefix + "_bake_metal", size, size, alpha=False)
    mask.colorspace_settings.name = "Non-Color"
    mats = list(obj.data.materials)
    for i, m in enumerate(mats):
        g = _metal_mask_material(m)
        node = g.node_tree.nodes.get("bake_target") or g.node_tree.nodes.new("ShaderNodeTexImage")
        node.name = "bake_target"
        node.image = mask
        g.node_tree.nodes.active = node
        obj.data.materials[i] = g
    bpy.ops.object.bake(type="DIFFUSE", margin=6, use_clear=True, pass_filter={"COLOR"})
    for i, m in enumerate(mats):
        obj.data.materials[i] = m
    strength = np.array(mask.pixels[:]).reshape(-1, 4)[:, 0]
    bpy.data.images.remove(mask)
    return strength


def save_texture(name, pixels, size, out_path, metal=None):
    """Writes pixels (size x size x RGBA floats, any shape) to a PNG: RGB, or RGBA with alpha 1 - metal (bake_metal_mask)."""
    import numpy as np

    out = np.array(pixels, dtype=float).reshape(-1, 4)
    if metal is not None:
        out[:, 3] = 1.0 - metal
    tex = bpy.data.images.get(name)
    if tex is not None and (tex.depth == 32) != (metal is not None):
        bpy.data.images.remove(tex)
        tex = None
    tex = tex or bpy.data.images.new(name, size, size, alpha=metal is not None)
    tex.pixels = out.ravel().tolist()
    tex.filepath_raw = placed(out_path)
    tex.file_format = "PNG"
    tex.save()
    return tex


def use_baked_material(obj, tex):
    name = tex.name.replace("_tex", "") + "_baked"
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    nt = mat.node_tree
    img = nt.nodes.get("tex") or nt.nodes.new("ShaderNodeTexImage")
    img.name = "tex"
    img.image = tex
    nt.links.new(img.outputs["Color"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    obj.data.materials.clear()
    obj.data.materials.append(mat)
    obj.data.polygons.foreach_set("material_index", [0] * len(obj.data.polygons))


def clear_collection(name):
    """Empty (or create) the model collection so a rebuild replaces it."""
    coll = bpy.data.collections.get(name)
    if coll:
        for o in list(coll.objects):
            data = o.data
            bpy.data.objects.remove(o)
            if data and data.users == 0:
                (bpy.data.meshes if isinstance(data, bpy.types.Mesh) else bpy.data.armatures).remove(data)
    else:
        coll = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(coll)
    return coll



def rig_object(obj, rig):
    obj.parent = rig
    mod = obj.modifiers.new("Armature", "ARMATURE")
    mod.object = rig


def tri_count(obj):
    return sum(len(p.vertices) - 2 for p in obj.data.polygons)


def export_glb(obj, rig, base, clips, category, models_dir=None, keep=None, alpha_cutoff=None, material="cutout"):
    """The skinned .glb of plan skeletal-models: media/models/<category>/<base>.glb, every clip of clips
    ([(action_name, file_suffix, frame_count)], as export_files) a named animation (tools/blender/gltf_export.py);
    keep: the bones exported as joints, the others folded into them (gltf_export.fold_bones); alpha_cutoff: the
    texture's alpha cuts the mesh out (card hair, gltf_export.mask_material); material: "fur" for fur cards."""
    models_dir = models_dir or os.path.join(REPO, "media", "models", category)
    p = os.path.join(REPO, "tools", "blender", "gltf_export.py")
    g = {"__file__": p, "__name__": "gltf_export"}
    exec(open(p).read(), g)
    return g["export_glb"](obj, rig, clips, os.path.join(models_dir, base + ".glb"), keep, alpha_cutoff, material)


def export_files(obj, rig, base, clips, category, models_dir=None):
    """clips = [(action_name, file_suffix, frame_count)]. Writes media/models/<category>/<base><suffix>.md3."""
    models_dir = models_dir or os.path.join(REPO, "media", "models", category)
    p = os.path.join(REPO, "tools", "blender", "md3_export.py")
    g = {"__file__": p, "__name__": "md3_export"}
    exec(open(p).read(), g)
    for action, suffix, frames in clips:
        rig.animation_data.action = bpy.data.actions[action]
        g["export_md3"](obj, os.path.join(models_dir, base + suffix + ".md3"), 0, frames - 1)
    rig.animation_data.action = bpy.data.actions[clips[0][0]]
