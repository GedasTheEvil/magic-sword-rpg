"""The Blender half of tools/face_fit.py: a roster row's face from the front, level, in the soft light, without clothes; and once the
basis of the fit: what every face target of MPFB moves.

    tools/render.sh -b --python tools/blender/face_render.py -- ROW.json OUT_DIR

ROW.json: {"id": ID, "row": a villagers.py row}. Writes OUT_DIR/front.png, OUT_DIR/portrait.png (its own pose and clothes) and, when
missing, OUT_DIR/basis.npz: `names` (group/target), `moves` (target, vertex, xyz), `right`, `left` (the eyes' vertices), `base` (the
body of the row's macros without face targets), all in the body's frame (metres, -Y the front).
"""

import gzip
import json
import os
import shutil
import sys

import numpy as np

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "blender", "models"))

import bpy  # noqa: E402
import doll_body  # noqa: E402
import paper_doll as pd  # noqa: E402
import portrait_bust  # noqa: E402
import villagers  # noqa: E402

GROUPS = ("head", "forehead", "eyebrows", "eyes", "nose", "mouth", "ears", "chin", "cheek", "neck")
SAMPLES, SIZE = 8, 576


def basis(path, macros):
    from bl_ext.blender_org.mpfb.services.humanservice import HumanService  # noqa: PLC0415

    bpy.ops.wm.read_factory_settings(use_empty=True)
    human = HumanService.create_human(macro_detail_dict=doll_body.macro_dict(**{k: x for k, x in macros.items() if k != "targets"}))
    base = np.array(doll_body.coords_of(human))
    eyes = [np.where(np.array(doll_body.weights_of(human, ("helper-%s-eye" % s,), exact=True)) > 0.5)[0] for s in "rl"]
    names, moves = [], []
    for group in GROUPS:
        folder = os.path.join(doll_body.TARGETS, group)
        for f in sorted(os.listdir(folder)):
            if not f.endswith(".target.gz") or f.startswith("measure"):
                continue
            move = np.zeros((len(base), 3), np.float32)
            with gzip.open(os.path.join(folder, f), "rt") as lines:
                for p in map(str.split, lines):  # a vertex and its shift, decimetres, Y up
                    if len(p) == 4 and p[0].isdigit() and int(p[0]) < len(base):
                        move[int(p[0])] = (float(p[1]), -float(p[3]), float(p[2]))
            names.append(group + "/" + f[: -len(".target.gz")])
            moves.append(move * 0.1)
    np.savez(path, names=np.array(names), moves=np.array(moves), right=eyes[0], left=eyes[1], base=base)


def main():
    row_file, out = sys.argv[sys.argv.index("--") + 1:][:2]
    with open(row_file) as f:
        given = json.load(f)
    vid, row = given["id"], given["row"]
    if not os.path.exists(os.path.join(out, "basis.npz")):
        basis(os.path.join(out, "basis.npz"), row["macros"])
    pd.setup_scene(SAMPLES)
    pd.init_bodies()
    clothes = pd.clothes
    for name, pose in (("front", {"gaze": 1.0}), ("portrait", row.get("pose", {}))):
        pd.clothes = clothes if name == "portrait" else (lambda *_: None)
        villagers.ROSTER[vid] = dict(row, pose=pose, soft=True)

        class Args:
            size = SIZE
            only = vid
        Args.out = os.path.join(out, "render")
        portrait_bust.npcs(Args)
        shutil.copy(os.path.join(Args.out, vid, "neutral.png"), os.path.join(out, name + ".png"))


if __name__ == "__main__":
    main()
