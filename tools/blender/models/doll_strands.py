"""Short hair and a short beard as strands (plan family-easter-egg): a cropped haircut no MPFB asset has, every hair a
thin blade of mesh grown on the head's own skin, as Mindfront's brows are. Opt-in by a face's `strands` (villagers.py):

  line      the hair's edge: paper_doll.HAIRLINES' form (degrees from the face's front, metres above the eyes); the
            angles may run from -180 to 180 (below 0: the figure's right), else both sides are alike.
  top, side the hairs' length in metres on the crown and over the ears.
  sweep     how far the fringe is combed aside (above 0 towards the figure's left).
  lift      how far the hairs stand off the skin (0 flat, 1 upright).
  count     hairs on the scalp.
  clump     how far the hairs gather in tufts, 0 (none: an even cap) to 1: broken fringe, spikes; `tufts` how many.
  wild      how far single hairs stray from the combing (1); fine straight hair 0.3.
  thin      how sparse the fringe's edge is, 0 to 1: the skin shows through a child's fine hair.
  goatee    the chin's and lip's hairs, 0 (none) to 1 (thick); `jaw` the stubble's along the jaw.

All points are in the head's frame (doll_body.Bodies.head_frame: the eyes' midpoint at the origin, -Y the front, Z up).
"""

import math
import random

import bpy
from mathutils import Vector as V
from mathutils.kdtree import KDTree

WHORL = V((0.0, 0.14, 0.085))  # the crown's whorl: the hairs are combed away from it
STEPS = 3  # a hair's segments
BLADE = 0.0008  # a hair's width at its root (metres)


def _triangles(head, keep):
    """The skin's triangles (head frame) whose middle keep(vertex index, point) accepts: (corners, area, normal)."""
    me = head.src.data
    inv = head.frame.inverted()
    pts = [inv @ v.co for v in me.vertices]
    me.calc_loop_triangles()
    out = []
    for t in me.loop_triangles:
        a, b, c = (pts[i] for i in t.vertices)
        mid = (a + b + c) / 3
        n = (b - a).cross(c - a)
        if n.length > 1e-10 and keep(t.vertices[0], mid):
            out.append(((a, b, c), n.length / 2, n.normalized()))
    return out


def _roots(tris, count, rng):
    """`count` points spread evenly over the triangles: (point, normal)."""
    for (a, b, c), _, n in rng.choices(tris, weights=[t[1] for t in tris], k=count) if tris else ():
        r, s = rng.random(), rng.random()
        if r + s > 1:
            r, s = 1 - r, 1 - s
        yield a + (b - a) * r + (c - a) * s, n


def _blade(verts, faces, tones, root, normal, comb, length, lift, drop, tone):
    """One hair: a tapered strip from `root`, leaving along `normal` and bending along `comb`, falling by `drop`."""
    flat = comb - normal * comb.dot(normal)
    flat = flat.normalized() if flat.length > 1e-6 else V((0, 0, -1))
    side = normal.cross(flat).normalized()
    first = len(verts)
    for k in range(STEPS + 1):
        t = k / STEPS
        p = root + normal * (0.0006 + length * lift * (t - 0.45 * t * t)) + flat * (length * t) - V((0, 0, drop * t * t))
        w = BLADE * 0.5 * (1 - 0.75 * t)
        verts += [p - side * w, p + side * w]
        tones += [tone * (0.8 + 0.3 * t)] * 2
        if k:
            i = first + 2 * k
            faces.append((i - 2, i - 1, i + 1, i))


def _material(name, colour):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.8
    bsdf.inputs["Specular IOR Level"].default_value = 0.05
    tone = nt.nodes.new("ShaderNodeAttribute")
    tone.attribute_name = "tone"
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.blend_type = "MULTIPLY"
    mix.inputs["Factor"].default_value = 1.0
    mix.inputs["A"].default_value = tuple(colour[:3]) + (1.0,)
    nt.links.new(tone.outputs["Color"], mix.inputs["B"])
    nt.links.new(mix.outputs["Result"], bsdf.inputs["Base Color"])
    # lit half as if it faced the viewer: a flat blade seen edge-on is else black, a dark rim round the head
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    lean = nt.nodes.new("ShaderNodeVectorMath")
    lean.operation = "ADD"
    unit = nt.nodes.new("ShaderNodeVectorMath")
    unit.operation = "NORMALIZE"
    nt.links.new(geo.outputs["Normal"], lean.inputs[0])
    nt.links.new(geo.outputs["Incoming"], lean.inputs[1])
    nt.links.new(lean.outputs["Vector"], unit.inputs[0])
    nt.links.new(unit.outputs["Vector"], bsdf.inputs["Normal"])
    return m


def _object(name, head, verts, faces, tones, colour):
    me = bpy.data.meshes.new(name)
    me.from_pydata([head.frame @ p for p in verts], [], faces)
    attr = me.color_attributes.new("tone", "FLOAT_COLOR", "POINT")
    for i, t in enumerate(tones):
        attr.data[i].color = (t, t, t, 1.0)
    me.materials.append(_material(name, colour))
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def smooth(e0, e1, x):
    t = max(0.0, min(1.0, (x - e0) / (e1 - e0)))
    return t * t * (3 - 2 * t)


def hair(head, spec, above, on_body, colour, seed=7):
    """The haircut: `above(point)` metres over the hair's edge (paper_doll.hairline, the body's frame), `on_body(i)`
    whether a vertex is skin."""
    rng = random.Random(seed)
    tris = _triangles(head, lambda i, q: on_body(i) and q.z > -0.09 and above(head.frame @ q) > -0.002)
    verts, faces, tones = [], [], []
    clump, thin = spec.get("clump", 0.0), spec.get("thin", 0.0)
    tufts = []  # each: its root, its length and lift factors, its lean and its shade
    if clump:
        near = KDTree(spec.get("tufts", 900))
        for i, (q, _) in enumerate(_roots(tris, spec.get("tufts", 900), rng)):
            near.insert(q, i)
            tufts.append((q, 1 + clump * rng.uniform(-0.45, 0.35), 1 + clump * rng.uniform(-0.5, 0.8),
                          V([rng.gauss(0, 0.35 * clump) for _ in range(3)]), 1 + clump * rng.uniform(-0.25, 0.25)))
        near.balance()
    for root, n in _roots(tris, spec.get("count", 24000), rng):
        up = smooth(0.03, 0.085, root.z)  # 0 over the ears, 1 on the crown
        length = (spec["side"] + (spec["top"] - spec["side"]) * up) * rng.uniform(0.75, 1.1)
        edge = above(head.frame @ root)
        length *= 0.55 + 0.45 * smooth(0.0, 0.012, edge) if root.y > -0.01 else 1.0  # short at the ears and nape
        front = up * smooth(0.06, -0.03, root.y)
        if thin and rng.random() < thin * smooth(0.0, -0.04, root.y) * smooth(0.03, 0.0, edge):
            continue
        if thin and root.y < 0.06 and rng.random() < smooth(0.012, 0.0, edge):  # the temples: no hard edge
            continue
        comb = (root - WHORL).normalized() + V((spec.get("sweep", 0.0) * front, 0, 0))
        wild = (0.07 + 0.11 * up) * spec.get("wild", 1.0)
        comb += V((rng.gauss(0, wild), rng.gauss(0, wild), rng.gauss(0, wild)))
        lift = spec.get("lift", 0.35) * (0.7 + 0.3 * up) * rng.uniform(0.7, 1.3)
        tone = rng.uniform(0.6, 1.25)
        if clump:
            middle, longer, higher, lean, shade = tufts[near.find(root)[1]]
            length *= longer
            lift *= higher
            tone = (1 + (tone - 1) * 0.6) * shade
            comb = comb.normalized() + lean * (0.4 + 0.6 * up) + (middle - root) * (0.6 * clump / length)
        _blade(verts, faces, tones, root, n, comb, length, lift, length * 0.25 * front, tone)
    return _object("strand_hair", head, verts, faces, tones, colour)


def beard_growth(spec, mouth):
    """A function of a point (head frame): how thick the beard grows there (0 to 1) and its hairs' length; `mouth` its
    centre, half width and half height. paper_doll.paint_skin shades the skin under it."""
    mc, mw, mh = mouth
    goatee, jaw = spec.get("goatee", 0.0), spec.get("jaw", 0.0)

    def growth(q):
        x, z = abs(q.x - mc.x), q.z - mc.z
        if q.y > 0.07 or z < -0.066:
            return 0.0, 0.0
        if x < mw + 0.002 and -mh - 0.003 < z < mh + 0.0015:
            return 0.0, 0.0  # the lips
        if z > 0:  # the moustache: thinner under the nose, past the mouth's corners
            lip = smooth(0.017, 0.009, z + 0.35 * max(0.0, x - 0.5 * mw)) * smooth(mw + 0.009, mw, x) * (0.45 + 0.55 * smooth(0.002, 0.01, x))
            return min(1.0, lip * goatee * 1.3), 0.004
        chin = smooth(mw + 0.026, mw - 0.008, x) * smooth(-0.018, -0.046, z) * smooth(-0.068, -0.056, z)
        chin = max(chin, 0.5 * smooth(0.007, 0.003, x) * smooth(-0.005, -0.01, z))  # the tuft under the lip
        corner = 0.22 * smooth(0.014, 0.001, abs(x - mw - 0.004)) * (0.35 + 0.65 * smooth(-0.004, -0.03, z))
        low = smooth(-0.012, -0.034, z + 0.35 * max(0.0, 0.03 - x) - 0.45 * max(0.0, x - 0.04))
        if max(chin, corner) * goatee > low * jaw:
            return max(chin, corner) * goatee, 0.0045 if chin > corner else 0.0035
        return low * jaw, 0.0022
    return growth


def beard(head, spec, mouth, on_body, colour, seed=11):
    """A goatee, a thin moustache and the jaw's stubble."""
    mc = mouth[0]
    rng = random.Random(seed)
    growth = beard_growth(spec, mouth)
    verts, faces, tones = [], [], []
    tris = _triangles(head, lambda i, q: on_body(i) and growth(q)[0] > 0.02)
    for root, n in _roots(tris, spec.get("beard_count", 26000), rng):
        thick, length = growth(root)
        if rng.random() > thick:
            continue
        out = 0.5 * (1 if root.x > mc.x else -1) if root.z > mc.z else 0.0
        comb = V((out + rng.gauss(0, 0.25), rng.gauss(0, 0.2), -1.0))
        _blade(verts, faces, tones, root, n, comb, length * rng.uniform(0.6, 1.2), 0.35, 0.0, rng.uniform(0.7, 1.4))
    return _object("strand_beard", head, verts, faces, tones, colour)
