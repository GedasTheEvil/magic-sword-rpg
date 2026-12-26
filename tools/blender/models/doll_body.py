"""The paper doll's human bodies (plan inventory-screen, round 3): MPFB2 (MakeHuman for Blender, extension
`bl_ext.blender_org.mpfb`, its base mesh and targets CC0) builds them, paper_doll.py dresses and renders them.

One reference human (neutral sex) gets MPFB's default rig and the doll's one pose (MM8's relaxed stance: arms down,
the right forearm forward with the fist closed round an upright grip, the left forearm forward for the shield, the
weight on the right leg, the head turned a little). Every portrait's body is its own MPFB human (sex, age, muscle,
weight, race from MACROS), scaled to the reference's height, its arms, hands, lower legs and feet replaced by the
reference's (so a weapon, a sleeve and a boot fit every body: MM6's rule, one picture for all), and posed by the
reference's rig (the same mesh topology, the same weights). The envelope (`envelope`) is, per vertex, the outermost of
all the posed bodies: the armour is built on it, so it fits the widest at each part.

Blender space as paper_doll.py: Z up, metres, the figure faces -Y, its right (the main hand) at -X. Not yet turned by
paper_doll.YAW (its `pose` does that to every layer).
"""

import math
import os

import bmesh
import bpy
from mathutils import Matrix
from mathutils import Vector as V

import bl_ext.blender_org.mpfb as mpfb
from bl_ext.blender_org.mpfb.services.humanservice import HumanService
from bl_ext.blender_org.mpfb.services.targetservice import TargetService

# MPFB's own default race mix (a third each, TargetService.get_default_macro_info_dict): the variety faces 0 to 7 and the
# reference keep it pinned, so they render as before plan baltic-faces.
OLD_MIX = dict(asian=0.33, caucasian=0.33, african=0.33)
# The peoples' looks (plan baltic-faces, design.md Looks of the peoples): a race mix and the face targets every face of
# that people starts from (a face's own `targets` add to them). A body that names neither a people nor a race is
# Baltic: the game's land.
PEOPLES = {
    # Thin lips and a narrow mouth, a straight, fairly narrow nose, a marked brow, broad high cheekbones; a touch of
    # the east (Finno-Ugric) in the mix.
    "baltic": dict(
        race=dict(caucasian=0.9, asian=0.05, african=0.05),
        targets={
            "mouth/mouth-upperlip-volume-decr": 1.6, "mouth/mouth-lowerlip-volume-decr": 1.5,
            "mouth/mouth-upperlip-height-decr": 1.2, "mouth/mouth-lowerlip-height-decr": 1.0,
            "mouth/mouth-scale-horiz-decr": 0.4, "mouth/mouth-cupidsbow-decr": 0.4,
            "nose/nose-scale-horiz-decr": 0.35, "nose/nose-flaring-decr": 0.5, "nose/nose-nostrils-width-decr": 0.4,
            "nose/nose-width1-decr": 0.25, "nose/nose-width2-decr": 0.3, "nose/nose-hump-decr": 0.2,
            "nose/nose-scale-depth-incr": 0.2,
            "eyebrows/eyebrows-trans-forward": 0.5, "forehead/forehead-nubian-incr": 0.2,
            "cheek/l-cheek-bones-incr": 0.7, "cheek/r-cheek-bones-incr": 0.7,
            "cheek/l-cheek-trans-up": 0.3, "cheek/r-cheek-trans-up": 0.3,
        },
        # The lips' paint (paper_doll.paint_skin): paler, only their core (the lips group's weight from `core` up,
        # at most `strength`): the old paint's soft edge made thin lips look full.
        lips=dict(tint=(0.88, 0.64, 0.6), core=0.5, strength=0.8),
    ),
    # (plan germanic-faces) Settlers and knights from the west, much like the Balts: a longer, narrower face, a higher,
    # narrower nose with a marked bridge, a stronger chin and jaw, deeper-set eyes, thin lips.
    "germanic": dict(
        race=dict(caucasian=0.94, asian=0.02, african=0.04),
        targets={
            "mouth/mouth-upperlip-volume-decr": 1.7, "mouth/mouth-lowerlip-volume-decr": 1.5,
            "mouth/mouth-upperlip-height-decr": 1.2, "mouth/mouth-lowerlip-height-decr": 1.0,
            "mouth/mouth-scale-horiz-decr": 0.3, "mouth/mouth-cupidsbow-decr": 0.4,
            "nose/nose-scale-vert-incr": 0.45, "nose/nose-scale-horiz-decr": 0.5, "nose/nose-flaring-decr": 0.6,
            "nose/nose-nostrils-width-decr": 0.5, "nose/nose-width1-decr": 0.4, "nose/nose-width2-decr": 0.45,
            "nose/nose-width3-decr": 0.3, "nose/nose-point-width-decr": 0.4, "nose/nose-hump-incr": 0.45,
            "nose/nose-scale-depth-incr": 0.35,
            "head/head-scale-vert-incr": 0.2, "head/head-scale-horiz-decr": 0.15,
            "chin/chin-height-incr": 0.3, "chin/chin-prominent-incr": 0.35, "chin/chin-bones-incr": 0.35,
            "eyebrows/eyebrows-trans-forward": 0.7, "forehead/forehead-nubian-incr": 0.3,
            "eyes/l-eye-push1-in": 0.4, "eyes/r-eye-push1-in": 0.4,
            "cheek/l-cheek-bones-incr": 0.2, "cheek/r-cheek-bones-incr": 0.2,
            "cheek/l-cheek-volume-decr": 0.3, "cheek/r-cheek-volume-decr": 0.3,
        },
        lips=dict(tint=(0.88, 0.64, 0.6), core=0.5, strength=0.8),
    ),
    # (plan slavic-faces) Neighbours to the east and south, much like the Balts: a broader, rounder face, wide
    # cheekbones, a shorter nose with a softer, wider tip, a fuller lower face; lips thin to medium.
    "slavic": dict(
        race=dict(caucasian=0.9, asian=0.06, african=0.04),
        targets={
            "mouth/mouth-upperlip-volume-decr": 1.1, "mouth/mouth-lowerlip-volume-decr": 0.8,
            "mouth/mouth-upperlip-height-decr": 0.7, "mouth/mouth-lowerlip-height-decr": 0.5,
            "mouth/mouth-scale-horiz-decr": 0.2, "mouth/mouth-cupidsbow-decr": 0.3,
            "nose/nose-scale-vert-decr": 0.35, "nose/nose-point-width-incr": 0.45, "nose/nose-hump-decr": 0.4,
            "nose/nose-point-up": 0.25, "nose/nose-flaring-decr": 0.2, "nose/nose-width1-decr": 0.1,
            "head/head-round": 0.3, "head/head-scale-horiz-incr": 0.15, "head/head-scale-vert-decr": 0.05,
            "cheek/l-cheek-bones-incr": 0.9, "cheek/r-cheek-bones-incr": 0.9,
            "cheek/l-cheek-trans-up": 0.2, "cheek/r-cheek-trans-up": 0.2,
            "cheek/l-cheek-volume-incr": 0.3, "cheek/r-cheek-volume-incr": 0.3,
            "chin/chin-width-incr": 0.3, "eyebrows/eyebrows-trans-forward": 0.3,
        },
        lips=dict(tint=(0.88, 0.62, 0.58), core=0.45, strength=0.8),
    ),
}
DEFAULT_PEOPLE = "baltic"
# The reference: neutral, so the shared arms and legs suit both sexes.
REFERENCE = dict(gender=0.5, age=0.5, muscle=0.55, weight=0.5, height=0.6, race=OLD_MIX)
# Per portrait (tools/portraits.py's FACES order): MPFB's macro sliders (age 0.5 is 25 years, 1.0 is 90; 0.1875 is 11),
# its people (PEOPLES) or race, and the head's targets (MPFB's data/targets/<name>.target.gz: weight). 0 to 7: the
# variety faces (no people, the old mix pinned); 8 to 15: the Baltic faces, the default party's (plan baltic-faces);
# 16 to 19 the Germanic (plan germanic-faces), 20 to 23 the Slavic (plan slavic-faces).
AFRICAN = dict(african=0.85, caucasian=0.1, asian=0.05)
MACROS = [
    dict(race=OLD_MIX, gender=1.0, age=0.48, muscle=0.62, weight=0.5,
         targets={"head/head-oval": 0.3, "chin/chin-prominent-incr": 0.3}),  # 0: a young man
    dict(race=OLD_MIX, gender=0.0, age=0.45, muscle=0.45, weight=0.45, cupsize=0.6, firmness=0.6,
         targets={"head/head-oval": 0.6, "chin/chin-width-decr": 0.3}),  # 1: a young woman
    dict(race=OLD_MIX, gender=1.0, age=0.92, muscle=0.4, weight=0.48,
         targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.3}),  # 2: an old man
    dict(gender=0.0, age=0.56, muscle=0.5, weight=0.5, cupsize=0.55, race=AFRICAN,
         targets={"head/head-oval": 0.5}),  # 3: a woman, dark skin
    dict(race=OLD_MIX, gender=1.0, age=0.6, muscle=0.75, weight=0.58,
         targets={"head/head-square": 0.6, "chin/chin-width-incr": 0.5}),  # 4: a man, black beard
    dict(race=OLD_MIX, gender=0.0, age=0.93, muscle=0.35, weight=0.55, cupsize=0.5, firmness=0.2,
         targets={"head/head-round": 0.4}),  # 5: an old woman
    dict(gender=1.0, age=0.47, muscle=0.66, weight=0.48, race=AFRICAN,
         targets={"head/head-oval": 0.3, "chin/chin-width-incr": 0.3}),  # 6: a young man, dark skin
    dict(race=OLD_MIX, gender=0.0, age=0.52, muscle=0.5, weight=0.47, cupsize=0.55,
         targets={"head/head-invertedtriangular": 0.4}),  # 7: a woman, blonde
    # ---- Baltic (plan baltic-faces): builds within the variety faces' (the envelope, VARIETY), heads from round
    # and broad to long and narrow
    dict(people="baltic", gender=1.0, age=0.36, muscle=0.55, weight=0.44,
         targets={"head/head-oval": 0.6, "head/head-scale-horiz-decr": 0.25, "chin/chin-bones-incr": 0.4,
                  "chin/chin-prominent-incr": 0.4}),  # 8
    dict(people="baltic", gender=1.0, age=0.51, muscle=0.66, weight=0.52,
         targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.4, "chin/chin-width-incr": 0.2}),  # 9
    dict(people="baltic", gender=1.0, age=0.66, muscle=0.72, weight=0.58,
         targets={"head/head-round": 0.8, "head/head-scale-horiz-incr": 0.4, "head/head-fat-incr": 0.5}),  # 10
    dict(people="baltic", gender=1.0, age=0.84, muscle=0.45, weight=0.5,
         targets={"head/head-square": 0.4, "chin/chin-prominent-incr": 0.3}),  # 11
    dict(people="baltic", gender=0.0, age=0.38, muscle=0.45, weight=0.45, cupsize=0.5, firmness=0.6,
         targets={"head/head-oval": 0.5, "chin/chin-width-decr": 0.2}),  # 12
    dict(people="baltic", gender=0.0, age=0.55, muscle=0.47, weight=0.47, cupsize=0.55, firmness=0.55,
         targets={"head/head-round": 0.4, "head/head-scale-horiz-incr": 0.15}),  # 13
    dict(people="baltic", gender=0.0, age=0.66, muscle=0.47, weight=0.53, cupsize=0.6, firmness=0.45,
         targets={"head/head-oval": 0.4, "head/head-scale-vert-incr": 0.2}),  # 14
    dict(people="baltic", gender=0.0, age=0.86, muscle=0.36, weight=0.52, cupsize=0.5, firmness=0.25,
         targets={"head/head-rectangular": 0.3, "chin/chin-prominent-incr": 0.2}),  # 15
    # ---- Germanic (plan germanic-faces): the Order's people, long faces
    dict(people="germanic", gender=1.0, age=0.4, muscle=0.6, weight=0.46,
         targets={"head/head-oval": 0.5, "chin/chin-prominent-incr": 0.2}),  # 16
    dict(people="germanic", gender=1.0, age=0.7, muscle=0.45, weight=0.5,
         targets={"head/head-rectangular": 0.5, "head/head-scale-horiz-decr": 0.1}),  # 17: the Missionary
    dict(people="germanic", gender=0.0, age=0.4, muscle=0.45, weight=0.44, cupsize=0.5, firmness=0.6,
         targets={"head/head-oval": 0.6, "chin/chin-width-decr": 0.2}),  # 18
    dict(people="germanic", gender=0.0, age=0.64, muscle=0.47, weight=0.5, cupsize=0.55, firmness=0.45,
         targets={"head/head-rectangular": 0.3, "head/head-scale-vert-incr": 0.1}),  # 19
    # ---- Slavic (plan slavic-faces): round and broad faces
    dict(people="slavic", gender=1.0, age=0.4, muscle=0.62, weight=0.5,
         targets={"head/head-round": 0.4, "chin/chin-prominent-incr": 0.2}),  # 20
    dict(people="slavic", gender=1.0, age=0.66, muscle=0.7, weight=0.56,
         targets={"head/head-square": 0.5, "head/head-scale-horiz-incr": 0.2, "chin/chin-width-incr": 0.2}),  # 21
    dict(people="slavic", gender=0.0, age=0.4, muscle=0.45, weight=0.47, cupsize=0.55, firmness=0.6,
         targets={"head/head-round": 0.5, "head/head-fat-incr": 0.2}),  # 22
    dict(people="slavic", gender=0.0, age=0.64, muscle=0.47, weight=0.53, cupsize=0.6, firmness=0.45,
         targets={"head/head-round": 0.4, "head/head-scale-horiz-incr": 0.15}),  # 23
]
VARIETY = 8  # the first 8 bodies: the variety faces; the envelope (the armour's base) is theirs
TARGETS = os.path.join(os.path.dirname(os.path.abspath(mpfb.__file__)), "data", "targets")
HEIGHT = 1.8  # every body's height before the pose (metres)

# The bones whose vertices come from the reference in every body.
SHARED = ("upperarm01", "upperarm02", "lowerarm01", "lowerarm02", "wrist", "finger", "metacarpal",
          "lowerleg01", "lowerleg02", "foot", "toe")


def macro_dict(**kw):
    """MPFB's macro sliders of a body (a MACROS entry, a villager's): its race its own, else its people's (none: the
    default people's)."""
    m = TargetService.get_default_macro_info_dict()
    kw = dict(kw)
    race = kw.pop("race", None)
    people = kw.pop("people", None) or DEFAULT_PEOPLE
    kw.pop("targets", None)
    kw.pop("lines", None)
    m.update(kw)
    m["race"] = dict(race or PEOPLES[people]["race"])
    return m


def load_targets(ob, targets):
    """MPFB's targets (name -> weight) onto the human `ob`, a weight above 1 too (a shape key's slider stops at 1 by
    default: MPFB's load_target alone clamps it)."""
    for name, w in targets.items():
        key = TargetService.load_target(ob, os.path.join(TARGETS, name + ".target.gz"), weight=0.0)
        key.slider_max = max(1.0, w)
        key.value = w


def people_of(macros):
    """A body's people (a PEOPLES key): its own, none for a body with a race of its own (a variety face), else the
    default people."""
    return macros.get("people") or (None if "race" in macros else DEFAULT_PEOPLE)


# An old face (plan women-headdress): MPFB's age slider alone leaves it smooth. From AGED_FROM (about 52 years) to
# AGED_FULL (about 78) the skin gets its lines (paper_doll.paint_skin) and the head these targets.
AGED_FROM, AGED_FULL = 0.71, 0.91
AGED = {"head/head-age-incr": 0.7, "eyes/l-eye-bag-incr": 0.7, "eyes/r-eye-bag-incr": 0.7,
        "eyes/l-eye-eyefold-down": 0.35, "eyes/r-eye-eyefold-down": 0.35,
        "cheek/l-cheek-trans-down": 0.35, "cheek/r-cheek-trans-down": 0.35,
        "cheek/l-cheek-volume-decr": 0.4, "cheek/r-cheek-volume-decr": 0.4,
        "mouth/mouth-angles-down": 0.35, "neck/neck-double-incr": 0.25}


def lines_of(macros):
    """How lined a body's face is, 0 to 1: by its age, or its own `lines`."""
    if "lines" in macros:
        return macros["lines"]
    t = max(0.0, min(1.0, (macros.get("age", 0.5) - AGED_FROM) / (AGED_FULL - AGED_FROM)))
    return 0.3 * min(1.0, t * 12) + 0.7 * t if t > 0 else 0.0


def face_targets(macros, extra=None):
    """A body's head targets: its people's (people_of), its age's (AGED), then its own, then `extra` (an expression)."""
    people = people_of(macros)
    out = dict(PEOPLES[people]["targets"]) if people else {}
    lines = lines_of(macros)
    for name, w in AGED.items():
        if lines:
            out[name] = out.get(name, 0.0) + w * lines
    for name, w in list(macros.get("targets", {}).items()) + list((extra or {}).items()):
        out[name] = out.get(name, 0.0) + w
    return out


def coords_of(ob):
    """The mesh's vertex positions with its shape keys (MPFB's targets) mixed, no modifiers."""
    me = ob.data
    if me.shape_keys:
        n = len(me.vertices)
        out = [V() for _ in range(n)]
        basis = me.shape_keys.reference_key
        for i in range(n):
            out[i] = basis.data[i].co.copy()
        for key in me.shape_keys.key_blocks:
            if key == basis or key.value == 0.0:
                continue
            for i in range(n):
                out[i] += (key.data[i].co - basis.data[i].co) * key.value
        return out
    return [v.co.copy() for v in me.vertices]


def body_height(ob, coords):
    g = ob.vertex_groups["body"].index
    zs = [coords[v.index].z for v in ob.data.vertices if any(e.group == g for e in v.groups)]
    return max(zs) - min(zs), min(zs)


def weights_of(ob, prefixes, exact=False):
    """Per vertex: the sum of its weights in the groups whose names start with one of `prefixes` (are, `exact`)."""
    idx = {g.index for g in ob.vertex_groups if (g.name in prefixes if exact else g.name.startswith(prefixes))}
    return [min(1.0, sum(e.weight for e in v.groups if e.group in idx)) for v in ob.data.vertices]


# ---------------------------------------------------------------- the pose


def _update():
    bpy.context.view_layer.update()


def aim(rig, bone, direction):
    """Turns the pose bone (about its head, in world space) so it points along `direction`."""
    pb = rig.pose.bones[bone]
    cur = (pb.tail - pb.head).normalized()
    q = cur.rotation_difference(V(direction).normalized())
    turn(rig, bone, q.to_matrix().to_4x4())


def turn(rig, bone, rot):
    pb = rig.pose.bones[bone]
    h = pb.head.copy()
    pb.matrix = Matrix.Translation(h) @ rot @ Matrix.Translation(-h) @ pb.matrix
    _update()


def twist_for(rig, bone, score):
    """Twists the bone about its own axis to the angle (of 36) where score() is highest."""
    pb = rig.pose.bones[bone]
    axis = (pb.tail - pb.head).normalized()
    best, best_a = None, 0.0
    for k in range(36):
        a = k * math.pi / 18
        turn(rig, bone, Matrix.Rotation(a, 4, axis))
        s = score()
        if best is None or s > best:
            best, best_a = s, a
        turn(rig, bone, Matrix.Rotation(-a, 4, axis))
    turn(rig, bone, Matrix.Rotation(best_a, 4, axis))


def curl(rig, side, amount=1.35):
    """Closes the hand: each finger joint bent towards the palm (the sign that brings its tip nearer the wrist)."""
    wrist = rig.pose.bones["wrist." + side].head
    for f in range(2, 6):
        for j in (1, 2, 3):
            name = "finger%d-%d.%s" % (f, j, side)
            pb = rig.pose.bones[name]
            axis = pb.x_axis.normalized()
            tip = "finger%d-3.%s" % (f, side)
            best = None
            for sgn in (1, -1):
                turn(rig, name, Matrix.Rotation(sgn * amount, 4, axis))
                d = (rig.pose.bones[tip].tail - wrist).length
                turn(rig, name, Matrix.Rotation(-sgn * amount, 4, axis))
                if best is None or d < best[0]:
                    best = (d, sgn)
            turn(rig, name, Matrix.Rotation(best[1] * amount, 4, axis))
    # the thumb over the fingers
    for j, a in ((2, 0.5), (3, 0.6)):
        name = "finger1-%d.%s" % (j, side)
        pb = rig.pose.bones[name]
        axis = pb.x_axis.normalized()
        best = None
        for sgn in (1, -1):
            turn(rig, name, Matrix.Rotation(sgn * a, 4, axis))
            d = (rig.pose.bones["finger1-3.%s" % side].tail - rig.pose.bones["finger3-2.%s" % side].head).length
            turn(rig, name, Matrix.Rotation(-sgn * a, 4, axis))
            if best is None or d < best[0]:
                best = (d, sgn)
        turn(rig, name, Matrix.Rotation(best[1] * a, 4, axis))


HEAD_TURN = 0.2  # radians about Z: the head back towards the camera once the body is turned


def pose(rig):
    """MM8's relaxed stance on the reference rig."""
    for side, sx, fore in (("R", -1, (-0.04, -0.9, -0.42)), ("L", 1, (0.06, -0.92, -0.2))):
        aim(rig, "upperarm01." + side, (sx * 0.16, 0.1, -1.0))
        aim(rig, "upperarm02." + side, (sx * 0.16, 0.1, -1.0))
        aim(rig, "lowerarm01." + side, fore)
        aim(rig, "lowerarm02." + side, fore)
        aim(rig, "wrist." + side, fore)
        # the thumb up: the grip upright
        twist_for(rig, "lowerarm02." + side, lambda s=side: rig.pose.bones["finger1-2." + s].head.z
                  - rig.pose.bones["finger5-1." + s].head.z)
        curl(rig, side)
    aim(rig, "upperleg01.R", (-0.03, 0.02, -1.0))
    aim(rig, "lowerleg01.R", (-0.02, 0.03, -1.0))
    aim(rig, "upperleg01.L", (0.12, -0.2, -1.0))
    aim(rig, "lowerleg01.L", (0.06, 0.16, -1.0))
    head = rig.pose.bones["head"]
    turn(rig, "head", Matrix.Rotation(HEAD_TURN, 4, "Z"))
    return head.head.copy()


# ---------------------------------------------------------------- the bodies


class Bodies:
    """The reference human and its posed rig; `body(n)` portrait n's posed body, `envelope()` the outermost.

    A posed body keeps the whole MPFB mesh (the helpers too: the eyes, the tights, the skirt), vertex for vertex the
    reference's, so `weights(...)` (the reference's groups) select its parts (`region`)."""

    def __init__(self):
        self.ref = HumanService.create_human(macro_detail_dict=macro_dict(**REFERENCE))
        self.ref.name = "reference"
        h, lo = body_height(self.ref, coords_of(self.ref))
        k = HEIGHT / h
        self.ref.data.transform(Matrix.Diagonal(V((k, k, k))).to_4x4() @ Matrix.Translation(V((0, 0, -lo))))
        if self.ref.data.shape_keys:
            for key in self.ref.data.shape_keys.key_blocks:
                for d in key.data:
                    d.co = (d.co - V((0, 0, lo))) * k
        self.ref_coords = coords_of(self.ref)
        self.rig = HumanService.add_builtin_rig(self.ref, "default")
        self.shared = weights_of(self.ref, SHARED)
        self.neck_pivot = pose(self.rig)
        for m in list(self.ref.modifiers):
            if m.type == "MASK":
                self.ref.modifiers.remove(m)
        self.ref.hide_render = True
        self.rig.hide_render = True
        self.eye_verts = [[i for i, w in enumerate(self.weights("helper-%s-eye" % s)) if w > 0.5] for s in "rl"]

    def weights(self, *names):
        """Per vertex: its weight in the reference's groups `names` (summed, at most 1)."""
        return weights_of(self.ref, names, exact=True)

    def rest_coords(self, n, extra=None):
        """Portrait n's body at rest: its own shape (and its head's targets, and `extra` ones: name -> weight) at
        HEIGHT, the shared parts the reference's. `n` may be a macros dict of its own (a villager, villagers.py)."""
        if n is None:
            return self.ref_coords
        macros = n if isinstance(n, dict) else MACROS[n]
        h = HumanService.create_human(macro_detail_dict=macro_dict(**macros))
        load_targets(h, face_targets(macros, extra))
        coords = coords_of(h)
        height, lo = body_height(h, coords)
        coords = [(c - V((0, 0, lo))) * (HEIGHT / height) for c in coords]
        mesh = h.data
        bpy.data.objects.remove(h)
        bpy.data.meshes.remove(mesh)
        self.last_rest = [c.lerp(r, w) for c, r, w in zip(coords, self.ref_coords, self.shared)]
        return self.last_rest  # kept: the asset hair's size (doll_hair.fitted, plan mpfb-hair)

    def posed(self, coords, name):
        """A static mesh object: the whole mesh (helpers too) at `coords`, posed by the reference's rig."""
        ob = self.ref.copy()
        ob.data = self.ref.data.copy()
        bpy.context.scene.collection.objects.link(ob)
        ob.shape_key_clear()
        for v, c in zip(ob.data.vertices, coords):
            v.co = c
        ob.data.update()
        _update()
        dg = bpy.context.evaluated_depsgraph_get()
        me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg), depsgraph=dg)
        me.transform(ob.matrix_world)
        out = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(out)
        old = ob.data
        bpy.data.objects.remove(ob)
        bpy.data.meshes.remove(old)
        for p in me.polygons:
            p.use_smooth = True
        return out

    def body(self, n, name="body", extra=None):
        return self.posed(self.rest_coords(n, extra), name)

    def envelope(self, name="envelope"):
        """Per vertex the outermost of the 8 variety faces' posed bodies (along the reference's normal): the armour's base."""
        ref = self.posed(self.ref_coords, name)
        normals = [v.normal.copy() for v in ref.data.vertices]
        best = [v.co.copy() for v in ref.data.vertices]
        depth = [0.0] * len(best)
        for n in range(VARIETY):  # the later faces' builds stay within these (MACROS)
            ob = self.posed(self.rest_coords(n), "tmp")
            for i, v in enumerate(ob.data.vertices):
                d = (v.co - ref.data.vertices[i].co).dot(normals[i])
                if d > depth[i]:
                    depth[i] = d
                    best[i] = v.co.copy()
            me = ob.data
            bpy.data.objects.remove(ob)
            bpy.data.meshes.remove(me)
        for v, c in zip(ref.data.vertices, best):
            v.co = c
        ref.data.update()
        return ref

    def eyes(self, ob):
        """The posed body's eyeballs: per side (right, left) the centre and the radius."""
        out = []
        for idx in self.eye_verts:
            pts = [ob.data.vertices[i].co for i in idx]
            c = sum(pts, V()) / len(pts)
            out.append((c, sum((p - c).length for p in pts) / len(pts)))
        return out

    def head_frame(self, ob):
        """The matrix from the head's own frame (the eyes' midpoint at the origin, unturned: X right, -Y the face's
        front, Z up) to the posed body's."""
        (r, _), (l, _) = self.eyes(ob)
        turn = self.head_turn()
        mid = turn.inverted() @ ((r + l) / 2)
        return turn @ Matrix.Translation(mid)

    def head_turn(self):
        """The head bone's pose (world space, rest to posed): how the head is turned (and tilted)."""
        pb = self.rig.pose.bones["head"]
        return self.rig.matrix_world @ pb.matrix @ pb.bone.matrix_local.inverted() @ self.rig.matrix_world.inverted()

    def tilt_head(self, degrees, yaw=0.0, pitch=0.0):
        """Turns the head at the neck, in degrees (all 0: back to the doll's pose); the bodies posed after it follow:
        `degrees` tilts it sideways (about the face's forward axis), `yaw` turns it aside (about the up axis, above 0
        towards the figure's left: the picture's right), `pitch` nods it (about the side axis, above 0 down)."""
        pb = self.rig.pose.bones["neck02"]
        if not hasattr(self, "_neck_rest"):
            self._neck_rest = pb.matrix.copy()
        pb.matrix = self._neck_rest
        _update()
        axes = self.head_turn().to_3x3()  # the face's own axes, before any of the turns
        for angle, axis in ((degrees, (0, -1, 0)), (pitch, (1, 0, 0)), (yaw, (0, 0, 1))):
            if angle:
                turn(self.rig, "neck02", Matrix.Rotation(math.radians(angle), 4, (axes @ V(axis)).normalized()))

    def joint(self, bone, tail=False):
        pb = self.rig.pose.bones[bone]
        return (self.rig.matrix_world @ (pb.tail if tail else pb.head)).copy()


def smooth_edges(bm, iterations):
    """Straightens the open edges' zigzags (a region's faces follow the mesh): each boundary vertex moved towards
    its two boundary neighbours' middle, `iterations` times."""
    for _ in range(iterations):
        moves = []
        for v in bm.verts:
            if not v.is_boundary:
                continue
            ns = [e.other_vert(v) for e in v.link_edges if e.is_boundary]
            if len(ns) == 2:
                moves.append((v, v.co * 0.5 + (ns[0].co + ns[1].co) * 0.25))
        for v, co in moves:
            v.co = co


def region(ob, weights, threshold, name, grow=0.0, fill=True, smooth=0):
    """A new object: the faces of `ob` whose vertices all weigh at least `threshold` (`weights` per vertex; a
    function of the vertex index and position: kept if true), moved out along their normals by `grow`, its open
    edges filled (`fill`), their zigzags smoothed (`smooth` iterations). Its vertices keep their index in `ob` as the attribute "orig"."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.verts.ensure_lookup_table()
    orig = bm.verts.layers.int.get("orig")
    if orig is None:  # a region of a region keeps the first one's indices
        orig = bm.verts.layers.int.new("orig")
        for v in bm.verts:
            v[orig] = v.index
    if callable(weights):
        drop = [v for v in bm.verts if not weights(v[orig], v.co)]
    else:
        drop = [v for v in bm.verts if weights[v[orig]] < threshold]
    bmesh.ops.delete(bm, geom=drop, context="VERTS")
    smooth_edges(bm, smooth)
    bm.normal_update()
    for v in bm.verts:
        v.co += v.normal * grow
    if fill:
        bmesh.ops.holes_fill(bm, edges=bm.edges[:], sides=0)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    out = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(out)
    for p in me.polygons:
        p.use_smooth = True
    return out
