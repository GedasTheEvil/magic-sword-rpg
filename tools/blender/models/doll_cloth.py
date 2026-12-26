"""Cloth on a woman's head (plan women-headdress): a headscarf tied at the nape (Baltic) or under the chin (Slavic), a
Germanic veil, a wimple. paper_doll.py puts it on the portraits and the doll, villager.py on the walkers.

The cloth is laid as taut linen lies: a fan of hoops, each in a plane through the knot (a veil's through the shoulders),
each the convex hull of the head's section there, so it spans the hollows and presses the ears flat. The folds run along
the hoops, so they gather towards the knot. It is one thin sheet (THIN once
paper_doll.py thickens it), its front edge folded back once; a
woven border may run beside it. The ends of a scarf are ribbons from the knot. What the sheet covers of the skin is
tucked under it (`tuck`): nothing stands out through it. No hair is made under it.

`coarse`: a walker's sheet, few faces of the fine one, joined after the walker's decimation; the fine one is baked onto
it.
Everything is built in the head's frame (Head.frame: the eyes' midpoint, -Y the face's front, metres).
"""

import math
import random

import bpy
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

THIN = 0.0016  # metres: the linen's thickness
BROW = 0.035  # metres above the eyes: the cloth's front edge
EAR_OUT = 0.005  # metres: how far an ear under the cloth stands out from the skull
HEM = 0.055  # the share of the hoops the fold at the front edge takes
BAND = (0.07, 0.115)  # the woven border's share of the hoops
FINE, COARSE = (84, 72), (15, 20)  # hoops, steps along a hoop: the fine sheet's, how many of them a walker keeps


def smooth01(x):
    x = max(0.0, min(1.0, x))
    return x * x * (3 - 2 * x)


def lerp(a, b, t):
    return a + (b - a) * t


class Shape:
    """The posed head as edges in its frame, for the hoops' sections; the body as a tree, to keep the cloth out of it."""

    def __init__(self, head, weights):
        src, W = head.src, weights
        inv = head.frame.inverted()
        co = [inv @ v.co for v in src.data.vertices]
        body, ears = W["body"], W["ears"]
        low = (inv @ V((0, 0, head.zcut))).z - 0.02
        on = [body[i] > 0.5 and co[i].z > low for i in range(len(co))]
        ear = [i for i in range(len(co)) if on[i] and ears[i] > 0.05]
        z0, z1 = min(co[i].z for i in ear), max(co[i].z for i in ear)
        y0, y1 = min(co[i].y for i in ear), max(co[i].y for i in ear)
        skull = max(abs(co[i].x) for i in range(len(co)) if on[i] and ears[i] <= 0.05 and z0 < co[i].z < z1 + 0.02
                    and y0 < co[i].y < y1 + 0.02)
        for i in ear:
            co[i].x = math.copysign(min(abs(co[i].x), skull + EAR_OUT), co[i].x)
        self.co = co
        self.edges = [(co[a], co[b]) for a, b in (e.vertices for e in src.data.edges) if on[a] and on[b]]
        mid = [co[i] for i in range(len(co)) if on[i] and abs(co[i].x) < 0.012]
        occiput = max((p for p in mid if p.z > -0.03), key=lambda p: p.y)
        self.back, self.back_z = occiput.y, occiput.z
        nape = [p for p in mid if -0.085 < p.z < -0.06 and p.y > 0.05]
        self.nape = max(p.y for p in nape)
        front = [p for p in mid if p.y < 0.05]
        chin = min((p for p in front if -0.135 < p.z < -0.085), key=lambda p: p.y)
        self.chin = V((0, chin.y, chin.z))
        self.under = min(p.z for p in front if p.y < chin.y + 0.03 and p.z > chin.z - 0.04)  # the jaw's underside
        # the body the cloth lies on: the skin, and the clothes' helper standing for them
        me = src.data
        keep = [p for p in me.polygons if all(body[i] > 0.5 or W["tights"][i] > 0.5 for i in p.vertices)
                and me.vertices[p.vertices[0]].co.z > 1.1 and not any(ears[i] > 0.05 for i in p.vertices)]
        self.tree = BVHTree.FromPolygons([v.co for v in me.vertices], [p.vertices[:] for p in keep])
        self.cloth = [W["tights"][p.vertices[0]] > 0.5 for p in keep]

    def section(self, pivot, turn, bulge):
        """The head's outline points (x, how far from the pivot) in the plane through the pivot, x and the direction
        `turn` (0 ahead, half pi up), bowed back by `bulge` in its middle."""
        ey, ez = -math.cos(turn), math.sin(turn)
        ny, nz = ez, -ey

        def at(p):
            dy, dz = p.y - pivot.y, p.z - pivot.z
            s = dy * ey + dz * ez
            return s, dy * ny + dz * nz - bow(s, bulge)
        out = []
        for a, b in self.edges:
            sa, da = at(a)
            sb, db = at(b)
            if (da < 0) != (db < 0):
                k = da / (da - db)
                s = lerp(sa, sb, k)
                if s > 0.0:
                    out.append((lerp(a.x, b.x, k), s))
        return out


def bow(s, bulge):
    """Back at the cheeks and the ears, forward again over the temples (`s` metres from the pivot)."""
    return bulge * math.sin(math.pi * max(0.0, min(1.35, s / 0.165)))


def outline(points, half):
    """The upper convex hull of the points from (half, 0) over the top to (-half, 0)."""
    pts = sorted(set(points + [(-half, 0.0), (half, 0.0)]))
    hull = []
    for p in reversed(pts):  # from right to left, turning left
        while len(hull) > 1 and ((hull[-1][0] - hull[-2][0]) * (p[1] - hull[-2][1])
                                 - (hull[-1][1] - hull[-2][1]) * (p[0] - hull[-2][0])) <= 0:
            hull.pop()
        hull.append(p)
    # a section wider than the base: the hull of its lower side too
    low = []
    for p in pts:
        while len(low) > 1 and ((low[-1][0] - low[-2][0]) * (p[1] - low[-2][1])
                                - (low[-1][1] - low[-2][1]) * (p[0] - low[-2][0])) <= 0:
            low.pop()
        low.append(p)
    ring = low + hull[1:-1]  # anticlockwise from the leftmost
    k = ring.index((half, 0.0)) if (half, 0.0) in ring else min(range(len(ring)), key=lambda i: math.dist(ring[i], (half, 0)))
    ring = ring[k:] + ring[:k]
    end = ring.index((-half, 0.0)) if (-half, 0.0) in ring else min(
        range(len(ring)), key=lambda i: math.dist(ring[i], (-half, 0)))
    return ring[:end + 1]


def resample(line, n):
    """n + 1 points along the line, its middle where it crosses x = 0 (both sides alike in number)."""
    k = next((i for i in range(len(line) - 1) if line[i][0] >= 0 > line[i + 1][0]), len(line) // 2 - 1)
    a, b = line[k], line[k + 1]
    f = a[0] / max(1e-9, a[0] - b[0])
    top = (0.0, lerp(a[1], b[1], f))
    out = []
    for part in (line[:k + 1] + [top], [top] + line[k + 1:]):
        ds = [0.0]
        for p, q in zip(part, part[1:]):
            ds.append(ds[-1] + math.dist(p, q))
        half, i = [], 0
        for j in range(n // 2 + 1):
            d = ds[-1] * j / (n // 2)
            while i < len(ds) - 2 and ds[i + 1] < d:
                i += 1
            w = (d - ds[i]) / max(1e-9, ds[i + 1] - ds[i])
            half.append((lerp(part[i][0], part[i + 1][0], w), lerp(part[i][1], part[i + 1][1], w)))
        out += half if not out else half[1:]
    return out


class Pleats:
    """The folds' height over the hoops (u: 0 the front edge to 1) and along them (t: -1 to 1, 0 on top)."""

    def __init__(self, seed, count, high, wide, top, first=0.1, last=0.95):
        r = random.Random(seed)
        self.rows = []
        for k in range(count):
            u = first + (last - first) * (k + r.uniform(0.15, 0.85)) / count
            self.rows.append((u, wide * r.uniform(0.7, 1.35), high * r.uniform(0.55, 1.2), r.uniform(-0.05, 0.05),
                              r.uniform(0, 6.28), r.choice((-1, 1)) * r.uniform(0.0, 0.7)))
        for _ in range(count * 3):  # the small creases between them
            self.rows.append((r.uniform(first, 1.0), wide * r.uniform(0.2, 0.4), high * r.uniform(0.12, 0.26), r.uniform(-0.09, 0.09),
                              r.uniform(0, 6.28), r.choice((-1, 1)) * r.uniform(0.3, 1.0)))
        self.top = top  # the share of a fold's height left on top of the head

    def at(self, u, t):
        h = 0.0
        for u0, wide, high, wob, phase, side in self.rows:
            x = (u - u0 - wob * math.sin(2.2 * t + phase)) / wide + 0.5
            if 0.0 < x < 1.0:
                near = lerp(self.top, 1.0, smooth01(abs(t) * 1.25)) * lerp(1.0, 0.35, smooth01(-side * t))
                h += high * near * math.sin(math.pi * x ** 0.55) ** 1.25
        return h


class Hanging:
    """A veil's folds: `Pleats` over the head, behind it upright ones, deeper as they fall."""

    def __init__(self, pleats, seed):
        self.pleats, self.phase = pleats, random.Random(seed + "hang").uniform(0, 6.28)

    def at(self, u, t):
        behind = smooth01((u - 0.42) / 0.25)
        wave = 0.5 + 0.5 * math.sin(self.phase + 15 * t + 1.5 * math.sin(4 * t))
        return self.pleats.at(u, t) * (1 - behind) + 0.0105 * behind * smooth01((u - 0.45) / 0.4) * wave ** 1.4


def fan(shape, hoops, steps, count, lift, pleats, bows=0.0, edge=None, curtain=None):
    """The sheet's rows of points: `hoops(u)` a hoop's (pivot, turn, half width at the pivot); `curtain(u)` how far
    back the cloth hangs down from the occiput (none: it follows the neck)."""
    rows, outs = [], []
    n = steps
    for i in range(count + 1):
        u = i / count
        pivot, turn, half = hoops(u)
        bulge = bows * (1 - u) ** 2
        pts = shape.section(pivot, turn, bulge)
        if curtain and math.cos(turn) < -0.05:
            far = curtain(u)
            for x in (0.0, 0.016, 0.031, 0.045, 0.057):  # the occiput's round section carried down
                s = (far - x * x / 0.15 - pivot.y) / -math.cos(turn)
                if s > 0.0 and pivot.z + s * math.sin(turn) < shape.back_z:
                    pts += [(-x, s), (x, s)]
        line = resample(outline(pts, half), n)
        ey, ez = -math.cos(turn), math.sin(turn)
        row, out = [], []
        for j, (x, s) in enumerate(line):
            a, b = line[max(0, j - 1)], line[min(n, j + 1)]
            nx, ns = b[1] - a[1], a[0] - b[0]
            ln = max(1e-9, math.hypot(nx, ns))
            nx, ns = nx / ln, ns / ln
            d = bow(s, bulge)
            row.append(V((x, pivot.y + ey * s + ez * d, pivot.z + ez * s - ey * d)))
            out.append(V((nx, ey * ns, ez * ns)))
        rows.append(row)
        outs.append(out)
    for _ in range(2 if count > 40 else 0):  # the hull's facets
        rows = [[row[j] if j in (0, n) else ((row[j - 1] + row[j + 1]) * 0.25 + row[j] * 0.5) for j in range(n + 1)] for row in rows]
        rows = [rows[i] if i in (0, count) else [(a + c) * 0.25 + b * 0.5 for a, b, c in zip(rows[i - 1], rows[i], rows[i + 1])]
                for i in range(count + 1)]
    for i, (row, out) in enumerate(zip(rows, outs)):
        u = i / count
        for j in range(n + 1):
            t = 2 * j / n - 1
            h = lift + pleats.at(u, t)
            h += 0.0024 * (1 - smooth01((u - HEM * 0.75) / (HEM * 0.4)))  # the edge folded back
            row[j] = row[j] + out[j] * h + (edge(u, t) if edge else V())
    return rows


class Sheet:
    """The vertices and faces gathered, then one object. `coarse`: of each grid only some rows and points, so a walker's
    sheet lies on the fine one its texture is baked from; further off the clothes, whose decimated faces bulge."""

    def __init__(self, shape, head, coarse, over=0.028):
        self.shape, self.head, self.coarse, self.over = shape, head, coarse, over  # over: off the clothes, coarse
        self.co, self.faces, self.mats = [], [], []
        self.shade = []  # per vertex: how deep in a fold, 0 to 1
        self.main = 0  # the first grid's faces: the cloth on the head itself

    def grid(self, rows, mat=lambda i, j: 0, closed=False, middle=None, few=(4, 6)):
        if self.coarse:
            m, n = len(rows) - 1, len(rows[0]) - (0 if closed else 1)
            across = [round(n * j / few[1]) for j in range(few[1] + (0 if closed else 1))]
            rows = [[rows[round(m * i / few[0])][j] for j in across] for i in range(few[0] + 1)]
            if not closed:
                off_body(self.shape, self.head, rows, gap=0.007, over=self.over)
        first = len(self.co)
        n = len(rows[0])
        for row in rows:
            self.co += row
        self.shade += hollows(rows, closed)
        faces = []
        for i in range(len(rows) - 1):
            for j in range(n if closed else n - 1):
                a, b = first + i * n + j, first + i * n + (j + 1) % n
                faces.append((a, b, b + n, a + n))
                self.mats.append(mat(i, j))
        out = 0.0  # its outer side: away from the head (a bake looks along the normals)
        for a, b, c, d in faces:
            p = (self.co[a] + self.co[c]) * 0.5
            out += (self.co[c] - self.co[a]).cross(self.co[d] - self.co[b]).dot(p - (middle or V((0, 0.07, p.z if p.z < 0 else 0.0))))
        self.faces += faces if out > 0 else [f[::-1] for f in faces]
        self.main = self.main or len(self.faces)

    def object(self, name, mats, head):
        me = bpy.data.meshes.new(name)
        me.from_pydata([head.frame @ p for p in self.co], [], self.faces)
        for m in mats:
            me.materials.append(m)
        for p, m in zip(me.polygons, self.mats):
            p.material_index = m
            p.use_smooth = True
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        fold = me.attributes.new("fold", "FLOAT", "POINT")
        fold.data.foreach_set("value", self.shade)
        ob["main"] = self.main
        return ob


def hollows(rows, closed):
    """Per point of the grid how far it lies in a fold's hollow (0 to 1): dusk there, as a painter lays it (the bakes and
    the small pictures show no fold by the light alone)."""
    m, n = len(rows), len(rows[0])
    middle = sum((p for row in rows for p in row), V()) / (m * n)
    reach = max(1, m // 28)
    deep = []
    for i in range(m):
        a, b = rows[max(0, i - reach)], rows[min(m - 1, i + reach)]
        c, d = rows[max(0, i - 2 * reach)], rows[min(m - 1, i + 2 * reach)]
        raw = []
        for j in range(n):
            p = rows[i][j]
            mean = (a[j] + b[j] + c[j] + d[j]) * 0.25
            raw.append((mean - p).dot((p - middle).normalized()))
        level = max(0.0, sum(raw) / n)  # the nape's own hollow is no fold
        deep += [max(0.0, min(1.0, (q - level) / 0.0032)) for q in raw]
    return deep


def off_body(shape, head, rows, gap=0.004, over=0.022):
    """The points kept `gap` off the skin, `over` off the clothes' helper (the clothes and air)."""
    inv = head.frame.inverted()
    for row in rows:
        for j, p in enumerate(row):
            q = head.frame @ p
            at, no, face, _ = shape.tree.find_nearest(q, 0.08)
            if at is None:
                continue
            need = over if shape.cloth[face] else gap
            d = (q - at).dot(no)
            if d < need:
                row[j] = inv @ (q + no * (need - d))
    return rows


def evenly(line, n):
    """n + 1 points at even steps along the line, its small kinks gone."""
    ds = [0.0]
    for p, q in zip(line, line[1:]):
        ds.append(ds[-1] + (q - p).length)
    out, i = [], 0
    for j in range(n + 1):
        d = ds[-1] * j / n
        while i < len(ds) - 2 and ds[i + 1] < d:
            i += 1
        out.append(line[i].lerp(line[i + 1], (d - ds[i]) / max(1e-9, ds[i + 1] - ds[i])))
    for _ in range(4):
        out = [out[0]] + [(a + c) * 0.25 + b * 0.5 for a, b, c in zip(out, out[1:], out[2:])] + [out[-1]]
    return out


def eased(shape, head, rows):
    """off_body, the raggedness the push leaves smoothed away (the first row stays)."""
    m, n = len(rows) - 1, len(rows[0]) - 1
    for _ in range(9 if m > 6 else 0):
        off_body(shape, head, rows, over=0.024)
        rows = [rows[0]] + [[(rows[i][max(0, j - 1)] + rows[i][min(n, j + 1)] + rows[i - 1][j] + rows[min(m, i + 1)][j]) * 0.125
                             + rows[i][j] * 0.5 for j in range(n + 1)] for i in range(1, m + 1)]
    return off_body(shape, head, rows)


def ribbon(path, side, wide, steps, across, curl, seed):
    """An end of the scarf: rows across a line through the `path`'s points, `wide(k)` metres broad (k: 0 to 1 along it),
    turned out along `side`, creased lengthwise by `curl`."""
    r = random.Random(seed)
    phase = r.uniform(0, 6.28)
    rows = []
    for i in range(steps + 1):
        k = i / steps
        x = k * (len(path) - 1)
        a = min(int(x), len(path) - 2)
        f = x - a
        p0, p1, p2, p3 = path[max(0, a - 1)], path[a], path[a + 1], path[min(len(path) - 1, a + 2)]
        c = 0.5 * (2 * p1 + (p2 - p0) * f + (2 * p0 - 5 * p1 + 4 * p2 - p3) * f * f + (3 * p1 - p0 - 3 * p2 + p3) * f ** 3)
        d = (p2 - p1).normalized()
        s = (side - d * side.dot(d)).normalized()
        out = d.cross(s)
        w = wide(k)
        rows.append([c + s * w * q + out * curl * math.sin(phase + 5.5 * q + 1.5 * k) * smooth01(3 * k)
                     for q in (2 * j / across - 1 for j in range(across + 1))])
    return rows


def knot(at, size, seed):
    """A knot of cloth: a lump with creases round it."""
    r = random.Random(seed)
    phase = r.uniform(0, 6.28)
    n, m = 24, 14
    rows = []
    for i in range(m + 1):
        b = math.pi * (0.03 + 0.94 * i / m)
        row = []
        for j in range(n):
            a = 2 * math.pi * j / n
            k = 1.0 + 0.13 * math.sin(3 * a + 4 * b + phase)
            row.append(at + V((size.x * k * math.cos(b), size.y * k * math.sin(b) * math.cos(a), size.z * k * math.sin(b) * math.sin(a))))
        rows.append(row)
    return rows


def border(band, count):
    """The material (1: the woven border) of a hoop's faces."""
    def mat(i, j):
        u = (i + 0.5) / count
        return 1 if band and BAND[0] < u < BAND[1] else 0
    return mat


def nape_scarf(head, W, mats, seed, band, coarse=False):
    """A kerchief over the hair, drawn back over the ears and tied at the nape: a married Balt's."""
    shape = Shape(head, W)
    count, steps = FINE
    at = V((0, shape.nape + 0.004, -0.072))
    first = math.atan2(BROW - at.z, at.y + 0.004)
    last = math.radians(152)
    tilt = random.Random(seed + "tilt").uniform(-0.0025, 0.0025)
    rows = fan(shape, lambda u: (at, lerp(first, last, u ** 1.15), 0.012), steps, count, 0.0035 + (0.0012 if coarse else 0),
               Pleats(seed, 9, 0.012, 0.1, 0.8, 0.13), bows=0.012,
               edge=lambda u, t: V((0, 0, (1 - u) * (tilt * t * 2 + 0.0015 * math.sin(4 * t + 1)))))
    sheet = Sheet(shape, head, coarse)
    sheet.grid(off_body(shape, head, rows), border(band, COARSE[0] if coarse else count), few=COARSE)
    # the cloth's corner hanging over the neck, under the ends
    n = 20
    flap = [[V((0.05 * (1 - 0.85 * k) * q, at.y + 0.014 + 0.02 * k + 0.003 * math.sin(7 * q), at.z + 0.012 - 0.115 * k))
             for q in (2 * j / n - 1 for j in range(n + 1))] for k in (i / 14 for i in range(15))]
    sheet.grid(off_body(shape, head, flap), few=(3, 4))
    at = V((0, at.y + 0.016, at.z + 0.002))
    sheet.grid(knot(at, V((0.021, 0.014, 0.016)), seed), closed=True, middle=at, few=(4, 7))
    r = random.Random(seed + "ends")
    for s in (-1, 1):
        far, end = r.uniform(0.084, 0.096), r.uniform(0.13, 0.15)
        path = [at + V((s * 0.012, 0, 0)), V((s * 0.044, at.y - 0.002, at.z - 0.034)), V((s * 0.07, at.y - 0.024, at.z - 0.08)),
                V((s * far, at.y - 0.05, at.z - end))]
        rows = ribbon(path, V((s * 0.8, 0.1, 0.6)), lambda k: lerp(0.009, 0.026, smooth01(k * 1.5)),
                      22, 10, 0.004, seed + str(s))
        sheet.grid(eased(shape, head, rows), few=(4, 2))
    return sheet.object("scarf", mats, head)


def chin_scarf(head, W, mats, seed, band, coarse=False, wimple=False):
    """A kerchief over the hair and the ears, tied under the chin: a Slavic woman's. `wimple`: no ends, close to the
    face, for a veil to lie on."""
    shape = Shape(head, W)
    count, steps = FINE
    at = V((0, shape.chin.y + 0.03, shape.under - 0.004))
    first = math.atan2(BROW - (0.006 if wimple else 0.0) - at.z, at.y + 0.004)
    last = math.radians(205)
    back = lerp(shape.nape, shape.back, 0.55)
    rows = fan(shape, lambda u: (at, lerp(first, last, u), 0.012), steps, count, (0.002 if wimple else 0.0035) + (0.0012 if coarse else 0),
               Pleats(seed, 5 if wimple else 10, 0.003 if wimple else 0.012, 0.095, 0.75, 0.13), bows=0.02 if wimple else 0.03,
               curtain=None if wimple else lambda u: lerp(shape.back, back, smooth01((u - 0.6) / 0.4)))
    sheet = Sheet(shape, head, coarse)
    sheet.grid(off_body(shape, head, rows), border(band, COARSE[0] if coarse else count), few=COARSE)
    if not wimple:
        # its corner down the back, from the last hoop
        lo, hi = round(steps * 0.18), round(steps * 0.82)
        edge = rows[-1][lo:hi + 1]
        n = 18
        flap = []
        for i in range(n + 1):
            k = i / n
            flap.append([p + V((-p.x * 0.35 * k, 0.03 * k, -0.15 * k * (1 - abs(2 * j / (hi - lo) - 1) ** 1.5) - 0.02 * k)) for j, p in enumerate(edge)])
        sheet.grid(eased(shape, head, flap), few=(4, 14))
        at = V((0, at.y - 0.012, at.z - 0.01))
        sheet.grid(knot(at, V((0.02, 0.013, 0.014)), seed), closed=True, middle=at, few=(4, 7))
        r = random.Random(seed + "ends")
        for s in (-1, 1):
            down, out = r.uniform(0.085, 0.105), r.uniform(0.055, 0.068)
            path = [at + V((s * 0.01, 0, 0)), at + V((s * 0.026, -0.008, -0.022)), at + V((s * out * 0.8, -0.012, -down * 0.55)),
                    at + V((s * out, -0.01, -down))]
            sheet.grid(eased(shape, head, ribbon(path, V((s, 0, 0.55)), lambda k: lerp(0.007, 0.02, smooth01(k * 1.6)),
                                                 22, 10, 0.004, seed + str(s))), few=(4, 2))
    return sheet.object("wimple" if wimple else "scarf", mats, head)


def veil(head, W, mats, seed, coarse=False, over=0.0):
    """A linen veil lying loose over the head, open in front, falling on the shoulders and the back: a Germanic woman's.
    `over`: metres it lies further out (over a wimple)."""
    shape = Shape(head, W)
    count, steps = FINE
    low = (head.frame.inverted() @ V((0, 0, 1.5))).z
    first = math.atan2(BROW + 0.004 - low, 0.036)
    back = shape.back - 0.012

    def hoop(u):
        return V((0, lerp(0.032, 0.085, u), low)), lerp(first, math.pi, u), 0.094 + 0.02 * math.sin(math.pi * u) + over
    phase = random.Random(seed + "wave").uniform(0, 6.28)

    def wave(u, t):  # the open edge hangs in a slack line
        a = smooth01(abs(t) * 1.3 - 0.25) * (1 - smooth01(u * 3))
        return V((math.copysign(1.0, t) * -0.006 * math.sin(7.5 * abs(t) + phase + t), 0.007 * math.sin(9 * abs(t) + phase), 0)) * a
    rows = fan(shape, hoop, steps, count, 0.004 + over + (0.0012 if coarse else 0),
               Hanging(Pleats(seed, 9, 0.0125, 0.13, 0.55, 0.12), seed), bows=0.014, edge=wave,
               curtain=lambda u: lerp(shape.back, back, smooth01((u - 0.6) / 0.4)))
    rows = off_body(shape, head, rows)
    sheet = Sheet(shape, head, coarse, over=0.038)
    sheet.grid(rows, border(False, count), few=COARSE)
    # on over the shoulders and down the back: the lower edge carried on
    edge = [row[0] for row in rows] + rows[-1][1:-1] + [row[-1] for row in reversed(rows)]
    edge = evenly(edge, 110)
    n = 20
    axis = V((0, 0.06, 0))
    r = random.Random(seed + "fall")
    phase = r.uniform(0, 6.28)
    fall = []
    for i in range(n + 1):
        k = i / n
        row = []
        for j, p in enumerate(edge):
            d = V((p.x, p.y - axis.y, 0)).normalized()
            behind = smooth01((d.y + 0.35) / 1.1)
            wave = math.sin(phase + 21 * j / len(edge)) * 0.006 * smooth01(2 * k)
            full = lerp(0.3, 1.0, smooth01(min(j, len(edge) - 1 - j) / (0.22 * len(edge))))  # its front corners rounded
            row.append(p + (d * (lerp(0.055, 0.045, behind) * k + wave) + V((0, 0, -lerp(0.05, 0.15, behind) * k))) * full)
        fall.append(row)
    sheet.grid(eased(shape, head, fall), few=(4, 26))
    return sheet.object("veil", mats, head)


def tuck(skin, cloths, centre, gap=0.0022, deep=0.012):
    """The skin's vertices the `cloths` cover moved under them (an ear pressed flat); returns which are covered more than
    `deep` metres from the cloth's edge (a walker needs no faces there). `centre`: a point inside the head."""
    covered = set()
    trees = []
    for o in cloths:
        me = o.data
        uses = {}
        main = me.polygons[:o["main"]]
        for p in main:
            for k in p.edge_keys:
                uses[k] = uses.get(k, 0) + 1
        ends = {i for k, n in uses.items() if n == 1 for i in k}
        rim = KDTree(len(ends))
        for i in ends:
            rim.insert(me.vertices[i].co, i)
        rim.balance()
        trees.append((BVHTree.FromPolygons([v.co for v in me.vertices], [p.vertices[:] for p in main]), rim))
    for v in skin.data.vertices:
        ray = v.co - centre
        far = ray.length
        if far > 0.24:
            continue
        ray.normalize()
        for tree, rim in trees:
            at, _, _, d = tree.ray_cast(centre, ray, 0.24)
            if at is None or not d - 0.03 < far < d + 0.035:
                continue
            if far > d - gap:
                v.co = centre + ray * (d - gap)
            if rim.find(at)[2] > deep:
                covered.add(v.index)
    return covered
