"""The insides of the buildings (plan building-screen): the pictures behind the building screen, a scene a function
(SCENES), rendered with Cycles from a camera in the room. Not a model: nothing is exported. Run by tools/interiors.py:

    tools/render.sh -b --python tools/blender/models/interiors.py -- --out DIR [--only home_baltic] [--samples 256] [--scale 100]

In metres: x to the right, y into the room, z up; the camera stands near y = 0. No people (the portraits say who is
there). What matters stays in the middle 65 % of the width (a 4:3 window cuts the sides) and 70 % of the height (21:9);
at the bottom left lies the text box. The parts (log walls, beams, boards, floor, hearth, pots, lamp) are for every scene.
"""

import argparse
import math
import os
import random
import sys

import bpy
from mathutils import Matrix, noise
from mathutils import Vector as V

W, H = 1920, 1080
UP = V((0, 0, 1))


# ---------------------------------------------------------------- materials


class Nodes:
    """A material's node tree, its nodes made in one call each."""

    def __init__(self, name):
        self.mat = bpy.data.materials.new(name)
        self.nt = self.mat.node_tree
        self.bsdf = self.nt.nodes["Principled BSDF"]

    def add(self, kind, inputs=None, **attrs):
        n = self.nt.nodes.new("ShaderNode" + kind)
        for k, v in attrs.items():
            setattr(n, k, v)
        for k, v in (inputs or {}).items():
            if isinstance(v, bpy.types.NodeSocket):
                self.nt.links.new(v, n.inputs[k])
            else:
                n.inputs[k].default_value = v
        return n

    def coord(self, stretch=(1, 1, 1), kind="Object", jitter=True):
        """Object space scaled by `stretch`; `jitter`: another part of the noise for every object."""
        out = self.add("TexCoord").outputs[kind]
        if jitter:
            seed = self.add("ObjectInfo").outputs["Random"]
            out = self.add("VectorMath", {0: out, 1: self.add("Math", {0: seed, 1: 37.0}, operation="MULTIPLY").outputs[0]}).outputs[0]
        return self.add("Mapping", {"Vector": out, "Scale": stretch}).outputs[0]

    def noise(self, vector, scale, detail=6.0, rough=0.6, distortion=0.0):
        return self.add("TexNoise", {"Vector": vector, "Scale": scale, "Detail": detail, "Roughness": rough, "Distortion": distortion}).outputs[0]

    def ramp(self, fac, *stops):
        n = self.add("ValToRGB", {0: fac})
        e = n.color_ramp.elements
        while len(e) < len(stops):
            e.new(0.5)
        for el, (at, col) in zip(e, stops):
            el.position = at
            el.color = (*col, 1) if len(col) == 3 else col
        return n.outputs[0]

    def grey(self, fac, *stops):
        return self.ramp(fac, *[(at, (v,) * 3) for at, v in stops])

    def mix(self, fac, a, b, blend="MIX"):
        n = self.add("Mix", data_type="RGBA", blend_type=blend)
        for i, v in ((0, fac), (6, a), (7, b)):
            if isinstance(v, bpy.types.NodeSocket):
                self.nt.links.new(v, n.inputs[i])
            else:
                n.inputs[i].default_value = (*v, 1) if isinstance(v, tuple) and len(v) == 3 else v
        return n.outputs[2]

    def finish(self, colour, rough=0.8, *bumps):
        """`bumps`: (height, metres) each."""
        links = self.nt.links
        for key, v in (("Base Color", colour), ("Roughness", rough)):
            if isinstance(v, bpy.types.NodeSocket):
                links.new(v, self.bsdf.inputs[key])
            else:
                self.bsdf.inputs[key].default_value = (*v, 1) if isinstance(v, tuple) else v
        normal = None
        for height, depth in bumps:
            n = self.add("Bump", {"Height": height, "Distance": depth, "Strength": 1.0})
            if normal is not None:
                links.new(normal, n.inputs["Normal"])
            normal = n.outputs[0]
        if normal is not None:
            links.new(normal, self.bsdf.inputs["Normal"])
        return self.mat


def wood(name, dark, mid, pale, soot=0.0):
    """Hewn wood, its grain along the part's own x: fibres, long cracks, a knot here and there; every part a little
    lighter or darker. `soot`: how much blackens towards the roof."""
    n = Nodes(name)
    fibre = n.noise(n.coord((1.2, 22, 22)), 2.6, 8, 0.65, 0.25)
    broad = n.noise(n.coord((0.35, 3.5, 3.5)), 2.0, 4, 0.55, 0.8)
    crack = n.grey(n.noise(n.coord((0.5, 13, 13)), 1.7, 3, 0.5, 0.3), (0.485, 1.0), (0.5, 0.0), (0.515, 1.0))
    crack = n.mix(n.grey(broad, (0.45, 0.0), (0.6, 1.0)), (1.0, 1.0, 1.0), crack)
    knots = n.grey(n.add("TexVoronoi", {"Vector": n.coord((1.1, 3.0, 3.0)), "Scale": 1.0}).outputs[0], (0.03, 0.0), (0.13, 1.0))
    col = n.ramp(fibre, (0.25, dark), (0.5, mid), (0.78, pale))
    col = n.mix(1.0, col, n.grey(broad, (0.3, 0.62), (0.7, 1.15)), "MULTIPLY")
    col = n.mix(1.0, col, n.grey(n.add("ObjectInfo").outputs["Random"], (0.0, 0.72), (1.0, 1.2)), "MULTIPLY")
    col = n.mix(0.75, col, crack, "MULTIPLY")
    col = n.mix(0.7, col, knots, "MULTIPLY")
    if soot:
        z = n.add("SeparateXYZ", {0: n.add("NewGeometry").outputs["Position"]}).outputs[2]
        col = n.mix(n.add("MapRange", {0: z, 1: 1.7, 2: 3.4, 3: 0.0, 4: soot}).outputs[0], col, (0.012, 0.009, 0.007))
    return n.finish(col, n.grey(fibre, (0.3, 0.75), (0.7, 0.55)), (crack, 0.012), (fibre, 0.006))


def clay_floor():
    n = Nodes("clay_floor")
    at = n.coord(jitter=False)
    big, fine = n.noise(at, 0.8, 5, 0.6), n.noise(at, 14, 8, 0.7)
    col = n.ramp(big, (0.3, (0.085, 0.055, 0.035)), (0.7, (0.19, 0.13, 0.085)))
    col = n.mix(1.0, col, n.grey(fine, (0.3, 0.6), (0.7, 1.2)), "MULTIPLY")
    cracks = n.add("TexVoronoi", {"Vector": n.add("VectorMath", {0: at, 1: n.noise(at, 3.0)}).outputs[0], "Scale": 1.6}, feature="DISTANCE_TO_EDGE").outputs[0]
    cracks = n.grey(cracks, (0.0, 0.0), (0.018, 1.0))
    return n.finish(n.mix(0.45, col, cracks, "MULTIPLY"), 0.9, (cracks, 0.006), (fine, 0.012), (big, 0.05))


def rough_stuff(name, a, b, scale=6.0, bump=0.01, rough=0.9, fine=40.0):
    """Stone, plaster, bread, moss: two colours in blotches, a grain."""
    n = Nodes(name)
    at = n.coord()
    blotch, grain = n.noise(at, scale, 6, 0.65), n.noise(at, fine, 6, 0.7)
    col = n.mix(1.0, n.ramp(blotch, (0.32, a), (0.68, b)), n.grey(grain, (0.3, 0.7), (0.7, 1.15)), "MULTIPLY")
    return n.finish(col, rough, (blotch, bump * 1.5), (grain, bump * 0.4))


def cloth(name, col, second=None, bands=0.0, weave=260.0):
    """Woven cloth; `second`: a band of it every 1/`bands` metres along the part's x."""
    n = Nodes(name)
    at = n.coord(jitter=False)
    threads = n.add("TexWave", {"Vector": at, "Scale": weave / 6.28, "Distortion": 1.0}, bands_direction="X").outputs[1]
    out = n.mix(1.0, col, n.grey(n.noise(at, 9.0), (0.3, 0.7), (0.7, 1.15)), "MULTIPLY")
    if second:
        band = n.add("TexWave", {"Vector": at, "Scale": bands / 3.18, "Distortion": 0.0}, bands_direction="X").outputs[1]
        out = n.mix(n.grey(band, (0.60, 0.0), (0.64, 1.0)), out, second)
    out = n.mix(0.5, out, n.grey(threads, (0.0, 0.6), (1.0, 1.0)), "MULTIPLY")
    return n.finish(out, 0.95, (threads, 0.001))


def metal(name, col, rough=0.45):
    n = Nodes(name)
    wear = n.noise(n.coord(), 9.0, 6, 0.65)
    mat = n.finish(n.mix(1.0, col, n.grey(wear, (0.3, 0.45), (0.7, 1.2)), "MULTIPLY"), n.grey(wear, (0.3, 0.75), (0.7, rough)), (wear, 0.004))
    n.bsdf.inputs["Metallic"].default_value = 0.85
    return mat


def glow(name, col, strength):
    n = Nodes(name)
    n.bsdf.inputs["Emission Color"].default_value = (*col, 1)
    n.bsdf.inputs["Emission Strength"].default_value = strength
    n.bsdf.inputs["Base Color"].default_value = (*col, 1)
    return n.mat


def flame_material(strength):
    """White-yellow at the foot, orange and clear at the tips and edges."""
    n = Nodes("flame")
    h = n.add("SeparateXYZ", {0: n.add("TexCoord").outputs["Generated"]}).outputs[2]
    col = n.ramp(h, (0.0, (1.0, 0.62, 0.22)), (0.4, (1.0, 0.38, 0.07)), (1.0, (0.9, 0.12, 0.01)))
    edge = n.grey(n.add("LayerWeight", {"Blend": 0.35}).outputs[1], (0.25, 1.0), (0.8, 0.0))
    alpha = n.mix(1.0, edge, n.grey(h, (0.0, 0.5), (0.15, 0.95), (1.0, 0.0)), "MULTIPLY")
    emit = n.add("Emission", {"Color": col, "Strength": strength})
    out = n.add("MixShader", {0: alpha, 1: n.add("BsdfTransparent").outputs[0], 2: emit.outputs[0]})
    n.nt.links.new(out.outputs[0], n.nt.nodes["Material Output"].inputs["Surface"])
    return n.mat


def baltic_materials():
    return {
        "log": wood("log", (0.10, 0.050, 0.022), (0.27, 0.150, 0.070), (0.42, 0.26, 0.13), soot=0.75),
        "beam": wood("beam", (0.050, 0.026, 0.013), (0.135, 0.072, 0.034), (0.24, 0.14, 0.07), soot=0.6),
        "board": wood("board", (0.12, 0.060, 0.026), (0.30, 0.170, 0.080), (0.47, 0.30, 0.15)),
        "pale": wood("pale", (0.24, 0.14, 0.065), (0.46, 0.30, 0.15), (0.62, 0.45, 0.26)),
        "moss": rough_stuff("moss", (0.045, 0.042, 0.018), (0.13, 0.11, 0.05), 20, 0.02),
        "floor": clay_floor(),
        "stone": rough_stuff("stone", (0.12, 0.105, 0.09), (0.30, 0.27, 0.23), 5, 0.02),
        "stone_red": rough_stuff("stone_red", (0.17, 0.085, 0.06), (0.32, 0.19, 0.14), 6, 0.02),
        "clay": rough_stuff("clay", (0.20, 0.085, 0.042), (0.36, 0.17, 0.085), 8, 0.003, 0.7),
        "clay_dark": rough_stuff("clay_dark", (0.035, 0.028, 0.024), (0.11, 0.085, 0.068), 8, 0.003, 0.55),
        "bread": rough_stuff("bread", (0.10, 0.040, 0.014), (0.27, 0.125, 0.045), 12, 0.012, 0.8),
        "straw": rough_stuff("straw", (0.34, 0.23, 0.08), (0.58, 0.43, 0.18), 30, 0.001),
        "flax": rough_stuff("flax", (0.42, 0.33, 0.18), (0.66, 0.55, 0.34), 30, 0.004),
        "herb": rough_stuff("herb", (0.055, 0.075, 0.022), (0.17, 0.19, 0.07), 30, 0.004),
        "herb_dry": rough_stuff("herb_dry", (0.13, 0.085, 0.030), (0.32, 0.22, 0.09), 30, 0.004),
        "yarrow": rough_stuff("yarrow", (0.45, 0.33, 0.08), (0.72, 0.56, 0.20), 30, 0.004),
        "onion": rough_stuff("onion", (0.36, 0.13, 0.035), (0.60, 0.29, 0.09), 9, 0.002, 0.4),
        "linen": cloth("linen", (0.56, 0.49, 0.37), (0.36, 0.040, 0.026), 5.0),
        "wool": cloth("wool", (0.23, 0.045, 0.030), (0.52, 0.42, 0.26), 3.2, 180),
        "fur": rough_stuff("fur", (0.06, 0.034, 0.018), (0.21, 0.125, 0.065), 7, 0.03, 1.0, 90),
        "iron": metal("iron", (0.10, 0.095, 0.09)),
        "ember": glow("ember", (1.0, 0.16, 0.02), 7.0),
        "flame": flame_material(16.0),
        "candle": rough_stuff("candle", (0.55, 0.42, 0.20), (0.72, 0.58, 0.32), 5, 0.002, 0.5),
        "sky": glow("sky", (0.62, 0.78, 1.0), 5.0),
    }


# ---------------------------------------------------------------- parts


def mesh(name, verts, faces, mat, smooth=True, matrix=None, bevel=0.0):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], faces)
    me.validate()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat)
    if smooth:
        me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    if matrix is not None:
        ob.matrix_world = matrix
    if bevel:
        m = ob.modifiers.new("bevel", "BEVEL")
        m.width, m.segments = bevel, 2
        m.harden_normals = True
    return ob


def frame_of(p0, p1, up=UP):
    """The matrix of a part from p0 to p1: x along it, z as near `up` as it gets, the origin in its middle."""
    x = (V(p1) - V(p0)).normalized()
    if abs(x.dot(up)) > 0.98:
        up = V((0, 1, 0))
    y = up.cross(x).normalized()
    m = Matrix((x, y, x.cross(y))).transposed().to_4x4()
    m.translation = (V(p0) + V(p1)) / 2
    return m


def beam(p0, p1, w, h, mat, up=UP, wear=0.006, bevel=0.012):
    """A hewn beam or a board from p0 to p1, w wide and h high (towards `up`), its faces a little uneven."""
    length = (V(p1) - V(p0)).length
    n = max(1, round(length / 0.12))
    verts, faces = [], []
    seed = V((random.random() * 50, random.random() * 50, 0))
    for i in range(n + 1):
        x = -length / 2 + length * i / n
        for y, z in ((-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (-w / 2, h / 2)):
            d = noise.noise_vector(V((x * 2.2, y * 9, z * 9)) + seed) * wear
            verts.append((x, y + d.y, z + d.z))
    for i in range(n):
        for j in range(4):
            faces.append([i * 4 + j, i * 4 + (j + 1) % 4, i * 4 + 4 + (j + 1) % 4, i * 4 + 4 + j])
    faces += [[3, 2, 1, 0], [n * 4 + j for j in range(4)]]
    faces = [f[::-1] for f in faces]
    return mesh("beam", verts, faces, mat, smooth=False, matrix=frame_of(p0, p1, up), bevel=min(bevel, w / 4, h / 4))


def log(p0, p1, r, mat):
    """A round log, no two alike."""
    length = (V(p1) - V(p0)).length
    n, k = max(2, round(length / 0.09)), 22
    seed = V((random.random() * 90, 0, 0))
    verts, faces = [], []
    for i in range(n + 1):
        x = -length / 2 + length * i / n
        for j in range(k):
            a = 2 * math.pi * j / k
            c, s = math.cos(a), math.sin(a)
            rr = r * (1 + 0.07 * noise.noise(V((x * 0.9, c * 0.9, s * 0.9)) + seed) + 0.035 * noise.noise(V((x * 4, c * 3, s * 3)) + seed))
            verts.append((x, rr * c, rr * s))
    for i in range(n):
        for j in range(k):
            faces.append([i * k + j, i * k + k + j, i * k + k + (j + 1) % k, i * k + (j + 1) % k][::-1])
    faces += [list(range(k))[::-1], [n * k + j for j in range(k)]]
    return mesh("log", verts, faces, mat, matrix=frame_of(p0, p1))


def log_wall(M, p0, p1, height, holes=(), r=0.135):
    """Logs from p0 to p1 one on the other, moss between; holes: (from, to along it, foot, top)."""
    p0, p1 = V(p0), V(p1)
    along, length = (p1 - p0).normalized(), (p1 - p0).length
    step, z, row = r * 1.86, r, 0
    while z < height:
        cuts = sorted((a, b) for a, b, lo, hi in holes if lo - r * 0.6 < z < hi + r * 0.6)
        at = 0.0
        for a, b in [*cuts, (length, None)]:
            if a - at > 0.05:
                q0, q1 = p0 + along * at + UP * z, p0 + along * a + UP * z
                log(q0, q1, r * random.uniform(0.97, 1.03), M["log"])
                log(q0 + UP * step / 2, q1 + UP * step / 2, r * 0.62, M["moss"])
            at = b if b is not None else at
        z += step
        row += 1


def lathe(profile, at, mat, k=40, wobble=0.0, tilt=None):
    """A turned or thrown thing: (radius, height) from its foot up, round its axis at `at`."""
    verts, faces = [], []
    seed = V((random.random() * 50, 0, 0))
    for r, z in profile:
        for j in range(k):
            a = 2 * math.pi * j / k
            rr = r * (1 + wobble * noise.noise(V((math.cos(a), math.sin(a), z * 4)) + seed))
            verts.append((rr * math.cos(a), rr * math.sin(a), z))
    for i in range(len(profile) - 1):
        for j in range(k):
            faces.append([i * k + j, i * k + (j + 1) % k, i * k + k + (j + 1) % k, i * k + k + j])
    m = Matrix.Translation(V(at))
    if tilt is not None:
        m = m @ tilt.to_4x4()
    ob = mesh("lathe", verts, faces, mat, matrix=m)
    ob.modifiers.new("smooth", "SUBSURF").render_levels = 1
    return ob


def pot(at, r, h, mat):
    t = 0.12 * r
    return lathe([(0.001, 0), (0.55 * r, 0), (0.62 * r, 0.02 * h), (0.95 * r, 0.35 * h), (r, 0.52 * h), (0.86 * r, 0.76 * h), (0.62 * r, 0.9 * h),
                  (0.72 * r, h), (0.72 * r - t, h), (0.55 * r, 0.9 * h), (0.85 * r - t, 0.7 * h), (0.6 * r, 0.1 * h), (0.001, 0.08 * h)], at, mat, wobble=0.02)


def bowl(at, r, h, mat, fill=None):
    lathe([(0.001, 0), (0.45 * r, 0), (0.5 * r, 0.08 * h), (0.9 * r, 0.6 * h), (r, h), (0.93 * r, h), (0.82 * r, 0.62 * h), (0.4 * r, 0.16 * h), (0.001, 0.14 * h)],
          at, mat, wobble=0.015)
    if fill:
        lathe([(0.84 * r, 0.7 * h), (0.5 * r, 0.76 * h), (0.001, 0.78 * h)], at, fill, wobble=0.04)


def jug(at, r, h, mat, turn=0.0):
    lathe([(0.001, 0), (0.7 * r, 0), (0.95 * r, 0.2 * h), (r, 0.4 * h), (0.75 * r, 0.7 * h), (0.5 * r, 0.84 * h), (0.6 * r, h), (0.5 * r, h), (0.4 * r, 0.84 * h),
           (0.6 * r, 0.6 * h), (0.001, 0.5 * h)], at, mat, wobble=0.015)
    out = V((math.cos(turn), math.sin(turn), 0))
    rope([V(at) + out * a * r + UP * b * h for a, b in ((0.52, 0.92), (1.05, 0.9), (1.3, 0.68), (1.15, 0.46), (0.92, 0.38))], 0.12 * r, mat)


def rope(points, r, mat):
    """A bent round thing through the points: a rope, a handle, a hook, a stalk."""
    cu = bpy.data.curves.new("rope", "CURVE")
    cu.dimensions, cu.bevel_depth, cu.bevel_resolution, cu.resolution_u = "3D", r, 3, 6
    sp = cu.splines.new("BEZIER")
    sp.bezier_points.add(len(points) - 1)
    for bp, p in zip(sp.bezier_points, points):
        bp.co = V(p)
        bp.handle_left_type = bp.handle_right_type = "AUTO"
    cu.use_fill_caps = True
    ob = bpy.data.objects.new("rope", cu)
    cu.materials.append(mat)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def stone(at, size, mat, amp=0.24):
    import bmesh

    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=4, radius=1.0)
    seed = V((random.random() * 90, random.random() * 90, 0))
    for v in bm.verts:
        p = v.co.copy()
        v.co = p * (1 + amp * noise.noise(p * 1.1 + seed) + 0.06 * noise.noise(p * 3.5 + seed))
    me = bpy.data.meshes.new("stone")
    bm.to_mesh(me)
    bm.free()
    me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    me.materials.append(mat)
    ob = bpy.data.objects.new("stone", me)
    ob.matrix_world = Matrix.LocRotScale(V(at), Matrix.Rotation(random.uniform(0, 6.3), 3, "Z").to_quaternion(), V(size))
    bpy.context.scene.collection.objects.link(ob)
    return ob


def strands(name, roots, mat, thick):
    """Many thin straws or hairs in one object: (from, to) each."""
    cu = bpy.data.curves.new(name, "CURVE")
    cu.dimensions, cu.bevel_depth, cu.bevel_resolution = "3D", thick, 1
    for a, b in roots:
        sp = cu.splines.new("POLY")
        sp.points.add(2)
        mid = (V(a) + V(b)) / 2 + V((random.uniform(-1, 1), random.uniform(-1, 1), random.uniform(-0.3, 0.6))) * (V(b) - V(a)).length * 0.07
        for p, q in zip(sp.points, (a, mid, b)):
            p.co = (*q, 1)
    ob = bpy.data.objects.new(name, cu)
    cu.materials.append(mat)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def straw_on(mat, x0, x1, y0, y1, count, z=0.012):
    out = []
    for _ in range(count):
        x, y = random.uniform(x0, x1), random.uniform(y0, y1)
        a, ln = random.uniform(0, math.pi), random.uniform(0.05, 0.22)
        d = V((math.cos(a), math.sin(a), 0)) * ln
        p = V((x, y, z + random.uniform(-0.004, 0.012)))
        out.append((p, p + d + UP * random.uniform(-0.004, 0.02)))
    strands("straw", out, mat, 0.0022)


def bundle(at, length, spread, stalk, head, tie, count=70, heads=2):
    """Herbs hung to dry, heads down: tied stalks, leaves or flowers at their ends."""
    at = V(at)
    lines, tips = [], []
    for _ in range(count):
        a, q = random.uniform(0, 6.3), math.sqrt(random.random())
        out = V((math.cos(a), math.sin(a), 0)) * q
        tip = at + out * spread - UP * length * random.uniform(0.8, 1.0)
        lines += [(at + out * 0.02, tip), (at + out * 0.02, at - out * 0.05 + UP * 0.09)]
        tips.append(tip)
    strands("stalks", lines, stalk, 0.0024)
    leaves = []
    for t in tips:
        for _ in range(heads * 5):
            p = t + V((random.gauss(0, 0.018), random.gauss(0, 0.018), random.uniform(-0.03, length * 0.45)))
            leaves.append((p, p + V((random.gauss(0, 0.02), random.gauss(0, 0.02), random.uniform(-0.035, 0.0)))))
    strands("heads", leaves, head, 0.0055)
    lathe([(0.026, -0.018), (0.031, 0), (0.026, 0.018)], at - UP * 0.01, tie)


def draped(name, corners, mat, folds=0.03, hang=0.0, k=60):
    """A cloth between four corners (along its x first), folded; hang: how far its far edge falls."""
    a, b, c, d = (V(p) for p in corners)
    normal = (b - a).cross(d - a).normalized()
    verts, faces = [], []
    seed = V((random.random() * 50, 0, 0))
    m = frame_of(a, b, normal)
    inv = m.inverted()
    for i in range(k + 1):
        for j in range(k + 1):
            u, v = i / k, j / k
            p = (a * (1 - u) + b * u) * (1 - v) + (d * (1 - u) + c * u) * v
            p = p + normal * folds * (noise.noise(V((u * 5, v * 1.4, 0)) + seed) + 0.4 * noise.noise(V((u * 13, v * 4, 3)) + seed)) - UP * hang * v * v
            verts.append(inv @ p)
    for i in range(k):
        for j in range(k):
            o = i * (k + 1) + j
            faces.append([o, o + k + 1, o + k + 2, o + 1])
    ob = mesh(name, verts, faces, mat, matrix=m)
    s = ob.modifiers.new("thick", "SOLIDIFY")
    s.thickness = 0.006
    return ob


def flame(at, h, r, mat, lean=(0.0, 0.0)):
    k, rings = 20, 16
    verts, faces = [], []
    seed = V((random.random() * 50, 0, 0))
    for i in range(rings + 1):
        t = i / rings
        rr = r * (math.sin(math.pi * min(1.0, t * 1.25 + 0.12)) ** 0.8 if t < 0.7 else 0.0) if t < 0.62 else r * 0.75 * ((1 - t) / 0.38) ** 1.2
        d = noise.noise_vector(V((0, 0, t * 2.4)) + seed) * r * 1.1 * t
        for j in range(k):
            a = 2 * math.pi * j / k
            verts.append((max(rr, 0.001) * math.cos(a) + d.x + lean[0] * t, max(rr, 0.001) * math.sin(a) + d.y + lean[1] * t, h * t))
    for i in range(rings):
        for j in range(k):
            faces.append([i * k + j, i * k + (j + 1) % k, i * k + k + (j + 1) % k, i * k + k + j])
    ob = mesh("flame", verts, faces, mat, matrix=Matrix.Translation(V(at)))
    ob.visible_shadow = False
    return ob


def light(kind, at, energy, colour, size=0.1, target=None, spread=None):
    ld = bpy.data.lights.new(kind.lower(), kind)
    ld.energy, ld.color = energy, colour
    if kind == "AREA":
        ld.size = size
    elif kind == "SUN":
        ld.angle = size
    else:
        ld.shadow_soft_size = size
    if spread is not None and kind == "SPOT":
        ld.spot_size = spread
    ob = bpy.data.objects.new(kind.lower(), ld)
    ob.location = V(at)
    if target is not None:
        ob.rotation_euler = (V(target) - V(at)).to_track_quat("-Z", "Y").to_euler()
    ob.visible_camera = False
    bpy.context.scene.collection.objects.link(ob)
    return ob


def bench(M, x0, x1, y, depth, z, mat="board", axis="x"):
    """A plank bench along x (or y, its ends then x0 and x1 and `y` its x)."""
    p = (lambda a, b, c: (a, b, c)) if axis == "x" else (lambda a, b, c: (b, a, c))
    beam(p(x0, y, z), p(x1, y, z), depth, 0.055, M[mat])
    for x in (x0 + 0.22, x1 - 0.22):
        for s in (-1, 1):
            beam(p(x, y + s * depth * 0.3, z - 0.02), p(x + 0.03, y + s * depth * 0.42, 0), 0.055, 0.055, M["beam"])


def table(M, c, w, d, h):
    """A board table on trestles, its length w along x."""
    x, y = c
    n = 4
    for i in range(n):
        yy = y - d / 2 + d / n * (i + 0.5)
        beam((x - w / 2 + random.uniform(-0.02, 0.02), yy, h - 0.025), (x + w / 2 + random.uniform(-0.02, 0.02), yy, h - 0.025), d / n - 0.006, 0.05, M["board"])
    for s in (-1, 1):
        xx = x + s * (w / 2 - 0.28)
        beam((xx, y - d / 2 + 0.05, h - 0.09), (xx, y + d / 2 - 0.05, h - 0.09), 0.09, 0.08, M["beam"])
        for t in (-1, 1):
            beam((xx, y + t * 0.12, h - 0.12), (xx, y + t * (d / 2 - 0.04), 0.0), 0.08, 0.07, M["beam"], up=V((1, 0, 0)))
    beam((x - w / 2 + 0.28, y, 0.24), (x + w / 2 - 0.28, y, 0.24), 0.05, 0.09, M["beam"])


def barrel(M, at, r, h, lid=True):
    n = 18
    x, y, z0 = at
    for i in range(n):
        a = 2 * math.pi * (i + 0.5) / n
        out, side = V((math.cos(a), math.sin(a), 0)), V((-math.sin(a), math.cos(a), 0))
        verts, faces = [], []
        for t in range(9):
            u = t / 8
            rr = r * (0.86 + 0.14 * math.sin(math.pi * u))
            w = math.tan(math.pi / n) * rr * 0.985
            for dr, sw in ((0, -1), (0, 1), (-0.022, 1), (-0.022, -1)):
                p = out * (rr + dr) + side * w * sw * (1 + dr / rr)
                verts.append((h * u, *(Matrix.Rotation(-a, 3, "Z") @ p).xy))
        for t in range(8):
            for j in range(4):
                faces.append([t * 4 + j, t * 4 + (j + 1) % 4, t * 4 + 4 + (j + 1) % 4, t * 4 + 4 + j])
        faces += [[3, 2, 1, 0], [32, 33, 34, 35]]
        m = Matrix((UP, out, side)).transposed().to_4x4()
        m.translation = V((x, y, z0))
        mesh("stave", verts, faces, M["board"], matrix=m, bevel=0.003, smooth=False)
    for u in (0.1, 0.3, 0.7, 0.9):
        rr = r * (0.86 + 0.14 * math.sin(math.pi * u)) + 0.004
        lathe([(rr, h * u - 0.018), (rr + 0.006, h * u - 0.018), (rr + 0.006, h * u + 0.018), (rr, h * u + 0.018)], (x, y, z0), M["iron"])
    if lid:
        for i in range(5):
            q = (i - 2) * r * 0.35
            ln = math.sqrt(max(0.01, (r * 0.86) ** 2 - q * q))
            beam((x - ln, y + q, z0 + h - 0.03), (x + ln, y + q, z0 + h - 0.03), r * 0.34, 0.03, M["pale"])


def window(M, c, w, h, wall_y):
    """A small window in the back wall: the bright sky behind, a frame, a cross bar, a deep sill."""
    x, z = c
    sky = mesh("sky", [(x - w, wall_y + 0.45, z - h), (x + w, wall_y + 0.45, z - h), (x + w, wall_y + 0.45, z + h), (x - w, wall_y + 0.45, z + h)], [[0, 1, 2, 3]], M["sky"])
    sky.visible_shadow = False  # the sun shines through it
    for s in (-1, 1):
        beam((x + s * (w / 2 + 0.03), wall_y, z - h / 2 - 0.05), (x + s * (w / 2 + 0.03), wall_y, z + h / 2 + 0.05), 0.07, 0.34, M["beam"], up=V((0, 1, 0)))
        beam((x - w / 2 - 0.12, wall_y - 0.02, z + s * (h / 2 + 0.04)), (x + w / 2 + 0.12, wall_y - 0.02, z + s * (h / 2 + 0.04)), 0.40, 0.07, M["beam"])
    beam((x, wall_y, z - h / 2), (x, wall_y, z + h / 2), 0.035, 0.04, M["beam"], up=V((0, 1, 0)))
    beam((x - w / 2, wall_y, z), (x + w / 2, wall_y, z), 0.04, 0.035, M["beam"])


def hearth(M, at, r):
    """An open hearth: a ring of field stones round a bed of ash and embers, burning logs."""
    x, y = at
    for ring, count, size in ((0, 13, 0.15), (1, 11, 0.13)):
        for i in range(count):
            a = 2 * math.pi * (i + ring * 0.5) / count + random.uniform(-0.06, 0.06)
            rr = r * (1.0 - 0.06 * ring)
            s = size * random.uniform(0.85, 1.15)
            stone((x + rr * math.cos(a), y + rr * math.sin(a), 0.09 + ring * 0.17), (s * 1.15, s, s * 0.85), M[random.choice(["stone", "stone", "stone_red"])])
    lathe([(r * 0.95, 0.10), (r * 0.6, 0.15), (0.001, 0.19)], (x, y, 0), M["clay_dark"], wobble=0.1)
    for _ in range(70):
        a, q = random.uniform(0, 6.3), r * 0.55 * math.sqrt(random.random())
        s = random.uniform(0.012, 0.034)
        stone((x + q * math.cos(a), y + q * math.sin(a), 0.185), (s, s, s * 0.8), M["ember"] if random.random() < 0.6 else M["clay_dark"])
    for a in (0.3, 1.5, 2.6, 4.0, 5.2):
        d = V((math.cos(a), math.sin(a), 0))
        log(V((x, y, 0.40)) + d * 0.04, V((x, y, 0.17)) + d * r * 0.72, 0.045, M["beam"])
    for i in range(11):
        a, q = random.uniform(0, 6.3), r * 0.30 * math.sqrt(random.random())
        flame((x + q * math.cos(a), y + q * math.sin(a), 0.2), random.uniform(0.24, 0.52), random.uniform(0.05, 0.095), M["flame"], (random.uniform(-0.05, 0.05), 0))


def cauldron(M, at, r, top):
    """An iron cauldron on a chain from `top`."""
    x, y, z = at
    lathe([(0.001, 0), (0.5 * r, 0.03 * r), (0.92 * r, 0.5 * r), (r, 0.95 * r), (0.88 * r, 1.4 * r), (0.98 * r, 1.55 * r), (0.9 * r, 1.55 * r), (0.8 * r, 1.4 * r),
           (0.88 * r, 1.0 * r), (0.001, 0.95 * r)], at, M["iron"])
    rim = z + 1.5 * r
    rope([(x - 0.95 * r, y, rim), (x - 0.7 * r, y, rim + 0.6 * r), (x, y, rim + 0.95 * r), (x + 0.7 * r, y, rim + 0.6 * r), (x + 0.95 * r, y, rim)], 0.010, M["iron"])
    zz, i = rim + 0.95 * r, 0
    while zz < top:
        ring = lathe([(0.017, -0.004), (0.022, 0), (0.017, 0.004), (0.012, 0), (0.017, -0.004)], (x, y, zz + 0.025), M["iron"], k=16)
        ring.matrix_world = Matrix.Translation(V((x, y, zz + 0.025))) @ Matrix.Rotation(math.pi / 2 * (i % 2), 4, "Z") @ Matrix.Rotation(math.pi / 2, 4, "X") @ Matrix.Diagonal((1, 1.7, 1, 1))
        zz, i = zz + 0.05, i + 1


def candle(M, at, h=0.16):
    x, y, z = at
    lathe([(0.001, 0), (0.06, 0), (0.065, 0.012), (0.02, 0.018), (0.024, 0.05), (0.018, 0.05), (0.001, 0.03)], at, M["iron"])
    lathe([(0.016, 0.03), (0.015, h * 0.8), (0.013, h), (0.001, h - 0.004)], at, M["candle"], wobble=0.05)
    flame((x, y, z + h), 0.055, 0.009, M["flame"])
    light("POINT", (x, y, z + h + 0.04), 5, (1.0, 0.55, 0.22), 0.012)


# ---------------------------------------------------------------- the scenes


def home_baltic():
    """A Baltic log house: a clay floor, an open hearth under a smoke-black roof, a table laid for the house, a long bench,
    herbs and flax drying on the tie beams, a woven red band on the wall. Warm brown wood, neither new nor old."""
    random.seed(11)
    M = baltic_materials()
    X, Y, Z = 3.5, 5.6, 2.35  # half the width, the back wall, the walls' height
    mesh("floor", [(-5, -2, 0), (5, -2, 0), (5, 7, 0), (-5, 7, 0)], [[0, 1, 2, 3]], M["floor"])
    straw_on(M["straw"], -X, X, 0.6, Y, 1500)
    win = (-0.95, 1.52, 0.62, 0.56)  # x, z, w, h
    log_wall(M, (-X - 0.3, Y, 0), (X + 0.3, Y, 0), Z + 0.1, [(win[0] - win[2] / 2 + X + 0.3, win[0] + win[2] / 2 + X + 0.3, win[1] - win[3] / 2, win[1] + win[3] / 2)])
    log_wall(M, (-X, -1.5, 0.12), (-X, Y + 0.3, 0.12), Z)
    log_wall(M, (X, -1.5, 0.12), (X, Y + 0.3, 0.12), Z)
    window(M, win[:2], win[2], win[3], Y)
    # the roof: tie beams, rafters, boards black with smoke; the gable's logs
    for y in (1.75, 3.35, 4.95):
        beam((-X - 0.2, y, Z + 0.05), (X + 0.2, y, Z + 0.05), 0.19, 0.21, M["beam"], bevel=0.025)
        for s in (-1, 1):
            beam((s * (X + 0.2), y, Z + 0.1), (0, y, Z + 2.9), 0.13, 0.15, M["beam"])
    for s in (-1, 1):
        for i in range(13):
            t = (i + 0.5) / 13
            p = V((s * (X + 0.25) * (1 - t), 0, Z + 0.22 + 2.9 * t))
            beam(p + V((0, -1.5, 0)), p + V((0, Y + 0.4, 0)), 0.33, 0.03, M["beam"], up=V((s * 0.63, 0, 0.77)))
    z = Z + 0.35
    while z < Z + 2.7:
        half = (X + 0.2) * (1 - (z - Z) / 2.95)
        log((-half, Y, z), (half, Y, z), 0.135, M["log"])
        z += 0.25

    # the hearth, right of the middle, its cauldron from the beam
    hx, hy = 1.12, 3.55
    hearth(M, (hx, hy), 0.55)
    cauldron(M, (hx, hy - 0.02, 0.74), 0.21, Z)
    for i in range(9):  # firewood by it
        x, zz = 2.35 + 0.13 * (i % 4) + 0.06 * (i // 4), 0.07 + 0.115 * (i // 4)
        log((x, 3.2 + random.uniform(-0.03, 0.03), zz), (x + 0.02, 3.72, zz), 0.058, M["log"])

    # the table, left of the middle, and its benches
    tx, ty, th = -1.0, 3.35, 0.78
    table(M, (tx, ty), 1.75, 0.78, th)
    bench(M, tx - 0.95, tx + 0.85, ty - 0.72, 0.28, 0.46)
    draped("runner", [(tx - 0.88, ty - 0.17, th + 0.006), (tx + 0.88, ty - 0.17, th + 0.006), (tx + 0.88, ty + 0.17, th + 0.006), (tx - 0.88, ty + 0.17, th + 0.006)],
           M["linen"], folds=0.006)
    lathe([(0.001, 0), (0.12, 0.0), (0.158, 0.035), (0.14, 0.085), (0.08, 0.115), (0.001, 0.122)], (tx + 0.18, ty + 0.02, th + 0.02), M["bread"], wobble=0.07)
    bowl((tx - 0.45, ty - 0.2, th + 0.01), 0.105, 0.075, M["pale"], M["bread"])
    bowl((tx + 0.55, ty - 0.18, th + 0.01), 0.105, 0.075, M["pale"], M["yarrow"])
    bowl((tx - 0.52, ty + 0.24, th + 0.01), 0.10, 0.07, M["clay"])
    jug((tx - 0.14, ty + 0.12, th + 0.01), 0.085, 0.25, M["clay"], 2.6)
    candle(M, (tx + 0.55, ty + 0.17, th + 0.01))
    beam((tx + 0.02, ty - 0.22, th + 0.016), (tx + 0.25, ty - 0.26, th + 0.016), 0.022, 0.004, M["iron"], up=UP, bevel=0.001)

    # the back wall: a long bench with a chest and pots, a shelf, the woven band
    bench(M, -2.9, 0.62, Y - 0.38, 0.42, 0.45, "board")
    beam((0.55, Y - 0.27, 1.55), (2.75, Y - 0.27, 1.55), 0.27, 0.045, M["board"])
    for x in (0.8, 1.65, 2.5):
        beam((x, Y - 0.12, 1.33), (x, Y - 0.36, 1.52), 0.05, 0.05, M["beam"])
    for x, r, h, m in ((0.76, 0.10, 0.20, "clay"), (1.02, 0.085, 0.26, "clay_dark"), (1.30, 0.12, 0.19, "clay"), (1.95, 0.105, 0.23, "clay_dark"), (2.22, 0.085, 0.15, "clay"), (2.5, 0.11, 0.24, "clay")):
        pot((x, Y - 0.27, 1.575), r, h, M[m])
    bowl((1.63, Y - 0.27, 1.575), 0.12, 0.08, M["pale"])
    bowl((1.63, Y - 0.27, 1.615), 0.115, 0.08, M["pale"])
    for x, r, h in ((0.95, 0.07, 0.13), (1.25, 0.06, 0.11), (2.1, 0.07, 0.14), (2.38, 0.055, 0.1)):  # cups and ladles on pegs under it
        rope([(x, Y - 0.15, 1.42), (x, Y - 0.24, 1.40), (x, Y - 0.25, 1.36)], 0.008, M["beam"])
        rope([(x, Y - 0.25, 1.38), (x + 0.005, Y - 0.24, 1.2), (x, Y - 0.23, 1.06)], 0.009, M["pale"])
        lathe([(0.001, 0), (0.7 * r, 0.1 * r), (r, 0.6 * r), (0.9 * r, 0.6 * r), (0.001, 0.2 * r)], (x, Y - 0.23, 1.0), M["pale"], tilt=Matrix.Rotation(1.2, 3, "X"))
    draped("band", [(-2.62, Y - 0.17, 2.12), (-1.62, Y - 0.17, 2.12), (-1.62, Y - 0.16, 1.02), (-2.62, Y - 0.16, 1.02)], M["wool"], folds=0.022)
    beam((-2.72, Y - 0.17, 2.13), (-1.52, Y - 0.17, 2.13), 0.035, 0.035, M["pale"])
    # on the bench: a chest, a basket of onions, a pot
    beam((-2.55, Y - 0.38, 0.62), (-1.85, Y - 0.38, 0.62), 0.34, 0.27, M["board"], bevel=0.015)
    beam((-2.58, Y - 0.38, 0.775), (-1.82, Y - 0.38, 0.775), 0.37, 0.045, M["beam"])
    for x in (-2.4, -2.0):
        beam((x, Y - 0.56, 0.48), (x, Y - 0.56, 0.79), 0.035, 0.012, M["iron"], up=V((0, -1, 0)), bevel=0.002)
    pot((-1.42, Y - 0.38, 0.48), 0.14, 0.27, M["clay_dark"])
    lathe([(0.001, 0), (0.13, 0), (0.17, 0.08), (0.185, 0.15), (0.17, 0.15), (0.15, 0.06), (0.001, 0.05)], (-0.35, Y - 0.38, 0.48), M["straw"], wobble=0.03)
    for i in range(12):
        a, q = i * 2.4, 0.045 * math.sqrt(i)
        lathe([(0.001, 0), (0.03, 0.008), (0.043, 0.035), (0.03, 0.062), (0.006, 0.075), (0.003, 0.1)], (-0.35 + q * math.cos(a), Y - 0.38 + q * math.sin(a), 0.58 + 0.02 * (12 - i) / 6), M["onion"], k=18,
              wobble=0.05)

    # the right: a barrel; the left: a broom
    barrel(M, (2.75, 4.75, 0), 0.31, 0.82)
    bowl((2.72, 4.72, 0.80), 0.13, 0.09, M["pale"])
    # by it a stool with a spun hank of flax
    lathe([(0.001, 0.40), (0.17, 0.40), (0.18, 0.42), (0.18, 0.45), (0.17, 0.46), (0.001, 0.46)], (0.22, 2.72, 0), M["board"], wobble=0.02)
    for a in (0.5, 2.6, 4.7):
        d = V((math.cos(a), math.sin(a), 0))
        beam(V((0.22, 2.72, 0.41)) + d * 0.09, V((0.22, 2.72, 0)) + d * 0.18, 0.038, 0.038, M["beam"])
    draped("fur", [(0.03, 2.60, 0.475), (0.40, 2.56, 0.475), (0.42, 2.88, 0.475), (0.04, 2.90, 0.475)], M["fur"], folds=0.03, hang=0.05)
    beam((-3.2, 4.55, 0.02), (-3.32, 4.75, 1.45), 0.032, 0.032, M["pale"])
    strands("broom", [(V((-3.215, 4.57, 0.38)), V((-3.2 + random.gauss(0, 0.075), 4.52 + random.gauss(0, 0.05), 0.01))) for _ in range(170)], M["herb_dry"], 0.0028)

    # drying on the tie beams
    for x, y, m, sp in ((-2.35, 3.24, "herb", 0.11), (-1.85, 3.24, "yarrow", 0.12), (-0.25, 3.24, "herb_dry", 0.11), (0.22, 3.24, "herb", 0.12), (1.95, 3.24, "yarrow", 0.10), (2.4, 3.24, "herb_dry", 0.12),
                        (-0.1, 4.84, "herb", 0.11), (0.35, 4.84, "yarrow", 0.10)):
        rope([(x, y, Z + 0.14), (x, y, Z - 0.02)], 0.004, M["flax"])
        bundle((x, y, Z - 0.07), random.uniform(0.34, 0.46), sp, M["herb_dry"], M[m], M["wool"])
    bundle((-1.35, 3.22, Z - 0.06), 0.62, 0.07, M["flax"], M["flax"], M["wool"], 240, 1)
    for i in range(15):  # a string of onions
        a = i * 2.1
        lathe([(0.001, 0), (0.028, 0.008), (0.04, 0.033), (0.028, 0.058), (0.005, 0.07)], (2.12 + 0.04 * math.cos(a), 4.83 + 0.04 * math.sin(a), Z - 0.16 - 0.035 * i), M["onion"], k=18, wobble=0.05)
    rope([(2.12, 4.84, Z + 0.1), (2.12, 4.83, Z - 0.7)], 0.008, M["straw"])

    # light: the fire, the day at the window, a little of it from the door behind the camera
    light("POINT", (hx, hy - 0.05, 0.62), 95, (1.0, 0.42, 0.13), 0.13)
    light("POINT", (hx - 0.05, hy - 0.5, 0.75), 38, (1.0, 0.46, 0.16), 0.2)
    light("SPOT", (win[0] - 1.0, Y + 2.8, 3.55), 9000, (1.0, 0.88, 0.68), 0.04, (win[0] + 0.12, Y, win[1]), 0.5)
    light("AREA", (win[0], Y - 0.12, win[1]), 16, (0.70, 0.83, 1.0), 0.55, (win[0], 0, 0.6))
    light("AREA", (-1.6, -1.2, 2.3), 60, (1.0, 0.80, 0.58), 1.6, (-0.4, 3.6, 0.6))
    haze(0.011)
    camera((-0.25, -0.55, 1.58), (0.10, 3.9, 1.13), 23.5)


def haze(density):
    """Smoke in the air: the window's light shows as a beam."""
    n = Nodes("haze")
    n.nt.nodes.remove(n.bsdf)
    v = n.add("VolumeScatter", {"Color": (1.0, 0.93, 0.85, 1), "Density": density, "Anisotropy": 0.3})
    n.nt.links.new(v.outputs[0], n.nt.nodes["Material Output"].inputs["Volume"])
    a, b = V((-5, -1.9, 0.0)), V((5, 7.5, 5.6))
    verts = [(x, y, z) for x in (a.x, b.x) for y in (a.y, b.y) for z in (a.z, b.z)]
    mesh("haze", verts, [[0, 1, 3, 2], [4, 6, 7, 5], [0, 4, 5, 1], [2, 3, 7, 6], [0, 2, 6, 4], [1, 5, 7, 3]], n.mat, smooth=False)


def camera(at, target, lens):
    cam = bpy.data.cameras.new("camera")
    cam.lens, cam.sensor_width = lens, 36
    ob = bpy.data.objects.new("camera", cam)
    ob.location = V(at)
    ob.rotation_euler = (V(target) - V(at)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.scene.camera = ob


SCENES = {"home_baltic": home_baltic}


def setup(samples, scale):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 7
    sc.cycles.diffuse_bounces = 5
    sc.cycles.transparent_max_bounces = 24
    sc.cycles.sample_clamp_indirect = 6.0
    sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = W, H, scale
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGB"
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast"
    sc.view_settings.exposure = 0.35
    world = bpy.data.worlds.new("world")
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.004, 0.003, 0.002, 1)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--only", default="")
    ap.add_argument("--samples", type=int, default=256)
    ap.add_argument("--scale", type=int, default=100)
    args = ap.parse_args(argv)
    for name in args.only.split(",") if args.only else SCENES:
        setup(args.samples, args.scale)
        SCENES[name]()
        bpy.context.scene.render.filepath = os.path.join(args.out, name + ".png")
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1:])
