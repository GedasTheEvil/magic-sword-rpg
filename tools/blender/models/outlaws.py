"""The outlaws (plan bandits-thieves): two families of three men without a lord, and the devil worshippers (plan
saturn-signs); each family one skinned model. villager.py's MPFB body, dressed, baked and posed by nykstukai.py's `build`
(its KIND: one mesh with the gear of all three tiers, a tier's texture leaves the others' gear clear).

    CLI:  tools/render.sh -b --python tools/blender/models/outlaws.py -- --export [--family bandit|thief|worshipper] [--only TIER]
              [--samples N] [--size PX]   (--only: one texture; the UVs come out anew, so all three after a change of the mesh)
          OUTLAW=thief NYK=cutthroat tools/render.sh -b --python tools/blender/render_sheet.py --
              tools/blender/models/outlaws.py OUT "walk@180:0,4,8" "att@120:0,5,8,11"   (review; no bake; yaw 180 is the front)

bandit (media/models/monsters/people/bandit.glb): broad, upright, slow; the weapon over the shoulder.
  bandit    bandit.png: bare-headed, red-bearded, a pale sheepskin over a brown tunic, a spiked club.
  archer    bandit_archer.png: a moss-green hood and cowl, no beard, a bow, a quiver; an axe at the belt, in the hand in "att".
  captain   bandit_captain.png: a rusty kettle hat, iron scales, a wolf's fur and a torn red cloak, a sword, a shield whose sign is
            hacked away: a deserter.
thief (thief.glb): lean, bent low, quick; the blade held low.
  thief     thief.png: a dun hood, a patched grey tunic, a pouch, a knife.
  cutthroat thief_cutthroat.png: charcoal, a black hood and a cloth over the face, vials on a strap, a long green-wet knife.
  master    thief_master.png: a wide felt hat, a long blue cloak, a strap of knives, more of them in the left hand.

worshipper (worshipper.glb; plan saturn-signs): foreigners from the south and the east, lean, dark; their dark moon on the breast.
  worshipper worshipper.png: a black hood close round the face, a charcoal coat, a dark red sash and moon, a blade bent as the moon.
  archer     worshipper_archer.png: an ash-grey hood and cowl, a black jerkin with the moon, a bow, a black quiver, an axe at the belt.
  priest     worshipper_priest.png: a tall peaked hood, a long black cloak over a blood-red coat, Saturn on the breast, a rod with
             a black cube in iron claws. His spell is the archer's clip: the left hand thrust out, the right drawn back and let go.

Joints: villager.KEEP_BONES, villager.AXE_BONE (the archer's axe) and CAPE_BONE (a cape, one stiff sheet hung at the neck).

Clips (the game plays 12.5 frames a second): walk, run, idle, att, die and att_ranged (once): the bow drawn and loosed, or
nykstukai's fling of the left hand; both let go at villager.SHOT_LOOSE. BOW, FLING are for other people too: a KIND of one's own.
"""

import argparse
import math
import os
import random
import sys
from types import SimpleNamespace

import bpy
from mathutils import Matrix
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "blender"))
sys.path.insert(0, HERE)

import bog_dead as bd  # noqa: E402
import doll_body  # noqa: E402
import doll_hair  # noqa: E402
import nykstukai as ny  # noqa: E402
import paper_doll as pd  # noqa: E402
import villager as vg  # noqa: E402

REVIEW_VIEW = {"target": (0, 0, 0.95), "ortho": 2.4, "res": (440, 440)}
CAPE_BONE = "prop_cape"
CAPE_HANGS = 0.6  # the share of the back's bend a cape does not follow
HALO = 12  # texels: a beard alone in its strip thins out at the last mip level with less (nykstukai.lift_edges)
CELLS_V = 0.4375  # the gear's cells begin here in v, on the grid of 1/32 (nykstukai.CELLS)
SPOTS = ((0.0, 0.3125), (0.3125, 0.6875), (0.6875, 1.0))


def cells_of(tiers):
    """The tiers' cells and the UV rectangles inside them."""
    cells = dict(zip(tiers, SPOTS))
    rects = {t: (a + 0.005, CELLS_V + 0.005, b - a - 0.01, ny.CARDS_V - CELLS_V - 0.01) for t, (a, b) in cells.items()}
    return cells, dict(rects, body=(0.0, 0.0, 1.0, CELLS_V - 0.005))


# ---------------------------------------------------------------- the gear's parts


def girth(src, z):
    """Half width, half depth and middle y of the clothed trunk or the skirt at a height."""
    W = pd.W
    pts = [v.co for v in src.data.vertices if (W["tights"][v.index] > 0.5 or W["skirt"][v.index] > 0.5)
           and W["arms"][v.index] < 0.3 and abs(v.co.z - z) < 0.03]
    front, back = min(p.y for p in pts), max(p.y for p in pts)
    return max(abs(p.x) for p in pts), (back - front) / 2, (back + front) / 2


def cape(name, src, low, span, flare, mat, ragged=0.0, seed=1):
    """A sheet hung from the shoulders behind the body down to `low`; `span` degrees each way from the back, `flare` metres it
    stands off at its hem, `ragged` metres the hem is torn."""
    top = pd.J["neck"].z - 0.01
    chest = girth(src, top - 0.2)
    rng = random.Random(seed)
    rows, cols = 9, 16
    torn = [rng.uniform(0, ragged) for _ in range(cols + 1)]
    verts, faces = [], []
    for i in range(rows):
        t = i / (rows - 1)
        for j in range(cols + 1):
            a = math.radians(span * (0.85 + 0.15 * t)) * (2 * j / cols - 1)
            z = top - t * (top - low - torn[j])
            close = pd.smoothstep(0.0, 0.16, t)  # from the neck out over the shoulders
            fold = 0.035 * t * math.sin(9 * a + 1.3)
            rx = 0.1 + (chest[0] + 0.03) * close + flare * 0.6 * t + fold
            ry = 0.1 + (chest[1] - 0.02) * close + flare * t + fold
            verts.append(V((rx * math.sin(a), chest[2] + ry * math.cos(a), z + 0.02 * math.cos(a))))
    n = cols + 1
    for i in range(rows - 1):
        faces += [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for j in range(cols)]
    ob = ny.mesh_object(name, verts, faces, [mat])
    pd.thicken(ob, 0.012)
    return ob


def mantle(name, src, down, grow, mat, lumps=0.0):
    """The shoulders again, `down` metres from the neck, `grow` over the body: a cowl, a fur."""
    J, W = pd.J, pd.W
    ob = doll_body.region(src, lambda i, co: W["tights"][i] > 0.5 and co.z > J["neck"].z - down
                          and abs(co.x) < abs(J["l_sh"].x) + 0.09, 0, name, fill=False, smooth=3)
    for v in ob.data.vertices:
        v.co += v.normal * (grow + (lumps * bd.rough_at(v.co, 16.0, 3) if lumps else 0.0))
    ob.data.materials.append(mat)
    return ob


def hood(name, skull, eye, grow, mat, peak=0.05):
    """A hood over the head, open at the face, down to the cowl; `peak` metres its tip falls back."""
    neck = pd.J["neck"].z
    n, rows = 30, 8

    def brim(a):
        a = min(a, 2 * math.pi - a)
        return eye.z + 0.085 + (neck + 0.0 - eye.z - 0.085) * pd.smoothstep(0.55, 1.0, a)
    verts, faces = [], []
    for j in range(rows):
        t = j / (rows - 1) * 0.94
        for k in range(n):
            a = 2 * math.pi * k / n
            z0 = brim(a)
            z = z0 + (skull.top - z0) * math.sin(t * math.pi / 2)
            r = max(skull.out(a, z), skull.out(a, max(z, eye.z + 0.02)) * 0.98) + grow
            back = pd.smoothstep(1.2, 3.0, min(a, 2 * math.pi - a))
            r += peak * back * pd.smoothstep(eye.z - 0.1, skull.top, z)
            verts.append(V((math.sin(a) * r, skull.cy - math.cos(a) * r, z + 0.02 * t)))
    for j in range(rows - 1):
        for k in range(n):
            faces.append((j * n + k, j * n + (k + 1) % n, (j + 1) * n + (k + 1) % n, (j + 1) * n + k))
    faces.append(tuple(range((rows - 1) * n, rows * n)))
    ob = ny.mesh_object(name, verts, faces, [mat])
    pd.thicken(ob, 0.008)
    return ob


def wide_brim(name, skull, z, grow, width, fall, mat, n=24):
    """A hat's brim round the head at height z, `fall` metres lower at its edge."""
    verts, faces = [], []
    for w, drop in ((0.0, 0.0), (0.5, 0.35), (1.0, 1.0)):
        for k in range(n):
            a = 2 * math.pi * k / n
            r = skull.out(a, z) + grow + width * w
            verts.append(V((math.sin(a) * r, skull.cy - math.cos(a) * r, z - fall * drop)))
    for j in range(2):
        for k in range(n):
            faces.append((j * n + k, j * n + (k + 1) % n, (j + 1) * n + (k + 1) % n, (j + 1) * n + k))
    ob = ny.mesh_object(name, verts, faces, [mat])
    pd.thicken(ob, 0.008)
    return ob


def strap(name, src, waist, mat, width=0.03, grow=0.045):
    """A strap from the left shoulder to the right hip, round the trunk: it and its points on the chest."""
    J = pd.J
    surf = bd.Surface(src)
    a0, a1 = V((J["l_sh"].x * 0.62, 0, J["neck"].z - 0.01)), V((-J["l_sh"].x * 0.8, 0, waist + 0.05))
    mid, half = (a0 + a1) / 2, (a0 - a1) / 2
    ring, verts, faces, n = [], [], [], 24
    for k in range(n):
        b = 2 * math.pi * k / n
        at, normal = surf.bvh.find_nearest(mid + half * math.cos(b) * 1.02 + V((0, -0.24 * math.sin(b), 0)))[:2]
        ring.append(at + normal * grow)
    for k, q in enumerate(ring):
        along = (ring[(k + 1) % n] - ring[k - 1]).normalized()
        out = q - surf.bvh.find_nearest(q)[0]
        side = along.cross(out).normalized() * width
        verts += [q - side, q + side]
        m = 2 * ((k + 1) % n)
        faces.append((2 * k, 2 * k + 1, m + 1, m))
    ob = ny.mesh_object(name, verts, faces, [mat])
    pd.thicken(ob, 0.01)
    return ob, ring[2:n // 2 - 1]


def blade(name, line, mat, thick=0.005):
    """A flat blade: `line` of (z, back x, edge x), pointed at its end; X the way it strikes."""
    verts, faces = [], []
    for z, back, edge in line:
        verts += [V((back, thick, z)), V((edge, 0.0005, z)), V((edge, -0.0005, z)), V((back, -thick, z))]
    for k in range(len(line) - 1):
        for m in range(4):
            faces.append((k * 4 + m, k * 4 + (m + 1) % 4, k * 4 + 4 + (m + 1) % 4, k * 4 + 4 + m))
    faces += [(0, 1, 2, 3), tuple(range(len(verts) - 4, len(verts)))]
    ob = ny.mesh_object(name, verts, faces, [mat])
    for q in ob.data.polygons:
        q.use_smooth = False
    return ob


def knife(length, grip, iron, steel, name="knife", broad=0.036):
    p = pd.Parts()
    p.limb((0, 0, -0.06), (0, 0, 0.06), 0.016, 0.014, seg=6, ends=False)
    q = pd.Parts()
    q.box((0, 0, 0.065), (0.07, 0.024, 0.014))
    b = broad / 2
    return [p.obj(name + "_grip", grip), q.obj(name + "_guard", iron, smooth=False),
            blade(name + "_blade", ((0.07, -b, b), (0.07 + length * 0.6, -b, b * 1.15), (0.07 + length, -b * 0.9, -b * 0.6)), steel)]


def club(wood, iron):
    p = pd.Parts()
    p.limb((0, 0, -0.16), (0, 0, 0.3), 0.02, 0.034, seg=8, ends=False)
    p.limb((0, 0, 0.3), (0, 0, 0.66), 0.034, 0.066, seg=8, ends=False)
    p.ellipsoid((0, 0, 0.66), (0.066, 0.066, 0.04), seg=8)
    q = pd.Parts()
    for k in range(9):
        a, z = k * 2.4, 0.42 + 0.028 * k
        d = V((math.cos(a), math.sin(a), 0.1))
        q.limb(V((0, 0, z)) + d * 0.03, V((0, 0, z)) + d * 0.115, 0.012, 0.001, seg=4, ends=False)
    return [p.obj("club", wood), q.obj("club_spikes", iron, smooth=False)]


def sword(steel, brass, grip):
    p = pd.Parts()
    p.limb((0, 0, -0.07), (0, 0, 0.075), 0.015, 0.015, seg=6, ends=False)
    q = pd.Parts()
    q.box((0, 0, 0.08), (0.2, 0.028, 0.022))
    q.ellipsoid((0, 0, -0.085), (0.03, 0.018, 0.028), seg=8)
    verts, faces = [], []
    for z, w in ((0.085, 0.028), (0.7, 0.022), (0.84, 0.001)):
        verts += [V((w, 0, z)), V((0, 0.006, z)), V((-w, 0, z)), V((0, -0.006, z))]
    for k in range(2):
        faces += [(k * 4 + m, k * 4 + (m + 1) % 4, k * 4 + 4 + (m + 1) % 4, k * 4 + 4 + m) for m in range(4)]
    faces += [(0, 1, 2, 3), (8, 9, 10, 11)]
    b = ny.mesh_object("sword_blade", verts, faces, [steel])
    for f in b.data.polygons:
        f.use_smooth = False
    return [p.obj("sword_grip", grip), q.obj("sword_hilt", brass, smooth=False), b]


def bow(wood, cord):
    """A bow, its grip at the origin, the arrow's way along X."""
    p, n, half = pd.Parts(), 12, 0.68
    line = []
    for k in range(n + 1):
        t = 2 * k / n - 1
        line.append(V((0.02 - 0.2 * t * t + 0.05 * t ** 6, 0, half * t)))
    for k, (a, b) in enumerate(zip(line, line[1:])):
        r = [0.02 - 0.011 * abs(2 * q / n - 1) for q in (k, k + 1)]
        p.limb(a, b, r[0], r[1], seg=6, ends=False)
    q = pd.Parts()
    q.limb(line[0], line[-1], 0.005, 0.005, seg=3, ends=False)
    return [p.obj("bow", wood), q.obj("bow_string", cord)]


def quiver(src, leather, wood, feather):
    """On the back, from the left hip to the right shoulder, where the hand finds the arrows."""
    J = pd.J
    z = J["neck"].z - 0.24
    _, ry, cy = girth(src, z)
    a, b = V((0.12, cy + ry + 0.09, z - 0.26)), V((-0.13, cy + ry + 0.1, z + 0.2))
    way = (b - a).normalized()
    p = pd.Parts()
    p.limb(a, b, 0.05, 0.068, seg=9, ends=False)
    q, f = pd.Parts(), pd.Parts()
    side = way.cross(V((0, 1, 0))).normalized()
    for k in range(6):
        at = b + side * 0.03 * math.cos(k * 2.1) + V((0, 1, 0)) * 0.03 * math.sin(k * 2.1) + way * 0.02 * (k % 3)
        q.limb(at, at + way * 0.17, 0.006, 0.006, seg=4, ends=False)
        turn = V((0, 0, 1)).rotation_difference(way).to_matrix().to_4x4() @ Matrix.Rotation(k, 4, "Z")
        f.box(at + way * 0.13, (0.05, 0.004, 0.085), rot=turn)
        f.box(at + way * 0.13, (0.004, 0.05, 0.085), rot=turn)
    return [p.obj("quiver", leather), q.obj("arrows", wood), f.obj("fletching", feather, smooth=False)]


class Kit:
    """The gear of each tier and the bones it is rigid on, as nykstukai.build takes them."""

    def __init__(self, tiers):
        self.out, self.rigid = {t: [] for t in tiers}, {}

    def give(self, tier, obs, bone=None):
        for o in obs if isinstance(obs, list) else [obs]:
            self.out[tier].append(o)
            if bone:
                self.rigid[o] = bone

    def hold(self, poser, tier, s, obs, turn=None):
        """In the fist of hand `s`, as the rig is posed now."""
        for o in obs:
            o.data.transform(poser.grip(s) @ (turn or Matrix.Identity(4)))
        vg.to_rest(poser.rig, "wrist." + s, obs)
        self.give(tier, obs, "wrist." + s)


def brim_line(eye, front, back):
    return lambda a: eye.z + front + (back - front) * pd.smoothstep(0.5, 1.6, min(a, 2 * math.pi - a))


def metals():
    return SimpleNamespace(
        wood=ny.flat("haft_wood", ("#6b4a2c", "#3f2a18"), 30.0), dark_wood=ny.flat("dark_wood", ("#4a3220", "#2a1b10"), 30.0),
        iron=ny.flat("iron", ("#74767a", "#43454a", "#93959a"), 22.0), rust=ny.flat("rust", ("#6d655f", "#6a3f26", "#8a8580"), 13.0),
        steel=ny.flat("steel", ("#b9bdc1", "#8d9196"), 40.0), brass=ny.flat("brass", ("#a8843e", "#6e5222"), 40.0),
        leather=ny.flat("leather", ("#5d3f28", "#38241a", "#74523a"), 9.0), black=ny.flat("black_leather", ("#2b2624", "#181514"), 9.0),
        cord=ny.flat("cord", ("#cbbf9f", "#a0936f"), 40.0))


# ---------------------------------------------------------------- the bandits


def bandit_gear(src, skull, eye, waist, poser):
    J = pd.J
    kit, m = Kit(BANDITS), metals()
    # The bandit: a sheepskin, the wool out.
    wool = ny.flat("sheepskin", ("#cfc3a4", "#8f8262", "#e6dcc2"), 20.0, 150.0)
    W = pd.W
    vest = doll_body.region(src, lambda i, co: W["tights"][i] > 0.5 and W["arms"][i] < 0.6 and waist - 0.16 < co.z
                            and math.hypot(co.x - J["neck"].x, co.y - J["neck"].y) > 0.085, 0, "fur_vest", fill=False, smooth=2)
    for v in vest.data.vertices:
        v.co += v.normal * (0.062 + 0.022 * bd.rough_at(v.co, 18.0, 3) + 0.025 * max(0.0, 1 - abs(v.co.z - waist) / 0.09))
    vest.data.materials.append(wool)
    kit.give("bandit", vest)
    # The archer: a hood and its cowl, a quiver.
    green = ny.flat("hood_green", ("#6f8f42", "#4c6630", "#8aa860"), 8.0)
    kit.give("archer", hood("hood", skull, eye, 0.028, green, 0.07), "head")
    kit.give("archer", mantle("cowl", src, 0.2, 0.05, green))
    kit.give("archer", strap("quiver_strap", src, waist, m.leather, 0.024, 0.055)[0])
    kit.give("archer", quiver(src, m.leather, m.wood, ny.flat("feather", ("#ddd6c6", "#a39a86"), 30.0)), "spine02")
    # The captain: what is left of a man-at-arms.
    level = brim_line(eye, 0.09, 0.07)
    kit.give("captain", ny.cap("kettle", skull, level, 0.024, m.rust, crown=0.045, tip=(((0, 0, 0.02), 0.5), ((0, 0, 0.03), 0.1))),
             "head")
    kit.give("captain", wide_brim("kettle_brim", skull, eye.z + 0.085, 0.024, 0.085, 0.045, m.rust), "head")
    red = ny.flat("cloak_red", ("#8a231c", "#541310", "#a33a2e"), 7.0)
    kit.give("captain", cape("cloak", src, J["l_kn"].z - 0.06, 88, 0.16, red, ragged=0.16), CAPE_BONE)
    kit.give("captain", mantle("fur_mantle", src, 0.13, 0.055, ny.flat("wolf_fur", ("#6d6a66", "#3b3937", "#97938c"), 26.0, 160.0), 0.022))
    # In the hands.
    poser.put(swagger())
    kit.hold(poser, "bandit", "R", club(m.wood, m.iron))
    kit.hold(poser, "captain", "R", sword(m.steel, m.brass, m.black))
    kit.hold(poser, "archer", "L", bow(m.dark_wood, m.cord))
    fore = poser.rig.pose.bones["lowerarm02.L"]
    ahead = V((0.5, -1.0, 0.04)).normalized()
    middle = fore.head.lerp(fore.tail, 0.7) + V((0.02, 0, -0.03))
    reach = max((poser.rig.pose.bones["finger%d-2.L" % f].head - middle).dot(ahead) for f in range(1, 6))
    board = ny.shield(m.wood, (ny.flat("paint_bare", ("#6f5c40", "#44351f", "#84714f"), 7.0),
                               ny.flat("paint_red", ("#6a1c16", "#4a3222", "#7d2a22"), 7.0)), m.rust, r=0.36)
    turn = V((1, 0, 0)).rotation_difference(ahead).to_matrix().to_4x4()
    for o in board:
        o.data.transform(Matrix.Translation(middle + ahead * (reach + 0.05)) @ turn)
    vg.to_rest(poser.rig, "lowerarm02.L", board)
    kit.give("captain", board, "lowerarm02.L")
    # The archer's axe: at the belt, its bone moved into the hand to strike.
    axe = ny.axe(m.wood, m.iron, m.steel)
    wide, _, cy = girth(src, waist)
    belt = (Matrix.Translation(V((-wide - 0.075, cy, waist - 0.12))) @ Matrix.Rotation(math.radians(6), 4, "Y")
            @ Matrix.Rotation(math.radians(90), 4, "Z") @ Matrix.Translation(V((0, 0, -0.32))) @ Matrix.Scale(0.85, 4))
    rest = poser.rig.data.bones[vg.AXE_BONE].matrix_local
    wrist = poser.rig.pose.bones["wrist.R"].matrix
    poser.in_hand = wrist.inverted() @ poser.grip("R") @ Matrix.Scale(0.85, 4) @ belt.inverted() @ rest
    for o in axe:
        o.data.transform(belt)
    kit.give("archer", axe, vg.AXE_BONE)
    vg.reset(poser.rig)
    return kit.out, kit.rigid


class OutlawPoser(ny.Poser):
    """nykstukai's, with a cape that hangs from the neck, not stiff from a bent back, and the archer's axe: at the belt, or
    in the right hand where a pose says `axe`."""

    in_hand = None

    def __init__(self, rig):
        vg.add_axe_bone(rig)
        bpy.context.view_layer.objects.active = rig
        bpy.ops.object.mode_set(mode="EDIT")
        bones = rig.data.edit_bones
        b = bones.new(CAPE_BONE)
        b.head = V((0, bones["neck01"].head.y + 0.04, bones["neck01"].head.z))
        b.tail = b.head - V((0, 0, 0.3))
        b.parent = bones["spine02"]
        bpy.ops.object.mode_set(mode="OBJECT")
        super().__init__(rig)

    def put(self, p):
        super().put(p)
        b = self.rig.pose.bones
        way = (b[CAPE_BONE].tail - b[CAPE_BONE].head).normalized()
        back = math.atan2(way.y, -way.z) * p.get("hang", CAPE_HANGS)
        doll_body.turn(self.rig, CAPE_BONE, Matrix.Rotation(-back, 4, V((1, 0, 0))))
        if p.get("axe", 0.0) > 0.5:
            b[vg.AXE_BONE].matrix = b["wrist.R"].matrix @ self.in_hand
            doll_body._update()


SINK = -0.035


def swagger(w=0.0, breath=0.0):
    """Upright, wide, the weapon back over the right shoulder; `w` -1 to 1 the sway."""
    return dict(bd.pose_of(root=(0.025 * w, 0.0, SINK - 0.006 * abs(w)), lean=0.0, spine=1.0 + 1.5 * breath, bend=2.0 * w,
                           nod=-1.0 - breath, turn=9.0 * w, fl=(0.05, -0.05, 0), fr=(-0.05, 0.05, 0),
                           al=(0.42, -0.12, -1), bl=(-0.1, -1.0, 0.0 + 0.03 * breath),
                           ar=(-0.36, -0.1, -1), br=(-0.12, -0.8, 0.62 + 0.03 * breath)),
                wl=(0.08, -0.1, 1.0), wr=(-0.12, 0.75, 0.8), axe=0.0)


def bandit_walk(poser, t):
    p = ny.step(poser, t, poser.walk_gait, 0.0, 0.02, 0.6, swagger())
    swing = math.cos(2 * math.pi * (t - 0.2))
    p["al"], p["bl"] = (0.42, -0.12 - 0.12 * swing, -1), (-0.1, -1.0, 0.0 + 0.06 * swing)
    return p


def bandit_run(poser, t):
    p = ny.step(poser, t, poser.run_gait, 0.015, 0.055, 0.42, swagger())
    swing = math.cos(2 * math.pi * (t - 0.2))
    p.update(lean=9.0, spine=6.0, nod=-12.0, hang=0.2)
    p["al"], p["bl"] = (0.45, -0.1 - 0.35 * swing, -1), (-0.15, -1.0, 0.1 + 0.2 * swing)
    p["ar"], p["br"] = (-0.4, -0.1 + 0.25 * swing, -1), (-0.12, -0.9, 0.5 - 0.15 * swing)
    return p


def bandit_idle(poser, t):
    return swagger(math.sin(2 * math.pi * t), math.sin(4 * math.pi * t))


def bandit_att(poser, t):
    """nykstukai's blow from over the head, from a man's stance."""
    base = dict(swagger(), axe=1.0, fl=(0.05, -0.18, 0), fr=(-0.05, 0.14, 0), root=(0, 0, SINK - 0.05))
    up = dict(base, lean=-4.0, spine=-8.0, twist=-22.0, nod=2.0, root=(0, 0.05, SINK - 0.04),
              ar=(-0.5, -0.25, 1.0), br=(0.05, 0.35, 1.0), wr=(0.0, 1.0, 0.3), al=(0.45, -0.6, -0.8), bl=(-0.2, -1.0, 0.1))
    down = dict(base, lean=10.0, spine=14.0, twist=18.0, nod=-20.0, root=(0, -0.12, SINK - 0.09),
                ar=(-0.1, -1.0, 0.05), br=(0.12, -1.0, -0.15), wr=(0.08, -1.0, 0.45), al=(0.5, 0.15, -1), bl=(-0.05, -1.0, 0.0))
    return bd.blend([(0.0, base), (0.4, up), (0.46, up), (0.6, down), (0.72, down), (1.0, base)], t)


def draw_bow(base):
    """The bow raised in the left hand, the string drawn to the cheek, loosed at villager.SHOT_LOOSE: from `base` and back."""
    def shoot(poser, t):
        start = dict(base(), fl=(0.03, -0.2, 0), fr=(-0.06, 0.16, 0), root=(0, 0, SINK - 0.03))
        side = dict(start, twist=-62.0, yaw=-22.0, turn=72.0, nod=-2.0, spine=0.0, al=(1.0, -0.12, 0.02), bl=(1.0, -0.12, 0.05),
                    wl=(0.0, 0.0, 1.0))
        # In the chest's frame, turned side-on: the target lies to its left, +X.
        reach = dict(side, ar=(0.2, -1.0, -0.12), br=(0.95, -0.5, 0.12), wr=(0.0, 0.0, 1.0))
        drawn = dict(side, ar=(-1.0, -0.12, 0.05), br=(1.0, -0.32, 0.08), wr=(0.0, 0.0, 1.0))
        loosed = dict(drawn, br=(0.75, -0.3, 0.75))
        go = vg.SHOT_LOOSE
        return bd.blend([(0.0, start), (0.24, reach), (0.5, drawn), (go, drawn), (go + 0.06, loosed), (go + 0.14, loosed),
                         (1.0, start)], t)
    return shoot


def die(poser, t):
    """nykstukai's fall on the back; the cape with him."""
    return dict(ny.die(poser, t), hang=CAPE_HANGS * (1 - pd.smoothstep(0.15, 0.5, t)))


BANDITS = {
    "bandit": dict(texture="bandit", tunic=("#6b4a30", "#47301f", "#80603f"), trousers=("#554a3a", "#383025"),
                   boots=("#4a3524", "#2a1d13"), belt=("#33241a", "#1c130d"), beard="#8a4a26", soot=0.08),
    "archer": dict(texture="bandit_archer", tunic=("#a08e62", "#776844", "#b5a47a"), trousers=("#4a4030", "#30291e"),
                   boots=("#5a4028", "#352515"), belt=("#4a3220", "#2a1b10"), beard="#5a4632", soot=0.03,
                   chest=lambda: ny.flat("jerkin_brown", ("#5f4329", "#3d2a1a", "#745638"), 8.0),
                   bare=("elvs_scruffy_beard1", "cortu_short_messy_hair")),
    "captain": dict(texture="bandit_captain", tunic=("#3c3a3e", "#262528", "#4d4b50"), trousers=("#3a3630", "#24211d"),
                    boots=("#2e2620", "#191410"), belt=("#5a4128", "#33241a"), beard="#2b2522", soot=0.03,
                    chest=lambda: ny.scales_material("scales"), bare=("cortu_short_messy_hair",)),
}
BANDIT_FACE = dict(skin="#c98f6a", hair="#8a4a26", eye="#5a5a4a", hair_style="none", brow=1.35, age=0.5)
BANDIT_MACROS = dict(gender=1.0, age=0.56, muscle=0.82, weight=0.66, lines=0.4, targets={
    "nose/nose-volume-incr": 0.5, "nose/nose-scale-horiz-incr": 0.5, "head/head-square": 0.5,
    "arms/measure-upperarm-circ-incr": 0.5, "hands/l-hand-scale-incr": 0.4, "hands/r-hand-scale-incr": 0.4})


# ---------------------------------------------------------------- the thieves


def thief_gear(src, skull, eye, waist, poser):
    J, W = pd.J, pd.W
    kit, m = Kit(THIEVES), metals()
    wide, deep, cy = girth(src, waist)

    def pouch(name, x, mat, size=0.05):
        p = pd.Parts()
        y = cy - deep * math.sqrt(max(0.0, 1 - (x / (wide + 0.03)) ** 2)) - 0.055
        p.ellipsoid((x, y, waist - 0.07), (size, size * 0.6, size * 1.15), seg=8)
        p.box((x, y - 0.012, waist - 0.035), (size * 1.5, size, 0.03))
        return p.obj(name, mat)
    # The thief: a hood, its cowl short.
    dun = ny.flat("hood_dun", ("#b0915f", "#84693f", "#c4a87a"), 8.0)
    kit.give("thief", hood("hood", skull, eye, 0.022, dun, 0.05), "head")
    kit.give("thief", mantle("cowl", src, 0.1, 0.04, dun))
    kit.give("thief", [pouch("pouch", -0.1, m.leather, 0.06), pouch("purse", 0.11, m.leather, 0.04)], "root")
    # The cutthroat: all in black, only his eyes to be seen.
    black = ny.flat("hood_black", ("#26262a", "#141416", "#35353a"), 8.0)
    kit.give("cutthroat", hood("hood_black", skull, eye, 0.02, black, 0.02), "head")
    kit.give("cutthroat", mantle("cowl_black", src, 0.13, 0.042, black))
    mask = doll_body.region(src, lambda i, co: W["body"][i] > 0.5 and J["neck"].z - 0.02 < co.z < eye.z - 0.024
                            and abs(co.x) < 0.12 and co.y < skull.cy + 0.05, 0, "mask", grow=0.013, fill=False, smooth=3)
    mask.data.materials.append(ny.flat("mask_cloth", ("#3a3436", "#221e20"), 10.0))
    kit.give("cutthroat", mask, "head")
    belt, points = strap("vial_strap", src, waist, m.leather)
    kit.give("cutthroat", belt)
    vials, corks = pd.Parts(), pd.Parts()
    for q in points[1::2]:
        at = q + V((0, -0.03, 0))
        vials.limb(at - V((0, 0, 0.035)), at + V((0, 0, 0.025)), 0.02, 0.02, seg=7, ends=False)
        corks.limb(at + V((0, 0, 0.025)), at + V((0, 0, 0.045)), 0.011, 0.011, seg=5, ends=False)
    venom = ny.flat("venom", ("#6fae2c", "#3f7a1c", "#a6d85a"), 30.0)
    kit.give("cutthroat", [vials.obj("vials", venom), corks.obj("corks", m.cord)])
    # The master: the hat, the cloak, the knives.
    felt = ny.flat("hat_felt", ("#2a2c38", "#181a22", "#3a3d4c"), 9.0)
    level = brim_line(eye, 0.095, 0.075)
    kit.give("master", ny.cap("hat", skull, level, 0.022, felt, crown=0.06, tip=(((0, 0, 0.02), 0.7), ((0, 0.01, 0.005), 0.2))), "head")
    kit.give("master", wide_brim("hat_brim", skull, eye.z + 0.09, 0.022, 0.115, 0.04, felt), "head")
    kit.give("master", ny.rolled("hat_band", skull, brim_line(eye, 0.115, 0.095), 0.03, 0.012, m.brass), "head")
    blue = ny.flat("cloak_blue", ("#2f4a86", "#1c2d55", "#46629e"), 6.0)
    kit.give("master", cape("cloak", src, J["l_an"].z + 0.16, 104, 0.2, blue), CAPE_BONE)
    kit.give("master", mantle("cloak_collar", src, 0.15, 0.058, blue))
    belt, points = strap("knife_strap", src, waist, m.black, grow=0.056)
    kit.give("master", belt)
    grips, blades = pd.Parts(), pd.Parts()
    for q in points[::2]:
        at = q + V((0, -0.026, 0))
        grips.limb(at + V((0, 0, 0.02)), at + V((0, 0, 0.09)), 0.012, 0.01, seg=5, ends=False)
        blades.box(at - V((0, 0, 0.02)), (0.026, 0.008, 0.085))
    kit.give("master", [grips.obj("strap_grips", m.brass), blades.obj("strap_blades", m.steel, smooth=False)])
    # In the hands.
    poser.put(prowl())
    wet = ny.flat("steel_venom", ("#9fc25a", "#5f8a2c", "#cfe0a0"), 26.0)
    kit.hold(poser, "thief", "R", knife(0.24, m.wood, m.iron, m.steel))
    kit.hold(poser, "cutthroat", "R", knife(0.4, m.black, m.iron, wet, "long_knife", 0.048))
    kit.hold(poser, "master", "R", knife(0.36, m.black, m.brass, m.steel, "fine_knife", 0.034))
    for k in (-1, 0, 1):
        fan = Matrix.Rotation(math.radians(24 * k), 4, "Y") @ Matrix.Translation(V((0, 0.008 * k, 0.0)))
        kit.hold(poser, "master", "L", knife(0.17, m.black, m.steel, m.steel, "throwing_%d" % (k + 1), 0.026), fan)
    vg.reset(poser.rig)
    return kit.out, kit.rigid


def prowl(w=0.0, breath=0.0):
    """Bent low, the knees soft, the blade before him; `w` -1 to 1 the sway."""
    return dict(bd.pose_of(root=(0.04 * w, 0.02, -0.1 - 0.008 * abs(w)), lean=9.0, spine=15.0 + 1.5 * breath, bend=3.0 * w,
                           nod=-20.0 - breath, turn=14.0 * w, fl=(0.06, -0.16, 0), fr=(-0.07, 0.14, 0), pr=0.0,
                           al=(0.5, 0.1, -1), bl=(-0.25, -1.0, -0.1 + 0.03 * breath),
                           ar=(-0.42, 0.25, -1), br=(0.02, -1.0, -0.12 + 0.03 * breath)),
                wl=(0.1, -0.5, 1.0), wr=(0.1, -0.75, 0.8))


def thief_walk(poser, t):
    p = ny.step(poser, t, poser.walk_gait, 0.06, 0.015, 0.6, prowl())
    swing = math.cos(2 * math.pi * (t - 0.2))
    p["al"], p["bl"] = (0.5, 0.1 - 0.15 * swing, -1), (-0.25, -1.0, -0.1 + 0.08 * swing)
    return p


def thief_run(poser, t):
    p = ny.step(poser, t, poser.run_gait, 0.05, 0.05, 0.4, prowl())
    swing = math.cos(2 * math.pi * (t - 0.2))
    p.update(lean=20.0, spine=12.0, nod=-28.0, hang=0.2)
    p["al"], p["bl"] = (0.4, 0.1 - 0.6 * swing, -1), (-0.2, -1.0, -0.1 + 0.3 * swing)
    p["ar"], p["br"] = (-0.4, 0.2 + 0.5 * swing, -1), (-0.05, -1.0, -0.15 - 0.2 * swing)
    return p


def thief_idle(poser, t):
    return prowl(math.sin(2 * math.pi * t), math.sin(4 * math.pi * t))


def thief_att(poser, t):
    """A stab from the hip, drawn back to cut across."""
    base = prowl()
    back = dict(base, twist=-30.0, turn=22.0, root=(0, 0.06, -0.12), ar=(-0.5, 0.9, -0.7), br=(-0.1, -1.0, -0.15),
                al=(0.35, -0.7, -0.7), bl=(-0.3, -1.0, 0.3))
    stab = dict(base, twist=34.0, turn=-26.0, lean=16.0, spine=10.0, nod=-20.0, root=(0, -0.2, -0.16), ar=(0.0, -1.0, -0.12),
                br=(0.08, -1.0, 0.0), wr=(0.0, -1.0, 0.35), al=(0.6, 0.5, -0.8), bl=(0.2, -0.8, -0.3), fl=(0.06, -0.34, 0),
                fr=(-0.07, 0.2, 0), pr=8.0)
    cut = dict(stab, twist=8.0, turn=-6.0, ar=(-0.55, -0.9, -0.05), br=(-0.5, -1.0, 0.1), wr=(-0.6, -0.8, 0.3))
    return bd.blend([(0.0, base), (0.28, back), (0.34, back), (0.48, stab), (0.55, stab), (0.72, cut), (1.0, base)], t)


def fling(base):
    """nykstukai's fling of the left hand, from `base` and back to it."""
    def throw(poser, t):
        start = dict(base(), fl=(0.05, 0.1, 0), fr=(-0.07, -0.16, 0))
        back = dict(start, lean=2.0, spine=2.0, twist=40.0, nod=-4.0, turn=-30.0, root=(0, 0.08, -0.09),
                    al=(0.75, 0.5, 0.55), bl=(0.1, 0.35, 1.0), wl=(0.1, 1.0, 0.4))
        out = dict(start, lean=14.0, spine=12.0, twist=-30.0, nod=-18.0, turn=22.0, root=(0, -0.12, -0.12),
                   al=(0.1, -1.0, 0.1), bl=(-0.1, -1.0, 0.0), wl=(0.0, -1.0, 0.3), ar=(-0.5, 0.5, -1))
        go = vg.SHOT_LOOSE
        return bd.blend([(0.0, start), (go - 0.26, back), (go - 0.12, back), (go + 0.02, out), (go + 0.12, out), (1.0, start)], t)
    return throw


THIEVES = {
    "thief": dict(texture="thief", tunic=("#a8a496", "#7d7a6e", "#bebaa9"), trousers=("#5e4c38", "#3f3225"),
                  boots=("#4a3828", "#2a1f15"), belt=("#5a4128", "#33241a"), beard="#5f4a34", soot=0.06,
                  chest=lambda: bd.mottled("patches", ("#a8a496", "#8f7048", "#bebaa9"), 7.0, 90.0, 0.9)),
    "cutthroat": dict(texture="thief_cutthroat", tunic=("#2d2c30", "#1a191c", "#3b3a40"), trousers=("#2a2726", "#181615"),
                      boots=("#231f1d", "#131110"), belt=("#56702c", "#38491d"), beard="#1e1a18", soot=0.05,
                      chest=lambda: ny.flat("jerkin_black", ("#3a3331", "#211c1b", "#4b4340"), 8.0),
                      bare=("elvs_scruffy_beard1",)),
    "master": dict(texture="thief_master", tunic=("#5c2f4a", "#3c1d30", "#74435f"), trousers=("#33343c", "#202127"),
                   boots=("#2a2220", "#171211"), belt=("#a8843e", "#6e5222"), beard="#3a2a20", soot=0.0),
}
THIEF_FACE = dict(skin="#d3a483", hair="#5f4a34", eye="#5a6a5a", hair_style="none", brow=1.0, age=0.35)
THIEF_MACROS = dict(gender=1.0, age=0.42, muscle=0.55, weight=0.36, targets={
    "nose/nose-scale-vert-incr": 0.6, "nose/nose-point-down": 0.4, "head/head-triangular": 0.5,
    "cheek/l-cheek-bones-incr": 0.6, "cheek/r-cheek-bones-incr": 0.6})


# ---------------------------------------------------------------- the devil worshippers (plan saturn-signs)


def on_front(surf, x, z, grow):
    """The point of the body's front at (x, z), `grow` metres out of it."""
    hit = surf.bvh.ray_cast(V((x, -1.0, z)), V((0, 1, 0)))
    co, normal = hit[0], hit[1]
    return co + normal * grow, normal


def crescent(name, surf, x, z, size, grow, mat, n=14):
    """Their dark moon on the chest: a crescent, its horns up, laid on the body's front."""
    span = math.radians(125)
    verts, faces = [], []
    for k in range(n + 1):
        a = span * (2 * k / n - 1)
        width = 0.42 * size * math.cos(a / span * math.pi / 2) ** 0.8
        for r in (size, size - width):
            at, normal = on_front(surf, x + r * math.sin(a), z - r * math.cos(a) + size * 0.25, grow)
            verts += [at, at + normal * 0.004]
    for k in range(n):
        i = 4 * k
        faces += [(i, i + 4, i + 6, i + 2), (i + 1, i + 3, i + 7, i + 5), (i, i + 1, i + 5, i + 4), (i + 2, i + 6, i + 7, i + 3)]
    ob = ny.mesh_object(name, verts, faces, [mat])
    for f in ob.data.polygons:
        f.use_smooth = False
    return ob


def saturn(name, at, r, mat):
    """The shape of Saturn: a ball in its ring, tilted, `at` its middle."""
    p = pd.Parts()
    p.ellipsoid(at, (r, r * 0.8, r), seg=10)
    ring, n = [], 18
    tilt = Matrix.Rotation(math.radians(-24), 3, "Y") @ Matrix.Rotation(math.radians(80), 3, "X")
    verts, faces = [], []
    for k in range(n):
        a = 2 * math.pi * k / n
        for rr in (r * 1.35, r * 2.1):
            verts.append(V(at) + tilt @ V((rr * math.cos(a), rr * math.sin(a), 0)))
    for k in range(n):
        m = (k + 1) % n
        faces.append((2 * k, 2 * k + 1, 2 * m + 1, 2 * m))
    ring = ny.mesh_object(name + "_ring", verts, faces, [mat])
    pd.thicken(ring, 0.004)
    return [p.obj(name, mat), ring]


def moon_blade(steel, grip, brass):
    """A long blade bent as the crescent, its edge on the outer side."""
    p = pd.Parts()
    p.limb((0, 0, -0.08), (0, 0, 0.07), 0.016, 0.015, seg=6, ends=False)
    q = pd.Parts()
    q.box((0, 0, 0.075), (0.11, 0.026, 0.02))
    q.ellipsoid((0, 0, -0.09), (0.026, 0.02, 0.026), seg=8)
    line = []
    for k in range(9):
        t = k / 8
        bend = 0.16 * math.sin(math.pi * 0.9 * t)
        w = 0.024 + 0.018 * math.sin(math.pi * t) - 0.04 * pd.smoothstep(0.8, 1.0, t)
        line.append((0.085 + 0.66 * t, -0.012 - bend, max(0.001, w) - bend))
    return [p.obj("moon_grip", grip), q.obj("moon_hilt", brass, smooth=False), blade("moon_blade", line, steel)]


def cube_rod(wood, cube, iron):
    """The priest's rod: a black cube on its top in iron claws."""
    p = pd.Parts()
    p.limb((0, 0, -0.45), (0, 0, 0.62), 0.017, 0.014, seg=7, ends=False)
    q = pd.Parts()
    q.box((0, 0, 0.72), (0.1, 0.1, 0.1))
    c = pd.Parts()
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2
        d = V((math.cos(a), math.sin(a), 0))
        c.limb(V((0, 0, 0.6)) + d * 0.012, V((0, 0, 0.69)) + d * 0.078, 0.007, 0.005, seg=4, ends=False)
    return [p.obj("rod", wood), q.obj("rod_cube", cube, smooth=False), c.obj("rod_claws", iron, smooth=False)]


def worshipper_gear(src, skull, eye, waist, poser):
    J = pd.J
    kit, m = Kit(WORSHIPPERS), metals()
    surf = bd.Surface(src)
    chest_z = J["neck"].z - 0.17
    blood = ny.flat("moon_red", ("#5a0d10", "#320608", "#6e1418"), 20.0)
    black_moon = ny.flat("moon_black", ("#1a1416", "#0a0708", "#2a2224"), 20.0)
    cube = ny.flat("cube_black", ("#0e0e10", "#050506", "#1c1c20"), 40.0)
    # The fighter: a black hood close round the face, the dark red moon on his breast.
    soot = ny.flat("hood_soot", ("#2c2a2e", "#18171a", "#3a383d"), 8.0)
    kit.give("worshipper", hood("hood", skull, eye, 0.018, soot, 0.03), "head")
    kit.give("worshipper", mantle("cowl", src, 0.12, 0.04, soot))
    kit.give("worshipper", crescent("moon", surf, 0.0, chest_z, 0.095, 0.05, blood))
    # The archer: an ash-grey hood and cowl, the moon in black; a bow, a quiver, an axe at the belt.
    ash = ny.flat("hood_ash", ("#6a6460", "#47423f", "#7e7874"), 8.0)
    kit.give("archer", hood("hood_ash", skull, eye, 0.026, ash, 0.06), "head")
    kit.give("archer", mantle("cowl_ash", src, 0.2, 0.05, ash))
    kit.give("archer", strap("quiver_strap", src, waist, m.black, 0.024, 0.055)[0])
    kit.give("archer", quiver(src, m.black, m.dark_wood, ny.flat("feather_black", ("#2a2628", "#141213"), 30.0)), "spine02")
    kit.give("archer", crescent("moon_archer", surf, 0.06, chest_z + 0.02, 0.06, 0.056, blood))
    # The priest: a tall peaked hood, a long black cloak, Saturn on his breast, the cube on his rod.
    cloth = ny.flat("cloak_black", ("#1e1a22", "#0f0d12", "#2c2732"), 6.0)
    kit.give("priest", hood("hood_tall", skull, eye, 0.03, cloth, 0.16), "head")
    kit.give("priest", cape("cloak", src, J["l_an"].z + 0.06, 112, 0.22, cloth), CAPE_BONE)
    kit.give("priest", mantle("cloak_collar", src, 0.16, 0.06, cloth))
    at, normal = on_front(surf, 0.0, chest_z - 0.02, 0.07)
    kit.give("priest", saturn("saturn", at, 0.026, blood))
    kit.give("priest", crescent("moon_hem", surf, 0.0, waist - 0.12, 0.05, 0.075, black_moon))
    # In the hands.
    poser.put(swagger())
    kit.hold(poser, "worshipper", "R", moon_blade(m.steel, m.black, m.iron))
    kit.hold(poser, "priest", "R", cube_rod(m.dark_wood, cube, m.iron))
    kit.hold(poser, "archer", "L", bow(m.dark_wood, m.cord))
    axe = ny.axe(m.dark_wood, m.iron, m.steel)
    wide, _, cy = girth(src, waist)
    belt = (Matrix.Translation(V((-wide - 0.075, cy, waist - 0.12))) @ Matrix.Rotation(math.radians(6), 4, "Y")
            @ Matrix.Rotation(math.radians(90), 4, "Z") @ Matrix.Translation(V((0, 0, -0.32))) @ Matrix.Scale(0.85, 4))
    rest = poser.rig.data.bones[vg.AXE_BONE].matrix_local
    wrist = poser.rig.pose.bones["wrist.R"].matrix
    poser.in_hand = wrist.inverted() @ poser.grip("R") @ Matrix.Scale(0.85, 4) @ belt.inverted() @ rest
    for o in axe:
        o.data.transform(belt)
    kit.give("archer", axe, vg.AXE_BONE)
    vg.reset(poser.rig)
    return kit.out, kit.rigid


WORSHIPPERS = {
    "worshipper": dict(texture="worshipper", tunic=("#2e2a30", "#1b191d", "#3d3940"), trousers=("#3a2e28", "#241c18"),
                       boots=("#2a2220", "#161210"), belt=("#5e1216", "#3a0a0d"), beard="#1a1412", soot=0.05),
    "archer": dict(texture="worshipper_archer", tunic=("#4a4440", "#312d2a", "#5c5550"), trousers=("#2e2a28", "#1c1a18"),
                   boots=("#2a2220", "#161210"), belt=("#5e1216", "#3a0a0d"), beard="#1a1412", soot=0.04,
                   chest=lambda: ny.flat("jerkin_black", ("#2a2426", "#161213", "#383234"), 8.0),
                   bare=("cortu_short_messy_hair",)),
    "priest": dict(texture="worshipper_priest", tunic=("#3c0e14", "#24070b", "#4e161c"), trousers=("#221c20", "#141014"),
                   boots=("#1e1818", "#100c0c"), belt=("#0e0e10", "#050506"), beard="#0f0c0b", soot=0.0,
                   bare=("cortu_short_messy_hair",)),
}
WORSHIPPER_FACE = dict(skin="#b88560", hair="#151110", eye="#3a2a20", hair_style="none", brow=1.25, age=0.45)
WORSHIPPER_MACROS = dict(gender=1.0, age=0.5, muscle=0.62, weight=0.42, lines=0.5, targets={
    "nose/nose-scale-vert-incr": 0.5, "nose/nose-point-down": 0.5, "head/head-triangular": 0.3,
    "cheek/l-cheek-bones-incr": 0.7, "cheek/r-cheek-bones-incr": 0.7})


# ---------------------------------------------------------------- build


def clothes(over_knee):
    """nykstukai's, the tunic shorter and less wide at its hem, the boots plain."""
    def dressed(src, objs):
        waist = ny.clothes(src, objs, over_knee, 0.02)
        cuffs = next(o for o in objs if o.name.startswith("boot_cuffs"))
        objs.remove(cuffs)
        bpy.data.objects.remove(cuffs)
        return waist
    return dressed


def cards_of(assets, longer=1.5):
    """The beards and the hair, each fitted; a tier leaves out its `bare` ones."""
    def cards(body, src, eye):
        posed = [v.co.copy() for v in src.data.vertices]
        out = [doll_hair.fitted(a, body.ref_coords, posed, body.head_turn().to_3x3(), (0.5, 0.5, 0.5), a) for a in assets]
        ny.hang_beard(out[0], src, eye, longer)
        for a, o in zip(assets, out):
            print("CARDS", a, len(o.data.vertices))
        return out
    return cards


def family(name, tiers, **kw):
    cells, rects = cells_of(tiers)
    return SimpleNamespace(**dict(vars(ny.KIND), name=name, tiers=tiers, body=vg.WalkerBody, cells=cells, rects=rects, cells_v=CELLS_V, halo=HALO, poser=OutlawPoser,
                                     keep_bones=vg.KEEP_BONES + [vg.AXE_BONE, CAPE_BONE], **kw))


def clips(walk, run, att):
    return [("walk", "", walk), ("run", "_run", run), ("idle", "_idle", 32), ("att", "_att", att), ("die", "_die", 20),
            ("att_ranged", "_att_ranged", vg.SHOT_FRAMES)]


FAMILIES = {
    "bandit": family(
        "bandit", BANDITS, face=BANDIT_FACE, macros=BANDIT_MACROS, clothes=clothes(0.13),
        gear=bandit_gear, cards=cards_of(("elvs_scruffy_beard1", "cortu_short_messy_hair")),
        clips=clips(13, 8, 14), tall=1.8, feet_in=0.8, walk_reach=0.25, run_reach=0.42, lines=0.4,
        poses=dict(walk=bandit_walk, run=bandit_run, idle=bandit_idle, att=bandit_att, die=die, att_ranged=draw_bow(swagger))),
    "thief": family(
        "thief", THIEVES, face=THIEF_FACE, macros=THIEF_MACROS, clothes=clothes(0.2),
        gear=thief_gear, cards=cards_of(("elvs_scruffy_beard1",), 0.8),
        clips=clips(12, 7, 11), tall=1.74, feet_in=0.8, walk_reach=0.25, run_reach=0.46, lines=0.0,
        poses=dict(walk=thief_walk, run=thief_run, idle=thief_idle, att=thief_att, die=die, att_ranged=fling(prowl))),
    "worshipper": family(
        "worshipper", WORSHIPPERS, face=WORSHIPPER_FACE, macros=WORSHIPPER_MACROS, clothes=clothes(0.06),
        gear=worshipper_gear, cards=cards_of(("elvs_scruffy_beard1", "cortu_short_messy_hair"), 1.2),
        clips=clips(13, 8, 13), tall=1.78, feet_in=0.8, walk_reach=0.25, run_reach=0.44, lines=0.5,
        poses=dict(walk=bandit_walk, run=bandit_run, idle=bandit_idle, att=bandit_att, die=die, att_ranged=draw_bow(swagger))),
}


def build(bake=True, which=None, **kw):
    """bake False: the review of the family OUTLAW, its tier NYK."""
    return ny.build(bake=bake, kind=FAMILIES[which or os.environ.get("OUTLAW", "bandit")], **kw)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--export", action="store_true")
    ap.add_argument("--family", choices=FAMILIES)
    ap.add_argument("--only", choices=[*BANDITS, *THIEVES, *WORSHIPPERS])
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--size", type=int, default=1024)
    args = ap.parse_args(argv)
    for which in [args.family] if args.family else FAMILIES:
        if which != next(iter(FAMILIES)) and not args.family:
            bpy.ops.wm.read_homefile(use_empty=True)
        build(which=which, export=args.export, samples=args.samples, size=args.size, only=args.only)


if __name__ == "__main__":
    main()
