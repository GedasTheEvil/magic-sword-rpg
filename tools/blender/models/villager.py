"""The village's walkers (plan village-walkers): a villager of villagers.py as an MPFB human, dressed in the paper
doll's scripted linen and wool (paper_doll.py's skin, eyes, hair, beard, headgear and clothes, built on this body at
rest), skinned to MPFB's default rig, decimated to a low-poly mesh with one baked texture, and two looping clips
keyed in Python.

    CLI:  blender -b --python tools/blender/models/villager.py -- --id linas --export [--samples N] [--size PX]
          blender -b --python tools/blender/models/villager.py -- --all --export
          blender -b --python tools/blender/models/villager.py -- --all --export-glb   (the .glb alone, no bake)
          blender -b --python tools/blender/models/villager.py -- --id linas --check   (numbers only, no files)

Writes media/models/villagers/<model>.glb (<model>: villagers.py's, named for the look; plan skeletal-models: the
skinned mesh with its clips, "base" the walk, the reference clip, Move; "idle" Idle; "att", "die") and
media/textures/villagers/<model>.png (1024 square, RGB). Of MPFB's 163 bones
the KEEP_BONES the clips move and the right hand's (`right_hand`) are its joints; the left fingers (as the walk curls them), toes, face, eyes
and breasts are folded into them (gltf_export.fold_bones).

Blender space: Z up, metres. Built like the doll (facing -Y, its right at -X, at doll_body.HEIGHT so the doll's
clothes fit), then the rig is turned 180 degrees and scaled to the person's real height: the exported model faces
+Y, the game's north (monsters.tsv `facing` 0, as the rat), its feet on the floor at the origin.

Clips (the engine plays about 14 frames a second; a loop's key N is key 0, frames 0..N-1 exported):
  walk  WALK_FRAMES, in place: the feet move back on the floor at an even speed in their stance (STANCE of the
        cycle; the heel strikes with the toes up, the heel rises off the ball at its end), swing forward lifted;
        the pelvis bobs (lowest in the double support) and sways over the standing foot, its yaw follows the legs;
        the arms swing against the legs (a basket's arm held still). A cycle carries the body 2 * REACH / STANCE metres
        (ROBE_REACH in a long robe) at HEIGHT (times height / HEIGHT at the person's): speed = stride * 14 / WALK_FRAMES. Frame 0 is the left
        foot's mid-stance, so the model's box is centred on the body.
  idle  IDLE_FRAMES: the feet planted, the weight shifting slowly from foot to foot, breathing, the head looking
        about.
  att   ATT_FRAMES (a loop; plan village-walkers: a villager attacked fights back), the left foot forward (plan
        villager-hands): a grown villager draws the knife at the belt and thrusts it (`stab_pose`), a child or a cleric
        (`unarmed`) strikes with the fist (`punch_pose`), a fur guard brings the axe down (`att_pose`), the others thrust the spear.
  att_ranged  SHOT_FRAMES (once; a guard's alone, plan village-guards): the left arm brings the bow up, the right draws
        to the cheek, holds, and lets go at SHOT_LOOSE of the clip (world/monsters.h: SHOT_SECONDS, SHOT_AFTER).
        A guard's axe hangs on a bone of its own (AXE_BONE): at the belt, in the right hand in "att".
  die   DIE_FRAMES (once, the last held: the corpse): staggered back, it falls stiff on its back, the arms thrown out.
The legs are posed by a two-bone solve (hip, knee forward, ankle) on MPFB's upperleg / lowerleg chains; the foot by
its pitch, pivoting on the heel or the ball; the toes stay flat on the floor.

Low-poly: the hidden skin under the clothes is left out, the whole is decimated part by part (PART_TRIS: hands,
head, gear, clothes; the face less), so that no part is crude beside another (docs/modeling.md, even detail), and the high-poly figure's materials are baked onto it (selected to active: albedo times AO), the
brows and lashes too (strand meshes, only baked).
A strand haircut and beard (doll_strands, plan family-easter-egg) are only baked too: the hair onto a shell of the scalp
(strand_caps), the beard onto the skin.
Hair and beards (plan mpfb-brows-walkers): the face's MPFB assets as cards, as on the portraits, kept whole (a
collapse folds a beard's thin cards away; 1000 to 10000 vertices an asset) and out of the bake: an asset's texture,
tinted, is a tile in the texture's top strip (CARD_STRIP, the baked body below it) with its alpha, and the .glb's
material is alphaMode MASK (CARD_ALPHA), so the engine cuts the strands out. A walker without asset hair keeps an RGB
texture and no material.
"""

import argparse
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix
from mathutils import Vector as V
from mathutils.kdtree import KDTree

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "blender"))
sys.path.insert(0, HERE)

import doll_body  # noqa: E402
import doll_hair  # noqa: E402
import paper_doll as pd  # noqa: E402
import villagers  # noqa: E402
from bl_ext.blender_org.mpfb.services.humanservice import HumanService  # noqa: E402

HEIGHT = doll_body.HEIGHT
MODELS = os.path.join(REPO, "media", "models", "villagers")
TEXTURES = os.path.join(REPO, "media", "textures", "villagers")
BODY_TRIS = 11000  # a person without the hair cards (docs/modeling.md: about 12,000 in all, no hard limit)
HAIR_SHARE = 3.0  # the hair at most so many times the body (the main rule there, even detail): more hair, a finer body
WARN_TRIS = 50000  # above it: ask the user
# The body's share of each part (`decimate_person`), so that none is crude beside another: one common collapse left the
# head 6300 and the trunk, arms and legs 600 together.
PART_TRIS = {"hand": 1400, "head": 4300, "gear": 1800, "cloth": 5000}  # both hands; the clothes with the feet and bare limbs
KNIFE_TRIS = 360
WALK_FRAMES = 14
IDLE_FRAMES = 32
ATT_FRAMES = 14
DIE_FRAMES = 20  # Monsters' DIE_SECONDS at 14 frames a second, less the corpse's held last frame
SHOT_FRAMES = 17  # SHOT_SECONDS (1.2) at 14 frames a second
SHOT_LOOSE = 0.667  # (SHOT_SECONDS - SHOT_AFTER) / SHOT_SECONDS
AXE_BONE = "prop_axe"
STANCE = 0.6  # the share of the cycle a foot stands
REACH = 0.27  # metres the ankle goes in front of and behind the hip in the stance (at HEIGHT)
ROBE_REACH = 0.175  # in a robe to the ankles: short steps, the heels stay under its hem
STRIKE_PITCH = math.radians(-14)  # the foot's toes up at the heel strike
OFF_PITCH = math.radians(32)  # the heel up at the toe-off
LIFT = 0.06  # the ankle's lift in the swing, over the straight line
FEET_IN = 0.62  # the feet's x of their rest x (A pose apart; nearer in a walk)
ARM_SWING = math.radians(17)
HEAD_UV = 2.2
HAND_UV = 1.5
FACE_KEEP = 0.6  # the face decimated less: its weight in the inverted decimate group
CARD_STRIP = 0.25  # the texture's top share: the hair cards' tiles; the baked body's UVs below it
CARD_TILES = 4  # tiles across the strip (square: CARD_STRIP of the texture each)
CARD_ALPHA = 0.3  # the .glb's alphaCutoff: the engine drops a texel at or below it
SHOE = {}  # the shoes' measures from the left shoe (`measure_shoes`): sole height, heel back and toe front of the ankle


# ---------------------------------------------------------------- the body


class WalkerBody(doll_body.Bodies):
    """The villager's own MPFB human at HEIGHT (its head targets too) and its own default rig, at rest: what
    paper_doll's parts need of a doll_body.Bodies (eyes, head frame, joints, weights), without the doll's pose."""

    def __init__(self, macros):  # noqa: PLW0231 (the doll's reference is not built)
        h = HumanService.create_human(macro_detail_dict=doll_body.macro_dict(**macros))
        doll_body.load_targets(h, doll_body.face_targets(macros))  # its people's too (plan baltic-faces)
        height, lo = doll_body.body_height(h, doll_body.coords_of(h))
        k = HEIGHT / height
        h.data.transform(Matrix.Diagonal(V((k, k, k))).to_4x4() @ Matrix.Translation(V((0, 0, -lo))))
        if h.data.shape_keys:
            for key in h.data.shape_keys.key_blocks:
                for d in key.data:
                    d.co = (d.co - V((0, 0, lo))) * k
        self.ref = h
        self.ref.name = "villager_body"
        self.ref_coords = doll_body.coords_of(h)
        self.rig = HumanService.add_builtin_rig(h, "default")
        for m in list(h.modifiers):
            if m.type == "MASK":
                h.modifiers.remove(m)
        h.hide_render = True
        self.eye_verts = [[i for i, w in enumerate(self.weights("helper-%s-eye" % s)) if w > 0.5] for s in "rl"]
        self.neck_pivot = self.rig.pose.bones["head"].head.copy()


def init_parts(body):
    """paper_doll's globals (BODY, W, J) for this body at rest: the weights and joints its parts are built by."""
    pd.BODY = body
    ref = body.ref
    W = pd.W
    W.clear()
    W["body"] = body.weights("body")
    W["tights"] = body.weights("helper-tights")
    W["skirt"] = body.weights("helper-skirt")
    W["lips"] = body.weights("lips")
    W["ears"] = body.weights("ears")
    W["arms"] = doll_body.weights_of(ref, pd.ARMS)
    W["legs"] = doll_body.weights_of(ref, pd.LEGS)
    W["feet"] = doll_body.weights_of(ref, ("foot", "toe"))
    for side in "RL":
        W["hand" + side] = [min(1.0, a + b) for a, b in zip(
            doll_body.weights_of(ref, tuple(h for h in pd.HANDS if h != "wrist")),
            doll_body.weights_of(ref, ("wrist." + side,), exact=True))]
        W["hand" + side] = [w if (ref.data.vertices[i].co.x < 0) == (side == "R") else 0.0
                            for i, w in enumerate(W["hand" + side])]
        W["fore" + side] = doll_body.weights_of(ref, ("lowerarm01." + side, "lowerarm02." + side), exact=True)
    J = pd.J
    for s, side in (("r", "R"), ("l", "L")):
        J[s + "_sh"] = body.joint("upperarm01." + side)
        J[s + "_el"] = body.joint("lowerarm01." + side)
        J[s + "_wr"] = body.joint("wrist." + side)
        J[s + "_hip"] = body.joint("upperleg01." + side)
        J[s + "_kn"] = body.joint("lowerleg01." + side)
        J[s + "_an"] = body.joint("foot." + side)
    J["neck"] = body.joint("neck01")
    J["neck_top"] = body.joint("head")


def skin_part(face, vid, src, people, lines=0.0):
    """The skin the clothes leave bare: the head and neck, the hands and the forearms below the sleeves; `lines`: an old
    skin's (doll_body.lines_of)."""
    W, J = pd.W, pd.J
    hands = [a + b for a, b in zip(W["handR"], W["handL"])]

    under = 0.34 if face.get("female") else 0.12  # how far up the sleeve: a stretched slim arm came out of it

    def keep(i, co):
        if W["body"][i] < 0.5:
            return False
        if hands[i] > 0.2:
            return True
        if co.z > (pd.collar_line(co) - 0.02 if face.get("collar") and co.z < J["neck_top"].z else J["neck"].z - 0.09):
            return True
        if face.get("barefoot") and co.z < face["hem"] + 0.05:
            return True
        for side in "RL":
            if W["fore" + side][i] > 0.2 and pd.forearm_t(i, co, side.lower()) > face.get("sleeve", pd.SLEEVE) - under:
                return True
        return False
    head = pd.Head(src)
    skin = doll_body.region(src, keep, 0, "skin", fill=False)
    pd.paint_skin(skin, head, face, people, lines)
    skin.data.materials.append(pd.skin_material("skin_%s" % vid, face, lines))
    return head, skin


# ---------------------------------------------------------------- the weights


def bone_weights(body):
    """Per vertex of the MPFB mesh: its (bone, weight) pairs from the rig's vertex groups."""
    bones = {b.name for b in body.rig.data.bones}
    names = {g.index: g.name for g in body.ref.vertex_groups if g.name in bones}
    return [[(names[e.group], e.weight) for e in v.groups if e.group in names and e.weight > 0.001]
            for v in body.ref.data.vertices]


SKIRT_OTHER = 0.35  # a skirt's share of a leg's weight that goes to the other leg: the dress does not tear apart


# A long robe's share of a shin's weight that goes to its thigh, before and behind the legs: the front hangs from the
# knee, the back gives way to the heel.
LONG_SKIRT = (0.6, 0.15)


def shared_legs(pairs, long=0.0, other=SKIRT_OTHER):
    """A skirt vertex's weights with `other` of each leg bone's moved to the other side's bone; `long` of each
    shin's to its thigh (LONG_SKIRT)."""
    if long:
        pairs = [q for name, w in pairs for q in (((name, w * (1 - long)), ("upperleg02" + name[-2:], w * long))
                                                  if name.startswith("lowerleg") else ((name, w),))]
    out = {}
    for name, w in pairs:
        if name.startswith(("upperleg", "lowerleg")):
            mirror = name[:-1] + ("R" if name.endswith("L") else "L")
            out[name] = out.get(name, 0.0) + w * (1 - other)
            out[mirror] = out.get(mirror, 0.0) + w * other
        else:
            out[name] = out.get(name, 0.0) + w
    return list(out.items())


def skin_to_rig(objs, body, rigid=None, long=False):
    """Vertex groups on each object: a region's vertices take their MPFB vertex's weights (its "orig"), the others
    (hair, eyes, remeshed parts) the nearest body vertex's. `rigid`: {object: bone} weighed wholly to one bone;
    `long`: the skirt is a robe's, to the ankles."""
    weights = bone_weights(body)

    def tree_of(group):
        tree = KDTree(len(body.ref_coords))
        for i, co in enumerate(body.ref_coords):
            if weights[i] and group[i] > 0.5:
                tree.insert(co, i)
        tree.balance()
        return tree
    hems = [v.co.z for o in objs if o.name.startswith("tunic_skirt") for v in o.data.vertices]
    hem = min(hems) if hems and not long else None
    trees = {False: tree_of(pd.W["body"]), True: tree_of(pd.W["skirt"])}
    for ob in objs:
        me = ob.data
        bm = bmesh.new()  # a region keeps the body's deform data, its group numbers stale: dropped
        bm.from_mesh(me)
        for layer in list(bm.verts.layers.deform.values()):
            bm.verts.layers.deform.remove(layer)
        bm.to_mesh(me)
        bm.free()
        ob.vertex_groups.clear()
        groups = {}

        def group(name):
            if name not in groups:
                groups[name] = ob.vertex_groups.get(name) or ob.vertex_groups.new(name=name)
            return groups[name]
        if rigid and ob in rigid:
            group(rigid[ob]).add(list(range(len(me.vertices))), 1.0, "REPLACE")
            continue
        orig = me.attributes.get("orig")
        at = me.attributes.get("weigh_at")  # paper_doll.weigh_at
        on_skirt = bool(ob.get("on_skirt"))
        skirt = on_skirt or ob.name.startswith(("tunic_skirt", "hem"))
        for v in me.vertices:
            pairs = []
            if orig is not None:
                i = orig.data[v.index].value
                if 0 <= i < len(weights) and (body.ref_coords[i] - v.co).length < 0.09:
                    pairs = weights[i]
                else:  # a vertex a cut made: its index is none, or a mix of its edge's two
                    near = trees[skirt].find_n(v.co, 3)
                    total = sum(1 / (d + 1e-3) for _, _, d in near)
                    pairs = [(name, w / (d + 1e-3) / total) for _, i, d in near for name, w in weights[i]]
            if not pairs:
                _, i, _ = trees[on_skirt].find(at.data[v.index].vector if at is not None else v.co)
                pairs = weights[i]
            if skirt:
                pairs = shared_legs(pairs, LONG_SKIRT[0] + (LONG_SKIRT[1] - LONG_SKIRT[0])
                                    * pd.smoothstep(-0.06, 0.1, v.co.y - pd.J["l_hip"].y) if long else 0.0)
            elif hem is not None and ob.name.startswith("trousers"):  # under the skirt they move as it does: no thigh through it
                pairs = shared_legs(pairs, other=SKIRT_OTHER * pd.smoothstep(hem - 0.12, hem + 0.02, v.co.z))
            for name, w in pairs:
                group(name).add([v.index], w, "ADD")


# ---------------------------------------------------------------- the clips


def reset(rig):
    for pb in rig.pose.bones:
        pb.rotation_mode = "QUATERNION"
        pb.rotation_quaternion = (1, 0, 0, 0)
        pb.location = (0, 0, 0)
        pb.scale = (1, 1, 1)
    doll_body._update()


def rot_x(a):
    return Matrix.Rotation(a, 3, "X")


class Gait:
    """The rig's measures at rest: the hips, ankles, the feet's vectors, the legs' lengths."""

    def __init__(self, rig, robe=False):
        self.rig = rig
        self.reach = ROBE_REACH if robe else REACH
        self.off_pitch = OFF_PITCH * self.reach / REACH
        bones = rig.data.bones
        self.hip = {s: bones["upperleg01." + s].head_local.copy() for s in "LR"}
        self.ankle = {s: bones["foot." + s].head_local.copy() for s in "LR"}
        self.foot = {s: bones["foot." + s].tail_local - bones["foot." + s].head_local for s in "LR"}
        self.thigh = {s: bones["upperleg01." + s].length + bones["upperleg02." + s].length for s in "LR"}
        self.shin = {s: bones["lowerleg01." + s].length + bones["lowerleg02." + s].length for s in "LR"}
        self.root = bones["root"].head_local.copy()
        self.toes = {s: [b.name for b in bones if b.name.startswith("toe") and b.name.endswith("." + s)
                         and b.parent and b.parent.name == "foot." + s] for s in "LR"}
        s = "L"
        self.leg = self.thigh[s] + self.shin[s]
        self.drop_high = max(0.0, (self.hip[s].z - self.ankle[s].z) - 0.985 * self.leg)
        reach = self.reach
        self.drop_low = (self.hip[s].z - self.ankle[s].z) - math.sqrt((0.975 * self.leg) ** 2 - reach ** 2)

    def ankle_flat(self, s, y):
        a = self.ankle[s]
        return V((a.x * FEET_IN, a.y + y, a.z))

    def placed(self, s, y, pitch):
        """The ankle for the foot flat at `y` (forward -Y) turned by `pitch`: on the ball (heel up, > 0) or the heel
        (toes up, < 0)."""
        a = self.ankle_flat(s, y)
        fv = self.foot[s]
        if pitch > 0:  # the heel up, about the shoe's toe
            toe = V((a.x, a.y - SHOE["front"], SHOE["sole"]))
            return toe + rot_x(pitch) @ (a - toe)
        if pitch < 0:  # the toes up, about the shoe's heel
            heel = V((a.x, a.y + SHOE["back"], SHOE["sole"]))
            return heel + rot_x(pitch) @ (a - heel)
        return a

    def stance(self, s, u):
        """The ankle and the foot's pitch at u (0 to 1) of the stance."""
        y = -self.reach + 2 * self.reach * u
        if u < 0.14:
            pitch = STRIKE_PITCH * (1 - pd.smoothstep(0.0, 0.14, u))
        elif u > 0.62:
            pitch = self.off_pitch * pd.smoothstep(0.62, 1.0, u)
        else:
            pitch = 0.0
        return self.placed(s, y, pitch), pitch

    def foot_at(self, s, p):
        """Foot s at phase p of its cycle (0 the heel strike)."""
        p %= 1.0
        if p < STANCE:
            return self.stance(s, p / STANCE)
        w = (p - STANCE) / (1 - STANCE)
        a0, p0 = self.stance(s, 1.0)
        a1, p1 = self.stance(s, 0.0)
        e = 0.5 - 0.5 * math.cos(math.pi * w)
        a = a0.lerp(a1, e) + V((0, 0, LIFT * math.sin(math.pi * w)))
        pitch = p0 + (p1 - p0) * pd.smoothstep(0.0, 1.0, w)
        return a, pitch


def leg(rig, gait, s, ankle, pitch):
    """Two-bone solve: the thigh to the knee (bent forward), the shin to the ankle, the foot pitched, the toes flat."""
    hip = rig.pose.bones["upperleg01." + s].head.copy()
    l1, l2 = gait.thigh[s], gait.shin[s]
    d = ankle - hip
    dist = min(d.length, (l1 + l2) * 0.9999)
    u = d.normalized()
    a = (l1 * l1 - l2 * l2 + dist * dist) / (2 * dist)
    h = math.sqrt(max(0.0, l1 * l1 - a * a))
    fwd = V((0, -1, 0))
    pole = (fwd - u * fwd.dot(u)).normalized()
    knee = hip + u * a + pole * h
    end = hip + u * dist
    for b in ("upperleg01.", "upperleg02."):
        doll_body.aim(rig, b + s, knee - hip)
    for b in ("lowerleg01.", "lowerleg02."):
        doll_body.aim(rig, b + s, end - knee)
    doll_body.aim(rig, "foot." + s, rot_x(pitch) @ gait.foot[s])  # the toes with it: a shoe is stiff


def place_root(rig, gait, offset, yaw):
    pb = rig.pose.bones["root"]
    c = gait.root
    pb.matrix = Matrix.Translation(offset + c) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Translation(-c) @ pb.matrix
    doll_body._update()


def turn_bone(rig, name, axis, angle):
    doll_body.turn(rig, name, Matrix.Rotation(angle, 4, V(axis)))


def arm(rig, s, swing, bend, held=False, curl=0.45):
    """The arm down by the side swung forward by `swing` (radians), the elbow bent `bend` more; `held`: the
    forearm forward under a basket, "bowl": the open hand before the chest, its palm up."""
    sx = 1 if s == "L" else -1
    if held == "bowl":
        upper = V((sx * 0.2, -0.3, -1.0))
        fore = V((-sx * 0.55, -1.0, 0.35))
    elif held:
        upper = V((sx * 0.12, -0.12, -1.0))
        fore = V((-sx * 0.25, -1.0, 0.22))
    else:
        upper = V((sx * 0.13, -math.sin(swing), -math.cos(swing)))
        b = swing + math.radians(12) + bend
        fore = V((sx * 0.06, -math.sin(b), -math.cos(b)))
    for b in ("upperarm01.", "upperarm02."):
        doll_body.aim(rig, b + s, upper)
    for b in ("lowerarm01.", "lowerarm02.", "wrist."):
        doll_body.aim(rig, b + s, fore)
    # the palm towards the thigh: the thumb forward (a held arm's palm up, under the basket)
    thumb = rig.pose.bones["finger1-2." + s]
    if held == "bowl":
        doll_body.twist_for(rig, "lowerarm02." + s, lambda: sx * thumb.head.x)
        doll_body.curl(rig, s, 0.3)
        return
    doll_body.twist_for(rig, "lowerarm02." + s, (lambda: thumb.head.z) if held else (lambda: -thumb.head.y))
    close_hand(rig, s, curl)


def key_all(rig, frame):
    for pb in rig.pose.bones:
        pb.keyframe_insert("rotation_quaternion", frame=frame)
        pb.keyframe_insert("location", frame=frame)


def walk_pose(rig, gait, t, basket):
    reset(rig)
    bob = 0.5 + 0.5 * math.cos(4 * math.pi * t)  # 1 at the mid-stances (t 0, 0.5), 0 in the double supports
    drop = gait.drop_low + (gait.drop_high - gait.drop_low) * bob
    sway = 0.018 * math.cos(2 * math.pi * t)  # over the left foot at t 0
    yaw = -math.radians(4) * math.cos(2 * math.pi * (t - 0.7))  # the left hip forward at its heel strike
    place_root(rig, gait, V((sway, 0, -drop)), yaw)
    turn_bone(rig, "spine03", (0, 0, 1), -yaw * 1.6)  # the shoulders against the hips
    turn_bone(rig, "spine05", (1, 0, 0), math.radians(3))  # a little forward
    turn_bone(rig, "neck01", (0, 0, 1), yaw * 0.6)
    for s, shift in (("L", 0.3), ("R", 0.8)):
        ankle, pitch = gait.foot_at(s, t + shift)
        leg(rig, gait, s, ankle, pitch)
    for s, peak in (("L", 0.2), ("R", 0.7)):  # each arm forward with the other side's leg
        c = math.cos(2 * math.pi * (t - peak))
        arm(rig, s, ARM_SWING * c, math.radians(10) * max(0.0, c), held=s == "L" and basket)


def idle_pose(rig, gait, t, basket):
    reset(rig)
    w = math.sin(2 * math.pi * t)
    breath = math.sin(4 * math.pi * t)
    place_root(rig, gait, V((0.022 * w, 0.004 * breath, -0.018 - 0.004 * abs(w))), math.radians(2) * w)
    turn_bone(rig, "spine04", (1, 0, 0), math.radians(1.2) * breath)
    turn_bone(rig, "spine02", (1, 0, 0), -math.radians(1.0) * breath)
    turn_bone(rig, "neck02", (0, 0, 1), math.radians(14) * math.sin(2 * math.pi * t + 0.8) ** 3)
    turn_bone(rig, "head", (1, 0, 0), math.radians(3) * math.cos(2 * math.pi * t))
    for s in "LR":
        leg(rig, gait, s, gait.ankle_flat(s, 0.0) + V((0.03 if s == "L" else -0.03, 0, 0)), 0.0)
    for s in "LR":
        arm(rig, s, math.radians(3) * math.sin(2 * math.pi * t + (0 if s == "L" else 2.0)), 0.0,
            held=s == "L" and basket)


def ease(a, b, t):
    return pd.smoothstep(a, b, t)


def att_pose(rig, gait, t, basket):
    reset(rig)
    up = ease(0.0, 0.45, t) * (1 - ease(0.45, 0.62, t))  # 1 with the arm raised
    down = ease(0.45, 0.62, t) * (1 - ease(0.7, 1.0, t))  # 1 with the blow struck
    place_root(rig, gait, V((0, 0.01, -0.035)), math.radians(10) * up - math.radians(14) * down)
    turn_bone(rig, "spine03", (1, 0, 0), -math.radians(6) * up + math.radians(14) * down)
    turn_bone(rig, "neck01", (1, 0, 0), math.radians(4) * up - math.radians(8) * down)
    leg(rig, gait, "L", gait.ankle_flat("L", -0.16), 0.0)
    leg(rig, gait, "R", gait.ankle_flat("R", 0.14), 0.0)
    swing = math.radians(8) + math.radians(150) * up + math.radians(45) * down
    arm(rig, "R", swing, math.radians(70) * up, curl=FIST)
    arm(rig, "L", math.radians(20) * (up + down), math.radians(40), held=basket)


def lunge(rig, gait, back, out):
    """The stance of a thrust of the right hand: the body turned away (`back`), then into it (`out`), the left foot ahead."""
    place_root(rig, gait, V((0, 0.03 * back - 0.07 * out, -0.045)), -math.radians(14) * back + math.radians(16) * out)
    turn_bone(rig, "spine03", (0, 0, 1), -math.radians(10) * back + math.radians(14) * out)
    turn_bone(rig, "spine03", (1, 0, 0), math.radians(4) * back + math.radians(10) * out)
    turn_bone(rig, "neck01", (0, 0, 1), math.radians(18) * back - math.radians(22) * out)  # the eyes stay on the enemy
    leg(rig, gait, "L", gait.ankle_flat("L", -0.2), 0.0)
    leg(rig, gait, "R", gait.ankle_flat("R", 0.16), 0.0)


def thrust_times(t):
    """How far the arm is drawn back and thrust out (0 to 1 each): out at the axe's blow."""
    out = ease(0.42, 0.56, t) * (1 - ease(0.64, 0.95, t))
    return ease(0.0, 0.34, t) * (1 - ease(0.42, 0.56, t)), out


def stab_pose(rig, gait, t, basket):
    """A short thrust of the knife from the hip, at the belly (plan villager-hands)."""
    reset(rig)
    back, out = thrust_times(t)
    lunge(rig, gait, back, out)
    upper = V((-0.25, 0.1, -1.0)).lerp(V((-0.3, 0.8, -0.75)), back).lerp(V((-0.02, -1.0, -0.6)), out)
    fore = V((-0.05, -1.0, -0.15)).lerp(V((0.0, -1.0, -0.3)), back).lerp(V((0.12, -1.0, 0.12)), out)
    aim_arm(rig, "R", upper, fore, curl=FIST)
    arm(rig, "L", math.radians(25), math.radians(45), held=basket)


def punch_pose(rig, gait, t, basket):
    """A blow with the bare right fist, the left one before the chest (plan villager-hands)."""
    reset(rig)
    back, out = thrust_times(t)
    lunge(rig, gait, back, out)
    upper = V((-0.3, 0.1, -1.0)).lerp(V((-0.45, 0.75, -0.7)), back).lerp(V((0.05, -1.0, -0.08)), out)
    fore = V((0.1, -1.0, 0.7)).lerp(V((0.1, -1.0, 0.45)), back).lerp(V((0.2, -1.0, 0.1)), out)
    aim_arm(rig, "R", upper, fore, curl=CLENCH)
    if basket:
        arm(rig, "L", 0.0, 0.0, held=basket)
    else:
        aim_arm(rig, "L", V((0.25, -0.35, -1.0)), V((-0.35, -1.0, 0.75)), curl=CLENCH)


def die_pose(rig, gait, t, basket):
    reset(rig)
    knees = ease(0.0, 0.25, t) * (1 - ease(0.25, 0.5, t))  # the blow: a stagger, the knees give
    fall = ease(0.15, 0.85, t) ** 1.6  # then on its back, faster as it goes
    place_root(rig, gait, V((0, 0.04 * knees, -0.05 * knees)), 0.0)
    if fall <= 0.0:
        for s in "LR":
            leg(rig, gait, s, gait.ankle_flat(s, 0.0), 0.0)
    # the whole body turned back about the heels, lifted by its back's depth as it lands
    pb = rig.pose.bones["root"]
    heel = V((0, 0.12, 0))
    a = -math.radians(90) * fall
    pb.matrix = (Matrix.Translation(heel + V((0, 0, 0.12 * fall))) @ Matrix.Rotation(a, 4, "X")
                 @ Matrix.Translation(-heel) @ pb.matrix)
    doll_body._update()
    turn_bone(rig, "spine04", (1, 0, 0), -math.radians(12) * (knees + fall * 0.5))
    turn_bone(rig, "head", (1, 0, 0), -math.radians(20) * fall)
    for s in "LR":
        arm(rig, s, math.radians(25) * knees + math.radians(70) * fall, math.radians(25), held=s == "L" and basket)


def close_hand(rig, s, amount):
    """doll_body.curl, and from a fist on the thumb laid over the fingers: its root turned the way that brings its tip
    nearest the middle finger."""
    doll_body.curl(rig, s, amount)
    if amount < 0.8:
        return
    b = rig.pose.bones

    def off():
        return (b["finger1-3." + s].tail - b["finger3-2." + s].head.lerp(b["finger2-2." + s].tail, 0.5)).length
    for name, step in (("finger1-1.", 0.15), ("finger1-2.", 0.15), ("finger1-1.", 0.1)):
        for _ in range(4):
            tries = []
            for axis in (b[name + s].x_axis.normalized(), b[name + s].z_axis.normalized()):
                for sign in (1, -1):
                    doll_body.turn(rig, name + s, Matrix.Rotation(sign * step, 4, axis))
                    tries.append((off(), sign, axis))
                    doll_body.turn(rig, name + s, Matrix.Rotation(-sign * step, 4, axis))
            best = min(tries, key=lambda q: q[0])
            if best[0] >= off() or off() < 0.022:  # the thumb's and the finger's own thickness
                break
            doll_body.turn(rig, name + s, Matrix.Rotation(best[1] * step, 4, best[2]))


FIST, CLENCH = 1.05, 1.35  # the fingers' curl (radians a joint) round a haft, and on nothing


def aim_arm(rig, s, upper, fore, curl=0.9):
    for b in ("upperarm01.", "upperarm02."):
        doll_body.aim(rig, b + s, upper)
    for b in ("lowerarm01.", "lowerarm02.", "wrist."):
        doll_body.aim(rig, b + s, fore)
    thumb = rig.pose.bones["finger1-2." + s]
    doll_body.twist_for(rig, "lowerarm02." + s, lambda: thumb.head.z)  # a fist round something upright
    close_hand(rig, s, curl)


BOW_UP = V((0.1, -1.0, 0.03))  # the left arm with the bow up, at the target


def shot_pose(rig, gait, t, basket):
    reset(rig)
    up = ease(0.0, 0.22, t) * (1 - ease(0.82, 1.0, t))  # the bow raised
    draw = ease(0.2, 0.5, t) if t < SHOT_LOOSE else 0.35 * (1 - ease(SHOT_LOOSE, 1.0, t))  # the string's hand back
    place_root(rig, gait, V((0, 0.0, -0.03)), -math.radians(25) * up)
    turn_bone(rig, "spine03", (0, 0, 1), -math.radians(28) * up)  # the left shoulder at the target
    turn_bone(rig, "neck01", (0, 0, 1), math.radians(40) * up)  # the face to it
    leg(rig, gait, "L", gait.ankle_flat("L", -0.17), 0.0)
    leg(rig, gait, "R", gait.ankle_flat("R", 0.15), 0.0)
    down = V((0.13, -0.05, -1.0))
    aim_arm(rig, "L", down.lerp(BOW_UP, up), V((0.06, -0.25, -1.0)).lerp(BOW_UP, up))
    near_u, near_f = V((0.2, -0.85, -0.25)), V((0.75, -0.8, 0.2))  # at the string, the bow at rest
    back_u, back_f = V((-0.75, 0.45, 0.0)), V((0.62, -0.78, 0.12))  # drawn to the cheek
    rest_u, rest_f = V((-0.13, -0.05, -1.0)), V((-0.06, -0.25, -1.0))
    aim_arm(rig, "R", rest_u.lerp(near_u.lerp(back_u, draw), up), rest_f.lerp(near_f.lerp(back_f, draw), up))


# ---------------------------------------------------------------- a guard's gear (plan village-guards)


def add_axe_bone(rig):
    """AXE_BONE under the root, at the right hip: skin_to_rig weighs the axe wholly to it."""
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")
    b = rig.data.edit_bones.new(AXE_BONE)
    b.head, b.tail = V((-0.2, 0, 1.0)), V((-0.2, 0, 1.1))
    b.parent = rig.data.edit_bones["root"]
    bpy.ops.object.mode_set(mode="OBJECT")


def to_rest(rig, bone, objs):
    """Objects placed by the bone's pose now, moved so the bone at rest carries them."""
    pb = rig.pose.bones[bone]
    back = pb.bone.matrix_local @ pb.matrix.inverted()
    for o in objs:
        o.data.transform(back)


def guard_gear(rig, gait):
    """The bow in the left hand, the axe at the belt: the objects by the bone that carries them, and where AXE_BONE
    goes for the axe to lie in the right hand (relative to the wrist's pose)."""
    rigid = {}
    reset(rig)
    shot_pose(rig, gait, 0.55, False)
    fist = fist_of(rig, "L")
    model, length, _ = pd.RANGED["bow"]
    length *= 1.3
    bow = pd.weapon_objects(model, length, "bow")
    turn = Matrix.Rotation(math.radians(float(os.environ.get("BOW_TURN", "0"))), 4, "Z")
    # the stave's middle in the fist, not the string: at half height the side farther from where the tips are
    pts = [v.co for o in bow for v in o.data.vertices]
    tips = [p.x for p in pts if min(p.z, length - p.z) < 0.05]
    tip = sum(tips) / len(tips)
    middle = max((p.x for p in pts if abs(p.z - length / 2) < 0.06), key=lambda x: abs(x - tip))
    middle -= math.copysign(0.012, middle - tip)  # half the stave's depth
    for o in bow:
        o.data.transform(Matrix.Translation(fist - V((0, 0, length / 2))) @ turn @ Matrix.Translation(V((-middle, 0, 0))))
        rigid[o] = "wrist.L"
    to_rest(rig, "wrist.L", bow)
    axe = pd.weapon_objects("axe", 0.6, "axe")
    # the belt: the haft down the right hip, the head at the belt, its edge back
    belt = (Matrix.Translation(V((-0.215, 0.0, 0.5))) @ Matrix.Rotation(math.radians(-8), 4, "Y")
            @ Matrix.Rotation(math.radians(-90), 4, "Z"))
    for o in axe:
        o.data.transform(belt)
        rigid[o] = AXE_BONE
    reset(rig)
    aim_arm(rig, "R", V((-0.1, -0.5, -0.8)), V((0.0, -1.0, 0.0)))
    fist = fist_of(rig, "R")
    hand = Matrix.Translation(fist) @ Matrix.Rotation(math.radians(90), 4, "Z") @ Matrix.Translation(V((0, 0, -0.12)))
    rest = rig.data.bones[AXE_BONE].matrix_local
    grip = rig.pose.bones["wrist.R"].matrix.inverted() @ hand @ belt.inverted() @ rest
    reset(rig)
    return rigid, grip


def with_axe(pose_fn, grip, in_hand):
    """pose_fn, then the axe: in the right hand, or at the belt (it goes with the hips)."""
    def posed(rig, gait, t, basket):
        pose_fn(rig, gait, t, basket)
        if pose_fn is not shot_pose:
            doll_body.curl(rig, "L", 0.45)  # closed on the bow: the left fingers are folded as the walk has them
        pb = rig.pose.bones[AXE_BONE]
        if in_hand:
            pb.matrix = rig.pose.bones["wrist.R"].matrix @ grip
        doll_body._update()
    return posed


# ---------------------------------------------------------------- a villager's knife (plan villager-hands)

KNIFE, KNIFE_GRIP = 0.27, 0.05  # metres: its length, the fist's middle from the handle's end
GEAR = "gear_apart"  # the vertex group of what is baked apart from the body, or its picture lands on the clothes too


def knife_part(rig, gait, objs):
    """The knife in its sheath at the right hip: the objects by their bone, and where AXE_BONE goes (relative to the
    wrist's pose) for the knife to lie in the right hand."""
    def hip(z):  # the clothes' surface beside the hip at height z
        near = [v.co.x for o in objs for v in o.data.vertices
                if abs(v.co.z - z) < 0.025 and abs(v.co.y - y) < 0.05 and -0.34 < v.co.x < -0.05]
        return min(near) if near else -0.19
    y = 0.02
    mouth, low = V((0, y, 0.96)), V((0, y, 0.80))
    mouth.x, low.x = hip(0.96) - 0.012, hip(0.80) - 0.012
    low.x = min(low.x, mouth.x + 0.03)
    up = (mouth - low).normalized()
    belt = Matrix.Translation(mouth) @ UP.rotation_difference(up).to_matrix().to_4x4() @ Matrix.Rotation(
        math.radians(90), 4, "Z") @ Matrix.Rotation(math.pi, 4, "X") @ Matrix.Translation(V((0, 0, -0.095 * KNIFE / 0.3)))
    knife = pd.weapon_objects("kitchen_knife", KNIFE, "kitchen_knife")
    for o in knife:
        o.data.transform(belt)
    # the sheath: a flat leather tube a little wider than the blade, a loop up to the belt
    leather = pd.leather_dark()
    bm = bmesh.new()
    n, rows = 10, []
    for z, w, d in ((0.004, 0.019, 0.0085), (-0.01, 0.018, 0.008), (-0.09, 0.015, 0.007), (-0.15, 0.011, 0.006), (-0.178, 0.004, 0.004)):
        rows.append([bm.verts.new(V((d * math.cos(2 * math.pi * k / n), w * math.sin(2 * math.pi * k / n), z))) for k in range(n)])
    for r0, r1 in zip(rows, rows[1:]):
        for k in range(n):
            bm.faces.new((r0[k], r1[k], r1[(k + 1) % n], r0[(k + 1) % n]))
    bm.faces.new(rows[0])
    bm.faces.new(rows[-1][::-1])
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(V((0.007, 0.0, 0.025))) @ Matrix.Diagonal(V((0.004, 0.014, 0.07, 1))))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new("sheath")
    bm.to_mesh(me)
    bm.free()
    sheath = bpy.data.objects.new("sheath", me)
    bpy.context.scene.collection.objects.link(sheath)
    me.materials.append(leather)
    me.transform(Matrix.Translation(mouth) @ UP.rotation_difference(up).to_matrix().to_4x4())
    for poly in me.polygons:
        poly.use_smooth = True
    rigid = {o: AXE_BONE for o in knife}
    rigid[sheath] = "root"
    # in the fist: along the line from the little finger to the forefinger, tipped towards where the forearm points
    reset(rig)
    aim_arm(rig, "R", V((-0.1, -0.5, -0.8)), V((0.0, -1.0, 0.0)), curl=FIST)
    b = rig.pose.bones
    across = (b["finger2-1.R"].head - b["finger5-1.R"].head).normalized()
    ahead = (b["lowerarm02.R"].tail - b["lowerarm02.R"].head).normalized()
    way = (across + ahead * 1.3).normalized()
    edge = (ahead - way * ahead.dot(way)).normalized()
    turn = Matrix((edge, way.cross(edge), way)).transposed().to_4x4()
    hand = Matrix.Translation(fist_of(rig, "R")) @ turn @ Matrix.Translation(V((0, 0, -KNIFE_GRIP)))
    grip = b["wrist.R"].matrix.inverted() @ hand @ belt.inverted() @ rig.data.bones[AXE_BONE].matrix_local
    reset(rig)
    return rigid, grip


def with_knife(pose_fn, grip, in_hand):
    """pose_fn, the knife in its sheath or in the right hand."""
    def posed(rig, gait, t, basket):
        pose_fn(rig, gait, t, basket)
        if in_hand:
            rig.pose.bones[AXE_BONE].matrix = rig.pose.bones["wrist.R"].matrix @ grip
        doll_body._update()
    return posed


def shift_apart(ob, k):
    """Moves the vertices of each group GEAR* up by its own distance, `k` (1 or -1) times."""
    names = sorted(g.name for g in ob.vertex_groups if g.name.startswith(GEAR))
    far = {ob.vertex_groups[n].index: k * 3.0 * (1 + i) for i, n in enumerate(names)}
    for v in ob.data.vertices:
        v.co.z += sum(far[e.group] for e in v.groups if e.group in far and e.weight > 0.5)
    ob.data.update()


# ---------------------------------------------------------------- a spearman's gear: a Leitis' (plan leitis-guards), the
# Order's man-at-arms' (plan order-commander)

SPEAR, SPEAR_GRIP = 2.1, 1.14  # metres: its length, the fist's place from its butt


def shield_arm(rig):
    aim_arm(rig, "L", V((0.25, -0.2, -1.0)), V((-0.6, -0.8, -0.05)))


def spear_arm(rig, back=0.0, out=0.0):
    """The right arm with the spear upright; drawn `back`, thrust `out` (0 to 1)."""
    upper = V((-0.2, 0.05, -1.0)).lerp(V((-0.25, 0.75, -0.65)), back).lerp(V((-0.05, -0.85, -0.5)), out)
    fore = V((-0.12, -1.0, -0.12)).lerp(V((-0.05, -1.0, -0.35)), back).lerp(V((0.05, -1.0, 0.12)), out)
    aim_arm(rig, "R", upper, fore)


def fist_of(rig, s):
    """The middle of what the closed hand holds: between the knuckles and the fingers' last joints."""
    b = rig.pose.bones
    return sum((b["finger%d-%d.%s" % (f, j, s)].head for f in (2, 3, 4, 5) for j in (1, 3)), V()) / 8


def place_spear(rig, way, lift=0.0, floor=None):
    """AXE_BONE so the spear lies in the right fist along `way`, `lift` metres up it; not below `floor`."""
    pb, way = rig.pose.bones[AXE_BONE], way.normalized()
    at = fist_of(rig, "R") + way * lift
    if floor is not None:
        at.z = max(floor, at.z)
    rest = pb.bone.matrix_local
    pb.matrix = Matrix.Translation(at) @ V((0, 0, 1)).rotation_difference(way).to_matrix().to_4x4() @ Matrix.Translation(
        -rest.translation) @ rest
    doll_body._update()


UP = V((0, 0, 1))


def leitis_pose(pose_fn):
    """pose_fn's legs and trunk, the arms with the shield and the spear."""
    def posed(rig, gait, t, basket):
        pose_fn(rig, gait, t, basket)
        shield_arm(rig)
        if pose_fn is att_pose:
            level = ease(0.0, 0.25, t) * (1 - ease(0.75, 1.0, t))
            out = ease(0.42, 0.58, t) * (1 - ease(0.66, 0.9, t))
            spear_arm(rig, level * (1 - out), out)
            doll_body._update()
            place_spear(rig, UP.lerp(V((0.03, -1.0, 0.04)), level), lift=0.35 * level)
        elif pose_fn is die_pose:
            die_pose(rig, gait, t, basket)
            place_spear(rig, UP.lerp(V((-0.35, -1.0, 0.0)), ease(0.1, 0.8, t)), floor=0.05)
        else:
            spear_arm(rig)
            doll_body._update()
            place_spear(rig, V((0.0, -0.05, 1.0)), lift=0.1 if pose_fn is walk_pose else 0.0)
    return posed


def spear_gear(rig, gait, board):
    """The shield (`board(at, coarse)`: paper_doll's) on the left forearm; the spear on AXE_BONE."""
    rigid = {}
    reset(rig)
    shield_arm(rig)
    doll_body._update()
    fore = rig.pose.bones["lowerarm02.L"]
    turn = math.radians(38)
    ahead = V((math.sin(turn), -math.cos(turn), 0))
    middle = fore.head.lerp(fore.tail, 0.5) + V((0, 0, -0.12))
    reach = max((q - middle).dot(ahead) for f in range(1, 6) for q in [rig.pose.bones[f"finger{f}-2.L"].head])
    at = Matrix.Translation(middle + ahead * (reach + 0.08)) @ Matrix.Rotation(turn, 4, "Z") @ Matrix.Scale(1.3, 4)
    fine, coarse = board(at), board(at, coarse=True)  # collapsing the thin board tears it
    for o in fine:
        o["high_only"] = True
    for o in coarse:
        o["low_only"] = True
    shield = fine + coarse
    for o in shield:
        rigid[o] = "lowerarm02.L"
    to_rest(rig, "lowerarm02.L", shield)
    rest = rig.data.bones[AXE_BONE].matrix_local.translation
    for o in pd.weapon_objects("leitis_spear", SPEAR, "leitis_spear"):
        o.data.transform(Matrix.Translation(rest - V((0, 0, SPEAR_GRIP))))
        rigid[o] = AXE_BONE
    reset(rig)
    return rigid, None


GUARD_GEAR = {"fur": guard_gear,  # a ROSTER row's `guard`
              "leitis": lambda rig, gait: spear_gear(rig, gait, pd.leitis_shield),
              "order": lambda rig, gait: spear_gear(rig, gait, pd.order_shield),
              "druzhina": lambda rig, gait: spear_gear(rig, gait, pd.druzhina_shield)}
SPEARMEN = ("leitis", "order", "druzhina")


def make_clip(rig, gait, name, frames, pose_fn, basket, loop=True):
    """A loop's key `frames` is its key 0 (frames 0..N-1 exported); a one-shot's last key is its last frame."""
    action = bpy.data.actions.new(name)
    rig.animation_data_create()
    rig.animation_data.action = action
    for f in range(frames + 1 if loop else frames):
        pose_fn(rig, gait, (f % frames) / frames if loop else f / (frames - 1), basket)
        key_all(rig, f)
    return action


# ---------------------------------------------------------------- the basket


def basket_part(rig):
    """A woven basket hanging on the held left forearm (posed for the first frame), built in the forearm's rest
    frame so the bone carries it rigidly."""
    pb = rig.pose.bones["lowerarm02.L"]
    el, wr = pb.head.copy(), pb.tail.copy()
    grip = el.lerp(wr, 0.25)
    wicker = pd.material("wicker", pd.srgb(150, 112, 66), rough=0.8, noise=0.35, scale=40, bump=0.4,
                         stripes=("Z", 60.0, 0.25))
    bm = bmesh.new()
    top = grip - V((0, 0, 0.17))
    centre = top - V((0, 0, 0.08))
    bmesh.ops.create_cone(bm, cap_ends=True, segments=14, radius1=0.11, radius2=0.15, depth=0.16,
                          matrix=Matrix.Translation(centre))
    me = bpy.data.meshes.new("basket")
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new("basket", me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(wicker)
    p = pd.Parts()
    p.torus(V((top.x, top.y, (top.z + grip.z) / 2 + 0.01)), 0.085, 0.009, rot=Matrix.Rotation(math.pi / 2, 4, "Y")
            @ Matrix.Rotation(0.0, 4, "Z"), seg=20)
    handle = p.obj("basket_handle", wicker)
    for o in (ob, handle):
        for poly in o.data.polygons:
            poly.use_smooth = True
    # posed world -> the bone's rest
    posed = rig.matrix_world @ pb.matrix
    rest = rig.matrix_world @ pb.bone.matrix_local
    back = rest @ posed.inverted()
    for o in (ob, handle):
        o.data.transform(back)
    return [ob, handle]


BOWL_R = 0.088  # metres: the bowl's radius at its rim


def bowl_part(rig):
    """A shallow wooden bowl standing on AXE_BONE's rest (plan vaidila-walker): `with_bowl` carries it, level."""
    wood = pd.material("bowl_wood", pd.srgb(140, 92, 50), rough=0.6, noise=0.35, scale=45, bump=0.2,
                       stripes=("Z", 90.0, 0.2))
    inside = pd.material("bowl_milk", pd.srgb(150, 62, 34), rough=0.35, noise=0.1, scale=60)
    rest = rig.data.bones[AXE_BONE].matrix_local.translation
    out = []
    for name, mat, prof in (
            ("bowl", wood, ((0.035, 0.0), (0.045, 0.002), (0.074, 0.018), (BOWL_R, 0.045), (BOWL_R - 0.004, 0.05),
                            (BOWL_R - 0.012, 0.047), (BOWL_R - 0.02, 0.032))),
            ("bowl_filling", inside, ((BOWL_R - 0.017, 0.034), (0.03, 0.035)))):
        bm = bmesh.new()
        n = 18
        rows = [[bm.verts.new(rest + V((r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n), z)))
                 for k in range(n)] for r, z in prof]
        for r0, r1 in zip(rows, rows[1:]):
            for k in range(n):
                bm.faces.new((r0[k], r0[(k + 1) % n], r1[(k + 1) % n], r1[k]))
        bm.faces.new(rows[0][::-1] if name == "bowl" else rows[-1])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        me = bpy.data.meshes.new(name)
        bm.to_mesh(me)
        bm.free()
        if name == "bowl_filling" and sum(p.normal.z for p in me.polygons) < 0:
            me.flip_normals()
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        me.materials.append(mat)
        out.append(ob)
    return out


def with_bowl(pose_fn):
    """pose_fn, then the bowl level on the left palm; let go in "die", it lies by the body."""
    def posed(rig, gait, t, basket):
        pose_fn(rig, gait, t, basket)
        b = rig.pose.bones
        knuckles = sum((b["finger%d-1.L" % f].head for f in (2, 3, 4, 5)), V()) / 4
        at = b["wrist.L"].head.lerp(knuckles, 0.85) + V((0, 0, 0.034))
        turn = Matrix.Identity(4)
        if pose_fn is die_pose:
            drop = ease(0.1, 0.45, t)
            at = at.lerp(V((0.42, -0.35, 0.06)), drop)
            turn = Matrix.Rotation(math.radians(140) * drop, 4, "X")
        pb = b[AXE_BONE]
        rest = pb.bone.matrix_local
        pb.matrix = Matrix.Translation(at) @ turn @ Matrix.Translation(-rest.translation) @ rest
        doll_body._update()
    return posed


# ---------------------------------------------------------------- build


def join_all(objs, name):
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = name
    return ob


def trim(objs, name, drop):
    """Deletes the vertices of the object `name` where drop(co)."""
    ob = next(o for o in objs if o.name == name)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if drop(v.co)], context="VERTS")
    bm.to_mesh(ob.data)
    bm.free()


def belt_over(objs):
    """The guard's belt as one band round the coat at its height: paper_doll's follows the body, and the coat's sides cover
    it."""
    old = next((o for o in objs if o.name.startswith("guard_belt")), None)
    if not old:
        return
    z0, z1, n = 0.965, 1.035, 48
    coat = [v.co for o in objs if o is not old and not o.name.startswith(("skin", "trousers", "shoes"))
            for v in o.data.vertices if z0 - 0.02 < v.co.z < z1 + 0.02 and abs(v.co.x) < 0.32]
    cy = (min(c.y for c in coat) + max(c.y for c in coat)) / 2
    far = [0.0] * n
    for c in coat:
        k = int(math.atan2(c.y - cy, c.x) / (2 * math.pi) * n) % n
        for j in (k, (k + 1) % n):
            far[j] = max(far[j], math.hypot(c.x, c.y - cy))
    far = [f or max(far[k - 1], far[(k + 1) % n]) for k, f in enumerate(far)]
    far = [max(f, (far[k - 1] + f + far[(k + 1) % n]) / 3) for k, f in enumerate(far)]
    bm = bmesh.new()
    rows = []
    for z, out in ((z0, 0.0), (z0 + 0.004, 0.012), (z1 - 0.004, 0.012), (z1, 0.0)):  # its edges on the coat
        rows.append([bm.verts.new(V(((r + out) * math.cos(2 * math.pi * k / n), cy + (r + out) * math.sin(2 * math.pi * k / n), z)))
                     for k, r in enumerate(far)])
    for r0, r1 in zip(rows, rows[1:]):
        for k in range(n):
            bm.faces.new((r0[k], r0[(k + 1) % n], r1[(k + 1) % n], r1[k])).smooth = True
    me = bpy.data.meshes.new("guard_belt")
    bm.to_mesh(me)
    bm.free()
    for m in old.data.materials:
        me.materials.append(m)
    objs.remove(old)
    bpy.data.objects.remove(old)
    ob = bpy.data.objects.new("guard_belt", me)
    bpy.context.scene.collection.objects.link(ob)
    objs.append(ob)


def tuck_trousers(objs):
    """The trousers drawn in a little under a tunic's hem: collapsed, the two would cut through each other there."""
    hems = [v.co.z for o in objs if o.name.startswith("tunic_skirt") for v in o.data.vertices]
    for o in objs:
        if hems and o.name.startswith("trousers"):
            for v, n in [(v, v.normal.copy()) for v in o.data.vertices]:
                v.co -= n * 0.014 * pd.smoothstep(min(hems) - 0.03, min(hems) + 0.05, v.co.z)


def bare_under(skin, covered):
    """Deletes the skin's faces whose vertices all lie under the headdress (doll_cloth.tuck's `covered`)."""
    bm = bmesh.new()
    bm.from_mesh(skin.data)
    bm.verts.ensure_lookup_table()
    under = [f for f in bm.faces if all(v.index in covered for v in f.verts)]
    bmesh.ops.delete(bm, geom=under, context="FACES")
    bm.to_mesh(skin.data)
    bm.free()


def measure_shoes(objs, ankle):
    """SHOE from the left shoe (x > 0): its lowest point, and how far its heel and toe reach from the ankle."""
    shoes = next((o for o in objs if o.name.startswith("shoes")), None) or next(o for o in objs if o.name.startswith("skin"))
    pts = [v.co for v in shoes.data.vertices if v.co.x > 0 and v.co.z < 0.14]
    SHOE["sole"] = min(p.z for p in pts)
    SHOE["back"] = max(p.y for p in pts) - ankle.y
    SHOE["front"] = ankle.y - min(p.y for p in pts)
    print("SHOE", {k: round(x, 3) for k, x in SHOE.items()})


def uv_into(ob, u0, v0, w, h, name=None):
    """The object's active UVs (each wrapped into 0..1) moved into the rectangle at (u0, v0), w by h; the layer named
    `name` (the low model's: the join keeps one map)."""
    uv = ob.data.uv_layers.active
    if name:
        uv.name = name
    for d in uv.data:
        u, vv = d.uv
        if not (0.0 <= u <= 1.0 and 0.0 <= vv <= 1.0):
            u, vv = u % 1.0, vv % 1.0
        d.uv = (u0 + u * w, v0 + vv * h)


def decimate(ob, verts, face_group):
    for _ in range(6):  # the protected face keeps a share: again until the whole is small enough
        if len(ob.data.vertices) <= verts * 1.04:
            break
        m = ob.modifiers.new("decimate", "DECIMATE")
        m.decimate_type = "COLLAPSE"
        m.ratio = min(1.0, verts / max(1, len(ob.data.vertices)))
        if face_group:
            m.vertex_group = face_group
            m.vertex_group_factor = 4.0
            m.invert_vertex_group = True
        m.use_collapse_triangulate = True
        pd.apply_mods(ob)
        print("DECIMATE", len(ob.data.vertices))


def tris_of(ob):
    return sum(len(p.vertices) - 2 for p in ob.data.polygons)


def hand_share(ob):
    """Per vertex how much of it a hand's bones move (the rig's, by its vertex groups)."""
    of = {g.index for g in ob.vertex_groups if g.name.startswith(("wrist.", "finger", "metacarpal"))}
    return [sum(e.weight for e in v.groups if e.group in of) for v in ob.data.vertices]


def collapse_to(ob, tris, group, invert):
    """Collapses the mesh to about `tris` triangles; a vertex with the group's weight 0 (`invert`: 1) is left alone, one
    between gives way later than the others."""
    for _ in range(8):
        now = tris_of(ob)
        if now <= tris * 1.02:
            break
        m = ob.modifiers.new("decimate", "DECIMATE")
        m.decimate_type = "COLLAPSE"
        m.ratio = tris / now
        m.vertex_group = group
        m.vertex_group_factor = 4.0
        m.invert_vertex_group = invert
        m.use_collapse_triangulate = True
        pd.apply_mods(ob)
        print("COLLAPSE", group, now, "->", tris_of(ob))
        if tris_of(ob) > now * 0.995:
            break


def group_weights(ob, name):
    g = ob.vertex_groups[name].index
    return [sum(e.weight for e in v.groups if e.group == g) for v in ob.data.vertices]


def part_tris(ob, part):
    on = [w > 0.0 for w in group_weights(ob, "part_" + part)]
    return sum(len(p.vertices) - 2 for p in ob.data.polygons if any(on[i] for i in p.vertices))


def mark_parts(ob, eyes, neck, prop):
    """The groups part_* (PART_TRIS) on one object, before the join: the vertices a part's collapse may take, the face
    later than the rest of the head (FACE_KEEP)."""
    groups = {p: ob.vertex_groups.new(name="part_" + p) for p in PART_TRIS}
    hands = hand_share(ob) if ob.name.startswith("skin") else None
    if ob.name.startswith("guard_belt"):  # in no group, kept whole: collapsed it would sink into the coat
        return
    for v in ob.data.vertices:
        if prop:
            part, w = "gear", 1.0
        elif hands and hands[v.index] > 0.5:
            part, w = "hand", 1.0
        elif v.co.z > neck:
            face = (v.co - eyes).length < 0.12 and v.co.y < eyes.y + 0.04
            part, w = "head", 1.0 - FACE_KEEP if face else 1.0
        else:
            part, w = "cloth", 1.0
        groups[part].add([v.index], w, "REPLACE")


def collapse_to(ob, tris, group):
    """Collapses the mesh to about `tris` triangles; a vertex outside the group is left alone, one of a low weight gives
    way later than the others."""
    for _ in range(8):
        now = tris_of(ob)
        if now <= tris * 1.01:
            break
        m = ob.modifiers.new("decimate", "DECIMATE")
        m.decimate_type = "COLLAPSE"
        m.ratio = tris / now
        m.vertex_group = group
        m.vertex_group_factor = 4.0
        m.use_collapse_triangulate = True
        pd.apply_mods(ob)
        if tris_of(ob) > now * 0.995:
            break


def decimate_person(ob, budget):
    """The joined figure part by part to `budget` ({part: triangles}), each with the others left alone: even detail. A part
    with fewer stays as it is."""
    for part, tris in budget.items():
        now = part_tris(ob, part)
        if now > tris:
            collapse_to(ob, tris_of(ob) - now + tris, "part_" + part)
        print("PART %s %d -> %d" % (part, now, part_tris(ob, part)))


def strand_caps(face, head):
    """The shells that carry a strand haircut (doll_strands) in the model: the blades themselves, tens of thousands, are
    only baked. One with some body for the model (its edge must not stand out as a cap's); a thin one to bake under the blades, for a
    thick one would bury them."""
    spec = face["strands"]
    thick = max(0.003, 0.25 * spec.get("lift", 0.35) * spec["top"])
    mat = pd.material("hair_" + face["hair"], pd.hexc(face["hair"]), rough=0.85, stripes=("X", 160.0, 0.22), bump=0.2)
    caps = [pd.scalp(head, "hair", mat, spec["line"], grow=0.001, thick=t) for t in (thick, 0.0005)]
    caps[0]["unbaked"] = True
    caps[1]["high_only"] = True
    return caps


def bake(high, low, path, size, samples, tiles=()):
    """The high figure's albedo times AO onto the low one's UVs (selected to active), saved RGB; with `tiles` (the hair
    cards', doll_hair.tile) RGBA, the tiles side by side in the top strip (CARD_STRIP), the body opaque."""
    import numpy as np

    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.world.light_settings.distance = 0.12
    mat = bpy.data.materials.new("villager_baked")
    nt = mat.node_tree
    node = nt.nodes.new("ShaderNodeTexImage")
    nt.nodes.active = node
    low.data.materials.clear()
    low.data.materials.append(mat)
    images = {}
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    high.select_set(True)
    low.select_set(True)
    bpy.context.view_layer.objects.active = low
    for kind in ("DIFFUSE", "AO"):
        img = bpy.data.images.new("bake_" + kind, size, size, alpha=False)
        node.image = img
        kw = {"pass_filter": {"COLOR"}} if kind == "DIFFUSE" else {}
        bpy.ops.object.bake(type=kind, margin=8, use_clear=True, use_selected_to_active=True, cage_extrusion=0.04,
                            max_ray_distance=0.09, **kw)
        images[kind] = np.array(img.pixels[:]).reshape(-1, 4)
    out = images["DIFFUSE"].copy()
    out[:, :3] = out[:, :3] * (0.5 + 0.5 * images["AO"][:, :1])
    out[:, 3] = 1.0
    if tiles:
        grid = out.reshape(size, size, 4)  # rows bottom first: the strip is the last rows
        for k, t in enumerate(tiles):
            n = len(t)
            grid[size - n:, k * n:(k + 1) * n] = t
    tex = bpy.data.images.new("villager_tex", size, size, alpha=bool(tiles))
    tex.pixels = out.ravel().tolist()
    import common  # noqa: PLC0415

    tex.filepath_raw = common.placed(path)
    tex.file_format = "PNG"
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tex.save()
    node.image = tex
    nt.links.new(node.outputs["Color"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    print("baked", path)


# The joints of the .glb: the bones the clips move (ancestor-closed); every other bone holds still against one of
# these in every frame.
KEEP_BONES = ["root", "spine01", "spine02", "spine03", "spine04", "spine05", "neck01", "neck02", "neck03", "head"] + [
    b + s for s in (".L", ".R") for b in ("clavicle", "shoulder01", "upperarm01", "upperarm02", "lowerarm01",
                                          "lowerarm02", "wrist", "pelvis", "upperleg01", "upperleg02", "lowerleg01",
                                          "lowerleg02", "foot")]


def right_hand(rig):
    """The right hand's bones under the wrist: joints too (plan villager-hands), for it opens and closes; the left
    hand's stay folded as the walk holds them (both do not fit SkinnedMesh::MAX_JOINTS)."""
    return [b.name for b in rig.data.bones["wrist.R"].children_recursive]


def matte(mats):
    """No metal in the materials: a metal has no diffuse colour, it is baked black."""
    for m in {m for m in mats if m and m.node_tree}:
        for n in m.node_tree.nodes:
            if n.type == "BSDF_PRINCIPLED":
                for link in list(n.inputs["Metallic"].links):
                    m.node_tree.links.remove(link)
                n.inputs["Metallic"].default_value = 0.0


def build(vid, export=False, samples=32, size=1024, check=False, bake_texture=True):
    v = villagers.ROSTER[vid]
    face = {**v["face"], **v.get("baked", {})}
    robe = face.get("hem", 1.0) < 0.3
    pd.setup_scene(samples)
    pd._MATS.clear()  # the last villager's materials went with the scene
    body = WalkerBody(v["macros"])
    init_parts(body)
    rig = body.rig
    src = body.posed(body.ref_coords, "src")
    head, skin = skin_part(face, vid, src, doll_body.people_of(v["macros"]), doll_body.lines_of(v["macros"]))
    objs = [skin]
    pd.eye_objects(head, face, objs)
    body.last_rest = body.ref_coords  # the assets' size: the body at rest (doll_hair.fitted)
    marks = []  # baked onto the skin, not in the model: the brows and lashes
    pd.brow_objects(head, face, marks)
    cards = []  # the asset hair: cards with their own tiles of the texture
    pd.hair_parts(face, head, objs, cards)
    blades = [o for o in objs if o.name.startswith("strand_")]
    if blades:
        objs += strand_caps(face, head)
    cloths = []
    if face.get("headgear") in pd.HEAD_CLOTHS:  # plan women-headdress: no skin under it, a coarse sheet of its own
        bare_under(skin, head.covered)
        cloths = pd.head_cloth(face, head, coarse=True)
    pd.clothes(face, vid, src, objs)
    if face.get("female") or face.get("habit") or face.get("robe"):  # what the dress hides: no faces to bake through, no vertices to spend
        trim(objs, "trousers", lambda co: co.z > (0.28 if "hem" in face else 0.36))
        trim(objs, "tunic", lambda co: co.z < 0.9)
    # thin things: the fine ones only baked, coarse ones in the model (collapsing them tears them)
    fine = [o for o in objs if o.name.startswith(("cross", "straw_wreath", "placket")) or (cloths and o.name.startswith(("scarf", "veil", "wimple")))] + blades
    coarse = cloths + (pd.neck_cross(face, objs, coarse=True) if face.get("cross") else [])
    if face.get("headgear") == "straw_wreath":
        coarse.append(pd.straw_wreath(face, head, coarse=True))
    if face.get("rope"):
        fine += pd.rope_belt(face, src, objs)
        coarse += pd.rope_belt(face, src, objs, coarse=True)
    if face.get("tassels"):
        fine += pd.tassels(face, src)
        coarse += pd.tassels(face, src, coarse=True)
    for o in fine:
        o["high_only"] = True
    for o in coarse:
        o["low_only"] = True
    objs = [o for o in objs if o not in fine] + fine + coarse
    measure_shoes(objs, rig.data.bones["foot.L"].head_local)
    rigid = {}
    guard, grip = v.get("guard"), None
    if guard:
        # the bake would find the shirt below the vest: left out where that covers it
        if guard == "fur":
            trim(objs, "tunic", lambda co: 0.92 < co.z < 1.42 and abs(co.x) < 0.15)
        pd.GUARD_DRESS[guard](src, head, objs)
        belt_over(objs)
        add_axe_bone(rig)
        rigid, grip = GUARD_GEAR[guard](rig, Gait(rig))
        objs += rigid
        matte([m for o in objs for m in o.data.materials])
    if v.get("basket"):
        reset(rig)
        arm(rig, "L", 0.0, 0.0, held=True)
        for o in basket_part(rig):
            objs.append(o)
            rigid[o] = "lowerarm02.L"
        reset(rig)
    if v.get("bowl"):
        add_axe_bone(rig)
        for key in ("high_only", "low_only"):  # as it is: few faces
            for o in bowl_part(rig):
                o[key] = True
                objs.append(o)
                rigid[o] = AXE_BONE
    tuck_trousers(objs)
    armed = not (guard or v.get("bowl") or v.get("unarmed"))
    gear = []
    if armed:
        add_axe_bone(rig)
        for key in ("high_only", "low_only"):  # as it is: few faces
            part, grip = knife_part(rig, Gait(rig), [o for o in objs if not o.name.startswith("skin")])
            for o in part:
                o[key] = True
                gear.append(o)
                if key == "low_only" and part[o] == AXE_BONE:
                    o.vertex_groups.new(name="part_gear").add(list(range(len(o.data.vertices))), 1.0, "REPLACE")
                    collapse_to(o, KNIFE_TRIS, "part_gear")
            rigid |= part
        objs += gear
        matte([m for o in gear for m in o.data.materials])
    bpy.data.objects.remove(src)
    skin_to_rig(objs + cards, body, rigid, long=robe)
    # the face decimated less: a group on the head's front
    eyes = head.frame.translation
    for o in objs:
        mark_parts(o, eyes, pd.J["neck"].z - 0.04, o in rigid)
        if o in rigid:
            o.vertex_groups.new(name=GEAR + rigid[o]).add(list(range(len(o.data.vertices))), 1.0, "REPLACE")
    ready = [o for o in objs if o.get("low_only")]  # few faces already: joined after the decimation
    objs = [o for o in objs if o not in ready]
    parts = []
    for o in objs:
        if not o.get("high_only"):
            c = o.copy()
            c.data = o.data.copy()
            bpy.context.scene.collection.objects.link(c)
            parts.append(c)
    for o in [o for o in objs if o.get("unbaked")]:
        objs.remove(o)
        bpy.data.objects.remove(o)
    high = join_all(objs, "high")
    low = join_all(parts, "villager")
    hair = sum(tris_of(c) for c in cards)
    k = max(1.0, hair / HAIR_SHARE / BODY_TRIS)  # much hair: a finer body under it
    budget = {part: tris * k for part, tris in PART_TRIS.items()}
    on_head = sum(tris_of(o) for o in cloths)  # the coarse parts come out of their part's share
    budget["head"] = max(0.6 * budget["head"], budget["head"] - on_head)
    budget["cloth"] = max(0.8 * budget["cloth"], budget["cloth"] - sum(tris_of(o) for o in ready if o not in gear) + on_head)
    decimate_person(low, budget)
    if ready:
        low = join_all([low] + ready, "villager")
    if marks:
        high = join_all([high] + marks, "high")
    print("VERTS high", len(high.data.vertices), "low", len(low.data.vertices), "tris",
          sum(len(p.vertices) - 2 for p in low.data.polygons))
    body.ref.hide_viewport = True
    gait = Gait(rig, robe)
    if not check:
        import common  # noqa: PLC0415

        # the head gets more of the texture: grown HEAD_UV times while the UVs are laid out
        neck = pd.J["neck"].z - 0.04
        tags = [1 if v.co.z > neck else 0 if h < 0.5 else 2 if v.co.x < 0 else 3
                for v, h in zip(low.data.vertices, [e > 0.5 for e in group_weights(low, "part_hand")])]
        common.uv_unwrap(low, tags, boost={1: (head.frame.translation, HEAD_UV), 2: (pd.J["r_wr"], HAND_UV),
                                           3: (pd.J["l_wr"], HAND_UV)})
        if cards:
            uv_into(low, 0.0, 0.0, 1.0, 1.0 - CARD_STRIP)
            for k, c in enumerate(cards):
                uv_into(c, k * CARD_STRIP, 1.0 - CARD_STRIP, CARD_STRIP, CARD_STRIP, low.data.uv_layers.active.name)
        if bake_texture:
            tiles = [doll_hair.tile(c, int(size * CARD_STRIP), CARD_ALPHA) for c in cards]
            for o in (high, low):
                shift_apart(o, 1)
            bake(high, low, os.path.join(TEXTURES, v["model"] + ".png"), size, samples, tiles)
            shift_apart(low, -1)
    if cards:
        low = join_all([low] + cards, "villager")
    for g in list(low.vertex_groups):
        if g.name.startswith(("part_", GEAR)):
            low.vertex_groups.remove(g)
    high.hide_render = True
    high.hide_viewport = True
    low.parent = rig
    mod = low.modifiers.new("Armature", "ARMATURE")
    mod.object = rig
    basket = "bowl" if v.get("bowl") else bool(v.get("basket"))

    def of(pose_fn, in_hand=False):
        if guard in SPEARMEN:
            return leitis_pose(pose_fn)
        if v.get("bowl"):
            return with_bowl(pose_fn)
        if armed:
            return with_knife(pose_fn, grip, in_hand)
        return with_axe(pose_fn, grip, in_hand) if guard else pose_fn
    strike = att_pose if guard else stab_pose if armed else punch_pose
    walk = make_clip(rig, gait, "walk", WALK_FRAMES, of(walk_pose), basket)
    idle = make_clip(rig, gait, "idle", IDLE_FRAMES, of(idle_pose), basket)
    att = make_clip(rig, gait, "att", ATT_FRAMES, of(strike, True), basket)
    die = make_clip(rig, gait, "die", DIE_FRAMES, of(die_pose), basket, loop=False)
    shot = make_clip(rig, gait, "att_ranged", SHOT_FRAMES, of(shot_pose), basket, loop=False) if guard == "fur" else None
    # facing +Y (the game's north), at the person's height
    k = v["height"] / HEIGHT
    rig.rotation_euler = (0, 0, math.pi)
    rig.scale = (k, k, k)
    doll_body._update()
    report(low, rig, walk, vid, k, 2 * gait.reach / STANCE)
    total = tris_of(low)
    print("TRIS %s %d: body %d, hair %d" % (vid, total, total - hair, hair))
    if total > WARN_TRIS:
        print("WARNING: %s has over %d triangles: ask the user (docs/modeling.md)" % (vid, WARN_TRIS))
    if export:
        import common  # noqa: PLC0415

        clips = [(walk.name, "", WALK_FRAMES), (idle.name, "_idle", IDLE_FRAMES), (att.name, "_att", ATT_FRAMES),
                 (die.name, "_die", DIE_FRAMES)]
        if shot:
            clips.append((shot.name, "_att_ranged", SHOT_FRAMES))
        common.export_glb(low, rig, v["model"], clips, "villagers",
                          keep=KEEP_BONES + right_hand(rig) + ([AXE_BONE] if guard or armed or v.get("bowl") else []),
                          alpha_cutoff=CARD_ALPHA if cards else None)
    return low, rig


def report(low, rig, walk, vid, k, stride):
    """The walk's numbers: per frame the lowest point, and the floor contact's step (an even step: no sliding)."""
    rig.animation_data.action = walk
    sc = bpy.context.scene
    lows, contact = [], []
    for f in range(WALK_FRAMES):
        sc.frame_set(f)
        dg = bpy.context.evaluated_depsgraph_get()
        ev = low.evaluated_get(dg)
        me = ev.to_mesh()
        pts = [low.matrix_world @ vv.co for vv in me.vertices]
        ev.to_mesh_clear()
        zmin = min(p.z for p in pts)
        lows.append(zmin)
        on = [p for p in pts if p.z < zmin + 0.01]
        contact.append(sum((p.y for p in on), 0.0) / max(1, len(on)))
        if f == 0:
            top = max(p.z for p in pts)
            span = max(max(p.x for p in pts) - min(p.x for p in pts), max(p.y for p in pts) - min(p.y for p in pts))
            print("FRAME0 %s height %.3f largest %.3f" % (vid, top - zmin, max(top - zmin, span)))
    print("MINZ", " ".join("%.3f" % z for z in lows))
    print("STRIDE %s %.3f m a cycle (%.3f m/s at %d frames, 14 fps)" % (
        vid, stride * k, stride * k * 14 / WALK_FRAMES, WALK_FRAMES))


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--id")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--export", action="store_true")
    ap.add_argument("--export-glb", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--size", type=int, default=1024)
    args = ap.parse_args(argv)
    ids = villagers.WALKERS if args.all else [args.id]
    for vid in ids:
        build(vid, export=args.export or args.export_glb, samples=args.samples, size=args.size, check=args.check,
              bake_texture=not args.export_glb)


if __name__ == "__main__":
    main()
