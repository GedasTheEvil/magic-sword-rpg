"""The coats of the animals made from the ready-made set (plan animal-models, animal_set.py): each animal's colours as
a function of the place on its body, and the painter that lays them down hair by hair.

Two halves, numpy alone but for the painter (Pillow, so the system's python3, not Blender's):
  colours(name, S)   the coat's colour at sample points (animal_set.py picks the fur cards' tiles by it)
  python3 -I animal_coat.py MESH.npz OUT.png    paints: every triangle's ground colour, then some hundred thousand
                     hairs, each a short stroke along the fur's flow, laid from the rump forward so the front ones
                     overlap; the skin parts (nose, eyes, hooves, horn, mouth) without hairs; the cards' tiles on top.

Samples S: dict of arrays: pos (metres, +Y forward, the floor at z 0), nor, flow, ao, and a weight 0..1 for each part
(PARTS). Colours are sRGB 0..1, as the PNG holds them.
"""

import sys

import numpy as np

# The parts a vertex belongs to: the set's own materials (animal_set.py `mats` names them) and regions by bone.
PARTS = ("light", "dark", "nose", "hoof", "horn", "eye", "mouth", "tooth", "head", "ear", "earin", "leg", "tail", "neck", "leather", "wood", "metal")
HARNESS = ("leather", "wood", "metal")  # plan town-horses
SKIN = ("nose", "hoof", "horn", "eye", "mouth", "tooth", *HARNESS)
BODY_V = 0.8  # the body's UVs take the texture up to here, the cards' tiles the band above
TILES = 6


def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    t = np.asarray(t, dtype=float)[:, None]
    return np.asarray(a, dtype=float) * (1 - t) + np.asarray(b, dtype=float) * t


def noise(p, scale, seed=0):
    """Smooth value noise at points p (metres), about 0..1, features of `scale` metres."""
    q = np.asarray(p) / scale + 100.0
    i = np.floor(q).astype(np.int64)
    f = q - i
    f = f * f * (3 - 2 * f)
    out = np.zeros(len(q))
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                h = (i[:, 0] + dx) * 73856093 ^ (i[:, 1] + dy) * 19349663 ^ (i[:, 2] + dz) * 83492791 ^ (seed * 2654435761)
                h = (h ^ (h >> 13)) * 1274126177 & 0xFFFFFFFF
                w = (f[:, 0] if dx else 1 - f[:, 0]) * (f[:, 1] if dy else 1 - f[:, 1]) * (f[:, 2] if dz else 1 - f[:, 2])
                out += w * ((h ^ (h >> 16)) & 0xFFFF) / 65535.0
    return out


def rgb(*c):
    return np.array(c, dtype=float) / 255.0


# ---------------------------------------------------------------- the coats


def base(S, c):
    return np.repeat(np.asarray(c)[None, :], len(S["pos"]), 0)


def up(S):
    return S["nor"][:, 2]


def coat_wolf(S):
    """The grey wolf of the north: a grizzled dark saddle, tawny grey flanks, pale ochre legs, belly and cheeks, a
    reddish bridge of the nose and ear backs, a dark tail tip."""
    p, n = S["pos"], noise(S["pos"], 0.09, 1)
    c = base(S, rgb(142, 131, 115))
    c = mix(c, rgb(78, 72, 66), step(0.15, 0.85, up(S) + 0.5 * (n - 0.5)) * (1 - S["head"]) * (1 - S["leg"]))
    c = mix(c, rgb(204, 192, 168), np.clip(S["light"] * 0.95 + step(0.2, 0.9, -up(S)) * 0.6, 0, 1))
    c = mix(c, rgb(176, 158, 130), S["leg"] * 0.75)
    c = mix(c, rgb(100, 91, 80), S["head"] * step(0.1, 0.7, up(S)) * (1 - S["light"]) * 0.8)
    c = mix(c, rgb(116, 94, 74), S["ear"] * 0.7)
    c = mix(c, rgb(176, 160, 138), S["earin"] * 0.8)
    return mix(c, rgb(48, 44, 41), S["tail"] * step(-0.92, -1.06, p[:, 1]))


def coat_cow(S):
    """The old red cow of the Baltic farms: chestnut red, darker head, neck and lower legs, a pale belly and udder, a
    small white star."""
    p, n = S["pos"], noise(S["pos"], 0.3, 2)
    c = base(S, rgb(122, 70, 46))
    c = mix(c, rgb(101, 54, 36), step(0.35, 0.75, n))
    c = mix(c, rgb(146, 92, 62), step(0.3, 1.0, up(S)) * 0.45)
    c = mix(c, rgb(80, 42, 29), np.clip(S["head"] * 0.55 + S["neck"] * 0.35 + S["leg"] * step(0.75, 0.3, p[:, 2]) * 0.8, 0, 1))
    c = mix(c, rgb(202, 172, 142), step(0.55, 0.95, -up(S) + 0.5 * (n - 0.5)) * (1 - S["head"]) * (1 - S["leg"]) * step(0.65, 0.2, p[:, 1]) * 0.8)
    star = S["head"] * step(0.055, 0.03, np.abs(p[:, 0]) + 0.02 * noise(p, 0.03, 5)) * step(0.35, 0.6, S["nor"][:, 1]) * S["star"]
    c = mix(c, rgb(222, 212, 196), star)
    c = mix(c, rgb(166, 118, 92), S["earin"] * 0.7)
    return mix(c, rgb(62, 32, 22), S["tail"] * step(0.75, 0.5, p[:, 2]))


def coat_bull(S):
    """The old red cattle's bull: dark chestnut, near black on head, neck, shoulders and lower legs, no white star."""
    p, n = S["pos"], noise(S["pos"], 0.3, 2)
    c = base(S, rgb(92, 50, 34))
    c = mix(c, rgb(72, 38, 28), step(0.35, 0.75, n))
    c = mix(c, rgb(106, 62, 42), step(0.3, 1.0, up(S)) * step(0.15, -0.3, p[:, 1]) * 0.5)
    front = step(0.1, 0.62, p[:, 1] + 0.16 * (n - 0.5))
    c = mix(c, rgb(58, 39, 32), np.clip(np.maximum(S["head"], S["neck"]) * 0.9 + front * 0.8 + S["leg"] * step(0.8, 0.45, p[:, 2]) * 0.9, 0, 0.92))
    c = mix(c, rgb(124, 96, 78), S["snout"] * (1 - S["nose"]) * step(0.86, 0.98, S["snout"]) * 0.5)  # the pale ring of the muzzle
    c = mix(c, rgb(74, 50, 40), S["earin"] * 0.7)
    return mix(c, rgb(30, 21, 18), S["tail"] * step(0.85, 0.55, p[:, 2]))


def red_deer(S, body, back, belly, legs, face, neck):
    """A red deer: paler below, a cream rump patch round the tail with a dark edge above it, darker down the back."""
    p, n = S["pos"], noise(S["pos"], 0.1, 21)
    c = base(S, body)
    c = mix(c, back, step(0.25, 0.95, up(S) + 0.5 * (n - 0.5)) * (1 - S["leg"]) * (1 - S["head"] * 0.5) * 0.8)
    c = mix(c, belly, step(0.35, 0.95, -up(S)) * (1 - S["leg"]) * 0.85)
    c = mix(c, neck, S["neck"] * (1 - S["head"]))
    c = mix(c, legs, S["leg"] * step(0.62, 0.42, p[:, 2]) * 0.8)
    c = mix(c, belly, S["leg"] * step(0.35, 0.75, -S["nor"][:, 0] * np.sign(p[:, 0])) * 0.55)  # the legs' insides
    rump = step(0.35, 0.75, -S["nor"][:, 1] + 0.25 * (n - 0.5)) * (1 - S["leg"] * step(0.75, 0.6, p[:, 2])) * step(0.7, 0.82, p[:, 2]) * step(-0.2, -0.36, p[:, 1])
    c = mix(c, rgb(206, 184, 146), np.clip(rump, 0, 1) * 0.9)
    c = mix(c, body, S["tail"] * step(-0.2, 0.4, up(S)) * 0.8)
    c = mix(c, face, S["head"] * (1 - S["ear"]) * 0.75)
    c = mix(c, belly, S["cheek"] * 0.75)
    c = mix(c, rgb(66, 50, 42), S["snout"] * step(0.2, 0.7, up(S)) * 0.7)
    c = mix(c, belly, S["snout"] * step(0.1, -0.4, up(S)) * 0.6)
    c = mix(c, body * 0.8, S["ear"] * 0.6)
    return mix(c, rgb(196, 176, 150), S["earin"] * 0.85)


def coat_deer(S):
    """A hind in her red-brown coat, the head and neck a little greyer."""
    return red_deer(S, rgb(138, 88, 55), rgb(108, 68, 45), rgb(190, 160, 122), rgb(112, 80, 58), rgb(128, 98, 74), rgb(132, 92, 62))


def coat_stag(S):
    """The stag, darker: a dark brown shaggy neck and belly, greyer face."""
    c = red_deer(S, rgb(112, 72, 47), rgb(86, 56, 40), rgb(122, 92, 68), rgb(80, 58, 45), rgb(96, 74, 58), rgb(70, 48, 37))
    return c


def coat_fox(S):
    """The red fox: rust red, darker down the back, white throat, cheeks and brush tip, black stockings and ear backs."""
    p, n = S["pos"], noise(S["pos"], 0.05, 22)
    c = base(S, rgb(158, 86, 45))
    c = mix(c, rgb(122, 64, 36), step(0.2, 0.9, up(S) + 0.6 * (n - 0.5)) * (1 - S["head"]) * 0.7)
    white = rgb(220, 210, 194)
    c = mix(c, white, np.clip(S["light"] * (1 - S["tail"]) * 1.1, 0, 1) * 0.95)
    c = mix(c, rgb(190, 164, 140), step(0.4, 0.9, -up(S)) * (1 - S["leg"]) * (1 - S["tail"]) * (1 - S["head"]) * 0.8)
    c = mix(c, rgb(44, 35, 32), np.clip(S["leg"] * step(0.21, 0.13, p[:, 2] + 0.03 * (n - 0.5)), 0, 1) * 0.95)
    c = mix(c, rgb(46, 36, 33), S["ear"] * (1 - S["earin"]) * step(0.1, 0.6, S["eartip"]) * 0.9)
    c = mix(c, rgb(206, 190, 170), S["earin"] * 0.8)
    c = mix(c, rgb(112, 60, 38), S["tail"] * step(0.45, 0.8, noise(p, 0.03, 23)) * 0.4)
    return mix(c, white, S["tail"] * step(-0.42, -0.46, p[:, 1] + 0.02 * (n - 0.5)))


def coat_laika(S):
    """A northern hunting spitz (laika), wolf-grey: no mask, the grey of the back runs into a cream chest and legs."""
    n = noise(S["pos"], 0.06, 3)
    c = base(S, rgb(126, 120, 112))
    c = mix(c, rgb(74, 71, 68), step(0.1, 0.8, up(S) + 0.6 * (n - 0.5)) * (1 - S["head"] * 0.5) * (1 - S["leg"]))
    c = mix(c, rgb(198, 188, 170), np.clip(step(0.05, 0.8, -up(S) + 0.3 * (n - 0.5)) + S["leg"] * step(0.32, 0.16, S["pos"][:, 2]), 0, 1) * 0.85)
    c = mix(c, rgb(204, 195, 178), step(0.25, 0.8, S["nor"][:, 1]) * (1 - S["head"]) * 0.85)
    c = mix(c, rgb(196, 186, 169), S["cheek"] * 0.8)
    c = mix(c, rgb(92, 86, 80), S["ear"] * 0.6)
    c = mix(c, rgb(176, 160, 146), S["earin"] * 0.8)
    return mix(c, rgb(186, 176, 160), S["tail"] * step(0.2, -0.6, up(S)) * 0.6)


def coat_spitz(S):
    """The village spitz: red-brown, a little darker down the back, paler (never white) under the tail and on the chest."""
    n = noise(S["pos"], 0.05, 4)
    c = base(S, rgb(136, 90, 58))
    c = mix(c, rgb(98, 62, 42), step(0.2, 0.9, up(S) + 0.6 * (n - 0.5)) * (1 - S["leg"]) * 0.8)
    c = mix(c, rgb(186, 146, 106), np.clip(step(0.1, 0.9, -up(S)) * 0.8 + S["cheek"] * 0.35, 0, 1))
    c = mix(c, rgb(104, 66, 44), S["ear"] * 0.7)
    c = mix(c, rgb(186, 140, 108), S["earin"] * 0.7)
    c = mix(c, rgb(84, 52, 36), S["head"] * S["snout"] * 0.45)
    return mix(c, rgb(184, 142, 100), S["tail"] * step(0.2, -0.6, up(S)) * 0.6)


def coat_donkey(S):
    """A mouse-grey donkey: the shoulder cross and the eel stripe, a dark mane, pale muzzle, eye rings and belly."""
    p, n = S["pos"], noise(S["pos"], 0.12, 6)
    c = base(S, rgb(132, 122, 112))
    c = mix(c, rgb(112, 101, 91), step(0.3, 0.75, n) * 0.7)
    c = mix(c, rgb(204, 194, 178), np.clip(S["light"] * 0.9 + step(0.45, 0.95, -up(S)) * (1 - S["leg"]) * 0.8, 0, 1))
    c = mix(c, rgb(204, 194, 178), S["snout"] * 0.85)
    body = (1 - S["head"]) * (1 - S["leg"])
    stripe = step(0.022, 0.012, np.abs(p[:, 0])) * step(0.4, 0.8, up(S))
    cross = step(0.028, 0.014, np.abs(p[:, 1] - S["cross"])) * step(0.72, 0.86, p[:, 2])
    c = mix(c, rgb(58, 49, 43), np.clip(stripe + cross, 0, 1) * body * 0.85)
    c = mix(c, rgb(186, 172, 154), S["earin"] * 0.7)
    c = mix(c, rgb(60, 52, 46), S["ear"] * S["eartip"] * 0.8)
    return mix(c, rgb(54, 46, 41), S["dark"])


def horse(S, body, back, belly, legs, points, mane, streak, muzzle, bars=0.0, stripe=0.0):
    """A horse: the body's colour, darker along the back, paler below, the legs to `points` from the knee down, the
    mane and tail `mane` with lighter strands `streak`; bars: dun's stripes over the upper legs, stripe: its eel stripe."""
    p, n = S["pos"], noise(S["pos"], 0.16, 7)
    c = base(S, body)
    c = mix(c, back, step(0.2, 0.95, up(S) + 0.5 * (n - 0.5)) * (1 - S["leg"]) * 0.75)
    c = mix(c, back, step(0.4, 0.75, n) * 0.35)
    c = mix(c, belly, np.clip(step(0.3, 0.95, -up(S)) * (1 - S["leg"]) * 0.8 + S["cheek"] * 0.35, 0, 1))
    c = mix(c, legs, S["leg"] * step(0.75, 0.5, p[:, 2]) * 0.6)
    bar = step(0.25, 0.75, np.sin(p[:, 2] * 105 + 5 * noise(p, 0.09, 14))) * step(0.36, 0.42, p[:, 2]) * step(0.68, 0.56, p[:, 2])
    c = mix(c, points, S["leg"] * bar * bars)
    c = mix(c, points, S["leg"] * step(0.47, 0.33, p[:, 2] + 0.07 * (n - 0.5)))
    c = mix(c, points, step(0.034, 0.016, np.abs(p[:, 0])) * step(0.4, 0.8, up(S)) * (1 - S["head"]) * stripe)
    c = mix(c, muzzle, S["snout"] * 0.8)
    c = mix(c, points, S["ear"] * S["eartip"] * 0.7)
    c = mix(c, belly, S["earin"] * 0.6)
    lock = mix(base(S, mane), streak, step(0.55, 0.8, noise(p * (1, 1, 0.15), 0.022, 15)))
    return c * (1 - S["dark"][:, None]) + lock * S["dark"][:, None]


def coat_horse(S):
    """The forest horse's dun: a yellowish grey, the eel stripe, barred black legs, a dark mane with pale outer hair."""
    return horse(S, rgb(158, 131, 98), rgb(134, 108, 79), rgb(190, 168, 136), rgb(118, 96, 73), rgb(50, 42, 37), rgb(50, 42, 36), rgb(86, 71, 56), rgb(74, 63, 56), 0.55, 0.9)


def coat_horse_bay(S):
    """A bay: red-brown, black legs, mane and tail, a mealy muzzle."""
    return horse(S, rgb(101, 65, 44), rgb(76, 47, 33), rgb(132, 95, 68), rgb(80, 51, 36), rgb(36, 29, 27), rgb(35, 29, 27), rgb(56, 41, 33), rgb(66, 46, 38))


def coat_horse_dark(S):
    """The Order's: a dark brown, near black, a small star on the forehead."""
    c = horse(S, rgb(62, 47, 39), rgb(44, 34, 30), rgb(84, 62, 48), rgb(48, 37, 32), rgb(29, 25, 24), rgb(28, 24, 23), rgb(44, 35, 31), rgb(76, 58, 47))
    star = S["head"] * step(0.032, 0.016, np.abs(S["pos"][:, 0]) + 0.018 * noise(S["pos"], 0.02, 5)) * step(0.3, 0.6, S["nor"][:, 1]) * S["star"]
    return mix(c, rgb(206, 198, 186), star * (1 - S["dark"]))


# hair: length on the body, head and legs (metres), thickness of the paint strokes (texels), how much single hairs and
# clumps differ in light, the share of black-tipped guard hairs; iris: the eye's colour; skin: nose, hoof, horn.
# horn: its colour at the root and at the tip, when not the cattle's. mane: the length of the strokes on the mane and tail (the part `dark`), when longer than the body's.
COATS = {
    "wolf": dict(coat=coat_wolf, hair=(0.055, 0.016, 0.018), vary=0.2, clump=0.16, guard=0.22, iris=rgb(178, 128, 48), pupil=0.4, nose=rgb(30, 27, 27), hoof=rgb(52, 47, 42)),
    "cow": dict(coat=coat_cow, hair=(0.028, 0.018, 0.018), vary=0.13, clump=0.1, guard=0.0, iris=rgb(42, 26, 18), pupil=0.6, nose=rgb(132, 96, 86), hoof=rgb(58, 48, 40)),
    "bull": dict(coat=coat_bull, hair=(0.03, 0.022, 0.018), vary=0.14, clump=0.12, guard=0.0, iris=rgb(36, 22, 16), pupil=0.6, nose=rgb(46, 38, 36), hoof=rgb(44, 37, 32)),
    "deer": dict(coat=coat_deer, hair=(0.026, 0.013, 0.014), vary=0.14, clump=0.11, guard=0.03, iris=rgb(40, 26, 18), pupil=0.65, nose=rgb(34, 29, 28), hoof=rgb(40, 34, 31)),
    "stag": dict(coat=coat_stag, hair=(0.034, 0.014, 0.015), vary=0.16, clump=0.14, guard=0.05, iris=rgb(40, 26, 18), pupil=0.65, nose=rgb(32, 28, 27), hoof=rgb(38, 33, 30),
                 horn=(rgb(96, 72, 52), rgb(202, 186, 156))),
    "fox": dict(coat=coat_fox, hair=(0.034, 0.009, 0.01), vary=0.16, clump=0.13, guard=0.08, iris=rgb(168, 112, 40), pupil=0.4, nose=rgb(28, 25, 25), hoof=rgb(40, 34, 32)),
    "dog_laika": dict(coat=coat_laika, hair=(0.045, 0.012, 0.014), vary=0.2, clump=0.14, guard=0.15, iris=rgb(84, 52, 26), pupil=0.55, nose=rgb(28, 25, 25), hoof=rgb(48, 44, 40)),
    "dog_spitz": dict(coat=coat_spitz, hair=(0.045, 0.01, 0.012), vary=0.17, clump=0.13, guard=0.06, iris=rgb(62, 36, 20), pupil=0.55, nose=rgb(34, 27, 25), hoof=rgb(50, 40, 34)),
    "donkey": dict(coat=coat_donkey, hair=(0.032, 0.016, 0.018), vary=0.13, clump=0.12, guard=0.0, iris=rgb(40, 28, 20), pupil=0.6, nose=rgb(70, 62, 58), hoof=rgb(56, 50, 45)),
}
HORSE = dict(hair=(0.026, 0.014, 0.016), mane=0.13, vary=0.12, clump=0.1, guard=0.0, iris=rgb(38, 25, 18), pupil=0.6, nose=rgb(58, 48, 44), hoof=rgb(60, 53, 46))
COATS["horse"] = dict(HORSE, coat=coat_horse, vary=0.14)
COATS["horse_bay"] = dict(HORSE, coat=coat_horse_bay)
COATS["horse_dark"] = dict(HORSE, coat=coat_horse_dark, nose=rgb(44, 37, 35), hoof=rgb(46, 41, 38))


def colours(name, S):
    c = COATS[name]
    out = c["coat"](S)
    out = mix(out, rgb(196, 146, 128), S["udder"]) if "udder" in S else out
    n = noise(S["pos"], 0.02, 9)
    for part, col in (("nose", c["nose"]), ("hoof", c["hoof"] * (0.85 + 0.3 * n[:, None]))):
        out = out * (1 - S[part][:, None]) + col * S[part][:, None]
    horn = mix(*c.get("horn", (rgb(168, 154, 126), rgb(54, 47, 41))), S["horntip"]) * (0.88 + 0.24 * noise(S["pos"], 0.012, 8)[:, None]) if "horntip" in S else rgb(180, 168, 140)
    out = out * (1 - S["horn"][:, None]) + horn * S["horn"][:, None]
    worn = noise(S["pos"], 0.05, 16)[:, None]
    for part, col in (("leather", rgb(74, 46, 29)), ("wood", rgb(122, 92, 60)), ("metal", rgb(92, 88, 84))):
        out = out * (1 - S[part][:, None]) + col * (0.68 + 0.4 * worn + 0.24 * n[:, None]) * S[part][:, None]
    if "lip" in S:
        out = mix(out, rgb(44, 37, 36), step(0.35, 0.9, S["lip"]))
    out = mix(out, rgb(112, 48, 46), S["mouth"])
    return mix(out, rgb(224, 214, 188), S["tooth"])


# ---------------------------------------------------------------- the painter


def paint(npz, out_path):
    from PIL import Image, ImageDraw

    d = np.load(npz)
    name, size = str(d["name"]), int(d["size"])
    co, R = COATS[name], np.random.default_rng(7)
    ss = size * 2  # painted twice as large, then halved
    tri, uv = d["tri"], d["uv"].astype(float)  # tri: vertex per corner, uv: per corner
    att = {k[2:]: d[k].astype(float) for k in d.files if k.startswith("a_")}
    pos = att["pos"]
    px = np.stack([uv[..., 0] * ss, (1 - uv[..., 1]) * ss], -1)  # pixel coordinates, y down

    def at(t, w):
        """The attributes at barycentric w of triangles t."""
        s = {}
        for k, a in att.items():
            v = a[tri[t]]
            s[k] = (v * w[..., None]).sum(1) if v.ndim == 3 else (v * w).sum(1)
        for k in ("nor", "flow"):
            s[k] = s[k] / (np.linalg.norm(s[k], axis=1, keepdims=True) + 1e-9)
        return s

    # The ground: which triangle each texel lies in, and where.
    owner = np.full((ss, ss), -1, np.int64)
    bary = np.zeros((ss, ss, 3))
    for t in range(len(tri)):
        a, b, c = px[t]
        x0, y0 = np.floor(px[t].min(0)).astype(int)
        x1, y1 = np.ceil(px[t].max(0)).astype(int) + 1
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, ss), min(y1, ss)
        det = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(det) < 1e-9 or x1 <= x0 or y1 <= y0:
            continue
        X, Y = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
        w1 = ((X - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (Y - a[1])) / det
        w2 = ((b[0] - a[0]) * (Y - a[1]) - (X - a[0]) * (b[1] - a[1])) / det
        w = np.stack([1 - w1 - w2, w1, w2], -1)
        m = w.min(-1) >= -1e-6
        owner[y0:y1, x0:x1][m] = t
        bary[y0:y1, x0:x1][m] = w[m]
    hit = owner >= 0
    S = at(owner[hit], bary[hit])
    ground = np.zeros((ss, ss, 3))
    ground[hit] = colours(name, S) * 0.8
    skin = np.zeros((ss, ss))
    skin[hit] = np.clip(sum(S[k] for k in SKIN) + (S["udder"] if "udder" in S else 0), 0, 1)
    ao = np.ones((ss, ss))
    ao[hit] = S["ao"]
    bare = ground / 0.8

    img = Image.fromarray((np.clip(ground, 0, 1) * 255).astype(np.uint8))
    draw = ImageDraw.Draw(img)
    # Hairs: roots spread evenly over the texture's texels, so every part is as dense as it is sharp.
    A, B, C = px[:, 0], px[:, 1], px[:, 2]
    area = np.abs((B[:, 0] - A[:, 0]) * (C[:, 1] - A[:, 1]) - (C[:, 0] - A[:, 0]) * (B[:, 1] - A[:, 1])) / 2
    P0, P1, P2 = (pos[tri[:, k]] for k in range(3))
    count = int(area.sum() / 9)
    t = R.choice(len(tri), count, p=area / area.sum())
    r1, r2 = np.sqrt(R.random(count)), R.random(count)
    w = np.stack([1 - r1, r1 * (1 - r2), r1 * r2], -1)
    H = at(t, w)
    furry = np.clip(sum(H[k] for k in SKIN) + (H["udder"] if "udder" in H else 0), 0, 1) < 0.5
    t, w = t[furry], w[furry]
    H = {k: v[furry] for k, v in H.items()}
    col = colours(name, H)
    # The flow turned a little by clumps and hair by hair, laid into the triangle's plane, then into the texture.
    side = np.cross(H["nor"], H["flow"])
    turn = (noise(H["pos"], 0.045, 11) - 0.5) * 1.1 + R.normal(0, 0.16, len(t))
    f = H["flow"] * np.cos(turn)[:, None] + side * np.sin(turn)[:, None]
    e1, e2 = (P1 - P0)[t], (P2 - P0)[t]
    g11, g12, g22 = (e1 * e1).sum(1), (e1 * e2).sum(1), (e2 * e2).sum(1)
    b1, b2 = (f * e1).sum(1), (f * e2).sum(1)
    det = g11 * g22 - g12 * g12 + 1e-18
    s1, s2 = (g22 * b1 - g12 * b2) / det, (g11 * b2 - g12 * b1) / det
    dirpx = (px[t, 1] - px[t, 0]) * s1[:, None] + (px[t, 2] - px[t, 0]) * s2[:, None]  # texels a metre along the hair
    body, head, leg = co["hair"]
    ln = body + (head - body) * np.clip(H["head"] + H["ear"], 0, 1)
    ln = ln + (leg - ln) * np.clip(H["leg"], 0, 1)
    if "mane" in co:
        ln = ln + (co["mane"] - ln) * step(0.4, 0.8, H["dark"])
    ln = ln * (0.6 + 0.8 * R.random(len(t)))
    root = (px[t] * w[..., None]).sum(1)
    tip = root + dirpx * ln[:, None]
    far = np.linalg.norm(tip - root, axis=1)
    tip = root + (tip - root) * np.minimum(1, (70 if "mane" not in co else 110) / np.maximum(far, 1e-6))[:, None]
    light = 1 + co["vary"] * R.normal(0, 1, len(t)) + co["clump"] * 2 * (noise(H["pos"], 0.03, 12) - 0.5) + co["clump"] * (noise(H["pos"], 0.14, 13) - 0.5)
    light = np.clip(light, 0.45, 1.5)
    guard = (R.random(len(t)) < co["guard"] * (1 - 0.8 * np.clip(H["leg"] + H["head"], 0, 1)) * step(-0.5, 0.4, H["nor"][:, 2]))
    order = np.argsort(H["pos"][:, 1] - H["pos"][:, 2] * 0.6 + R.normal(0, 0.012, len(t)))  # the rump and the feet first
    mid = root + (tip - root) * 0.45
    rootc = np.clip(col * (light * 0.84)[:, None], 0, 1)
    tipc = np.clip(col * (light * 1.1)[:, None], 0, 1)
    tipc[guard] *= 0.42
    rootc, tipc = (rootc * 255).astype(int), (tipc * 255).astype(int)
    for i in order:
        a, m, b = root[i], mid[i], tip[i]
        draw.line((a[0], a[1], m[0], m[1]), fill=tuple(rootc[i]), width=2)
        draw.line((m[0], m[1], b[0], b[1]), fill=tuple(tipc[i]), width=2 if light[i] < 1.1 else 1)
    pic = np.asarray(img, dtype=float) / 255
    # The skin parts over it, bare; then the eyes.
    pic = pic * (1 - skin[..., None]) + bare * skin[..., None]
    if S["eye"].max() > 0.5:
        ang, lit = np.full((ss, ss), 9.0), np.full((ss, ss), 9.0)
        ang[hit], lit[hit] = S["gaze"], S["glint"]
        e = np.zeros((ss, ss))
        e[hit] = S["eye"]
        iris = co["iris"][None, None, :] * (1.15 - 0.55 * step(0.45, 0.95, ang))[..., None]
        eye = iris * step(co["pupil"] - 0.05, co["pupil"] + 0.05, ang)[..., None] + 0.03
        eye = np.where((ang > 0.95)[..., None], 0.05, eye)
        eye = eye + (0.75 * step(0.24, 0.12, lit))[..., None]
        pic = np.where((e > 0.5)[..., None], eye, pic)
    pic = pic * (0.52 + 0.48 * ao)[..., None]

    # Bleed the islands outward so filtering finds no black, halve.
    full = hit.copy()
    for _ in range(12):
        acc, n = np.zeros_like(pic), np.zeros((ss, ss))
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            m = np.roll(full, (dy, dx), (0, 1))
            acc += np.roll(pic, (dy, dx), (0, 1)) * m[..., None]
            n += m
        new = (~full) & (n > 0)
        pic[new] = acc[new] / n[new][:, None]
        full |= new
    pic[~full] = pic[hit].mean(0)
    alpha = np.ones((ss, ss))

    # The cards' tiles: a tuft each, its roots at the tile's foot, in the colour animal_set.py gave the tile.
    tiles = d["tiles"]
    if len(tiles):
        band, tw = int(round(ss * (1 - BODY_V))), ss // TILES
        for k, c in enumerate(tiles):
            x0 = k * tw
            sheet = Image.fromarray(np.tile((np.clip(c * 0.8, 0, 1) * 255).astype(np.uint8), (band, tw, 1)))
            mask = Image.new("L", (tw, band), 0)
            ds, dm = ImageDraw.Draw(sheet), ImageDraw.Draw(mask)
            for h in range(230):
                x = tw * (0.08 + 0.84 * R.random())
                centre = 1 - abs(x / tw - 0.5) * 1.5
                top = band * (0.06 + 0.9 * (1 - centre * (0.45 + 0.55 * R.random())))
                sway, xs = R.normal(0, tw * 0.05), tw / 2 + (x - tw / 2) * 0.85
                foot = band * (1 - 0.42 * R.random() ** 1.6)
                pts = [(x + (xs - x) * s + sway * s * s, foot + (min(top, foot - 0.2 * band) - foot) * s) for s in np.linspace(0, 1, 9)]
                l = np.clip(1 + co["vary"] * 1.2 * R.normal(), 0.5, 1.5)
                g = R.random() < co["guard"]
                for j in range(8):
                    s = j / 7
                    cc = np.clip(c * l * (0.8 + 0.3 * s) * (0.45 if g and s > 0.55 else 1), 0, 1)
                    wd = max(1, int(round((1 - s) * ss / 300 + 1)))
                    ds.line((*pts[j], *pts[j + 1]), fill=tuple((cc * 255).astype(int)), width=wd)
                    dm.line((*pts[j], *pts[j + 1]), fill=255, width=wd)
            m = np.asarray(mask, dtype=float) / 255
            m[:, :6] = m[:, -6:] = 0
            pic[:band, x0:x0 + tw] = np.asarray(sheet, dtype=float) / 255
            alpha[:band, x0:x0 + tw] = m
        alpha[:band, TILES * tw:] = 0

    rgba = np.concatenate([pic, alpha[..., None]], -1)
    small = rgba.reshape(size, 2, size, 2, 4).mean((1, 3))
    small = (np.clip(small, 0, 1) * 255 + 0.5).astype(np.uint8)
    Image.fromarray(small if len(tiles) else small[..., :3]).save(out_path, optimize=True)
    print("painted", out_path, len(t), "hairs")


if __name__ == "__main__":
    paint(sys.argv[1], sys.argv[2])
