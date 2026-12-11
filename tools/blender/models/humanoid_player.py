"""The player characters' shared rig, poses and clips (plan character-select); each character script gives its look.

A look is a `Look`: the character's name (file and action prefix) and the functions that build its materials, body,
gear, head and headwear. The headwear hangs on the `hat` bone (the archeologist's fedora flies off in the death; a
headwear that stays on sets hat_drops=False). Every character has the same skeleton (`joints`, `build_rig`), so
every clip (idle, walk, die, jump, climb, crouch, drag) fits it: keep a new body on these joints, or `plant_feet`,
`floor_fix`, `climb_targets`, the drag hold and the engine's PLAYER_CLIMB_DEPTH stop fitting.

Built like anubis.py: modelled facing +Y (right side +X), then the rig object is turned 180 degrees so the exported
model faces -Y (the player uses rotA = +-70 / -110 from the camera, forward = game +Z). What each file is for: the
docstring of archeologist.py.
"""

import importlib
import math
import os
import sys
from dataclasses import dataclass
from typing import Callable

import bpy
from mathutils import Matrix
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402

importlib.reload(common)
from common import smoothstep  # noqa: E402

TEX_SIZE = 1024
REVIEW_VIEW = {"target": (0, 0, 0.98), "ortho": 2.4, "res": (360, 440)}
# Frames per clip (the exported count; a loop's frame N is frame 0).
FRAMES = {"idle": 32, "walk": 20, "die": 30, "jump": 10, "climb": 24, "crouch": 32, "crouch_walk": 16, "crouch_down": 6,
          "drag": 32, "drag_pull": 16, "drag_push": 16, "drag_down": 6}


def clip_lists(who):
    """(action, file suffix, frames) per clip of character `who`: the base clips (idle, walk, die, jump), the climb,
    the crouch (plan crouch: still, the duck walk, standing to crouched, its frame from the crouch's phase) and the
    drag (plan drag-animation: still, pulling, pushing, standing to bent over)."""
    def clip(key, suffix=None):
        return (who + "_" + key, "_" + key if suffix is None else suffix, FRAMES[key])

    clips = [clip("idle", ""), clip("walk"), clip("die"), clip("jump")]
    crouch = [clip("crouch"), clip("crouch_walk"), clip("crouch_down")]
    drag = [clip("drag"), clip("drag_pull"), clip("drag_push"), clip("drag_down")]
    return clips, clip("climb"), crouch, drag


@dataclass
class Look:
    name: str  # file, action and material prefix
    materials: Callable  # () -> {name: material}
    body: Callable  # (Builder, M): trunk, limbs, hands, feet
    gear: Callable  # (Builder, M): what is worn or carried on the body
    head: Callable  # (Builder, M): modelled HEAD_DZ higher up, moved down by the build
    hat: Callable  # (Builder, M): on the hat bone, tagged "head"
    hat_drops: bool = True  # the headwear flies off in the death clip
    head_uv: tuple = ((0, 0.02, 1.69), 1.8)  # uv_unwrap boost of the head: (centre, scale)


# ---------------------------------------------------------------- skeleton


def side_name(bone, s):
    return bone + (".R" if s > 0 else ".L")


def joints(s):
    return {
        "hip": V((0.095 * s, 0.0, 0.93)),
        "knee": V((0.097 * s, 0.01, 0.51)),
        "ankle": V((0.097 * s, -0.01, 0.09)),
        "toe": V((0.10 * s, 0.15, 0.03)),
        "shoulder": V((0.19 * s, -0.01, 1.43)),
        "elbow": V((0.235 * s, -0.03, 1.15)),
        "wrist": V((0.26 * s, -0.01, 0.905)),
        "hand_end": V((0.266 * s, -0.004, 0.80)),
    }


HEAD_DZ = -0.07  # build_head models the head higher up; it is moved down by this much
HAT_PIVOT = V((0, -0.005, 1.815 + HEAD_DZ))


def build_rig(coll, name):
    arm = bpy.data.armatures.new(name + "_rig")
    rig = bpy.data.objects.new(name + "_rig", arm)
    coll.objects.link(rig)
    arm.display_type = "STICK"
    rig.show_in_front = True
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    eb = arm.edit_bones

    def bone(name, head, tail, parent=None, connect=False):
        b = eb.new(name)
        b.head, b.tail = V(head), V(tail)
        b.align_roll(V((1, 0, 0)).cross((b.tail - b.head).normalized()))
        if parent:
            b.parent = eb[parent]
            b.use_connect = connect

    bone("root", (0, 0, 0), (0, 0.3, 0))
    bone("pelvis", (0, 0, 0.95), (0, 0, 1.05), "root")
    bone("spine", (0, 0, 1.05), (0, 0, 1.25), "pelvis", True)
    bone("chest", (0, 0, 1.25), (0, 0, 1.47), "spine", True)
    bone("neck", (0, 0, 1.47), (0, 0.01, 1.56), "chest", True)
    bone("head", (0, 0.01, 1.56), (0, 0.0, 1.79), "neck", True)
    bone("hat", HAT_PIVOT, HAT_PIVOT + V((0, 0, 0.12)), "head")
    for s in (1, -1):
        j = joints(s)
        n = lambda b: side_name(b, s)  # noqa: E731
        bone(n("thigh"), j["hip"], j["knee"], "pelvis")
        bone(n("shin"), j["knee"], j["ankle"], n("thigh"), True)
        bone(n("foot"), j["ankle"], j["toe"], n("shin"), True)
        bone(n("upperarm"), j["shoulder"], j["elbow"], "chest")
        bone(n("forearm"), j["elbow"], j["wrist"], n("upperarm"), True)
        bone(n("hand"), j["wrist"], j["hand_end"], n("forearm"), True)
    bpy.ops.object.mode_set(mode="OBJECT")
    for pb in rig.pose.bones:
        pb.rotation_mode = "XYZ"
    rig.rotation_euler = (0, 0, math.pi)  # face -Y in the exported files
    return rig


TORSO_CHAIN = ([(0, 0, 0.80), (0, 0, 1.05), (0, 0, 1.25), (0, 0, 1.47), (0, 0.01, 1.56), (0, 0, 1.83)], ["pelvis", "spine", "chest", "neck", "head"])


# ---------------------------------------------------------------- animation
# Pose = {bone: (rx, ry, rz) degrees}, plus "root_loc": (x, y, z) (z is replaced by the floor fix).
# Down-pointing limbs: +rx swings forward, +rz swings towards -X. Up-pointing bones: +rx leans back.

READY = {
    "upperarm.R": (38, 0, 26), "forearm.R": (96, 0, 0), "hand.R": (-10, 0, 0),
    "upperarm.L": (38, 0, -26), "forearm.L": (96, 0, 0), "hand.L": (-10, 0, 0),
    "chest": (2, 0, 0), "head": (-2, 0, 0),
}


def pose(base=READY, **bones):
    p = {k: tuple(v) for k, v in base.items()}
    for k, v in bones.items():
        p[k.replace("_R", ".R").replace("_L", ".L")] = v
    return p


def add(p, **bones):
    """Add angles on top of pose p."""
    q = dict(p)
    for k, v in bones.items():
        k = k.replace("_R", ".R").replace("_L", ".L")
        q[k] = tuple(a + b for a, b in zip(q.get(k, (0, 0, 0)), v))
    return q


def set_pose(rig, p):
    for pb in rig.pose.bones:
        pb.rotation_euler = [math.radians(a) for a in p.get(pb.name, (0, 0, 0))]
        pb.location = p.get("root_loc", (0, 0, 0)) if pb.name == "root" else (0, 0, 0)


def key_pose(rig, p, frame):
    set_pose(rig, p)
    for pb in rig.pose.bones:
        pb.keyframe_insert("rotation_euler", frame=frame)
        if pb.name in ("root", "hat"):
            pb.keyframe_insert("location", frame=frame)


IDLE_SHIFT = 0.026  # the hips move this far over the loaded foot and back (m)
IDLE_DROP = 0.006  # the hips this much below the rest height, so the knees stay soft (m)


def idle_poses():
    """The trunk and arms of the idle (plan player-idle-stance); plant_feet then solves the legs so the feet stay
    flat where they stand. The weight goes slowly from one foot to the other (the hips over the loaded foot, its side
    of the pelvis up, the other knee bends), the chest leans against it and breathes, the raised fists follow the
    chest with a little lag, the head looks around. Frame 0: the weight in the middle."""
    frames = FRAMES["idle"]
    out = []
    for f in range(frames + 1):
        w = 2 * math.pi * f / frames
        breath = math.sin(2 * w)
        shift = math.sin(w)
        lag = math.sin(w - 0.7)
        p = add(pose(),
                pelvis=(0, 0, 2.2 * shift), spine=(0.6 * breath, 0, -1.6 * shift), chest=(1.4 * breath, 1.5 * math.sin(w + 0.4), -1.8 * shift),
                neck=(0, 0, 0.8 * shift), head=(1.5 * math.sin(w + 1), 10 * math.sin(w - 0.6), 0.6 * shift),
                upperarm_R=(2.5 * breath + 2 * lag, 0, 1.5 * lag), upperarm_L=(2.5 * breath - 2 * lag, 0, 1.5 * lag),
                forearm_R=(-2 * breath + 2 * lag, 0, 0), forearm_L=(-2 * breath - 2 * lag, 0, 0),
                hand_R=(3 * math.sin(w - 1.2), 0, 0), hand_L=(-3 * math.sin(w - 1.2), 0, 0))
        p["root_loc"] = (IDLE_SHIFT * shift, 0.004 * math.sin(2 * w + 0.5), -IDLE_DROP - 0.003 * (1 - breath))
        out.append((f, p))
    return out


def plant_feet(rig, frames):
    """Key the legs so each foot stays at its rest place, flat on the floor: a two-bone solve per leg, the knee
    bending forward, on top of the keyed trunk (the idle; plan player-idle-stance)."""
    scene = bpy.context.scene
    pbs = rig.pose.bones
    worst = 0.0
    for f in frames:
        scene.frame_set(f)
        bpy.context.view_layer.update()
        for s in (1, -1):
            thigh, shin, foot = (pbs[side_name(b, s)] for b in ("thigh", "shin", "foot"))
            l1, l2 = thigh.bone.length, shin.bone.length
            hip, ankle = thigh.head.copy(), foot.bone.head_local.copy()
            d = min((ankle - hip).length, 0.9995 * (l1 + l2))
            worst = max(worst, (ankle - hip).length / (l1 + l2))
            u = (ankle - hip).normalized()
            fwd = V((0, 1, 0))
            n = (fwd - u * fwd.dot(u)).normalized()
            a = math.acos(max(-1.0, min(1.0, (l1 * l1 + d * d - l2 * l2) / (2 * l1 * d))))
            knee = hip + l1 * (math.cos(a) * u + math.sin(a) * n)
            for pb, tip in ((thigh, knee), (shin, ankle)):
                m = pb.matrix.copy()
                rot = m.col[1].xyz.normalized().rotation_difference((tip - pb.head).normalized()).to_matrix().to_4x4()
                new = rot @ m.to_3x3().to_4x4()
                new.translation = m.translation
                pb.matrix = new
                bpy.context.view_layer.update()
            rest = foot.bone.matrix_local.copy()
            rest.translation = foot.head
            foot.matrix = rest
            bpy.context.view_layer.update()
            for pb in (thigh, shin, foot):
                pb.keyframe_insert("rotation_euler", frame=f)
    if worst > 0.9995:
        print("plant_feet: a leg overstretched ({:.4f} of its length), the foot lifts".format(worst))


def walk_poses():
    frames = FRAMES["walk"]

    def step(t):
        """Leg for phase t (0 = heel strike): thigh forward -> back through the stance, knee bends in swing."""
        th = 24 * math.cos(2 * math.pi * t)
        swing = max(0.0, math.sin(2 * math.pi * (t - 0.5)))
        knee = -5 - 55 * swing
        foot = 10 * math.cos(2 * math.pi * t) - 12 * swing
        return th, knee, foot

    out = []
    for f in range(0, frames + 1, 2):
        t = f / frames + 0.25  # frame 0 = passing pose, close to the idle stance
        thL, knL, ftL = step(t)
        thR, knR, ftR = step(t + 0.5)
        c = math.cos(2 * math.pi * t)
        p = add(pose(),
                thigh_L=(thL, 0, 0), shin_L=(knL, 0, 0), foot_L=(ftL, 0, 0),
                thigh_R=(thR, 0, 0), shin_R=(knR, 0, 0), foot_R=(ftR, 0, 0),
                pelvis=(-4, 7 * c, 2 * c), spine=(-2, -3 * c, 0), chest=(-2, -4 * c, -2 * c), head=(2, 0, 0),
                upperarm_R=(4 * c, 0, 0), upperarm_L=(-4 * c, 0, 0))
        out.append((f, p))
    return out


def die_poses():
    ready = pose()
    hit = add(pose(), chest=(14, 0, 0), spine=(8, 0, 0), neck=(10, 0, 0), head=(16, 0, 0),
              upperarm_R=(50, 0, -40), upperarm_L=(50, 0, 40), forearm_R=(-50, 0, 0), forearm_L=(-50, 0, 0),
              thigh_R=(8, 0, 0), shin_R=(-8, 0, 0))
    hit["root_loc"] = (0, -0.07, 0)
    stagger = pose(chest=(-8, 10, 0), spine=(-6, 0, 0), neck=(-6, 0, 0), head=(-10, -10, 0),
                   upperarm_R=(20, 0, -15), forearm_R=(35, 0, 0), upperarm_L=(10, 0, 18), forearm_L=(30, 0, 0),
                   thigh_L=(30, 0, 0), shin_L=(-45, 0, 0), foot_L=(10, 0, 0), thigh_R=(20, 0, 0), shin_R=(-40, 0, 0), foot_R=(15, 0, 0))
    stagger["root_loc"] = (0, -0.04, 0)
    kneel = pose(pelvis=(-8, 0, 0), spine=(-8, 0, 0), chest=(-10, 0, 0), neck=(-8, 0, 0), head=(-12, 12, 0),
                 upperarm_R=(15, 0, -12), forearm_R=(25, 0, 0), upperarm_L=(8, 0, 14), forearm_L=(20, 0, 0),
                 thigh_L=(10, 0, 0), shin_L=(-100, 0, 0), foot_L=(-35, 0, 0), thigh_R=(8, 0, 0), shin_R=(-96, 0, 0), foot_R=(-35, 0, 0))
    kneel["root_loc"] = (0, 0.02, 0)
    topple = pose(pelvis=(-55, 0, 0), spine=(-10, 0, 0), chest=(-8, 0, 0), neck=(15, 0, 0), head=(20, 25, 0),
                  upperarm_R=(120, 0, -25), forearm_R=(20, 0, 0), upperarm_L=(110, 0, 25), forearm_L=(25, 0, 0),
                  thigh_L=(55, 0, 0), shin_L=(-90, 0, 0), foot_L=(-40, 0, 0), thigh_R=(50, 0, 0), shin_R=(-85, 0, 0), foot_R=(-40, 0, 0))
    topple["root_loc"] = (0, 0.22, 0)
    down = pose(pelvis=(-90, 0, 0), spine=(-2, 0, 0), chest=(0, 0, 0), neck=(22, 0, 0), head=(18, 70, 0),
                upperarm_R=(160, 0, -40), forearm_R=(20, 0, 0), hand_R=(-40, 0, 0), upperarm_L=(145, 0, 45), forearm_L=(35, 0, 0),
                thigh_L=(4, 0, 0), shin_L=(-10, 0, 0), foot_L=(-70, 0, 0), thigh_R=(12, 0, 0), shin_R=(-30, 0, 0), foot_R=(-60, 0, 0))
    down["root_loc"] = (0, 0.62, 0)
    settle = pose(down, pelvis=(-91, 0, 0), chest=(2, 0, 0), shin_R=(-34, 0, 0))
    settle["root_loc"] = (0, 0.64, 0)
    last = FRAMES["die"] - 1
    return [(0, ready), (4, hit), (8, stagger), (12, kneel), (17, topple), (22, down), (last, settle)]


def jump_poses():
    """Push-off, knees tucked over the obstacle, legs reaching forward, landing crouch (~0.7 s of air time)."""
    push = add(pose(), pelvis=(-10, 0, 0), spine=(-4, 0, 0), chest=(-4, 0, 0), head=(6, 0, 0),
               thigh_R=(50, 0, 0), shin_R=(-80, 0, 0), foot_R=(-15, 0, 0),
               thigh_L=(-22, 0, 0), shin_L=(-12, 0, 0), foot_L=(-40, 0, 0),
               upperarm_R=(16, 0, 0), upperarm_L=(16, 0, 0))
    rise = add(pose(), pelvis=(-12, 0, 0), spine=(-6, 0, 0), chest=(-4, 0, 0), head=(10, 0, 0),
               thigh_R=(78, 0, 0), shin_R=(-110, 0, 0), foot_R=(-20, 0, 0),
               thigh_L=(40, 0, 0), shin_L=(-100, 0, 0), foot_L=(-30, 0, 0),
               upperarm_R=(20, 0, 0), upperarm_L=(20, 0, 0))
    tuck = add(pose(), pelvis=(-14, 0, 0), spine=(-6, 0, 0), chest=(-4, 0, 0), head=(12, 0, 0),
               thigh_R=(88, 0, 0), shin_R=(-120, 0, 0), foot_R=(-15, 0, 0),
               thigh_L=(80, 0, 0), shin_L=(-118, 0, 0), foot_L=(-15, 0, 0),
               upperarm_R=(14, 0, 0), upperarm_L=(14, 0, 0))
    reach = add(pose(), pelvis=(-6, 0, 0), spine=(-2, 0, 0), head=(6, 0, 0),
                thigh_R=(58, 0, 0), shin_R=(-45, 0, 0), foot_R=(8, 0, 0),
                thigh_L=(40, 0, 0), shin_L=(-62, 0, 0), foot_L=(5, 0, 0),
                upperarm_R=(8, 0, 0), upperarm_L=(8, 0, 0))
    touch = add(pose(), pelvis=(-4, 0, 0), head=(4, 0, 0),
                thigh_R=(38, 0, 0), shin_R=(-22, 0, 0), foot_R=(12, 0, 0),
                thigh_L=(24, 0, 0), shin_L=(-34, 0, 0), foot_L=(10, 0, 0))
    crouch = add(pose(), pelvis=(-16, 0, 0), spine=(-6, 0, 0), chest=(-4, 0, 0), head=(12, 0, 0),
                 thigh_R=(58, 0, 0), shin_R=(-80, 0, 0), foot_R=(20, 0, 0),
                 thigh_L=(46, 0, 0), shin_L=(-78, 0, 0), foot_L=(28, 0, 0),
                 upperarm_R=(-6, 0, 0), upperarm_L=(-6, 0, 0))
    return [(0, push), (2, rise), (4, tuck), (6, reach), (8, touch), (9, crouch)]


def crouch_pose(t=0.0, walk=0.0, breath=0.0):
    """Down on bent knees, the trunk bent forward over them, the head up to look ahead, the fists raised in front.
    walk: the duck walk's stride at phase t (0..1), each leg in turn a little forward and up; breath: the idle's."""
    a = math.sin(2 * math.pi * t)
    lift_R = max(0.0, math.sin(2 * math.pi * t)) * walk
    lift_L = max(0.0, -math.sin(2 * math.pi * t)) * walk
    return add(pose(), pelvis=(CROUCH["pelvis"], 0, 3 * a * walk), spine=(CROUCH["spine"], 0, -2 * a * walk),
               chest=(CROUCH["chest"] + 1.5 * breath, 0, -2 * a * walk), neck=(CROUCH["neck"], 0, 0), head=(CROUCH["head"], 0, 0),
               thigh_R=(CROUCH["thigh"] + 10 * a * walk + 6 * lift_R, 0, -4), shin_R=(CROUCH["shin"] - 10 * lift_R, 0, 0),
               foot_R=(CROUCH["foot"] - 10 * a * walk, 0, 0),
               thigh_L=(CROUCH["thigh"] - 10 * a * walk + 6 * lift_L, 0, 4), shin_L=(CROUCH["shin"] - 10 * lift_L, 0, 0),
               foot_L=(CROUCH["foot"] + 10 * a * walk, 0, 0),
               upperarm_R=(CROUCH["upperarm"] + 2 * breath, 0, 0), upperarm_L=(CROUCH["upperarm"] + 2 * breath, 0, 0),
               forearm_R=(CROUCH["forearm"], 0, 0), forearm_L=(CROUCH["forearm"], 0, 0))


# Angles added on READY for the crouch (degrees, the conventions above).
CROUCH = {"pelvis": -30, "spine": -12, "chest": -10, "neck": 16, "head": 28, "thigh": 125, "shin": -150, "foot": 55,
          "upperarm": -10, "forearm": 25}


def crouch_poses():
    frames = FRAMES["crouch"]
    return [(f, crouch_pose(breath=math.sin(4 * math.pi * f / frames))) for f in range(0, frames + 1, 2)]


def crouch_walk_poses():
    frames = FRAMES["crouch_walk"]
    return [(f, crouch_pose(t=f / frames, walk=1.0)) for f in range(0, frames + 1, 2)]


def crouch_down_poses():
    """Idle frame 0 to crouch frame 0, eased; the game plays it backwards to stand up."""
    last = FRAMES["crouch_down"] - 1
    return [(0, idle_poses()[0][1]), (last, crouch_pose())]


def drag_pose(t=0.0, walk=0.0, breath=0.0):
    """Half way down to the crouch, the trunk bent far forward over the thing held, both arms reaching down to it in
    front, the head up to look ahead. walk: the stride at phase t (0..1, a short heavy step; run backwards to pull);
    breath: the strain of the hold."""
    a = math.sin(2 * math.pi * t)
    lift_R = max(0.0, a) * walk
    lift_L = max(0.0, -a) * walk
    tug = 1.5 * breath + 2 * math.sin(4 * math.pi * t) * walk
    return pose(pose(), pelvis=(DRAG["pelvis"], 0, 3 * a * walk), spine=(DRAG["spine"], 0, -2 * a * walk),
                chest=(DRAG["chest"] + tug, 0, -2 * a * walk), neck=(DRAG["neck"], 0, 0), head=(DRAG["head"], 0, 0),
                thigh_R=(DRAG["thigh"] + 14 * a * walk + 10 * lift_R, 0, -3), shin_R=(DRAG["shin"] - 20 * lift_R, 0, 0),
                foot_R=(DRAG["foot"] - 10 * a * walk, 0, 0),
                thigh_L=(DRAG["thigh"] - 14 * a * walk + 10 * lift_L, 0, 3), shin_L=(DRAG["shin"] - 20 * lift_L, 0, 0),
                foot_L=(DRAG["foot"] + 10 * a * walk, 0, 0),
                upperarm_R=(DRAG["upperarm"] - tug, 0, DRAG["inward"]), upperarm_L=(DRAG["upperarm"] - tug, 0, -DRAG["inward"]),
                forearm_R=(DRAG["forearm"], 0, 0), forearm_L=(DRAG["forearm"], 0, 0),
                hand_R=(DRAG["hand"], 0, 0), hand_L=(DRAG["hand"], 0, 0))


# Angles of the drag pose (degrees, the conventions above; set, not added on READY).
DRAG = {"pelvis": -46, "spine": -14, "chest": -8, "neck": 24, "head": 32, "thigh": 66, "shin": -58, "foot": 14,
        "upperarm": 92, "inward": 10, "forearm": 12, "hand": 10}


def drag_poses():
    frames = FRAMES["drag"]
    return [(f, drag_pose(breath=math.sin(4 * math.pi * f / frames))) for f in range(0, frames + 1, 2)]


def drag_walk_poses(back):
    frames = FRAMES["drag_pull"]
    return [(f, drag_pose(t=(-f if back else f) / frames, walk=1.0)) for f in range(0, frames + 1, 2)]


def drag_down_poses():
    """Idle frame 0 to drag frame 0, eased; the game plays it backwards to stand up."""
    last = FRAMES["drag_down"] - 1
    return [(0, idle_poses()[0][1]), (last, drag_pose())]


# Climbing: hands and feet driven by IK targets (empties parented to the rig, rig space before its 180 degree turn,
# so the ladder is at +Y). Diagonal gait: the left hand reaches up with the right foot while the other pair pulls.
# The player climbs ~1.5 tiles (~19 rungs) a second, so the limbs cannot stay on the rungs; one cycle spans a tile.
CLIMB_GRIP_Y = 0.28  # the fists close round the rungs this far in front (m); CLIMB_DEPTH in the engine matches it
CLIMB_HAND = {"x": 0.28, "low": 1.38, "high": 1.86, "lift": 0.07}  # fists clear of the hat brim seen from behind
CLIMB_FOOT = {"x": 0.13, "y": CLIMB_GRIP_Y - 0.11, "low": 0.02, "high": 0.42, "lift": 0.09}
# IK bone: (target, pole position, pole angle): elbows out to the sides, knees forward.
IK_CHAINS = {"forearm": ("hand", (0.75, -0.25, 1.0), -90), "shin": ("foot", (0.3, 0.9, 0.75), 90)}


def ease(t):
    return t * t * (3 - 2 * t)


def stroke(u, low, high):
    """Height and lift (0..1) of a limb at cycle phase u: pull down (0..0.5), then reach up clear of the ladder."""
    u %= 1.0
    if u < 0.5:
        return high + (low - high) * ease(u / 0.5), 0.0
    t = (u - 0.5) / 0.5
    return low + (high - low) * ease(t), math.sin(math.pi * t)


def build_ik(rig, coll, who):
    """IK targets and poles for the climb; every action keys the IK influence (1 in the climb, 0 elsewhere). The
    empties carry the character's name, so several characters can share a scene."""
    for s in (1, -1):
        for bone, (target, pole, pole_angle) in IK_CHAINS.items():
            empties = []
            for kind in ("target", "pole"):
                name = "{}_ik_{}_{}".format(who, side_name(target if kind == "target" else bone, s), kind)
                e = bpy.data.objects.get(name) or bpy.data.objects.new(name, None)
                if e.name not in coll.objects:
                    coll.objects.link(e)
                e.parent = rig
                e.empty_display_size = 0.05
                empties.append(e)
            empties[1].location = (pole[0] * s, pole[1], pole[2])
            pb = rig.pose.bones[side_name(bone, s)]
            con = pb.constraints.get("IK") or pb.constraints.new("IK")
            con.target, con.pole_target = empties
            con.pole_angle = math.radians(pole_angle)
            con.chain_count = 2
            con.use_tail = True


def key_ik(rig, on):
    for pb in rig.pose.bones:
        for con in pb.constraints:
            if con.type == "IK":
                con.influence = 1.0 if on else 0.0
                con.keyframe_insert("influence", frame=0)


def climb_targets(p):
    """Rig-space wrist and ankle targets at cycle phase p."""
    out = {}
    for s, phase in ((-1, 0.5), (1, 0.0)):  # left hand reaches first (u = 0.5 at p = 0)
        z, lift = stroke(p + phase, CLIMB_HAND["low"], CLIMB_HAND["high"])
        out["hand" + (".R" if s > 0 else ".L")] = V((CLIMB_HAND["x"] * s, CLIMB_GRIP_Y - CLIMB_HAND["lift"] * lift, z))
        z, lift = stroke(p + phase + 0.5, CLIMB_FOOT["low"], CLIMB_FOOT["high"])  # opposite foot with the hand
        out["foot" + (".R" if s > 0 else ".L")] = V((CLIMB_FOOT["x"] * s, CLIMB_FOOT["y"] - CLIMB_FOOT["lift"] * lift, z))
    return out


def climb_action(rig, who, frames):
    """FK part of the climb (trunk sway, head following the reaching hand) and the keyed IK targets."""
    for f in range(frames + 1):
        p = f / frames
        w = 2 * math.pi * p
        sway = math.sin(w)
        q = pose({}, pelvis=(4, 0, 3 * sway), spine=(-2, 0, -1.5 * sway), chest=(-2, 0, -2 * sway),
                 neck=(-6, 0, 0), head=(-10, -10 * math.cos(w), 0), foot_L=(-12, 0, 0), foot_R=(-12, 0, 0),
                 hand_L=(-20, 0, 0), hand_R=(-20, 0, 0))
        q["root_loc"] = (0.02 * sway, 0.0, -0.03 + 0.02 * math.cos(2 * w))
        key_pose(rig, q, f)
        for bone, pos in climb_targets(p % 1.0).items():
            e = bpy.data.objects["{}_ik_{}_target".format(who, bone)]
            e.location = pos
            e.keyframe_insert("location", frame=f)


def make_cyclic(rig, act):
    from bpy_extras import anim_utils

    bag = anim_utils.action_get_channelbag_for_slot(act, rig.animation_data.action_slot)
    for fc in bag.fcurves:
        fc.modifiers.new("CYCLES")
        fc.update()


def lowest(obj, skip):
    ev = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mw = ev.matrix_world
    verts = ev.data.vertices
    return min((mw @ verts[i].co).z for i in range(len(verts)) if i not in skip)


def floor_fix(rig, obj, frames, skip):
    """Key the root height every frame so the lowest point touches the floor."""
    scene = bpy.context.scene
    root = rig.pose.bones["root"]
    for f in range(frames):
        scene.frame_set(f)
        root.location.z -= lowest(obj, skip)
        root.keyframe_insert("location", frame=f)


def jump_height(rig, obj, idle, act, frames, skip):
    """In the air the pelvis stays at standing height (the game lifts the whole body); the push-off
    and the landing crouch touch the floor."""
    scene = bpy.context.scene
    root = rig.pose.bones["root"]
    rig.animation_data.action = idle
    scene.frame_set(0)
    standing = root.location.z
    rig.animation_data.action = act
    for f in range(frames):
        scene.frame_set(f)
        root.location.z = standing
        if f in (0, frames - 1):  # push-off toe and landing crouch on the floor
            bpy.context.view_layer.update()
            root.location.z -= lowest(obj, skip)
        root.keyframe_insert("location", frame=f)


def drop_hat(rig, obj, hat_verts, start=13, land=20):
    """The headwear flies off as the character pitches forward and lands crown-up in front."""
    scene = bpy.context.scene
    pb = rig.pose.bones["hat"]
    last = FRAMES["die"] - 1
    scene.frame_set(start)
    held = pb.matrix.copy()
    scene.frame_set(last)
    head = rig.pose.bones["head"]
    head_pos = head.matrix @ V((0, head.bone.length * 0.5, 0))
    rest = pb.bone.matrix_local
    zmin = min(obj.data.vertices[i].co.z for i in hat_verts) - rest.translation.z
    lying = (Matrix.Rotation(math.radians(35), 4, "Z") @ Matrix.Rotation(math.radians(-8), 4, "X")) @ rest.to_3x3().to_4x4()
    lying.translation = V((head_pos.x + 0.22, head_pos.y + 0.26, -zmin + 0.004))
    targets = {}
    for f in range(start, last + 1):
        t = min(1.0, (f - start) / (land - start))
        rot = held.to_quaternion().slerp(lying.to_quaternion(), smoothstep(0, 1, t)).to_matrix().to_4x4()
        pos = held.translation.lerp(lying.translation, t) + V((0, 0, 0.25 * math.sin(math.pi * t) * (1 - 0.3 * t)))
        if land < f <= land + 4:  # small bounce
            pos.z += 0.035 * math.sin(math.pi * (f - land) / 4)
        rot.translation = pos
        targets[f] = rot
    for f in sorted(targets):
        scene.frame_set(f)
        pb.matrix = targets[f]
        bpy.context.view_layer.update()
        low = lowest(obj, set(range(len(obj.data.vertices))) - set(hat_verts))
        if low < 0:
            m = targets[f].copy()
            m.translation.z -= low
            pb.matrix = m
            bpy.context.view_layer.update()
        pb.keyframe_insert("rotation_euler", frame=f)
        pb.keyframe_insert("location", frame=f)


def make_actions(rig, obj, hat_verts, who, hat_drops=True):
    rig.animation_data_create()
    acts = {}
    skip = set(hat_verts)
    clips, climb, crouch_clips, drag_clips = clip_lists(who)
    for (name, _, frames), poses in zip(clips, (idle_poses(), walk_poses(), die_poses(), jump_poses())):
        act = bpy.data.actions.get(name)
        if act:
            bpy.data.actions.remove(act)
        act = bpy.data.actions.new(name)
        act.use_fake_user = True
        rig.animation_data.action = act
        key_ik(rig, False)
        for f, p in poses:
            key_pose(rig, p, f)
        if name == who + "_jump":
            jump_height(rig, obj, acts[who + "_idle"], act, frames, skip)
            acts[name] = act
            continue
        if name != who + "_die":
            make_cyclic(rig, act)
        if name == who + "_idle":
            plant_feet(rig, range(frames + 1))
        floor_fix(rig, obj, frames + (1 if name != who + "_die" else 0), skip)
        if name == who + "_die" and hat_drops and hat_verts:
            drop_hat(rig, obj, hat_verts)
        acts[name] = act
    bent = list(zip(crouch_clips, (crouch_poses(), crouch_walk_poses(), crouch_down_poses())))
    bent += zip(drag_clips, (drag_poses(), drag_walk_poses(True), drag_walk_poses(False), drag_down_poses()))
    for (name, _, frames), poses in bent:
        act = bpy.data.actions.get(name)
        if act:
            bpy.data.actions.remove(act)
        act = bpy.data.actions.new(name)
        act.use_fake_user = True
        rig.animation_data.action = act
        key_ik(rig, False)
        for f, p in poses:
            key_pose(rig, p, f)
        looping = not name.endswith("_down")
        if looping:
            make_cyclic(rig, act)
        else:
            plant_feet(rig, [0])  # frame 0 is the idle's frame 0
        floor_fix(rig, obj, frames + (1 if looping else 0), skip)
        acts[name] = act
    name, _, frames = climb
    act = bpy.data.actions.get(name)
    if act:
        bpy.data.actions.remove(act)
    act = bpy.data.actions.new(name)
    act.use_fake_user = True
    rig.animation_data.action = act
    key_ik(rig, True)
    climb_action(rig, who, frames)
    acts[name] = act
    return acts

# ---------------------------------------------------------------- entry points


def hat_indices(b):
    return [i for i, t in enumerate(b.tags) if t == "head" and b.weights[i].get("hat")]


def build(look, bake=True, tex_path=None):
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    name = look.name
    coll = common.clear_collection(name + "_new")
    M = look.materials()
    rig = build_rig(coll, name)
    b = common.Builder()
    look.body(b, M)
    look.gear(b, M)
    first = len(b.verts)
    look.head(b, M)
    b.tags[first:] = ["head"] * (len(b.verts) - first)
    b.verts[first:] = [V(v) + V((0, 0, HEAD_DZ)) for v in b.verts[first:]]
    look.hat(b, M)
    hat_verts = hat_indices(b)
    obj = common.finish_mesh(b, coll, name + "_new")
    common.uv_unwrap(obj, b.tags, {"head": look.head_uv})
    if bake:
        tex = common.bake_texture(obj, tex_path or os.path.join(bpy.app.tempdir or "/tmp", name + "_preview.png"), TEX_SIZE, name)
        common.use_baked_material(obj, tex)
    common.rig_object(obj, rig)
    build_ik(rig, coll, name)
    acts = make_actions(rig, obj, hat_verts, name, look.hat_drops)
    rig.animation_data.action = acts[name + "_idle"]
    scene = bpy.context.scene
    scene.frame_start, scene.frame_end = 0, FRAMES["idle"] - 1
    scene.frame_set(0)
    print("{}: {} verts, {} tris".format(name, len(obj.data.vertices), common.tri_count(obj)))
    return obj, rig


def export(look, models_dir=None):
    clips, climb, crouch, drag = clip_lists(look.name)
    common.export_files(bpy.data.objects[look.name + "_new"], bpy.data.objects[look.name + "_rig"], look.name,
                        clips + [climb] + crouch + drag, "characters", models_dir)


def main(look, here):
    """CLI: blender -b --python tools/blender/models/<name>.py -- [--export]"""
    args = sys.argv[sys.argv.index("--") + 1 :]
    export_too = "--export" in args
    build(look, tex_path=os.path.join(common.REPO, "media", "textures", "characters", look.name + ".png") if export_too else None)
    if export_too:
        export(look)
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(here, look.name + ".blend"))
