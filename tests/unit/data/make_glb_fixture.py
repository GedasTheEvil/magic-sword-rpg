"""Writes skin.glb, the skinned model of tests/unit/skinned_mesh_test.cpp (plan skeletal-models): a rig node over two
joints, "root" at the origin and "hand.R" one up, and a triangle: vertex 0 on the root, 1 on the hand, 2 half on each.
Two clips, the way gltf_export.py writes them: "base" (2 frames, the hand turning 90 degrees round z) and "att"
(3 frames, the root at x 1, 2 and 3: its frame 0 is not the bind pose). The joints are listed child first, so the
loader has to order them. skin_mask.glb is the same with a material of alphaMode MASK, cutoff 0.4 (plan
mpfb-brows-walkers: card hair cut out by its texture's alpha).

    python3 tests/unit/data/make_glb_fixture.py
"""

import json
import math
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
FPS = 24.0


class Builder:
    def __init__(self):
        self.bin = bytearray()
        self.views, self.accessors = [], []

    def add(self, fmt, values, kind, component, target=None, minmax=False):
        while len(self.bin) % 4:
            self.bin.append(0)
        offset = len(self.bin)
        n = {"SCALAR": 1, "VEC3": 3, "VEC4": 4, "MAT4": 16}[kind]
        for v in values:
            self.bin += struct.pack("<" + fmt * n, *(v if n > 1 else [v]))
        view = {"buffer": 0, "byteOffset": offset, "byteLength": len(self.bin) - offset}
        if target:
            view["target"] = target
        self.views.append(view)
        acc = {"bufferView": len(self.views) - 1, "componentType": component, "count": len(values), "type": kind}
        if minmax:
            acc["min"] = [min(v[i] if n > 1 else v for v in values) for i in range(n)] if n > 1 else [min(values)]
            acc["max"] = [max(v[i] if n > 1 else v for v in values) for i in range(n)] if n > 1 else [max(values)]
        self.accessors.append(acc)
        return len(self.accessors) - 1


def write(name, material=None):
    b = Builder()
    pos = b.add("f", [(0, 0, 0), (0, 1, 0), (0.5, 1, 0)], "VEC3", 5126, 34962, minmax=True)
    nrm = b.add("f", [(0, 0, 1)] * 3, "VEC3", 5126, 34962)
    # Joints in the file's skin order: 0 is hand.R, 1 is root.
    jnt = b.add("B", [(1, 0, 0, 0), (0, 0, 0, 0), (0, 1, 0, 0)], "VEC4", 5121, 34962)
    wgt = b.add("f", [(1, 0, 0, 0), (1, 0, 0, 0), (0.5, 0.5, 0, 0)], "VEC4", 5126, 34962)
    idx = b.add("H", [0, 1, 2], "SCALAR", 5123, 34963)
    ibm = b.add("f", [
        (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, -1, 0, 1),  # hand.R: one up
        (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1),  # root
    ], "MAT4", 5126)
    s = math.sqrt(0.5)
    base_t = b.add("f", [0.0, 1 / FPS], "SCALAR", 5126, minmax=True)
    base_r = b.add("f", [(0, 0, 0, 1), (0, 0, s, s)], "VEC4", 5126)
    att_t = b.add("f", [0.0, 1 / FPS, 2 / FPS], "SCALAR", 5126, minmax=True)
    att_p = b.add("f", [(1, 0, 0), (2, 0, 0), (3, 0, 0)], "VEC3", 5126)
    gltf = {
        "asset": {"version": "2.0", "generator": "make_glb_fixture.py"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [
            {"name": "rig", "children": [1, 3]},
            {"name": "root", "children": [2]},
            {"name": "hand.R", "translation": [0, 1, 0]},
            {"name": "skin", "mesh": 0, "skin": 0},
        ],
        "meshes": [{"primitives": [{"attributes": {"POSITION": pos, "NORMAL": nrm, "JOINTS_0": jnt, "WEIGHTS_0": wgt},
                                    "indices": idx}]}],
        "skins": [{"joints": [2, 1], "inverseBindMatrices": ibm}],
        "animations": [
            {"name": "base", "samplers": [{"input": base_t, "output": base_r, "interpolation": "LINEAR"}],
             "channels": [{"sampler": 0, "target": {"node": 2, "path": "rotation"}}]},
            {"name": "att", "samplers": [{"input": att_t, "output": att_p, "interpolation": "LINEAR"}],
             "channels": [{"sampler": 0, "target": {"node": 1, "path": "translation"}}]},
        ],
        "accessors": b.accessors,
        "bufferViews": b.views,
        "buffers": [{"byteLength": len(b.bin)}],
    }
    if material:
        gltf["materials"] = [material]
        gltf["meshes"][0]["primitives"][0]["material"] = 0
    text = json.dumps(gltf, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    binary = bytes(b.bin) + b"\0" * (-len(b.bin) % 4)
    total = 12 + 8 + len(text) + 8 + len(binary)
    out = struct.pack("<4sII", b"glTF", 2, total) + struct.pack("<I4s", len(text), b"JSON") + text
    out += struct.pack("<I4s", len(binary), b"BIN\0") + binary
    with open(os.path.join(HERE, name), "wb") as f:
        f.write(out)


def main():
    write("skin.glb")
    write("skin_mask.glb", {"name": "cards", "alphaMode": "MASK", "alphaCutoff": 0.4})


if __name__ == "__main__":
    main()
