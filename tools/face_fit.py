#!/usr/bin/env python3
"""Fit a villager's face to photos of a real person (plan family-easter-egg; docs/modeling.md, A real person's face).

    tools/face_fit.py sheet FACE.json               the photos' crops side by side: check the boxes first
    tools/face_fit.py fit FACE.json [--rounds 3]    rounds of: render the face from the front, compare, move the sliders
    tools/face_fit.py score FACE.json [PNG...]      how alike (a face recogniser's distance: below 0.6 the same person; the
                                                    portrait without PNG)

FACE.json: {"id": a row of tools/blender/models/villagers.py, "photos": [{"file": path, "box": [left, top, right, bottom] round
the head, "weight": 1, "mouth": 1}]}: `weight` lower for an old, small or turned picture, `mouth` lower for an open smile.
Keep FACE.json and the photos out of git. Everything it writes goes to tmp/faces/ID/ (git-ignored): row.json (the fitted
row: copy its targets into villagers.py by hand), front.png, portrait.png, sheet.png. Delete row.json to start again from
villagers.py, and basis.npz too after changing the row's macros there.

Needs mediapipe, dlib and scipy, which the system has not: it runs itself in tmp/facetools/venv (setup: docs/modeling.md).
The photos never leave the machine.
"""

import argparse
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FACETOOLS = os.path.join(ROOT, "tmp", "facetools")
VENV = os.path.join(FACETOOLS, "venv", "bin", "python")
MODELS = os.path.join(FACETOOLS, "models")
POINTS = os.path.join(ROOT, "tools", "faces", "points.json")  # the body's vertex under each of the detector's 468 points

SIDE = 900  # a crop's pixels
GREY = (150, 145, 138, 255)  # behind a render: black would pass for hair
STEP = 0.7  # how much of a round's answer is taken
PULL = 0.5  # how hard the sliders are held at 0: less fits closer and turns into a caricature
TOP = 0.9  # no slider beyond it
EYES = (468, 473)  # the detector's pupils
# Left alone: what a front view does not show (depth, ears, neck) and what the detector reads wrongly off a render.
SKIP = ("head/head-trans", "head-angle", "head-age", "neck/", "ear", "trans-in", "trans-out", "compress", "bag-", "dimples", "push", "triangle",
        "depth", "forward", "backward", "concave", "convex", "epicanthus", "eyefold", "nubian", "prognathism", "prominent", "temple", "greek",
        "hump", "septum", "cleft", "head-round", "head-oval", "head-square", "diamond", "rectangular", "triangular", "head-back", "ext-",
        "chin-width", "nose-volume", "point-width", "nose-point-up", "nose-point-down")
KEEP = ("eye-trans-in",)  # of those, still fitted
LIPS = (0, 13, 14, 17, 37, 39, 40, 61, 78, 80, 81, 82, 84, 87, 88, 91, 95, 146, 178, 181, 185, 191, 267, 269, 270, 291, 308, 310, 311, 312,
        314, 317, 318, 321, 324, 375, 402, 405, 409, 415)
HAIRLINE = (10, 338, 297, 332, 284, 251, 109, 67, 103, 54, 21, 151, 108, 337, 69, 299, 104, 333, 68, 298)  # under hair: a guess
STRONG = (33, 133, 159, 145, 263, 362, 386, 374, 105, 334, 107, 336, 2, 98, 327, 152, 234, 454, 172, 397, 148, 377)  # corners, outline


def pairs(names):
    """The sliders the fit moves, left and right as one: {slider with {s} for the side: its targets}."""
    out = {}
    for n in names:
        if any(s in n for s in SKIP) and not any(k in n for k in KEEP):
            continue
        out.setdefault(re.sub("/[lr]-", "/{s}-", n), []).append(n)
    return out


def merged(targets, moved):
    """`targets` with the fitted sliders `moved` ({target: value}) in place of the old; those near 0 dropped."""
    out = {k: v for k, v in targets.items() if k not in moved}
    out.update({k: round(float(v), 3) for k, v in moved.items() if v > 0.03})
    return out


def crop(photo):
    from PIL import Image, ImageOps

    im = ImageOps.exif_transpose(Image.open(os.path.join(ROOT, photo["file"]))).convert("RGB")
    x0, y0, x1, y1 = photo["box"]
    m = max(x1 - x0, y1 - y0) * 1.12
    left, top = (x0 + x1 - m) / 2, (y0 + y1 - m) / 2
    return im.transform((SIDE, SIDE), Image.AFFINE, (m / SIDE, 0, left, 0, m / SIDE, top), Image.BICUBIC)


def render(path):
    from PIL import Image

    im = Image.open(path).convert("RGBA")
    grey = Image.new("RGBA", im.size, GREY)
    grey.alpha_composite(im)
    return grey.convert("RGB")


class Detector:
    def __init__(self):
        import mediapipe
        from mediapipe.tasks.python import BaseOptions, vision

        self.mp = mediapipe
        self.found = vision.FaceLandmarker.create_from_options(vision.FaceLandmarkerOptions(
            base_options=BaseOptions(model_asset_path=os.path.join(MODELS, "face_landmarker.task")),
            output_facial_transformation_matrixes=True, min_face_detection_confidence=0.2, min_face_presence_confidence=0.2))

    def points(self, im):
        """The face's 478 points, its turn taken out, from the pupils' middle, in pupil distances (x right, y up); None: no face."""
        import numpy as np

        r = self.found.detect(self.mp.Image(image_format=self.mp.ImageFormat.SRGB, data=np.array(im)))
        if not r.face_landmarks:
            return None
        p = np.array([(q.x * im.width, -q.y * im.height, -q.z * im.width) for q in r.face_landmarks[0]])
        turn = np.array(r.facial_transformation_matrixes[0])[:3, :3]
        p = p @ (turn / np.cbrt(np.linalg.det(turn)))
        a, b = p[EYES[0]], p[EYES[1]]
        return (p - (a + b) / 2) / np.linalg.norm(a[:2] - b[:2])


def wanted(photos, detector):
    """The photos' mean points, by their weights."""
    import numpy as np

    total = weights = 0
    for ph in photos:
        p = detector.points(crop(ph))
        if p is None:
            print("no face found in", ph["file"])
            continue
        w = np.full((len(p), 1), float(ph.get("weight", 1)))
        w[list(LIPS)] *= ph.get("mouth", 1)
        total, weights = total + p * w, weights + w
    if isinstance(total, int):
        sys.exit("no photo shows a face the detector finds: larger boxes, other photos")
    return total / weights


def solve(basis, targets, want, have):
    """One step: the sliders that carry the render's points `have` to the photos' `want`; (new targets, the mean miss in
    pupil distances before it)."""
    import numpy as np
    from scipy.optimize import lsq_linear

    names, moves = list(basis["names"]), basis["moves"]
    with open(POINTS) as f:
        at = np.array(json.load(f))
    right, left = basis["right"], basis["left"]
    unit = 1 / np.linalg.norm(basis["base"][right].mean(0) - basis["base"][left].mean(0))
    sliders = pairs(names)
    columns, now = [], []
    for targets_of in sliders.values():
        move = sum(moves[names.index(n)].astype(float) for n in targets_of) * unit
        move = move[at] - (move[right].mean(0) + move[left].mean(0)) / 2  # the points are measured from the eyes
        columns.append(move[:, [0, 2]].ravel())
        now.append(targets.get(targets_of[0], 0.0))
    a, now = np.array(columns).T, np.array(now)
    w = np.ones(len(at))
    w[list(HAIRLINE)], w[list(LIPS)], w[list(STRONG)] = 0.1, 2, 4
    miss = want[: len(at), :2] - have[: len(at), :2]
    g = np.repeat(np.sqrt(w), 2)
    a = a * g[:, None]
    b = miss.ravel() * g + a @ now
    best = lsq_linear(np.vstack([a, PULL * np.eye(len(now))]), np.r_[b, np.zeros(len(now))], (-1e-6, TOP), max_iter=60).x
    new = now + STEP * (best - now)
    moved = {n: x for of, x in zip(sliders.values(), new) for n in of}
    return merged(targets, moved), float(np.average(np.linalg.norm(miss, axis=1), weights=w))


def blender(row_file, out):
    env = dict(os.environ, RENDER_THREADS=os.environ.get("RENDER_THREADS", "10"))
    r = subprocess.run([os.path.join(ROOT, "tools", "render.sh"), "-b", "--python", os.path.join(ROOT, "tools", "blender", "face_render.py"),
                        "--", row_file, out], env=env, capture_output=True, text=True)
    if r.returncode or "Traceback" in r.stdout + r.stderr:
        sys.exit("the render failed:\n" + (r.stdout + r.stderr)[-3000:])


def start_row(vid, row_file):
    if os.path.exists(row_file):
        return
    sys.path.insert(0, os.path.join(ROOT, "tools", "blender", "models"))
    import villagers

    with open(row_file, "w") as f:
        json.dump({"id": vid, "row": villagers.ROSTER[vid]}, f, indent=1)


def fit(face, out, rounds):
    import numpy as np

    row_file = os.path.join(out, "row.json")
    start_row(face["id"], row_file)
    detector = Detector()
    want = wanted(face["photos"], detector)
    for k in range(rounds):
        blender(row_file, out)
        have = detector.points(render(os.path.join(out, "front.png")))
        if have is None:
            sys.exit("no face found in the render: look at " + os.path.join(out, "front.png"))
        with open(row_file) as f:
            given = json.load(f)
        macros = given["row"]["macros"]
        macros["targets"], miss = solve(np.load(os.path.join(out, "basis.npz")), macros.get("targets", {}), want, have)
        with open(row_file, "w") as f:
            json.dump(given, f, indent=1)
        print("round %d: points %.3f pupil distances off before it" % (k + 1, miss), flush=True)
    blender(row_file, out)
    print("wrote", row_file)
    sheet(face, out)


def sheet(face, out):
    from PIL import Image

    pictures = [crop(p) for p in face["photos"]] + [render(os.path.join(out, n)) for n in ("front.png", "portrait.png")
                                                    if os.path.exists(os.path.join(out, n))]
    s = 420
    im = Image.new("RGB", (s * len(pictures), s))
    for k, p in enumerate(pictures):
        im.paste(p.resize((s, s), Image.LANCZOS), (k * s, 0))
    im.save(os.path.join(out, "sheet.png"))
    print("wrote", os.path.join(out, "sheet.png"))


def score(face, pngs):
    import dlib
    import numpy as np

    find = dlib.get_frontal_face_detector()
    shape = dlib.shape_predictor(os.path.join(MODELS, "shape_predictor_5_face_landmarks.dat"))
    net = dlib.face_recognition_model_v1(os.path.join(MODELS, "dlib_face_recognition_resnet_model_v1.dat"))

    def signature(im):
        a = np.array(im.resize((600, 600)))
        found = find(a, 1)
        return np.array(net.compute_face_descriptor(a, shape(a, max(found, key=lambda q: q.area())), 5)) if found else None

    photos = [(p["file"], e) for p in face["photos"] if (e := signature(crop(p))) is not None]
    if not photos:
        sys.exit("no face found in the photos")
    for png in pngs:
        e = signature(render(png))
        if e is None:
            print(png, "no face found")
            continue
        d = [float(np.linalg.norm(e - q)) for _, q in photos]
        print("%s: %.2f (%s)" % (png, sum(d) / len(d), ", ".join("%s %.2f" % (os.path.basename(f), x) for (f, _), x in zip(photos, d))))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=("sheet", "fit", "score"))
    ap.add_argument("face", help="FACE.json")
    ap.add_argument("pngs", nargs="*")
    ap.add_argument("--rounds", type=int, default=3)
    args = ap.parse_args()
    if os.path.exists(VENV) and os.path.realpath(sys.prefix) != os.path.realpath(os.path.join(FACETOOLS, "venv")):
        os.execv(VENV, [VENV, os.path.abspath(__file__), *sys.argv[1:]])
    with open(args.face) as f:
        face = json.load(f)
    out = os.path.join(ROOT, "tmp", "faces", face["id"])
    os.makedirs(out, exist_ok=True)
    if args.what == "sheet":
        sheet(face, out)
    elif args.what == "fit":
        fit(face, out, args.rounds)
    else:
        score(face, args.pngs or [os.path.join(out, "portrait.png")])


if __name__ == "__main__":
    main()
