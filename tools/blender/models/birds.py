"""Birds (plan village-animals): the hen, the hooded crow and the sparrow on one bird build, each its own skinned
media/models/monsters/animals/<name>.glb (plan skeletal-models) and texture media/textures/monsters/animals/<name>.png.

    CLI:  blender -b --python tools/blender/models/birds.py -- [--export | --export-glb] [--only crow,sparrow]
          --export bakes the textures and writes the .glb files; --export-glb writes the .glb files alone.
    Review: ANIMAL=crow blender -b --python tools/blender/render_sheet.py -- tools/blender/models/birds.py \\
          /tmp/crow "crow_walk@60:0,4" "crow_idle@60:0,12" "crow_fly@30^30:0,2,4,6" "crow_die@60:15"

Blender space: Z up, real metres (the game scales the model to its row's size), the bird faces +Y (monsters.tsv
`facing` 0), its right side +X, its toes on the floor at z 0. The helpers (IK, bone keys, the coat material, the floor
contact) are farm_animals.py's.
Rig: root, body, neck, head, tail, per wing an inner and an outer bone, per leg thigh, shank and foot. The wings lie
folded along the flanks at rest; in flight they turn out level and flap (the outer bone lagging the inner).
Clips (about 14 frames a second; a loop's key N is key 0; the clip set `animal`, model_info.h ANIMAL_CLIPS):
  walk  two steps (the sparrow hops, both feet together), the head bobbing with them.
  idle  looks about, bends to peck the ground three times, straightens; starts and ends upright.
  fly   FLY frames, one wing beat: the wings level, down and up, the legs tucked back, the tail spread (the game shows
        it while the bird is aloft: it takes wing to flee and lands where it lost the party, monsters.h).
  att   the hen alone (plan animals-fight-back; the others fight on the wing): it stretches up, the wings half open, and
        darts its beak at the enemy twice.
  die   once, the last frame held: it topples onto its side, a wing half open.
"""

import importlib
import math
import os
import sys

import bpy
from mathutils import Matrix
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import farm_animals as fa  # noqa: E402

importlib.reload(common)
importlib.reload(fa)
from common import Builder, ellipsoid, smoothstep, tube  # noqa: E402
from farm_animals import Skin, euler, frame, insert_keys, interpolate, key_bones, finish, mark_hard, organic, rot_about, solve_leg  # noqa: E402

UP, FWD = V((0, 0, 1)), V((0, 1, 0))
REVIEW_VIEW = {"target": (0, 0, 0.15), "ortho": 0.8, "res": (560, 340)}

# Per bird, metres: the body (middle height, half width, half length, half height, pitch: tail down -), the neck (base
# and head joint, over the body middle), the head radius, the beak (length, root radius), the tail (length, half
# width, elevation degrees), the wing (length, width), the legs (hip x, hip height over the floor, shank radius), the
# walk (stride, hop), the texture size; colours.
SPECS = {
    "hen": dict(
        body=(0.27, 0.11, 0.16, 0.12, 6), neck0=(0, 0.1, 0.07), head0=(0, 0.14, 0.2), head=0.045, beak=(0.03, 0.012),
        tail=(0.14, 0.07, 55), wing=(0.2, 0.09), leg=(0.05, 0.2, 0.011), stride=0.12, hop=False, tex=512, comb=True, wild=False,
        view={"target": (0, 0.02, 0.3), "ortho": 1.0},
        col=dict(back=(0.36, 0.14, 0.05), side=(0.5, 0.24, 0.09), belly=(0.58, 0.32, 0.14), head=(0.52, 0.24, 0.08),
                 wing=(0.3, 0.12, 0.05), tail=(0.12, 0.08, 0.05), beak=(0.78, 0.62, 0.25), legs=(0.8, 0.64, 0.24),
                 comb=(0.75, 0.06, 0.05), eye=(0.5, 0.3, 0.05))),
    "crow": dict(
        body=(0.15, 0.06, 0.11, 0.065, -12), neck0=(0, 0.08, 0.04), head0=(0, 0.12, 0.08), head=0.036, beak=(0.05, 0.012),
        tail=(0.15, 0.04, -12), wing=(0.24, 0.07), leg=(0.03, 0.11, 0.006), stride=0.1, hop=False, tex=512, comb=False,
        view={"target": (0, 0, 0.13), "ortho": 0.6},
        col=dict(back=(0.36, 0.36, 0.36), side=(0.44, 0.44, 0.44), belly=(0.5, 0.5, 0.5), head=(0.03, 0.03, 0.035),
                 wing=(0.035, 0.035, 0.04), tail=(0.03, 0.03, 0.035), beak=(0.03, 0.03, 0.03), legs=(0.04, 0.04, 0.04),
                 eye=(0.02, 0.02, 0.02))),
    "sparrow": dict(
        body=(0.075, 0.03, 0.05, 0.033, -8), neck0=(0, 0.035, 0.018), head0=(0, 0.05, 0.035), head=0.019, beak=(0.012, 0.006),
        tail=(0.06, 0.017, 5), wing=(0.08, 0.03), leg=(0.015, 0.05, 0.003), stride=0.05, hop=True, tex=512, comb=False,
        view={"target": (0, 0, 0.06), "ortho": 0.28},
        col=dict(back=(0.3, 0.19, 0.1), side=(0.42, 0.3, 0.18), belly=(0.62, 0.58, 0.52), head=(0.4, 0.38, 0.36),
                 wing=(0.32, 0.2, 0.1), tail=(0.2, 0.13, 0.08), beak=(0.12, 0.1, 0.08), legs=(0.5, 0.38, 0.3),
                 eye=(0.02, 0.02, 0.02))),
}
WALK_FRAMES, IDLE_FRAMES, FLY_FRAMES, DIE_FRAMES, ATT_FRAMES = 16, 40, 8, 16, 14


def materials(name, col):
    M = {k: common.make_material(name + "_" + k, ("solid", k), col) for k in col if col[k] is not None and k not in ("back", "side", "belly")}
    M["coat"] = fa.coat_material(name + "_coat", col)
    return M


class Bird:
    def __init__(self, name):
        self.name = name
        s = self.s = SPECS[name]
        cz, rx, ry, rz, pitch = s["body"]
        self.cz, self.rx, self.ry, self.rz = cz, rx, ry, rz
        self.mid = V((0, 0, cz))
        self.body_rest = Matrix.Translation(self.mid) @ euler(pitch).to_4x4()
        self.neck0 = self.mid + V(s["neck0"])
        self.head0 = self.mid + V(s["head0"])
        self.tail0 = self.body_rest @ V((0, -ry * 0.85, rz * 0.2))
        hx, hz, _ = s["leg"]
        self.legs = []
        for sd in (1, -1):
            n = ".R" if sd > 0 else ".L"
            hip = V((hx * sd, -0.1 * ry, hz))
            foot = V((hx * sd, 0.0, 0.012 * hz / 0.2 + 0.002))
            d = (hip - foot).length
            self.legs.append(dict(name=n, s=sd, hip=hip, foot=foot, a=0.55 * d, b=0.55 * d, bend=V((0, 1, 0)), phase=0.0 if sd > 0 else 0.5))
        wl, _ = s["wing"]
        self.wings = []
        for sd in (1, -1):
            sh = self.body_rest @ V((rx * 0.8 * sd, ry * 0.35, rz * 0.35))
            fold = (self.body_rest.to_3x3() @ V((0.08 * sd, -1, -0.12))).normalized()
            self.wings.append(dict(name=".R" if sd > 0 else ".L", s=sd, shoulder=sh, fold=fold, a=wl * 0.45, b=wl * 0.55))

    # ------------------------------------------------ geometry

    def build_body(self, b, M):
        rx, ry, rz = self.rx, self.ry, self.rz
        # A teardrop: narrow and high at the tail, the breast full and low in front, the shoulders up into the neck.
        keys = [((0, -ry * 1.05, 0.3 * rz), 0.2 * rx, 0.15 * rz), ((0, -0.75 * ry, 0.18 * rz), 0.6 * rx, 0.5 * rz), ((0, -0.35 * ry, 0.05 * rz), 0.92 * rx, 0.85 * rz),
                ((0, 0.1 * ry, -0.04 * rz), rx, rz), ((0, 0.5 * ry, -0.06 * rz), 0.95 * rx, 0.95 * rz), ((0, 0.82 * ry, 0.08 * rz), 0.7 * rx, 0.72 * rz),
                ((0, ry, 0.3 * rz), 0.35 * rx, 0.4 * rz)]
        b.add(common.transform(tube(keys, sub=4, n=20, ref=UP), lambda v: self.body_rest @ v), M["coat"], "body")
        r = self.s["head"]
        n0, h0 = self.neck0, self.head0
        nk = [(n0 + (n0 - h0) * 0.3, r * 1.25, r * 1.3), (n0, r * 1.1, r * 1.15), (h0, r * 0.85, r * 0.9)]
        w = fa.chain_weights([nk[0][0], n0, h0, h0 + V((0, 0.5 * r, 0))], ["body", "neck", "head"], blend=0.3 * r)
        b.add(tube(nk, sub=2, n=12, ref=UP), M["coat"] if self.name != "crow" else M["head"], w, tag="neck")

    def build_head(self, b, M):
        r, (bl, br) = self.s["head"], self.s["beak"]
        h0 = self.head0
        c = h0 + V((0, 0.2 * r, 0.25 * r))
        b.add(ellipsoid(c, (r * 0.9, r, r * 1.1), n=14, rings=7, axis=FWD, ref=UP), M["head"], "head", tag="head")
        root = c + V((0, r * 0.85, -0.15 * r))
        mark_hard(b, lambda: b.add(tube([(root - V((0, br, 0)), br, br * 0.9), (root + V((0, bl * 0.6, -bl * 0.08)), br * 0.6, br * 0.55),
                                         (root + V((0, bl, -bl * 0.22)), br * 0.08, br * 0.08)], sub=2, n=10, ref=UP), M["beak"], "head", tag="head"))
        for sd in (1, -1):
            mark_hard(b, lambda sd=sd: b.add(ellipsoid(c + V((r * 0.72 * sd, r * 0.35, r * 0.2)), (r * 0.22,) * 3, n=8, rings=5), M["eye"], "head", tag="head"))
        first = len(b.verts)
        if self.s["comb"]:
            for k in range(4):
                y = r * (0.55 - 0.32 * k)
                b.add(ellipsoid(c + V((0, y, r * (1.0 + 0.12 * math.sin(k + 1)))), (r * 0.12, r * 0.22, r * 0.32), n=8, rings=5, axis=UP, ref=FWD),
                      M["comb"], "head", tag="head")
            for sd in (1, -1):
                b.add(ellipsoid(root + V((0.012 * sd, -r * 0.1, -r * 0.6)), (r * 0.1, r * 0.22, r * 0.38), n=8, rings=5, axis=UP, ref=FWD), M["comb"], "head",
                      tag="head")
        b.hard.update(range(first, len(b.verts)))

    def build_tail(self, b, M):
        """Hard: a flat tail of the bird's (a fan of arched feathers for the hen)."""
        tl, tw, el = self.s["tail"]
        t0 = self.tail0
        first = len(b.verts)
        if self.name == "hen":
            for k in range(7):
                a = math.radians(-30 + 10 * k)
                up = V((math.sin(a) * 0.5, -math.cos(math.radians(el)), math.sin(math.radians(el)))).normalized()
                back = V((math.sin(a) * 0.5, -1, -0.25)).normalized()
                p1 = t0 + up * tl * 0.6
                p2 = p1 + (up + back).normalized() * tl * 0.45
                p3 = p2 + back * tl * 0.35
                side = V((math.cos(a), 0, 0))
                b.add(tube([(t0, tw * 0.25, tw * 0.07), (p1, tw * 0.3, tw * 0.05), (p2, tw * 0.28, tw * 0.04), (p3, tw * 0.05, tw * 0.02)], sub=3, n=8,
                           ref=side.cross(up).normalized()), M["tail"], "tail", tag="tail")
            self.tail_tip = t0 + V((0, -1, 1)).normalized() * tl
        else:
            d = (self.body_rest.to_3x3() @ V((0, -math.cos(math.radians(el)), math.sin(math.radians(el))))).normalized()
            keys = [(t0, tw * 0.5, tw * 0.2), (t0 + d * tl * 0.5, tw * 0.9, tw * 0.12), (t0 + d * tl, tw, tw * 0.06)]
            b.add(tube(keys, sub=2, n=10, ref=UP), M["tail"], "tail", tag="tail")
            self.tail_tip = t0 + d * tl
        b.hard.update(range(first, len(b.verts)))

    def build_wings(self, b, M):
        _, ww = self.s["wing"]
        for w in self.wings:
            sh, d = w["shoulder"], w["fold"]
            elbow = sh + d * w["a"]
            tip = elbow + d * w["b"]
            x = V((w["s"], 0, 0))
            for (p0, p1, bone, wide) in ((sh, elbow, "wing1" + w["name"], ww), (elbow - d * 0.15 * w["a"], tip, "wing2" + w["name"], ww * 0.8)):
                keys = [(p0, wide * 0.35, wide * 0.2), (p0.lerp(p1, 0.35), wide * 0.5, wide * 0.17), (p0.lerp(p1, 0.75), wide * 0.38, wide * 0.1),
                        (p1, wide * 0.12, wide * 0.04)]
                # Flat: wide along the body's up (the plate lies against the flank), thin across.
                geo = tube(keys, sub=2, n=10, ref=x)
                geo = common.transform(geo, lambda v, p0=p0: v + x * 0.1 * wide)
                mark_hard(b, lambda geo=geo, bone=bone: b.add(geo, M["wing"], bone, tag="wing"))

    def build_legs(self, b, M):
        rs = self.s["leg"][2]
        for leg in self.legs:
            knee, normal, foot = solve_leg(leg["hip"], leg["foot"], leg["a"], leg["b"], leg["bend"])
            n = leg["name"]
            b.add(tube([(leg["hip"], rs * 3.5, rs * 3.5), (knee, rs * 2.2, rs * 2.2)], sub=1, n=8, ref=normal), M["coat"], "thigh" + n, tag="leg")
            first = len(b.verts)
            b.add(tube([(knee, rs * 1.3, rs * 1.3), (foot, rs, rs)], sub=1, n=8, ref=normal), M["legs"], "shank" + n, tag="leg")
            toe = (leg["hip"].z) * 0.35
            for yaw in (-35, 0, 35, 180):
                a = math.radians(yaw)
                d = V((math.sin(a) * -1, math.cos(a), 0))
                ln = toe * (0.6 if yaw == 180 else 1.0)
                b.add(tube([(foot, rs * 0.9, rs * 0.7), (V((foot.x, foot.y, rs * 0.6)) + d * ln, rs * 0.5, rs * 0.4)], sub=1, n=6, ref=UP), M["legs"],
                      "foot" + n, tag="leg")
            b.hard.update(range(first, len(b.verts)))

    # ------------------------------------------------ rig

    def build_rig(self, coll):
        arm = bpy.data.armatures.new(self.name + "_rig")
        rig = bpy.data.objects.new(self.name + "_rig", arm)
        coll.objects.link(rig)
        for o in bpy.context.view_layer.objects:
            o.select_set(False)
        bpy.context.view_layer.objects.active = rig
        rig.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        eb = arm.edit_bones

        def bone(name, head, tail_, x_axis, parent):
            e = eb.new(name)
            e.head, e.tail = V(head), V(tail_)
            e.align_roll(V(x_axis).cross((e.tail - e.head).normalized()))
            if parent:
                e.parent = eb[parent]

        X = (1, 0, 0)
        r = self.s["head"]
        bone("root", (0, 0, 0), (0, self.ry, 0), X, None)
        bone("body", self.mid, self.mid + V((0, self.ry, 0)), X, "root")
        bone("neck", self.neck0, self.head0, X, "body")
        bone("head", self.head0, self.head0 + V((0, 2 * r, 0)), X, "neck")
        bone("tail", self.tail0, self.tail_tip, X, "body")
        for w in self.wings:
            elbow = w["shoulder"] + w["fold"] * w["a"]
            bone("wing1" + w["name"], w["shoulder"], elbow, UP, "body")
            bone("wing2" + w["name"], elbow, elbow + w["fold"] * w["b"], UP, "wing1" + w["name"])
        for leg in self.legs:
            knee, normal, foot = solve_leg(leg["hip"], leg["foot"], leg["a"], leg["b"], leg["bend"])
            n = leg["name"]
            bone("thigh" + n, leg["hip"], knee, normal, "body")
            bone("shank" + n, knee, foot, normal, "thigh" + n)
            bone("foot" + n, foot, foot + V((0, 0.3 * leg["hip"].z, 0)), X, "shank" + n)
        bpy.ops.object.mode_set(mode="OBJECT")
        for pb in rig.pose.bones:
            pb.rotation_mode = "QUATERNION"
        return rig

    # ------------------------------------------------ poses

    REST = dict(x=0.0, y=0.0, z=0.0, pitch=0.0, roll=0.0, yaw=0.0, np=0.0, ny=0.0, nf=0.0, hp=0.0, hy=0.0, hr=0.0, tp=0.0,
                spread=0.0, flap=0.0, lag=0.0, plant=1.0, tuck=0.0)

    def walk_params(self, t):
        p = dict(self.REST)
        S, hop = self.s["stride"], self.s["hop"]
        feet = {}
        steps = 2
        for leg in self.legs:
            ph = (steps * t + (0.0 if hop else leg["phase"])) % 1.0
            duty = 0.55 if hop else 0.6
            if ph < duty:
                f = leg["foot"] + V((0, S * (0.5 - ph / duty), 0))
            else:
                k = (ph - duty) / (1 - duty)
                f = leg["foot"] + V((0, S * (smoothstep(0, 1, k) - 0.5), (0.5 if hop else 0.3) * S * math.sin(math.pi * k)))
            feet[leg["name"]] = f
        w = 2 * math.pi * steps * t
        if hop:  # the body leaves the floor with the feet
            lift = max(0.0, math.sin(math.pi * max(0.0, ((steps * t) % 1.0 - 0.55) / 0.45))) * 0.5 * S
            p.update(z=lift, pitch=4 * math.sin(w))
        else:
            p.update(z=0.01 * self.cz * math.cos(2 * w), roll=3 * math.sin(w), yaw=3 * math.cos(w))
        # The head bobs: held back while a foot stands, thrust forward with the step.
        p.update(nf=0.25 * self.s["head"] * math.sin(2 * w if not hop else w), tp=4 * math.sin(2 * w))
        p["feet"] = feet
        return p

    def idle_params(self, f, frames):
        u = f / frames
        down = smoothstep(0.3, 0.4, u) * (1 - smoothstep(0.78, 0.88, u))
        peck = max(0.0, math.sin(2 * math.pi * 3 * (u - 0.4) / 0.38)) * down if 0.4 <= u <= 0.78 else 0.0
        look = math.sin(2 * math.pi * u) * (1 - down)
        return dict(self.REST, pitch=-28 * down - 8 * peck, np=-35 * down - 15 * peck, hp=-20 * down - 10 * peck, ny=25 * look, hy=15 * look,
                    hr=10 * math.sin(4 * math.pi * u) * (1 - down), tp=10 * down)

    def fly_params(self, f, frames):
        u = f / frames
        flap = math.cos(2 * math.pi * u)
        return dict(self.REST, z=0.4 * self.cz, pitch=10, spread=1.0, flap=flap, lag=math.cos(2 * math.pi * u - 0.9), plant=0.0, tuck=1.0,
                    np=-6, hp=8, tp=-8)

    def att_params(self, f, frames):
        u = f / frames
        up = smoothstep(0.0, 0.15, u) * (1 - smoothstep(0.85, 1.0, u))
        dart = sum(math.exp(-(((u - at) / 0.075) ** 2)) for at in (0.36, 0.7))
        return dict(self.REST, y=0.35 * self.ry * dart, pitch=14 * up - 24 * dart, nf=0.5 * self.s["head"] * dart, np=12 * up - 30 * dart, hp=-8 * up + 6 * dart,
                    tp=12 * up, spread=0.55 * up, flap=0.25 + 0.35 * math.sin(6 * math.pi * u) * up, lag=0.1)

    def die_keys(self, frames):
        e = frames - 1
        return [(0, {}), (int(e * 0.3), dict(pitch=15, np=10, roll=-20, spread=0.4, flap=0.6, lag=0.6, plant=0.5)),
                (int(e * 0.6), dict(roll=-80, np=-20, hp=-20, spread=0.5, flap=0.4, lag=0.2, plant=0.0, tuck=0.3)),
                (e, dict(roll=-90, np=-30, hp=-25, hr=-10, spread=0.35, flap=0.0, lag=0.0, plant=0.0, tuck=0.5))]

    def pose_matrices(self, rest, p):
        B = Matrix.Translation(V((p["x"], p["y"], p["z"]))) @ rot_about(self.mid, euler(p["pitch"], p["roll"], p["yaw"]))
        N = B @ Matrix.Translation(V((0, p["nf"], 0))) @ rot_about(self.neck0, euler(p["np"], 0, p["ny"]))
        H = N @ rot_about(self.head0, euler(p["hp"], p["hr"], p["hy"]))
        Tl = B @ rot_about(self.tail0, euler(p["tp"]))
        mats = {"root": rest["root"], "body": B @ rest["body"], "neck": N @ rest["neck"], "head": H @ rest["head"], "tail": Tl @ rest["tail"]}
        R = B.to_3x3()
        for w in self.wings:
            sd, n = w["s"], w["name"]
            fold, side = w["fold"], self.body_rest.to_3x3() @ UP
            elbow0 = w["shoulder"] + fold * w["a"]
            # Spread: the wing turns from folded along the flank (wide side up) to level out sideways (wide side
            # forward), then flaps round the body's axis; the outer bone lags.
            a1 = math.radians(50 * p["flap"])
            a2 = math.radians(50 * p["flap"] + 25 * (p["lag"] - p["flap"]))
            out1 = V((sd * math.cos(a1), -0.15, math.sin(a1))).normalized()
            out2 = V((sd * math.cos(a2), -0.25, math.sin(a2))).normalized()
            k = smoothstep(0, 1, p["spread"])
            d1 = (R @ fold.lerp(out1, k)).normalized()
            d2 = (R @ fold.lerp(out2, k)).normalized()
            x1 = (R @ side.lerp(V((0, 1, 0)), k)).normalized()
            sh = B @ w["shoulder"]
            el = sh + d1 * w["a"]
            mats["wing1" + n] = frame(sh, d1, x1) @ frame(w["shoulder"], fold, side).inverted() @ rest["wing1" + n]
            mats["wing2" + n] = frame(el, d2, x1) @ frame(elbow0, fold, side).inverted() @ rest["wing2" + n]
        for leg in self.legs:
            n = leg["name"]
            knee0, normal0, foot0 = solve_leg(leg["hip"], leg["foot"], leg["a"], leg["b"], leg["bend"])
            hip = B @ leg["hip"]
            if "feet" in p:
                target = p["feet"][n]
            else:
                tucked = leg["foot"] + V((0, -0.7 * (leg["hip"].z), 0.55 * leg["hip"].z)) * p["tuck"]
                target = leg["foot"].lerp(B @ tucked, 1 - p["plant"])
            knee, normal, foot = solve_leg(hip, target, leg["a"], leg["b"], R @ leg["bend"])
            mats["thigh" + n] = frame(hip, knee - hip, normal) @ frame(leg["hip"], knee0 - leg["hip"], normal0).inverted() @ rest["thigh" + n]
            mats["shank" + n] = frame(knee, foot - knee, normal) @ frame(knee0, foot0 - knee0, normal0).inverted() @ rest["shank" + n]
            on_floor = "feet" in p and target.z <= leg["foot"].z + 0.002
            fwd = V((0, 1, 0)) if on_floor else (foot - knee).normalized().lerp(R @ V((0, 1, 0)), 0.3).normalized()
            mats["foot" + n] = frame(foot, fwd, R @ V((1, 0, 0))) @ frame(foot0, V((0, 1, 0)), V((1, 0, 0))).inverted() @ rest["foot" + n]
        return mats

    def clips(self):
        n = self.name
        att = [] if self.s.get("wild", True) else [(n + "_att", "_att", ATT_FRAMES)]
        return [(n + "_walk", "", WALK_FRAMES), (n + "_idle", "_idle", IDLE_FRAMES)] + att + [(n + "_die", "_die", DIE_FRAMES), (n + "_fly", "_fly", FLY_FRAMES)]

    def make_actions(self, rig, b):
        rest = {bn.name: bn.matrix_local.copy() for bn in rig.data.bones}
        lying = Skin(b, rest, ())
        rig.animation_data_create()
        acts = {}
        for name, suffix, frames in self.clips():
            act = bpy.data.actions.get(name)
            if act:
                bpy.data.actions.remove(act)
            act = bpy.data.actions.new(name)
            act.use_fake_user = True
            rig.animation_data.action = act
            die = suffix == "_die"
            for f in range((frames - 1 if die else frames) + 1):
                if suffix == "":
                    p = self.walk_params(f / frames)
                elif suffix == "_idle":
                    p = self.idle_params(f, frames)
                elif suffix == "_att":
                    p = self.att_params(f, frames)
                elif suffix == "_fly":
                    p = self.fly_params(f, frames)
                else:
                    p = interpolate(self.die_keys(frames), f, self.REST)
                mats = self.pose_matrices(rest, p)
                if die:  # lying: its lowest point on the floor
                    S = Matrix.Translation(V((0, 0, -lying.lowest(mats))))
                    mats = {k: S @ m for k, m in mats.items()}
                key_bones(rig, mats)
                insert_keys(rig, f)
            acts[name] = act
        return acts


def build(bake=True, name=None, tex_path=None):
    global REVIEW_VIEW
    name = name or os.environ.get("ANIMAL", "crow")
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    bd = Bird(name)
    REVIEW_VIEW = dict(SPECS[name]["view"], res=(560, 340))
    coll = common.clear_collection(name + "_new")
    M = materials(name, SPECS[name]["col"])
    b = Builder()
    b.hard = set()
    bd.build_body(b, M)
    bd.build_head(b, M)
    bd.build_tail(b, M)
    bd.build_wings(b, M)
    bd.build_legs(b, M)
    rig = bd.build_rig(coll)
    high = common.finish_mesh(b, coll, name + "_high")
    soft, rigid = organic(high, b.hard, 0.025 * bd.ry, 900, name + "_new")
    obj = finish(soft, rigid, tex_path or os.path.join(bpy.app.tempdir or "/tmp", name + "_preview.png"), SPECS[name]["tex"], 0.15 * bd.ry, bake,
                 M["coat"])
    common.rig_object(obj, rig)
    acts = bd.make_actions(rig, b)
    rig.animation_data.action = acts[name + "_walk"]
    scene = bpy.context.scene
    scene.frame_start, scene.frame_end = 0, WALK_FRAMES - 1
    scene.frame_set(0)
    print("{}: {} verts, {} tris".format(name, len(obj.data.vertices), common.tri_count(obj)))
    return obj, rig


def export(name):
    common.export_glb(bpy.data.objects[name + "_new"], bpy.data.objects[name + "_rig"], name, Bird(name).clips(), "monsters", fa.MODELS_DIR)


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    names = args[args.index("--only") + 1].split(",") if "--only" in args else list(SPECS)
    for n in names:
        if "--export" in args:
            build(name=n, tex_path=os.path.join(fa.TEX_DIR, n + ".png"))
            export(n)
        else:
            build(bake=False, name=n)
            if "--export-glb" in args:
                export(n)
