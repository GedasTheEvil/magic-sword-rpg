"""Tests of the women's headdresses (plan women-headdress): python3 -I tools/headdress_test.py

Every shipped walker with a headscarf or a veil: seen from behind, from the sides and from above, while she walks and
stands, the first thing in sight is the cloth, never the skin or the hair under it. And the spearmen's sizes: a table's
size is a model's largest side, their spear, so the man beside it must come out as tall as people are."""

import math
import os
import sys
import unittest

import numpy as np
from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "tools", "blender"))
sys.path.insert(0, os.path.join(ROOT, "tools", "blender", "models"))
import glb  # noqa: E402
import media_paths  # noqa: E402
import villagers  # noqa: E402

HEAD = 0.075  # the head's middle below the crown, a share of the height
FAR = 0.6  # metres: where the looks come from
LEAK = 0.01  # the share of looks that may meet a mixed texel at a seam


def linear(hexcode):
    h = hexcode.lstrip("#")
    return (np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)]) / 255.0) ** 2.2


def tint(colour):
    return colour / np.maximum(colour.sum(axis=-1, keepdims=True), 1e-6)


def looks():
    """Directions from the head out: all round behind the ears, and over the crown (y up, -z the face's front)."""
    out = []
    for up in range(0, 90, 6):
        for a in range(0, 360, 6):
            if up >= 62 or 105 <= a <= 255:
                u, b = math.radians(up), math.radians(a)
                out.append((math.sin(b) * math.cos(u), math.sin(u), -math.cos(b) * math.cos(u)))
    return np.array(out)


def first_hits(corners, start, way):
    """Per look the nearest triangle and the point's barycentric weights (triangle -1: none)."""
    a, e1, e2 = corners[:, 0], corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]
    hits = []
    for o, d in zip(start, way):
        p = np.cross(d, e2)
        det = (e1 * p).sum(1)
        ok = np.abs(det) > 1e-12
        inv = np.where(ok, 1.0 / np.where(ok, det, 1.0), 0.0)
        t = o - a
        u = (t * p).sum(1) * inv
        q = np.cross(t, e1)
        v = (q @ d) * inv
        s = (e2 * q).sum(1) * inv
        s = np.where(ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (s > 0), s, np.inf)
        k = int(np.argmin(s))
        hits.append((k, u[k], v[k]) if np.isfinite(s[k]) else (-1, 0.0, 0.0))
    return hits


def bare_share(vid):
    """The share of the looks at the walker's head that meet no cloth, the worst of a few frames."""
    v = villagers.ROSTER[vid]
    face = v["face"]
    path = media_paths.find(os.path.join(ROOT, "media", "models", "villagers"), v["model"] + ".glb")
    model = glb.Glb(path)
    attributes = [p["attributes"] for m in model.json["meshes"] for p in m["primitives"]]
    uv = np.array([q for a in attributes for q in model.read(a["TEXCOORD_0"])])
    image = Image.open(media_paths.find(os.path.join(ROOT, "media", "textures", "villagers"), v["model"] + ".png"))
    texels = (np.asarray(image.convert("RGB")) / 255.0) ** 2.2
    faces = np.array(model.indices).reshape(-1, 3)
    cloth = [linear(face["veil" if face["headgear"] == "veil" else "scarf"]), linear(face["trim"])]
    under = [linear(face["skin"]) ** 1.3, linear(face["hair"])]
    worst = 0.0
    for clip, frame in (("base", 0), ("base", 5), ("idle", 9)):
        at = np.array(model.posed(clip, frame))
        top = at[at[:, 1].argmax()]
        height = at[:, 1].max() - at[:, 1].min()
        middle = np.array([top[0], top[1] - HEAD * height, top[2]])
        way = looks()
        bare = seen = 0
        for tri, b, c in first_hits(at[faces], middle + way * FAR, -way):
            seen += 1
            if tri < 0:
                bare += 1
                continue
            p = uv[faces[tri]]
            u, w = p[0] * (1 - b - c) + p[1] * b + p[2] * c
            texel = texels[min(int(w % 1.0 * texels.shape[0]), texels.shape[0] - 1),
                           min(int(u % 1.0 * texels.shape[1]), texels.shape[1] - 1)]

            def off(colours, texel=texel):
                return min(float(np.abs(tint(texel) - tint(q)).sum()) for q in colours)
            bare += off(under) < off(cloth)
        worst = max(worst, bare / seen)
    return worst


class HeaddressTest(unittest.TestCase):
    def test_no_hole_in_a_headdress(self):
        wearers = [k for k in villagers.WALKERS if villagers.ROSTER[k]["face"].get("headgear") in ("scarf", "veil")]
        self.assertIn("mechtild", wearers)
        for vid in wearers:
            with self.subTest(walker=vid, model=villagers.ROSTER[vid]["model"]):
                self.assertLessEqual(bare_share(vid), LEAK)


def table(name):
    with open(os.path.join(ROOT, "content", "tables", name), encoding="utf-8") as f:
        rows = [x.rstrip("\n").split("\t") for x in f if x.strip() and not x.startswith("#")]
    return [dict(zip(rows[0], r)) for r in rows[1:]]


class SpearmenTest(unittest.TestCase):
    def test_a_spearman_is_a_grown_man(self):
        spearmen = {v["model"] for v in villagers.ROSTER.values() if v.get("guard") in ("leitis", "order") and v["walker"]}
        rows = [r for name in ("npcs.tsv", "monsters.tsv") for r in table(name) if r.get("model") in spearmen]
        self.assertGreater(len(rows), 8)
        men = {}
        for m in spearmen:
            model = glb.Glb(media_paths.find(os.path.join(ROOT, "media", "models", "villagers"), m + ".glb"))
            at = model.posed("base", 0)
            spear = [model.json["nodes"][n].get("name") for n in model.joint_nodes].index("prop_axe")
            man = [p[1] for p, j, w in zip(at, model.joints, model.weights)
                   if not any(a == spear and b > 0.5 for a, b in zip(j, w))]
            side = max(max(p[k] for p in at) - min(p[k] for p in at) for k in range(3))
            men[m] = (max(man) - min(man)) / side
        for r in rows:
            with self.subTest(row=r["id"]):
                tall = float(r["size"]) * men[r["model"]]  # with the helm on
                self.assertTrue(1.85 < tall < 2.1, f"{r['id']}: {tall:.2f} m")


if __name__ == "__main__":
    unittest.main()
