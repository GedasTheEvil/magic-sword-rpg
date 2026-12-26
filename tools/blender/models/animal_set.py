"""Animals made from a ready-made set (plan animal-models): Quaternius' Ultimate Animated Animals
(https://quaternius.com/packs/ultimateanimatedanimals.html, CC0) gives the low cage, the rig and the clips; this script
makes the game's animal of them: a skinned media/models/monsters/animals/<name>.glb and its texture. The set's .blend
files stay out of git (docs/plan/references/animals/ in the main folder) and are only read.

    CLI:  tools/render.sh -b --factory-startup --disable-autoexec --python tools/blender/models/animal_set.py -- \\
              --source DIR [--only wolf,cow] [--export | --export-glb]
          --export paints the textures and writes the .glb files; --export-glb: the .glb alone (its UVs come out the same).
    Review: ANIMAL=wolf ANIMAL_SOURCE=DIR tools/render.sh -b --python tools/blender/render_sheet.py -- \\
          tools/blender/models/animal_set.py /tmp/wolf --bake "wolf_walk@90:0,4" "wolf_att@60:0,8,12"

Blender space: as farm_animals.py: Z up, real metres, facing +Y (the source faces -Y and is turned), the feet at z 0.
What is done to the source:
  shape   the cage is fattened so that its subdivided surface passes near its corners (thin legs and ears would shrink
          away), subdivided once, one half kept; sculpted by region (`puff`); the wolf's muzzle is cut open along the
          mouth, with a palate, a tongue and fangs, its lower jaw on a bone of its own; the flat eyes become eyeballs;
          the cow gets an udder. The half is unwrapped, then mirrored: both sides share the texture.
  fur     cards (tufts, alpha-tested as the walkers' hair) where fur is long: `cards`; their normals are the skin's.
  coat    animal_coat.py (run with the system's python3) paints it hair by hair; the occlusion is cast here.
  clips   the source's (`att`: the dogs' bite, the others' headbutt, plan animals-fight-back), its IK baked, sampled so that the feet do not slide at the row's speed: `walk` at the wander's
          pace, `run` (the gallop) at full speed; the feet kept on the floor; the die clip lies on it.
"""

import math
import os
import subprocess
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import importlib  # noqa: E402

import animal_coat  # noqa: E402
import common  # noqa: E402

importlib.reload(common)
importlib.reload(animal_coat)
from common import REPO, ellipsoid, tube  # noqa: E402

MODELS_DIR = os.path.join(REPO, "media", "models", "monsters", "animals")
TEX_DIR = os.path.join(REPO, "media", "textures", "monsters", "animals")
REVIEW_VIEW = {"target": (0, 0, 0.5), "ortho": 2.4, "res": (560, 380)}
CARD_ALPHA = 0.3
FPS = 12.5  # what the engine plays a second (AdvancePlayback: 1.4 frames each 112 ms)

# Per animal: the .blend and its mesh; height: metres at the withers, and where the source has them (its units);
# mats: the source's materials as animal_coat.py's parts; puff: metres outward by region, (part or bone prefix, dz
# weight: 1 the upside alone, -1 the underside, 0 round, metres); tail: length factor; cards: (bone prefix or part,
# tufts a side, length, width, lift 0..1, side of the body: as puff's); speed: metres a second as monsters.tsv has it.
# clips: suffix -> (source action or several, seconds a loop or None: by the stride).
SPECS = {
    "wolf": dict(
        blend="Wolf", height=(0.80, 2.12), size=1024, speed=4.5, mats={"Main_Light": "light", "Nose": "nose", "Eyes_Black": "eye"},
        puff=[("Neck", 0, 0.028), ("Torso", 0, 0.014), ("Tail", 0, 0.012), ("BackLeg", 0, 0.008), ("FrontLowerLeg", 0, -0.005), ("BackLowerLeg", 0, -0.004)], tail=0.62, eye=0.0145, droop=38, smooth=[("cheek", 45)],
        cards=[("Neck", 180, 0.12, 0.08, 0.36, 0), ("Torso3", 70, 0.1, 0.075, 0.3, 0), ("Torso", 90, 0.09, 0.075, 0.22, 0), ("Tail", 120, 0.12, 0.065, 0.36, 0),
               ("BackLeg", 50, 0.08, 0.06, 0.3, 0), ("cheek", 34, 0.07, 0.05, 0.35, 0)],
        mouth=dict(corner=(-2.16, 1.935), front=(-2.62, 1.965), fangs=0.016),
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack", 1.2), "_die": ("Death", 1.5), "_idle": (("Idle", "Idle_2_HeadLow"), 7.0)},
        jaw={"_att": [(0, 0), (0.16, 4), (0.32, 32), (0.42, 34), (0.5, 3), (0.62, 10), (0.8, 0), (1, 0)], "_die": [(0, 0), (0.3, 14), (1, 9)], "_run": [(0, 9), (1, 9)]}),
    "cow": dict(
        blend="Cow", height=(1.28, 4.0), size=1024, speed=2.2, eye=0.027,
        mats={"Muzzle": "nose", "Hooves": "hoof", "Horns": "horn", "Eye_Black": "eye", "Eye_White": "eye", "Main_Light": "light"},
        puff=[("Torso", -1, 0.03), ("FrontLowerLeg", 0, 0.004)], udder=(-0.36, 0.63),
        cards=[("Tail6", 16, 0.2, 0.06, 0.12, 0), ("Tail7", 26, 0.22, 0.07, 0.15, 0), ("poll", 18, 0.08, 0.06, 0.3, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack_Headbutt", 1.3), "_die": ("Death", 1.9), "_idle": (("Idle", "Eating"), 10.0)}),
    # The cow's cage, broader (plan bull): the crest over neck and shoulders, the deep chest and the dewlap are ours.
    "bull": dict(
        blend="Bull", height=(1.34, 4.0), size=1024, speed=2.2, eye=0.027,
        mats={"Muzzle": "nose", "Hooves": "hoof", "Horns": "horn", "Eye_Black": "eye", "Eye_White": "eye", "Main_Light": "light"},
        puff=[("Torso", -1, 0.02), ("Torso3", 1, 0.07), ("Neck1", 1, 0.12), ("Neck2", 1, 0.11), ("Neck3", 1, 0.075), ("Neck1", 0, 0.04), ("Neck2", 0, 0.05), ("Neck3", 0, 0.025), ("Head", 0, 0.01),
              ("Torso3", -1, 0.05), ("Neck1", -1, 0.08), ("Neck2", -1, 0.07), ("FrontShoulder", 0, 0.03), ("FrontUpperLeg", 0, 0.015), ("FrontLowerLeg", 0, 0.006)],
        cards=[("Tail6", 16, 0.2, 0.06, 0.12, 0), ("Tail7", 26, 0.22, 0.07, 0.15, 0), ("poll", 40, 0.09, 0.07, 0.35, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack_Headbutt", 1.3), "_die": ("Death", 1.9), "_idle": (("Idle", "Eating"), 10.0)}),
    "dog_laika": dict(
        blend="Husky", height=(0.56, 2.1), size=1024, speed=4.5, eye=0.0115,
        mats={"Material.006": "nose", "Material.001": "light", "Material.002": "eye", "Material.003": "eye", "Material.004": "eye"},
        puff=[("Neck", 0, 0.012), ("Torso", 0, 0.004), ("Tail", 0, 0.01), ("BackLeg", 0, 0.004)],
        cards=[("Neck", 150, 0.075, 0.055, 0.32, 0), ("Torso3", 50, 0.065, 0.05, 0.26, 0), ("Torso", 60, 0.055, 0.05, 0.2, 0), ("Tail", 130, 0.085, 0.045, 0.4, 0),
               ("BackLeg", 50, 0.055, 0.042, 0.28, 0), ("cheek", 24, 0.045, 0.035, 0.32, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack", 1.1), "_die": ("Death", 1.5), "_idle": (("Idle", "Idle_2"), 6.7)}),
    "dog_spitz": dict(
        blend="ShibaInu", height=(0.42, 2.1), size=1024, speed=4.5, eye=0.0095,
        mats={"Black": "nose", "Main_Light": "light", "Eyes_Black": "eye", "Eyes_White": "eye", "Eyes_Pupil": "eye"},
        puff=[("Neck", 0, 0.018), ("Torso", 0, 0.014), ("Tail", 0, 0.012), ("BackLeg", 0, 0.008), ("FrontUpperLeg", 0, 0.004)],
        cards=[("Neck", 170, 0.07, 0.05, 0.4, 0), ("Torso3", 60, 0.065, 0.048, 0.34, 0), ("Torso", 90, 0.055, 0.045, 0.28, 0), ("Tail", 150, 0.08, 0.04, 0.45, 0),
               ("BackLeg", 60, 0.055, 0.04, 0.34, 0), ("cheek", 28, 0.045, 0.032, 0.4, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack", 1.1), "_die": ("Death", 1.5), "_idle": (("Idle_2", "Idle"), 6.7)}),
    "donkey": dict(
        blend="Donkey", height=(1.12, 3.0), size=1024, speed=2.2, eye=0.021,
        mats={"Main_Light": "light", "Main_Dark": "dark", "Hair": "dark", "Hooves": "hoof", "Muzzle": "nose", "Eye_Dark": "eye", "Eye_White": "eye"},
        puff=[("Torso", -1, 0.02)], forelock=True,
        cards=[("mane", 90, 0.09, 0.06, 0.9, 0), ("Tail5", 20, 0.16, 0.05, 0.12, 0), ("Tail6", 24, 0.17, 0.055, 0.15, 0), ("Tail7", 24, 0.17, 0.055, 0.15, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack_Headbutt", 1.3), "_die": ("Death", 1.8), "_idle": (("Idle", "Eating"), 10.0)}),
    # The forest's game (plan forest-wildlife). walk: metres a second of the wander where 0.4 of the speed would be a trot.
    "deer": dict(
        blend="Deer", height=(1.1, 3.05), size=1024, speed=6.0, walk=1.2, eye=0.019,
        mats={"Hooves": "hoof", "Main_Light": "light", "Eye_Black": "eye", "Eye_White": "eye"},
        puff=[("Torso", 0, 0.012), ("Neck", 0, 0.008), ("BackLeg", 0, 0.012), ("BackUpperLeg", 0, 0.004)],
        cards=[("Neck1", 40, 0.05, 0.04, 0.16, 0), ("Torso", 50, 0.045, 0.04, 0.12, 0), ("Tail", 40, 0.07, 0.035, 0.25, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack_Headbutt", 1.2), "_die": ("Death", 1.5), "_idle": (("Idle", "Eating"), 10.0)}),
    "stag": dict(
        blend="Stag", height=(1.3, 3.3), size=1024, speed=6.0, walk=1.3, eye=0.021, antlers="Stag_Horns",
        mats={"Material.001": "hoof", "Material.003": "light", "Material.011": "eye"},
        puff=[("Torso", 0, 0.014), ("Head", 0, -0.008), ("Neck1", 0, 0.045), ("Neck2", 0, 0.045), ("Neck3", 0, 0.012), ("Neck1", -1, 0.04), ("Neck2", -1, 0.04), ("Torso3", 0, 0.02), ("BackLeg", 0, 0.012)],
        cards=[("Neck1", 150, 0.13, 0.07, 0.22, 0), ("Neck2", 170, 0.13, 0.07, 0.24, 0), ("Neck3", 150, 0.1, 0.06, 0.18, 0), ("Torso3", 50, 0.09, 0.06, 0.16, 0), ("Torso", 40, 0.05, 0.045, 0.12, 0), ("Tail", 40, 0.08, 0.04, 0.25, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack_Headbutt", 1.3), "_die": ("Death", 1.6), "_idle": (("Idle", "Eating"), 12.0)}),
    "fox": dict(
        blend="Fox", height=(0.4, 2.05), size=1024, speed=5.0, walk=1.2, eye=0.0085,
        mats={"Main_Light": "light", "Black": "nose", "Grey": "dark", "Eyes": "eye"},
        puff=[("Neck", 0, 0.012), ("Torso", 0, 0.008), ("Tail", 0, 0.012), ("BackLeg", 0, 0.005)],
        cards=[("Neck", 130, 0.055, 0.04, 0.32, 0), ("Torso3", 50, 0.05, 0.038, 0.26, 0), ("Torso", 70, 0.045, 0.038, 0.2, 0), ("Tail", 230, 0.075, 0.04, 0.4, 0),
               ("BackLeg", 40, 0.04, 0.03, 0.26, 0), ("cheek", 26, 0.035, 0.026, 0.32, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack", 1.1), "_die": ("Death", 1.5), "_idle": (("Idle", "Idle_2"), 8.0)}),
    # The small sturdy horse of the medieval Baltic (plan town-horses); a taller one is its row's `size`. coats: more
    # textures on the same UVs, <name><suffix>.png. Its harness is built and unwrapped with it, so horse_harnessed
    # shares every coat; the plain one leaves its faces out.
    "horse": dict(
        blend="Horse", height=(1.35, 3.3), size=1024, speed=3.5, eye=0.022, coats={"": "horse", "_bay": "horse_bay", "_dark": "horse_dark"},
        mats={"Main_Light": "light", "Main_Dark": "light", "Hair": "dark", "Hooves": "hoof", "Muzzle": "nose", "Eye_Black": "eye", "Eye_White": "eye"},
        puff=[("Torso", -1, 0.05), ("Torso", 0, 0.012), ("Neck", 0, 0.02), ("FrontUpperLeg", 0, 0.01), ("BackUpperLeg", 0, 0.008), ("FrontLowerLeg", 0, 0.007),
              ("BackLowerLeg", 0, 0.007), ("IK", 0, 0.006), ("Tail", 0, 0.012), ("Tail5", 0, 0.014), ("Tail6", 0, 0.02)],
        tail=1.12, forelock=True, mane=dict(length=0.24, out=0.016), harness=True, wears=False,
        cards=[("manes", 210, 0.13, 0.075, 0.05, 0), ("forelock", 40, 0.09, 0.045, 0.02, 0), ("Tail4", 30, 0.2, 0.07, 0.08, 0), ("Tail5", 50, 0.22, 0.075, 0.08, 0),
               ("Tail6", 60, 0.24, 0.075, 0.08, 0), ("Tail7", 60, 0.24, 0.07, 0.1, 0), ("IKFront", 26, 0.05, 0.035, 0.12, 0), ("IKBack", 26, 0.05, 0.035, 0.12, 0)],
        clips={"": ("Walk", None), "_run": ("Gallop", None), "_att": ("Attack_Headbutt", 1.3), "_die": ("Death", 1.9), "_idle": (("Idle", "Eating"), 11.0)}),
}
SPECS["horse_harnessed"] = dict(SPECS["horse"], wears=True, clips=dict(SPECS["horse"]["clips"], _idle=(("Idle", "Idle_2"), 8.0)))


def spec_coat(name):
    return SPECS[name].get("coat", "horse" if name == "horse_harnessed" else name)


def source_dir():
    if "--source" in sys.argv:
        return sys.argv[sys.argv.index("--source") + 1]
    return os.environ.get("ANIMAL_SOURCE", os.path.join(REPO, "docs", "plan", "references", "animals"))


# ---------------------------------------------------------------- the source


def load_source(s):
    """The mesh, the rig and the actions of the set's .blend, in the scene; nothing in the file is run."""
    bpy.context.preferences.filepaths.use_scripts_auto_execute = False
    path = os.path.join(source_dir(), s["blend"] + ".blend")
    with bpy.data.libraries.load(path) as (src, dst):
        dst.objects, dst.actions = list(src.objects), list(src.actions)
    objs = [o for o in dst.objects if o]
    acts = {a.name.split(".")[0]: a for a in dst.actions if a}
    mesh = next(o for o in objs if o.type == "MESH" and o.name.split(".")[0] != s.get("antlers"))
    rig = next(o for o in objs if o.type == "ARMATURE")
    antlers = [o for o in objs if o.type == "MESH" and o != mesh and s.get("antlers")]
    for o in (rig, mesh, *antlers):
        bpy.context.scene.collection.objects.link(o)
    rig.data.pose_position = "REST"  # the antlers hang on a bone: where they are at rest
    bpy.context.view_layer.update()
    for o in antlers:
        at = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = at
    rig.data.pose_position = "POSE"
    bpy.context.view_layer.update()
    return mesh, rig, acts, objs


def place(s):
    """Source units facing -Y to metres facing +Y."""
    return Matrix.Rotation(math.pi, 4, "Z") @ Matrix.Scale(s["height"][0] / s["height"][1], 4)


class Rest:
    """The bones at rest in metres (4x4 without scale), their parents, the tail shortened."""

    def __init__(self, s, rig):
        G = place(s)
        self.scale = G.to_scale().x
        self.bones, self.parent, self.length = {}, {}, {}
        turn = G.to_3x3().normalized().to_4x4()
        for b in rig.data.bones:
            if b.name.startswith("Pole") or b.name == "Group":
                continue
            m = turn @ b.matrix_local
            m.translation = G @ b.matrix_local.translation
            p = b.parent.name if b.parent and not b.parent.name.startswith("Pole") and b.parent.name != "Group" else None
            self.bones[b.name], self.parent[b.name], self.length[b.name] = m, p, b.length * self.scale
        self.names = [b.name for b in rig.data.bones if b.name in self.bones]
        self.tail0 = self.bones["Tail1"].translation.copy()
        self.old = {n: m.copy() for n, m in self.bones.items()}
        k = s.get("tail", 1.0)
        for n in self.names:
            if n.startswith("Tail"):
                self.bones[n].translation = self.tail0 + (self.bones[n].translation - self.tail0) * k
                self.length[n] *= k

    def add(self, name, parent, m, length):
        self.bones[name], self.old[name], self.parent[name], self.length[name] = m, m.copy(), parent, length
        self.names.append(name)


def sample(s, rest, rig, act, t):
    """The bones' poses (metres, in the rest's frames) of a source action at its frame t."""
    rig.animation_data_create()
    if rig.animation_data.action != act:
        rig.animation_data.action = act
        if act.slots:
            rig.animation_data.action_slot = act.slots[0]
    f = math.floor(t)
    bpy.context.scene.frame_set(int(f), subframe=t - f)
    G = place(s)
    turn = G.to_3x3().normalized().to_4x4()
    ev = rig.evaluated_get(bpy.context.evaluated_depsgraph_get())
    out = {}
    for n in rest.names:
        if n in ev.pose.bones:
            src = ev.pose.bones[n].matrix
            m = turn @ src.to_quaternion().to_matrix().to_4x4()
            m.translation = G @ src.translation
            out[n] = m
    # The shortened tail: the same turns, each bone hung on its parent at its new rest place.
    for n in rest.names:
        if n.startswith("Tail"):
            p = rest.parent[n]
            rel = rest.old[p].inverted() @ rest.old[n]
            basis = rel.inverted() @ (out["_" + p] if "_" + p in out else out[p]).inverted() @ out[n]
            out["_" + n] = out[n]
            out[n] = out[p] @ (rest.bones[p].inverted() @ rest.bones[n]) @ basis
    return {n: m for n, m in out.items() if not n.startswith("_")}


# ---------------------------------------------------------------- the shape


def fatten(bm, share=0.85, rounds=6):
    """Moves the cage's corners out until its Catmull-Clark surface passes `share` of the way back to where they were."""
    target = {v: v.co.copy() for v in bm.verts}
    for _ in range(rounds):
        fc = {f: f.calc_center_median() for f in bm.faces}
        new = {}
        for v in bm.verts:
            n = len(v.link_edges)
            if any(e.is_boundary for e in v.link_edges) or n < 3:
                continue
            F = sum((fc[f] for f in v.link_faces), V()) / len(v.link_faces)
            E = sum(((e.verts[0].co + e.verts[1].co) / 2 for e in v.link_edges), V()) / n
            new[v] = v.co + ((target[v] - (F + 2 * E + (n - 3) * v.co) / n) * 0.7)
        for v, c in new.items():
            v.co = c
    for v in bm.verts:
        v.co = target[v].lerp(v.co, share)


def region(groups, prefix):
    """The weight of the bones whose name starts with prefix, a vertex {bone: weight}."""
    return sum(w for n, w in groups.items() if n.startswith(prefix))


def stiff_ears(s, mesh, rest):
    """The stag's rig has no bones for its ear groups: bones of ours that keep still on the head."""
    G = place(s) @ mesh.matrix_world
    names, at = [g.name for g in mesh.vertex_groups], {}
    for v in mesh.data.vertices:
        for g in v.groups:
            if g.weight > 0.3 and names[g.group].startswith("Ear") and names[g.group] not in rest.bones:
                at.setdefault(names[g.group], []).append(G @ v.co)
    at = {n: sum(c, V()) / len(c) for n, c in at.items()}
    for n, c in sorted(at.items()):
        side = n[-2:]
        m = (at["Ear4" + side] - at["Ear1" + side]).to_track_quat("Y", "Z").to_matrix().to_4x4()
        m.translation = c
        rest.add(n, "Head", m, 0.05)


def add_antlers(s, ex, objs):
    """The antlers, a mesh of their own in the source, as they are: their left half on the head's bone; thin: how near a
    tine's tip."""
    o = next(o for o in objs if o.type == "MESH" and o.name.split(".")[0] == s["antlers"])
    G = place(s) @ o.matrix_world
    p, nor = [G @ v.co for v in o.data.vertices], [(G.to_3x3() @ v.normal).normalized() for v in o.data.vertices]
    tree = BVHTree.FromPolygons(p, [tuple(f.vertices) for f in o.data.polygons])
    faces = [tuple(f.vertices) for f in o.data.polygons if sum(p[i].x for i in f.vertices) > 0]
    used = sorted({i for f in faces for i in f})
    new = {i: k for k, i in enumerate(used)}
    thin = []
    for i in used:
        h = tree.ray_cast(p[i] - nor[i] * 1e-4, -nor[i], 0.2)
        thin.append(h[3] if h[0] is not None else 0.0)
    ex.add(([p[i] for i in used], [tuple(new[i] for i in f) for f in faces]), "Head", "horn", thin=thin)


def base_mesh(s, mesh, rest, coll, name):
    """The fattened, subdivided half (x >= 0) as an object with its bone weights and the parts as attributes."""
    G = place(s) @ mesh.matrix_world
    names = [g.name for g in mesh.vertex_groups]
    me = mesh.data.copy()
    me.transform(G)
    mats = [s["mats"].get(m.name, "") for m in mesh.data.materials]
    bm = bmesh.new()
    bm.from_mesh(me)
    dl = bm.verts.layers.deform.verify()
    k = s.get("tail", 1.0)
    if k != 1:
        for v in bm.verts:
            w = min(1.0, sum(x for g, x in v[dl].items() if names[g].startswith("Tail")))
            v.co = v.co.lerp(rest.tail0 + (v.co - rest.tail0) * k, w)
    fatten(bm)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    coll.objects.link(ob)
    for n in names:
        ob.vertex_groups.new(name=n)
    sub = ob.modifiers.new("s", "SUBSURF")
    sub.levels = sub.render_levels = 1
    sub.use_limit_surface = False
    dg = bpy.context.evaluated_depsgraph_get()
    fine = bpy.data.meshes.new_from_object(ob.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    ob.modifiers.clear()
    ob.data = fine
    for n in names:  # groups without a bone (the dogs carry some), and the pole targets
        if n not in rest.bones:
            ob.vertex_groups.remove(ob.vertex_groups[n])
    bm = bmesh.new()
    bm.from_mesh(fine)
    bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(0, 0, 0), plane_no=(-1, 0, 0), clear_outer=True, dist=1e-5)
    for v in bm.verts:
        if abs(v.co.x) < 2e-4:
            v.co.x = 0
    # The eyes of the source go: their faces shrink into the socket, coloured as the lids; eyeballs come later.
    eye_faces = [f for f in bm.faces if mats[f.material_index] == "eye"]
    eye = sum((f.calc_center_median() * f.calc_area() for f in eye_faces), V()) / max(1e-12, sum(f.calc_area() for f in eye_faces))
    enor = sum((f.normal * f.calc_area() for f in eye_faces), V()).normalized()
    bm.to_mesh(fine)
    bm.free()
    parts = {p: np.zeros(len(fine.vertices)) for p in set(mats) if p}
    cnt = np.zeros(len(fine.vertices))
    for f in fine.polygons:
        for v in f.vertices:
            cnt[v] += 1
            if mats[f.material_index]:
                parts[mats[f.material_index]][v] += 1
    parts = {p: a / np.maximum(cnt, 1) for p, a in parts.items()}
    fine.materials.clear()
    for f in fine.polygons:
        f.material_index = 0
        f.use_smooth = True
    return ob, parts, eye, enor


def neighbours(me):
    e = np.array([x.vertices[:] for x in me.edges])
    n = np.bincount(e.ravel(), minlength=len(me.vertices)).astype(float)

    def blur(a, times=1):
        for _ in range(times):
            acc = np.zeros_like(a)
            np.add.at(acc, e[:, 0], a[e[:, 1]])
            np.add.at(acc, e[:, 1], a[e[:, 0]])
            a = 0.5 * a + 0.5 * acc / np.maximum(n, 1).reshape(-1, *([1] * (a.ndim - 1)))
        return a

    return blur


def vert_groups(ob):
    names = [g.name for g in ob.vertex_groups]
    return [{names[g.group]: g.weight for g in v.groups if g.weight > 1e-4} for v in ob.data.vertices]


def coords(me):
    a = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get("co", a)
    return a.reshape(-1, 3)


def normals(me):
    a = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get("normal", a)
    return a.reshape(-1, 3)


def by_side(nor, side):
    """1 round; up: the upside alone; down: the underside."""
    return 1.0 if side == 0 else np.clip(nor[:, 2] * side * 1.4, 0, 1)


def sculpt(s, ob, rest, parts):
    me = ob.data
    blur, g = neighbours(me), vert_groups(ob)
    p, n = coords(me), normals(me)
    for prefix, side, amount in s["puff"]:
        w = np.array([region(x, prefix) for x in g]) * by_side(n, side)
        p += n * (blur(w, 3) * amount)[:, None]
    for prefix, rounds in s.get("smooth", ()):  # the cage's pointed cheek tufts: cards make the fur now
        w = np.array([region(x, "Neck") + region(x, "Head") for x in g])
        hb = np.array(rest.bones["Head"].translation)
        w = blur(((w > 0.6) & (p[:, 2] < hb[2] + 0.02) & (p[:, 1] < hb[1] + 0.13)).astype(float), 2)[:, None]
        for _ in range(rounds):
            p += (blur(p, 1) - p) * w
        p += n * w * 0.012
    if s.get("forelock"):  # the donkey's is a box: a soft lump, its cards make the hair
        w = blur(parts["dark"] * np.array([region(x, "Head") > 0.5 or region(x, "Neck3") > 0.5 for x in g]) * (p[:, 1] > rest.bones["Head"].translation.y - 0.05), 1)[:, None]
        for _ in range(12):
            p += (blur(p, 1) - p) * w
    p[np.abs(coords(me)[:, 0]) < 1e-6, 0] = 0
    me.vertices.foreach_set("co", p.ravel())
    me.update()


def cut_mouth(s, ob, rest, parts):
    """Cuts the muzzle along the mouth line from the lips' front to its corner, closes the palate and the jaw's floor
    with the mouth's colour, and gives what is below to a bone of its own, `Jaw`, hinged behind the corner."""
    G, m = place(s), s["mouth"]
    corner, front = (G @ V((0, *m[k])) for k in ("corner", "front"))
    along = (front - corner).normalized()
    up = V((1, 0, 0)).cross(along)
    if up.z < 0:
        up = -up
    rest.add("Jaw", "Head", Matrix(((1, 0, 0, 0), (0, 1, 0, corner.y - along.y * 0.02), (0, 0, 1, corner.z), (0, 0, 0, 1))), 0.1)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    dl = bm.verts.layers.deform.verify()
    pl = {p: bm.verts.layers.float.new("p_" + p) for p in parts}
    mouth = bm.verts.layers.float.new("p_mouth")
    bm.verts.ensure_lookup_table()
    for p, l in pl.items():
        for v in bm.verts:
            v[l] = parts[p][v.index]
    ahead = [f for f in bm.faces if max((v.co - corner).dot(along) for v in f.verts) > 0 and abs((f.calc_center_median() - corner).dot(up)) < 0.12]
    geom = list({e for f in ahead for e in f.edges} | {v for f in ahead for v in f.verts}) + ahead
    cut = bmesh.ops.bisect_plane(bm, geom=geom, plane_co=corner, plane_no=up, dist=1e-4)["geom_cut"]
    line = [e for e in cut if isinstance(e, bmesh.types.BMEdge) and min((v.co - corner).dot(along) for v in e.verts) > -1e-3]
    jaw = ob.vertex_groups.new(name="Jaw").index
    low = {f for f in bm.faces if (f.calc_center_median() - corner).dot(up) < 0}
    bmesh.ops.split_edges(bm, edges=line)
    rim = [e for e in bm.edges if e.is_boundary and max(abs(v.co.x) for v in e.verts) > 1e-6
           and all(abs((v.co - corner).dot(up)) < 1e-3 and (v.co - corner).dot(along) > -2e-3 for v in e.verts)]
    flesh = []
    for lower in (False, True):
        loop = [e for e in rim if (next(iter(e.link_faces)) in low) == lower]
        vs = sorted({v for e in loop for v in e.verts}, key=lambda v: (v.co - corner).dot(along))
        # Strips from the lip to the middle, sunk a little: a palate above, the jaw's floor below.
        inner = []
        for v in vs:
            sink = min(1.0, v.co.x / 0.02) * 0.012
            lip = bm.verts.new(v.co - V((min(v.co.x, 0.006), 0, 0)) - along * (0.006 if v is vs[-1] else 0))
            mid = bm.verts.new(V((0, lip.co.y, lip.co.z)) + up * sink * (-0.9 if lower else 1.0))
            for w in (lip, mid):
                w[dl][0] = 0.0
                w[dl].clear()
                for gi, x in v[dl].items():
                    w[dl][gi] = x
                w[mouth] = 1.0
            inner.append((v, lip, mid))
        for (a, al, am), (b, bl, bmid) in zip(inner, inner[1:]):
            for q in ((a, b, bl, al), (al, bl, bmid, am)):
                q = [x for i, x in enumerate(q) if all((x.co - y.co).length > 1e-6 for y in q[:i])]
                if len(q) > 2:
                    try:
                        f = bm.faces.new(q if lower else q[::-1])
                        f.smooth = True
                        flesh.append(f)
                    except ValueError:
                        pass
        if lower:
            for a, al, am in inner:
                low.update(x for x in (*al.link_faces, *am.link_faces))
    for v in bm.verts:
        d = (v.co - corner).dot(along)
        if any(f in low for f in v.link_faces) and all(f in low for f in v.link_faces) and region({ob.vertex_groups[g].name: w for g, w in v[dl].items()}, "Head") + region({ob.vertex_groups[g].name: w for g, w in v[dl].items()}, "Neck") > 0.5:
            below = (corner - v.co).dot(up)
            w = max(0.0, min(1.0, (d + 0.012) / 0.05)) * max(0.0, min(1.0, 1.2 - max(0.0, below - 0.06) / 0.04))
            if w > 0:
                for gi in list(v[dl].keys()):
                    v[dl][gi] *= 1 - w
                v[dl][jaw] = w
    bm.normal_update()
    bm.to_mesh(ob.data)
    out = {}
    bm.verts.ensure_lookup_table()
    for p, l in list(pl.items()) + [("mouth", mouth)]:
        out[p] = np.array([v[l] for v in bm.verts])
    bm.free()
    for p in list(pl) + ["mouth"]:
        ob.data.attributes.remove(ob.data.attributes["p_" + p])
    return out, dict(corner=corner, front=front, along=along, up=up)


class Extras:
    """Parts added as built (eyeballs, fangs, the tongue, the udder, a mane, a harness), of the half: vertices, faces,
    bone (None: it moves with the skin nearest to it), part."""

    def __init__(self):
        self.v, self.f, self.bone, self.part, self.extra = [], [], [], [], {}

    def add(self, geo, bone, part, **attr):
        n = len(self.v)
        vs, fs = geo[0], geo[1]
        self.v += [V(x) for x in vs]
        self.f += [tuple(i + n for i in f) for f in fs]
        self.bone += [bone] * len(vs)
        self.part += [part] * len(vs)
        for k, a in attr.items():
            self.extra.setdefault(k, {}).update({n + i: float(x) for i, x in enumerate(a)})


def eyeball(ex, eye, enor, r, head):
    """An eyeball set into the socket; gaze: the angle from its axis, glint: from the spot of light on it."""
    axis = (enor + V((0, 0.25, 0.0))).normalized()
    c = eye - enor * r * 0.52
    geo = ellipsoid(c, (r, r, r), n=14, rings=9, axis=axis, ref=V((0, 0, 1)))
    d = [(V(v) - c).normalized() for v in geo[0]]
    light = (axis + V((0, 0.12, 0.62))).normalized()
    ex.add(geo, head, "eye", gaze=[math.acos(max(-1, min(1, x.dot(axis)))) for x in d], glint=[math.acos(max(-1, min(1, x.dot(light)))) for x in d])


# ---------------------------------------------------------------- the horse's mane and harness (plan town-horses)


class Skin:
    """The sculpted animal without its tail, both halves, to lay things on."""

    def __init__(self, ob):
        p = coords(ob.data)
        tail = [region(g, "Tail") > 0.3 for g in vert_groups(ob)]
        m, faces = len(p), [tuple(f.vertices) for f in ob.data.polygons if not all(tail[i] for i in f.vertices)]
        self.tree = BVHTree.FromPolygons([V(x) for x in np.concatenate([p, p * (-1, 1, 1)])], faces + [tuple(i + m for i in reversed(f)) for f in faces])

    def outer(self, c, d):
        """The outermost point of the skin from c along d, and its normal."""
        d = d.normalized()
        h = self.tree.ray_cast(c + d * 1.5, -d, 1.5)
        return (h[0], h[1]) if h[0] is not None else (c.copy(), d)

    def near(self, q):
        """The nearest point of the skin and its normal, turned outward to q's side when q is outside."""
        h = self.tree.find_nearest(q)
        return h[0], h[1]

    def loop(self, top, bottom, a0=0.0, a1=180.0, n=20, at=0.5):
        """A path on the skin in the plane through x and the points top and bottom (y, z), from top (0 degrees) over the
        animal's left side to bottom (180), seen from the point `at` of the way between them."""
        t, b = V((0, *top)), V((0, *bottom))
        c, up = t.lerp(b, at), (t - b).normalized()
        out = []
        for i in range(n + 1):
            a = math.radians(a0 + (a1 - a0) * i / n)
            q, nn = self.outer(c, up * math.cos(a) + V((1, 0, 0)) * math.sin(a))
            out.append((V((max(q.x, 0.0) if i not in (0, n) or 0 < a < math.pi - 1e-6 else 0.0, q.y, q.z)), nn))
        return out


def strap(skin, path, width, thick, lay=True):
    """A flat band along the path [(point, normal)]: its top and its two edges down to the skin; lay: every edge's point
    laid on the skin."""
    vs, fs = [], []
    for i, (p, n) in enumerate(path):
        t = (path[min(i + 1, len(path) - 1)][0] - path[max(i - 1, 0)][0]).normalized()
        side = n.cross(t).normalized()
        for k in (-0.5, 0.5):
            q = p + side * width * k
            nn = n
            if lay:
                q, nn = skin.near(q + n * 0.01)
                nn = (nn + n).normalized()
            if abs(p.x) < 1e-6:
                q, nn = V((0, q.y, q.z)), V((0, nn.y, nn.z)).normalized()
            vs += [q - nn * 0.004, q + nn * thick]
    for i in range(len(path) - 1):
        a, b = 4 * i, 4 * i + 4
        fs += [(a + 1, b + 1, b + 3, a + 3), (a, b, b + 1, a + 1), (a + 3, b + 3, b + 2, a + 2)]
    # Turned outward: the first top face's normal along the path's.
    f = fs[0]
    nor = (vs[f[1]] - vs[f[0]]).cross(vs[f[2]] - vs[f[0]])
    if nor.dot(path[0][1]) < 0:
        fs = [x[::-1] for x in fs]
    return vs, fs


def ring(c, r, thick, axis, n=12):
    ref = axis.orthogonal().normalized()
    o = axis.cross(ref)
    return tube([(c + ref * r * math.cos(a) + o * r * math.sin(a), thick, thick) for a in (2 * math.pi * k / n for k in range(n))], sub=1, n=5,
                ref=axis, closed=True, caps=(False, False))


def hang_mane(ex, skin, s, rest, seed=4):
    """The mane falling on both sides of the neck: a sheet from the crest, each hair's way down the skin traced, its lower
    edge uneven; the cards break it up."""
    R = np.random.default_rng(seed)
    a, b = rest.bones["Neck1"].translation, rest.bones["Head"].translation
    along = (b - a).normalized()
    up = V((1, 0, 0)).cross(along)
    up = up if up.z > 0 else -up
    n, rows = 22, 9
    vs, fs, low = [], [], []
    for i in range(n + 1):
        u = 0.2 + 0.88 * i / n
        p, nn = skin.outer(a.lerp(b, u) - up * 0.02, up)
        ln = s["mane"]["length"] * (0.55 + 0.45 * min(1.0, 4 * (1.05 - abs(2 * u - 0.95)))) * R.uniform(0.82, 1.12)
        q, d = V((0, p.y, p.z)), V((1, 0, 0))
        for k in range(rows + 1):
            off = s["mane"]["out"] * (0.5 + 0.5 * min(1.0, k / 2)) + 0.006 * math.sin(i * 1.9 + k * 0.6)
            vs.append(q + nn * off if k else V((0, q.y, q.z)) + V((0, nn.y, nn.z)) * 0.012)
            low.append(0.15 + 0.85 * (k / rows) ** 2)
            fall = V((0.55 if k < 2 else 0.0, 0.18, -1.0))
            d = fall - nn * fall.dot(nn)
            h, nn = skin.near(q + d.normalized() * ln / rows + nn * 0.02)
            q = V((max(h.x, 0.004), h.y, h.z))
            if nn.x < 0:
                nn = V((-nn.x, nn.y, nn.z))
    w = rows + 1
    for i in range(n):
        for k in range(rows):
            f = (i * w + k, (i + 1) * w + k, (i + 1) * w + k + 1, i * w + k + 1)
            m = (vs[f[1]] - vs[f[0]]).cross(vs[f[3]] - vs[f[0]])
            fs.append(f if m.x + 0.3 * m.z > 0 else f[::-1])
    ex.add((vs, fs), None, "dark", manes=low)


def put_harness(ex, skin, s, rest):
    """A collar with wooden hames, a back pad with its girth, traces to a breeching round the haunches, a bridle with a
    snaffle bit and reins; places in the source's (y, z), measured on its picture."""
    k = s["height"][0] / s["height"][1]
    at = lambda y, z: (-y * k, z * k)  # noqa: E731
    top, bottom = at(-1.32, 3.35), at(-1.84, 2.22)
    path = skin.loop(top, bottom, n=26)
    fwd = V((0, 1, 0.35)).normalized()
    pad = [(p + n * 0.02, 0.036 + 0.012 * math.sin(math.pi * i / 26), 0.042) for i, (p, n) in enumerate(path)]
    for i in (0, -1):
        pad[i] = (V((0, pad[i][0].y, pad[i][0].z)), *pad[i][1:])
    ex.add(tube(pad, sub=1, n=9, ref=fwd, caps=(False, False)), None, "leather")
    hames = [(p + n * 0.05 + fwd * 0.012, 0.012, 0.016) for p, n in path[1:-2]]
    ex.add(tube(hames, sub=1, n=6, ref=fwd), None, "wood")
    tug = path[15]
    ex.add(ring(tug[0] + tug[1] * 0.07, 0.022, 0.006, tug[1]), None, "metal")
    girth = skin.loop(at(-0.72, 3.2), at(-0.72, 1.9), n=24)
    ex.add(strap(skin, girth, 0.05, 0.008), None, "leather")
    ex.add(strap(skin, girth[:8], 0.13, 0.022), None, "leather")
    # The trace from the collar's ring along the flank, on round the haunches as the breeching.
    c = V((0, *at(0.5, 2.3)))
    flank = []
    for i in range(31):
        g = math.radians(-58 + 148 * i / 30)
        p, n = skin.outer(c, V((math.cos(g), -math.sin(g), 0)))
        flank.append((V((0, p.y, p.z)) if i == 30 else p, V((0, -1, 0)) if i == 30 else n))
    ex.add(strap(skin, flank, 0.045, 0.01), None, "leather")
    ex.add(strap(skin, [(tug[0], tug[1])] + [(q, m) for q, m in (skin.near(tug[0].lerp(flank[0][0], x / 5) + V((0.05, 0, 0))) for x in range(1, 6))], 0.04, 0.01),
           None, "leather")
    hip = skin.loop(at(1.0, 3.2), at(1.0, 1.9), 0, 108, n=14)
    ex.add(strap(skin, hip, 0.035, 0.008), None, "leather")
    # The strap down the back from the pad to the croup.
    back = [skin.outer(V((0, *at(-0.72 + 1.72 * i / 10, 2.6))), V((0, 0, 1))) for i in range(11)]
    ex.add(half_strap(back, 0.018, 0.008), None, "leather")
    # The bridle, stiff on the head.
    poll, mouth, nose = at(-2.45, 4.45), at(-3.2, 3.5), at(-2.98, 4.05)
    cheek = skin.loop(poll, mouth, 0, 142, n=16)
    ex.add(strap(skin, cheek, 0.02, 0.006), "Head", "leather")
    ex.add(strap(skin, skin.loop(nose, at(-2.85, 3.42), n=16), 0.022, 0.006), "Head", "leather")
    ex.add(strap(skin, skin.loop(at(-2.72, 4.45), at(-2.55, 3.6), 0, 62, n=8), 0.02, 0.006), "Head", "leather")
    bit = cheek[-1][0] + cheek[-1][1] * 0.012
    ex.add(ring(bit, 0.026, 0.005, cheek[-1][1]), "Head", "metal")
    to, way = girth[5][0] + girth[5][1] * 0.03, []
    for i in range(13):
        q = bit.lerp(to, i / 12)
        h, n = skin.near(q)
        n = n if n.x > 0 else V((-n.x, n.y, n.z))
        if (q - h).dot(n) < 0.03:
            q = h + n * 0.03
        way.append((q, 0.007, 0.005))
    ex.add(tube(way, sub=1, n=5, ref=V((0, 0, 1))), None, "leather")


def half_strap(path, half, thick):
    """The half (x >= 0) of a band along the back's middle."""
    vs, fs = [], []
    for p, n in path:
        up = V((0, n.y, n.z)).normalized()
        p = V((0, p.y, p.z))
        vs += [p + up * thick, p + up * (thick - 0.001) + V((half, 0, 0)), p - up * 0.006 + V((half, 0, 0))]
    for i in range(len(path) - 1):
        a, b = 3 * i, 3 * i + 3
        for f in ((a, a + 1, b + 1, b), (a + 1, a + 2, b + 2, b + 1)):
            nn = (vs[f[1]] - vs[f[0]]).cross(vs[f[2]] - vs[f[0]])
            fs.append(f if nn.z + nn.x > 0 else f[::-1])
    return vs, fs


def join_extras(ob, parts, ex, extra_names):
    me = ob.data
    n0 = len(me.vertices)
    bm = bmesh.new()
    bm.from_mesh(me)
    dl = bm.verts.layers.deform.verify()
    tree = KDTree(n0)
    skin = vert_groups(ob)
    for i, v in enumerate(me.vertices):
        if region(skin[i], "Tail") < 0.05:  # nothing hangs on the tail: the breeching passes near it
            tree.insert(v.co, i)
    tree.balance()
    vs = [bm.verts.new(c) for c in ex.v]
    for v, b in zip(vs, ex.bone):
        if b is None:
            near = tree.find_n(v.co, 6)
            tot = sum(1 / (d + 0.01) for _, _, d in near)
            for _, i, d in near:
                for n, w in skin[i].items():
                    gi = ob.vertex_groups[n].index
                    v[dl][gi] = v[dl].get(gi, 0.0) + w / (d + 0.01) / tot
            continue
        g = ob.vertex_groups.get(b) or ob.vertex_groups.new(name=b)
        v[dl][g.index] = 1.0
    for f in ex.f:
        if len(set(f)) > 2:
            face = bm.faces.new([vs[i] for i in dict.fromkeys(f)])
            face.smooth = True
    bm.normal_update()
    bm.to_mesh(me)
    bm.free()
    n = len(me.vertices)
    out = {p: np.concatenate([a, np.zeros(n - n0)]) for p, a in parts.items()}
    for i, p in enumerate(ex.part):
        out.setdefault(p, np.zeros(n))[n0 + i] = 1.0
    for k in extra_names:
        a = np.full(n, 0.0 if k == "manes" else 9.0)
        for i, x in ex.extra.get(k, {}).items():
            a[n0 + i] = x
        out[k] = a
    return out, n0


# ---------------------------------------------------------------- what the painter reads


FLOW = (("Neck", None), ("Head", None), ("Tail", "along"), ("Ear", "along"), ("Torso", (0, -1, -0.3)), ("Back", (0, -1, -0.3)), ("Body", (0, -1, -0.3)))


def flow_field(rest, g, nor, blur):
    """The way the fur lies at each vertex: from the nose back over the body, down the legs, along the tail and ears."""
    dirs = {}
    for n in rest.names:
        along = (rest.old[n].to_3x3() @ V((0, 1, 0))).normalized()
        if n.startswith(("Tail", "Ear")):
            d = along
        elif n.startswith(("Head", "Neck", "Jaw")):
            d = V((0, -1, -0.25)) if n != "Jaw" else V((0, -1, 0))
            if n == "Head":
                d = -along
        elif n.startswith(("Torso", "Back", "Body")) and not n.startswith(("BackL", "BackS", "BackU")):
            d = V((0, -1, -0.3))
        elif n.startswith(("IK", "FF")):
            d = V((0, 0.5, -1))
        else:
            d = V((0, -0.25, -1))
        dirs[n] = d.normalized()
    f = np.array([sum((dirs[n] * w for n, w in x.items() if n in dirs), V()) or V((0, -1, 0)) for x in g], dtype=float).reshape(-1, 3)
    f = blur(f, 4)
    f -= nor * (f * nor).sum(1)[:, None]
    return f / (np.linalg.norm(f, axis=1, keepdims=True) + 1e-9)


def occlusion(p, n, faces, reach):
    """How open each vertex is, 0..1: rays over its hemisphere against the whole animal (both halves)."""
    m = len(p)
    q = np.concatenate([p, p * (-1, 1, 1)])
    tree = BVHTree.FromPolygons([V(x) for x in q], [tuple(f) for f in faces] + [tuple(i + m for i in reversed(f)) for f in faces])
    R = np.random.default_rng(3).normal(size=(40, 3))
    R /= np.linalg.norm(R, axis=1, keepdims=True)
    out = np.zeros(m)
    for i in range(m):
        nn = V(n[i])
        o = V(p[i]) + nn * 0.004
        w = tot = 0.0
        for r in R:
            d = V(r)
            c = d.dot(nn)
            if c < 0:
                d, c = -d, -c
            tot += c
            h = tree.ray_cast(o, d, reach)
            w += c * (1.0 if h[0] is None else min(1.0, h[3] / reach) * 0.8)
        out[i] = w / max(tot, 1e-6)
    return out


def attributes(s, ob, parts, rest, mouth, n0, extra_names):
    me = ob.data
    blur, g = neighbours(me), vert_groups(ob)
    p, n = coords(me), normals(me)
    a = {"pos": p, "nor": n}
    for k in animal_coat.PARTS:
        a[k] = parts.get(k, np.zeros(len(p)))
    if a["nose"][:n0].max() < 0.5:  # the deer's nose has its hooves' material
        w = np.array([region(x, "Head") > 0.5 for x in g])
        a["nose"], a["hoof"] = a["hoof"] * w, a["hoof"] * ~w
    stray = (a["nose"] > 0) & (p[:, 1] < 0)  # the cow's flat udder patch: ours hangs behind it
    a["nose"] = np.where(stray, 0, a["nose"])
    a["light"], a["dark"] = blur(a["light"], 8 if s.get("smooth") else 2), blur(a["dark"], 1)
    reg = lambda *pre: np.array([min(1.0, sum(region(x, q) for q in pre)) for x in g])  # noqa: E731
    a["ear"], a["tail"], a["neck"] = reg("Ear2", "Ear3", "Ear4"), reg("Tail"), blur(reg("Neck"), 3)
    a["head"] = blur(reg("Head", "Jaw", "Ear"), 3)
    a["leg"] = blur(reg("FrontUpperLeg", "FrontLowerLeg", "BackUpperLeg", "BackLowerLeg", "IK", "FF"), 2)
    hb = rest.bones["Head"]
    nose, crown = p[:n0][a["nose"][:n0] > 0.5].mean(0) if a["nose"][:n0].max() > 0.5 else np.array(hb @ V((0, rest.length["Head"], 0))), np.array(hb.translation)
    ax = nose - crown
    u = ((p - crown) @ ax) / (ax @ ax)  # 0 at the skull, 1 at the nose
    a["snout"] = a["head"] * animal_coat.step(0.55, 0.85, u)
    a["cheek"] = a["head"] * animal_coat.step(0.25, -0.35, n[:, 2]) * (1 - a["ear"])
    a["star"] = animal_coat.step(0.12, 0.25, u) * animal_coat.step(0.75, 0.5, u)
    a["eyey"] = np.full(len(p), p[n0:][parts["eye"][n0:] > 0.5][:, 1].mean())
    if mouth:  # dark lips along the cut
        d = p - np.array(mouth["corner"])
        a["lip"] = ((np.abs(d @ np.array(mouth["up"])) < 2e-3) & (d @ np.array(mouth["along"]) > -0.004)).astype(float) * (np.arange(len(p)) < n0)
    # Inside of an ear: its faces that look forward and out, of the thin cup.
    if a["ear"].max() < 0.5 and s.get("ears"):
        a["ear"] = s["ears"](p, rest)
    a["earin"] = a["ear"] * animal_coat.step(0.1, 0.5, n[:, 1])
    ez = p[a["ear"] > 0.5][:, 2] if (a["ear"] > 0.5).any() else np.array([0.0, 1.0])
    a["eartip"] = animal_coat.step(np.percentile(ez, 55), np.percentile(ez, 90), p[:, 2])
    hz = a["horn"] > 0.5
    a["horntip"] = animal_coat.step(np.percentile(np.abs(p[hz, 0]), 45), np.percentile(np.abs(p[hz, 0]), 97), np.abs(p[:, 0])) if hz.any() else np.zeros(len(p))
    a["cross"] = np.full(len(p), rest.bones["FrontUpperLeg.L"].translation.y - 0.02)
    a["udder"] = parts.get("udder", np.zeros(len(p)))
    for k in extra_names:
        a[k] = parts[k]
    if s.get("antlers"):
        a["horntip"] = animal_coat.step(0.03, 0.012, a["thin"])
    a["flow"] = flow_field(rest, g, n, blur)
    a["worn"] = sum(a[k] for k in animal_coat.HARNESS)
    me.calc_loop_triangles()
    faces = [tuple(f.vertices) for f in me.polygons]
    if s.get("mane"):
        a["dark"] = np.maximum(a["dark"], animal_coat.step(0.3, 0.8, reg("Tail2", "Tail3", "Tail4", "Tail5", "Tail6", "Tail7")))
        # The crest's and the mane's hair falls to the side; the forelock is what of it lies on the head.
        w = ((a["dark"] > 0.3) & (a["tail"] < 0.1))[:, None]
        f = np.array([0.5, 0.18, -1.0]) - n * (n @ np.array([0.5, 0.18, -1.0]))[:, None]
        f /= np.linalg.norm(f, axis=1, keepdims=True) + 1e-9
        a["flow"] = np.where(w, f, a["flow"])
        a["forelock"] = a["dark"] * (a["manes"] <= 0) * (a["tail"] < 0.1) * (p[:, 1] > hb.translation.y - 0.03)
        fore = np.array([0.15, 1.0, -0.5]) - n * (n @ np.array([0.15, 1.0, -0.5]))[:, None]  # down the forehead
        a["flow"] = np.where(a["forelock"][:, None] > 0.3, fore / (np.linalg.norm(fore, axis=1, keepdims=True) + 1e-9), a["flow"])
    # The harness throws no shadow into the coat: the plain horse wears the same texture.
    bare = [f for f in faces if a["worn"][list(f)].max() < 0.5]
    a["ao"] = blur(occlusion(p, n, bare, 0.28 * s["height"][0]), 1)
    a["ao"] = np.clip(a["ao"] * 1.12, 0, 1)
    if s.get("mane"):  # the fold before the haunch is a slit in the cage: no black line in it
        a["ao"] = np.maximum(a["ao"], 0.62 * (a["leg"] + (1 - a["head"]) > 0.5))
    a["eye"] = (parts["eye"] > 0.5).astype(float) * (np.arange(len(p)) >= n0)
    return a, g


# ---------------------------------------------------------------- fur cards


def fur_cards(s, name, a, g, me, R):
    """Tufts rooted on the half's faces, leaning along the flow: (vertices, faces, uvs, normals, weights, tile colours)."""
    tris = np.array([t.vertices[:] for t in me.loop_triangles])
    p = a["pos"]
    skin = sum(a[k] for k in animal_coat.SKIN) + a["udder"]
    area = np.linalg.norm(np.cross(p[tris[:, 1]] - p[tris[:, 0]], p[tris[:, 2]] - p[tris[:, 0]]), axis=1)
    roots = []
    for prefix, count, ln, wd, lift, side in s["cards"]:
        if prefix == "manes" or prefix == "forelock":
            w = a[prefix]
        elif prefix in a:
            w = a[prefix] * (a["snout"] < 0.01) * (p[:, 1] < a["eyey"][0] - 0.035)
        elif prefix == "mane":  # upright along the crest
            w = a["dark"] * (a["tail"] < 0.1) * (a["ear"] < 0.1) * (p[:, 2] > 0.8 * s["height"][0]) * (np.abs(p[:, 0]) < 0.03)
        elif prefix == "poll":
            w = animal_coat.step(0.5, 0.8, a["nor"][:, 2]) * animal_coat.step(0.09, 0.05, np.abs(p[:, 0])) * (a["snout"] < 0.01) * (np.array([region(x, "Head") for x in g]) > 0.3)
        else:
            w = np.array([region(x, prefix) for x in g])
            if prefix == "Torso":
                w *= animal_coat.step(-0.2, -0.75, a["nor"][:, 2]) + animal_coat.step(0.45, 0.85, a["nor"][:, 2]) * 0.8
        w = w * by_side(a["nor"], side) * (skin < 0.05) * (a["ear"] < 0.3)
        if prefix not in ("cheek", "poll", "mane", "manes", "forelock"):
            w *= a["head"] < 0.35
        pw = area * w[tris].mean(1) * (w[tris].min(1) > 0.02)
        if pw.sum() <= 0:
            print("no roots for", prefix)
            continue
        for t in R.choice(len(tris), count, p=pw / pw.sum()):
            r1, r2 = math.sqrt(R.random()), R.random()
            roots.append((t, (1 - r1, r1 * (1 - r2), r1 * r2), ln * R.uniform(0.75, 1.2), wd * R.uniform(0.8, 1.2), lift * R.uniform(0.6, 1.3)))
    if not roots:
        return None
    T = np.array([r[0] for r in roots])
    W = np.array([r[1] for r in roots])
    at = {k: ((v[tris[T]] * W[..., None]).sum(1) if v.ndim == 2 else (v[tris[T]] * W).sum(1)) for k, v in a.items()}
    for k in ("nor", "flow"):
        at[k] = at[k] / (np.linalg.norm(at[k], axis=1, keepdims=True) + 1e-9)
    col = animal_coat.colours(spec_coat(name), at) * (0.8 + 0.2 * at["ao"])[:, None]
    K = animal_coat.TILES
    cen = col[np.argsort(col.sum(1))[np.linspace(0, len(col) - 1, K).astype(int)]]
    for _ in range(12):
        own = np.argmin(((col[:, None] - cen[None]) ** 2).sum(2), 1)
        cen = np.array([col[own == k].mean(0) if (own == k).any() else cen[k] for k in range(K)])
    # The other coats on the same cards: each tile's colour as that coat has it there.
    cen = {"": cen}
    for suffix, coat in s.get("coats", {}).items():
        c2 = animal_coat.colours(coat, at) * (0.8 + 0.2 * at["ao"])[:, None]
        cen[suffix] = np.array([c2[own == k].mean(0) if (own == k).any() else c2.mean(0) for k in range(K)])
    vs, fs, uvs, ns, ws = [], [], [], [], []
    for i, (t, w, ln, wd, lift) in enumerate(roots):
        n, f = V(at["nor"][i]), V(at["flow"][i])
        f = (Matrix.Rotation(R.normal(0, 0.28), 3, n) @ f).normalized()
        sd = n.cross(f).normalized()
        c = V(at["pos"][i]) - n * 0.006
        bow = [c, (c + f * ln + n * ln * lift * 0.8)]
        k0 = len(vs)
        u0, u1 = (own[i] + 0.03) / K, (own[i] + 0.97) / K
        if R.random() < 0.5:
            u0, u1 = u1, u0
        for j, (q, half) in enumerate(zip(bow, (0.5, 0.48))):
            v = animal_coat.BODY_V + (1 - animal_coat.BODY_V) * (0.02 + 0.97 * j)
            vs += [q - sd * wd * half, q + sd * wd * half]
            uvs += [(u0, v), (u1, v)]
            ns += [n, n]
        mixw = {}
        for q, x in zip(tris[t], w):
            for b, y in g[q].items():
                mixw[b] = mixw.get(b, 0) + x * y
        ws += [mixw] * 4
        fs.append((k0, k0 + 2, k0 + 3, k0 + 1))
    return vs, fs, uvs, ns, ws, cen


def flip(n):
    return n[:-2] + (".R" if n.endswith(".L") else ".L") if n.endswith((".L", ".R")) else n


def whole(s, name, half, a, g, R, coll):
    """Both halves (the right one mirrored on the same UVs) and the cards of each, as the game's mesh with its normals."""
    me = half.data
    uvl = me.uv_layers.active.data
    m = len(me.vertices)
    p, n = a["pos"], a["nor"].copy()
    seam = np.abs(p[:, 0]) < 1e-6
    n[seam & (a["mouth"] < 0.5), 0] = 0
    n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-9
    idx, vs, ns, ws = {}, [], [], []
    for sd in (0, 1):
        for i in range(m):
            if sd and seam[i]:
                idx[sd, i] = idx[0, i]
                continue
            idx[sd, i] = len(vs)
            k = -1 if sd else 1
            vs.append((p[i][0] * k, p[i][1], p[i][2]))
            ns.append((n[i][0] * k, n[i][1], n[i][2]))
            # On the seam a bone and its mirror share the weight.
            w = {}
            for b, x in g[i].items():
                b2 = flip(b) if sd else b
                if seam[i]:
                    w[b] = w.get(b, 0) + x / 2
                    w[flip(b)] = w.get(flip(b), 0) + x / 2
                else:
                    w[b2] = w.get(b2, 0) + x
            ws.append(w)
    fs, uvs = [], []
    bare = s.get("harness") and not s["wears"]
    for sd in (0, 1):
        for f in me.polygons:
            if bare and a["worn"][list(f.vertices)].min() > 0.5:
                continue
            loop = [(idx[sd, me.loops[l].vertex_index], tuple(uvl[l].uv)) for l in f.loop_indices]
            loop = loop[::-1] if sd else loop
            fs.append([x[0] for x in loop])
            uvs += [x[1] for x in loop]
    tiles = {}
    if s.get("cards"):
        first = fur_cards(s, name, a, g, me, R)
        for sd in (0, 1):
            cv, cf, cu, cn, cw, tiles = first
            k0, k = len(vs), -1 if sd else 1
            for q, nn, w in zip(cv, cn, cw):
                vs.append((q.x * k, q.y, q.z))
                ns.append((nn.x * k, nn.y, nn.z))
                ws.append({(flip(b) if sd else b): x for b, x in w.items()})
            for f in cf:
                f = f[::-1] if sd else f
                fs.append([i + k0 for i in f])
                uvs += [cu[i] for i in f]
    if bare:  # the harness' corners, now loose, go
        used = np.zeros(len(vs), bool)
        used[[i for f in fs for i in f]] = True
        new = np.cumsum(used) - 1
        vs, ns, ws = ([x for x, u in zip(xs, used) if u] for xs in (vs, ns, ws))
        fs = [[int(new[i]) for i in f] for f in fs]
    out = bpy.data.meshes.new(name)
    out.from_pydata(vs, [], fs)
    layer = out.uv_layers.new(name="UVMap")
    layer.data.foreach_set("uv", np.array(uvs).ravel())
    out.polygons.foreach_set("use_smooth", [True] * len(fs))
    out.normals_split_custom_set_from_vertices(ns)
    ob = bpy.data.objects.new(name + "_new", out)
    coll.objects.link(ob)
    groups = {}
    for i, w in enumerate(ws):
        w = dict(sorted(w.items(), key=lambda x: -x[1])[:4])
        t = sum(w.values())
        for b, x in w.items():
            if x / t > 1e-3:
                groups.setdefault(b, []).append((i, x / t))
    for b, items in groups.items():
        vg = ob.vertex_groups.new(name=b)
        for i, x in items:
            vg.add([i], x, "REPLACE")
    return ob, tiles


def unwrap(half):
    me = half.data
    while me.uv_layers:
        me.uv_layers.remove(me.uv_layers[0])
    me.uv_layers.new(name="UVMap")
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    half.select_set(True)
    bpy.context.view_layer.objects.active = half
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(72), island_margin=0.006, area_weight=0.0, scale_to_bounds=False)
    bpy.ops.uv.pack_islands(rotate=True, shape_method="CONCAVE", margin_method="FRACTION", margin=0.004)
    bpy.ops.object.mode_set(mode="OBJECT")
    uv = np.zeros(len(me.loops) * 2)
    me.uv_layers.active.data.foreach_get("uv", uv)
    uv = uv.reshape(-1, 2)
    uv = (uv - uv.min(0)) / (uv.max(0) - uv.min(0))
    uv = uv * (0.988, animal_coat.BODY_V - 0.016) + (0.006, 0.006)
    me.uv_layers.active.data.foreach_set("uv", uv.ravel())


# ---------------------------------------------------------------- rig and clips


def make_rig(name, rest, used, coll):
    keep = set()
    for n in used:
        while n:
            keep.add(n)
            n = rest.parent[n]
    arm = bpy.data.armatures.new(name + "_rig")
    rig = bpy.data.objects.new(name + "_rig", arm)
    coll.objects.link(rig)
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    order = [n for n in rest.names if n in keep]
    for n in order:
        e = arm.edit_bones.new(n)
        e.head, e.tail = (0, 0, 0), (0, max(0.01, rest.length[n]), 0)
        e.matrix = rest.bones[n]
    for n in order:
        if rest.parent[n]:
            arm.edit_bones[n].parent = arm.edit_bones[rest.parent[n]]
    bpy.ops.object.mode_set(mode="OBJECT")
    for pb in rig.pose.bones:
        pb.rotation_mode = "QUATERNION"
    return rig


class Poser:
    """numpy skinning of the skin's vertices (no cards), for the floor and the stride."""

    def __init__(self, ob, rig, count):
        g = vert_groups(ob)[:count]
        self.bones = [b.name for b in rig.data.bones]
        self.P = np.c_[coords(ob.data)[:count], np.ones(count)]
        self.W = np.array([[x.get(b, 0.0) for b in self.bones] for x in g])
        self.inv = [rig.data.bones[b].matrix_local.inverted() for b in self.bones]

    def __call__(self, mats):
        out = np.zeros((len(self.P), 3))
        for j, b in enumerate(self.bones):
            out += self.W[:, j:j + 1] * (self.P @ np.array(mats[b] @ self.inv[j])[:3].T)
        return out


def drop_tail(s, mats, rest, rig):
    """Lowers the tail's root by `droop` degrees (a calm wolf's hangs)."""
    d = s.get("droop")
    if not d:
        return mats
    pivot = mats["Tail1"].translation.copy()
    axis = (mats["Back"].to_3x3() @ rest.bones["Back"].to_3x3().inverted()) @ V((1, 0, 0))
    turn = Matrix.Translation(pivot) @ Matrix.Rotation(math.radians(d), 4, axis) @ Matrix.Translation(-pivot)
    return {n: (turn @ m if n.startswith("Tail") else m) for n, m in mats.items()}


def lerp_keys(keys, t):
    for (t0, a), (t1, b) in zip(keys, keys[1:]):
        if t0 <= t <= t1:
            return a + (b - a) * animal_coat.step(t0, t1, t)
    return keys[-1][1]


def stride_of(feet):
    """Metres the body gains in one round of a clip: the pace of the feet while they are planted. feet: per frame each
    foot bone's (y, z)."""
    P = np.array(feet)
    n = len(P) - 1
    back = P[:-1, :, 0] - P[1:, :, 0]
    z = (P[:-1, :, 1] + P[1:, :, 1]) / 2
    low = z < z.min(0) + 0.12 * (z.max(0) - z.min(0))
    return float(np.median(back[low]) * n)


def make_clips(s, name, rest, src_rig, acts, ob, count, rig):
    """Every clip of the spec as an action of the new rig; returns [(action, suffix, frames)], the reference first."""
    import farm_animals as fa

    poser = Poser(ob, rig, count)
    bones = [b.name for b in rig.data.bones]
    rig.animation_data_create()
    out = []

    def pose(act, t, suffix, u):
        m = sample(s, rest, src_rig, act, t)
        if "Jaw" in rest.bones:
            deg = lerp_keys(s["jaw"].get(suffix, [(0, 0), (1, 0)]), u)
            m["Jaw"] = m["Head"] @ rest.bones["Head"].inverted() @ rest.bones["Jaw"] @ Matrix.Rotation(math.radians(-deg), 4, "X")
        for b in bones:
            if b not in m:  # stiff_ears
                m[b] = m[rest.parent[b]] @ rest.bones[rest.parent[b]].inverted() @ rest.bones[b]
        m = drop_tail(s, m, rest, rig) if suffix not in ("_die", "_run") else m
        return {b: m[b] for b in bones}

    for suffix, (names, seconds) in s["clips"].items():
        names = (names,) if isinstance(names, str) else names
        die = suffix == "_die"
        ends = [acts[n].frame_range[1] for n in names]
        if seconds is None:
            n, feet = 32, []
            for i in range(n + 1):
                m = sample(s, rest, src_rig, acts[names[0]], ends[0] * i / n)
                feet.append([(m[b].translation.y, m[b].translation.z) for b in ("FF.L", "FF.R", "FFB.L", "FFB.R")])
            stride = stride_of(feet)
            pace = s.get("walk", s["speed"] * 0.4) if suffix == "" else s["speed"]
            frames = max(6, round(stride / pace * FPS))
            print("{}{}: stride {:.2f} m, {:.2f} m/s -> {} frames".format(name, suffix, stride, pace, frames))
        else:
            frames = round(seconds * FPS)
        total = sum(ends)
        act = bpy.data.actions.new(name + (suffix or "_walk"))
        act.use_fake_user = True
        poses = []
        last = frames - 1 if die else frames
        for f in range(last + 1):
            u = f / last
            t, k = u * total, 0
            while k < len(ends) - 1 and t > ends[k]:
                t, k = t - ends[k], k + 1
            m = pose(acts[names[k]], min(t, ends[k]), suffix, u)
            poses.append((m, float(poser(m)[:, 2].min())))
        ground = float(np.median([z for _, z in poses]))
        rig.animation_data.action = act
        for f, (m, z) in enumerate(poses):
            dz = -z if die or suffix != "_run" else -min(z, ground)
            up = Matrix.Translation(V((0, 0, dz)))
            fa.key_bones(rig, {b: up @ x for b, x in m.items()})
            fa.insert_keys(rig, f)
        out.append((act.name, suffix, frames))
    return out


# ---------------------------------------------------------------- entry points

CLIPS = {}


def build(bake=True, name=None, tex_path=None):
    global REVIEW_VIEW
    name = name or os.environ.get("ANIMAL", "wolf")
    s = SPECS[name]
    R = np.random.default_rng(5)
    H = s["height"][0]
    REVIEW_VIEW = {"target": (0, 0.05 * H, 0.55 * H), "ortho": 2.7 * H, "res": (900, 620)}
    coll = common.clear_collection(name + "_new")
    src, src_rig, acts, objs = load_source(s)
    rest = Rest(s, src_rig)
    stiff_ears(s, src, rest)
    half, parts, eye, enor = base_mesh(s, src, rest, coll, name + "_half")
    # Dimples where the source had its flat eyes: part of the skin again.
    parts["eye"] = np.zeros(len(half.data.vertices))
    sculpt(s, half, rest, parts)
    ex, mouth = Extras(), None
    if s.get("mouth"):
        parts, mouth = cut_mouth(s, half, rest, parts)
        G = mouth
        w = 0.55 * max(0.02, (V(G["front"]) - G["corner"]).length * 0.3)
        c, al, u = G["corner"], G["along"], G["up"]
        ln = (G["front"] - c).length
        fang = s["mouth"]["fangs"]
        for bone, sgn, at, x in (("Head", -1, 0.5, 0.014), ("Jaw", 1, 0.56, 0.012)):
            r = c + al * ln * at + V((x, 0, 0)) - u * sgn * 0.006
            ex.add(tube([(r, 0.0055, 0.0065), (r + u * sgn * fang * 0.6 + al * 0.002, 0.004, 0.0045), (r + u * sgn * fang - al * 0.002, 0.001, 0.001)], sub=1, n=6, ref=V((1, 0, 0))), bone, "tooth")
            for k in range(5):
                r = c + al * ln * (0.12 + 0.07 * k) + V((x + 0.006 - 0.001 * k, 0, 0)) - u * sgn * 0.004
                ex.add(tube([(r, 0.0035, 0.008), (r + u * sgn * 0.011, 0.001, 0.002)], sub=1, n=5, ref=V((1, 0, 0))), bone, "tooth")
        t = c + al * ln * 0.36 - u * 0.007
        ex.add(ellipsoid(t, (0.013, 0.005, ln * 0.27), n=8, rings=5, axis=al, ref=u), "Jaw", "mouth")
    eyeball(ex, eye, enor, s["eye"], "Head")
    if s.get("udder"):
        y, z = s["udder"]
        c = V((0.0, y, z))
        ex.add(ellipsoid(c, (0.12, 0.15, 0.11), n=14, rings=8), "Back", "udder")
        for dy in (-0.055, 0.055):
            q = c + V((0.05, dy, -0.09))
            ex.add(tube([(q, 0.015, 0.015), (q - V((0, 0, 0.045)), 0.011, 0.011), (q - V((0, 0, 0.055)), 0.004, 0.004)], sub=1, n=7, ref=V((0, 1, 0))), "Back", "udder")
    extra_names = ("gaze", "glint")
    if s.get("antlers"):
        add_antlers(s, ex, objs)
        extra_names += ("thin",)
    if s.get("mane"):
        skin = Skin(half)
        hang_mane(ex, skin, s, rest)
        put_harness(ex, skin, s, rest)
        extra_names += ("manes",)
    parts, n0 = join_extras(half, parts, ex, extra_names)
    unwrap(half)
    a, g = attributes(s, half, parts, rest, mouth, n0, extra_names)
    obj, tiles = whole(s, name, half, a, g, R, coll)
    skin_count = 2 * len(half.data.vertices) - int((np.abs(a["pos"][:, 0]) < 1e-6).sum())
    if s.get("harness") and not s["wears"]:
        worn = a["worn"] > 0.5
        skin_count -= 2 * int(worn.sum()) - int((worn & (np.abs(a["pos"][:, 0]) < 1e-6)).sum())
    rig = make_rig(name, rest, [v.name for v in obj.vertex_groups], coll)
    common.rig_object(obj, rig)
    CLIPS[name] = make_clips(s, name, rest, src_rig, acts, obj, skin_count, rig)
    rig.animation_data.action = bpy.data.actions[CLIPS[name][0][0]]

    if bake:
        me = half.data
        me.calc_loop_triangles()
        uv = np.zeros(len(me.loops) * 2)
        me.uv_layers.active.data.foreach_get("uv", uv)
        npz = os.path.join(bpy.app.tempdir, name + ".npz")
        tris = me.loop_triangles
        corner_uv = uv.reshape(-1, 2)[np.array([t.loops[:] for t in tris])]

        def paint(coat, tile_colours, path):
            np.savez(npz, name=coat, size=s["size"], tri=np.array([t.vertices[:] for t in tris]), uv=corner_uv, tiles=np.array(tile_colours), **{"a_" + k: v for k, v in a.items()})
            subprocess.run(["/usr/bin/python3", "-I", os.path.join(HERE, "animal_coat.py"), npz, path], check=True)

        shown = os.environ.get("ANIMAL_COAT", "")  # a review's coat: a suffix of the spec's `coats`
        if tex_path:  # every coat; horse_harnessed has none of its own, it wears the horse's
            stem = os.path.splitext(tex_path)[0]
            for suffix, coat in ({} if s.get("wears") else s.get("coats", {"": spec_coat(name)})).items():
                paint(coat, tiles.get(suffix, []), common.placed(stem + suffix + ".png"))
            tex_path = common.placed(os.path.join(TEX_DIR, "horse.png") if s.get("wears") else tex_path)
        else:
            tex_path = os.path.join(bpy.app.tempdir, name + "_preview.png")
            coat = SPECS[spec_coat(name)]["coats"][shown] if shown else spec_coat(name)
            paint(coat, tiles.get(shown, []), tex_path)
        mat = bpy.data.materials.new(name + "_baked")
        nt = mat.node_tree
        node = nt.nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(tex_path)
        bsdf = nt.nodes["Principled BSDF"]
        bsdf.inputs["Roughness"].default_value = 0.9
        bsdf.inputs["Specular IOR Level"].default_value = 0.1
        nt.links.new(node.outputs["Color"], bsdf.inputs["Base Color"])
        clip = nt.nodes.new("ShaderNodeMath")
        clip.operation, clip.inputs[1].default_value = "GREATER_THAN", CARD_ALPHA
        nt.links.new(node.outputs["Alpha"], clip.inputs[0])
        nt.links.new(clip.outputs[0], bsdf.inputs["Alpha"])
        obj.data.materials.append(mat)
    half.hide_render = True
    bpy.data.objects.remove(half)
    for o in objs:
        bpy.data.objects.remove(o)
    bpy.context.scene.frame_set(0)
    d = coords(obj.data)
    print("{}: {} verts, {} tris, {} joints, {:.2f} x {:.2f} x {:.2f} m".format(name, len(obj.data.vertices), common.tri_count(obj), len(rig.data.bones), *(d.max(0) - d.min(0))))
    return obj, rig


def export(name):
    common.export_glb(bpy.data.objects[name + "_new"], bpy.data.objects[name + "_rig"], name, CLIPS[name], "monsters", MODELS_DIR,
                      alpha_cutoff=CARD_ALPHA if SPECS[name].get("cards") else None, material="fur")


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    names = args[args.index("--only") + 1].split(",") if "--only" in args else list(SPECS)
    for n in names:
        bpy.ops.wm.read_factory_settings(use_empty=True)  # the set's files share their names
        build(bake="--export-glb" not in args, name=n, tex_path=os.path.join(TEX_DIR, n + ".png") if "--export" in args else None)
        if "--export" in args or "--export-glb" in args:
            export(n)
