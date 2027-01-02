"""The paper doll of the character's screen (plan inventory-screen, design.md Items "Pictures and the paper doll"):
a figure per portrait (its MPFB body from doll_body.py, all in one pose; its hair, beard, headgear and clothes after
tools/portraits.py's FACES), the worn items fitted on the envelope (the widest of the 8 variety bodies at each part;
plan baltic-faces: the later bodies' builds keep within them), and the room behind, all rendered from one camera so every layer lines up on the doll's picture (DOLL_W x DOLL_H pixels,
ITEM_CELL_PIXELS a grid cell).

    CLI:  blender -b --python tools/blender/models/paper_doll.py -- --out DIR [--only room,figure_3,hand_3,sword]
              [--samples N]

Writes DIR/<layer>.png, each the whole doll frame, RGBA (the room RGB): `room`, `figure_<n>` and `hand_<n>` (the
right fist alone, drawn over the main-hand weapon) per portrait n, and one per fitted item id (ITEM_LAYERS). Run it
through tools/paper_doll.py, which crops the item layers into media/textures/inventory/ and writes their offsets.

Blender space: Z up, metres, the figure stands at the origin facing -Y (the camera); its right hand (the main hand)
is at -X, on the viewer's left, its left arm (the shield) at +X. The figures' parts are regions of the posed MPFB
mesh (`doll_body.region`: by its vertex groups, grown out); the armour is lofted on the envelope's measured trunk,
hair and helmets are shells grown from the head. Lights and camera are the same for every layer; in a layer the other
objects are hidden from the camera but still cast shadows, and a worn piece that wraps the body (armour, boots, belt,
helm) has the stand-in (the envelope's skin) as a holdout, so the body in front of it cuts it.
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
sys.path.insert(0, os.path.join(REPO, "tools"))
import media_paths  # noqa: E402  (plan media-groups: files in group folders)
sys.path.insert(0, os.path.join(REPO, "tools", "blender"))
sys.path.insert(0, HERE)

sys.path.insert(0, os.path.join(REPO, "tools", "textures"))
import doll_body  # noqa: E402
import doll_cloth  # noqa: E402
import doll_hair  # noqa: E402
import doll_strands  # noqa: E402
import duke_sign  # noqa: E402

# The doll's picture: DOLL_W x DOLL_H pixels (DOLL_PICTURE_W, _H in src/rules/character_screen.h), PX_PER_M at the
# figure's plane, the floor FLOOR_PX above the bottom edge.
DOLL_W, DOLL_H = 608, 656
PX_PER_M = 310.0
FLOOR_PX = 30
CAM_DIST = 6.0

# ---------------------------------------------------------------- the portraits' looks


def faces():
    """tools/portraits.py's FACES (the 24 portraits' skin, hair, beard, headgear, clothes), read from its source, each
    with its `female` from content/tables/portraits.tsv (as portraits.py adds it: a woman's tunic is a long dress)."""
    src = open(os.path.join(REPO, "tools", "portraits.py"), encoding="utf-8").read()
    for node in ast.parse(src).body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "FACES":
            out = eval(compile(ast.Expression(node.value), "portraits.py", "eval"), {"dict": dict})  # noqa: S307
            with open(os.path.join(REPO, "content", "tables", "portraits.tsv"), encoding="utf-8") as f:
                rows = [x.rstrip("\n").split("\t") for x in f if x.strip() and not x.startswith("#")][1:]
            for row in rows:
                out[int(row[0])]["female"] = row[1] == "female"
            return out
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


# ---------------------------------------------------------------- the bodies (doll_body.py: MPFB2)

# The pose's joints and the trunk's sections, measured on the posed bodies by `init_bodies` (metres, the unturned
# stance): MM8's relaxed stance, the arms down, the right (-X) fist round the main-hand weapon's upright grip, the left
# (+X) forearm forward under the shield, the weight on the right leg. Every layer is then turned by YAW (`pose`); the
# head is already turned back towards the camera by doll_body's pose (HEAD_TURN about its neck).
J = {}
# The trunk of the widest body (the envelope) from the crotch to the neck: (z, half width, half depth, centre y).
TRUNK = []
TRUNK_Z = (0.84, 0.9, 0.96, 1.02, 1.08, 1.14, 1.2, 1.26, 1.32, 1.38, 1.43, 1.47, 1.5, 1.53)
YAW = -0.35  # radians about Z: the left (shield) side comes towards the camera
HEAD_TURN = doll_body.HEAD_TURN
BODY = None  # doll_body.Bodies
ENV = None  # the envelope: per vertex the outermost of the 8 posed bodies (all the MPFB mesh, helpers too)
W = {}  # per vertex weights of the reference's groups (see init_bodies)
ARMS = ("upperarm", "lowerarm", "wrist", "finger", "metacarpal")
HANDS = ("wrist", "finger", "metacarpal")
LEGS = ("upperleg", "lowerleg", "foot", "toe")


def init_bodies():
    """Builds the reference, the envelope and the joints (J, TRUNK) every layer is placed by."""
    global BODY, ENV
    BODY = doll_body.Bodies()
    ENV = BODY.envelope()
    for o in (ENV, BODY.ref):
        o["skip"] = True  # never rendered (`layer`)
    ref = BODY.ref
    W["body"] = BODY.weights("body")
    W["tights"] = BODY.weights("helper-tights")
    W["skirt"] = BODY.weights("helper-skirt")
    W["lips"] = BODY.weights("lips")
    W["ears"] = BODY.weights("ears")
    W["arms"] = doll_body.weights_of(ref, ARMS)
    W["legs"] = doll_body.weights_of(ref, LEGS)
    W["feet"] = doll_body.weights_of(ref, ("foot", "toe"))
    for side in "RL":
        W["hand" + side] = [min(1.0, a + b) for a, b in zip(
            doll_body.weights_of(ref, tuple(h for h in HANDS if h != "wrist")),
            doll_body.weights_of(ref, ("wrist." + side,), exact=True))]
        W["hand" + side] = [w if (ref.data.vertices[i].co.x < 0) == (side == "R") else 0.0
                            for i, w in enumerate(W["hand" + side])]
        W["fore" + side] = doll_body.weights_of(ref, ("lowerarm01." + side, "lowerarm02." + side), exact=True)
    for s, side in (("r", "R"), ("l", "L")):
        J[s + "_sh"] = BODY.joint("upperarm01." + side)
        J[s + "_el"] = BODY.joint("lowerarm01." + side)
        J[s + "_wr"] = BODY.joint("wrist." + side)
        J[s + "_hip"] = BODY.joint("upperleg01." + side)
        J[s + "_kn"] = BODY.joint("lowerleg01." + side)
        J[s + "_an"] = BODY.joint("foot." + side)
        # the fist's hole: between the curled fingers' middle joints and the palm
        fingers = doll_body.weights_of(ref, tuple("finger%d-2.%s" % (f, side) for f in (2, 3, 4, 5)), exact=True)
        palm = doll_body.weights_of(ref, tuple("metacarpal%d.%s" % (f, side) for f in (1, 2, 3, 4)), exact=True)
        a = centroid(ENV, fingers)
        b = centroid(ENV, palm)
        J[s + "_fist"] = a.lerp(b, 0.5)
    J["neck"] = BODY.joint("neck01")
    J["neck_top"] = BODY.joint("head")
    J["head"] = BODY.head_frame(ENV).translation.copy()
    TRUNK[:] = []
    for z in TRUNK_Z:
        pts = [v.co for i, v in enumerate(ENV.data.vertices)
               if W["tights"][i] > 0.5 and W["arms"][i] < 0.3 and abs(v.co.z - z) < 0.012]
        hx = max(abs(p.x) for p in pts)
        front, back = min(p.y for p in pts), max(p.y for p in pts)
        TRUNK.append((z, hx, (back - front) / 2, (back + front) / 2))
    print("TRUNK", [tuple(round(x, 3) for x in t) for t in TRUNK])


def centroid(ob, weights, threshold=0.5):
    pts = [v.co for i, v in enumerate(ob.data.vertices) if weights[i] > threshold]
    return sum(pts, V()) / len(pts)


def ring(z, grow=0.0):
    """The trunk's section at height z (interpolated): (z, half width, half depth, centre y), `grow` larger."""
    rows = TRUNK
    if z <= rows[0][0]:
        r = rows[0]
    elif z >= rows[-1][0]:
        r = rows[-1]
    else:
        i = max(k for k in range(len(rows) - 1) if rows[k][0] <= z)
        a, b = rows[i], rows[i + 1]
        t = (z - a[0]) / (b[0] - a[0])
        r = tuple(a[j] + (b[j] - a[j]) * t for j in range(4))
    return (z, r[1] + grow, r[2] + grow, r[3])


def front_of(z, grow=0.0):
    """The point at the trunk's front at height z, `grow` out."""
    _, _, ry, cy = ring(z, grow)
    return V((0, cy - ry, z))


def band(p, z, grow, minor, flat_scale=1.0):
    """A ring round the trunk at height z (a belt's edge, a trim)."""
    _, rx, ry, cy = ring(z, grow)
    p.torus((0, cy, z), rx, minor, flat=ry / rx * flat_scale)


def posed_point(v):
    return Matrix.Rotation(YAW, 4, "Z") @ V(v)


def pose(objs):
    """The objects (built in the unturned stance) turned by YAW, their object transforms applied first."""
    for o in objs:
        o.data.transform(o.matrix_basis)
        o.matrix_basis = Matrix.Identity(4)
        o.data.transform(Matrix.Rotation(YAW, 4, "Z"))
    return objs


def trunk_rings(grow, lo, hi, step=0.03):
    zs = [z for z in TRUNK_Z if lo < z < hi]
    zs = sorted(set([lo] + zs + [hi]))
    out = []
    for a, b in zip(zs, zs[1:]):
        n = max(1, round((b - a) / step))
        out += [ring(a + (b - a) * k / n, grow) for k in range(n)]
    out.append(ring(hi, grow))
    return out


def torso(p, grow=0.0, lo=0.84, hi=1.53, arms_to=None, flare=0.0):
    """The trunk, `grow` metres larger, between heights lo and hi (a `flare` widens it towards lo: a skirt); the arms
    down to `arms_to` (0 the shoulder, 1 the elbow, 2 the wrist, between: part of the forearm)."""
    g = grow
    rings = trunk_rings(g, lo, hi)
    if flare and rings:
        z0 = rings[0][0]
        top = min(hi, 1.06)
        rings = [(z, rx + flare * max(0.0, (top - z) / (top - z0)) ** 1.5,
                  ry + flare * 0.8 * max(0.0, (top - z) / (top - z0)) ** 1.5, cy) for z, rx, ry, cy in rings]
    if rings:
        p.loft(rings)
    if arms_to is None:
        return
    for s in ("r", "l"):
        p.ellipsoid(J[s + "_sh"] + V((0, 0, 0.01)), (0.062 + g, 0.064 + g, 0.066 + g))  # deltoid
        if arms_to >= 1:
            p.limb(J[s + "_sh"], J[s + "_el"], 0.055 + g, 0.045 + g)
        if arms_to > 1:
            end = J[s + "_el"].lerp(J[s + "_wr"], min(1.0, arms_to - 1))
            p.limb(J[s + "_el"], end, 0.045 + g, 0.036 + g)


# ---------------------------------------------------------------- the heads

# The old primitive head's frame, kept for the hair's and the headgear's shapes: built about OLD_EYES (the eyes'
# midpoint) and moved onto a body's head by its `head_frame` (Head.old).
OLD_EYES = V((0, -0.073, 1.688))
OLD_EYE_SPAN = 0.062


class Head:
    """A posed body's head: `src` the posed MPFB mesh (whole), `old` the matrix from the old head frame to it."""

    def __init__(self, src):
        self.src = src
        (r, _), (l, _) = BODY.eyes(src)
        span = (l - r).length
        k = span / OLD_EYE_SPAN
        self.frame = BODY.head_frame(src)
        self.old = self.frame @ Matrix.Diagonal(V((k, k, k))).to_4x4() @ Matrix.Translation(-OLD_EYES)
        self.zcut = J["neck"].z - 0.03

    def point(self, v):
        return self.old @ V(v)

    def plane(self, co, no):
        return self.old @ V(co), (self.old.to_3x3().inverted().transposed() @ V(no)).normalized()

    def region(self, name, grow):
        """The head and neck's skin (the body's vertices above the neck's base), `grow` out, closed."""
        zc = self.zcut
        return doll_body.region(self.src, lambda i, co: W["body"][i] > 0.5 and co.z > zc, 0, name, grow=grow)


# The neutral head an idle frame's garments and headgear are cut by (plan living-portraits; none: the figure's own):
# a turned head's then have the neutral one's edges, no faces more or less at the neck.
CUT_BY = None
# Where the eyes look (a direction in the body's frame, before YAW; none: ahead, as the head): a person's turned head
# with the eyes on the viewer (villagers.py's `pose`, plan family-easter-egg).
GAZE = None


def cut_region(src, keep, name, grow):
    """The faces of the body `src` where keep(i, co), `grow` out, its edges straightened; with CUT_BY `co` is where
    the vertex is on that head's body."""
    if CUT_BY:
        at = CUT_BY.src.data.vertices
        return doll_body.region(src, lambda i, co: keep(i, at[i].co), 0, name, grow=grow, fill=False,
                                smooth=EDGE_SMOOTH)
    return doll_body.region(src, keep, 0, name, grow=grow, fill=False, smooth=EDGE_SMOOTH)


def remesh(ob, voxel, smooth, factor=0.6):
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


def join(ob, others):
    """Adds the other objects' meshes to ob (and deletes them)."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    for o in others:
        o.data.transform(o.matrix_basis)
        bm.from_mesh(o.data)
        me = o.data
        bpy.data.objects.remove(o)
        bpy.data.meshes.remove(me)
    bm.to_mesh(ob.data)
    bm.free()
    return ob


def shell(head, name, mat, grow, keep, voxel=0.003, extra=None, smooth=4):
    """The head grown by `grow`, `extra` parts (the old head frame) added, cut by the planes in `keep` ((point,
    normal) in the old head frame: the side the normal points to stays)."""
    ob = head.region(name, grow)
    if extra:
        p = Parts()
        extra(p)
        e = p.obj(name + "_extra", mat)
        e.data.transform(head.old)
        join(ob, [e])
    remesh(ob, voxel, smooth)
    for co, no in keep:
        cut(ob, *head.plane(co, no))
    ob.data.materials.clear()
    ob.data.materials.append(mat)
    return ob


def old_parts(head, build, name, mat, solid_voxel=None, smooth=3):
    """Parts built in the old head frame, moved onto the head (joined into one closed surface by `solid_voxel`)."""
    p = Parts()
    build(p)
    ob = solid(p, name, mat, voxel=solid_voxel, smooth=smooth) if solid_voxel else p.obj(name, mat)
    ob.data.transform(head.old)
    return ob


# The lines of an old skin (plan women-headdress), from MakeHuman's own old skins (CC0): their fine light and dark over
# their mean, on the base mesh's UVs.
OLD_SKINS = {True: "old_caucasian_female/old_lightskinned_female_diffuse.png",
             False: "old_caucasian_male/old_lightskinned_male_diffuse.png"}
LINES_BLUR = 26  # pixels of the 2048 texture: what is broader than this is no line
LINES_GAIN, LINES_DEEP = 2.6, 0.0018  # how dark the lines are (a power of the detail); metres of their relief


def skin_lines(female):
    """The image of an old skin's lines: 0.5 the mean, below it a line."""
    import numpy as np

    name = "skin_lines_%s" % ("f" if female else "m")
    if name in bpy.data.images:
        return bpy.data.images[name]
    old = bpy.data.images.load(os.path.join(doll_hair.DATA, "skins", OLD_SKINS[female]), check_existing=True)
    w, h = old.size
    px = np.empty(w * h * 4, np.float32)
    old.pixels.foreach_get(px)
    lum = px.reshape(h, w, 4)[..., :3] @ np.array([0.3, 0.59, 0.11], np.float32)
    mean, r = lum, LINES_BLUR
    for _ in range(3):  # box blurs: near a Gaussian
        for axis in (0, 1):
            c = np.cumsum(np.concatenate([np.take(mean, range(-r - 1, 0), axis), mean, np.take(mean, range(r), axis)], axis), axis)
            n = mean.shape[axis]
            mean = (np.take(c, range(2 * r + 1, n + 2 * r + 1), axis) - np.take(c, range(n), axis)) / (2 * r + 1)
    detail = np.clip(0.5 * lum / np.maximum(mean, 1e-3), 0.0, 1.0)
    out = np.ones((h, w, 4), np.float32)
    out[..., :3] = detail[..., None]
    img = bpy.data.images.new(name, w, h, float_buffer=True, is_data=True)
    img.pixels.foreach_set(out.ravel())
    img.update()
    return img


def lined(nt, bsdf, colour, face):
    """The colour socket darkened along the lines and the skin creased by them, by the vertex value "lines"."""
    uv = nt.nodes.new("ShaderNodeUVMap")
    uv.uv_map = SKIN_UV
    tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = skin_lines(bool(face.get("female")))
    nt.links.new(uv.outputs["UV"], tex.inputs["Vector"])
    amount = nt.nodes.new("ShaderNodeAttribute")
    amount.attribute_name = "lines"

    def maths(op, a, b):
        n = nt.nodes.new("ShaderNodeMath")
        n.operation = op
        for k, x in enumerate((a, b)):
            if isinstance(x, float):
                n.inputs[k].default_value = x
            else:
                nt.links.new(x, n.inputs[k])
        return n.outputs["Value"]
    dark = maths("POWER", maths("MULTIPLY", tex.outputs["Color"], 2.0), maths("MULTIPLY", amount.outputs["Fac"], LINES_GAIN))
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.blend_type = "MULTIPLY"
    mix.inputs["Factor"].default_value = 1.0
    nt.links.new(colour, mix.inputs["A"])
    nt.links.new(dark, mix.inputs["B"])
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Distance"].default_value = LINES_DEEP * 8
    nt.links.new(maths("MULTIPLY", amount.outputs["Fac"], 0.9), bump.inputs["Strength"])
    nt.links.new(tex.outputs["Color"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return mix.outputs["Result"]


SKIN_UV = "UVMap"


def skin_material(name, face, lines=0.0):
    """The skin: its colour from the vertex colour "paint" (the lips painted on it), a little subsurface; `lines` above
    0: an old skin's lines (`lined`)."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.5
    bsdf.inputs["Subsurface Weight"].default_value = 0.05
    bsdf.inputs["Subsurface Scale"].default_value = 0.008
    attr = nt.nodes.new("ShaderNodeAttribute")
    attr.attribute_name = "paint"
    n = nt.nodes.new("ShaderNodeTexNoise")
    n.inputs["Scale"].default_value = 80.0
    n.inputs["Detail"].default_value = 6.0
    ramp = nt.nodes.new("ShaderNodeMapRange")
    nt.links.new(n.outputs["Fac"], ramp.inputs["Value"])
    ramp.inputs["From Min"].default_value = 0.3
    ramp.inputs["From Max"].default_value = 0.7
    ramp.inputs["To Min"].default_value = 0.93
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.blend_type = "MULTIPLY"
    mix.inputs["Factor"].default_value = 1.0
    nt.links.new(attr.outputs["Color"], mix.inputs["A"])
    nt.links.new(ramp.outputs["Result"], mix.inputs["B"])
    out = mix.outputs["Result"]
    if face.get("skin_asset"):
        out = photo_skin(nt, out, face["skin_asset"], face.get("skin_mix", 1.0))
        bsdf.inputs["Roughness"].default_value = 0.62
        bsdf.inputs["Specular IOR Level"].default_value = 0.3
    if face.get("philtrum") or face.get("folds"):
        out = lip_grooves(nt, bsdf, out, face)
    if lines:
        out = lined(nt, bsdf, out, face)
    nt.links.new(out, bsdf.inputs["Base Color"])
    return m


def lip_grooves(nt, bsdf, colour, face):
    """The groove between the nose and the upper lip (`philtrum`, 0 to 1) and the folds from the nostrils to the mouth's
    corners (`folds`), which MPFB's targets barely make: a bump and a shade, finer than the mesh, placed by paint_skin's
    "lip_at" (millimetres from the middle of the upper lip's edge; its third the mouth's half width)."""
    def op(kind, a, b=None):
        n = nt.nodes.new("ShaderNodeMath")
        n.operation = kind
        for socket, x in zip(n.inputs, (a, b)):
            if isinstance(x, (int, float)):
                socket.default_value = x
            elif x is not None:
                nt.links.new(x, socket)
        return n.outputs[0]

    def bell(x, width):
        q = op("DIVIDE", x, width)
        return op("EXPONENT", op("MULTIPLY", op("MULTIPLY", q, q), -1.0))

    def step(x, e0, e1):
        n = nt.nodes.new("ShaderNodeMapRange")
        n.interpolation_type = "SMOOTHSTEP"
        nt.links.new(x, n.inputs["Value"])
        n.inputs["From Min"].default_value, n.inputs["From Max"].default_value = e0, e1
        return n.outputs["Result"]

    at = nt.nodes.new("ShaderNodeAttribute")
    at.attribute_name = "lip_at"
    axes = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(at.outputs["Vector"], axes.inputs[0])
    x, z = op("ABSOLUTE", axes.outputs[0]), axes.outputs[1]
    window = op("MULTIPLY", step(z, 0.0, 2.0), op("SUBTRACT", 1.0, step(z, 9.0, 13.0)))
    groove = op("MULTIPLY", bell(x, 2.4), op("MULTIPLY", window, face.get("philtrum", 0.0)))
    ridge = op("MULTIPLY", bell(op("SUBTRACT", x, 4.6), 1.7), op("MULTIPLY", window, 0.6 * face.get("philtrum", 0.0)))
    corner = op("ADD", axes.outputs[2], 6.0)  # the fold: from past the mouth's corner up to the nostril's wing
    line = op("SUBTRACT", corner, op("MULTIPLY", op("DIVIDE", op("ADD", z, 3.0), 22.0), op("SUBTRACT", corner, 18.0)))
    reach = op("MULTIPLY", step(z, -8.0, 2.0), op("SUBTRACT", 1.0, step(z, 14.0, 20.0)))
    fold = op("MULTIPLY", bell(op("SUBTRACT", x, line), 2.2), op("MULTIPLY", reach, face.get("folds", 0.0)))
    dark = op("ADD", groove, fold)
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 1.0
    bump.inputs["Distance"].default_value = 0.0016
    nt.links.new(op("SUBTRACT", ridge, dark), bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.blend_type = "MULTIPLY"
    nt.links.new(op("MULTIPLY", dark, 0.55), mix.inputs["Factor"])
    nt.links.new(colour, mix.inputs["A"])
    mix.inputs["B"].default_value = (0.62, 0.42, 0.36, 1.0)
    return mix.outputs["Result"]


def photo_skin(nt, colour, name, strength=1.0):
    """A skin texture of MPFB's packs (`skin_asset`, a folder of its data/skins; plan family-easter-egg) over the painted
    `colour`: its pores, lids, nostrils and lips, relative to its own mean skin, so the face keeps its own tone; `strength`
    (`skin_mix`) how much of it shows."""
    folder = os.path.join(doll_hair.DATA, "skins", name)
    img = bpy.data.images.load(os.path.join(folder, next(f for f in os.listdir(folder) if f.endswith(".png"))), check_existing=True)
    uv = nt.nodes.new("ShaderNodeUVMap")
    uv.uv_map = SKIN_UV
    tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = img
    nt.links.new(uv.outputs["UV"], tex.inputs["Vector"])
    mean = doll_hair._mean_colour(img)
    over = nt.nodes.new("ShaderNodeMix")
    over.data_type = "RGBA"
    over.blend_type = "MULTIPLY"
    over.clamp_result = False
    over.inputs["Factor"].default_value = 1.0
    over.inputs["B"].default_value = tuple(float(1.0 / c) for c in mean) + (1.0,)
    nt.links.new(tex.outputs["Color"], over.inputs["A"])
    mul = nt.nodes.new("ShaderNodeMix")
    mul.data_type = "RGBA"
    mul.blend_type = "MULTIPLY"
    mul.inputs["Factor"].default_value = strength
    nt.links.new(colour, mul.inputs["A"])
    nt.links.new(over.outputs["Result"], mul.inputs["B"])
    return mul.outputs["Result"]


def smoothstep(e0, e1, x):
    t = max(0.0, min(1.0, (x - e0) / (e1 - e0)))
    return t * t * (3 - 2 * t)


# The portraits' skin colours, darker and more saturated (c ** gamma * gain, linear): lit, they read pale.
SKIN_GAMMA, SKIN_GAIN = 1.3, 0.85


def paint_skin(ob, head, face, people=None, lines=0.0):
    """The vertex colour "paint" on the skin object (a region of head.src): the skin, the lips (as the body's
    `people` paints them, doll_body.PEOPLES; none: the old soft paint), stubble, the hair's roots. The brows are an
    asset now (brow_objects, plan mpfb-brows-walkers). `lines` above 0 (doll_body.lines_of): the vertex value "lines",
    an old skin's, none on the scalp, where the texture has its stubble."""
    skin = V(tuple(c ** SKIN_GAMMA * SKIN_GAIN for c in hexc(face["skin"])[:3]))
    look = doll_body.PEOPLES[people].get("lips") if people else None
    lip = V(tuple(c * f for c, f in zip(skin, face.get("lip") or (look["tint"] if look else (0.8, 0.52, 0.5)))))
    attr = ob.data.color_attributes.new("paint", "FLOAT_COLOR", "POINT")
    orig = ob.data.attributes["orig"].data
    lips = W["lips"]
    hair = V(hexc(face["hair"], 0.8)[:3])
    stubble = beard_area(head) if face.get("beard") == "stubble" else None
    style = face["hair_style"]
    edge = hairline(head, "short" if style in ("short", "tonsure", "cropped") else "long") \
        if style in ("short", "tonsure", "cropped", "braids", "bun", "long") else None  # cropped: these roots alone
    if face.get("strands"):
        edge = hairline(head, face["strands"]["line"])
        inv = head.frame.inverted()
        mc, mw, _ = mouth(head)
        shade = doll_strands.beard_growth(face["strands"], mouth(head))  # the skin darker under the strands' beard
        root = V(hexc(face["strands"].get("beard", face["hair"]))[:3])
    if face.get("philtrum") or face.get("folds"):  # lip_grooves
        at, inv, (mc, mw, mh) = ob.data.attributes.new("lip_at", "FLOAT_VECTOR", "POINT"), head.frame.inverted(), mouth(head)
        for v in ob.data.vertices:
            q = inv @ v.co
            at.data[v.index].vector = (1000 * (q.x - mc.x), 1000 * (q.z - mc.z - mh), 1000 * mw) if W["body"][orig[v.index].value] > 0.5 and q.y < 0.05 \
                else (999, 999, 30)
    crown = tonsure(head) if style == "tonsure" else None
    for v in ob.data.vertices:
        i = orig[v.index].value
        c = skin.lerp(lip, face.get("lip_tint", 0.0) * smoothstep(0.6, 1.0, lips[i])) if face.get("skin_asset") else skin.lerp(lip, look["strength"] * smoothstep(look["core"], 1.0, lips[i]) if look else min(1.0, lips[i] * 0.9))
        if stubble and stubble(i, v.co):
            c = c.lerp(hair, 0.32)
        if face.get("blush") and W["body"][i] > 0.5:  # a child's red cheeks
            q = inv @ v.co
            warm = face["blush"] * math.exp(-((abs(q.x) - 0.036) / 0.016) ** 2 - ((q.z + 0.036) / 0.015) ** 2) * smoothstep(0.06, 0.02, q.y)
            c = V((c[0], c[1] * (1 - 0.35 * warm), c[2] * (1 - 0.35 * warm)))
        if face.get("skin_asset") and W["body"][i] > 0.5:  # inside the mouth: dark, not lit between the lips
            q = inv @ v.co
            a = abs(q.x - mc.x) / mw
            if a < 1.0 and abs(q.z - mc.z) < 0.02 and q.y > mc.y + 0.004 + 0.016 * a * a:
                c = c * 0.08
        if face.get("strands") and W["body"][i] > 0.5:
            c = c.lerp(root, 0.9 * shade(inv @ v.co)[0])
        if edge:  # the hair's roots under its edge (not on a tonsure's shaven crown)
            soft = 0.008 if (face.get("strands") or {}).get("thin") else 0.0  # fine hair: no hard edge
            c = c.lerp(hair, 0.7 * smoothstep(-0.008, soft, edge(v.co)) * (1.0 - crown(v.co) if crown else 1.0))
        attr.data[v.index].color = tuple(c) + (1.0,)
    if lines:
        inv = head.frame.inverted()
        scalp_from = hairline(head, "short")
        deep = ob.data.attributes.new("lines", "FLOAT", "POINT")
        for v in ob.data.vertices:
            q = inv @ v.co
            bare = q.z < -0.1 or q.y < 0.03
            deep.data[v.index].value = lines * (smoothstep(0.012, -0.012, scalp_from(v.co)) if bare else
                                                smoothstep(0.075, 0.045, q.y) * smoothstep(0.012, -0.012, scalp_from(v.co)))


def brow_objects(head, face, objs, rest=None):
    """The face's brows and lashes (plan mpfb-brows-walkers; doll_hair.brows_of, lashes_of): Mindfront's strand
    meshes fitted as the hair is (to the posed body, so an expression's brow targets move them), the brows in the
    hair's colour a little darker, the lashes dark. `rest`: the body's coordinates at rest (none: the doll's)."""
    turn = BODY.head_turn().to_3x3()
    posed = [v.co.copy() for v in head.src.data.vertices]
    rest = BODY.last_rest if rest is None else rest
    for name, gain in ((doll_hair.brows_of(face), doll_hair.BROW_GAIN), (doll_hair.lashes_of(face),
                                                                          doll_hair.LASH_GAIN)):
        brows = gain == doll_hair.BROW_GAIN
        if not brows and face.get("lashes") is False:  # a child's: too fine to see, else they read as eyeliner
            continue
        colour = face.get("brow_hair", face["hair"]) if brows else face["hair"]
        objs.append(doll_hair.fitted(name, rest, posed, turn, hexc(colour, gain)[:3], name))


def eye_objects(head, face, objs):
    """The eyeballs (on MPFB's eye helpers), their irises and pupils, looking ahead."""
    white = material("eye_white", (0.72, 0.7, 0.66, 1), rough=0.25)
    iris = material("iris_" + face["eye"], hexc(face["eye"]), rough=0.25)
    if face.get("pupil"):  # the lights' gleam would wash a dark iris grey
        iris.node_tree.nodes["Principled BSDF"].inputs["Specular IOR Level"].default_value = 0.12
    black = material("pupil", (0.01, 0.01, 0.01, 1), rough=0.2)
    rot = head.frame.to_3x3()
    fwd = GAZE or rot @ V((0, -1, 0))
    wide = face.get("iris", 1.0)  # the iris' size: a child's big eyeballs else show hardly any white
    parts = [
        (white, lambda p, c, r, fwd, orient: p.sphere(c, r, seg=20)),
        (iris, lambda p, c, r, fwd, orient: p.ellipsoid(c + fwd * r * 0.8, (r * 0.52 * wide, r * 0.52 * wide, r * 0.26), rot=orient, seg=20)),
        (black, lambda p, c, r, fwd, orient: p.ellipsoid(c + fwd * r * (0.95 if face.get("pupil") else 0.88), (r * 0.24 * wide, r * 0.24 * wide, r * 0.16), rot=orient, seg=12)),
    ]
    if face.get("pupil"):  # a dark rim round the iris, as real eyes have
        rim = material("iris_rim_" + face["eye"], hexc(face["eye"], 0.25), rough=0.25)
        parts.append((rim, lambda p, c, r, fwd, orient: p.ellipsoid(c + fwd * r * 0.78, (r * 0.57 * wide, r * 0.57 * wide, r * 0.24), rot=orient, seg=20)))
    if face.get("glint"):  # the light in the eye, on the same side in both
        gleam = material("eye_glint", (1, 1, 1, 1), rough=0.4)
        gleam.node_tree.nodes["Principled BSDF"].inputs["Emission Color"].default_value = (1, 1, 1, 1)
        gleam.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = face["glint"]
        right, up = rot @ V((1, 0, 0)), V((0, 0, 1))
        parts.append((gleam, lambda p, c, r, fwd, orient: p.sphere(c + (fwd - right * 0.16 + up * 0.14).normalized() * r * 1.07, r * 0.06, seg=10)))
    for mat, build in parts:
        p = Parts()
        for side, (c, r) in zip((-1, 1), BODY.eyes(head.src)):  # `part`: each eye so many degrees outwards, centred in its lids
            look = Matrix.Rotation(math.radians(side * face.get("part", 0.0)), 3, "Z") @ fwd
            build(p, c, r * 0.97, look, V((0, 0, 1)).rotation_difference(look).to_matrix().to_4x4())
        objs.append(p.obj("eye_part", mat))


HAIRLINE = [((0, -0.1, 1.728), (0, 0.105, 0.2))]  # the forehead down to the nape and the ears (old head frame)
# The hair's edge round the head: (degrees from the face's front, height above the eyes in metres), short or long.
HAIRLINES = {
    "short": [(0, 0.052), (35, 0.046), (60, 0.03), (82, 0.026), (100, -0.005), (125, -0.06), (180, -0.075)],
    "long": [(0, 0.05), (35, 0.044), (60, 0.026), (84, 0.0), (100, -0.045), (130, -0.085), (180, -0.095)],
    "hood": [(0, 0.045), (30, 0.04), (55, 0.0), (68, -0.1), (180, -0.2)],  # framing the face
    "veil": [(0, 0.058), (40, 0.052), (65, 0.02), (80, -0.06), (110, -0.16), (180, -0.22)],  # over the brow, the
    # ears and the nape (plan germanic-faces)
}
# A tonsure (plan germanic-faces, the Missionary): the crown shaven, a circle round the skull's top (the head's frame:
# its centre's distance behind the eyes, its radius; only above TONSURE_Z), the hair a ring below it.
TONSURE_Y, TONSURE_R, TONSURE_Z = 0.05, 0.07, 0.072


def tonsure(head):
    """A function of a point (the body's frame): 1 on the shaven crown, 0 off it, soft at its edge."""
    inv = head.frame.inverted()

    def crown(co):
        q = inv @ co
        if q.z < TONSURE_Z:
            return 0.0
        return smoothstep(TONSURE_R + 0.004, TONSURE_R - 0.004, math.hypot(q.x, q.y - TONSURE_Y))
    return crown


def hairline(head, kind):
    """A function of a point (the body's frame): how far (metres) it is above the hair's edge (`kind` HAIRLINES)."""
    inv = head.frame.inverted()
    cy = 0.075  # the skull's axis behind the eyes
    line = HAIRLINES[kind] if isinstance(kind, str) else kind  # a line of its own (doll_strands)
    both = line[0][0] >= 0  # the two sides alike

    def above(co):
        q = inv @ co
        a = math.degrees(math.atan2(abs(q.x) if both else q.x, -(q.y - cy)))
        for (a0, z0), (a1, z1) in zip(line, line[1:]):
            if a <= a1:
                return q.z - (z0 + (z1 - z0) * (a - a0) / (a1 - a0))
        return q.z - line[-1][1]
    return above


def scalp(head, name, mat, kind, grow=0.003, thick=0.005, keep=None, low=None):
    """The hair on the head above its hairline (`kind`), a shell `thick`; `keep(co)` also true (none: all), down to
    the height `low` (none: the head's cut)."""
    above = hairline(CUT_BY or head, kind)
    zc = head.zcut if low is None else low
    ob = cut_region(head.src, lambda i, co: W["body"][i] > 0.5 and co.z > zc and above(co) > 0
                    and (keep is None or keep(co)), name, grow)
    thicken(ob, thick)
    ob.data.materials.append(mat)
    return ob


def hair_parts(face, head, objs, cards=None):
    """The portrait's hair, beard and headgear (built in the old head frame about the MPFB head); the asset hair's
    card objects into `cards` (none: into objs; a walker's go apart, plan mpfb-brows-walkers)."""
    style = face["hair_style"]
    # the shells' hair (the old way, plan mpfb-hair: what no asset gives, a bald man's fringe): matte
    hair = material("hair_" + face["hair"], hexc(face["hair"]), rough=0.85, stripes=("X", 160.0, 0.22), bump=0.2)
    gear = face.get("headgear")
    if face.get("hair_asset") or face.get("beard_asset"):
        asset_hair(face, head, objs if cards is None else cards)
    if face.get("hair_asset"):
        style = "asset"  # the shells below are the old way (plan mpfb-hair)
    if style in ("short", "tonsure", "braids", "bun", "long", "curls"):
        def curls(p):
            if style != "curls":
                return
            for i in range(140):
                a = i * 2.39996
                t = (i + 0.5) / 140
                z = 1.81 - 0.2 * t
                r = math.sqrt(max(0.0, 1 - ((z - 1.708) / 0.112) ** 2))
                p.sphere((0.1 * r * math.cos(a), 0.014 + 0.114 * r * math.sin(a), z), 0.014, seg=8)
        if style == "curls":
            objs.append(shell(head, "hair", hair, 0.01, HAIRLINE, extra=curls))
        elif style == "tonsure":
            crown = tonsure(CUT_BY or head)
            objs.append(scalp(head, "hair", hair, "short", keep=lambda co: crown(co) < 0.5))
        else:
            objs.append(scalp(head, "hair", hair, "short" if style == "short" else "long"))
    if style == "braids":
        def braids(p):
            for s in (-1, 1):
                for k in range(11):
                    t = k / 10
                    c = V((s * (0.08 + 0.035 * t), -0.005 - 0.05 * t, 1.64 - 0.25 * t))
                    p.ellipsoid(c + V((s * 0.006 * (1 if k % 2 else -1), 0, 0)), (0.019 - 0.004 * t, 0.017, 0.02),
                                seg=10)
        objs.append(old_parts(head, braids, "braids", hair, 0.003, smooth=2))
    if style == "bun":
        objs.append(old_parts(head, lambda p: p.ellipsoid((0, 0.06, 1.815), (0.044, 0.042, 0.036)), "bun", hair,
                              0.003))
    if style == "long" and gear != "hood":
        def long_hair(p):
            p.ellipsoid((0, 0.06, 1.6), (0.1, 0.05, 0.17))
            for s in (-1, 1):
                p.ellipsoid((s * 0.08, -0.025, 1.6), (0.026, 0.035, 0.1))
        objs.append(old_parts(head, long_hair, "long_hair", hair, 0.004, smooth=4))
    if style == "bald":
        objs.append(shell(head, "fringe", hair, 0.005, [((0, 0, 1.635), (0, 0, 1)), ((0, 0, 1.70), (0, 0, -1)),
                                                         ((0, -0.03, 0), (0, 1, 0))]))
    if face.get("strands"):
        strand_hair(face, head, objs)
    beard = None if face.get("beard_asset") else face.get("beard")
    if beard in ("long", "full"):
        objs += beard_objects(head, hair, beard)
    if gear in HEAD_CLOTHS:  # plan women-headdress; under it the skin tucked in, no hair
        cloths = head_cloth(face, head)
        skin = next(o for o in objs if o.name.startswith("skin"))
        head.covered = doll_cloth.tuck(skin, cloths, head.frame @ V((0, 0.075, 0.02)))
        objs += [thicken(o, doll_cloth.THIN) for o in cloths]
        if gear == "veil" and face.get("wimple"):
            cape = cloth_region(head.src, "wimple_cape", linen("wimple", face["wimple"]), lambda i, co: W["tights"][i] > 0.5
                                and co.z > 1.4 and W["arms"][i] < 0.5, 0.012)
            objs.append(thicken(cape, 0.003))
    if gear == "wreath":
        wreath_parts(face, head, objs)
    if gear == "straw_wreath":
        objs.append(straw_wreath(face, head))
    if gear == "fur_cap":
        fur_cap_parts(face, head, objs)
    if gear == "cap":
        cap_parts(face, head, objs)
    if face.get("earrings"):
        p = Parts()
        for side in (-1, 1):
            pts = [v.co for i, v in enumerate(head.src.data.vertices)
                   if W["ears"][i] > 0.5 and (v.co.x - head.frame.translation.x) * side > 0]
            low = min(pts, key=lambda q: q.z)
            p.sphere(low + V((0, 0, -0.008)), 0.007, seg=12)
        objs.append(p.obj("earrings", gold()))
    if gear == "hood":  # a cloth hood framing the face, its cape on the shoulders
        cloth = material("hood_" + face["hood"], hexc(face["hood"]), rough=0.85, noise=0.25, scale=90, bump=0.2)
        hood = scalp(head, "hood", cloth, "hood", grow=0.03, thick=0.008)
        cape = cloth_region(head.src, "cape", cloth, lambda i, co: W["tights"][i] > 0.5 and co.z > 1.33
                            and (W["arms"][i] < 0.5 or co.z > 1.4), 0.03)
        objs += [hood, thicken(cape, 0.006)]

        def cape(p):
            p.loft([(1.33, 0.25, 0.15, 0.02), (1.40, 0.22, 0.13, 0.02), (1.48, 0.13, 0.1, 0.02),
                    (1.56, 0.08, 0.075, 0.02)])
        objs.append(shell(head, "hood", cloth, 0.032, [((0, -0.07, 1.66), (0, 1, -0.3))], extra=cape, voxel=0.004))


# The fur cap's band (the old head frame): its middle and its tilt, the brow higher than the nape.
CAP_AT, CAP_TILT = V((0, 0.014, 1.744)), Matrix.Rotation(-0.3, 4, "X")


def under_cap(head):
    """A function of a point (the body's frame): whether the fur cap covers it (asset hair there is cut away)."""
    inv = (head.old @ Matrix.Translation(CAP_AT) @ CAP_TILT).inverted()
    return lambda co: (inv @ co).z > 0.004


def fur_cap_parts(face, head, objs):
    """A Slavic noble's cap (plan slavic-prince): a soft round crown in the `cap` colour under a broad band of dark fur
    (`fur`), a small metal boss in the trim's colour over the brow when the face has `cap_boss`."""
    cloth = material("cap_" + face["cap"], hexc(face["cap"]), rough=0.85, noise=0.3, scale=60, bump=0.3)
    fur = material("fur_" + face["fur"], hexc(face["fur"]), rough=0.95, noise=0.6, scale=170, bump=1.0)
    turn = Matrix.Translation(CAP_AT) @ CAP_TILT

    def crown(p):
        p.ellipsoid(turn @ V((0, 0.004, 0.012)), (0.099, 0.119, 0.088), rot=CAP_TILT, seg=32)

    def band(p):
        for k in range(96):
            a = 2 * math.pi * k / 96
            r = 1.0 + 0.006 * math.sin(k * 2.39996)
            at = turn @ V((0.1 * r * math.sin(a), 0.003 - 0.12 * r * math.cos(a), 0.002 * math.cos(k * 1.7)))
            p.ellipsoid(at, (0.012, 0.01, 0.022), rot=CAP_TILT @ Matrix.Rotation(a, 4, "Z"), seg=10)
    objs.append(old_parts(head, crown, "fur_cap", cloth))
    objs.append(old_parts(head, band, "fur_cap_band", fur, 0.0018, smooth=1))
    if face.get("cap_boss"):
        objs.append(old_parts(head, lambda p: p.ellipsoid(turn @ V((0, -0.103, 0.047)), (0.011, 0.008, 0.011), seg=16),
                              "fur_cap_boss", gold()))


def cap_parts(face, head, objs):
    """A low, soft cloth cap without a brim, in the `cap` colour (plan orthodox-priest-walker, a skufia)."""
    cloth = material("cap_" + face["cap"], hexc(face["cap"]), rough=0.95, noise=0.3, scale=90, bump=0.3)
    p = Parts()
    p.loft([(z, 0.106 * k, 0.126 * k, 0.003) for z, k in ((-0.006, 0.97), (0.004, 1.0), (0.028, 0.99),
                                                         (0.045, 0.93), (0.057, 0.8), (0.066, 0.58), (0.07, 0.28))], power=2.1)
    ob = solid(p, "cap", cloth, voxel=0.004, smooth=5)
    ob.data.transform(head.old @ Matrix.Translation(CAP_AT) @ CAP_TILT)
    objs.append(ob)


def straw_wreath(face, head, coarse=False):
    """A wreath of straw and ears of grain in the `wreath` colour (plan vaidila-walker, after the reference); `coarse`: few
    faces, a walker's."""
    straw = material("straw_" + face["wreath"], hexc(face["wreath"]), rough=0.75, noise=0.45, scale=140, bump=0.4)
    centre, tilt = V((0, 0.014, 1.742)), Matrix.Rotation(-0.3, 4, "X")
    rx, ry = 0.1, 0.122

    def at(a, out=0.0, up=0.0):
        return centre + tilt @ V(((rx + out) * math.sin(a), -(ry + out) * math.cos(a), up))

    def rough(p):
        for k in range(20):
            p.limb(at(2 * math.pi * k / 20), at(2 * math.pi * (k + 1) / 20), 0.013, 0.013, ends=False, seg=5)
        for k in range(30):
            a = 2 * math.pi * k / 30
            up = 0.012 * math.sin(k * 2.4)
            q0, q1 = at(a, 0.006, up * 0.4), at(a + 0.24, 0.017 + 0.006 * math.cos(k * 1.7), up * 1.7)
            p.limb(q0, q1 + (q1 - q0) * 0.2, 0.0075, 0.004, ends=False, seg=4)

    def build(p):
        for strand in range(4):  # the twisted straw
            for k in range(60):
                a0, a1 = 2 * math.pi * k / 60, 2 * math.pi * (k + 1) / 60
                t0, t1 = 9 * a0 + strand * math.pi / 2, 9 * a1 + strand * math.pi / 2
                p.limb(at(a0, 0.006 * math.cos(t0), 0.008 * math.sin(t0)), at(a1, 0.006 * math.cos(t1), 0.008 * math.sin(t1)),
                       0.0055, 0.0055, ends=False, seg=6)
        for k in range(30):  # the ears, their tips out of the ring
            a = 2 * math.pi * k / 30
            up = 0.012 * math.sin(k * 2.4)
            q0, q1 = at(a, 0.006, up * 0.4), at(a + 0.24, 0.017 + 0.006 * math.cos(k * 1.7), up * 1.7)
            for j in range(5):
                q = q0.lerp(q1, j / 4)
                p.ellipsoid(q, (0.0062, 0.0062, 0.0062), seg=6)
            p.limb(q1, q1 + (q1 - q0) * 0.45, 0.002, 0.0008, ends=False, seg=4)
    return old_parts(head, rough if coarse else build, "straw_wreath", straw)


def wreath_parts(face, head, objs):
    """A wreath on the hair (plan pagan-chief, a vaidilute's): leaves in the `wreath` colour round a twisted ring, small
    flowers in the trim's colour among them."""
    leaf = material("wreath_" + face["wreath"], hexc(face["wreath"]), rough=0.8, noise=0.35, scale=60, bump=0.3)
    bloom = material("bloom_" + face["trim"], hexc(face["trim"]), rough=0.7)
    centre, tilt = V((0, 0.014, 1.742)), Matrix.Rotation(-0.3, 4, "X")
    rx, ry = 0.099, 0.121

    def at(a, out=0.0, up=0.0):
        return centre + tilt @ V(((rx + out) * math.sin(a), -(ry + out) * math.cos(a), up))

    def leaves(p):
        for k in range(64):
            a = 2 * math.pi * k / 64
            side = (-1, 0, 1)[k % 3]
            rot = tilt @ Matrix.Rotation(a, 4, "Z") @ Matrix.Rotation(side * 0.6, 4, "Y")
            p.ellipsoid(at(a, 0.003 * (k % 2), side * 0.008), (0.017, 0.007, 0.009), rot=rot, seg=8)

    def blooms(p):
        for k in range(11):
            p.sphere(at(2 * math.pi * k / 11, 0.011, 0.007 * (-1) ** k), 0.0075, seg=8)
    objs.append(old_parts(head, leaves, "wreath", leaf))
    objs.append(old_parts(head, blooms, "wreath_blooms", bloom))


HEAD_CLOTHS = ("scarf", "veil")


FOLD_DARK = 0.55  # how much light a fold's hollow loses (the vertex value "fold", doll_cloth.hollows)


def linen(kind, colour):
    """Thin cloth in folds."""
    name = "%s_%s" % (kind, colour)
    if name in _MATS:
        return _MATS[name]
    m = material(name, hexc(colour), rough=0.9, noise=0.12, scale=70, bump=0.08, sheen=0.25)
    nt = m.node_tree
    base = nt.nodes["Principled BSDF"].inputs["Base Color"]
    deep, dark, mix = (nt.nodes.new("ShaderNode" + k) for k in ("Attribute", "MapRange", "Mix"))
    deep.attribute_name = "fold"
    dark.inputs["To Min"].default_value, dark.inputs["To Max"].default_value = 1.0, 1.0 - FOLD_DARK
    mix.data_type, mix.blend_type = "RGBA", "MULTIPLY"
    mix.inputs["Factor"].default_value = 1.0
    nt.links.new(deep.outputs["Fac"], dark.inputs["Value"])
    nt.links.new(base.links[0].from_socket, mix.inputs["A"])
    nt.links.new(dark.outputs["Result"], mix.inputs["B"])
    nt.links.new(mix.outputs["Result"], base)
    return m


def head_cloth(face, head, coarse=False):
    """The face's headscarf (its `tie` "chin": a Slavic woman's, else at the nape; a woven border in the trim's colour,
    unless `scarf_band` is False) or veil (over a `wimple` when it names one): doll_cloth.py. `coarse`: a walker's. Single sheets."""
    seed = face["cloth"] + face["hair"] + face["eye"]
    if face["headgear"] == "scarf":
        mats = [linen("scarf", face["scarf"]), linen("scarf_band", face["trim"])]
        build = doll_cloth.chin_scarf if face.get("tie") == "chin" else doll_cloth.nape_scarf
        out = [build(head, W, mats, seed, face.get("scarf_band", True), coarse)]
    else:
        out = []
        if face.get("wimple"):
            out.append(doll_cloth.chin_scarf(head, W, [linen("wimple", face["wimple"])], seed, False, coarse, wimple=True))
        out.append(doll_cloth.veil(head, W, [linen("veil", face["veil"])], seed, coarse, over=0.006 if out else 0.0))
    return out


def asset_hair(face, head, objs):
    """The face's hair and beard from the MPFB asset packs (plan mpfb-hair; `hair_asset`, `beard_asset`: an asset's
    name or a list of names), fitted to the posed body, in the face's hair colour."""
    turn = BODY.head_turn().to_3x3()
    posed = [v.co.copy() for v in head.src.data.vertices]
    colour = hexc(face["hair"])[:3]
    crown = tonsure(head) if face["hair_style"] == "tonsure" else None
    bare = under_cap(head) if face.get("headgear") in ("fur_cap", "cap") else (lambda co: crown(co) > 0.5) if crown else None
    for key in ("hair_asset", "beard_asset"):
        names = face.get(key) or ()
        drop = bare if key == "hair_asset" else None
        for name in [names] if isinstance(names, str) else names:
            objs.append(doll_hair.fitted(name, BODY.last_rest, posed, turn, colour, name, drop))


def strand_hair(face, head, objs):
    """The face's `strands` (doll_strands, plan family-easter-egg): a cropped haircut and a short beard, hair by hair."""
    spec = face["strands"]
    def on_body(i):
        return W["body"][i] > 0.5 and W["ears"][i] < 0.02
    objs.append(doll_strands.hair(head, spec, hairline(head, spec["line"]), on_body, hexc(face["hair"])[:3]))
    if spec.get("goatee") or spec.get("jaw"):
        objs.append(doll_strands.beard(head, spec, mouth(head), on_body, hexc(spec.get("beard", face["hair"]))[:3]))


def mouth(head):
    """The mouth in the head's frame: its centre and half width (MPFB's "lips" group)."""
    inv = head.frame.inverted()
    pts = [inv @ v.co for i, v in enumerate(head.src.data.vertices) if W["lips"][i] > 0.5]
    c = sum(pts, V()) / len(pts)
    return c, max(abs(p.x - c.x) for p in pts), max(p.z for p in pts) - c.z


def beard_area(head):
    """A function (vertex index, point): whether a beard grows there (the jaw, chin and cheeks, the mouth bare)."""
    inv = head.frame.inverted()
    mc, mw, mh = mouth(head)
    zc = head.zcut

    def keep(i, co):
        if W["body"][i] < 0.5 or co.z < zc - 0.03:
            return False
        q = inv @ co
        if q.z > mc.z + 0.022 + 0.6 * max(0.0, abs(q.x) - 0.03) or q.y > 0.075 or q.z < mc.z - 0.065:
            return False  # above the cheeks, behind the ears, under the chin
        return not (abs(q.x - mc.x) < mw + 0.004 and q.z > mc.z - mh - 0.006)  # the mouth bare
    return keep


def beard_objects(head, hair, beard):
    """A beard round the mouth (the lips left bare): the jaw, chin and cheeks below the cheekbones, grown and
    thickened, a moustache over the upper lip; a long one hangs down to the chest."""
    mc, mw, mh = mouth(head)
    keep = beard_area(head)
    ob = doll_body.region(head.src, keep, 0, "beard", grow=0.003, fill=False, smooth=EDGE_SMOOTH)
    thicken(ob, 0.007)
    ob.data.materials.append(hair)
    out = [ob]

    rot = head.frame.to_3x3().to_4x4()
    c = head.frame @ (mc + V((0, -0.004, mh + 0.005)))
    p = Parts()
    for s in (-1, 1):
        p.ellipsoid(c + rot @ V((s * 0.019, 0, 0)), (0.022, 0.008, 0.0065), rot=rot @ Matrix.Rotation(s * 0.3, 4, "Y"))
    out.append(p.obj("moustache", hair))
    if beard == "long":
        def long_parts(p):
            for k in range(10):  # tapering from the chin down to the chest
                t = k / 9
                p.ellipsoid((0, -0.08 + 0.014 * t * t, 1.58 - 0.19 * t), (0.06 - 0.04 * t, 0.04 - 0.018 * t, 0.04))
        out.append(old_parts(head, long_parts, "long_beard", hair, 0.004, smooth=12))
    return out


# ---------------------------------------------------------------- the figures


EDGE_SMOOTH = 8  # iterations straightening a garment's, the hair's and the beard's edges (doll_body.smooth_edges)


def cloth_region(src, name, mat, keep, grow):
    """A garment: the faces of the body's helpers (tights, skirt) where keep(i, co), `grow` out."""
    ob = cut_region(src, keep, name, grow)
    ob.data.materials.append(mat)
    return ob


def forearm_t(i, co, s):
    """How far along the forearm (0 the elbow, 1 the wrist) the point is."""
    el, wr = J[s + "_el"], J[s + "_wr"]
    d = wr - el
    return (co - el).dot(d) / d.length_squared


SLEEVE = 0.5  # the tunic's sleeves end half way down the forearm
BELT_Z = (0.985, 1.025)  # a woven belt's band (plan slavic-faces)
COLLAR_H = 0.012  # a standing collar's height above the neckline's back (plan slavic-faces)
# The Order's mark (plan germanic-faces, design.md Looks of the peoples; our own sign): an upright cross, its arms
# MARK_W wide, MARK_ARM long from the centre (the foot longer), in a ring of radius MARK_RING, at MARK_Z on the chest.
MARK_Z, MARK_W, MARK_ARM, MARK_RING = 1.36, 0.009, 0.045, 0.032


def order_mark(x, z):
    """Whether the point (x, z from the mark's centre, in the chest's plane) is on the Order's mark."""
    cross = (abs(x) < MARK_W and -MARK_ARM * 1.5 < z < MARK_ARM) or (abs(z) < MARK_W and abs(x) < MARK_ARM)
    return cross or abs(math.hypot(x, z) - MARK_RING) < MARK_W * 0.55


def mark_on(ob, mat, z=MARK_Z, k=1.0):
    """The Order's mark painted on the garment `ob` (unposed) at height `z`, `k` times its size: its chest's faces cut
    finer (the body's mesh is too coarse for the mark's lines), those on the mark given `mat`."""
    ob.data.materials.append(mat)
    a = J["neck"]

    def near(co):
        return co.y < a.y - 0.04 and abs(co.x - a.x) < MARK_ARM * k + 0.04 and abs(co.z - z) < MARK_ARM * 1.5 * k + 0.04
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    edges = [e for e in bm.edges if all(near(v.co) for v in e.verts)]
    bmesh.ops.subdivide_edges(bm, edges=edges, cuts=5, use_grid_fill=True)
    for f in bm.faces:
        c = f.calc_center_median()
        if near(c) and order_mark((c.x - a.x) / k, (c.z - z) / k):
            f.material_index = 1
    bm.to_mesh(ob.data)
    bm.free()
    for p in ob.data.polygons:
        p.use_smooth = True


NECK_Z, NECK_DROP = 1.515, 0.035  # the tunic's neckline: its height at the back, how much lower in front


HANG_OUT = 0.05  # metres
LINEN_YOKE = "#e9e4d6"  # the white linen shirts' (villagers.LINEN)


def hang_out(ob, hem):
    """A long tunic's or robe's skirt hung wider towards its hem (HANG_OUT there), room for the walk's knees and heels."""
    for v in ob.data.vertices:
        k = HANG_OUT * smoothstep(0.95, hem, v.co.z)
        d = V((v.co.x, v.co.y - J["l_hip"].y, 0))
        if hem < 0.3 and d.y > 0:  # a robe's back: the heels come up behind
            k *= 1.0 + d.y / 0.12
        if d.length > 1e-4:
            v.co += V((d.x * 0.6, d.y, 0)).normalized() * k


def collar_line(co):
    """The height of a standing collar's foot over the point: higher at the nape than at the throat."""
    a = J["neck"]
    dx, dy = co.x - a.x, co.y - a.y
    return NECK_Z + 0.03 - 0.034 * (0.5 - 0.5 * dy / max(math.hypot(dx, dy), 1e-6))


def yoke(src, mat):
    """The shirt where a garment's wide neckline leaves the skin bare, up to the collar's foot."""
    a = J["neck"]

    def bare(i, co):
        r = math.hypot(co.x - a.x, co.y - a.y)
        edge = NECK_Z + NECK_DROP * min(0.0, (co.y - a.y) / max(r, 1e-6))  # `clothes`' neckline
        return (W["tights"][i] > 0.5 and W["arms"][i] < 0.5 and r < 0.16 and edge - 0.022 < co.z < collar_line(co) + 0.01)
    return cloth_region(src, "yoke", mat, bare, 0.006)


def embroidery(kind, thread, cloth):
    """An embroidered border on the mesh's UVs: diamonds of the `cloth`'s linen in a ground of the `thread`'s colour,
    a line along both edges; "slit": the shirt's opening down its middle."""
    import numpy as np

    name = "embroidery_%s_%s_%s" % (kind, thread, cloth)
    if name in _MATS:
        return _MATS[name]
    h, w = 48, 48
    v, u = (np.mgrid[0:h, 0:w] + 0.5) / 48.0
    x, y = np.abs(u - 0.5) * 2, np.abs(v - 0.5) * 2
    if kind == "slit":  # across: u; a diamond in each half
        x, y = np.abs(np.abs(u - 0.5) - 0.27) * 3.6, np.abs(v - 0.5) * 2
        edge = np.abs(u - 0.5) * 2
    else:
        edge = y
    d = x + y
    light = ((d < 0.78) & (d > 0.36)) | ((edge > 0.84) & (edge < 0.93)) | (d < 0.12)
    img = np.ones((h, w, 4), np.float32)
    img[..., :3] = np.where(light[..., None], np.array(hexc(cloth)[:3]), np.array(hexc(thread)[:3]))
    if kind == "slit":
        img[np.abs(u - 0.5) < 0.05, :3] = (0.02, 0.016, 0.014)
    m = material(name, hexc(thread), rough=0.85, sheen=0.2)
    im = bpy.data.images.new(name, w, h, float_buffer=True, is_data=True)
    im.pixels.foreach_set(img.ravel())
    im.update()
    nt = m.node_tree
    uv, tex = nt.nodes.new("ShaderNodeUVMap"), nt.nodes.new("ShaderNodeTexImage")
    uv.uv_map = SKIN_UV
    tex.image = im
    nt.links.new(uv.outputs["UV"], tex.inputs["Vector"])
    nt.links.new(tex.outputs["Color"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    return m


def placket(dress, mat):
    """The strip down the left of the throat, on the shirt, where it opens (a kosovorotka's slit)."""
    front = front_surface(dress)
    a = J["neck"]
    x0, half, top, low = a.x + 0.034, 0.0135, NECK_Z - 0.012, NECK_Z - 0.165
    n = 24
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new(SKIN_UV)
    rows = []
    for i in range(n + 1):
        z = top + (low - top) * i / n
        rows.append([bm.verts.new(V((x0 + half * q, front(x0 + half * q, z) - 0.0028, z))) for q in (-1, -0.5, 0, 0.5, 1)])
    for i in range(n):
        for j in range(4):
            f = bm.faces.new((rows[i][j], rows[i + 1][j], rows[i + 1][j + 1], rows[i][j + 1]))
            f.smooth = True
            for loop, (a_, b_) in zip(f.loops, ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))):
                loop[uv].uv = (b_ / 4, a_ * (top - low) / n / (2 * half))
    me = bpy.data.meshes.new("placket")
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new("placket", me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat)
    return ob


def neck_band(src, woven):
    """A standing collar close round the throat in `woven` (plans orthodox-priest-walker, vaidila-walker)."""
    a = J["neck"]
    n = 36
    body = [v.co for i, v in enumerate(src.data.vertices) if W["body"][i] > 0.5 and NECK_Z - 0.06 < v.co.z < NECK_Z + 0.11
            and math.hypot(v.co.x - a.x, v.co.y - a.y) < 0.1]
    bm = bmesh.new()
    rows, radii, levels = [], [], []
    for lift, grow in ((-0.02, 0.016), (0.0, 0.013), (0.022, 0.011), (0.022, 0.006), (0.0, 0.006)):
        row = []
        for k in range(n):
            t = -math.pi + 2 * math.pi * k / n  # 0 at the throat
            d = V((math.sin(t), -math.cos(t), 0))
            z = collar_line(a + d) + lift
            near = [(q - a).to_2d().dot(d.to_2d()) for q in body if abs(q.z - z) < 0.016
                    and d.to_2d().dot((q - a).to_2d().normalized()) > 0.95]
            row.append((d, z, max(near) if near else None))
        rs = [q[2] for q in row]
        rs = [q if q is not None else sum(x for x in rs if x) / max(1, sum(1 for x in rs if x)) for q in rs]
        rs = [(rs[k - 1] + 2 * rs[k] + rs[(k + 1) % n]) / 4 for k in range(n)]
        radii.append(rs)
        levels.append([(d, z, grow) for d, z, _ in row])
    slim = [min(a, b) + 0.006 for a, b in zip(radii[2], radii[3])]  # round the neck, not out over the shoulders
    for _ in range(3):
        slim = [(slim[k - 1] + 2 * slim[k] + slim[(k + 1) % n]) / 4 for k in range(n)]
    for level, rs in zip(levels, radii):
        rows.append([bm.verts.new(V((a.x, a.y, z)) + d * (min(q, m) + grow)) for (d, z, grow), q, m in zip(level, rs, slim)])
    uv = bm.loops.layers.uv.new(SKIN_UV)
    ups = (0.0, 0.48, 1.0, 1.0, 0.48)
    for i, (r0, r1) in enumerate(zip(rows, rows[1:])):
        for k in range(n):
            f = bm.faces.new((r0[k], r0[(k + 1) % n], r1[(k + 1) % n], r1[k]))
            for loop, (kk, up) in zip(f.loops, ((k, ups[i]), (k + 1, ups[i]), (k + 1, ups[i + 1]), (k, ups[i + 1]))):
                loop[uv].uv = (kk / 3, up)  # 12 repeats of a border round the neck
    me = bpy.data.meshes.new("neck_band")
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    ob = bpy.data.objects.new("neck_band", me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(woven)
    return ob


def front_band(ob, mat, half):
    """A band of `mat` down the front of the garment `ob` (unposed), `half` metres to each side of the middle: its
    faces cut along the band's edges."""
    ob.data.materials.append(mat)
    a = J["neck"]
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    for x in (a.x - half, a.x + half):
        faces = [f for f in bm.faces if f.calc_center_median().y < a.y - 0.04]
        geom = {e for f in faces for e in (*f.verts, *f.edges, f)}
        bmesh.ops.bisect_plane(bm, geom=list(geom), plane_co=V((x, 0, 0)), plane_no=V((1, 0, 0)))
    for f in bm.faces:
        c = f.calc_center_median()
        if c.y < a.y - 0.04 and abs(c.x - a.x) < half:
            f.material_index = 1
    bm.to_mesh(ob.data)
    bm.free()


def weigh_at(ob, points, skirt=False):
    """Where each vertex of `ob` takes its bone weights (villager.py, skin_to_rig): the body's vertex nearest to its
    point, a `skirt`'s of the skirt."""
    attr = ob.data.attributes.new("weigh_at", "FLOAT_VECTOR", "POINT")
    for d, p in zip(attr.data, points):
        d.vector = p
    ob["on_skirt"] = skirt
    return ob


# A robe's sleeves, tubes round the arm: (0 the shoulder, 1 the elbow, 2 the wrist; radius in metres).
SLEEVES = {
    "wide": ((0.25, 0.052), (0.6, 0.064), (1.0, 0.07), (1.4, 0.082), (1.92, 0.108)),  # open at the wrist
    "full": ((0.25, 0.052), (0.6, 0.068), (1.0, 0.082), (1.45, 0.088), (1.75, 0.068), (1.86, 0.04)),  # gathered there
}


def sleeve_tubes(kind, mat, seg=20):
    """Both sleeves of SLEEVES[kind], turned in at the wrist."""
    bm = bmesh.new()
    at = []
    prof = SLEEVES[kind]
    steps = [0.25 + (prof[-1][0] - 0.25) * k / 16 for k in range(17)]

    def radius(t):
        for (t0, r0), (t1, r1) in zip(prof, prof[1:]):
            if t <= t1:
                return r0 + (r1 - r0) * smoothstep(t0, t1, t)
        return prof[-1][1]
    for s in "rl":
        sh, el, wr = J[s + "_sh"], J[s + "_el"], J[s + "_wr"]
        rows = []
        for t, inside in [(t, 0.0) for t in steps] + [(t, 0.006) for t in reversed(steps[13:])]:
            c = sh.lerp(el, t) if t <= 1 else el.lerp(wr, t - 1)
            up, down = (el - sh).normalized(), (wr - el).normalized()
            d = up.lerp(down, smoothstep(0.7, 1.3, t)).normalized()
            u = d.cross(V((0, 1, 0))).normalized()
            w = d.cross(u)
            row = []
            for k in range(seg):
                a = 2 * math.pi * k / seg
                out = u * math.cos(a) + w * math.sin(a)
                fold = 1.0 + 0.05 * math.sin(5 * a + 3 * t) * smoothstep(0.6, 1.2, t)
                row.append(bm.verts.new(c + out * (radius(t) * fold - inside)))
                at.append(c + out * 0.04)
            rows.append(row)
        for r0, r1 in zip(rows, rows[1:]):
            for k in range(seg):
                bm.faces.new((r0[k], r0[(k + 1) % seg], r1[(k + 1) % seg], r1[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new("sleeves")
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    ob = bpy.data.objects.new("sleeves", me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat)
    return weigh_at(ob, at)


def cowl_down(mat):
    """A habit's hood lying down: a soft roll of cloth round the neck, lower in front, its bag on the back."""
    a = J["neck"]
    p = Parts()
    n = 40
    for ring_, (rx, ry, z, drop, r) in enumerate(((0.098, 0.088, 0.022, 0.06, 0.024), (0.132, 0.11, -0.002, 0.066, 0.028))):
        pts = []
        for k in range(n):
            t = 2 * math.pi * k / n
            front = 0.5 + 0.5 * math.cos(t)  # 1 at the throat
            pts.append(V((a.x + rx * math.sin(t), a.y + 0.012 - ry * math.cos(t) - 0.012 * front,
                          NECK_Z + z - drop * front ** 1.5 + 0.004 * math.sin(5 * t + ring_))))
        for k in range(n):
            p.limb(pts[k], pts[(k + 1) % n], r, r, seg=10)
    p.ellipsoid((a.x, a.y + 0.13, NECK_Z - 0.075), (0.088, 0.042, 0.1), rot=Matrix.Rotation(0.25, 4, "X"))
    p.ellipsoid((a.x, a.y + 0.145, NECK_Z - 0.17), (0.042, 0.03, 0.065), rot=Matrix.Rotation(0.2, 4, "X"))
    return solid(p, "cowl", mat, voxel=0.005, smooth=5)


def front_surface(objs):
    """A function (x, z): the y of the garments' (`objs`) front there."""
    from mathutils.bvhtree import BVHTree  # noqa: PLC0415

    dg = bpy.context.evaluated_depsgraph_get()
    trees = [BVHTree.FromObject(o, dg) for o in objs]

    def at(x, z):
        hits = [t.ray_cast(V((x, -2.0, z)), V((0, 1, 0)))[0] for t in trees]
        return min([h.y for h in hits if h] or [J["neck"].y - 0.1])
    return at


CROSS_Z = 1.27  # the cross's middle on the chest


def neck_cross(face, objs, coarse=False):
    """A plain wooden cross on a cord round the neck (plan orthodox-priest-walker); `coarse`: few faces, a walker's."""
    front = front_surface([o for o in objs if o.name.startswith(("tunic", "collar"))])
    a = J["neck"]
    wood = material("cross_" + face["cross"], hexc(face["cross"]), rough=0.55, noise=0.3, scale=60, bump=0.2)
    cord = material("cross_cord", srgb(40, 30, 24), rough=0.8)
    z, half = CROSS_Z, 0.062
    y = min(front(a.x + dx, z + dz) for dx in (-0.03, 0, 0.03) for dz in (-half, 0, half * 0.8)) - 0.008
    p = Parts()
    p.box((a.x, y, z), (0.019, 0.012, 2 * half))
    p.box((a.x, y, z + 0.018), (0.078, 0.0118, 0.019))
    out = [weigh_at(p.obj("cross", wood, smooth=False), [V((a.x, y, z))] * 16)]
    p = Parts()
    n = 6 if coarse else 14
    for s in (-1, 1):
        pts = []
        for k in range(n + 1):
            t = k / n
            x = a.x + s * 0.085 * t ** 0.8
            zz = z + half + (NECK_Z - 0.02 - z - half) * t
            pts.append(V((x, front(x, zz) - 0.005, zz)))
        for q0, q1 in zip(pts, pts[1:]):
            p.limb(q0, q1, 0.0045, 0.0045, ends=not coarse, seg=4 if coarse else 8)
    out.append(p.obj("cross_cord", cord))
    return out


def rope_belt(face, src, objs, coarse=False):
    """A rope round the waist, tied before the left hip, its two ends hanging down the habit (plan monk-walker);
    `coarse`: few faces, a walker's."""
    mat = material("rope_" + face["rope"], hexc(face["rope"]), rough=0.85, noise=0.3, scale=150, bump=0.4,
                   stripes=("Z", 160.0, 0.4))
    dress = [o for o in objs if o.name.startswith("tunic")]
    front = front_surface(dress)
    pts = [v.co for o in dress for v in o.data.vertices if W["arms"][o.data.attributes["orig"].data[v.index].value] < 0.3
           and abs(v.co.z - 1.0) < 0.02]
    lo, hi = min(q.y for q in pts), max(q.y for q in pts)
    rx, ry, cy = max(abs(q.x) for q in pts) + 0.004, (hi - lo) / 2 + 0.006, (hi + lo) / 2
    seg, side = (20, 4) if coarse else (48, 8)
    p = Parts()
    for z in (0.99, 1.007):
        ring_ = []
        for k in range(seg):
            c, s = math.cos(2 * math.pi * k / seg), math.sin(2 * math.pi * k / seg)
            f = (abs(c) ** 2.2 + abs(s) ** 2.2) ** (-1 / 2.2)
            ring_.append(V((rx * c * f, cy + ry * s * f, z)))
        for k in range(seg):
            p.limb(ring_[k], ring_[(k + 1) % seg], 0.01, 0.01, ends=not coarse, seg=side)
    waist = p.obj("rope", mat)
    p = Parts()
    points = []

    def add(build, at):
        n = len(p.bm.verts)
        build()
        points.extend([at] * (len(p.bm.verts) - n))
    x0 = 0.055
    knot = V((x0, front(x0, 1.0) - 0.012, 0.998))
    add(lambda: p.ellipsoid(knot, (0.02, 0.016, 0.024), seg=6 if coarse else 12), knot)
    for dx, end in ((-0.012, 0.52), (0.022, 0.62)):
        zs = [0.985 + (end - 0.985) * k / 5 for k in range(6)]
        line = [V((x0 + dx * min(1.0, 2 * k / 5), front(x0 + dx, z) - 0.012, z)) for k, z in enumerate(zs)]
        for q0, q1 in zip(line, line[1:]):
            add(lambda q0=q0, q1=q1: p.limb(q0, q1, 0.0085, 0.0085, ends=not coarse, seg=side), (q0 + q1) / 2)
        for z in (end + 0.03, end + 0.11):
            q = V((line[-1].x, front(line[-1].x, z) - 0.012, z))
            add(lambda q=q: p.ellipsoid(q, (0.015, 0.014, 0.017), seg=5 if coarse else 10), q)
    return [waist, weigh_at(p.obj("rope_ends", mat), points, skirt=True)]


def tassels(face, src, coarse=False):
    """Tassels under a tunic's hem, in the trim's and the cloth's colours by turns (plan vaidila-walker); `coarse`: few
    faces, a walker's."""
    hem = face["hem"]
    skirt = W["skirt"]
    pts = [v.co for v in src.data.vertices if skirt[v.index] > 0.5 and abs(v.co.z - hem) < 0.04]
    cy = (min(q.y for q in pts) + max(q.y for q in pts)) / 2
    by_angle = sorted((math.atan2(q.y - cy, q.x), math.hypot(q.x, q.y - cy)) for q in pts)
    out = []
    count = 28
    for turn, key in ((0, "trim"), (1, "cloth")):
        mat = material("tassel_" + face[key], hexc(face[key]), rough=0.85, noise=0.3, scale=200)
        p, points = Parts(), []
        for k in range(turn, count, 2):
            a = -math.pi + 2 * math.pi * (k + 0.5) / count
            r = sum(q[1] for q in sorted(by_angle, key=lambda q: abs(math.remainder(q[0] - a, 2 * math.pi)))[:4]) / 4 + 0.014 + HANG_OUT * 0.85
            top = V((r * math.cos(a), cy + r * math.sin(a), hem + 0.008))
            n = len(p.bm.verts)
            p.limb(top, top - V((0, 0, 0.034)), 0.008, 0.011, ends=False, seg=4 if coarse else 10)
            p.limb(top - V((0, 0, 0.034)), top - V((0, 0, 0.085)), 0.013, 0.017, ends=False, seg=4 if coarse else 10)
            points += [top] * (len(p.bm.verts) - n)
        out.append(weigh_at(p.obj("tassels", mat), points, skirt=True))
    return out


def clothes(face, n, src, objs):
    """Tunic (a dress-like one, longer, for women), its trims, trousers and shoes, on the body's MPFB helpers."""
    cloth = material("cloth_%s" % n, hexc(face["cloth"]), rough=0.85, noise=0.3, scale=120, bump=0.15, sheen=0.4)
    trim = material("trim_%s" % n, hexc(face["trim"]), rough=0.6, noise=0.15, scale=200)
    trousers = material("trousers", srgb(58, 48, 40), rough=0.85, noise=0.3, scale=120, bump=0.1, sheen=0.3)
    shoes = material("shoes", srgb(52, 34, 22), rough=0.55, noise=0.2, scale=60, bump=0.2)
    tights, skirt, arms, legs = W["tights"], W["skirt"], W["arms"], W["legs"]
    hands = [a + b for a, b in zip(W["handR"], W["handL"])]
    hem = face.get("hem", 0.3 if face.get("female") or face.get("habit") else 0.7)
    sleeve = face.get("sleeve", SLEEVE)

    def neckline(co):
        """The neckline's height over the point (none: far from the neck): lower at the front (a round neck), close
        round the neck at the sides and back."""
        a = J["neck"]
        dx, dy = co.x - a.x, co.y - a.y
        r = math.hypot(dx, dy)
        if r > 0.14 or co.z < 1.4:
            return None
        if face.get("collar") and not (face.get("tie") == "chin" and dy > 0.0):  # the shirt closed up to its standing
            # collar (not behind, where a scarf tied under the chin lies over it)
            return collar_line(co) + 0.006
        return NECK_Z + NECK_DROP * min(0.0, dy / max(r, 1e-6))

    def neck_ok(co):
        nl = neckline(co)
        return nl is None or co.z < nl

    def sleeve_ok(i, co):
        if hands[i] > 0.3:
            return False
        s = "r" if co.x < 0 else "l"
        if W["fore" + ("R" if s == "r" else "L")][i] > 0.2:
            return forearm_t(i, co, s) < (0.1 if face.get("sleeves") else sleeve)  # under loose sleeves: hidden
        return True

    def top(i, co):
        return tights[i] > 0.5 and legs[i] < 0.5 and neck_ok(co) and sleeve_ok(i, co)
    objs.append(cloth_region(src, "tunic", cloth, top, 0.01))
    if face.get("mark"):  # the Order's mark (plan germanic-faces): a cross in a ring on the chest
        mark_on(objs[-1], material("mark_" + face["mark"], hexc(face["mark"]), rough=0.7, noise=0.1, scale=200),
                face.get("mark_z", MARK_Z), face.get("mark_size", 1.0))
    low = hem - 0.12 if "hem" in face else hem  # a face's own hem: cut there, not at the helper's coarse rows
    objs.append(cloth_region(src, "tunic_skirt", cloth, lambda i, co: skirt[i] > 0.5 and co.z > low, 0.016))
    objs.append(cloth_region(src, "hem", trim, lambda i, co: skirt[i] > 0.5 and low < co.z < 2 * hem + 0.03 - low, 0.024))
    if "hem" in face:
        for ob in objs[-2:]:
            cut(ob, (0, 0, hem), (0, 0, 1))
            hang_out(ob, hem)
        cut(objs[-1], (0, 0, hem + face.get("hem_band", 0.03)), (0, 0, -1))
    objs.append(cloth_region(src, "cuffs", trim, lambda i, co: tights[i] > 0.5 and arms[i] > 0.5 and hands[i] < 0.3
                             and (sleeve - 0.12 < forearm_t(i, co, "r" if co.x < 0 else "l") < sleeve), 0.013))
    if face.get("front_band"):  # a woven band down the front, collar to hem (plan vaidila-walker)
        for ob in objs[-4:]:
            if ob.name.startswith(("tunic", "tunic_skirt")):
                front_band(ob, trim, face["front_band"] / 2)
    if face.get("sleeves"):
        objs.append(sleeve_tubes(face["sleeves"], cloth))
    if face.get("undersleeve"):  # a shirt's sleeves in the robe's wide ones (plan orthodox-priest-walker)
        linen = material("linen_" + face["undersleeve"], hexc(face["undersleeve"]), rough=0.85, noise=0.2, scale=120, bump=0.15)
        objs.append(cloth_region(src, "undersleeve", linen, lambda i, co: tights[i] > 0.5 and arms[i] > 0.5 and hands[i] < 0.3
                                 and sleeve - 0.2 < forearm_t(i, co, "r" if co.x < 0 else "l") < 0.97, 0.007))
    if face.get("neck_band"):
        objs.append(yoke(src, material("linen_" + LINEN_YOKE, hexc(LINEN_YOKE), rough=0.85, noise=0.2, scale=120, bump=0.15)))
        if face.get("front_band"):
            front_band(objs[-1], trim, face["front_band"] / 2)
        objs.append(neck_band(src, material("collar_" + face["neck_band"], hexc(face["neck_band"]), rough=0.6, noise=0.35,
                                            scale=260, bump=0.2)))
    if face.get("collar"):  # a Slavic shirt's (plans slavic-faces, women-headdress): a standing band, the slit's below it
        red = face["trim"]
        objs.append(neck_band(src, embroidery("band", red, face.get("collar_cloth", LINEN_YOKE))))
        objs.append(placket([o for o in objs if o.name.startswith("tunic")], embroidery("slit", red, face.get("collar_cloth", LINEN_YOKE))))
    if face.get("cowl"):  # the hood down on the shoulders, in folds (plan monk-walker)
        objs += [yoke(src, cloth), cowl_down(cloth)]
    elif face.get("habit"):  # the habit's cowl on the shoulders (plan germanic-faces)
        objs.append(thicken(cloth_region(src, "cowl", cloth, lambda i, co: tights[i] > 0.5 and co.z > 1.39
                                         and arms[i] < 0.5 and neck_ok(co), 0.026), 0.008))
    if face.get("belt"):  # a woven belt at the waist, over a dress too: lofted round this body's own waist
        belt_mat = material("belt_" + face["belt"], hexc(face["belt"]), rough=0.7, noise=0.2, scale=200,
                            stripes=("Z", 300.0, 0.2))
        rings = []
        fit = 0.022 if face.get("hem") else 0.024  # a robe's lies closer
        for z in (0.99, 1.018) if face.get("hem") else BELT_Z:
            pts = [v.co for v in src.data.vertices if (tights[v.index] > 0.5 or skirt[v.index] > 0.5)
                   and arms[v.index] < 0.3 and hands[v.index] < 0.3 and abs(v.co.z - z) < 0.015]
            front, back = min(q.y for q in pts), max(q.y for q in pts)
            rings.append((z, max(abs(q.x) for q in pts) + fit, (back - front) / 2 + fit, (back + front) / 2))
        p = Parts()
        p.loft(rings, power=2.2)
        objs.append(thicken(p.obj("sash", belt_mat), 0.005))
    if face.get("cross"):
        objs += neck_cross(face, objs)
    ankle = max(J["r_an"].z, J["l_an"].z) + 0.05
    if face.get("barefoot"):  # bare legs, dark wraps round the ankles, the toes free (plan vaidila-walker)
        wrap = material("ankle_wraps", srgb(52, 44, 40), rough=0.85, noise=0.35, scale=90, bump=0.3,
                        stripes=("Z", 110.0, 0.35))
        toes = J["l_an"].y - 0.075
        objs.append(cloth_region(src, "ankle_wraps", wrap, lambda i, co: tights[i] > 0.5 and arms[i] < 0.3
                                 and 0.02 < co.z < ankle + 0.05 and co.y > toes, 0.009))
        return
    objs.append(cloth_region(src, "trousers", trousers, lambda i, co: tights[i] > 0.5 and arms[i] < 0.3
                             and ankle - 0.01 < co.z < 1.1, 0.006))
    sh = doll_body.region(src, lambda i, co: tights[i] > 0.5 and co.z < ankle + 0.01, 0, "shoes", grow=0.01)
    sh.data.materials.append(shoes)
    objs.append(remesh(sh, 0.004, 3))


def skin_objects(face, n, src, people=None, lines=0.0):
    """The body's skin (MPFB's "body" group, its lips and brows painted; `people`: doll_body.people_of; `lines`:
    doll_body.lines_of) and its head."""
    head = Head(src)
    skin = doll_body.region(src, W["body"], 0.5, "skin", fill=False)
    paint_skin(skin, head, face, people, lines)
    skin.data.materials.append(skin_material("skin_%s" % n, face, lines))
    return head, skin


def fur_parts(src, head, objs):
    """The fur vest over the shirt, its paler collar on the shoulders, a belt, a fur cap; the hair under it."""
    tights, skirt, arms, legs = W["tights"], W["skirt"], W["arms"], W["legs"]
    neck = J["neck"]

    def off_neck(co):
        return co.z < 1.4 or math.hypot(co.x - neck.x, co.y - neck.y) > 0.075
    # single sheets: a bake (villager.py) would find an inner side
    objs.append(cloth_region(src, "fur_vest", fur(), lambda i, co: tights[i] > 0.5 and legs[i] < 0.5
                                and arms[i] < 0.55 and co.z > 0.98 and off_neck(co), 0.036))
    objs.append(cloth_region(src, "tunic_skirt_fur", fur(), lambda i, co: skirt[i] > 0.5
                                and co.z > 0.78, 0.042))
    objs.append(cloth_region(src, "fur_collar", fur("fur_pale", (150, 122, 88)),
                                lambda i, co: tights[i] > 0.5 and co.z > 1.36 and off_neck(co)
                                and (arms[i] < 0.75 or co.z > 1.4), 0.058))
    objs.append(thicken(cloth_region(src, "guard_belt", leather_dark(), lambda i, co: (
        tights[i] > 0.5 or skirt[i] > 0.5) and arms[i] < 0.3 and 0.96 < co.z < 1.04, 0.056), 0.004))
    objs.append(scalp(head, "fur_cap", fur("fur_cap", (70, 50, 34)), "short", low=head.zcut + 0.07, grow=0.016, thick=0.01))


def mail_and_surcoat(src, objs, cloth, sign, on_sign, half=0.1, hem=True):
    """Mail to the elbows and mid-thigh for the tunic, a surcoat of `cloth` over it with a sign in the material `sign` on
    the chest (`on_sign(x, z)`, in `half`s from its middle) and, with `hem`, a hem of it; a belt. Single sheets of the
    body, as fur_parts."""
    for o in [o for o in objs if o.name.startswith("tunic")]:
        objs.remove(o)
        bpy.data.objects.remove(o)
    tights, skirt, arms, legs = W["tights"], W["skirt"], W["arms"], W["legs"]
    neck = J["neck"]

    def off_neck(co):
        return co.z < 1.4 or math.hypot(co.x - neck.x, co.y - neck.y) > 0.07

    def above_elbow(i, co):
        return all(W["fore" + s][i] < 0.3 or forearm_t(i, co, s.lower()) < 0.15 for s in "RL")
    hands = [a + b for a, b in zip(W["handR"], W["handL"])]
    objs.append(cloth_region(src, "mail", mail_material(), lambda i, co: tights[i] > 0.5 and legs[i] < 0.5 and hands[i] < 0.1
                             and (co.z > 1.36 or arms[i] > 0.3) and off_neck(co) and above_elbow(i, co), 0.022))
    objs.append(cloth_region(src, "tunic_skirt_mail", mail_material(), lambda i, co: skirt[i] > 0.5 and 0.6 < co.z < 0.86, 0.026))
    coat = cloth_region(src, "surcoat", cloth, lambda i, co: tights[i] > 0.5 and legs[i] < 0.5 and arms[i] < 0.42 and co.z > 0.98
                        and off_neck(co), 0.04)
    skirts = cloth_region(src, "tunic_skirt_coat", cloth, lambda i, co: skirt[i] > 0.5 and co.z > 0.7, 0.044)
    chest = V((0, min(v.co.y for v in coat.data.vertices if abs(v.co.x) < 0.05 and abs(v.co.z - 1.28) < 0.05), 1.28))

    def near(co):
        return co.y < chest.y + 0.1 and abs(co.x) < half * 1.15 and abs(co.z - chest.z) < half * 1.15
    for ob in (coat, skirts):
        ob.data.materials.append(sign)
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        for _ in range(3):
            fine = [e for e in bm.edges if e.calc_length() > 0.005 and all(near(v.co) if ob is coat else v.co.z < 0.76 for v in e.verts)]
            if fine:
                bmesh.ops.subdivide_edges(bm, edges=fine, cuts=1, use_grid_fill=True)
        for f in bm.faces:
            c = f.calc_center_median()
            if (ob is skirts and hem and c.z < 0.728) or (ob is coat and near(c) and on_sign(c.x / half, (c.z - chest.z) / half)):
                f.material_index = 1
        bm.to_mesh(ob.data)
        bm.free()
        objs.append(ob)
    objs.append(thicken(cloth_region(src, "guard_belt", leather_dark(), lambda i, co: (
        tights[i] > 0.5 or skirt[i] > 0.5) and arms[i] < 0.3 and 0.96 < co.z < 1.04, 0.058), 0.004))


def leitis_parts(src, head, objs):
    """A Leitis (plan leitis-guards) on his own body: mail, the red surcoat with the duke's sign and a yellow hem, steel
    shoulders and forearms, the helm."""
    mail_and_surcoat(src, objs, surcoat_red(), leitis_yellow(), duke_sign.on_sign)
    p = Parts()
    pauldrons(p, 0.012, 3)
    for s in ("r", "l"):
        el, wr = J[s + "_el"], J[s + "_wr"]
        p.limb(el.lerp(wr, 0.1), el.lerp(wr, 0.92), 0.056, 0.044)
    objs.append(solid(p, "leitis_plates", steel("leitis_plate", (0.62, 0.63, 0.66, 1), 0.26), voxel=0.006, smooth=2))
    objs += leitis_helm(head)


# ---- the Order's men-at-arms (plan order-commander): a white surcoat with the Order's dark mark

ORDER_WHITE, ORDER_BLACK = (222, 218, 206), (34, 34, 40)
ORDER_HALF = 0.13  # the surcoat's mark: half the square it lies in


def order_white():
    return material("order_white", srgb(*ORDER_WHITE), rough=0.85, noise=0.16, scale=45, bump=0.15, sheen=0.2)


def order_black():
    return material("order_black", srgb(*ORDER_BLACK), rough=0.75, noise=0.12, scale=40)


def on_order_mark(x, z):
    """order_mark in halves of a square (-1 to 1): the whole mark in it, its foot down to the edge."""
    k = MARK_ARM * 1.25
    return order_mark(x * k, z * k - MARK_ARM * 0.25)


def knight_parts(src, head, objs):
    """A knight of the Order, bareheaded: mail and the white surcoat, his mail hood down round the neck."""
    mail_and_surcoat(src, objs, order_white(), order_black(), on_order_mark, ORDER_HALF, hem=False)
    tights, neck = W["tights"], J["neck"]
    objs.append(thicken(cloth_region(src, "knight_hood", mail_material(), lambda i, co: tights[i] > 0.5 and co.z > 1.4
                                     and 0.062 < math.hypot(co.x - neck.x, co.y - neck.y) < 0.125, 0.056), 0.008))


def order_parts(src, head, objs):
    """A man-at-arms of the Order: mail, the white surcoat, a mail hood and a kettle hat."""
    mail_and_surcoat(src, objs, order_white(), order_black(), on_order_mark, ORDER_HALF, hem=False)
    p = Parts()
    for s in ("r", "l"):
        el, wr = J[s + "_el"], J[s + "_wr"]
        p.limb(el.lerp(wr, 0.1), el.lerp(wr, 0.92), 0.054, 0.043)
    objs.append(solid(p, "order_sleeves", leather_dark(), voxel=0.006, smooth=2))
    objs += kettle_hat(head) + mail_hood(head, chin=1.596, top=1.74)


# ---- a Slavic boyar's druzhina (plan belozersk-town-life): a mail shirt over a red kaftan, a pointed helm, a long shield

DRUZHINA_PALE = (214, 178, 96)


def druzhina_parts(src, head, objs):
    """A guard of the boyar's: a mail shirt to the elbows and the hips over his kaftan (the ROSTER row's `cloth`), whose
    skirt and sleeves show, a belt, dark bracers, the pointed helm."""
    tights, skirt, arms, legs = W["tights"], W["skirt"], W["arms"], W["legs"]
    neck = J["neck"]

    def off_neck(co):
        return co.z < 1.4 or math.hypot(co.x - neck.x, co.y - neck.y) > 0.07

    def above_elbow(i, co):
        return all(W["fore" + s][i] < 0.3 or forearm_t(i, co, s.lower()) < 0.08 for s in "RL")
    hands = [a + b for a, b in zip(W["handR"], W["handL"])]
    objs.append(cloth_region(src, "mail", mail_material(), lambda i, co: tights[i] > 0.5 and legs[i] < 0.5 and hands[i] < 0.1
                             and co.z > 0.98 and off_neck(co) and above_elbow(i, co), 0.036))
    objs.append(cloth_region(src, "tunic_skirt_mail", mail_material(), lambda i, co: skirt[i] > 0.5 and co.z > 0.8, 0.042))
    objs.append(thicken(cloth_region(src, "guard_belt", leather_dark(), lambda i, co: (
        tights[i] > 0.5 or skirt[i] > 0.5) and arms[i] < 0.3 and 0.96 < co.z < 1.04, 0.056), 0.004))
    p = Parts()
    for s in ("r", "l"):
        el, wr = J[s + "_el"], J[s + "_wr"]
        p.limb(el.lerp(wr, 0.4), el.lerp(wr, 0.92), 0.052, 0.043)
    objs.append(solid(p, "druzhina_bracers", leather_dark(), voxel=0.006, smooth=2))
    objs += druzhina_helm(head) + mail_hood(head, chin=1.596, top=1.74)


def druzhina_helm(head):
    """A pointed helm: a round bowl drawn in to a spire with a knob, a gilt band and a nose guard."""
    bright = steel("druzhina_helm_steel", (0.6, 0.61, 0.64, 1), 0.27)

    def spire(p):
        rings = [(1.745, 0.118), (1.79, 0.109), (1.83, 0.088), (1.862, 0.058), (1.89, 0.032), (1.93, 0.016), (1.985, 0.009)]
        for (z0, r0), (z1, r1) in zip(rings, rings[1:]):
            p.limb((0, 0.016, z0), (0, 0.016, z1), r0, r1, ends=False, seg=40, flat=1.12)
    objs = [shell(head, "druzhina_helm", bright, 0.026, [((0, 0, 1.715), (0, 0, 1))], extra=spire, smooth=4)]

    def gilt(p):
        for k in range(3):
            p.torus((0, 0.016, 1.712 + 0.011 * k), 0.119, 0.008, flat=1.14)
        p.sphere((0, 0.016, 1.988), 0.014, seg=12)
        p.torus((0, 0.016, 1.888), 0.034, 0.006, flat=1.05)
        p.box((0, -0.128, 1.685), (0.02, 0.012, 0.085))
    objs.append(old_parts(head, gilt, "druzhina_helm_gilt", brass()))
    return objs


GUARD_DRESS = {"fur": fur_parts, "leitis": leitis_parts, "order": order_parts, "knight": knight_parts, "druzhina": druzhina_parts}  # a ROSTER row's `guard`


def figure(face, n, extra=None, macros=None, guard=None):
    """Portrait n's figure: its MPFB body in its skin, its eyes, hair, beard and headgear, its clothes (posed, turned
    by YAW), its right fist alone, and its head's frame (turned too). `extra`: more MPFB targets (an expression);
    `macros`: a body of its own instead of portrait n's (a villager, villagers.py; n its id); `guard`: a
    guard's dress (GUARD_DRESS)."""
    src = BODY.body(n if macros is None else macros, "body_%s" % n, extra)
    shape = doll_body.MACROS[n] if macros is None else macros
    head, skin = skin_objects(face, n, src, doll_body.people_of(shape), doll_body.lines_of(shape))
    objs = [skin]
    eye_objects(head, face, objs)
    brow_objects(head, face, objs)
    hair_parts(face, head, objs)
    clothes(face, n, src, objs)
    if guard:
        GUARD_DRESS[guard](src, head, objs)
    hand = right_hand(skin)
    remove([src])
    return pose(objs), pose([hand])[0], Matrix.Rotation(YAW, 4, "Z") @ head.frame


def right_hand(skin):
    """The right fist alone (drawn over the main-hand weapon): a region of the figure's (unturned) skin."""
    ob = doll_body.region(skin, W["handR"], 0.5, "hand", fill=False)
    ob.data.materials.append(skin.data.materials[0])
    return ob


# ---------------------------------------------------------------- scene


def setup_scene(samples):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 4
    sc.cycles.transparent_max_bounces = 32  # the asset hair's stacked cards (plan mpfb-hair)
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


def fur(name="fur", colour=(86, 62, 42)):
    return material(name, srgb(*colour), rough=1.0, noise=0.6, scale=150, bump=0.9, sheen=0.15)


def pauldrons(p, grow, layers=3):
    for s in ("r", "l"):
        sh = J[s + "_sh"]
        sx = -1 if s == "r" else 1
        for k in range(layers):
            p.ellipsoid(sh + V((sx * (0.006 + 0.012 * k), 0, 0.04 - 0.045 * k)),
                        (0.092 + grow - 0.008 * k, 0.09 + grow - 0.006 * k, 0.06),
                        rot=Matrix.Rotation(sx * 0.5, 4, "Y"))


def flared(z, src_z, grow, extra):
    """The trunk's ring at src_z, `grow` larger, widened by `extra`, moved to height z (an armour's skirt)."""
    _, rx, ry, cy = ring(src_z, grow)
    return (z, rx + extra, ry + extra * 0.7, cy)


def body_armour(kind):
    objs = []
    if kind == "leather_armour":
        mat, dark = leather(), leather_dark()
        g = 0.026
        p = Parts()
        torso(p, grow=g, lo=0.9, hi=1.5)
        for sx in (-1, 1):
            p.ellipsoid(J["r_sh" if sx < 0 else "l_sh"] + V((sx * 0.01, 0, 0.045)), (0.085, 0.08, 0.035),
                        rot=Matrix.Rotation(sx * 0.45, 4, "Y"))
        p.loft([flared(0.78, 0.84, g, 0.05), flared(0.88, 0.9, g, 0.012), flared(0.98, 0.98, g, 0.0)])
        objs.append(solid(p, kind, mat, smooth=6))
        p = Parts()
        band(p, 0.985, g + 0.004, 0.009)
        objs.append(p.obj(kind + "_bands", dark))
        p = Parts()
        for k in range(7):
            z = 1.4 - k * 0.06
            f = front_of(z, g + 0.002)
            for sx in (-1, 1):
                p.sphere(f + V((sx * 0.04, 0.004, 0)), 0.007, seg=8)
        objs.append(p.obj(kind + "_studs", brass()))
        return objs
    if kind == "fur_armour":  # plan village-guards: a wolf's pelt vest, a paler collar, belted, its hem ragged
        g = 0.034
        p = Parts()
        torso(p, grow=g, lo=0.9, hi=1.49)
        p.loft([flared(0.74, 0.84, g, 0.055), flared(0.86, 0.9, g, 0.018), flared(0.98, 0.98, g, 0.0)])
        for k in range(26):  # tufts round the hem
            a = 2 * math.pi * k / 26
            z, rx, ry, cy = flared(0.75, 0.84, g, 0.055)
            c = V((rx * math.sin(a), cy + ry * math.cos(a), z))
            p.limb(c + V((0, 0, 0.03)), c - V((0, 0, 0.02 + 0.02 * ((k * 7) % 5) / 4)), 0.026, 0.006, seg=8)
        objs.append(solid(p, kind, fur(), smooth=2))
        p = Parts()
        for sx in (-1, 1):
            p.ellipsoid(J["r_sh" if sx < 0 else "l_sh"] + V((sx * -0.01, 0, 0.05)), (0.105, 0.1, 0.05),
                        rot=Matrix.Rotation(sx * 0.45, 4, "Y"))
        band(p, 1.475, g + 0.006, 0.032)
        objs.append(solid(p, kind + "_collar", fur("fur_pale", (150, 122, 88)), smooth=2))
        p = Parts()
        band(p, 0.985, g + 0.006, 0.013)
        objs.append(p.obj(kind + "_belt", leather_dark()))
        return objs
    dark = kind == "knights_plate"
    metal = steel("plate_steel", (0.58, 0.6, 0.63, 1)) if not dark else steel("knight_steel", (0.2, 0.21, 0.24, 1), 0.28)
    trim = gold() if dark else steel("plate_edge", (0.75, 0.75, 0.76, 1), 0.25)
    g = 0.036 if dark else 0.032
    p = Parts()
    torso(p, grow=g, lo=0.92, hi=1.5)
    p.loft([flared(0.78, 0.84, g, 0.05), flared(0.86, 0.86, g, 0.03), flared(0.95, 0.95, g, 0.0)])
    objs.append(solid(p, kind, metal, smooth=6))
    p = Parts()
    pauldrons(p, 0.014 if dark else 0.006, 3 if dark else 2)
    for s in ("r", "l"):
        p.limb(J[s + "_el"].lerp(J[s + "_wr"], 0.12), J[s + "_el"].lerp(J[s + "_wr"], 0.9), 0.056, 0.046)
        p.sphere(J[s + "_el"], 0.058)
        p.limb(J[s + "_sh"].lerp(J[s + "_el"], 0.4), J[s + "_sh"].lerp(J[s + "_el"], 0.9), 0.066, 0.058)
    objs.append(solid(p, kind + "_arms", metal, smooth=3))
    p = Parts()
    band(p, 1.5, g + 0.006, 0.016)  # gorget
    for z in (1.05, 0.95):
        band(p, z, g + (0.008 if dark else 0.002), 0.009)
    _, rx, ry, cy = flared(0.86, 0.86, g, 0.03)
    p.torus((0, cy, 0.86), rx + 0.004, 0.009, flat=ry / rx)
    for s in ("r", "l"):
        p.torus(J[s + "_el"].lerp(J[s + "_wr"], 0.9), 0.05, 0.008,
                rot=mat_to(J[s + "_el"], J[s + "_wr"]).to_3x3().to_4x4())
    objs.append(p.obj(kind + "_trim", trim))
    if dark:
        c = front_of(1.29, g + 0.004)
        p = Parts()
        p.ellipsoid(c, (0.045, 0.012, 0.045), seg=24)
        for k in range(8):
            a = k * math.pi / 4
            d = V((math.cos(a), 0, math.sin(a)))
            p.limb(c + d * 0.05 + V((0, -0.002, 0)), c + d * 0.085, 0.01, 0.002, seg=8)
        objs.append(p.obj(kind + "_sun", gold()))
    return objs


def helm():
    """An iron cap on the widest head (the envelope's), its band, nasal and cheek guards."""
    iron = steel("helm_iron", (0.45, 0.46, 0.48, 1), 0.38)
    head = Head(ENV)
    objs = [shell(head, "iron_helm", iron, 0.026, [((0, 0, 1.70), (0, 0, 1))])]

    def band_parts(p):
        p.torus((0, 0.016, 1.70), 0.114, 0.011, flat=1.14)
        p.box((0, -0.12, 1.665), (0.016, 0.012, 0.085))
        for sx in (-1, 1):
            p.box((sx * 0.097, -0.03, 1.635), (0.014, 0.075, 0.1), rot=Matrix.Rotation(sx * 0.12, 4, "Y"))
        p.limb((0, 0.016, 1.81), (0, 0.016, 1.87), 0.025, 0.004)
    objs.append(old_parts(head, band_parts, "iron_helm_band", steel("helm_band", (0.5, 0.4, 0.22, 1), 0.35)))
    return objs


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


# ---------------------------------------------------------------- the Leitis's gear (plan leitis-gear)

LEITIS_RED, LEITIS_YELLOW = (142, 20, 24), (232, 180, 48)


def mail_material(name="mail", ring=(0.72, 0.73, 0.76, 1), rough=0.42):
    """Riveted mail: rows of small rings (a dot pattern, each row half a ring on) of the colour `ring`, dark between them."""
    if name in _MATS:
        return _MATS[name]
    m = steel(name, (0.5, 0.51, 0.53, 1), rough)
    nt = m.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    coords = nt.nodes.new("ShaderNodeTexCoord")
    xyz = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(coords.outputs["Object"], xyz.inputs["Vector"])

    def maths(op, a, b=None):
        n = nt.nodes.new("ShaderNodeMath")
        n.operation = op
        for i, v in enumerate((a, b)):
            if isinstance(v, (int, float)):
                n.inputs[i].default_value = v
            elif v is not None:
                nt.links.new(v, n.inputs[i])
        return n.outputs[0]
    k = 2 * math.pi / 0.022
    across = maths("ADD", xyz.outputs["X"], xyz.outputs["Y"])
    dots = maths("MULTIPLY", maths("SINE", maths("MULTIPLY", across, k)),
                 maths("SINE", maths("MULTIPLY", xyz.outputs["Z"], k)))
    lit = maths("ADD", maths("MULTIPLY", dots, 0.5), 0.5)
    ramp = nt.nodes.new("ShaderNodeMix")
    ramp.data_type = "RGBA"
    nt.links.new(lit, ramp.inputs["Factor"])
    ramp.inputs["A"].default_value = (0.05, 0.05, 0.055, 1)
    ramp.inputs["B"].default_value = ring
    nt.links.new(ramp.outputs["Result"], bsdf.inputs["Base Color"])
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.7
    bump.inputs["Distance"].default_value = 0.004
    nt.links.new(lit, bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def surcoat_red():
    return material("leitis_red", srgb(*LEITIS_RED), rough=0.85, noise=0.25, scale=35, bump=0.15, sheen=0.2)


def leitis_yellow():
    return material("leitis_yellow", srgb(*LEITIS_YELLOW), rough=0.75, noise=0.12, scale=40)


def leitis_armour():
    """The duke's guard's coat: mail to the elbows and mid-thigh, a red sleeveless surcoat with the duke's sign over
    it, steel on the shoulders, elbows and forearms, a leather belt."""
    objs = []
    g = 0.024
    p = Parts()
    torso(p, grow=g, lo=0.9, hi=1.51, arms_to=1)
    p.loft([flared(0.665, 0.84, g, 0.075), flared(0.76, 0.84, g, 0.05), flared(0.88, 0.88, g, 0.02), flared(0.97, 0.97, g, 0.0)])
    objs.append(solid(p, "leitis_armour", mail_material(), smooth=5))
    # the surcoat: open at the sides of the neck and the shoulders, its skirt above the mail's hem
    g = 0.036
    p = Parts()
    torso(p, grow=g, lo=0.9, hi=1.465)
    p.loft([flared(0.735, 0.84, g, 0.07), flared(0.82, 0.84, g, 0.042), flared(0.9, 0.9, g, 0.014), flared(0.98, 0.98, g, 0.0)])
    coat = solid(p, "leitis_surcoat", surcoat_red(), voxel=0.005, smooth=5)
    coat.data.materials.append(leitis_yellow())
    c, half = V((0, 0, 1.3)), 0.085

    def near(co):
        return co.y < ring(co.z)[3] and abs(co.x) < half * 1.1 and abs(co.z - c.z) < half * 1.1
    bm = bmesh.new()
    bm.from_mesh(coat.data)
    bmesh.ops.subdivide_edges(bm, edges=[e for e in bm.edges if all(near(v.co) for v in e.verts)], cuts=2, use_grid_fill=True)
    for f in bm.faces:
        q = f.calc_center_median()
        if q.z < 0.757 or (near(q) and duke_sign.on_sign(q.x / half, (q.z - c.z) / half)):
            f.material_index = 1
    bm.to_mesh(coat.data)
    bm.free()
    for f in coat.data.polygons:
        f.use_smooth = True
    objs.append(coat)
    plate = steel("leitis_plate", (0.62, 0.63, 0.66, 1), 0.26)
    p = Parts()
    pauldrons(p, 0.004, 3)
    for s in ("r", "l"):
        el, wr = J[s + "_el"], J[s + "_wr"]
        p.sphere(el, 0.057)
        p.limb(el.lerp(wr, 0.12), el.lerp(wr, 0.9), 0.054, 0.044)
    objs.append(solid(p, "leitis_plates", plate, voxel=0.005, smooth=2))
    p = Parts()
    p.loft([ring(1.0, g + 0.008), ring(1.035, g + 0.008)], power=2.2)
    objs.append(thicken(p.obj("leitis_belt", leather_dark()), 0.005))
    p = Parts()
    p.box(front_of(1.017, g + 0.015), (0.05, 0.012, 0.05))
    for s in ("r", "l"):
        p.torus(J[s + "_el"].lerp(J[s + "_wr"], 0.9), 0.047, 0.006, rot=mat_to(J[s + "_el"], J[s + "_wr"]).to_3x3().to_4x4())
    objs.append(p.obj("leitis_brass", brass()))
    return objs


def mail_hauberk():
    """A plain mail hauberk (plan mail-armour-item): riveted mail to the elbows and the knees, over a padded collar,
    sleeve ends and hem of linen, a narrow leather belt."""
    objs = []
    g = 0.026
    p = Parts()
    torso(p, grow=g, lo=0.9, hi=1.51, arms_to=1)
    p.loft([flared(0.6, 0.84, g, 0.058), flared(0.7, 0.84, g, 0.046), flared(0.82, 0.84, g, 0.028), flared(0.9, 0.9, g, 0.012),
            flared(0.98, 0.98, g, 0.0)])
    _, rx, ry, cy = ring(1.49, g)
    p.loft([(1.48, rx, ry, cy), (1.515, rx * 0.8, ry * 0.95, cy), (1.55, 0.085, 0.085, cy)])  # the shoulders' slope to the neck
    for s in ("r", "l"):  # wide sleeves, a little past the elbow
        p.limb(J[s + "_sh"].lerp(J[s + "_el"], 0.3), J[s + "_el"].lerp(J[s + "_wr"], 0.1), 0.088, 0.084)
    objs.append(solid(p, "mail_hauberk", mail_material("mail_iron", (0.4, 0.41, 0.44, 1), 0.5), smooth=5))
    linen = material("hauberk_padding", srgb(150, 128, 92), rough=0.95, noise=0.3, scale=60, bump=0.4)
    p = Parts()
    p.torus((0, cy, 1.55), 0.082, 0.012)
    p.loft([flared(0.58, 0.84, g, 0.055), flared(0.62, 0.84, g, 0.05)])
    for s in ("r", "l"):
        p.limb(J[s + "_el"], J[s + "_el"].lerp(J[s + "_wr"], 0.16), 0.074, 0.072)
    objs.append(solid(p, "hauberk_padding", linen, smooth=3))
    p = Parts()
    p.loft([ring(1.0, g + 0.007), ring(1.03, g + 0.007)], power=2.2)
    objs.append(thicken(p.obj("hauberk_belt", leather_dark()), 0.005))
    p = Parts()
    p.box(front_of(1.015, g + 0.014), (0.04, 0.012, 0.042))
    objs.append(p.obj("hauberk_buckle", brass()))
    return objs


def leitis_helm(head=None):
    """A tall conical helm with a brim band, mail hanging from it round the face and the neck. `head`: a person's own
    (plan leitis-guards), else the doll's."""
    head = head or Head(ENV)
    bright = steel("leitis_helm_steel", (0.64, 0.65, 0.68, 1), 0.24)

    def cone(p):
        p.limb((0, 0.016, 1.735), (0, 0.016, 1.93), 0.108, 0.006, ends=False, seg=40, flat=1.12)
    objs = [shell(head, "leitis_helm", bright, 0.024, [((0, 0, 1.70), (0, 0, 1))], extra=cone, smooth=8)]

    def band_parts(p):
        p.torus((0, 0.016, 1.705), 0.115, 0.012, flat=1.14)
        for k in range(14):
            a = 2 * math.pi * k / 14
            p.sphere((0.126 * math.cos(a), 0.016 + 0.142 * math.sin(a), 1.706), 0.0055, seg=8)
    objs.append(old_parts(head, band_parts, "leitis_helm_band", brass()))
    return objs + mail_hood(head)


def mail_hood(head, chin=1.612, top=1.70):
    """Mail round the face and the neck, below a helm: up to `top`, in front to `chin` (the old head frame's heights)."""
    objs = []
    mail = mail_material()
    objs.append(shell(head, "leitis_aventail_back", mail, 0.026, [((0, 0, top), (0, 0, -1)), ((0, -0.035, 1.7), (0, 1, 0))]))
    objs.append(shell(head, "leitis_aventail_chin", mail, 0.026, [((0, 0, chin), (0, 0, -1))]))
    p = Parts()
    n = J["neck_top"]
    p.loft([(1.475, 0.165, 0.135, n.y + 0.01), (1.505, 0.14, 0.12, n.y + 0.005), (1.545, 0.095, 0.095, n.y), (1.585, 0.085, 0.09, n.y)], power=2.0)
    objs.append(solid(p, "leitis_aventail", mail, voxel=0.005, smooth=4))
    return objs


def kettle_hat(head):
    """A kettle hat: a round iron crown with a ridge, a wide brim sloping down all round."""
    iron = steel("kettle_hat", (0.5, 0.51, 0.54, 1), 0.34)

    def ridge(p):
        p.limb((0, 0.016, 1.75), (0, 0.016, 1.862), 0.114, 0.035, ends=True, seg=40, flat=1.12)
    objs = [shell(head, "kettle_crown", iron, 0.028, [((0, 0, 1.728), (0, 0, 1))], extra=ridge, smooth=8)]

    def brim(p):
        for k in range(5):  # a sloping ring, by nested tori
            p.torus((0, 0.018, 1.738 - 0.006 * k), 0.119 + 0.012 * k, 0.008, flat=1.13)
    objs.append(old_parts(head, brim, "kettle_brim", iron, solid_voxel=0.005))
    return objs


SHIELD_W, SHIELD_H = 0.375, 0.72  # the Leitis's pavise: 2 x 4 cells on the doll's picture


def leitis_shield(at=None, coarse=False):
    """A tall ridged pavise: brown leather over boards, a red lozenge with the duke's sign, a brass boss near each
    corner, a stitched dark rim. `at`: where it goes (its middle at the origin, its face to -Y), else before the
    doll's left fist. `coarse`: the bare board of few faces, a low-poly model's own."""
    turn = at or Matrix.Translation(J["l_fist"] + V((0.02, -0.085, -0.03))) @ Matrix.Rotation(-0.3 - YAW, 4, "Z")
    brown = material("leitis_board", srgb(104, 64, 36), rough=0.6, noise=0.45, scale=9, bump=0.25)
    hw, hh = SHIELD_W / 2, SHIELD_H / 2

    def half_width(z):
        return hw * (1.0 - 0.10 * max(0.0, -z / hh) ** 2)

    def depth(x):  # the face bends back to its sides, a round ridge runs down its middle
        return 1.1 * x * x - 0.03 * math.exp(-(x / 0.035) ** 2)
    nx, nz = (10, 3) if coarse else (150, 300)
    p = Parts()
    rows = []
    for j in range(nz + 1):
        z = -hh + SHIELD_H * j / nz
        rows.append([p.bm.verts.new((half_width(z) * (2 * i / nx - 1), depth(half_width(z) * (2 * i / nx - 1)), z)) for i in range(nx + 1)])
    for r0, r1 in zip(rows, rows[1:]):
        for i in range(nx):
            f = p.bm.faces.new((r0[i], r0[i + 1], r1[i + 1], r1[i]))
            q = f.calc_center_median()
            edge = min(half_width(q.z) - abs(q.x), hh - abs(q.z))
            if edge < 0.016:
                f.material_index = 3
            elif abs(q.x) / 0.152 + abs(q.z - 0.02) / 0.19 < 1:
                f.material_index = 2 if duke_sign.on_sign(q.x / 0.075, (q.z - 0.02) / 0.075) else 1
    ob = p.obj("leitis_shield", brown)
    for m in (surcoat_red(), leitis_yellow(), leather_dark()):
        ob.data.materials.append(m)
    solidify = ob.modifiers.new("solid", "SOLIDIFY")
    solidify.thickness = 0.014
    solidify.offset = -1.0
    apply_mods(ob)
    if coarse:
        ob.data.transform(turn)
        return [ob]
    p = Parts()
    for sx in (-1, 1):
        for z in (0.25, -0.22):
            at = V((sx * 0.12, depth(0.12) - 0.004, z))
            p.ellipsoid(at, (0.011, 0.012, 0.011), seg=12)
            p.torus(at, 0.023, 0.005, rot=Matrix.Rotation(math.pi / 2, 4, "X"), seg=20)
    bosses = p.obj("leitis_bosses", brass())
    for o in (ob, bosses):
        o.data.transform(turn)
    return [ob, bosses]


def order_shield(at, coarse=False):
    """A heater shield (plan order-commander): white over boards, the Order's dark mark, a dark leather rim; straight on
    top, to a point below. `at`, `coarse`: as leitis_shield's."""
    hw, hh = 0.2, 0.27

    def half_width(z):
        return hw * math.sqrt(max(0.0, 1.0 - (max(0.0, 0.35 * hh - z) / (1.35 * hh)) ** 2.2))

    def depth(x):
        return 1.4 * x * x
    nx, nz = (8, 7) if coarse else (160, 220)
    p = Parts()
    rows = []
    for j in range(nz + 1):
        z = -hh * 0.995 + hh * 1.995 * j / nz
        w = half_width(z)
        rows.append([p.bm.verts.new((w * (2 * i / nx - 1), depth(w * (2 * i / nx - 1)), z)) for i in range(nx + 1)])
    for r0, r1 in zip(rows, rows[1:]):
        for i in range(nx):
            f = p.bm.faces.new((r0[i], r0[i + 1], r1[i + 1], r1[i]))
            q = f.calc_center_median()
            if min(half_width(q.z) - abs(q.x), half_width(q.z - 0.014) - abs(q.x) + 0.004, hh - q.z) < 0.014:
                f.material_index = 2
            elif on_order_mark(q.x / 0.15, (q.z - 0.05) / 0.15):
                f.material_index = 1
    ob = p.obj("order_shield", order_white())
    for m in (order_black(), leather_dark()):
        ob.data.materials.append(m)
    solidify = ob.modifiers.new("solid", "SOLIDIFY")
    solidify.thickness = 0.014
    solidify.offset = -1.0
    apply_mods(ob)
    ob.data.transform(at)
    return [ob]


def druzhina_shield(at, coarse=False):
    """A long shield (plan belozersk-town-life): round on top, down to a point; red over boards, a pale border, a pale sun
    of eight rays round an iron boss, a dark leather rim. `at`, `coarse`: as leitis_shield's."""
    hw, hh, top = 0.21, 0.4, 0.17  # its widest line lies `top` above the middle

    def half_width(z):
        if z > top:
            return hw * math.sqrt(max(0.0, 1.0 - ((z - top) / (hh - top)) ** 2))
        return hw * max(0.0, 1.0 - ((top - z) / (hh + top)) ** 1.7)

    def depth(x):
        return 1.5 * x * x
    nx, nz = (8, 9) if coarse else (160, 300)
    p = Parts()
    rows = []
    for j in range(nz + 1):
        z = -hh * 0.99 + hh * 1.98 * j / nz
        w = half_width(z)
        rows.append([p.bm.verts.new((w * (2 * i / nx - 1), depth(w * (2 * i / nx - 1)), z)) for i in range(nx + 1)])
    for r0, r1 in zip(rows, rows[1:]):
        for i in range(nx):
            f = p.bm.faces.new((r0[i], r0[i + 1], r1[i + 1], r1[i]))
            q = f.calc_center_median()
            edge = min(half_width(q.z) - abs(q.x), half_width(q.z + 0.012) - abs(q.x) + 0.004, hh - q.z)
            r, a = math.hypot(q.x, q.z - top), math.atan2(q.z - top, q.x)
            ray = 0.062 + 0.055 * abs(math.cos(4 * a)) ** 3
            if edge < 0.013:
                f.material_index = 2
            elif 0.024 < edge < 0.036 or 0.05 < r < ray:
                f.material_index = 1
            elif r < 0.042:
                f.material_index = 3
    ob = p.obj("druzhina_shield", surcoat_red())
    for m in (material("druzhina_pale", srgb(*DRUZHINA_PALE), rough=0.7, noise=0.15, scale=40), leather_dark(),
              steel("druzhina_boss", (0.5, 0.51, 0.54, 1), 0.34)):
        ob.data.materials.append(m)
    solidify = ob.modifiers.new("solid", "SOLIDIFY")
    solidify.thickness = 0.014
    solidify.offset = -1.0
    apply_mods(ob)
    ob.data.transform(at)
    return [ob]


def leg_section(side, z, src=None):
    """The leg's section at height z on the envelope's tights: its centre and radius."""
    src = src or ENV
    sx = -1 if side == "r" else 1
    pts = [v.co for i, v in enumerate(src.data.vertices)
           if W["tights"][i] > 0.5 and abs(v.co.z - z) < 0.01 and v.co.x * sx > 0.02 and W["arms"][i] < 0.3]
    c = sum(pts, V()) / len(pts)
    return c, max((V((p.x, p.y, 0)) - V((c.x, c.y, 0))).length for p in pts)


def boots():
    """Leather boots to below the knee, on the envelope's legs and feet."""
    objs = []
    tops = {s: J[s + "_kn"].lerp(J[s + "_an"], 0.25).z for s in ("r", "l")}
    ob = doll_body.region(ENV, lambda i, co: W["tights"][i] > 0.5 and W["arms"][i] < 0.3
                          and co.z < tops["r" if co.x < 0 else "l"], 0, "leather_boots", grow=0.018)
    ob.data.materials.append(leather())
    objs.append(remesh(ob, 0.004, 3))
    p = Parts()
    for s in ("r", "l"):
        c, r = leg_section(s, tops[s] - 0.012)
        p.torus(c, r + 0.026, 0.016, rot=mat_to(J[s + "_an"], J[s + "_kn"]).to_3x3().to_4x4())
        c, r = leg_section(s, J[s + "_an"].z + 0.05)
        p.torus(c, r + 0.02, 0.007, rot=mat_to(J[s + "_an"], J[s + "_kn"]).to_3x3().to_4x4())
    objs.append(p.obj("boot_cuffs", leather_dark()))
    return objs


def glove_mesh(name, keep, mat):
    """The envelope's hands where keep(i, co), a leather's thickness out."""
    ob = doll_body.region(ENV, lambda i, co: W["body"][i] > 0.5 and keep(i, co), 0, name, grow=0.006)
    ob.data.materials.append(mat)
    return remesh(ob, 0.003, 2)


def gloves(fist=False):
    """Leather gloves with a cuff on the wrist (plan magic-shop); `fist`: the right fist alone, over a held weapon."""
    if fist:
        return [glove_mesh("glove_fist", lambda i, co: W["handR"][i] > 0.5, leather())]

    def on(i, co):
        return W["handR"][i] > 0.4 or W["handL"][i] > 0.4 or any(
            W["fore" + s][i] > 0.2 and forearm_t(i, co, s.lower()) > 0.74 for s in "RL")
    objs = [glove_mesh("leather_gloves", on, leather())]
    p = Parts()
    for s in ("r", "l"):
        el, wr = J[s + "_el"], J[s + "_wr"]
        p.torus(el.lerp(wr, 0.76), 0.043, 0.007, rot=mat_to(el, wr).to_3x3().to_4x4())
    objs.append(p.obj("glove_cuffs", leather_dark()))
    return objs


def belt():
    objs = []
    p = Parts()
    p.loft([ring(0.985, 0.03), ring(1.045, 0.03)], power=2.2)
    objs.append(thicken(p.obj("leather_belt", leather_dark()), 0.006))
    p = Parts()
    p.box(front_of(1.015, 0.04), (0.07, 0.014, 0.07))
    objs.append(p.obj("buckle", brass(), smooth=False))
    _, rx, ry, cy = ring(0.95, 0.03)
    p = Parts()
    p.box((rx * 0.78, cy - ry * 0.55, 0.94), (0.08, 0.05, 0.1), rot=Matrix.Rotation(-0.6, 4, "Z"))
    objs.append(solid(p, "pouch", leather(), voxel=0.006, smooth=3))
    return objs


def cloak():
    """A wool cloak hanging from the shoulders behind the body, wider and folded towards its hem."""
    wool = material("cloak_wool", srgb(110, 26, 24), rough=0.9, noise=0.3, scale=60, bump=0.2, sheen=0.5)
    _, rx0, ry0, cy = ring(1.43, 0.05)
    top = max(J["r_sh"].z, J["l_sh"].z) + 0.04
    bm = bmesh.new()
    rows = []
    nz, na = 30, 48
    for i in range(nz + 1):
        t = i / nz
        z = top - t * (top - 0.34)
        rx = rx0 + 0.15 * t ** 0.8
        ry = ry0 + 0.1 * t
        span = math.radians(95 + 30 * t)
        row = []
        for j in range(na + 1):
            a = -span + 2 * span * j / na
            fold = 0.03 * t * math.sin(9 * a + 1.3) + 0.012 * t * math.sin(23 * a)
            x = (rx + fold) * math.sin(a)
            y = cy + 0.02 + (ry + fold) * math.cos(a)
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
    _, rx, ry, cy = ring(1.5, 0.03)
    p.torus((0, cy + 0.01, top), rx * 0.8, 0.018, flat=ry / rx)
    trim = material("cloak_trim", srgb(170, 120, 50), rough=0.6, noise=0.2, scale=90)
    return [ob, p.obj("cloak_collar", trim)]


def folded_cloak():
    """The wool cloak folded into a flat bundle (plan foldable-items), its grid picture: the cloth in a serpentine of
    layers, their round folds to the viewer, the collar's trim across its top; tilted, so the level camera sees it a
    little from above."""
    wool = material("cloak_wool_folded", srgb(110, 26, 24), rough=0.9, noise=0.3, scale=60, bump=0.2)
    trim = material("cloak_trim", srgb(170, 120, 50), rough=0.6, noise=0.2, scale=90)
    width, depth, layers, gap = 0.29, 0.17, 5, 0.021

    def path():
        """The cloth's cross-section (y, z), y to the back, from the bundle's bottom to its top."""
        pts = []
        for k in range(layers):
            front = k % 2 == 1  # the odd layers end at the front fold
            ys = [(-depth / 2 + depth * i / 10) for i in range(11)]
            for y in reversed(ys) if front else ys:
                pts.append((y, k * gap))
            if k < layers - 1:
                side = -1 if front else 1
                for i in range(1, 6):
                    a = math.pi * i / 6
                    pts.append((side * (depth / 2 + 0.013 * math.sin(a)), k * gap + gap * (1 - math.cos(a)) / 2))
        return pts

    def sheet(name, pts, mat, half, thick, lift=0.0):
        bm = bmesh.new()
        nx = 28
        rows = []
        for y, z in pts:
            row = []
            for i in range(nx + 1):
                s = -1 + 2 * i / nx
                # each layer a little shorter or longer; the top sinks to the sides, with soft folds in it
                x = s * half * (1 + 0.025 * math.sin(140 * z + 1.0))
                sag = (z / (gap * layers)) * (-0.014 * s ** 4 + 0.004 * math.sin(5 * s + 12 * y) + 0.003 * math.sin(11 * s - 20 * y))
                row.append(bm.verts.new((x, y + 0.004 * math.sin(4 * s + 90 * z), z + sag + lift)))
            rows.append(row)
        for r0, r1 in zip(rows, rows[1:]):
            for i in range(nx):
                bm.faces.new((r0[i], r0[i + 1], r1[i + 1], r1[i]))
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        me = bpy.data.meshes.new(name)
        bm.to_mesh(me)
        bm.free()
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        me.materials.append(mat)
        for poly in me.polygons:
            poly.use_smooth = True
        thicken(ob, thick)
        sub = ob.modifiers.new("sub", "SUBSURF")
        sub.levels = sub.render_levels = 1
        return ob

    top = (layers - 1) * gap
    strip = [(-0.045 + 0.02 * i / 4, top) for i in range(5)]
    objs = [sheet("cloak_folded", path(), wool, width / 2, 0.014),
            sheet("cloak_folded_trim", strip, trim, width / 2 + 0.002, 0.006, lift=0.017)]
    place = Matrix.Translation(V((0, 0, 1.2))) @ Matrix.Rotation(math.radians(6), 4, "Z") @ Matrix.Rotation(math.radians(32), 4, "X")
    for ob in objs:
        ob.data.transform(place)
    return objs


def import_item(model):
    """An item's game model (media/models/items/<model>.md3) with its texture, frame 0."""
    import md3_import
    ob = md3_import.import_md3(media_paths.find(os.path.join(REPO, "media", "models", "items"), model + ".md3"))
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
    c = front_of(1.31, 0.052)
    fit_object(ob, 0.09, c)
    p = Parts()
    neck = ring(1.5)
    mid = front_of(1.42, 0.045)
    for s in (-1, 1):
        p.limb((s * 0.07, neck[3], 1.5), (s * 0.06, mid.y, 1.42), 0.004, 0.004, seg=6)
        p.limb((s * 0.06, mid.y, 1.42), c + V((0, 0, 0.04)), 0.004, 0.004, seg=6)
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
# cells): its model (media/models/items/<model>.md3), its length on the doll (metres; shorter than
# real so it keeps MM's cells: a sword 1 x 4, the staff 1 x 8; the spear the grid's full 9 rows) and its grip's height above its lowest point (a fraction
# of that length), where the fist holds it.
WEAPONS = {
    "dagger": ("dagger", 0.38, 0.14), "hunting_knife": ("hunting_knife", 0.36, 0.15), "club": ("club", 0.58, 0.14),
    "mace": ("iron_mace", 0.58, 0.14), "spear": ("spear", 1.8, 0.45), "leitis_spear": ("leitis_spear", 1.8, 0.45), "sword": ("sword", 0.78, 0.09),
    # The swords (plan sword-types); a two-handed one held close under its guard.
    "wooden_sword": ("wooden_sword", 0.72, 0.11), "rusty_sword": ("rusty_sword", 0.71, 0.12), "iron_sword": ("iron_sword", 0.74, 0.11),
    "steel_sword": ("steel_sword", 0.765, 0.11), "curonian_sword": ("curonian_sword", 0.72, 0.12), "knights_sword": ("knights_sword", 0.79, 0.12),
    "damask_sword": ("damask_sword", 0.765, 0.11), "dukes_sword": ("dukes_sword", 0.79, 0.12),
    "wooden_greatsword": ("wooden_greatsword", 1.13, 0.19), "rusty_greatsword": ("rusty_greatsword", 1.05, 0.19),
    "iron_greatsword": ("iron_greatsword", 1.15, 0.18), "steel_greatsword": ("steel_greatsword", 1.18, 0.19),
    "order_greatsword": ("order_greatsword", 1.18, 0.19), "flame_sword": ("flame_sword", 1.18, 0.19),
    "headsman_sword": ("headsman_sword", 1.1, 0.18), "giants_sword": ("giants_sword", 1.2, 0.22),
    # The maces (plan mace-types).
    "crude_mace": ("mace", 0.58, 0.14), "war_hammer": ("war_hammer", 0.58, 0.14), "flail": ("flail", 0.58, 0.16),
    "morning_star": ("morning_star", 0.58, 0.14), "buzdygan": ("buzdygan", 0.58, 0.14), "knights_mace": ("knights_mace", 0.58, 0.13),
    "bulava": ("bulava", 0.58, 0.14),
    # The daggers (plan dagger-types).
    "kitchen_knife": ("kitchen_knife", 0.34, 0.16), "long_knife": ("long_knife", 0.52, 0.14), "misericord": ("misericord", 0.38, 0.17),
    "rondel_dagger": ("rondel_dagger", 0.38, 0.15), "damask_dagger": ("damask_dagger", 0.38, 0.15),
    # The axes (plan axe-types): the length is the model's height; a two-handed one held near its middle.
    "rusty_axe": ("rusty_axe", 0.506, 0.17), "carpenters_axe": ("carpenters_axe", 0.476, 0.18), "axe": ("axe", 0.50, 0.18),
    "iron_axe": ("iron_axe", 0.54, 0.17), "steel_axe": ("steel_axe", 0.55, 0.2), "semigallian_axe": ("semigallian_axe", 0.55, 0.17),
    "riders_axe": ("riders_axe", 0.552, 0.2), "boyars_axe": ("boyars_axe", 0.581, 0.17), "voivodes_axe": ("voivodes_axe", 0.56, 0.17),
    "felling_axe": ("felling_axe", 1.15, 0.35), "long_axe": ("long_axe", 1.77, 0.45), "bardiche": ("bardiche", 1.76, 0.45),
    "halberd": ("halberd", 1.79, 0.45), "poleaxe": ("poleaxe", 1.68, 0.44), "order_halberd": ("order_halberd", 1.79, 0.45),
    "princes_poleaxe": ("princes_poleaxe", 1.68, 0.44), "oak_feller": ("oak_feller", 1.34, 0.36),
    # The staves (plan staff-types).
    "hazel_branch": ("hazel_branch", 1.5, 0.6), "staff": ("staff", 1.5, 0.6), "pilgrims_staff": ("pilgrims_staff", 1.5, 0.6),
    "ironbound_staff": ("ironbound_staff", 1.5, 0.6), "krivule": ("krivule", 1.5, 0.6), "amber_staff": ("amber_staff", 1.5, 0.6),
    # The spears (plan spear-types).
    "flint_spear": ("flint_spear", 1.8, 0.45), "pitchfork": ("pitchfork", 1.8, 0.45), "boar_spear": ("boar_spear", 1.8, 0.45),
    "fishing_trident": ("fishing_trident", 1.8, 0.45), "steel_spear": ("steel_spear", 1.8, 0.45),
    "knights_lance": ("knights_lance", 1.8, 0.45), "war_fork": ("war_fork", 1.8, 0.45), "winged_spear": ("winged_spear", 1.8, 0.45),
}
# A ranged weapon slung upright on the back: its model, its length and its centre (in the unturned stance).
RANGED = {
    "bow": ("bow", 1.0, V((0.13, 0.14, 1.2))), "composite_bow": ("composite_bow", 0.95, V((0.13, 0.14, 1.2))),
    "crossbow": ("crossbow", 0.76, V((0.1, 0.02, 1.2))), "steel_crossbow": ("steel_crossbow", 0.76, V((0.1, 0.02, 1.2))),
}


def weapon_objects(model, length, item):
    """The weapon upright, its lowest point at the origin, `length` tall: one joined parent object. A model's grip stands on
    its own Z axis (items.py), wherever its head reaches out to (an axe's bit, a flail's ball): x stays, y is centred."""
    ob = import_item(model)
    bpy.context.view_layer.update()
    pts = [V(c) for c in ob.bound_box]
    lo = V((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = V((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    k = length / (hi.z - lo.z)
    ob.data.transform(Matrix.Diagonal(V((k, k, k))).to_4x4() @ Matrix.Translation(-V((0, (lo.y + hi.y) / 2, lo.z))))
    return [ob]


# The right fist's hole (J["r_fist"]) as `init_bodies` measures it, so that weapons alone render without the bodies, whose
# making takes about 13 s; `main` compares the two whenever it has made them.
R_FIST = V((-0.22155, -0.29888, 1.02004))


def held(item):
    model, length, grip = WEAPONS[item]
    objs = weapon_objects(model, length, item)
    m = Matrix.Translation(posed_point(R_FIST) + V((0.0, -0.005, 0.0))) @ Matrix.Translation(V((0, 0, -grip * length)))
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
# Worn pieces are built in the unturned stance and turned with the figure (`pose`). Weapons: `weapon_layers`.
ITEM_LAYERS = {
    "leather_armour": (lambda: pose(body_armour("leather_armour")), True),
    "fur_armour": (lambda: pose(body_armour("fur_armour")), True),
    "plate_armour": (lambda: pose(body_armour("plate_armour")), True),
    "mail_hauberk": (lambda: pose(mail_hauberk()), True),
    "knights_plate": (lambda: pose(body_armour("knights_plate")), True),
    "iron_helm": (lambda: pose(helm()), True),
    "round_shield": (lambda: pose(shield()), False),
    "leitis_armour": (lambda: pose(leitis_armour()), True),
    "leitis_helm": (lambda: pose(leitis_helm()), True),
    "leitis_shield": (lambda: pose(leitis_shield()), False),
    "leather_boots": (lambda: pose(boots()), True),
    "leather_gloves": (lambda: pose(gloves()), True),
    "leather_belt": (lambda: pose(belt()), True),
    "wool_cloak": (lambda: pose(cloak()), False),
    "amulet": (lambda: pose(amulet()), False),
}
# The foldable items' grid pictures (plan foldable-items): <picture>_folded, not worn, so nothing of the doll with them.
FOLDED = {"wool_cloak_folded": folded_cloak}


# Gloves: their right fist too, `hand_<id>`, drawn over the figure's bare one that holds the weapon.
FISTS = {"leather_gloves": lambda: pose(gloves(fist=True))}


# ---------------------------------------------------------------- layers


def layer(path, shown, holdout=(), hidden=(), opaque=False):
    """Renders the objects `shown` (and `holdout` as holes): every other mesh stays in the scene for its shadows and
    light, unseen by the camera; `hidden` ones are left out altogether."""
    shown, holdout, hidden = set(shown), set(holdout), set(hidden)
    for o in bpy.context.scene.objects:
        if o.type != "MESH":
            continue
        o.hide_render = o in hidden or o.get("skip", False)
        o.visible_camera = o in shown or o in holdout
        o.is_holdout = o in holdout
    bpy.context.scene.render.film_transparent = not opaque
    bpy.context.scene.render.image_settings.color_mode = "RGB" if opaque else "RGBA"
    render(path)


def remove(objs):
    for o in objs:
        bpy.data.objects.remove(o)


def frame_border(objs, margin=0.03):
    """Renders only the part of the frame the objects cover (the picture keeps the frame's size, the rest is empty): a
    weapon in 1 s instead of 7. objs empty: the whole frame again."""
    from bpy_extras.object_utils import world_to_camera_view
    sc = bpy.context.scene
    sc.render.use_border = bool(objs)
    if not objs:
        return
    bpy.context.view_layer.update()
    pts = [world_to_camera_view(sc, sc.camera, o.matrix_world @ v.co) for o in objs for v in o.data.vertices]
    sc.render.border_min_x = max(0.0, min(p.x for p in pts) - margin)
    sc.render.border_max_x = min(1.0, max(p.x for p in pts) + margin)
    sc.render.border_min_y = max(0.0, min(p.y for p in pts) - margin)
    sc.render.border_max_y = min(1.0, max(p.y for p in pts) + margin)


def weapon_layers(out, names):
    """The weapons' pictures: the room's light, no body."""
    for item in names:
        objs = held(item) if item in WEAPONS else on_back(item)
        frame_border(objs)
        layer(out(item), objs)
        frame_border(())
        remove(objs)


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
    weapons = [n for n in (*WEAPONS, *RANGED) if wanted(n)]
    weapon_layers(out, weapons)
    if only and set(only) <= set(weapons):
        return
    init_bodies()
    if (J["r_fist"] - R_FIST).length > 0.001:
        raise SystemExit("paper_doll.py: the right fist moved: set R_FIST to %s and render the weapons again" % J["r_fist"])
    # the stand-in body (the envelope's skin): shadows and holdouts in the room and item layers; no hands nor the
    # forearms' ends, they would cut holes in the armour's sleeves (the grid picture)
    grey = material("stand_in", (0.5, 0.5, 0.5, 1))

    def stand_in_part(i, co):
        if W["body"][i] < 0.5 or W["handR"][i] > 0.2 or W["handL"][i] > 0.2:
            return False
        for side in "RL":
            if W["fore" + side][i] > 0.2 and forearm_t(i, co, side.lower()) > 0.8:
                return False
        return True
    stand_in = [doll_body.region(ENV, stand_in_part, 0, "stand_in")]
    stand_in[0].data.materials.append(grey)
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
        if item in FISTS:
            objs = FISTS[item]()
            layer(out("hand_" + item), objs)
            remove(objs)
    for item, build in FOLDED.items():
        if wanted(item):
            objs = build()
            rims = [bpy.data.objects[name] for name in ("rim", "rim2")]
            for o in rims:  # from behind they would burn out a lying thing's top
                o.hide_render = True
            layer(out(item), objs, hidden=room_objs + stand_in)
            for o in rims:
                o.hide_render = False
            remove(objs)
    for n, face in enumerate(faces()):
        if not wanted("figure_%d" % n) and not wanted("hand_%d" % n):
            continue
        objs, hand, _ = figure(face, n)
        if wanted("figure_%d" % n):
            layer(out("figure_%d" % n), objs, hidden=stand_in + [hand])
        if wanted("hand_%d" % n):
            layer(out("hand_%d" % n), [hand], hidden=stand_in)
        remove(objs + [hand])


if __name__ == "__main__":
    main()
