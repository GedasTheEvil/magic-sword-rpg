"""Procedural player: an archaeologist in a fedora, leather jacket, satchel and whip.

    MCP:  p = ".../tools/blender/models/archeologist.py"; g = {"__file__": p, "__name__": "archeologist"}
          exec(open(p).read(), g); g["build"]()          # then g["export"]()
    CLI:  blender -b --python tools/blender/models/archeologist.py -- [--export]

Built like anubis.py: modelled facing +Y (right side +X), then the rig object is turned 180 degrees
so the exported model faces -Y (the player uses rotA = +-70 / -110 from the camera, forward = game +Z).

The player's files are used differently from monsters:
  archeologist.md3       idle (shown when standing still; the weight shifts from foot to foot, both feet planted:
                         plant_feet solves the legs, plan player-idle-stance),
  archeologist_walk.md3  walk cycle (shown while moving; the weapon swing is drawn separately),
  archeologist_die.md3   death (plays once, holds the last frame),
  archeologist_jump.md3  forward jump (plays once from take-off, holds the landing crouch; the game moves the body),
  archeologist_climb.md3 climbing a ladder, back to the camera (rotA = 180). The game sets the frame from the height,
                         one cycle per tile, so it runs backwards going down and holds when the player stops (see
                         CLIMB_GRIP_Y).
  archeologist_crouch.md3, _crouch_walk.md3  crouched still and the duck walk (plan crouch; top 0.56 of the idle's),
  archeologist_crouch_down.md3  standing to crouched; the game sets the frame from the crouch's phase, backwards to
                         stand up.
  archeologist_drag.md3, _drag_pull.md3, _drag_push.md3  bent over a thing too heavy to lift, both hands low in front
                         on it: still, stepping back and stepping forward (plan drag-animation; the weapon is not drawn),
  archeologist_drag_down.md3  standing to bent over, its frame from the crouch's phase like _crouch_down.
The weapon is held in the fist nearer the camera (the engine finds the most forward corners at 50-85 % of the idle
height, Player::findFists), so the fists stay raised in front of the chest at ~3/4 of the height
in every clip. Every frame the root is moved so the lowest point (the hat excluded) touches the floor.
The rig, poses and clips are shared with the other characters (humanoid_player.py); this script gives the look.
"""

import importlib
import math
import os
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import humanoid_player as hp  # noqa: E402

importlib.reload(common)
importlib.reload(hp)
from common import chain_weights, ellipsoid, loft, smoothstep, tube  # noqa: E402
from humanoid_player import HAT_PIVOT, TORSO_CHAIN, joints, side_name  # noqa: E402

NAME = "archeologist"
CLIPS, CLIMB, CROUCH_CLIPS, DRAG_CLIPS = hp.clip_lists(NAME)
REVIEW_VIEW = hp.REVIEW_VIEW

COL = {
    "skin": (0.50, 0.30, 0.19),
    "shirt": (0.55, 0.47, 0.30),
    "jacket": (0.19, 0.085, 0.035),
    "jacket_edge": (0.08, 0.035, 0.015),
    "pants": (0.38, 0.30, 0.18),
    "pants_dark": (0.30, 0.23, 0.13),
    "boot": (0.09, 0.045, 0.02),
    "boot_hi": (0.16, 0.08, 0.035),
    "leather": (0.12, 0.06, 0.025),
    "brass": (0.60, 0.45, 0.15),
    "felt": (0.24, 0.15, 0.08),
    "band": (0.05, 0.03, 0.02),
    "hair": (0.09, 0.05, 0.025),
    "canvas": (0.42, 0.36, 0.22),
    "canvas_dark": (0.30, 0.25, 0.15),
    "white": (0.85, 0.83, 0.78),
    "black": (0.01, 0.008, 0.006),
}

# Torso sections (z, rx, ry, y); also used to lay the satchel strap on the jacket.
TORSO = [(0.86, 0.13, 0.095, 0.0), (0.93, 0.162, 0.115, 0.0), (1.03, 0.158, 0.112, 0.0), (1.13, 0.162, 0.116, 0.005), (1.23, 0.176, 0.122, 0.01),
         (1.33, 0.19, 0.126, 0.01), (1.41, 0.196, 0.116, 0.0), (1.46, 0.15, 0.09, -0.005), (1.49, 0.07, 0.06, 0.0)]


def torso_at(z):
    for (z0, *a), (z1, *b) in zip(TORSO, TORSO[1:]):
        if z <= z1:
            t = smoothstep(z0, z1, z) if z > z0 else 0.0
            return [x + (y - x) * t for x, y in zip(a, b)]
    return TORSO[-1][1:]


# ---------------------------------------------------------------- materials


def jacket_material():
    """Leather jacket, open down the front (u = 0.25) over the khaki shirt; the V widens towards the collar."""
    mat = bpy.data.materials.get("archeologist_jacket") or bpy.data.materials.new("archeologist_jacket")
    nt = mat.node_tree
    for node in list(nt.nodes):
        if node.type not in ("OUTPUT_MATERIAL", "BSDF_PRINCIPLED"):
            nt.nodes.remove(node)
    bsdf = nt.nodes["Principled BSDF"]
    bsdf.inputs["Roughness"].default_value = 0.55
    new = nt.nodes.new
    uv = new("ShaderNodeUVMap")
    uv.uv_map = "pattern"
    sep = new("ShaderNodeSeparateXYZ")
    nt.links.new(uv.outputs["UV"], sep.inputs[0])
    off = new("ShaderNodeMath")
    off.operation = "SUBTRACT"
    off.inputs[1].default_value = 0.25
    ab = new("ShaderNodeMath")
    ab.operation = "ABSOLUTE"
    nt.links.new(sep.outputs["X"], off.inputs[0])
    nt.links.new(off.outputs[0], ab.inputs[0])
    width = new("ShaderNodeMapRange")  # arc length up the torso -> half width of the opening
    width.clamp = True
    width.inputs["From Min"].default_value = 0.30
    width.inputs["From Max"].default_value = 0.58
    width.inputs["To Min"].default_value = 0.022
    width.inputs["To Max"].default_value = 0.075
    nt.links.new(sep.outputs["Y"], width.inputs["Value"])
    edge_w = new("ShaderNodeMath")
    edge_w.operation = "ADD"
    edge_w.inputs[1].default_value = 0.012
    nt.links.new(width.outputs["Result"], edge_w.inputs[0])
    is_open = new("ShaderNodeMath")
    is_open.operation = "LESS_THAN"
    nt.links.new(ab.outputs[0], is_open.inputs[0])
    nt.links.new(width.outputs["Result"], is_open.inputs[1])
    is_edge = new("ShaderNodeMath")
    is_edge.operation = "LESS_THAN"
    nt.links.new(ab.outputs[0], is_edge.inputs[0])
    nt.links.new(edge_w.outputs[0], is_edge.inputs[1])
    mix1 = new("ShaderNodeMix")
    mix1.data_type = "RGBA"
    mix1.inputs["A"].default_value = (*COL["jacket"], 1)
    mix1.inputs["B"].default_value = (*COL["jacket_edge"], 1)
    nt.links.new(is_edge.outputs[0], mix1.inputs["Factor"])
    mix2 = new("ShaderNodeMix")
    mix2.data_type = "RGBA"
    mix2.inputs["B"].default_value = (*COL["shirt"], 1)
    nt.links.new(mix1.outputs["Result"], mix2.inputs["A"])
    nt.links.new(is_open.outputs[0], mix2.inputs["Factor"])
    nt.links.new(mix2.outputs["Result"], bsdf.inputs["Base Color"])
    return mat


def materials():
    stripes = lambda axis, period, bands: ("stripes", axis, period, bands)  # noqa: E731
    specs = {
        "skin": ("solid", "skin"),
        "shirt": ("solid", "shirt"),
        "sleeve": stripes("v", 1.0, [(1, "jacket")]),
        "cuff": ("solid", "jacket_edge"),
        "pants": stripes("u", 1.0, [(46, "pants"), (4, "pants_dark"), (46, "pants"), (4, "pants_dark")]),
        "boot": stripes("v", 0.025, [(3, "boot"), (1, "boot_hi")]),
        "sole": ("solid", "leather"),
        "leather": ("solid", "leather"),
        "brass": ("solid", "brass"),
        "felt": ("solid", "felt"),
        "band": ("solid", "band"),
        "hair": ("solid", "hair"),
        "canvas": ("solid", "canvas"),
        "canvas_dark": ("solid", "canvas_dark"),
        "white": ("solid", "white"),
        "black": ("solid", "black"),
    }
    M = {name: common.make_material("archeologist_" + name, spec, COL) for name, spec in specs.items()}
    M["jacket"] = jacket_material()
    return M



# ---------------------------------------------------------------- body


def build_body(b, M):
    fwd = V((0, 1, 0))
    torso_w = chain_weights(*TORSO_CHAIN, 0.06)

    def torso_shape(th, a):
        front = max(0.0, math.sin(th))
        return 1.0 + 0.05 * a * front ** 2 - 0.02 * a * max(0.0, -math.sin(th))

    keys = [((0, y, z), rx, ry, 1.0 if 1.2 < z < 1.42 else 0.0) for z, rx, ry, y in TORSO]
    b.add(tube(keys, sub=2, n=20, ref=fwd, shape=torso_shape, caps=(True, True), bulge=(0.02, 0.02)), M["jacket"], torso_w)
    # Jacket skirt over the hips, open at the front like the torso.
    def hem_w(co):
        t = smoothstep(0.93, 0.78, co.z)
        side = min(max(co.x / 0.12, -1.0), 1.0)
        k = 0.6 * t * abs(side)
        return {"pelvis": 1 - k, ("thigh.R" if side > 0 else "thigh.L"): k}

    hem = [((0, 0.0, 1.0), 0.166, 0.12), ((0, 0.0, 0.92), 0.172, 0.128), ((0, 0.005, 0.84), 0.182, 0.138), ((0, 0.01, 0.78), 0.188, 0.144)]
    b.add(tube(hem, sub=2, n=20, ref=fwd, caps=(False, False)), M["jacket"], hem_w)
    # Collar: turned-up leather collar around the neck, open at the front.
    path, secs = [], []
    for i in range(26):
        a = math.radians(-60 - 300 * i / 25) + math.pi / 2  # skips the front
        path.append(V((0.085 * math.cos(a), 0.0 + 0.075 * math.sin(a), 1.475)))
        secs.append((0.03, 0.008, None, -0.9))
    b.add(loft(path, secs, n=8, ref=V((0, 0, 1))), M["cuff"], "chest")
    # Neck and shirt collar.
    neck = [((0, 0.0, 1.44), 0.064, 0.06), ((0, 0.005, 1.51), 0.058, 0.057), ((0, 0.015, 1.575), 0.054, 0.055)]
    b.add(tube(neck, sub=2, n=12, ref=fwd, caps=(False, False)),
          M["skin"], chain_weights([(0, 0, 1.4), (0, 0, 1.47), (0, 0.01, 1.56), (0, 0, 1.83)], ["chest", "neck", "head"], 0.05))
    b.add(tube([((0, 0.0, 1.46), 0.07, 0.065), ((0, 0.005, 1.5), 0.066, 0.063)], sub=1, n=12, ref=fwd, caps=(False, False)), M["shirt"], "neck")

    for s in (1, -1):
        j = joints(s)
        n = lambda bn: side_name(bn, s)  # noqa: E731
        x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731
        leg = [(x((0.09, 0.0, 0.98)), 0.075, 0.078), (x((0.098, 0.004, 0.88)), 0.082, 0.084), (x((0.098, 0.01, 0.72)), 0.07, 0.072),
               (x((0.097, 0.012, 0.56)), 0.058, 0.06), (x((0.097, 0.008, 0.48)), 0.056, 0.058), (x((0.097, -0.002, 0.40)), 0.055, 0.056)]
        b.add(tube(leg, sub=2, n=12, ref=fwd, caps=(False, False)), M["pants"],
              chain_weights([x((0.10, 0, 1.08)), j["hip"], j["knee"], j["ankle"]], ["pelvis", n("thigh"), n("shin")], 0.06))
        # Lace-up boot to mid calf.
        boot = [(x((0.097, -0.004, 0.36)), 0.054, 0.056), (x((0.097, -0.008, 0.25)), 0.047, 0.05), (x((0.097, -0.012, 0.13)), 0.043, 0.047),
                (x((0.097, -0.012, 0.08)), 0.046, 0.05)]
        b.add(tube(boot, sub=2, n=12, ref=fwd, caps=(False, False)), M["boot"], n("shin"))
        b.add(tube([(x((0.097, -0.004, 0.37)), 0.057, 0.059), (x((0.097, -0.004, 0.345)), 0.058, 0.06)], sub=1, n=12, caps=(False, False)),
              M["sole"], n("shin"))

        def sole(th, a):
            return 0.8 if math.sin(th) < 0 else 1.0

        foot = [(x((0.097, -0.075, 0.05)), 0.036, 0.04), (x((0.097, -0.045, 0.065)), 0.046, 0.058), (x((0.098, 0.03, 0.05)), 0.05, 0.045),
                (x((0.1, 0.11, 0.036)), 0.05, 0.032), (x((0.102, 0.17, 0.03)), 0.042, 0.026)]
        b.add(tube(foot, sub=2, n=10, ref=V((0, 0, 1)), shape=sole, bulge=(0.012, 0.014)), M["boot"],
              chain_weights([x((0.10, -0.012, 0.2)), j["ankle"], j["toe"]], [n("shin"), n("foot")], 0.03))
        b.add(tube([(x((0.097, -0.085, 0.012)), 0.04, 0.012), (x((0.098, 0.04, 0.012)), 0.053, 0.012), (x((0.102, 0.185, 0.014)), 0.043, 0.012)],
                   sub=2, n=10, ref=V((0, 0, 1)), bulge=(0.01, 0.01)), M["sole"],
              chain_weights([x((0.10, -0.012, 0.2)), j["ankle"], j["toe"]], [n("shin"), n("foot")], 0.03))

        arm = [(x((0.13, 0.0, 1.45)), 0.062, 0.064), (x((0.19, -0.01, 1.43)), 0.07, 0.07), (x((0.215, -0.02, 1.32)), 0.058, 0.06),
               (x((0.232, -0.028, 1.22)), 0.052, 0.054), (x((0.237, -0.03, 1.15)), 0.048, 0.05), (x((0.247, -0.022, 1.06)), 0.048, 0.048),
               (x((0.256, -0.014, 0.96)), 0.04, 0.04), (x((0.26, -0.01, 0.925)), 0.038, 0.038)]
        b.add(tube(arm, sub=2, n=12, ref=fwd, caps=(True, False)), M["sleeve"],
              chain_weights([x((0.12, 0, 1.44)), j["shoulder"], j["elbow"], j["wrist"], j["hand_end"]], ["chest", n("upperarm"), n("forearm"), n("hand")], 0.05))
        b.add(tube([(x((0.256, -0.013, 0.965)), 0.043, 0.043), (x((0.259, -0.011, 0.935)), 0.044, 0.044)], sub=1, n=12, caps=(False, False)),
              M["cuff"], n("forearm"))
        w, e = j["wrist"], j["hand_end"]
        d = (e - w).normalized()
        fist = [(w - d * 0.02, 0.026, 0.03), (w + d * 0.025, 0.032, 0.043), (w + d * 0.06, 0.036, 0.05), (w + d * 0.09, 0.034, 0.046), (w + d * 0.108, 0.022, 0.03)]
        b.add(tube(fist, sub=2, n=10, ref=fwd, bulge=(0, 0.006)), M["skin"], n("hand"))
        thumb = [(w + d * 0.03 + V((0, 0.032, 0)), 0.014, 0.014), (w + d * 0.06 + V((-0.004 * s, 0.047, 0)), 0.012, 0.012), (w + d * 0.08 + V((-0.008 * s, 0.049, 0)), 0.01, 0.01)]
        b.add(tube(thumb, sub=1, n=8, ref=V((1, 0, 0)), bulge=(0.004, 0.006)), M["skin"], n("hand"))


def build_gear(b, M):
    torso_w = chain_weights(*TORSO_CHAIN, 0.06)
    # Satchel strap: a tilted loop around the torso, over the right shoulder down to the left hip.
    path = []
    for i in range(36):
        phi = 2 * math.pi * i / 36
        z = 1.19 + 0.27 * math.cos(phi)
        rx, ry, y = torso_at(z)
        path.append(V(((rx + 0.014) * math.cos(phi), y + (ry + 0.016) * math.sin(phi), z)))

    def radial(i):
        p = path[i]
        return V((p.x, p.y, 0)).normalized()

    b.add(loft(path, [(0.024, 0.004)] * 36, n=6, ref=radial, closed=True), M["leather"], torso_w)
    # Satchel on the left hip: flat, rounded box with a flap and a brass buckle.
    def boxy(th):
        c, s = abs(math.cos(th)), abs(math.sin(th))
        return 1.0 / (c ** 4 + s ** 4) ** 0.25

    bag_c = V((-0.215, -0.02, 0.84))
    bag = []
    for y in (-0.11, -0.1, 0.1, 0.11):
        k = 0.8 if abs(y) > 0.105 else 1.0
        bag.append(V((bag_c.x, bag_c.y + y, bag_c.z)))
    secs = [(0.035 * k, 0.1 * k, boxy) for k in (0.75, 1.0, 1.0, 0.75)]
    b.add(loft(bag, secs, n=16, ref=V((0, 0, 1)), bulge=(0.004, 0.004)), M["canvas"], "pelvis")
    flap = [V((bag_c.x - 0.038, bag_c.y + y, bag_c.z + 0.05)) for y in (-0.105, 0.0, 0.105)]
    b.add(loft(flap, [(0.006, 0.055)] * 3, n=8, ref=V((0, 0, 1))), M["canvas_dark"], "pelvis")
    b.add(ellipsoid(V((bag_c.x - 0.046, bag_c.y, bag_c.z + 0.01)), (0.006, 0.018, 0.014), n=8, rings=4, axis=V((1, 0, 0)), ref=V((0, 0, 1))), M["brass"], "pelvis")
    # Coiled bullwhip hanging on the right hip.
    for k in range(3):
        c = V((0.205 + 0.007 * k, 0.03, 0.83 - 0.006 * k))
        loop = [c + V((0, 0.07 * math.cos(2 * math.pi * i / 16) * (1 - 0.06 * k), 0.08 * math.sin(2 * math.pi * i / 16))) for i in range(16)]
        b.add(loft(loop, [(0.011, 0.011)] * 16, n=6, ref=V((1, 0, 0)), closed=True), M["leather"], "pelvis")
    handle = [(V((0.21, 0.09, 0.9)), 0.014, 0.014), (V((0.21, 0.1, 0.78)), 0.016, 0.016)]
    b.add(tube(handle, sub=1, n=8, ref=V((1, 0, 0)), bulge=(0.004, 0.004)), M["band"], "pelvis")
    # Belt buckle showing in the open jacket.
    b.add(ellipsoid(V((0, 0.123, 0.955)), (0.028, 0.006, 0.02), n=10, rings=4, axis=V((0, 1, 0)), ref=V((0, 0, 1))), M["brass"], "pelvis")
    b.add(tube([((0, 0.117, 0.935), 0.05, 0.004), ((0, 0.117, 0.975), 0.05, 0.004)], sub=1, n=8, ref=V((0, 1, 0))), M["leather"], "pelvis")


def build_head(b, M):
    fwd = V((0, 1, 0))
    head = [((0, 0.04, 1.615), 0.022, 0.022), ((0, 0.035, 1.628), 0.05, 0.052), ((0, 0.02, 1.655), 0.07, 0.082), ((0, 0.01, 1.695), 0.08, 0.097),
            ((0, 0.0, 1.745), 0.086, 0.104), ((0, -0.005, 1.795), 0.087, 0.104), ((0, -0.01, 1.84), 0.075, 0.09), ((0, -0.01, 1.872), 0.045, 0.056),
            ((0, -0.01, 1.884), 0.012, 0.012)]
    b.add(tube(head, sub=2, n=16, ref=fwd, bulge=(0.004, 0.003)), M["skin"], "head")
    # Short hair: covers the crown (visible once the hat is gone), hairline above the forehead.
    b.add(ellipsoid((0, -0.02, 1.795), (0.093, 0.1, 0.097), n=16, rings=8), M["hair"], "head")
    # Nose, eyes, brows, ears, mouth.
    b.add(tube([((0, 0.098, 1.77), 0.012, 0.012), ((0, 0.116, 1.74), 0.016, 0.016), ((0, 0.12, 1.722), 0.018, 0.014)], sub=2, n=8, ref=V((0, 0, 1)),
               caps=(False, True), bulge=(0, 0.006)), M["skin"], "head")
    b.add(ellipsoid((0, 0.104, 1.68), (0.022, 0.004, 0.004), n=8, rings=3, axis=V((1, 0, 0))), M["black"], "head")
    for s in (1, -1):
        x = lambda v: V((v[0] * s, v[1], v[2]))  # noqa: E731
        b.add(ellipsoid(x((0.036, 0.096, 1.765)), (0.014, 0.008, 0.009), n=8, rings=4), M["white"], "head")
        b.add(ellipsoid(x((0.036, 0.103, 1.765)), (0.006, 0.004, 0.006), n=6, rings=3), M["black"], "head")
        b.add(tube([(x((0.018, 0.104, 1.787)), 0.006, 0.006), (x((0.04, 0.101, 1.792)), 0.007, 0.007), (x((0.058, 0.09, 1.787)), 0.005, 0.005)],
                   sub=2, n=6, ref=V((0, 1, 0))), M["hair"], "head")
        b.add(ellipsoid(x((0.088, -0.005, 1.748)), (0.012, 0.024, 0.032), n=8, rings=4), M["skin"], "head")


def build_hat(b, M):
    """Fedora: pinched teardrop crown with a dented top, dark band, brim up at the sides."""
    c = HAT_PIVOT

    def crown_shape(th, a):
        return 1.0 - 0.22 * a * max(0.0, math.sin(th)) ** 3

    crown = [(c + V((0, 0, -0.005)), 0.1, 0.117, 0.0), (c + V((0, 0, 0.045)), 0.102, 0.12, 0.3), (c + V((0, -0.002, 0.1)), 0.097, 0.115, 0.8),
             (c + V((0, -0.004, 0.13)), 0.085, 0.102, 1.0)]
    b.add(tube(crown, sub=2, n=20, ref=V((0, 1, 0)), shape=crown_shape, caps=(False, True), bulge=(0, -0.035)), M["felt"], "hat", "head")
    band = [(c + V((0, 0, 0.0)), 0.104, 0.121), (c + V((0, 0, 0.03)), 0.105, 0.122)]
    b.add(tube(band, sub=1, n=20, ref=V((0, 1, 0)), caps=(False, False)), M["band"], "hat", "head")
    # Brim: annulus between the crown base and an outer oval.
    n, rings = 36, [0.0, 0.5, 1.0]
    verts, faces, fuv, idx = [], [], [], {}

    def brim_point(th, p, top):
        rx = 0.1 + (0.19 - 0.1) * p
        ry = 0.117 + (0.215 - 0.117) * p
        z = 0.028 * math.cos(th) ** 2 * p * p - 0.016 * math.sin(th) ** 2 * p * p + (0.004 if top else -0.004)
        return c + V((rx * math.cos(th), ry * math.sin(th), z - 0.004))

    for side in ("top", "bot"):
        for i, p in enumerate(rings):
            for j in range(n):
                idx[side, i, j] = len(verts)
                verts.append(brim_point(2 * math.pi * j / n, p, side == "top"))

    def add(face, expected):
        a, bb, cc = (verts[k] for k in face[:3])
        faces.append(face if (bb - a).cross(cc - a).dot(expected) >= 0 else face[::-1])
        fuv.append([(0.1, 0.1)] * len(face))

    for j in range(n):
        j2 = (j + 1) % n
        for i in range(len(rings) - 1):
            add([idx["top", i, j], idx["top", i, j2], idx["top", i + 1, j2], idx["top", i + 1, j]], V((0, 0, 1)))
            add([idx["bot", i, j], idx["bot", i, j2], idx["bot", i + 1, j2], idx["bot", i + 1, j]], V((0, 0, -1)))
        th = 2 * math.pi * (j + 0.5) / n
        last = len(rings) - 1
        add([idx["top", last, j], idx["top", last, j2], idx["bot", last, j2], idx["bot", last, j]], V((math.cos(th), math.sin(th), 0)))
    b.add((verts, faces, fuv), M["felt"], "hat", "head")



# ---------------------------------------------------------------- entry points

LOOK = hp.Look(NAME, materials, build_body, build_gear, build_head, build_hat)


def build(bake=True, tex_path=None):
    return hp.build(LOOK, bake, tex_path)


def export(models_dir=None):
    hp.export(LOOK, models_dir)


if __name__ == "__main__" and "--" in sys.argv:
    hp.main(LOOK, HERE)
