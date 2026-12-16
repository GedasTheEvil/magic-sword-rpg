"""Reader of the game's skinned .glb models (plan skeletal-models; pure Python, Blender not needed).

gltf_export.py writes them: one mesh in its bind pose with 4 joints and weights a vertex, the skin, and every clip as
a named animation sampled once a frame ("base" the reference clip, "att" the _att one, ...). Game space as the
exporter's Y-up (md3.py's axes); the engine's SkinnedMesh reads them the same way.

    g = Glb("media/models/monsters/animals/rat.glb")
    g.clips                    # {"base": frames, "att": frames, ...}
    g.posed("base", 0)         # [(x, y, z), ...] a vertex, frame 0 skinned
"""

import json
import struct

COMPONENTS = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}
FORMATS = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}
IDENTITY = [1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0]


def mul(a, b):
    """a times b, 4 x 4 column-major."""
    return [sum(a[k * 4 + r] * b[c * 4 + k] for k in range(4)) for c in range(4) for r in range(4)]


def trs(t, r, s):
    x, y, z, w = r
    return [
        (1 - 2 * (y * y + z * z)) * s[0], 2 * (x * y + w * z) * s[0], 2 * (x * z - w * y) * s[0], 0.0,
        2 * (x * y - w * z) * s[1], (1 - 2 * (x * x + z * z)) * s[1], 2 * (y * z + w * x) * s[1], 0.0,
        2 * (x * z + w * y) * s[2], 2 * (y * z - w * x) * s[2], (1 - 2 * (x * x + y * y)) * s[2], 0.0,
        t[0], t[1], t[2], 1.0,
    ]


class Glb:
    def __init__(self, path):
        with open(path, "rb") as f:
            data = f.read()
        magic, _, length = struct.unpack_from("<4sII", data)
        if magic != b"glTF":
            raise ValueError(path + ": not a .glb")
        size, _ = struct.unpack_from("<I4s", data, 12)
        self.json = json.loads(data[20 : 20 + size])
        at = 20 + size
        bsize, _ = struct.unpack_from("<I4s", data, at)
        self.bin = data[at + 8 : at + 8 + bsize]
        self.bytes = length
        j = self.json
        node = next(n for n in j["nodes"] if "mesh" in n and "skin" in n)
        prims = j["meshes"][node["mesh"]]["primitives"]
        self.positions, self.joints, self.weights, self.indices = [], [], [], []
        for p in prims:
            first = len(self.positions)
            a = p["attributes"]
            self.positions += self.read(a["POSITION"])
            self.joints += self.read(a["JOINTS_0"])
            self.weights += self.read(a["WEIGHTS_0"])
            self.indices += [first + i[0] for i in self.read(p["indices"])]
        skin = j["skins"][node["skin"]]
        self.joint_nodes = skin["joints"]
        ibm = self.read(skin["inverseBindMatrices"]) if "inverseBindMatrices" in skin else [IDENTITY] * len(self.joint_nodes)
        self.inverse_bind = [list(m) for m in ibm]
        self.parent = {}
        for i, n in enumerate(j["nodes"]):
            for c in n.get("children", []):
                self.parent[c] = i
        self.clips = {}
        self._anims = {}
        for anim in j.get("animations", []):
            times = max((self.read(s["input"]) for s in anim["samplers"]), key=len)
            self.clips[anim["name"]] = len(times)
            self._anims[anim["name"]] = (anim, [t[0] for t in times])

    def read(self, index):
        acc = self.json["accessors"][index]
        view = self.json["bufferViews"][acc["bufferView"]]
        n = COMPONENTS[acc["type"]]
        fmt = FORMATS[acc["componentType"]]
        item = struct.calcsize("<" + fmt) * n
        stride = view.get("byteStride", item)
        base = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        out = [struct.unpack_from("<" + fmt * n, self.bin, base + k * stride) for k in range(acc["count"])]
        if acc.get("normalized") and fmt != "f":
            top = float((1 << (8 * struct.calcsize(fmt) - (1 if fmt.islower() else 0))) - 1)
            out = [tuple(v / top for v in o) for o in out]
        return out

    def _local(self, node_index, clip, frame):
        n = self.json["nodes"][node_index]
        if "matrix" in n:
            return list(n["matrix"])
        t, r, s = list(n.get("translation", (0, 0, 0))), list(n.get("rotation", (0, 0, 0, 1))), list(n.get("scale", (1, 1, 1)))
        if clip is not None:
            anim, times = self._anims[clip]
            at = times[min(frame, len(times) - 1)]
            for ch in anim["channels"]:
                if ch["target"].get("node") != node_index:
                    continue
                s_ = anim["samplers"][ch["sampler"]]
                keys = [k[0] for k in self.read(s_["input"])]
                vals = self.read(s_["output"])
                k = min(range(len(keys)), key=lambda i: abs(keys[i] - at))
                v = list(vals[k])
                path = ch["target"]["path"]
                if path == "translation":
                    t = v
                elif path == "rotation":
                    r = v
                elif path == "scale":
                    s = v
        return trs(t, r, s)

    def _world(self, node_index, clip, frame, memo):
        if node_index not in memo:
            m = self._local(node_index, clip, frame)
            p = self.parent.get(node_index)
            memo[node_index] = mul(self._world(p, clip, frame, memo), m) if p is not None else m
        return memo[node_index]

    def posed(self, clip="base", frame=0):
        """The vertices skinned at clip's frame (clip None: the bind pose's joints, as the file's nodes stand)."""
        memo = {}
        palette = [mul(self._world(n, clip, frame, memo), ib) for n, ib in zip(self.joint_nodes, self.inverse_bind)]
        out = []
        for p, js, ws in zip(self.positions, self.joints, self.weights):
            x = y = z = 0.0
            for jn, w in zip(js, ws):
                if w <= 0:
                    continue
                m = palette[jn]
                x += w * (m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12])
                y += w * (m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13])
                z += w * (m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14])
            out.append((x, y, z))
        return out


def extents(points):
    """((minX, maxX), (minY, maxY), (minZ, maxZ))."""
    return tuple((min(p[a] for p in points), max(p[a] for p in points)) for a in range(3))

