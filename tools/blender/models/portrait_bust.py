"""The party's portraits rendered from the paper doll's figures (plan portraits, change of plan inventory-screen
round 3): each portrait's MPFB body, hair and clothes (paper_doll.figure), a head-and-shoulders close-up from one
framing for all, an expression made by MPFB's expression targets (the eyes, brows and mouth) and a tilt of the head.
tools/portraits.py paints the backdrop and the looks that are colour (sick, dead, stoned) over these.

    CLI:  blender -b --python tools/blender/models/portrait_bust.py -- --out DIR [--only 0,3] [--looks neutral,hurt]
              [--samples N] [--size PIXELS]

Writes DIR/<n>/<look>.png: the bust on a transparent ground, PIXELS square. With --npcs the village's people
(villagers.py, plan village-npcs) instead, neutral only: DIR/<id>/neutral.png (--only ids).
"""

import argparse
import os
import sys

import bpy
from mathutils import Matrix, Vector as V

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import doll_body  # noqa: E402
import paper_doll as pd  # noqa: E402
import villagers  # noqa: E402

# An expression: MPFB's expression units (data/targets/expression/units/<race>/<name>: weight; both sides where a
# name has "{s}") and the head's tilt (degrees, towards the figure's left; mirrored for odd portraits).
LOOKS = {
    "neutral": ({}, 0),
    "hurt": ({"eye-{s}-closure": 0.75, "eyebrows-{s}-down": 0.7, "eyebrows-{s}-inner-up": 0.3,
              "mouth-retraction": 0.7, "mouth-open": 0.25, "nose-{s}-elevation": 0.5}, -6),
    "afraid": ({"eye-{s}-opened-up": 0.9, "eyebrows-{s}-inner-up": 0.9, "eyebrows-{s}-up": 0.5, "mouth-open": 0.45,
                "mouth-retraction": 0.3}, 0),
    "sick": ({"eye-{s}-slit": 0.6, "eyebrows-{s}-inner-up": 0.45, "mouth-depression": 0.6}, 5),
    "unconscious": ({"eye-{s}-closure": 1.0, "mouth-open": 0.15}, 14),
    "dead": ({"eye-{s}-closure": 1.0, "mouth-open": 0.3, "mouth-depression": 0.3}, 18),
    "stoned": ({}, 0),
}
# The idle frames (plan living-portraits; src/rules/portrait.h's IdleFrame): the neutral face with a blink, a turned
# head or a yawn, the camera where the neutral face put it. Units as above, then the head's turn in degrees: yaw (above
# 0 to the picture's right) and pitch (above 0 down). The head turns, not the eyes: MPFB has no gaze units.
SIDE, UP, DOWN = 18, -10, 11
IDLE = {
    "blink_half": ({"eye-{s}-closure": 0.35}, 0, 0),
    "blink": ({"eye-{s}-closure": 1.0}, 0, 0),
    "look_left_half": ({}, -SIDE / 2, 0),
    "look_left": ({}, -SIDE, 0),
    "look_right_half": ({}, SIDE / 2, 0),
    "look_right": ({}, SIDE, 0),
    "look_up": ({}, 0, UP),
    "look_down": ({"eye-{s}-closure": 0.2}, 0, DOWN),
    "look_up_left": ({}, -SIDE * 0.8, UP * 0.8),
    "look_up_right": ({}, SIDE * 0.8, UP * 0.8),
    "yawn_1": ({"mouth-open": 0.35, "eye-{s}-closure": 0.2, "eyebrows-{s}-up": 0.2}, 0, -2),
    "yawn_2": ({"mouth-open": 0.75, "eye-{s}-closure": 0.55, "eyebrows-{s}-up": 0.5}, 0, -4),
    "yawn_3": ({"mouth-open": 0.85, "eye-{s}-closure": 0.9, "eyebrows-{s}-up": 0.8}, 0, -6),
}
DIST = 1.0  # the camera's distance from the eyes (metres)
VIEW_H = 0.33  # the frame's height at the eyes (metres): the head and the top of the shoulders
DROP = 0.05  # the frame's centre below the eyes
SOFT = {"key": (200, 2.6), "fill": (130, 3.0)}  # soft_light: each light's energy and size
HARD = {"key": (260, 1.4), "fill": (50, 2.0)}  # as paper_doll.lights
SOFT_WORLD, HARD_WORLD = (0.12, 0.12, 0.13), (0.05, 0.045, 0.04)


def head_pose(n, look):
    """Portrait n's head for a look: the tilt (mirrored for odd portraits), the yaw and the pitch (degrees)."""
    if look in IDLE:
        return (0, *IDLE[look][1:])
    return (LOOKS[look][1] * (1 if n % 2 == 0 else -1), 0, 0)


def stand_still(n):
    """Portrait n's neutral head (its body in the scene, unseen), for its idle frames: their garments are cut by it
    (pd.CUT_BY) and the camera stays where it put it."""
    pd.BODY.tilt_head(0)
    src = pd.BODY.body(n, "neutral_%s" % n)
    src["skip"] = True  # pd.layer: not rendered
    return pd.Head(src)


def targets(n, look):
    race = "african" if doll_body.MACROS[n].get("race", {}).get("african", 0) > 0.5 else "caucasian"
    units = (IDLE if look in IDLE else LOOKS)[look][0]
    out = {}
    for name, w in units.items():
        for s in (("left", "right") if "{s}" in name else ("",)):
            out["expression/units/%s/%s" % (race, name.format(s=s))] = w
    return out


def soft_light(on):
    """A wide key, a stronger fill and a light from behind on the hair (a villager's `soft`): no hard ridge down the nose,
    no black rim round dark hair. Off: the party's light again."""
    sc = bpy.context.scene
    for name, (energy, size) in (SOFT if on else HARD).items():
        bpy.data.lights[name].energy = energy
        bpy.data.lights[name].size = size
    sc.world.node_tree.nodes["Background"].inputs["Color"].default_value = (*(SOFT_WORLD if on else HARD_WORLD), 1)
    back = bpy.data.objects.get("back")
    if on and not back:
        pd.light("back", "AREA", (0.5, 1.6, 2.7), 90, (1.0, 0.95, 0.88), size=1.2, target=(0, 0, 1.65))
    elif back and not on:
        bpy.data.objects.remove(back)


def frame_camera(frame, size, room=1.0):
    """The camera straight at the face (its forward axis), level with the eyes, framing VIEW_H (`room` times that, the
    more above the head)."""
    sc = bpy.context.scene
    sc.render.resolution_x = sc.render.resolution_y = size
    cam = sc.camera
    eyes = frame.translation
    fwd = frame.to_3x3() @ V((0, -1, 0))
    fwd.z = 0
    fwd.normalize()
    target = eyes - V((0, 0, DROP - VIEW_H * (room - 1) / 2))
    cam.location = target + fwd * DIST
    cam.rotation_euler = (-fwd).to_track_quat("-Z", "Y").to_euler()
    cam.data.sensor_fit = "VERTICAL"
    cam.data.lens = cam.data.sensor_height * DIST / (VIEW_H * room)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--only", default="")
    ap.add_argument("--looks", default="")
    ap.add_argument("--samples", type=int, default=48)
    ap.add_argument("--size", type=int, default=576)
    ap.add_argument("--npcs", action="store_true")
    args = ap.parse_args(argv)
    pd.setup_scene(args.samples)
    pd.init_bodies()
    if args.npcs:
        npcs(args)
        return
    faces = pd.faces()
    which = [int(x) for x in args.only.split(",")] if args.only else range(len(faces))
    looks = args.looks.split(",") if args.looks else [*LOOKS, *IDLE]
    for n in which:
        still = stand_still(n)
        for look in looks:
            pd.CUT_BY = still if look in IDLE else None
            pd.BODY.tilt_head(*head_pose(n, look))
            objs, hand, frame = pd.figure(faces[n], n, targets(n, look))
            frame_camera(Matrix.Rotation(pd.YAW, 4, "Z") @ still.frame if look in IDLE else frame, args.size)
            path = os.path.join(args.out, str(n), look + ".png")
            os.makedirs(os.path.dirname(path), exist_ok=True)
            pd.layer(path, objs, hidden=[hand])
            pd.remove(objs + [hand])
        pd.remove([still.src])
    pd.BODY.tilt_head(0)


def npcs(args):
    """The village's people (villagers.ROSTER): each one's neutral bust, framed as the party's."""
    which = args.only.split(",") if args.only else list(villagers.ROSTER)
    for vid in which:
        v = villagers.ROSTER[vid]
        pose = v.get("pose")
        pd.BODY.tilt_head(0)
        if pose:  # the camera where the straight head has it, then the head turned (the party's alone look straight)
            src = pd.BODY.body(v["macros"], "still_%s" % vid)
            still = pd.Head(src).frame.copy()
            pd.remove([src])
            pd.BODY.tilt_head(pose.get("tilt", 0), pose.get("yaw", 0), pose.get("pitch", 0))
            ahead = still.to_3x3() @ V((0, -1, 0))
            turned = pd.BODY.head_turn().to_3x3() @ V((0, -1, 0))
            pd.GAZE = turned.lerp(ahead, pose.get("gaze", 1.0)).normalized()
        objs, hand, frame = pd.figure(v["face"], vid, macros=v["macros"], guard=v.get("guard"))
        pd.GAZE = None
        if pose:  # the turned head's place, the straight one's direction
            frame = Matrix.Translation(frame.translation) @ (Matrix.Rotation(pd.YAW, 4, "Z") @ still).to_3x3().to_4x4()
        frame_camera(frame, args.size, v.get("room", 1.0))
        soft_light(v.get("soft", False))
        path = os.path.join(args.out, vid, "neutral.png")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        pd.layer(path, objs, hidden=[hand])
        pd.remove(objs + [hand])


if __name__ == "__main__":
    main()
