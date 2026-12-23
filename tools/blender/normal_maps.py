"""Bakes a building's normal map beside its texture (plan building-normal-maps): <name>_n.png from the materials'
relief() (tools/blender/models/common.py). The texture and the .md3 stay as they are: refuses when the script's mesh or
UVs no longer match the committed .md3, whose UVs the map has to fit.

    python3 tools/blender/normal_maps.py <model.py> NAME... [--out DIR]     # DIR: write there instead (a look)

Size: the texture's. Blender: tools/render.sh. Needs numpy and PIL (rebake.py's helpers).
"""

import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import rebake  # noqa: E402


def inner(opts):
    """Inside Blender: the maps and the .md3 files into opts' temp dir."""
    import inspect

    import bpy

    p = os.path.abspath(opts["model"])
    g = {"__file__": p, "__name__": os.path.splitext(os.path.basename(p))[0]}
    exec(open(p).read(), g)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    import common

    kw = {"only": list(opts["sizes"])} if "only" in inspect.signature(g["build"]).parameters else {}
    objs = {n: o for n, o in g["build"](bake=False, **kw).items() if n in opts["sizes"]}
    for name, obj in objs.items():
        common.bake_normals(obj, os.path.join(opts["dir"], name + "_n.png"), opts["sizes"][name], name)
    g["export"](objs, models_dir=opts["dir"])


def main(args):
    if len(args) < 2 or args[0].startswith("--"):
        sys.exit(__doc__)
    out = args[args.index("--out") + 1] if "--out" in args else None
    names = [a for a in args[1:] if a not in ("--out", out)]
    import shutil

    from PIL import Image

    textures = {n: rebake.committed("textures", n + ".png") for n in names}
    for n, path in textures.items():
        if path is None:
            sys.exit("no texture %s.png in media/textures" % n)
    with tempfile.TemporaryDirectory(prefix="normal_maps_") as tmp:
        opts = {"model": args[0], "dir": tmp, "sizes": {n: Image.open(p).size[0] for n, p in textures.items()}}
        run = subprocess.run(
            [rebake.RENDER, "-b", "--python", os.path.abspath(__file__), "--", "--inner", json.dumps(opts)],
            capture_output=True,
            text=True,
        )
        if run.returncode != 0 or "Traceback" in run.stderr + run.stdout:
            sys.exit(run.stdout[-3000:] + run.stderr[-3000:] + "\nnormal_maps: the Blender run failed")
        failed = False
        for n in names:
            c = rebake.compare_md3(os.path.join(tmp, n + ".md3"), rebake.committed("models", n + ".md3"))
            if c["moved"] or c["uv"]:
                print("%s: the script's model is not the committed .md3 (%s): export it first" % (n, c["why"]))
                failed = True
                continue
            to = os.path.join(out or os.path.dirname(textures[n]), n + "_n.png")
            shutil.copy(os.path.join(tmp, n + "_n.png"), to)
            print("%s: %d px" % (to, opts["sizes"][n]))
        if failed:
            sys.exit(1)


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    if argv[:1] == ["--inner"]:
        inner(json.loads(argv[1]))
    else:
        main(argv)
