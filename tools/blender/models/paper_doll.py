"""The paper doll of the character's screen (plan inventory-screen, design.md Items "Pictures and the paper doll"):
one base body in one pose, a figure per portrait (its head, hair, beard and headgear after tools/portraits.py's
FACES, a tunic in its colours), the worn items modelled on that body, and the room behind it, all rendered from one
camera so every layer lines up on the doll's picture (DOLL_W x DOLL_H pixels, ITEM_CELL_PIXELS a grid cell).

    CLI:  blender -b --python tools/blender/models/paper_doll.py -- --out DIR [--only room,figure_3,hand_3,sword]
              [--samples N]

Writes DIR/<layer>.png, each the whole doll frame, RGBA (the room RGB): `room`, `figure_<n>` and `hand_<n>` (the
right fist alone, drawn over the main-hand weapon) per portrait n, and one per fitted item id (ITEM_LAYERS). Run it
through tools/paper_doll.py, which crops the item layers into media/textures/inventory/ and writes their offsets.

Blender space: Z up, metres, the figure stands at the origin facing -Y (the camera); its right hand (the main hand)
is at -X, on the viewer's left, its left arm (the shield) at +X. Built from primitives joined and voxel-remeshed
(`solid`), so the joints blend; the face parts are separate small meshes. Lights and camera are the same for every
layer; in a layer the other objects are hidden from the camera but still cast shadows, and a worn piece that wraps
the body (armour, boots, belt, helm) has the base body as a holdout, so the body in front of it cuts it.
"""

import argparse
import ast
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "blender"))

# The doll's picture: DOLL_W x DOLL_H pixels (DOLL_PICTURE_W, _H in src/rules/character_screen.h), PX_PER_M at the
# figure's plane, the floor FLOOR_PX above the bottom edge.
DOLL_W, DOLL_H = 608, 656
PX_PER_M = 310.0
FLOOR_PX = 30
CAM_DIST = 6.0

# ---------------------------------------------------------------- the portraits' looks


def faces():
    """tools/portraits.py's FACES (the 8 portraits' skin, hair, beard, headgear, clothes), read from its source."""
    src = open(os.path.join(REPO, "tools", "portraits.py"), encoding="utf-8").read()
    for node in ast.parse(src).body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "FACES":
            return eval(compile(ast.Expression(node.value), "portraits.py", "eval"), {"dict": dict})  # noqa: S307
    raise RuntimeError("FACES not found in tools/portraits.py")


def hexc(h, gain=1.0):
    """A '#rrggbb' colour as linear RGBA."""
    def lin(c):
        c = c / 255.0
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return tuple(min(1.0, lin(int(h[i:i + 2], 16)) * gain) for i in (1, 3, 5)) + (1.0,)


def srgb(r, g, b):
    return hexc("#%02x%02x%02x" % (r, g, b))


# ---------------------------------------------------------------- materials

_MATS = {}


def material(name, colour, rough=0.6, metal=0.0, noise=0.0, scale=30.0, bump=0.0, stripes=None, emit=0.0,
             alpha=1.0, sheen=0.0, brick=None, upright=False):
    """A Principled material: colour (linear RGBA), its noise (the colour darkened by up to `noise` in a pattern of
    `scale`), a bump of that pattern, stripes ((direction 'X'|'Z', scale, darken)) for hair and wood, a brick pattern
    (brick=(mortar colour, scale)) for walls and planks."""
    key = name
    if key in _MATS:
        return _MATS[key]
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = rough
    bsdf.inputs["Metallic"].default_value = metal
    if sheen:
        bsdf.inputs["Sheen Weight"].default_value = sheen
    if alpha < 1.0:
        bsdf.inputs["Alpha"].default_value = alpha
    if emit:
        bsdf.inputs["Emission Color"].default_value = colour
        bsdf.inputs["Emission Strength"].default_value = emit
    out = colour
    coords = nt.nodes.new("ShaderNodeTexCoord")
    mapping = nt.nodes.new("ShaderNodeMapping")
    if upright:  # the pattern's X Y on a wall's X Z
        mapping.inputs["Rotation"].default_value = (math.pi / 2, 0, 0)
    nt.links.new(coords.outputs["Object"], mapping.inputs["Vector"])

    class _Tex:
        outputs = {"Object": mapping.outputs["Vector"]}
    tex = _Tex
    col_socket = None
    height = None
    if brick:
        mortar, bscale, row_h, width = brick
        b = nt.nodes.new("ShaderNodeTexBrick")
        b.inputs["Color1"].default_value = colour
        b.inputs["Color2"].default_value = tuple(c * 0.7 for c in colour[:3]) + (1,)
        b.inputs["Mortar"].default_value = mortar
        b.inputs["Scale"].default_value = bscale
        b.inputs["Mortar Size"].default_value = 0.015
        b.inputs["Mortar Smooth"].default_value = 0.3
        b.inputs["Bias"].default_value = -0.3
        b.inputs["Brick Width"].default_value = width
        b.inputs["Row Height"].default_value = row_h
        b.offset = 0.5
        nt.links.new(tex.outputs["Object"], b.inputs["Vector"])
        col_socket = b.outputs["Color"]
        height = b.outputs["Fac"]
    if noise:
        n = nt.nodes.new("ShaderNodeTexNoise")
        n.inputs["Scale"].default_value = scale
        n.inputs["Detail"].default_value = 6.0
        nt.links.new(tex.outputs["Object"], n.inputs["Vector"])
        ramp = nt.nodes.new("ShaderNodeMapRange")
        nt.links.new(n.outputs["Fac"], ramp.inputs["Value"])
        ramp.inputs["From Min"].default_value = 0.3
        ramp.inputs["From Max"].default_value = 0.7
        ramp.inputs["To Min"].default_value = 1.0 - noise
        ramp.inputs["To Max"].default_value = 1.0
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        mix.blend_type = "MULTIPLY"
        mix.inputs["Factor"].default_value = 1.0
        if col_socket is not None:
            nt.links.new(col_socket, mix.inputs["A"])
        else:
            mix.inputs["A"].default_value = out
        nt.links.new(ramp.outputs["Result"], mix.inputs["B"])
        col_socket = mix.outputs["Result"]
        if height is None:
            height = n.outputs["Fac"]
    if stripes:
        axis, sscale, dark = stripes
        w = nt.nodes.new("ShaderNodeTexWave")
        w.wave_type = "BANDS"
        w.bands_direction = axis
        w.inputs["Scale"].default_value = sscale
        w.inputs["Distortion"].default_value = 4.0
        w.inputs["Detail"].default_value = 3.0
        nt.links.new(tex.outputs["Object"], w.inputs["Vector"])
        ramp = nt.nodes.new("ShaderNodeMapRange")
        nt.links.new(w.outputs["Fac"], ramp.inputs["Value"])
        ramp.inputs["To Min"].default_value = 1.0 - dark
        ramp.inputs["To Max"].default_value = 1.0
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        mix.blend_type = "MULTIPLY"
        mix.inputs["Factor"].default_value = 1.0
        if col_socket is not None:
            nt.links.new(col_socket, mix.inputs["A"])
        else:
            mix.inputs["A"].default_value = out
        nt.links.new(ramp.outputs["Result"], mix.inputs["B"])
        col_socket = mix.outputs["Result"]
        height = w.outputs["Fac"]
    if col_socket is not None:
        nt.links.new(col_socket, bsdf.inputs["Base Color"])
    else:
        bsdf.inputs["Base Color"].default_value = colour
    if bump and height is not None:
        bn = nt.nodes.new("ShaderNodeBump")
        bn.inputs["Strength"].default_value = bump
        bn.inputs["Distance"].default_value = 0.01
        nt.links.new(height, bn.inputs["Height"])
        nt.links.new(bn.outputs["Normal"], bsdf.inputs["Normal"])
    _MATS[key] = m
    return m


def steel(name="steel", colour=(0.55, 0.56, 0.58, 1), rough=0.32):
    return material(name, colour, rough=rough, metal=1.0, noise=0.15, scale=60, bump=0.05)


def gold(name="gold"):
    return material(name, (0.80, 0.52, 0.16, 1), rough=0.3, metal=1.0, noise=0.1, scale=60)


# ---------------------------------------------------------------- geometry


def mat_to(a, b):
    """The matrix that takes the unit Z segment (0,0,-0.5)..(0,0,0.5) onto a..b."""
    a, b = V(a), V(b)
    d = b - a
    rot = V((0, 0, 1)).rotation_difference(d.normalized()).to_matrix().to_4x4()
    return Matrix.Translation((a + b) / 2) @ rot


class Parts:
    """Primitives gathered in one bmesh: ellipsoids, limbs (two spheres and the cone between), boxes."""

    def __init__(self):
        self.bm = bmesh.new()

    def ellipsoid(self, c, r, rot=None, seg=24):
        m = Matrix.Translation(V(c)) @ (rot or Matrix.Identity(4)) @ Matrix.Diagonal(V(r) if len(r) == 3 else V((r, r, r))).to_4x4()
        bmesh.ops.create_uvsphere(self.bm, u_segments=seg, v_segments=seg // 2 + 2, radius=1.0, matrix=m)

    def sphere(self, c, r, seg=20):
        self.ellipsoid(c, (r, r, r), seg=seg)

    def limb(self, a, b, ra, rb, ends=True, seg=20, flat=1.0):
        a, b = V(a), V(b)
        d = (b - a).length
        m = mat_to(a, b) @ Matrix.Diagonal(V((1, flat, 1))).to_4x4()
        bmesh.ops.create_cone(self.bm, cap_ends=True, cap_tris=False, segments=seg, radius1=ra, radius2=rb,
                              depth=d, matrix=m)
        if ends:
            self.ellipsoid(a, (ra, ra * flat, ra), rot=mat_to(a, b).to_3x3().to_4x4(), seg=seg)
            self.ellipsoid(b, (rb, rb * flat, rb), rot=mat_to(a, b).to_3x3().to_4x4(), seg=seg)

    def loft(self, rings, n=32, power=2.6):
        """A closed tube through horizontal rings (z, half width, half depth, centre y), superellipse sections."""
        bm = self.bm
        rows = []
        for z, rx, ry, cy in rings:
            row = []
            for i in range(n):
                a = 2 * math.pi * i / n
                c, s = math.cos(a), math.sin(a)
                k = (abs(c) ** power + abs(s) ** power) ** (-1 / power)
                row.append(bm.verts.new((rx * c * k, cy + ry * s * k, z)))
            rows.append(row)
        for r0, r1 in zip(rows, rows[1:]):
            for i in range(n):
                bm.faces.new((r0[i], r0[(i + 1) % n], r1[(i + 1) % n], r1[i]))
        bm.faces.new(rows[0][::-1])
        bm.faces.new(rows[-1])

    def box(self, c, size, rot=None):
        m = Matrix.Translation(V(c)) @ (rot or Matrix.Identity(4)) @ Matrix.Diagonal(V(size)).to_4x4()
        bmesh.ops.create_cube(self.bm, size=1.0, matrix=m)

    def torus(self, c, major, minor, rot=None, seg=32, flat=1.0):
        """A ring around Z (scaled `flat` in Y: an ellipse)."""
        bm = self.bm
        m = Matrix.Translation(V(c)) @ (rot or Matrix.Identity(4))
        ring = []
        n2 = 8
        for i in range(seg):
            a = 2 * math.pi * i / seg
            row = []
            for j in range(n2):
                b = 2 * math.pi * j / n2
                rr = major + minor * math.cos(b)
                p = V((rr * math.cos(a), rr * math.sin(a) * flat, minor * math.sin(b)))
                row.append(bm.verts.new(m @ p))
            ring.append(row)
        for i in range(seg):
            for j in range(n2):
                bm.faces.new((ring[i][j], ring[(i + 1) % seg][j], ring[(i + 1) % seg][(j + 1) % n2],
                              ring[i][(j + 1) % n2]))

    def obj(self, name, mat, smooth=True):
        me = bpy.data.meshes.new(name)
        self.bm.to_mesh(me)
        self.bm.free()
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        me.materials.append(mat)
        if smooth:
            for p in me.polygons:
                p.use_smooth = True
        return ob


def apply_mods(ob):
    bpy.context.view_layer.objects.active = ob
    for o in bpy.context.selected_objects:
        o.select_set(False)
    ob.select_set(True)
    for mod in list(ob.modifiers):
        bpy.ops.object.modifier_apply(modifier=mod.name)


def solid(parts, name, mat, voxel=0.006, smooth=6, factor=0.6):
    """The parts joined into one closed surface (voxel remesh), its seams smoothed."""
    ob = parts.obj(name, mat)
    r = ob.modifiers.new("remesh", "REMESH")
    r.mode = "VOXEL"
    r.voxel_size = voxel
    r.use_smooth_shade = True
    if smooth:
        s = ob.modifiers.new("smooth", "SMOOTH")
        s.factor = factor
        s.iterations = smooth
    apply_mods(ob)
    return ob


def cut(ob, plane_co, plane_no):
    """Keeps the part of the mesh on the side of the plane its normal points to (bisect, filled open)."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
    bmesh.ops.bisect_plane(bm, geom=geom, plane_co=V(plane_co), plane_no=-V(plane_no), clear_outer=True)
    bm.to_mesh(ob.data)
    bm.free()
    return ob


def thicken(ob, t):
    s = ob.modifiers.new("solid", "SOLIDIFY")
    s.thickness = t
    s.offset = 1.0
    apply_mods(ob)
    return ob


# ---------------------------------------------------------------- the base body

# The pose's joints (metres), MM8's relaxed stance: the arms down, the right (-X) holding the main-hand weapon upright
# a little forward, the left (+X) forearm forward with the shield on it, the weight on the right leg, the left knee
# bent. The whole figure is then turned by YAW (its shield side towards the camera) and its head back by HEAD_TURN
# (`pose`, `turn_head`): every layer the same.
J = {
    "neck": V((0, 0.012, 1.50)),
    "head": V((0, -0.005, 1.68)),
    "r_sh": V((-0.196, 0.005, 1.425)), "l_sh": V((0.196, 0.005, 1.425)),
    "r_el": V((-0.248, 0.03, 1.15)), "l_el": V((0.248, 0.04, 1.155)),
    "r_wr": V((-0.262, -0.11, 0.95)), "l_wr": V((0.258, -0.17, 1.06)),
    "r_fist": V((-0.266, -0.15, 0.93)), "l_fist": V((0.26, -0.21, 1.05)),
    "r_hip": V((-0.092, 0.0, 0.94)), "l_hip": V((0.092, 0.0, 0.925)),
    "r_kn": V((-0.104, -0.01, 0.515)), "l_kn": V((0.158, -0.07, 0.5)),
    "r_an": V((-0.11, 0.02, 0.09)), "l_an": V((0.19, 0.03, 0.09)),
}
YAW = -0.35  # radians about Z: the left (shield) side comes towards the camera
HEAD_TURN = 0.2  # the head turns back towards the camera, about the neck
NECK = V((0, 0.01, 1.5))


def posed_point(v):
    return Matrix.Rotation(YAW, 4, "Z") @ V(v)


def pose(objs):
    """The objects (built in the unturned stance) turned by YAW, their object transforms applied first."""
    for o in objs:
        o.data.transform(o.matrix_basis)
        o.matrix_basis = Matrix.Identity(4)
        o.data.transform(Matrix.Rotation(YAW, 4, "Z"))
    return objs


def turn_head(objs):
    m = Matrix.Translation(NECK) @ Matrix.Rotation(HEAD_TURN, 4, "Z") @ Matrix.Translation(-NECK)
    for o in objs:
        o.data.transform(m)
    return objs


# The trunk's sections from the crotch up: (z, half width, half depth, centre y).
TRUNK = [
    (0.84, 0.140, 0.095, 0.012), (0.92, 0.166, 0.108, 0.012), (1.02, 0.158, 0.104, 0.014), (1.12, 0.142, 0.098, 0.012),
    (1.21, 0.156, 0.106, 0.004), (1.29, 0.178, 0.116, -0.004), (1.36, 0.196, 0.112, 0.000), (1.42, 0.192, 0.095, 0.010),
    (1.465, 0.150, 0.080, 0.012), (1.49, 0.080, 0.060, 0.012),
]


def trunk_rings(grow, lo, hi):
    rings = []
    for i in range(len(TRUNK) - 1):
        a, b = TRUNK[i], TRUNK[i + 1]
        for k in range(4):
            t = k / 4
            rings.append(tuple(a[j] + (b[j] - a[j]) * t for j in range(4)))
    rings.append(TRUNK[-1])
    out = [(z, rx + grow, ry + grow, cy) for z, rx, ry, cy in rings if lo - 1e-6 <= z <= hi + 1e-6]
    return out


def torso(p, grow=0.0, lo=0.0, hi=9.0, arms_to=None, legs_to=None, neck=True, flare=0.0):
    """The trunk, `grow` metres larger, between heights lo and hi (a `flare` widens it towards lo: a skirt); the arms
    down to `arms_to` (0 the shoulder, 1 the elbow, 2 the wrist, between: part of the forearm), the legs down to
    `legs_to` (1 the knee, 2 the ankle)."""
    g = grow
    rings = trunk_rings(g, lo, hi)
    if flare and rings:
        z0, z1 = rings[0][0], rings[-1][0]
        rings = [(z, rx + flare * max(0.0, (1.06 - z) / (1.06 - z0)) ** 1.5, ry + flare * 0.8 * max(0.0, (1.06 - z) / (1.06 - z0)) ** 1.5, cy)
                 for z, rx, ry, cy in rings]
    if rings:
        p.loft(rings)
    if neck and hi > 1.45:
        p.limb((0, 0.012, 1.40), (0, 0.006, 1.6), 0.064 + g, 0.056 + g)
        p.ellipsoid((0, 0.025, 1.45), (0.13 + g, 0.06 + g, 0.045 + g))  # the trapezius
    for s in ("r", "l"):
        if arms_to is not None:
            p.ellipsoid(J[s + "_sh"] + V((0, 0, 0.005)), (0.062 + g, 0.064 + g, 0.066 + g))  # deltoid
            if arms_to >= 1:
                p.limb(J[s + "_sh"], J[s + "_el"], 0.06 + g, 0.048 + g)
                mid = J[s + "_sh"].lerp(J[s + "_el"], 0.45)
                p.ellipsoid(mid, (0.062 + g, 0.064 + g, 0.1 + g), rot=mat_to(J[s + "_sh"], J[s + "_el"]).to_3x3().to_4x4())
            if arms_to >= 2:
                p.limb(J[s + "_el"], J[s + "_wr"], 0.05 + g, 0.036 + g)
                p.ellipsoid(J[s + "_el"].lerp(J[s + "_wr"], 0.3), (0.054 + g, 0.052 + g, 0.075 + g),
                            rot=mat_to(J[s + "_el"], J[s + "_wr"]).to_3x3().to_4x4())
            elif arms_to > 1:
                end = J[s + "_el"].lerp(J[s + "_wr"], arms_to - 1)
                p.limb(J[s + "_el"], end, 0.05 + g, 0.045 + g)
        if legs_to is not None:
            p.limb(J[s + "_hip"], J[s + "_kn"], 0.1 + g, 0.064 + g)
            p.ellipsoid(J[s + "_hip"].lerp(J[s + "_kn"], 0.35), (0.098 + g, 0.1 + g, 0.19 + g),
                        rot=mat_to(J[s + "_hip"], J[s + "_kn"]).to_3x3().to_4x4())
            if legs_to >= 2:
                p.limb(J[s + "_kn"], J[s + "_an"], 0.062 + g, 0.04 + g)
                calf = J[s + "_kn"].lerp(J[s + "_an"], 0.3) + V((0, 0.02, 0))
                p.ellipsoid(calf, (0.062 + g, 0.066 + g, 0.13 + g),
                            rot=mat_to(J[s + "_kn"], J[s + "_an"]).to_3x3().to_4x4())
            elif legs_to > 1:
                end = J[s + "_kn"].lerp(J[s + "_an"], legs_to - 1)
                p.limb(J[s + "_kn"], end, 0.062 + g, 0.055 + g)


def fist(p, side, grow=0.0):
    """A closed fist around a vertical grip at J[side_fist], the thumb on top towards the camera."""
    c = J[side + "_fist"]
    s = -1 if side == "r" else 1
    g = grow
    p.ellipsoid(c, (0.042 + g, 0.05 + g, 0.048 + g))
    p.ellipsoid(c + V((s * 0.012, -0.03, 0.012)), (0.03 + g, 0.03 + g, 0.04 + g))  # the fingers' front
    p.limb(c + V((-s * 0.02, -0.02, 0.03)), c + V((-s * 0.0, -0.045, 0.045)), 0.014 + g, 0.012 + g)  # thumb
    p.limb(J[side + "_wr"], c, 0.034 + g, 0.04 + g)


def foot(p, side, grow=0.0, height=0.0):
    """A foot (or a shoe on it, `grow` larger), turned out a little."""
    a = J[side + "_an"]
    s = -1 if side == "r" else 1
    toe = a + V((s * 0.03, -0.15, -0.055))
    p.limb(a + V((0, 0.03, -0.035)), toe, 0.045 + grow, 0.04 + grow, flat=0.9)
    p.ellipsoid(a + V((0, 0.0, -0.02 + height / 2)), (0.048 + grow, 0.06 + grow, 0.05 + grow + height / 2))


def base_body(mat):
    p = Parts()
    torso(p, arms_to=2, legs_to=2)
    for s in ("r", "l"):
        fist(p, s)
        foot(p, s)
    return solid(p, "body", mat, smooth=12)


def right_fist(mat, name):
    p = Parts()
    fist(p, "r")
    return solid(p, name, mat, voxel=0.004, smooth=4)


# ---------------------------------------------------------------- the heads and clothes

HEAD = V((0, 0.0, 1.68))  # between the eyes, a little back


def head_parts(p, face, grow=0.0):
    """The head's skull, face, jaw, nose, ears and neck top (portraits.py's width, jaw and brow)."""
    w = face.get("width", 1.0)
    jaw = face.get("jaw", 0.4)
    g = grow
    p.ellipsoid((0, 0.014, 1.708), (0.082 * w + g, 0.097 + g, 0.098 + g))  # the skull
    p.ellipsoid((0, -0.018, 1.66), (0.071 * w + g, 0.08 + g, 0.082 + g))  # the face
    p.ellipsoid((0, -0.032, 1.607), ((0.05 + 0.035 * jaw) * w + g, 0.062 + g, 0.045 + g))  # the jaw
    p.sphere((0, -0.068, 1.585), 0.024 + g)  # the chin
    for s in (-1, 1):
        p.ellipsoid((s * 0.045 * w, -0.06, 1.652), (0.03 + g, 0.03 + g, 0.024 + g))  # cheek
        if not g:
            p.ellipsoid((s * 0.081 * w, 0.012, 1.668), (0.013, 0.024, 0.033))  # ear
    if not g:
        p.limb((0, -0.091, 1.692), (0, -0.104, 1.648), 0.009, 0.013)  # the nose
        p.ellipsoid((0, -0.096, 1.643), (0.019, 0.012, 0.01))
        p.ellipsoid((0, -0.074, 1.705), (0.058 * w, 0.03, 0.014 * face.get("brow", 1.0)))  # the brow ridge
    p.limb((0, 0.01, 1.52), (0, 0.005, 1.63), 0.052 + g, 0.05 + g)


def eye_parts(face, skin_mat, objs, beard_front=False):
    """Eyeballs, irises, pupils, brows and lips: small separate meshes on the face."""
    w = face.get("width", 1.0)
    white = material("eye_white", (0.78, 0.76, 0.72, 1), rough=0.3)
    iris = material("iris_" + face["eye"], hexc(face["eye"]), rough=0.3)
    black = material("pupil", (0.01, 0.01, 0.01, 1), rough=0.2)
    hair = material("brow_" + face["hair"], hexc(face["hair"], 0.8), rough=0.8)
    lip = material("lip_" + face["skin"], tuple(c * f for c, f in zip(hexc(face["skin"]), (0.78, 0.5, 0.5))) + (1,),
                   rough=0.45)
    for mat, build in (
        (white, lambda p: [p.sphere((s * 0.031 * w, -0.073, 1.688), 0.0145, seg=16) for s in (-1, 1)]),
        (iris, lambda p: [p.ellipsoid((s * 0.031 * w, -0.0845, 1.688), (0.0078, 0.004, 0.0078), seg=16)
                          for s in (-1, 1)]),
        (black, lambda p: [p.ellipsoid((s * 0.031 * w, -0.0878, 1.688), (0.0036, 0.002, 0.0036), seg=12)
                           for s in (-1, 1)]),
        (hair, lambda p: [p.ellipsoid((s * 0.033 * w, -0.084, 1.709), (0.021, 0.006, 0.0048),
                                      rot=Matrix.Rotation(-s * 0.12, 4, "Y"), seg=12) for s in (-1, 1)]),
        (skin_mat, lambda p: [p.ellipsoid((s * 0.031 * w, -0.078, 1.6985), (0.0165, 0.011, 0.007), seg=16)
                              for s in (-1, 1)]),  # the upper lids
        (lip, lambda p: p.ellipsoid((0, -0.112 if beard_front else -0.093, 1.612), (0.021, 0.008, 0.0065), seg=16)),
    ):
        p = Parts()
        build(p)
        objs.append(p.obj("face_part", mat))


def shell(face, name, mat, grow, keep, voxel=0.003, extra=None):
    """The head grown by `grow`, cut by the planes in `keep` ((point, normal): the side the normal points to stays),
    `extra` parts added before the cut."""
    p = Parts()
    head_parts(p, face, grow)
    if extra:
        extra(p)
    ob = solid(p, name, mat, voxel=voxel, smooth=4)
    for co, no in keep:
        cut(ob, co, no)
    return ob


HAIRLINE = [((0, -0.1, 1.728), (0, 0.105, 0.2))]  # the forehead down to the nape and the ears


def hair_parts(face, objs):
    """The portrait's hair, beard and headgear."""
    style = face["hair_style"]
    hair = material("hair_" + face["hair"], hexc(face["hair"]), rough=0.55, stripes=("Z", 60.0, 0.45), bump=0.3,
                    sheen=0.3)
    gear = face.get("headgear")
    if style in ("short", "braids", "bun", "long", "curls"):
        def curls(p):
            if style != "curls":
                return
            for i in range(140):
                a = i * 2.39996
                t = (i + 0.5) / 140
                z = 1.81 - 0.2 * t
                r = math.sqrt(max(0.0, 1 - ((z - 1.708) / 0.112) ** 2))
                p.sphere((0.096 * r * math.cos(a), 0.014 + 0.11 * r * math.sin(a), z), 0.014, seg=8)
        objs.append(shell(face, "hair", hair, 0.012 if style != "braids" else 0.015, HAIRLINE, extra=curls))
    if style == "braids":
        p = Parts()
        for s in (-1, 1):
            for k in range(11):
                t = k / 10
                c = V((s * (0.078 + 0.035 * t), -0.005 - 0.05 * t, 1.64 - 0.25 * t))
                p.ellipsoid(c + V((s * 0.006 * (1 if k % 2 else -1), 0, 0)), (0.019 - 0.004 * t, 0.017, 0.02), seg=10)
        objs.append(solid(p, "braids", hair, voxel=0.003, smooth=2))
    if style == "bun":
        p = Parts()
        p.ellipsoid((0, 0.05, 1.815), (0.042, 0.04, 0.034))
        objs.append(solid(p, "bun", hair, voxel=0.003, smooth=3))
    if style == "long":
        p = Parts()
        p.ellipsoid((0, 0.055, 1.6), (0.095, 0.05, 0.16))
        for s in (-1, 1):
            p.ellipsoid((s * 0.074, -0.03, 1.6), (0.024, 0.035, 0.1))
        objs.append(solid(p, "long_hair", hair, voxel=0.004, smooth=4))
    if style == "bald":
        objs.append(shell(face, "fringe", hair, 0.006, [((0, 0, 1.635), (0, 0, 1)), ((0, 0, 1.70), (0, 0, -1)),
                                                        ((0, -0.03, 0), (0, 1, 0))]))
    beard = face.get("beard")
    if beard in ("long", "full"):
        def beard_parts(p):
            for s in (-1, 1):
                p.ellipsoid((s * 0.021, -0.1, 1.627), (0.024, 0.009, 0.008), rot=Matrix.Rotation(s * 0.35, 4, "Y"))
            if beard == "long":
                for c, r in (((0, -0.074, 1.575), (0.06, 0.04, 0.04)), ((0, -0.078, 1.52), (0.052, 0.035, 0.05)),
                             ((0, -0.072, 1.45), (0.038, 0.03, 0.05)), ((0, -0.062, 1.39), (0.02, 0.02, 0.04))):
                    p.ellipsoid(c, r)
        objs.append(shell(face, "beard", hair, 0.011, [((0, 0, 1.655), (0, 0, -1)), ((0, 0.005, 0), (0, -1, 0))],
                          extra=beard_parts))
    if beard == "stubble":
        stub = material("stubble_" + face["hair"], hexc(face["hair"]), rough=0.9, alpha=0.35)
        objs.append(shell(face, "stubble", stub, 0.0015, [((0, 0, 1.64), (0, 0, -1)), ((0, 0.0, 0), (0, -1, 0))]))
    if gear == "scarf":
        scarf = material("scarf_" + face["scarf"], hexc(face["scarf"]), rough=0.8, stripes=("X", 22.0, 0.35), bump=0.6)
        trim = material("trim_" + face["trim"], hexc(face["trim"]), rough=0.6)
        objs.append(shell(face, "scarf", scarf, 0.026, [((0, -0.1, 1.72), (0, 0.06, 0.2))],
                          extra=lambda p: p.ellipsoid((0.04, 0.05, 1.82), (0.045, 0.05, 0.04))))
        p = Parts()
        p.torus((0, 0.008, 1.722), 0.104, 0.008, rot=Matrix.Rotation(-0.28, 4, "X"), flat=1.1)
        objs.append(p.obj("scarf_band", trim))
    if face.get("earrings"):
        p = Parts()
        for s in (-1, 1):
            p.sphere((s * 0.084, -0.004, 1.628), 0.008, seg=12)
        objs.append(p.obj("earrings", gold()))
    if gear == "helmet":
        iron = steel("helmet_steel", (0.5, 0.51, 0.53, 1))
        objs.append(shell(face, "helmet", iron, 0.02, [((0, 0, 1.712), (0, 0, 1))]))
        p = Parts()
        p.torus((0, 0.014, 1.712), 0.104, 0.009, flat=1.16)
        p.box((0, -0.104, 1.68), (0.012, 0.01, 0.07))
        objs.append(p.obj("helmet_band", iron))
        p = Parts()
        for i in range(14):
            a = -math.pi / 2 + (i - 6.5) * 0.24
            p.sphere((0.112 * math.cos(a), 0.014 + 0.128 * math.sin(a), 1.712), 0.005, seg=8)
        objs.append(p.obj("rivets", material("rivet", (0.75, 0.62, 0.35, 1), rough=0.3, metal=1.0)))
    if gear == "hood":
        cloth = material("hood_" + face["hood"], hexc(face["hood"]), rough=0.85, noise=0.25, scale=90, bump=0.2)

        def cape(p):
            p.loft([(1.33, 0.25, 0.15, 0.02), (1.40, 0.22, 0.13, 0.02), (1.48, 0.13, 0.1, 0.02),
                    (1.56, 0.08, 0.075, 0.02)])
        objs.append(shell(face, "hood", cloth, 0.03, [((0, -0.065, 1.66), (0, 1, -0.3))], extra=cape, voxel=0.004))


def figure(face, n):
    """Portrait n's figure: the base body in its skin, its head, its tunic, trousers and shoes."""
    skin = material("skin_%d" % n, hexc(face["skin"]), rough=0.5, noise=0.08, scale=80)
    cloth = material("cloth_%d" % n, hexc(face["cloth"]), rough=0.85, noise=0.3, scale=120, bump=0.15, sheen=0.4)
    trim = material("trim_%d" % n, hexc(face["trim"]), rough=0.6, noise=0.15, scale=200)
    trousers = material("trousers", srgb(58, 48, 40), rough=0.85, noise=0.3, scale=120, bump=0.1, sheen=0.3)
    shoes = material("shoes", srgb(52, 34, 22), rough=0.55, noise=0.2, scale=60, bump=0.2)
    objs = [base_body(skin)]
    p = Parts()
    head_parts(p, face)
    objs.append(solid(p, "head", skin, voxel=0.0025, smooth=5))
    eye_parts(face, skin, objs, beard_front=face.get("beard") in ("long", "full"))
    hair_parts(face, objs)
    turn_head(objs[1:])
    p = Parts()
    torso(p, grow=0.014, lo=0.84, hi=1.49, arms_to=1.5, neck=False)
    p.loft([(0.70, 0.29, 0.18, 0.015), (0.80, 0.272, 0.17, 0.015), (0.92, 0.245, 0.15, 0.014),
            (1.02, 0.19, 0.125, 0.014)])
    objs.append(solid(p, "tunic", cloth, smooth=6))
    p = Parts()
    p.torus((0, 0.012, 1.47), 0.075, 0.012, flat=0.85)
    p.torus((0, 0.015, 0.706), 0.288, 0.012, flat=0.63)
    for s in ("r", "l"):
        c = J[s + "_el"].lerp(J[s + "_wr"], 0.5)
        p.torus(c, 0.05, 0.01, rot=mat_to(J[s + "_el"], J[s + "_wr"]).to_3x3().to_4x4())
    objs.append(p.obj("trim", trim))
    p = Parts()
    torso(p, grow=0.012, lo=0.84, hi=0.96, legs_to=1.85, neck=False)
    objs.append(solid(p, "trousers", trousers, smooth=6))
    p = Parts()
    for s in ("r", "l"):
        foot(p, s, grow=0.014, height=0.06)
    objs.append(solid(p, "shoes", shoes, smooth=4))
    return pose(objs)


# ---------------------------------------------------------------- scene


def setup_scene(samples):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 4
    sc.render.resolution_x = DOLL_W
    sc.render.resolution_y = DOLL_H
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = True
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA"
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast"
    world = bpy.data.worlds.new("world")
    world.color = (0.01, 0.01, 0.012)
    sc.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.05, 0.045, 0.04, 1)
    # The camera: level, at the figure's middle, DOLL_H / PX_PER_M metres tall at the figure's plane (y = 0).
    cam = bpy.data.cameras.new("camera")
    cam.sensor_fit = "VERTICAL"
    cam.sensor_height = 36.0
    view_h = DOLL_H / PX_PER_M
    cam.lens = cam.sensor_height / 2 * CAM_DIST / (view_h / 2)
    co = bpy.data.objects.new("camera", cam)
    sc.collection.objects.link(co)
    centre_z = (DOLL_H / 2 - FLOOR_PX) / PX_PER_M
    co.location = (0, -CAM_DIST, centre_z)
    co.rotation_euler = (math.pi / 2, 0, 0)
    sc.camera = co
    lights()


def light(name, kind, loc, energy, colour, size=1.0, target=(0, 0, 1.1)):
    ld = bpy.data.lights.new(name, kind)
    ld.energy = energy
    ld.color = colour
    if kind == "AREA":
        ld.size = size
    else:
        ld.shadow_soft_size = size
    lo = bpy.data.objects.new(name, ld)
    bpy.context.scene.collection.objects.link(lo)
    lo.location = loc
    d = V(target) - V(loc)
    lo.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    return lo


def lights():
    light("key", "AREA", (-1.6, -2.6, 2.9), 260, (1.0, 0.93, 0.84), size=1.4)
    light("fill", "AREA", (2.2, -2.4, 1.4), 50, (0.75, 0.82, 1.0), size=2.0)
    light("rim", "AREA", (1.0, 1.4, 2.6), 260, (1.0, 0.78, 0.55), size=0.8)
    light("rim2", "AREA", (-1.2, 1.2, 2.2), 140, (0.8, 0.85, 1.0), size=0.8)


def render(path):
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print("rendered", path)


# ---------------------------------------------------------------- the room


def room():
    """Our own dim interior behind the figure: a stone wall in a timber frame, a plank floor, a torch on the left
    post, a barrel and a chest at the sides."""
    objs = []
    planks = material("planks", srgb(70, 48, 30), rough=0.7, noise=0.35, scale=6, bump=0.3,
                      brick=((0.03, 0.02, 0.015, 1), 2.2, 0.16, 1.4))
    stone = material("stone", srgb(84, 80, 74), rough=0.9, noise=0.6, scale=5, bump=0.8,
                     brick=((0.025, 0.022, 0.02, 1), 0.8, 0.3, 0.75), upright=True)
    timber = material("timber", srgb(52, 34, 20), rough=0.75, noise=0.4, scale=14, bump=0.3)
    iron = steel("iron_dark", (0.12, 0.12, 0.13, 1), rough=0.5)
    p = Parts()
    p.box((0, 0.7, -0.05), (5.0, 3.6, 0.1))
    objs.append(p.obj("floor", planks, smooth=False))
    floor = objs[-1]
    floor.rotation_euler = (0, 0, math.pi / 2)
    floor.location = (0, 0.6, 0)
    p = Parts()
    p.box((0, 2.0, 1.6), (5.0, 0.2, 3.4))
    objs.append(p.obj("wall", stone, smooth=False))
    p = Parts()
    for x in (-0.86, 0.86):
        p.box((x, 1.82, 1.25), (0.17, 0.17, 2.5))
        p.box((x * 0.72, 1.82, 1.84), (0.1, 0.1, 0.62), rot=Matrix.Rotation(math.copysign(0.8, x), 4, "Y"))
    p.box((0, 1.82, 2.12), (2.2, 0.18, 0.18))
    p.box((0, 1.1, 2.4), (0.2, 1.6, 0.2))
    objs.append(p.obj("timber", timber, smooth=False))
    # the torch on the left post and its light
    p = Parts()
    p.limb((-0.86, 1.7, 1.42), (-0.86, 1.6, 1.58), 0.022, 0.03)
    p.torus((-0.86, 1.72, 1.45), 0.03, 0.008)
    objs.append(p.obj("torch", iron))
    p = Parts()
    p.ellipsoid((-0.86, 1.6, 1.64), (0.03, 0.03, 0.06))
    objs.append(p.obj("flame", material("flame", (1.0, 0.55, 0.15, 1), emit=25.0)))
    objs[-1].visible_shadow = False
    tl = light("torch_light", "POINT", (-0.84, 1.52, 1.66), 45, (1.0, 0.6, 0.28), size=0.08)
    tl.data.use_soft_falloff = True
    # a barrel left, a chest right
    p = Parts()
    p.limb((-0.98, 1.25, 0.0), (-0.98, 1.25, 0.62), 0.24, 0.24, ends=False)
    p.ellipsoid((-0.98, 1.25, 0.31), (0.27, 0.27, 0.3))
    objs.append(solid(p, "barrel", material("staves", srgb(84, 56, 32), rough=0.7, stripes=("X", 14.0, 0.5),
                                            bump=0.4), voxel=0.01, smooth=2))
    p = Parts()
    for z in (0.08, 0.54):
        p.torus((-0.98, 1.25, z), 0.255, 0.012)
    objs.append(p.obj("hoops", iron))
    p = Parts()
    p.box((1.0, 1.3, 0.22), (0.7, 0.42, 0.44))
    objs.append(p.obj("chest", timber, smooth=False))
    p = Parts()
    for x in (0.75, 1.25):
        p.box((x, 1.08, 0.22), (0.05, 0.02, 0.45))
    p.box((1.0, 1.08, 0.3), (0.08, 0.02, 0.1))
    objs.append(p.obj("chest_iron", iron, smooth=False))
    return objs


# ---------------------------------------------------------------- the items on the body

def leather():
    return material("leather", srgb(96, 58, 30), rough=0.6, noise=0.35, scale=40, bump=0.4)


def leather_dark():
    return material("leather_dark", srgb(46, 28, 16), rough=0.6, noise=0.3, scale=40, bump=0.3)


def brass():
    return material("brass", (0.62, 0.42, 0.14, 1), rough=0.3, metal=1.0)


def pauldrons(p, grow, layers=3):
    for s in ("r", "l"):
        sh = J[s + "_sh"]
        sx = -1 if s == "r" else 1
        for k in range(layers):
            p.ellipsoid(sh + V((sx * (0.012 + 0.012 * k), 0, 0.03 - 0.045 * k)),
                        (0.092 + grow - 0.008 * k, 0.09 + grow - 0.006 * k, 0.06),
                        rot=Matrix.Rotation(sx * 0.5, 4, "Y"))


def body_armour(kind):
    objs = []
    if kind == "leather_armour":
        mat, dark = leather(), leather_dark()
        p = Parts()
        torso(p, grow=0.03, lo=0.9, hi=1.466, neck=False)
        for sx in (-1, 1):
            p.ellipsoid(J["r_sh" if sx < 0 else "l_sh"] + V((sx * 0.01, 0, 0.035)), (0.085, 0.08, 0.035),
                        rot=Matrix.Rotation(sx * 0.45, 4, "Y"))
        p.loft([(0.80, 0.25, 0.17, 0.015), (0.9, 0.205, 0.14, 0.014), (0.98, 0.19, 0.13, 0.014)])
        objs.append(solid(p, kind, mat, smooth=6))
        p = Parts()
        for z, r in ((0.985, 0.198),):
            p.torus((0, 0.012, z), r, 0.009, flat=0.71)
        objs.append(p.obj(kind + "_bands", dark))
        p = Parts()
        for k in range(7):
            z = 1.4 - k * 0.06
            p.sphere((-0.04, -0.145 + 0.0 * k, z), 0.007, seg=8)
            p.sphere((0.04, -0.145, z), 0.007, seg=8)
        objs.append(p.obj(kind + "_studs", brass()))
        return objs
    dark = kind == "knights_plate"
    metal = steel("plate_steel", (0.58, 0.6, 0.63, 1)) if not dark else steel("knight_steel", (0.2, 0.21, 0.24, 1), 0.28)
    trim = gold() if dark else steel("plate_edge", (0.75, 0.75, 0.76, 1), 0.25)
    g = 0.04 if dark else 0.036
    p = Parts()
    torso(p, grow=g, lo=0.92, hi=1.466, neck=False)
    p.loft([(0.78, 0.25, 0.17, 0.015), (0.86, 0.225, 0.155, 0.015), (0.95, 0.2, 0.14, 0.014)])
    objs.append(solid(p, kind, metal, smooth=6))
    p = Parts()
    pauldrons(p, 0.014 if dark else 0.006, 3 if dark else 2)
    for s in ("r", "l"):
        p.limb(J[s + "_el"].lerp(J[s + "_wr"], 0.12), J[s + "_el"].lerp(J[s + "_wr"], 0.92), 0.058, 0.046)
        p.sphere(J[s + "_el"], 0.06)
        p.limb(J[s + "_sh"].lerp(J[s + "_el"], 0.4), J[s + "_sh"].lerp(J[s + "_el"], 0.9), 0.07, 0.06)
    objs.append(solid(p, kind + "_arms", metal, smooth=3))
    p = Parts()
    p.torus((0, 0.012, 1.47), 0.09, 0.016, flat=0.85)  # gorget
    for z, r in ((1.05, 0.2), (0.95, 0.205), (0.86, 0.225)):
        p.torus((0, 0.012, z), r + (0.008 if dark else 0), 0.009, flat=0.71)
    for s in ("r", "l"):
        p.torus(J[s + "_el"].lerp(J[s + "_wr"], 0.92), 0.05, 0.008,
                rot=mat_to(J[s + "_el"], J[s + "_wr"]).to_3x3().to_4x4())
    objs.append(p.obj(kind + "_trim", trim))
    if dark:
        p = Parts()
        p.ellipsoid((0, -0.165, 1.29), (0.045, 0.012, 0.045), seg=24)
        for k in range(8):
            a = k * math.pi / 4
            d = V((math.cos(a), 0, math.sin(a)))
            p.limb(V((0, -0.168, 1.29)) + d * 0.05, V((0, -0.165, 1.29)) + d * 0.085, 0.01, 0.002, seg=8)
        objs.append(p.obj(kind + "_sun", gold()))
    return objs


def helm():
    iron = steel("helm_iron", (0.45, 0.46, 0.48, 1), 0.38)
    face = faces()[0]
    objs = [shell(face, "iron_helm", iron, 0.024, [((0, 0, 1.70), (0, 0, 1))])]
    p = Parts()
    p.torus((0, 0.014, 1.70), 0.108, 0.011, flat=1.16)
    p.box((0, -0.112, 1.665), (0.016, 0.012, 0.085))
    for sx in (-1, 1):
        p.box((sx * 0.092, -0.03, 1.635), (0.014, 0.075, 0.1), rot=Matrix.Rotation(sx * 0.12, 4, "Y"))
    p.limb((0, 0.014, 1.80), (0, 0.014, 1.86), 0.025, 0.004)
    objs.append(p.obj("iron_helm_band", steel("helm_band", (0.5, 0.4, 0.22, 1), 0.35)))
    return turn_head(objs)


def shield():
    c = J["l_fist"] + V((0.02, -0.075, 0.02))
    rot = Matrix.Rotation(-0.3 - YAW, 4, "Z") @ Matrix.Rotation(math.pi / 2, 4, "X")
    paint = material("shield_paint", srgb(34, 52, 96), rough=0.7, noise=0.3, scale=25, bump=0.2)
    ochre = material("shield_ochre", srgb(196, 140, 52), rough=0.7, noise=0.3, scale=25)
    iron = steel("shield_iron", (0.38, 0.38, 0.4, 1), 0.4)
    objs = []
    p = Parts()
    bmesh.ops.create_cone(p.bm, cap_ends=True, segments=48, radius1=0.27, radius2=0.25, depth=0.03,
                          matrix=Matrix.Translation(c) @ rot)
    objs.append(p.obj("round_shield", paint))
    p = Parts()
    for k in range(8):
        a = k * math.pi / 4 + math.pi / 8
        d = rot @ V((math.cos(a), math.sin(a), 0))
        n = rot @ V((0, 0, 1))
        p.limb(c + n * 0.016 + d * 0.07, c + n * 0.016 + d * 0.23, 0.022, 0.006, seg=6, flat=0.2)
    objs.append(p.obj("shield_rays", ochre))
    p = Parts()
    p.torus(c, 0.268, 0.014, rot=rot)
    n = rot @ V((0, 0, 1))
    p.ellipsoid(c + n * 0.02, (0.06, 0.06, 0.035), rot=rot)
    for k in range(12):
        a = k * math.pi / 6
        p.sphere(c + n * 0.016 + rot @ V((math.cos(a) * 0.24, math.sin(a) * 0.24, 0)), 0.008, seg=8)
    objs.append(p.obj("shield_boss", iron))
    return objs


def boots():
    objs = []
    p = Parts()
    for s in ("r", "l"):
        foot(p, s, grow=0.024, height=0.07)
        top = J[s + "_kn"].lerp(J[s + "_an"], 0.22)
        p.limb(J[s + "_an"], top, 0.058, 0.08)
    objs.append(solid(p, "leather_boots", leather(), smooth=4))
    p = Parts()
    for s in ("r", "l"):
        top = J[s + "_kn"].lerp(J[s + "_an"], 0.22)
        p.torus(top, 0.082, 0.016, rot=mat_to(J[s + "_an"], J[s + "_kn"]).to_3x3().to_4x4())
        p.torus(J[s + "_an"] + V((0, 0, 0.0)), 0.062, 0.008)
    objs.append(p.obj("boot_cuffs", leather_dark()))
    return objs


def belt():
    objs = []
    p = Parts()
    p.loft([(0.985, 0.205, 0.142, 0.014), (1.045, 0.196, 0.137, 0.014)], power=2.2)
    objs.append(thicken(p.obj("leather_belt", leather_dark()), 0.006))
    p = Parts()
    p.box((0, -0.148, 1.015), (0.07, 0.014, 0.07))
    objs.append(p.obj("buckle", brass(), smooth=False))
    p = Parts()
    p.box((0.15, -0.1, 0.94), (0.08, 0.05, 0.1), rot=Matrix.Rotation(-0.6, 4, "Z"))
    objs.append(solid(p, "pouch", leather(), voxel=0.006, smooth=3))
    return objs


def cloak():
    """A wool cloak hanging from the shoulders behind the body, wider and folded towards its hem."""
    wool = material("cloak_wool", srgb(110, 26, 24), rough=0.9, noise=0.3, scale=60, bump=0.2, sheen=0.5)
    bm = bmesh.new()
    rows = []
    nz, na = 30, 48
    for i in range(nz + 1):
        t = i / nz
        z = 1.46 - t * 1.12
        rx = 0.2 + 0.15 * t ** 0.8
        ry = 0.12 + 0.12 * t
        span = math.radians(95 + 30 * t)
        row = []
        for j in range(na + 1):
            a = -span + 2 * span * j / na
            fold = 0.03 * t * math.sin(9 * a + 1.3) + 0.012 * t * math.sin(23 * a)
            x = (rx + fold) * math.sin(a)
            y = 0.03 + (ry + fold) * math.cos(a)
            row.append(bm.verts.new((x, y, z)))
        rows.append(row)
    for r0, r1 in zip(rows, rows[1:]):
        for j in range(na):
            bm.faces.new((r0[j], r0[j + 1], r1[j + 1], r1[j]))
    me = bpy.data.meshes.new("wool_cloak")
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new("wool_cloak", me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(wool)
    for poly in me.polygons:
        poly.use_smooth = True
    sub = ob.modifiers.new("sub", "SUBSURF")
    sub.levels = 1
    sub.render_levels = 1
    thicken(ob, 0.012)
    p = Parts()
    p.torus((0, 0.02, 1.47), 0.12, 0.018, flat=0.8)
    trim = material("cloak_trim", srgb(170, 120, 50), rough=0.6, noise=0.2, scale=90)
    return [ob, p.obj("cloak_collar", trim)]


def import_item(model):
    """An item's game model (media/models/items/<model>.md3) with its texture, frame 0."""
    import md3_import
    ob = md3_import.import_md3(os.path.join(REPO, "media", "models", "items", model + ".md3"))
    if ob.data.shape_keys:
        ob.shape_key_clear()  # frame 0, the bow at rest
    nt = ob.data.materials[0].node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.35
    for node in list(nt.nodes):
        if node.type == "TEX_IMAGE":
            # its alpha is the engine's metal mask (docs/modeling.md: 255 matte), not a cut-out
            node.image.alpha_mode = "CHANNEL_PACKED"
            inv = nt.nodes.new("ShaderNodeMath")
            inv.operation = "MULTIPLY_ADD"
            inv.inputs[1].default_value = -0.85
            inv.inputs[2].default_value = 0.85
            nt.links.new(node.outputs["Alpha"], inv.inputs[0])
            nt.links.new(inv.outputs[0], bsdf.inputs["Metallic"])
    return ob


def amulet():
    ob = import_item("amulet_health")
    fit_object(ob, 0.09, V((0, -0.175, 1.31)))
    p = Parts()
    for s in (-1, 1):
        p.limb((s * 0.075, -0.03, 1.47), (s * 0.06, -0.13, 1.40), 0.004, 0.004, seg=6)
        p.limb((s * 0.06, -0.13, 1.40), (0, -0.17, 1.35), 0.004, 0.004, seg=6)
    return [ob, p.obj("amulet_cord", material("cord", srgb(60, 40, 24), rough=0.8))]


def fit_object(ob, size, centre):
    """Scales the object to `size` (its largest side) and moves its bounding box centre to `centre`."""
    bpy.context.view_layer.update()
    pts = [ob.matrix_world @ V(c) for c in ob.bound_box]
    lo = V((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = V((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    k = size / max(hi - lo)
    ob.scale = (k, k, k)
    ob.location = centre - (lo + hi) / 2 * k


# A held weapon, upright in the right fist, blade up, its flat side to the camera (MM's way; its picture tight, MM's
# cells): its model (media/models/items/<model>.md3; none: built here), its length on the doll (metres; shorter than
# real so it keeps MM's cells: a sword 1 x 4, a staff 1 x 5; the spear the grid's full 9 rows) and its grip's height above its lowest point (a fraction
# of that length), where the fist holds it.
WEAPONS = {
    "dagger": ("dagger", 0.38, 0.14), "hunting_knife": (None, 0.36, 0.14), "club": ("club", 0.58, 0.14),
    "mace": ("mace", 0.58, 0.14), "spear": ("spear", 1.8, 0.45), "sword": ("sword", 0.8, 0.09),
    "axe": (None, 0.5, 0.18), "staff": (None, 1.0, 0.36),
}
# A ranged weapon slung upright on the back: its model, its length and its centre (in the unturned stance).
RANGED = {
    "bow": ("bow", 1.0, V((0.13, 0.14, 1.2))), "composite_bow": ("composite_bow", 0.95, V((0.13, 0.14, 1.2))),
    "sling": ("sling", 0.4, V((-0.2, 0.08, 0.84))),
}


def built_weapon(item, length):
    wood = material("haft", srgb(110, 72, 38), rough=0.6, stripes=("Z", 30.0, 0.35), bump=0.2)
    iron = steel("blade_steel", (0.62, 0.63, 0.66, 1), 0.25)
    grip = leather_dark()
    objs = []
    if item == "staff":
        p = Parts()
        p.limb((0, 0, 0.03), (0, 0, length - 0.06), 0.017, 0.02, seg=12)
        for z in (0.33 * length, 0.62 * length, 0.8 * length):
            p.ellipsoid((0.006, 0, z), (0.024, 0.022, 0.03))
        p.ellipsoid((0, 0, length - 0.06), (0.034, 0.034, 0.06))
        objs.append(solid(p, item, wood, voxel=0.003, smooth=2))
        p = Parts()
        p.limb((0, 0, 0.0), (0, 0, 0.07), 0.02, 0.02, seg=12)
        objs.append(p.obj(item + "_shoe", iron))
    elif item == "axe":
        p = Parts()
        p.limb((0, 0, 0.0), (0, 0, length), 0.016, 0.02, seg=12)
        objs.append(p.obj(item, wood))
        p = Parts()
        bm = p.bm
        top, w = length - 0.04, 0.2
        pts = [(-0.03, top + 0.05), (-0.03, top - 0.07), (-w, top - 0.12), (-w - 0.02, top + 0.02), (-w, top + 0.13)]
        front = [bm.verts.new((x, -0.012 if x > -0.05 else -0.004, z)) for x, z in pts]
        back = [bm.verts.new((x, 0.012 if x > -0.05 else 0.004, z)) for x, z in pts]
        bm.faces.new(front[::-1])
        bm.faces.new(back)
        for i in range(len(pts)):
            j = (i + 1) % len(pts)
            bm.faces.new((front[i], front[j], back[j], back[i]))
        p.box((0.0, 0, top), (0.05, 0.04, 0.1))
        objs.append(p.obj(item + "_head", iron, smooth=False))
    else:  # hunting knife
        p = Parts()
        p.limb((0, 0, 0.0), (0, 0, 0.11), 0.014, 0.016, seg=12)
        objs.append(p.obj(item, grip))
        p = Parts()
        bm = p.bm
        prof = [(-0.016, 0.12), (0.016, 0.12), (0.014, 0.3), (-0.004, length), (-0.016, 0.22)]
        front = [bm.verts.new((x, -0.003, z)) for x, z in prof]
        back = [bm.verts.new((x, 0.003, z)) for x, z in prof]
        bm.faces.new(front[::-1])
        bm.faces.new(back)
        for i in range(len(prof)):
            j = (i + 1) % len(prof)
            bm.faces.new((front[i], front[j], back[j], back[i]))
        p.box((0, 0, 0.115), (0.07, 0.02, 0.014))
        objs.append(p.obj(item + "_blade", iron, smooth=False))
    return objs


def weapon_objects(model, length, item):
    """The weapon upright, its lowest point at the origin, `length` tall: one joined parent object."""
    if model:
        ob = import_item(model)
        bpy.context.view_layer.update()
        pts = [V(c) for c in ob.bound_box]
        lo = V((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
        hi = V((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
        k = length / (hi.z - lo.z)
        ob.data.transform(Matrix.Diagonal(V((k, k, k))).to_4x4() @ Matrix.Translation(-V(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))))
        return [ob]
    return built_weapon(item, length)


def held(item):
    model, length, grip = WEAPONS[item]
    objs = weapon_objects(model, length, item)
    m = Matrix.Translation(posed_point(J["r_fist"]) + V((0.0, -0.005, 0.0))) @ Matrix.Translation(V((0, 0, -grip * length)))
    for o in objs:
        o.data.transform(m)
    return objs


def on_back(item):
    model, length, centre = RANGED[item]
    objs = weapon_objects(model, length, item)
    m = Matrix.Translation(posed_point(centre)) @ Matrix.Translation(V((0, 0, -length / 2)))
    for o in objs:
        o.data.transform(m)
    return objs


# The fitted items: id -> (builder, whether the base body cuts it: it wraps the body).
# Worn pieces are built in the unturned stance and turned with the figure (`pose`); weapons place themselves upright.
ITEM_LAYERS = {
    "leather_armour": (lambda: pose(body_armour("leather_armour")), True),
    "plate_armour": (lambda: pose(body_armour("plate_armour")), True),
    "knights_plate": (lambda: pose(body_armour("knights_plate")), True),
    "iron_helm": (lambda: pose(helm()), True),
    "round_shield": (lambda: pose(shield()), False),
    "leather_boots": (lambda: pose(boots()), True),
    "leather_belt": (lambda: pose(belt()), True),
    "wool_cloak": (lambda: pose(cloak()), False),
    "amulet": (lambda: pose(amulet()), False),
}
for _w in WEAPONS:
    ITEM_LAYERS[_w] = ((lambda w=_w: held(w)), False)
for _w in RANGED:
    ITEM_LAYERS[_w] = ((lambda w=_w: on_back(w)), False)


# ---------------------------------------------------------------- layers


def layer(path, shown, holdout=(), hidden=(), opaque=False):
    """Renders the objects `shown` (and `holdout` as holes): every other mesh stays in the scene for its shadows and
    light, unseen by the camera; `hidden` ones are left out altogether."""
    shown, holdout, hidden = set(shown), set(holdout), set(hidden)
    for o in bpy.context.scene.objects:
        if o.type != "MESH":
            continue
        o.hide_render = o in hidden
        o.visible_camera = o in shown or o in holdout
        o.is_holdout = o in holdout
    bpy.context.scene.render.film_transparent = not opaque
    bpy.context.scene.render.image_settings.color_mode = "RGB" if opaque else "RGBA"
    render(path)


def remove(objs):
    for o in objs:
        bpy.data.objects.remove(o)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--only", default="")
    ap.add_argument("--samples", type=int, default=48)
    args = ap.parse_args(argv)
    os.makedirs(args.out, exist_ok=True)
    setup_scene(args.samples)
    only = [n for n in args.only.split(",") if n]

    def wanted(name):
        return not only or name in only

    out = lambda name: os.path.join(args.out, name + ".png")  # noqa: E731
    room_objs = room()
    # the stand-in body: shadows and holdouts in the room and item layers
    grey = material("stand_in", (0.5, 0.5, 0.5, 1))
    p = Parts()
    torso(p, arms_to=1.8, legs_to=2)
    for s in ("r", "l"):  # no fists nor wrists: they would cut holes in the armour's sleeves (the grid picture)
        foot(p, s)
    stand_in = [solid(p, "stand_in", grey, smooth=12)]
    p = Parts()
    head_parts(p, faces()[0])
    stand_in.append(solid(p, "stand_in_head", grey, voxel=0.004, smooth=4))
    turn_head(stand_in[1:])
    pose(stand_in)
    # the slots' places on the doll's picture (ANCHORS in src/rules/character_screen.cpp)
    cam = bpy.context.scene.camera
    from bpy_extras.object_utils import world_to_camera_view
    for name in ("r_fist", "l_fist", "neck", "head"):
        q = world_to_camera_view(bpy.context.scene, cam, posed_point(J[name]))
        print("ANCHOR", name, round(q.x * DOLL_W), round((1 - q.y) * DOLL_H))
    if wanted("room"):
        layer(out("room"), room_objs, opaque=True)
    for item, (build, wraps) in ITEM_LAYERS.items():
        if not wanted(item):
            continue
        objs = build()
        layer(out(item), objs, holdout=stand_in if wraps else ())
        remove(objs)
    for n, face in enumerate(faces()):
        if not wanted("figure_%d" % n) and not wanted("hand_%d" % n):
            continue
        objs = figure(face, n)
        if wanted("figure_%d" % n):
            layer(out("figure_%d" % n), objs, hidden=stand_in)
        if wanted("hand_%d" % n):
            hand = pose([right_fist(objs[0].data.materials[0], "hand")])[0]
            layer(out("hand_%d" % n), [hand], hidden=stand_in)
            objs.append(hand)
        remove(objs)


if __name__ == "__main__":
    main()
