"""Black faces of the buildings (plan building-black-faces): the bake leaves a UV island under a texel wide pure black
(0, 0, 0), a colour no material of ours has, and the face shows as a black patch. `make check` runs it; no output and
exit 0 when all is well.

    python3 -I tools/black_texels.py [-v] [NAME...]      every model of GROUPS; -v: each one's share
    python3 -I tools/black_texels.py MODEL.md3 TEXTURE.png

An error: more than LIMIT of a model's surface, or more than PATCH square metres of it, shows black texels. The cure:
docs/modeling.md, black faces."""
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "blender"))
import md3  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
GROUPS = ("decor/buildings", "decor/village")
DARK = ("brazier", "torch")  # baked before common.py: a part inside another is pure black there, and unseen
LIMIT = 0.0002  # of the surface
PATCH = 0.02  # square metres
STEPS = 6  # a triangle is looked at in STEPS * (STEPS + 1) / 2 points


def black_faces(frame, uvs, pixels):
    """(square metres, the black share of each) of the triangles: `frame` the corners' places, `uvs` theirs in the
    texture (v up), `pixels` the texture, rows from the top."""
    p = np.array(frame, dtype=float).reshape(-1, 3, 3)
    uv = np.array(uvs, dtype=float).reshape(-1, 3, 2)
    area = np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) / 2
    spots = np.array([((i + 1 / 3) / STEPS, (j + 1 / 3) / STEPS) for i in range(STEPS) for j in range(STEPS - i)])
    weights = np.column_stack([1 - spots.sum(axis=1), spots])
    at = np.einsum("sc,tcx->tsx", weights, uv)
    h, w = pixels.shape[:2]
    col = np.floor(at[..., 0] * w).astype(int) % w
    row = np.floor((1 - at[..., 1]) * h).astype(int) % h
    dark = (pixels[..., :3] == 0).all(axis=-1)
    return area, dark[row, col].mean(axis=1)


def share(model, texture):
    """(the black share of the model's surface, its square metres)."""
    frames, _, uvs = md3.read_md3(model)
    area, black = black_faces(frames[0], uvs, np.asarray(Image.open(texture).convert("RGB")))
    metres = float((area * black).sum())
    return metres / float(area.sum()), metres


def worn(decor):
    """{model: texture} of the decor.tsv lines `decor` whose row names a texture (models sharing one, plan town-props)."""
    rows = [line.rstrip("\n").split("\t") for line in decor if line.strip() and not line.startswith("#")]
    model, texture = rows[0].index("model"), rows[0].index("texture")
    return {r[model]: r[texture] for r in rows[1:] if len(r) > texture and r[texture]}


def main(args):
    verbose = "-v" in args
    args = [a for a in args if a != "-v"]
    if args and args[0].endswith(".md3"):
        pairs = [(args[0], args[1])]
    else:
        pairs = []
        with open(os.path.join(ROOT, "content/tables/decor.tsv"), encoding="utf-8") as f:
            shared = worn(f)
        for group in GROUPS:
            models, textures = os.path.join(ROOT, "media/models", group), os.path.join(ROOT, "media/textures", group)
            names = sorted(n[:-4] for n in os.listdir(models) if n.endswith(".md3"))
            for n in names:
                if n in args or not args and n not in DARK:
                    own = os.path.join(textures, n + ".png")
                    pairs.append((os.path.join(models, n + ".md3"), own if os.path.exists(own) else os.path.join(textures, shared.get(n, n) + ".png")))
    errors = 0
    for model, texture in pairs:
        part, metres = share(model, texture)
        name = os.path.basename(model)[:-4]
        if part > LIMIT or metres > PATCH:
            errors += 1
            print(f"{name}: {100 * part:.2f} % of its surface, {metres:.2f} m2, is black (UV islands under a texel wide: "
                  "docs/modeling.md, black faces)", file=sys.stderr)
        elif verbose:
            print(f"{name}: {100 * part:.3f} %, {metres:.3f} m2")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
