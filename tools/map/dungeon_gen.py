"""The first draft of a dungeon (plan dungeon-draft; design.md Maps): an indoor.map in content/maps/dungeons/NAME/ from a
short text of rooms and links. Run it once per dungeon: from then on indoor.map is the source, edited by hand; it refuses
to write over a map.

    python3 tools/map/dungeon_gen.py NAME PLAN [--out DIR] [--seed N]

The author places the rooms, the tool does the geometry: sectors with shared edges, wound clockwise, the `mover`, `wall`
and `exit` lines with their edge numbers, one light a room. PLAN, a line each, metres, x east, z south, `#` a comment
(an example with every kind: tools/map/dungeons/eight_rooms.txt):

* `textures FLOOR CEIL WALL`, `title WORDS...`, `music`, `ambience`, `ambient`, `wake`, `faction`, `water`: go into the map
  as they are (design.md, Maps); textures left out are the cave's.
* `room ID X,Z size WxD floor H ceil H [shape hall|round|cave] [tex FLOOR CEIL WALL]`: X,Z its centre, W east to west, D north
  to south; hall (a rectangle) by default. --seed roughens the caves' walls, nothing else.
* `passage|slope|stairs|door|secret|crawl A B [width W] [height H] [at C] [first x|z]`: a way between two rooms. Straight
  where they face each other (in the middle, or its centre line at x or z = C), else with one corner (`first x`: it leaves A
  east or west). It has A's textures. The ends of all but slope and stairs lie within a step of each other.
  * passage: 2 m wide, 2.6 m high unless said; slope: at most 30 degrees; stairs: steps of at most 0.35 m, on the longer leg;
  * door: a plank door in the middle, or the whole way when it is short; also `key ITEM`;
  * secret: a secret door in A's wall (1.6 m wide), the way behind it to B; also `difficulty N` (6);
  * crawl: a tight way, 1.2 m wide and 2 m high (the party cannot stoop).
* `entrance ID ROOM north|south|east|west [map REGION]`: the way in on that side of the room; with `map` an alcove with the
  exit out to the region (which needs its door back: `door X Z map NAME entrance ID`).

Monsters, chests and torches are the author's: a place a room stands in the map as a comment. Then run `bin/mapcheck -v DIR`
and look at it with `python3 tools/map/render.py DIR`.
"""

import argparse
import math
import os
import random
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from render import REPO  # noqa: E402

SIDES = {"north": (0, -1), "east": (1, 0), "south": (0, 1), "west": (-1, 0)}
ARRIVE_YAW = {"north": 180, "east": 90, "south": 0, "west": 270}  # looking in, away from the door on that side
FRONT_YAW = {"north": 0, "east": 270, "south": 180, "west": 90}  # a thing's at that wall, its front into the room
KINDS = ("passage", "slope", "stairs", "door", "secret", "crawl")
SHAPES = ("hall", "round", "cave")
HEADER = ("title", "music", "ambience", "ambient", "wake", "faction", "water")
TEXTURES = "cave_floor cave_ceiling cave_wall"
WIDTH, HEIGHT = 2.0, 2.6
CRAWL_WIDTH, CRAWL_HEIGHT = 1.2, 2.0
SECRET_WIDTH, SECRET_HEIGHT, SECRET_DEPTH = 1.6, 2.1, 0.6  # src/world/indoor.h
SECRET_DIFFICULTY = 6
MIN_WIDTH, MIN_HEIGHT = 1.0, 2.0  # the body is 0.8 m wide and 1.8 m high (src/world/body.h)
STEP_UP = 0.5  # what the body steps up
RISE, TREAD, MIN_TREAD = 0.35, 0.6, 0.3  # a stair's step
MAX_SLOPE = math.tan(math.radians(30))
CORNER = 0.3  # the least wall left between an opening and a room's corner
MIN_LEG = 0.4
DOOR_DEPTH, DOOR_LEG = 0.5, 1.5  # a way shorter than DOOR_LEG is all door
ROUGH = 0.16  # a cave wall's in and out, a part of its radius
SAMPLE = 0.1  # metres between the points at which volumes are compared


class PlanError(Exception):
    pass


def num(v):
    text = f"{v:.6f}".rstrip("0").rstrip(".")
    return "0" if text in ("-0", "") else text


def cm(v):
    return round(v, 2) + 0.0


def slip(cond, text):
    if cond:
        raise PlanError(text)


class Sector:
    def __init__(self, sid, points, floor, ceil, slope=(0.0, 0.0), extra=""):
        self.id, self.points, self.slope, self.extra = sid, points, slope, extra
        self.floor, self.ceil = floor, ceil  # at the first point; the ceiling slopes with the floor

    def edge(self, a, b):
        """The number of the edge from a to b."""
        n = len(self.points)
        for i in range(n):
            if self.points[i] == a and self.points[(i + 1) % n] == b:
                return i
        raise PlanError(f"sector {self.id} has no edge {a} {b}")

    def edge_to(self, other):
        """The number of the edge it shares with another sector."""
        n, m = len(self.points), len(other.points)
        back = {(other.points[(j + 1) % m], other.points[j]) for j in range(m)}
        for i in range(n):
            if (self.points[i], self.points[(i + 1) % n]) in back:
                return i
        raise PlanError(f"sectors {self.id} and {other.id} share no edge")

    def line(self):
        out = f"sector {self.id} floor {num(self.floor)} ceil {num(self.ceil)}{self.extra}"
        if any(self.slope):
            s = ",".join(num(v) for v in self.slope)
            out += f" floor-slope {s} ceil-slope {s}"
        return out + " poly " + " ".join(f"{num(x)},{num(z)}" for x, z in self.points)


class Room:
    def __init__(self, rid, x, z, w, d, floor, ceil, shape, extra, seed):
        self.id, self.x, self.z, self.w, self.d, self.floor, self.ceil = rid, x, z, w, d, floor, ceil
        x0, x1, z0, z1 = x - w / 2, x + w / 2, z - d / 2, z + d / 2
        if shape == "hall":
            points = [(x0, z0), (x1, z0), (x1, z1), (x0, z1)]
        else:
            rng = random.Random(f"{seed} {rid}")
            n = max(10, min(24, round(math.pi * (w + d) / 2 / 2)))
            points = []
            for i in range(n):  # clockwise: x right, z down
                a = 2 * math.pi * (i + 0.5) / n
                r = 1 - rng.random() * ROUGH * 2 if shape == "cave" else 1
                points.append((x + math.cos(a) * w / 2 * r, z + math.sin(a) * d / 2 * r))
        self.sector = Sector(rid, [(cm(px), cm(pz)) for px, pz in points], floor, ceil, extra=extra)
        self.taken = set()  # the points of the openings cut so far
        self.sides = set()  # the sides with an opening

    def span(self, axis):
        c, s = ((self.x, self.w), (self.z, self.d))[axis]
        return c - s / 2, c + s / 2

    def crossing(self, side, across):
        """The outermost point of the wall on a side where the line at `across` leaves the room: (depth, edge)."""
        dx, dz = SIDES[side]
        best = None
        points = self.sector.points
        for i, (ax, az) in enumerate(points):
            bx, bz = points[(i + 1) % len(points)]
            (a, b), (da, db) = ((ax, bx), (az * dz, bz * dz)) if dz else ((az, bz), (ax * dx, bx * dx))
            if a != b and min(a, b) <= across <= max(a, b):
                depth = da + (db - da) * (across - a) / (b - a)
                if best is None or depth > best[0]:
                    best = (depth, i)
        slip(best is None, f"room {self.id} has no wall on its {side} side there")
        return best

    def open(self, side, across, width):
        """Cuts a flat opening into the wall; returns its depth (the coordinate along the side's axis, signed as it)."""
        dx, dz = SIDES[side]
        axis = 0 if dz else 1
        lo, hi = self.span(axis)
        slip(across - width / 2 < lo + CORNER - 1e-6 or across + width / 2 > hi - CORNER + 1e-6,
             f"room {self.id}'s {side} side is too narrow for an opening of {num(width)} m at {num(across)}")
        turn = -dz if dz else dx  # +1: clockwise along this side the across coordinate grows
        ends = [cm(across - turn * width / 2), cm(across + turn * width / 2)]
        (d1, e1), (d2, e2) = (self.crossing(side, a) for a in ends)
        points = self.sector.points
        n = len(points)
        cut, i = [], e1
        while i != e2:
            i = (i + 1) % n
            cut.append(points[i])
        around = set(cut) | {points[e1], points[(e2 + 1) % n]}
        slip(len(cut) > n - 3, f"room {self.id} is too small for an opening on its {side} side")
        slip(self.taken & set(cut) or len(self.taken & around) > 1,
             f"room {self.id}'s openings on its {side} side are too near each other")
        sign = dz or dx
        depth = cm(max([d1, d2] + [(p[1] if dz else p[0]) * sign for p in cut]))

        def at(a, d):
            return (a, cm(d * sign)) if dz else (cm(d * sign), a)

        new = [at(ends[0], depth), at(ends[1], depth)]
        self.taken |= set(new)
        if depth - d1 > 0.05:
            new.insert(0, at(ends[0], d1))
        if depth - d2 > 0.05:
            new.append(at(ends[1], d2))
        keep, i = [], (e2 + 1) % n
        while True:
            keep.append(points[i])
            if i == e1:
                break
            i = (i + 1) % n
        self.sector.points = [p for k, p in enumerate(keep + new) if p != (keep + new)[k - 1]]
        self.sides.add(side)
        return cm(depth * sign)


def rect(p, q, width):
    """The piece of a way from p to q (one axis), clockwise."""
    (x0, x1), (z0, z1) = sorted((p[0], q[0])), sorted((p[1], q[1]))
    if p[0] == q[0]:
        x0, x1 = cm(p[0] - width / 2), cm(p[0] + width / 2)
    else:
        z0, z1 = cm(p[1] - width / 2), cm(p[1] + width / 2)
    return [(x0, z0), (x1, z0), (x1, z1), (x0, z1)]


def side_towards(delta, axis):
    return (("west", "east"), ("north", "south"))[axis][delta > 0]


def route(a, b, width, at, first):
    """Opens both rooms and returns the way's legs [(p, q), ...]; between two legs lies a square corner."""
    for axis in (0, 1):  # do they face each other across the other axis?
        other = 1 - axis
        lo = max(a.span(axis)[0], b.span(axis)[0]) + CORNER + width / 2
        hi = min(a.span(axis)[1], b.span(axis)[1]) - CORNER - width / 2
        gap = max(a.span(other)[0], b.span(other)[0]) - min(a.span(other)[1], b.span(other)[1])
        if lo > hi + 1e-6 or gap <= 0 or first:
            continue
        c = cm((lo + hi) / 2 if at is None else at)
        slip(not lo - 1e-6 <= c <= hi + 1e-6, f"at {num(c)} the rooms do not face each other ({num(lo)} to {num(hi)})")
        d = side_towards((b.x, b.z)[other] - (a.x, a.z)[other], other)
        back = side_towards((a.x, a.z)[other] - (b.x, b.z)[other], other)
        ends = [a.open(d, c, width), b.open(back, c, width)]
        slip(abs(ends[1] - ends[0]) < MIN_LEG, f"the rooms stand less than {num(MIN_LEG)} m apart")
        return [tuple((c, e) if other else (e, c) for e in ends)]
    slip(at is not None, "`at` needs two rooms that face each other")
    axis = {"x": 0, "z": 1, None: None}[first]
    if axis is None:  # the corner must lie clear of both rooms
        clear = [k for k in (0, 1) if not (a.span(k)[0] < (b.x, b.z)[k] < a.span(k)[1]) and
                 not (b.span(1 - k)[0] < (a.x, a.z)[1 - k] < b.span(1 - k)[1])]
        slip(not clear, "no straight way and no way with one corner: move a room, or link them by a third")
        axis = clear[0]
    ac, bc = (a.x, a.z), (b.x, b.z)
    corner = (cm(b.x), cm(a.z)) if axis == 0 else (cm(a.x), cm(b.z))
    out = side_towards(bc[axis] - ac[axis], axis)
    into = side_towards(ac[1 - axis] - bc[1 - axis], 1 - axis)
    da, db = a.open(out, cm(ac[1 - axis]), width), b.open(into, cm(bc[axis]), width)

    def on(k, along, base):
        return (along, base[1]) if k == 0 else (base[0], along)

    s1 = math.copysign(width / 2, bc[axis] - ac[axis])
    s2 = math.copysign(width / 2, bc[1 - axis] - ac[1 - axis])
    leg1 = (on(axis, da, corner), on(axis, cm(corner[axis] - s1), corner))
    leg2 = (on(1 - axis, cm(corner[1 - axis] + s2), corner), on(1 - axis, db, corner))
    for (p, q), s, k in ((leg1, s1, axis), (leg2, s2, 1 - axis)):
        slip((q[k] - p[k]) * math.copysign(1, s) < MIN_LEG, "no room for the corner: move a room, or `first x|z`")
    return [leg1, leg2]


def length(leg):
    return abs(leg[1][0] - leg[0][0]) + abs(leg[1][1] - leg[0][1])


def along(leg, metres):
    (x0, z0), (x1, z1) = leg
    t = metres / length(leg)
    return cm(x0 + (x1 - x0) * t), cm(z0 + (z1 - z0) * t)


def split(leg, cuts):
    marks = [leg[0]] + [along(leg, c) for c in cuts] + [leg[1]]
    return list(zip(marks, marks[1:]))


def build_link(kind, a, b, opts):
    """The sectors of a way from a to b in order, and its lines beside them."""
    width = SECRET_WIDTH if kind == "secret" else opts.get("width", CRAWL_WIDTH if kind == "crawl" else WIDTH)
    height = opts.get("height", CRAWL_HEIGHT if kind == "crawl" else HEIGHT)
    slip(width < MIN_WIDTH or height < MIN_HEIGHT,
         f"a way is at least {num(MIN_WIDTH)} m wide and {num(MIN_HEIGHT)} m high")
    rise = b.floor - a.floor
    slip(kind not in ("slope", "stairs") and abs(rise) > STEP_UP,
         f"the floors lie {num(abs(rise))} m apart: a slope or stairs")
    slip(kind in ("slope", "stairs") and abs(rise) < 1e-6, "the floors are level: a passage")
    legs = route(a, b, width, opts.get("at"), opts.get("first"))
    longest = max(range(len(legs)), key=lambda i: length(legs[i]))
    name = f"{a.id}_{b.id}"
    parts = []  # (points, floor at the first point, slope, tag)
    run = sum(length(leg) for leg in legs)
    level = a.floor
    slip(kind == "slope" and abs(rise) / run > MAX_SLOPE + 1e-6,
         f"{num(abs(rise))} m over {run:.1f} m is steeper than 30 degrees: stairs, or move a room")
    for i, leg in enumerate(legs):
        if i:  # the corner between the legs
            p, q = legs[0][1], leg[0]
            centre = (q[0], p[1]) if legs[0][0][1] == p[1] else (p[0], q[1])
            half = width / 2
            parts.append((rect((centre[0], cm(centre[1] - half)), (centre[0], cm(centre[1] + half)), width), level,
                          (0.0, 0.0), ""))
        if kind == "slope":
            points = rect(*leg, width)
            k = 0 if leg[0][1] == leg[1][1] else 1
            grade = rise / run * math.copysign(1, leg[1][k] - leg[0][k])
            slope = (grade, 0.0) if k == 0 else (0.0, grade)
            parts.append((points, level + grade * (points[0][k] - leg[0][k]), slope, ""))
            level += rise * length(leg) / run
        elif kind == "stairs" and i == longest:
            n = math.ceil(abs(rise) / RISE - 1e-6)
            tread = min(TREAD, (length(leg) - 2 * MIN_TREAD) / max(1, n - 1))
            slip(tread < MIN_TREAD, f"no room for {n} steps on {length(leg):.1f} m: move a room")
            start = (length(leg) - tread * (n - 1)) / 2
            for s, piece in enumerate(split(leg, [start + tread * j for j in range(n)])):
                parts.append((rect(*piece, width), a.floor + rise * s / n, (0.0, 0.0), ""))
            level = b.floor
        elif kind == "door" and i == longest:
            if length(leg) < DOOR_LEG:
                parts.append((rect(*leg, width), level, (0.0, 0.0), "door"))
            else:
                mid = length(leg) / 2
                pieces = split(leg, [mid - DOOR_DEPTH / 2, mid + DOOR_DEPTH / 2])
                for piece, tag in zip(pieces, ("", "door", "")):
                    parts.append((rect(*piece, width), level, (0.0, 0.0), tag))
        elif kind == "secret" and i == 0:
            slip(length(leg) < SECRET_DEPTH + MIN_LEG, f"a secret way leaves at least {SECRET_DEPTH + MIN_LEG} m straight")
            for piece, tag in zip(split(leg, [SECRET_DEPTH]), ("secret", "")):
                parts.append((rect(*piece, width), level, (0.0, 0.0), tag))
        else:
            parts.append((rect(*leg, width), level, (0.0, 0.0), ""))
    sectors, lines, count = [], [], 0
    for points, floor, slope, tag in parts:
        if tag:
            sid = f"{name}_door"
        else:
            count += 1
            sid = f"{name}_{count}" if len(parts) - bool(kind in ("door", "secret")) > 1 else name
        high = SECRET_HEIGHT if tag == "secret" else height
        sectors.append(Sector(sid, points, floor, floor + high, slope, a.sector.extra))
    chain = [a.sector] + sectors + [b.sector]
    for i, part in enumerate(parts):
        s = sectors[i]
        ends = f"ceil {num(s.floor)} {num(s.ceil)}"
        if part[3] == "door":
            key = f" key {opts['key']}" if "key" in opts else ""
            lines.append(f"mover {s.id} {ends} speed 2 trigger use{key}")
            # Its faces are the neighbours' walls: numbered at the end, when every opening is cut.
            lines += [(chain[i], s), (chain[i + 2], s)]
        elif part[3] == "secret":
            lines.append(f"mover {s.id} {ends} speed 0.9 trigger use secret {int(opts.get('difficulty', SECRET_DIFFICULTY))}")
    return sectors, lines


# ---------------------------------------------------------------- the checks


def inside(points, xs, zs):
    hit = np.zeros(xs.shape, bool)
    for (ax, az), (bx, bz) in zip(points, points[1:] + points[:1]):
        if az != bz:
            hit ^= ((az > zs) != (bz > zs)) & (xs < (bx - ax) * (zs - az) / (bz - az) + ax)
    return hit


def clash(s, t):
    """Where two sectors' volumes overlap; None when they do not. Sampled: bin/mapcheck has the last word."""
    box = [f(g(p[k] for p in u.points) for u in (s, t)) for k in (0, 1) for f, g in ((max, min), (min, max))]
    if box[1] - box[0] < SAMPLE or box[3] - box[2] < SAMPLE:
        return None
    xs, zs = np.meshgrid(np.arange(box[0] + SAMPLE / 2, box[1], SAMPLE), np.arange(box[2] + SAMPLE / 2, box[3], SAMPLE))
    both = inside(s.points, xs, zs) & inside(t.points, xs, zs)

    def heights(u):
        rise = u.slope[0] * (xs - u.points[0][0]) + u.slope[1] * (zs - u.points[0][1])
        return u.floor + rise, u.ceil + rise

    (f0, c0), (f1, c1) = heights(s), heights(t)
    both &= np.minimum(c0, c1) - np.maximum(f0, f1) > 0.01
    if not both.any():
        return None
    i = np.unravel_index(np.argmax(both), both.shape)
    return float(xs[i]), float(zs[i])


# ---------------------------------------------------------------- the plan's text


def options(words, known):
    out = {}
    if len(words) % 2:
        raise PlanError(f"'{words[-1]}' has no value")
    for key, value in zip(words[::2], words[1::2]):
        slip(key not in known, f"unknown word '{key}' (one of {', '.join(known)})")
        try:
            out[key] = known[key](value)
        except ValueError:
            raise PlanError(f"{key} '{value}' is not right") from None
    return out


def pair(split_at):
    def read(text):
        a, b = text.split(split_at)
        return float(a), float(b)
    return read


def one_of(names):
    def read(text):
        if text not in names:
            raise ValueError(text)
        return text
    return read


def read_room(words, seed):
    slip(len(words) < 3, "room ID X,Z size WxD floor H ceil H [shape ...] [tex FLOOR CEIL WALL]")
    rest, extra = words[3:], ""
    if "tex" in rest:
        i = rest.index("tex")
        tex = rest[i + 1:i + 4]
        slip(len(tex) < 3, "tex FLOOR CEIL WALL")
        extra = f" floor-tex {tex[0]} ceil-tex {tex[1]} wall-tex {tex[2]}"
        del rest[i:i + 4]
    x, z = options(["at", words[2]], {"at": pair(",")})["at"]
    o = options(rest, {"size": pair("x"), "floor": float, "ceil": float, "shape": one_of(SHAPES)})
    for need in ("size", "floor", "ceil"):
        slip(need not in o, f"no {need}")
    slip(o["ceil"] - o["floor"] < MIN_HEIGHT, f"a room is at least {num(MIN_HEIGHT)} m high")
    slip(min(o["size"]) < 2, "a room is at least 2 m wide")
    return Room(words[1], x, z, *o["size"], o["floor"], o["ceil"], o.get("shape", "hall"), extra, seed)


LINK_OPTIONS = {"width": float, "height": float, "at": float, "first": one_of(("x", "z"))}
KIND_OPTIONS = {"door": {"key": str}, "secret": {"difficulty": int}}


def read_entrance(words, rooms):
    slip(len(words) < 4 or words[2] not in rooms or words[3] not in SIDES,
         "entrance ID ROOM north|south|east|west [map REGION], its room above it")
    region = options(words[4:], {"map": str}).get("map")
    room, side = rooms[words[2]], words[3]
    dx, dz = SIDES[side]
    across = cm(room.x if dz else room.z)
    if not region:
        depth, _ = room.crossing(side, across)
        depth *= dz or dx
        sector, lines = None, []
        room.sides.add(side)
    else:
        depth = room.open(side, across, WIDTH)
        back = cm(depth + (dz or dx))
        ends = ((across, depth), (across, back)) if dz else ((depth, across), (back, across))
        sector = Sector(f"{room.id}_{words[1]}", rect(*ends, WIDTH), room.floor, room.floor + HEIGHT,
                        extra=room.sector.extra)
        edge = list(SIDES).index(side)  # rect's edges: north, east, south, west
        lines = [f"wall {sector.id} {edge} tex door_wood", f"exit {sector.id} {edge} map {region}"]
    stand = depth - 1.5 * (dz or dx)
    x, z = (across, stand) if dz else (stand, across)
    return sector, lines, f"entrance {words[1]} {num(cm(x))} {num(room.floor)} {num(cm(z))} yaw {ARRIVE_YAW[side]}"


def generate(name, text, seed=0):
    """The indoor.map's text of a plan; PlanError with the plan's line on anything that cannot be built."""
    header, entrances, blocks, rooms, made = {"textures": TEXTURES}, [], [], {}, {}
    for number, raw in enumerate(text.splitlines(), 1):
        words = raw.split("#")[0].split()
        if not words:
            continue
        plan_line, key = " ".join(words), words[0]
        try:
            if key == "textures" or key in HEADER:
                slip(len(words) < 2, f"{key} what?")
                header[key] = " ".join(words[1:])
                continue
            if key == "room":
                slip(len(words) > 1 and words[1] in rooms, f"room {words[-1] if len(words) < 2 else words[1]} again")
                room = read_room(words, seed)
                rooms[room.id] = room
                sectors, lines = [room.sector], []
            elif key in KINDS:
                slip(len(words) < 3 or not {words[1], words[2]} <= rooms.keys() or words[1] == words[2],
                     f"{key} A B: two rooms named above it")
                opts = options(words[3:], LINK_OPTIONS | KIND_OPTIONS.get(key, {}))
                sectors, lines = build_link(key, rooms[words[1]], rooms[words[2]], opts)
            elif key == "entrance":
                sector, lines, entrance = read_entrance(words, rooms)
                entrances.append(entrance)
                sectors = [sector] if sector else []
            else:
                raise PlanError(f"unknown word '{key}'")
            for s in sectors:
                slip(s.id in made, f"sector {s.id} again: one way between two rooms (or name them the other way round)")
                made[s.id] = (s, number)
            blocks.append((plan_line, sectors, lines))
        except PlanError as e:
            raise PlanError(f"line {number}: {plan_line}: {e}") from None
    slip(not entrances, "no entrance")
    every = list(made.values())
    for i, (s, _) in enumerate(every):
        for t, number in every[i + 1:]:
            if at := clash(s, t):
                raise PlanError(f"line {number}: {t.id} runs through {s.id} (line {made[s.id][1]}) at "
                                f"{at[0]:.1f},{at[1]:.1f}: move a room, or use `at` or `first`")
    return write(name, header, entrances, blocks, rooms)


def write(name, header, entrances, blocks, rooms):
    out = [f"# {name}: drafted once by tools/map/dungeon_gen.py (plan dungeon-draft) from the plan in the comments below; this file",
           "# is the source now. Metres, x east, z south; polygons clockwise seen from above with north up. The top-down map:",
           f"# python3 tools/map/render.py content/maps/dungeons/{name}",
           f"indoor {name}"]
    out += [f"{key} {header[key]}" for key in ("title", "faction", "music", "ambience", "wake") if key in header]
    out += [f"textures {header['textures']}", f"ambient {header.get('ambient', '0.3')}"]
    out += [f"water {header['water']}"] if "water" in header else []
    out += entrances
    for plan_line, sectors, lines in blocks:
        out += ["", f"# {plan_line}"] + [s.line() for s in sectors]
        for line in lines:
            if isinstance(line, tuple):
                line = f"wall {line[0].id} {line[0].edge_to(line[1])} tex door_wood"
            out.append(line)
        if plan_line.startswith("room "):
            out += furnish(rooms[sectors[0].id])
    return "\n".join(out) + "\n"


def furnish(room):
    """A room's light, and places for what is the author's, as comments."""
    y = num(room.floor)
    lamp = num(cm(room.floor + (room.ceil - room.floor) * 0.7))
    radius = num(cm(max(6, max(room.w, room.d) * 0.75)))
    out = [f"light {num(cm(room.x))} {lamp} {num(cm(room.z))} radius {radius} colour 0.8 0.55 0.32",
           f"# monster ID {num(cm(room.x))} {y} {num(cm(room.z))} count N radius {num(cm(min(room.w, room.d) / 4))}"]
    free = [s for s in SIDES if s not in room.sides]
    for what, side in zip(("decor torch", f"chest {room.id}"), free):
        dx, dz = SIDES[side]
        depth, _ = room.crossing(side, room.x if dz else room.z)
        depth = cm((depth - (0.8 if what.startswith("chest") else 0)) * (dz or dx))
        x, z = (cm(room.x), depth) if dz else (depth, cm(room.z))
        out.append(f"# {what} {num(x)} {y} {num(z)}{' level N' if what.startswith('chest') else ''} yaw {FRONT_YAW[side]}")
    return out


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    p.add_argument("name", help="the dungeon's name (its `indoor` line)")
    p.add_argument("plan", help="the text file of its rooms and links")
    p.add_argument("--out", help="its directory (default content/maps/dungeons/NAME)")
    p.add_argument("--seed", type=int, default=0, help="the caves' walls")
    a = p.parse_args(argv)
    out = os.path.join(a.out or os.path.join(REPO, "content", "maps", "dungeons", a.name), "indoor.map")
    if os.path.exists(out):
        p.error(f"{out} is there already: a dungeon is drafted once; edit the file")
    with open(a.plan) as f:
        text = f.read()
    try:
        made = generate(a.name, text, a.seed)
    except PlanError as e:
        p.error(str(e))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w") as f:
        f.write(made)
    print(f"{out}: {made.count(chr(10) + 'sector ')} sectors; now bin/mapcheck -v and tools/map/render.py on it")
    return 0


if __name__ == "__main__":
    sys.exit(main())
