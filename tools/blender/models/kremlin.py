"""The wooden kremlin of a Slavic prince's town (plan slavic-kremlin; Belozersk, plan slavic-town): an earth rampart under
a roofed log wall, its towers and gate, the prince's terem and an onion-domed church. Static decor as village.py, whose
materials, building parts, bake and export it uses: real metres, origin on the ground, the front to -Y here (+z in the
game's frame).

    MCP:  p = ".../tools/blender/models/kremlin.py"; g = {"__file__": p, "__name__": "kremlin"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/kremlin.py -- [--export] [--bake] [--only kremlin_wall] [--review OUT_DIR]

How the pieces join (tools/map/sets/slavic_kremlin.tsv is a whole one):

* The stretches (kremlin_wall, STRETCH = 6.4 m) butt end to end: bank, logs, gallery and roof go on over the joint (the
  bank's bumps fade out towards its ends, every log is the same).
* A corner is a kremlin_tower on the point where the middle lines of two stretches end. Its mound is round, of the bank's
  own profile, so the banks run into it without a gap at any angle; the walls and roofs end inside the tower.
* The gate takes one stretch's length: its neighbours' ends stop in its log walls. Boulder footings hide the foot of the bank.
* All of them want level ground (the rampart reaches FOOT metres below it).

What each is, its boxes in decor.tsv (game frame):

* kremlin_wall: a turfed bank 7.4 m wide and 2.2 m high; on it a log crib wall 2.2 m thick (the cross walls' ends every 3.2 m), a
  roofed gallery on top, its breastwork jutting out over the front (oblam) with arrow slits. 7.9 m high. Boxes: the
  bank, the wall.
* kremlin_tower: an eight-sided log tower on its mound, a jutting top storey, a shingled tent roof (shatyor) to 14.6 m, a
  door and log steps down the mound at the back (the yard). Boxes: three crossed ones round the mound, the tower.
* kremlin_gate: a square gate tower, a way 3 m wide and 3.8 m high through it, an icon in a roofed case over it, a jutting
  top storey, a tent roof with a watch lantern, a cross 18 m up; the leaves stand open inwards. Boxes: the two piers, the
  leaves, the footings (none over the way).
* kremlin_terem: the prince's hall, honey-coloured: a two-storey log house 12 x 7 m under a board roof, a taller tower (the
  terem itself) at its front's left with a tent roof, a barrel gable (bochka) and a gallery on posts on the right,
  carved windows in both storeys; the door in the middle under a porch with a barrel roof, its floor two steps up (0.6 m).
  Boxes: the house (the door on its front), the tower, the porch floor, the step, the posts of porch and gallery.
* kremlin_church: a log church 14 m long: a low room at the front (the door in it, a porch a step up), a square nave under two crossed
  barrel roofs, a big onion dome on a drum and four small ones in the corners, an eight-sided apse with its own; aspen
  shingles, three-barred crosses, 18 m up. Boxes: the front room (the door), the nave, the apse, the porch floor, its posts.

Files: media/models/decor/buildings/<name>.md3, media/textures/decor/buildings/<name>.png (1024; the terem 2048).
"""

import importlib
import math
import os
import sys

import bpy
from mathutils import Vector as V
from mathutils import noise

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import village  # noqa: E402

importlib.reload(village)
from village import (barge, box, carved, carved_window, door, extrude, gable_roof, log, log_walls, octagon,  # noqa: E402
                     raised, rect_frame, ring_frame, sill_stones, slab, turn_z, wall_axes, wall_point)
from village import _face as add_face  # noqa: E402
from common import REPO, ellipsoid, transform, tube  # noqa: E402
from trees import colour_ramp, fresh, multiply, noise_ramp  # noqa: E402

UP = V((0, 0, 1))
STRETCH = 6.4  # a wall stretch's length, the gate's width
BANK_H = 2.2  # the rampart: its height, half its top, half its base
BANK_TOP, BANK_BASE = 1.5, 3.7
FOOT = 0.6  # it goes on that far under the ground, at the same slope
R, STEP = 0.16, 0.29  # a fortress log's radius, a course's height

village.COL.update({
    "larch": (0.25, 0.165, 0.10),
    "larch_dark": (0.09, 0.057, 0.035),
    "larch_pale": (0.38, 0.27, 0.175),
    "pine": (0.33, 0.235, 0.15),
    "pine_dark": (0.13, 0.085, 0.052),
    "pine_pale": (0.47, 0.36, 0.25),
    "aspen": (0.36, 0.36, 0.35),
    "aspen_pale": (0.50, 0.50, 0.48),
    "aspen_dark": (0.09, 0.09, 0.09),
    "turf_dark": (0.045, 0.085, 0.02),  # greener than the guild's roof: the meadow goes on up the bank
    "turf": (0.095, 0.185, 0.04),
    "turf_pale": (0.17, 0.28, 0.06),
})


# ---------------------------------------------------------------- materials


class Turned:
    """A texture coordinate node seen turned round Z by `deg`: for the grain of a diagonal wall's logs."""

    def __init__(self, nt, deg):
        mp = nt.nodes.new("ShaderNodeMapping")
        mp.inputs["Rotation"].default_value = (0, 0, math.radians(deg))
        nt.links.new(nt.nodes.new("ShaderNodeTexCoord").outputs["Object"], mp.inputs["Vector"])
        self.outputs = {"Object": mp.outputs["Vector"]}


def diagonal_wood(col, deg):
    """village.wood_material's look for logs that run at `deg` from x."""
    mat, nt = fresh("kremlin_%s_%d" % (col, deg))
    coord = Turned(nt, -deg)
    grain = noise_ramp(nt, coord, 2.5, 6.0, (0.4, 0.0), (0.62, 1.0), stretch=(0.8, 10.0, 10.0), rough=0.65)
    C = village.COL
    out = colour_ramp(nt, grain.outputs["Color"], [(0.0, C[col + "_dark"]), (0.45, C[col]), (1.0, C[col + "_pale"])])
    blotch = noise_ramp(nt, coord, 1.1, 3.0, (0.35, 0.78), (0.65, 1.12))
    out = multiply(nt, out, [blotch.outputs["Color"]])
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (grain.outputs["Color"], 0.01))
    common.detail(mat, "wood")
    return mat


def aspen_material():
    """Silver aspen shingles (lemekh) in rows along the "pattern" uv: tent roofs, barrels, domes."""
    mat, nt = fresh("kremlin_aspen")
    new, link = nt.nodes.new, nt.links.new
    uv = new("ShaderNodeUVMap")
    uv.uv_map = "pattern"
    brick = new("ShaderNodeTexBrick")
    brick.offset = 0.5
    for key, value in (("Scale", 1.0), ("Mortar Size", 0.016), ("Brick Width", 0.2), ("Row Height", 0.24), ("Bias", 0.0)):
        brick.inputs[key].default_value = value
    for key, col in (("Color1", "aspen"), ("Color2", "aspen_pale"), ("Mortar", "aspen_dark")):
        brick.inputs[key].default_value = (*village.COL[col], 1)
    link(uv.outputs["UV"], brick.inputs["Vector"])
    coord = new("ShaderNodeTexCoord")
    grain = noise_ramp(nt, coord, 3.0, 5.0, (0.35, 0.75), (0.65, 1.1), stretch=(6, 6, 2), rough=0.6)
    stain = noise_ramp(nt, coord, 0.5, 3.0, (0.35, 0.72), (0.7, 1.05))
    out = multiply(nt, brick.outputs["Color"], [grain.outputs["Color"], stain.outputs["Color"]])
    link(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    common.relief(nt, (common.joints(nt, brick, 0.025), 0.014), (grain.outputs["Color"], 0.006))
    C = village.COL
    common.detail(mat, "shingle", cell=(0.2, 0.24), joint=C["aspen_dark"], body=[(a + b) / 2 for a, b in zip(C["aspen"], C["aspen_pale"])])
    return mat


village_materials = village.materials


def materials():
    M = village_materials()
    for col in ("larch", "pine"):
        M.update({col + "_" + a: village.wood_material(a, col) for a in "xyz"})
        M.update({col + "_d%d" % deg: diagonal_wood(col, deg) for deg in (45, 135)})
    M["aspen"] = aspen_material()
    return M


def of_wood(M, col):
    """M with village.py's plain wood replaced by another: its parts then build in that."""
    return {**M, **{"wood_" + k: M[col + "_" + k] for k in ("x", "y", "z", "d45", "d135") if col + "_" + k in M}}


# ---------------------------------------------------------------- parts


def moved(b, v0, offset):
    """Moves every vertex added since v0."""
    b.verts[v0:] = [p + V(offset) for p in b.verts[v0:]]


def face_axes(k):
    """An eight-sided tower's face k (0: +x, then anticlockwise from above): (along it, outwards, its logs' material)."""
    a = math.radians(45 * k)
    return V((-math.sin(a), math.cos(a), 0)), V((math.cos(a), math.sin(a), 0)), ("y", "d135", "x", "d45")[k % 4]


def oct_walls(b, H, apothem, z0, h, holes=None, faces=range(8), r=R, step=STEP, ext=0.2):
    """Eight log walls, `apothem` from the middle to their logs' line; every other wall half a course up, the ends
    crossing. holes = {face: [(a0, a1, z0, z1)]}."""
    holes = holes or {}
    half = apothem * math.tan(math.radians(22.5)) + ext
    for k in faces:
        along, out, mat = face_axes(k)
        z = z0 + r + (step / 2 if k % 2 else 0.0)
        while z + r <= h + 0.1:
            cur = -half
            for a0, a1, hz0, hz1 in sorted(holes.get(k, ())) + [(half, half, -1e9, 1e9)]:
                if not (z + r * 0.5 > hz0 and z - r * 0.5 < hz1):
                    continue
                if a0 > cur + 0.05:
                    p = out * apothem + UP * z
                    b.add(log(p + along * cur, p + along * a0, r), H["wood_" + mat], "root", "log")
                cur = a1
            z += step


def slit(b, H, o, along, w=0.24, h=0.6, depth=0.44):
    """An arrow slit through a wall whose logs' line passes o (the slit's middle): a frame, dark inside."""
    along = V(along)
    out = along.cross(UP)
    b.add(slab(V(o) - out * 0.02, along * (w / 2), out * 0.04, UP * (h / 2)), H["pane"], "root", "pane")
    b.add(rect_frame(w, h, 0.09, o, along, UP, depth), H["wood_z"], "root", "frame")


def tent(b, M, rings, sides, at=(0, 0)):
    """A shingled tent roof (shatyor) through [(apothem, z)]."""
    c = math.cos(math.pi / sides)
    geo = octagon([(a / c, z) for a, z in rings], sides=sides)
    b.add(transform(geo, lambda p: p + V((at[0], at[1], 0))), M["aspen"], "root", "roof")


ONION = [(0.62, 0.0), (0.80, 0.10), (0.96, 0.26), (1.0, 0.42), (0.95, 0.60), (0.80, 0.80), (0.56, 1.02), (0.33, 1.24), (0.17, 1.46), (0.07, 1.72),
         (0.03, 2.0)]


def onion(b, M, x, y, z, r, drum, gold=False, cross_h=1.0):
    """An onion dome `r` wide (its radius) on a drum from z, `drum` high, a three-barred cross on top."""
    c = V((x, y, 0))
    n = 16 if r > 1 else 10
    b.add(transform(octagon([(r * 0.62, z), (r * 0.62, z + drum)], sides=n), lambda p: p + c), M["aspen"], "root", "drum")
    b.add(transform(octagon([(r * 0.74, z + drum - 0.1 * r), (r * 0.74, z + drum + 0.04 * r)], sides=n), lambda p: p + c), M["carved"], "root", "ring")
    b.add(transform(octagon([(r * k, z + drum + r * v) for k, v in ONION], sides=n), lambda p: p + c), M["gold" if gold else "aspen"], "root", "dome")
    top = z + drum + 2.0 * r
    b.add(ellipsoid(c + UP * top, (0.09 * r + 0.04,) * 3, n=8, rings=5), M["gold"], "root", "knob")
    orthodox_cross(b, M, c + UP * top, cross_h)


def orthodox_cross(b, M, base, h):
    """A three-barred cross h high, facing the front: a short bar on top, the long one, a slanted one at the foot."""
    c, t = V(base), 0.028 + 0.016 * h
    b.add(box(c + UP * (h / 2), (2 * t, 2 * t, h)), M["gold"], "root", "cross")
    for at, half, slant in ((0.88, 0.13, 0.0), (0.7, 0.29, 0.0), (0.34, 0.17, 0.09)):
        b.add(slab(c + UP * (h * at), V((half * h, 0, -slant * h)), (0, t * 0.9, 0), (0, 0, t)), M["gold"], "root", "cross")


# A barrel roof's (bochka's) right half, (across, up) for one 1 wide and 1 high: bulging over its foot, an ogee to a point.
BARREL = [(0.47, 0.0), (0.545, 0.10), (0.57, 0.22), (0.55, 0.36), (0.47, 0.50), (0.34, 0.63), (0.20, 0.74), (0.085, 0.86), (0.0, 1.0)]


def barrel_line(w, h, grow=0.0):
    right = [(u * w + grow * min(1.0, u * 4), v * h + (grow if v == 1.0 else 0.0)) for u, v in BARREL]
    return right + [(-u, v) for u, v in reversed(right[:-1])]


def barrel(b, M, w, h, length, z, place, mat="planks_x", gable="carved", sun=True):
    """A barrel roof over the origin, its ridge along y, w wide at the walls and h high, its foot at z; the gable at its
    front (-y) end boarded, with a carved rim and a red sun. place(geo) puts it where it goes."""
    line = barrel_line(w, h)
    n = len(line)
    verts = [V((u, y, z + v)) for y in (-length / 2, length / 2) for u, v in line]
    faces, fuv, d = [], [], 0.0
    for k in range(n - 1):
        (u0, v0), (u1, v1) = line[k], line[k + 1]
        seg = math.hypot(u1 - u0, v1 - v0)
        uvs = [(0, d), (0, d + seg), (length, d + seg), (length, d)]
        add_face(faces, fuv, verts, [k, k + 1, k + 1 + n, k + n], uvs, V((v1 - v0, 0, u0 - u1)))
        d += seg
    b.add(place((verts, faces, fuv)), M["aspen"], "root", "roof")
    b.add(place(extrude(line, (0, -length / 2 + 0.12, z), (1, 0, 0), UP, 0.06)), M[mat], "root", "gable")  # the back end is in a wall
    b.add(place(ring_frame(barrel_line(w, h, -0.13), barrel_line(w, h, 0.07), (0, -length / 2 - 0.03, z), (1, 0, 0), UP, 0.12)), M[gable],
          "root", "rim")
    if sun:
        s = 0.13 * w
        pts = [((s if k % 2 else s * 0.6) * math.cos(math.pi * k / 10), (s if k % 2 else s * 0.6) * math.sin(math.pi * k / 10)) for k in range(20)]
        b.add(place(extrude(pts, (0, -length / 2 + 0.06, z + h * 0.36), (1, 0, 0), UP, 0.07)), M["paint_red"], "root", "sun")


def eave_board(b, M, p0, p1, out, drop=0.2):
    """A carved board under an eave from p0 to p1, its lower edge in rounds."""
    p0, p1 = V(p0), V(p1)
    along = (p1 - p0).normalized()
    length = (p1 - p0).length
    n = round(length / 0.4)
    pts = [(length, drop * 0.7), (0.0, drop * 0.7)]
    for k in range(n):
        pts += [(length * (k + f) / n, -drop * d) for f, d in ((0.0, 0.0), (0.3, 1.0), (0.7, 1.0))]
    pts.append((length, 0.0))
    carved(b, pts, p0 + V(out) * 0.03, along, UP, 0.05, M["carved"])


def turned_post(b, H, x, y, z0, z1, r=0.11):
    """A carved post, a melon-shaped swelling in its middle."""
    h = z1 - z0
    keys = [(0, 1), (0.2, 1), (0.25, 0.62), (0.32, 1.2), (0.42, 1.35), (0.52, 0.65), (0.57, 1.1), (0.62, 0.65), (0.76, 1.1), (0.88, 0.95), (1, 0.95)]
    b.add(tube([((x, y, z0 + h * t), r * k, r * k) for t, k in keys], sub=1, n=8, ref=V((1, 0, 0))), H["wood_z"], "root", "post")


# ---------------------------------------------------------------- the rampart


def bank_height(d):
    """The rampart's height `d` metres from its middle line."""
    d = abs(d)
    return BANK_H if d <= BANK_TOP else BANK_H * (BANK_BASE - d) / (BANK_BASE - BANK_TOP)


BANK_RINGS = [BANK_TOP, 1.95, 2.4, 2.85, 3.3, BANK_BASE, BANK_BASE + FOOT * (BANK_BASE - BANK_TOP) / BANK_H]


def earth(b, M, columns):
    """A turf surface over a grid of points: columns[i][j]; seen from above."""
    n = len(columns[0])
    verts = [p for col in columns for p in col]
    faces, fuv = [], []
    for i in range(len(columns) - 1):
        for j in range(n - 1):
            f = [i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j]
            add_face(faces, fuv, verts, f, [(verts[k].x, verts[k].y) for k in f], UP)
    b.add((verts, faces, fuv), M["turf"], "root", "earth")


def build_wall(b, M):
    H = of_wood(M, "larch")
    half = STRETCH / 2
    ys = [-d for d in reversed(BANK_RINGS)] + BANK_RINGS
    columns = []
    for i in range(13):
        t = i / 12
        fade = math.sin(math.pi * t) ** 0.5 if 0 < t < 1 else 0.0  # flat at the ends: the next stretch goes on
        col = []
        for y in ys:
            p = V((-half + STRETCH * t, y, bank_height(y)))
            if BANK_TOP < abs(y) < BANK_BASE:
                p.z += 0.16 * fade * noise.noise(V((p.x * 0.7, y * 0.7, 4.2)))
            col.append(p)
        columns.append(col)
    earth(b, M, columns)
    # The crib wall: a log face outside and one inside, the cross walls' ends sticking out of both.
    top = BANK_H - 0.1
    for k in range(10):
        z = top + R + k * STEP
        for y in (-0.95, 0.95):
            b.add(log((-half, y, z), (half, y, z), R), H["wood_x"], "root", "log")
            for x in (-half / 2, half / 2):
                s = 1 if y > 0 else -1
                zc = z + STEP / 2
                if k < 9:
                    b.add(log((x, y - s * 0.1, zc), (x, y + s * 0.38, zc), R * 0.95, n=7), H["wood_y"], "root", "stub")
    # The gallery: its floor on beams, the breastwork over the front with its slits, posts, the board roof.
    zf = top + 10 * STEP + 0.1
    yo, yi = -1.4, 1.1
    for x in (-half * 0.5, 0.0, half * 0.5):
        b.add(log((x, yo - 0.4, zf - 0.12), (x, yi + 0.25, zf - 0.12), 0.13), H["wood_y"], "root", "beam")
    b.add(box((0, (yo + yi) / 2 - 0.05, zf), (STRETCH, yi - yo + 0.3, 0.1)), M["planks_x"], "root", "floor")
    slits = [(-half * 0.5 - 0.13, -half * 0.5 + 0.13), (half * 0.5 - 0.13, half * 0.5 + 0.13)]
    for k in range(4):
        z = zf + 0.05 + R + k * STEP
        cur = -half
        for a0, a1 in (slits if k in (1, 2) else []) + [(half, half)]:
            b.add(log((cur, yo, z), (a0, yo, z), R), H["wood_x"], "root", "log")
            cur = a1
    for a0, a1 in slits:
        slit(b, H, ((a0 + a1) / 2, yo, zf + 0.05 + R + 1.5 * STEP), (1, 0, 0), a1 - a0, 2 * STEP - 0.04, 0.4)
    ze = zf + 1.75
    for x in (-half * 0.5, half * 0.5):
        b.add(box((x, yi, (zf + ze) / 2), (0.18, 0.18, ze - zf)), H["wood_z"], "root", "post")
        b.add(box((x, yo, ze - 0.25), (0.18, 0.18, 0.6)), H["wood_z"], "root", "post")
        b.add(log((x, yo, ze - 0.04), (x, yi, ze - 0.04), 0.09), H["wood_y"], "root", "beam")
    for y in (yo, yi):
        b.add(box((0, y, ze), (STRETCH, 0.2, 0.18)), H["wood_x"], "root", "plate")
    for z in (0.5, 1.0):
        b.add(box((0, yi, zf + z), (STRETCH, 0.08, 0.1)), H["wood_x"], "root", "rail")
    mid, hd, pitch = (yo + yi) / 2, (yi - yo) / 2, math.radians(36)
    cp, sp = math.cos(pitch), math.sin(pitch)
    z_r = ze + 0.09 + hd * math.tan(pitch)
    ls = (hd + 0.5) / cp
    for s in (-1, 1):
        d, n = V((0, s * cp, -sp)), V((0, s * sp, cp))
        b.add(slab(V((0, mid, z_r)) + d * (ls / 2 - 0.02) + n * 0.04, (half, 0, 0), d * (ls / 2 + 0.02), n * 0.04), M["roof_board"], "root", "roof")
    b.add(log((-half, mid, z_r + 0.1), (half, mid, z_r + 0.1), 0.1), H["wood_x"], "root", "ridge")


def build_tower(b, M):
    H = of_wood(M, "larch")
    n = 24
    columns = []
    for i in range(n + 1):
        a = 2 * math.pi * i / n
        k = i % n
        col = []
        for d in [0.6] + BANK_RINGS:
            z = bank_height(d)
            # Under the banks that run into it, never over them.
            lift = -0.10 * abs(noise.noise(V((math.cos(2 * math.pi * k / n) * d * 0.8, math.sin(2 * math.pi * k / n) * d * 0.8, 9.1))))
            col.append(V((d * math.cos(a), d * math.sin(a), z + (lift if BANK_TOP < d < BANK_BASE else 0.0))))
        columns.append(col)
    earth(b, M, columns)
    A, h = 2.4, 8.1
    door_z = 1.5
    holes = {k: [(-0.13, 0.13, 6.35, 6.95)] for k in range(8)}
    for k in (5, 6, 7):
        holes[k].append((-0.13, 0.13, 3.7, 4.3))
    holes[2].append((-0.48, 0.48, 0.0, door_z + 1.85))
    oct_walls(b, H, A, 0.9, h, holes)
    for k, cuts in holes.items():
        along, out, _ = face_axes(k)
        for a0, a1, z0, z1 in cuts:
            if z0 > 0:
                slit(b, H, out * A + UP * ((z0 + z1) / 2), along)
    # The door to the yard (+y) and the log steps down the mound.
    b.add(box((0, A, door_z + 0.9), (0.9, 0.08, 1.8)), M["planks_x"], "root", "door")
    b.add(rect_frame(0.88, 1.82, 0.12, (0, A, door_z + 0.9), (-1, 0, 0), UP, 0.44), H["wood_z"], "root", "frame")
    b.add(box((0, A, door_z - 0.35), (1.0, 0.3, 0.7)), H["wood_x"], "root", "sill")
    for k in range(5):
        y = 2.66 + k * 0.27
        b.add(log((-0.6, y, bank_height(y) + 0.06), (0.6, y, bank_height(y) + 0.06), 0.12), H["wood_x"], "root", "step")
    # The jutting storey (oblam), its slits, the tent roof, a pole with a pennant.
    B, z0, z1 = 2.85, 7.75, 9.55
    c = math.cos(math.radians(22.5))
    b.add(octagon([((B + 0.12) / c, z0 - 0.1), ((B + 0.12) / c, z0 + 0.04)]), H["wood_x"], "root", "floor")
    oct_walls(b, H, B, z0, z1, {k: [(-0.13, 0.13, z0 + 0.62, z0 + 1.2)] for k in range(8)})
    for k in range(8):
        along, out, _ = face_axes(k)
        slit(b, H, out * B + UP * (z0 + 0.91), along)
    tent(b, M, [(B + 0.72, z1 - 0.12), (B + 0.7, z1 + 0.0), (B - 0.3, z1 + 1.05), (0.12, 14.6)], 8)
    b.add(log((0, 0, 14.3), (0, 0, 15.7), 0.05, n=6), H["wood_z"], "root", "pole")
    b.add(extrude([(0.0, 0.0), (0.75, 0.1), (0.5, 0.22), (0.75, 0.34), (0.0, 0.44)], (0.04, 0, 15.15), (1, 0, 0), UP, 0.03), M["paint_red"],
          "root", "pennant")


def build_gate(b, M):
    H = of_wood(M, "larch")
    W, D = STRETCH - 0.1, 6.4  # its side walls' logs run just inside the neighbours' ends
    pw = 1.5
    inner = W / 2 - pw
    z_up, z_ob, z_top = 3.85, 8.1, 9.95
    for s in (-1, 1):
        v0 = len(b.verts)
        log_walls(b, H, pw, D, z_up, z0=0.1, seed=71 + s, r=R, ext=0.15)
        sill_stones(b, M, pw, D, 72 + s)
        moved(b, v0, (s * (W / 2 - pw / 2), 0, 0))
        for y in (-1, 1):  # the footings over the bank's foot
            village.stone(b, M, (s * 3.0, y * 3.7, 0.15), (0.5, 0.62, 0.6), 75 + s + 3 * y)
            village.stone(b, M, (s * 2.6, y * 3.75, 0.05), (0.36, 0.4, 0.36), 85 + s + 3 * y)
    for k in range(6):
        y = -D / 2 + 0.2 + k * (D - 0.4) / 5
        b.add(log((-W / 2 - 0.15, y, z_up - 0.02), (W / 2 + 0.15, y, z_up - 0.02), 0.16), H["wood_x"], "root", "beam")
    b.add(box((0, 0, z_up + 0.1), (W, D, 0.1)), M["planks_x"], "root", "ceiling")
    holes = {"front": [(s * 2.2 - 0.13, s * 2.2 + 0.13, 5.4, 6.0) for s in (-1, 1)], "back": [(a - 0.13, a + 0.13, 5.4, 6.0) for a in (-1.8, 1.8)]}
    log_walls(b, H, W, D, z_ob, z0=z_up + 0.12, holes=holes, seed=73, r=R, ext=0.15)
    for wall, cuts in holes.items():
        for a0, a1, z0, z1 in cuts:
            slit(b, H, wall_point(wall, W, D, (a0 + a1) / 2, 0, (z0 + z1) / 2), wall_axes(wall)[0])
    # The jutting storey, its slits, the tent roof, the watch lantern.
    X, Y = W + 0.9, D + 0.9
    b.add(box((0, 0, z_ob - 0.02), (X + 0.3, Y + 0.3, 0.16)), H["wood_x"], "root", "floor")
    for x in (-2.4, -0.8, 0.8, 2.4):
        b.add(log((x, -Y / 2 - 0.2, z_ob - 0.2), (x, Y / 2 + 0.2, z_ob - 0.2), 0.14), H["wood_y"], "root", "beam")
    cuts = [(a - 0.13, a + 0.13, z_ob + 0.65, z_ob + 1.25) for a in (-2.2, 0.0, 2.2)]
    log_walls(b, H, X, Y, z_top, z0=z_ob, holes={w: cuts for w in ("front", "back", "left", "right")}, seed=74, r=R, ext=0.2)
    for wall in ("front", "back", "left", "right"):
        for a0, a1, z0, z1 in cuts:
            slit(b, H, wall_point(wall, X, Y, (a0 + a1) / 2, 0, (z0 + z1) / 2), wall_axes(wall)[0])
    e = Y / 2
    tent(b, M, [(e + 0.72, z_top - 0.12), (e + 0.7, z_top), (e - 0.5, z_top + 1.2), (0.95, 14.6)], 4)
    b.add(octagon([(1.2, 14.4), (1.2, 14.75)]), H["wood_x"], "root", "floor")
    for k in range(8):
        a = math.radians(22.5 + 45 * k)
        b.add(log((0.98 * math.cos(a), 0.98 * math.sin(a), 14.7), (0.98 * math.cos(a), 0.98 * math.sin(a), 15.9), 0.07, n=6), H["wood_z"], "root", "post")
    b.add(octagon([(0.95, 14.75), (0.95, 15.1)]), M["planks_z"], "root", "rail")
    tent(b, M, [(1.3, 15.78), (1.28, 15.88), (0.05, 17.4)], 8)
    orthodox_cross(b, M, (0, 0, 17.3), 1.1)
    # The icon over the way: a saint on gold in a carved case under a small roof.
    o = V((0, -D / 2 - 0.2, 5.35))
    X1 = V((1, 0, 0))
    b.add(slab(o, X1 * 0.55, (0, -0.05, 0), UP * 0.75), M["gold"], "root", "icon")
    b.add(rect_frame(1.1, 1.5, 0.15, o, X1, UP, 0.3), M["carved"], "root", "icon")
    robe = [(-0.36, -0.7), (0.36, -0.7), (0.3, 0.0), (0.16, 0.16), (-0.16, 0.16), (-0.3, 0.0)]
    b.add(extrude(robe, o + V((0, -0.06, 0)), X1, UP, 0.04), M["paint_red"], "root", "icon")
    disc = lambda r: [(r * math.cos(math.pi * k / 8), r * math.sin(math.pi * k / 8)) for k in range(16)]  # noqa: E731
    b.add(extrude(disc(0.28), o + V((0, -0.06, 0.34)), X1, UP, 0.03), M["carved"], "root", "icon")
    b.add(extrude(disc(0.15), o + V((0, -0.08, 0.32)), X1, UP, 0.04), M["honey_z"], "root", "icon")
    for s in (-1, 1):
        b.add(slab(o + V((s * 0.42, -0.12, 1.08)), V((0.5, 0, -s * 0.3)), (0, 0.4, 0), V((s * 0.3, 0, 0.5)).normalized() * 0.035),
              M["planks_x"], "root", "case")
    # The leaves, open inwards against the piers, iron-strapped.
    lw, lh = inner - R - 0.05, 3.4
    y = -D / 2 + 0.35 + lw / 2
    for s in (-1, 1):
        x = s * (inner - R - 0.06)
        b.add(box((x, y, lh / 2 + 0.05), (0.09, lw, lh)), M["planks_y"], "root", "leaf")
        for z in (0.5, 1.7, 2.9):
            b.add(box((x - s * 0.055, y, z), (0.03, lw - 0.06, 0.1)), M["iron"], "root", "iron")


# ---------------------------------------------------------------- the terem


def porch_steps(b, M, y0, pw, pd, floor):
    """A porch floor from the wall at y0, a lower step before it when it is two steps up (deeper
    than the party's radius, 0.4 m, or it would not stand on it)."""
    y1 = y0 - pd
    b.add(box((0, (y0 + y1) / 2 + 0.05, floor / 2 - 0.1), (pw, pd + 0.1, floor + 0.2)), M["planks_y"], "root", "deck")
    if floor > 0.4:
        b.add(box((0, y1 - 0.3, 0.05), (pw - 0.7, 0.6, 0.5)), M["planks_y"], "root", "step")
    return y1


def build_terem(b, M):
    H = of_wood(M, "honey")
    RM = {**H, "shingle_x": M["roof_board"]}
    W, D, h, floor = 12.0, 7.0, 6.1, 0.6  # h: a whole course under the eaves, the gables' logs under the roof
    pitch = math.radians(46)
    ww, wh = 0.72, 1.05
    low, high = 1.35, 4.2
    wins = [("front", x, high) for x in (-1.85, 0.0, 2.35, 3.7, 5.05)] + [("front", x, low) for x in (-1.85, 2.6, 4.8)] + \
        [("back", x, z) for z in (low, high) for x in (-4.2, -1.4, 1.4, 4.2)] + \
        [(w, a, z) for w in ("left", "right") for z in (low, high) for a in (-1.5, 1.5)]
    holes = {"front": [(-0.62, 0.62, floor, floor + 1.95)]}
    for wall, a, z in wins:
        holes.setdefault(wall, []).append((a - ww / 2 - 0.06, a + ww / 2 + 0.06, z, z + wh))
    top = log_walls(b, H, W, D, h, z0=0.12, holes=holes, gable=(pitch, h), seed=81, r=0.15)
    sill_stones(b, M, W, D, 82)
    door(b, {**H, "planks_x": M["tarred_planks_x"]}, "front", W, D, -0.56, 0.56, floor, floor + 1.95, leaves=2)
    b.add(rect_frame(1.08, 1.92, 0.18, wall_point("front", W, D, 0, 0, floor + 0.98), (1, 0, 0), UP, 0.46), M["carved"], "root", "frame")
    for wall, a, z in wins:
        carved_window(b, M, wall, W, D, a, z, ww, wh, shutters=wall != "front" or z == low)
    # The belt between the storeys; the board roof, its carved gables and eaves.
    for y, out in ((-D / 2 - 0.17, -1), (D / 2 + 0.17, 1)):
        eave_board(b, M, (-W / 2, y, 3.25), (W / 2, y, 3.25), (0, out, 0), 0.16)
    half, length = D / 2 + 0.15, W + 1.5
    ridge = gable_roof(b, RM, length, half, top, pitch, "shingle", 0.6, 0.6, heads=False)
    z_r = top + half * math.tan(pitch)
    for y, out in ((-half - 0.6, -1), (half + 0.6, 1)):
        eave_board(b, M, (-length / 2, y, top - 0.6 * math.tan(pitch)), (length / 2, y, top - 0.6 * math.tan(pitch)), (0, out, 0), 0.18)
    quarter = lambda g: turn_z(g, 90)  # noqa: E731
    for e in (-1, 1):
        for s in (-1, 1):
            v0 = len(b.verts)
            barge(b, M["carved"], s, e * (length / 2 + 0.03), z_r, pitch, (half + 0.6) / math.cos(pitch), 0.15, -0.13, tooth=0.14, step=0.3)
            b.verts[v0:] = quarter((b.verts[v0:], [], []))[0]
        b.add(ellipsoid((e * (length / 2 + 0.12), 0, ridge - 0.08), (0.16, 0.16, 0.16), n=8, rings=5), M["gold"], "root", "knob")

    # The terem: a tower over the left of the front, a storey higher, a tent roof with a gilded vane.
    T, tx, ty, th = 4.6, -5.2, -2.4, 9.6  # out past the house, so its gable ends in the tower
    v0 = len(b.verts)
    twins = [("front", a, z) for z in (low, high) for a in (-1.05, 1.05)] + [("front", a, 7.35) for a in (-1.05, 1.05)] + \
        [(w, 0.0, 7.35) for w in ("left", "right", "back")] + [("left", 0.4, high), ("left", 0.4, low)]
    th_holes = {}
    for wall, a, z in twins:
        th_holes.setdefault(wall, []).append((a - ww / 2 - 0.06, a + ww / 2 + 0.06, z, z + wh))
    log_walls(b, H, T, T, th, z0=0.12, holes=th_holes, seed=83, r=0.15)
    for wall, a, z in twins:
        carved_window(b, M, wall, T, T, a, z, ww, wh, shutters=False)
    for wall in ("front", "left", "right", "back"):
        along, out, _ = wall_axes(wall)
        for z in (3.25, 6.35) if wall in ("front", "left") else (6.35,):
            p = wall_point(wall, T, T, 0, 0.17, z)
            eave_board(b, M, p - along * (T / 2), p + along * (T / 2), out, 0.16)
        p = wall_point(wall, T, T, 0, 0.72, th - 0.08)
        eave_board(b, M, p - along * (T / 2 + 0.7), p + along * (T / 2 + 0.7), out, 0.18)
    tent(b, M, [(T / 2 + 0.8, th - 0.02), (T / 2 + 0.78, th + 0.1), (T / 2 - 0.35, th + 1.15), (0.1, 15.2)], 4)
    b.add(log((0, 0, 14.9), (0, 0, 16.3), 0.045, n=6), M["iron"], "root", "pole")
    b.add(ellipsoid((0, 0, 15.3), (0.17, 0.17, 0.17), n=8, rings=6), M["gold"], "root", "knob")
    b.add(extrude([(u * 0.8, v * 0.8) for u, v in village.RIDGE_HORSE], (0, 0, 16.05), (1, 0, 0), UP, 0.05), M["gold"], "root", "vane")
    moved(b, v0, (tx, ty, 0))

    # On the right a gallery along the upper storey, on posts, and a barrel gable over it.
    gx0, gx1, gy = 1.55, W / 2 + 0.1, -D / 2 - 1.45
    zg = 3.55
    b.add(box(((gx0 + gx1) / 2, (gy - D / 2) / 2, zg - 0.05), (gx1 - gx0 + 0.1, -D / 2 - gy + 0.1, 0.12)), M["planks_x"], "root", "floor")
    for x in (gx0 + 0.1, (gx0 + gx1) / 2, gx1 - 0.1):
        turned_post(b, H, x, gy + 0.12, 0.0, zg - 0.1, 0.13)
        turned_post(b, H, x, gy + 0.12, zg, h - 0.35, 0.09)
        b.add(log((x, gy, zg - 0.18), (x, -D / 2, zg - 0.18), 0.1), H["wood_y"], "root", "beam")
    b.add(box(((gx0 + gx1) / 2, gy + 0.12, h - 0.35), (gx1 - gx0 + 0.2, 0.2, 0.2)), H["wood_x"], "root", "beam")
    b.add(box(((gx0 + gx1) / 2, gy + 0.12, zg + 0.85), (gx1 - gx0, 0.12, 0.1)), H["wood_x"], "root", "rail")
    n = 14
    for k in range(n):
        x = gx0 + 0.25 + (gx1 - gx0 - 0.5) * k / (n - 1)
        b.add(box((x, gy + 0.12, zg + 0.42), (0.13, 0.05, 0.78)), M["carved"], "root", "rail")
    eave_board(b, M, (gx0 - 0.1, gy, zg - 0.18), (gx1 + 0.1, gy, zg - 0.18), (0, -1, 0), 0.18)
    bl = 4.6
    gm = (gx0 + gx1) / 2
    barrel(b, M, gx1 - gx0 + 0.2, 3.4, bl, h - 0.25, lambda g: turn_z(g, 0, (gm, gy - 0.15 + bl / 2, 0)), mat="tarred_planks_x")

    # The porch: two steps up, carved posts, a barrel roof.
    pw, pd = 2.4, 2.1
    y1 = porch_steps(b, M, -D / 2 - 0.15, pw, pd, floor)
    ph = 2.95
    for x in (-pw / 2 + 0.13, pw / 2 - 0.13):
        turned_post(b, H, x, y1 + 0.15, floor, ph, 0.12)
        b.add(log((x, -D / 2, ph), (x, y1 - 0.05, ph), 0.1), H["wood_y"], "root", "beam")
        b.add(box((x, y1 / 2 - D / 4, floor + 0.8), (0.08, pd - 0.1, 0.09)), H["wood_y"], "root", "rail")
        for k in range(5):
            b.add(box((x, -D / 2 - 0.4 - 0.32 * k, floor + 0.4), (0.05, 0.13, 0.75)), M["carved"], "root", "rail")
    b.add(log((-pw / 2 - 0.05, y1 + 0.15, ph), (pw / 2 + 0.05, y1 + 0.15, ph), 0.1), H["wood_x"], "root", "beam")
    bl = pd + 0.35
    barrel(b, M, pw + 0.1, 1.9, bl, ph + 0.08, lambda g: turn_z(g, 0, (0, -D / 2 - 0.1 - bl / 2, 0)), mat="paint_blue")


# ---------------------------------------------------------------- the church


def build_church(b, M):
    H = of_wood(M, "pine")
    floor = 0.3
    # The nave: a square log body, two crossed barrels on it, the domes.
    N, ny, nh = 7.0, 1.4, 6.0
    v0 = len(b.verts)
    wins = [(w, a, 3.2) for w in ("left", "right") for a in (-1.6, 1.6)]
    holes = {}
    for wall, a, z in wins:
        holes.setdefault(wall, []).append((a - 0.36, a + 0.36, z, z + 1.3))
    log_walls(b, H, N, N, nh, z0=0.12, holes=holes, seed=91, r=0.15)
    sill_stones(b, M, N, N, 92)
    for wall, a, z in wins:
        carved_window(b, M, wall, N, N, a, z, 0.6, 1.3, shutters=False)
    e = N / 2 + 0.75
    tent(b, M, [(e, nh - 0.32), (e - 0.02, nh - 0.2), (N / 2 - 0.2, nh + 0.42)], 4)  # a skirt roof round the barrels' feet
    for wall in ("front", "left", "right", "back"):
        along, out, _ = wall_axes(wall)
        p = wall_point(wall, N, N, 0, 0.7, nh - 0.38)
        eave_board(b, M, p - along * e, p + along * e, out, 0.18)
    bw, bh = 5.2, 3.7
    for deg in (0, 90, 180, 270):
        barrel(b, M, bw, bh, N / 2 + 0.35, nh + 0.2, lambda g, deg=deg: turn_z(turn_z(g, 0, (0, -N / 4 - 0.175, 0)), deg),
               mat="tarred_planks_x" if deg in (0, 180) else "tarred_planks_y")
    onion(b, M, 0, 0, nh + 2.6, 1.75, 2.7, cross_h=1.9)
    for x in (-1, 1):
        for y in (-1, 1):
            onion(b, M, x * 2.72, y * 2.72, nh + 0.1, 0.8, 1.9, cross_h=1.0)
    moved(b, v0, (0, ny, 0))
    # The apse behind, eight-sided, its own small dome.
    v0 = len(b.verts)
    ah = 3.9
    awin = {k: [(-0.36, 0.36, 1.7, 2.8)] for k in (1, 2, 3)}
    oct_walls(b, H, 2.3, 0.12, ah, awin, faces=(0, 1, 2, 3, 4), r=0.15, step=0.27)
    for k in awin:
        along, out, _ = face_axes(k)
        o = out * 2.3 + UP * 2.25
        b.add(slab(o, along * 0.3, out * 0.04, UP * 0.55), M["pane"], "root", "pane")
        b.add(rect_frame(0.6, 1.1, 0.12, o, along, UP, 0.42), M["carved"], "root", "frame")
        raised(b, o + out * 0.04, UP * 0.55, along * 0.03, out * 0.03, M["carved"], "bar")
        raised(b, o + out * 0.04, along * 0.3, UP * 0.03, out * 0.022, M["carved"], "bar")
    tent(b, M, [(2.85, ah - 0.12), (2.83, ah), (0.4, ah + 1.7)], 8)
    onion(b, M, 0, 0.35, ah + 0.9, 0.6, 1.0, cross_h=0.8)
    moved(b, v0, (0, ny + N / 2 + 0.6, 0))
    # The front room, its board roof turned to the front, the door.
    F, fd, fh = 5.4, 4.2, 3.13
    fy = ny - N / 2 - fd / 2
    pitch = math.radians(44)
    front, f0 = len(b.verts), len(b.faces)
    fw = [("front", -1.0, 1.35), ("back", 1.0, 1.35)]  # its sides, before it is turned a quarter
    holes = {"left": [(-0.62, 0.62, floor, floor + 2.05)]}
    for wall, a, z in fw:
        holes[wall] = [(a - 0.36, a + 0.36, z, z + 0.9)]
    top = log_walls(b, H, fd, F, fh, z0=0.12, holes=holes, gable=(pitch, fh), seed=93, r=0.15, walls=("front", "back", "left"))
    door(b, {**H, "planks_y": M["tarred_planks_y"]}, "left", fd, F, -0.56, 0.56, floor, floor + 2.05, leaves=2)
    b.add(rect_frame(1.08, 2.02, 0.18, wall_point("left", fd, F, 0, 0, floor + 1.03), wall_axes("left")[0], UP, 0.46), M["carved"], "root", "frame")
    for wall, a, z in fw:
        carved_window(b, M, wall, fd, F, a, z, 0.6, 0.9, shutters=False)
    village.turn_part(b, H, front, f0, 90)
    RM = {**H, "shingle_y": M["roof_board"]}
    half, length = F / 2 + 0.15, fd + 0.9
    gable_roof(b, RM, length, half, top, pitch, "shingle", 0.5, 0.5, heads=False, mat_axis="y", place=lambda g: turn_z(g, 90, (0, -0.45, 0)))
    z_r = top + half * math.tan(pitch)
    yf = -0.45 - length / 2 - 0.03
    for s in (-1, 1):
        barge(b, M["carved"], s, yf, z_r, pitch, (half + 0.5) / math.cos(pitch), 0.14, -0.13, tooth=0.12, step=0.28)
    orthodox_cross(b, M, (0, yf + 0.25, z_r + 0.2), 1.0)
    # The porch: a step up, two carved posts, a small barrel roof.
    pw, pd, ph = 2.3, 1.6, 2.85
    y0 = -fd / 2 - 0.15
    y1 = porch_steps(b, M, y0, pw, pd, floor)
    for x in (-pw / 2 + 0.13, pw / 2 - 0.13):
        turned_post(b, H, x, y1 + 0.15, floor, ph, 0.11)
        b.add(log((x, y0 + 0.1, ph), (x, y1 - 0.05, ph), 0.09), H["wood_y"], "root", "beam")
    b.add(log((-pw / 2 - 0.05, y1 + 0.15, ph), (pw / 2 + 0.05, y1 + 0.15, ph), 0.09), H["wood_x"], "root", "beam")
    bl = pd + 0.3
    barrel(b, M, pw + 0.1, 1.55, bl, ph + 0.07, lambda g: turn_z(g, 0, (0, y0 - bl / 2 + 0.05, 0)), mat="tarred_planks_x")
    moved(b, front, (0, fy, 0))


# ---------------------------------------------------------------- build and export

BUILDERS = {"kremlin_wall": build_wall, "kremlin_tower": build_tower, "kremlin_gate": build_gate, "kremlin_terem": build_terem,
            "kremlin_church": build_church}
# village.py's build, bake, export and review, on this script's models.
village.COLL = "kremlin_new"
village.BUILDERS, village.MODELS = BUILDERS, list(BUILDERS)
village.materials = materials
village.SPACING = 24.0
village.TEX_SIZE = {"kremlin_terem": 2048, "kremlin_church": 2048}  # many windows, boards, logs: at 1024 some get no texel (black)
village.BOOST = {name: {"bar": 1.6, "iron": 1.6, "cross": 1.5, "vane": 2.0, "post": 1.4} for name in BUILDERS}
village.SHARP = {}
build, export, review = village.build, village.export, village.review


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "decor")
    objs = build(bake=exporting or "--bake" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
