"""The duke's sign (plan leitis-gear, design.md Items): yellow on red, on his guards' surcoats and shields and later
his banners. Our own: a Baltic sign (the sun wheel, the star, the sky's angle) joined with a Roman form (a gate, a
standard, a column).

    python3 tools/textures/duke_sign.py [--out tests/out/duke_sign.png]

Three sketches; CHOSEN is the one the models wear (tools/blender/models/paper_doll.py asks `on_sign`). To change it:
set CHOSEN, then `python3 tools/paper_doll.py --only leitis_armour,leitis_shield`. The run writes the three side by
side, large and at the size they have on the doll. No imports at the top but math: Blender's Python has no PIL.
"""

import math

CHOSEN = "gate"


def _bar(x, z, a, b, w):
    """Whether (x, z) is within w / 2 of the line a..b, its ends square."""
    dx, dz = b[0] - a[0], b[1] - a[1]
    d = math.hypot(dx, dz)
    t = ((x - a[0]) * dx + (z - a[1]) * dz) / d
    return -w / 2 <= t <= d + w / 2 and abs((x - a[0]) * dz - (z - a[1]) * dx) / d <= w / 2


def _gate(x, z):
    """A Roman gate, two columns on a step, under the sky's angle; the sun wheel stands in it."""
    x = abs(x)
    wheel = math.hypot(x, z + 0.12)
    return (_bar(x, z, (0, -0.86), (0.78, -0.86), 0.18) or _bar(x, z, (0.6, -0.8), (0.6, 0.3), 0.2)
            or _bar(x, z, (0.5, 0.3), (0.7, 0.3), 0.14) or _bar(x, z, (0, 0.88), (0.86, 0.42), 0.18)
            or abs(wheel - 0.24) < 0.065 or (wheel < 0.24 and (x < 0.045 or abs(z + 0.12) < 0.045)))


def _standard(x, z):
    """A legion's standard, a pole and its crossbar with hanging ends, on the sky's angle; the star on its top."""
    x = abs(x)
    petal = z - 0.66
    star = abs(x) + abs(petal) < 0.34 and (x < 0.09 or abs(petal) < 0.09)
    return (_bar(x, z, (0, -0.8), (0, 0.4), 0.18) or _bar(x, z, (0, 0.24), (0.7, 0.24), 0.17)
            or _bar(x, z, (0.7, 0.24), (0.7, -0.2), 0.17) or _bar(x, z, (0, -0.42), (0.6, -0.88), 0.18) or star)


def _column(x, z):
    """A column on its step, the eight-rayed sun over its capital, a laurel branch on each side."""
    x = abs(x)
    r = math.hypot(x, z - 0.56)
    a = math.atan2(z - 0.56, x)
    ray = r < 0.4 and abs(math.sin(4 * a)) * r < 0.17
    laurel = abs(math.hypot(x, z + 0.1) - 0.72) < 0.07 and z < 0.2
    leaf = any(math.hypot(x - 0.72 * math.cos(t) - 0.1, z + 0.1 - 0.72 * math.sin(t)) < 0.11 for t in (-0.9, -0.45, 0.0, 0.35))
    return (_bar(x, z, (0, -0.86), (0.4, -0.86), 0.18) or _bar(x, z, (0, -0.8), (0, 0.0), 0.3)
            or _bar(x, z, (0, 0.08), (0.24, 0.08), 0.13) or ray or laurel or leaf)


SIGNS = {"gate": _gate, "standard": _standard, "column": _column}


def on_sign(x, z, sign=None):
    """Whether the point is on the sign, which spans -1..1 both ways, z up."""
    return SIGNS[sign or CHOSEN](x, z)


def picture(sign, size, background=(150, 24, 26), colour=(236, 190, 60)):
    from PIL import Image
    big = size * 4
    img = Image.new("RGB", (big, big), background)
    px = img.load()
    for j in range(big):
        for i in range(big):
            if on_sign((i + 0.5) / big * 2.3 - 1.15, 1.15 - (j + 0.5) / big * 2.3, sign):
                px[i, j] = colour
    return img.resize((size, size), Image.LANCZOS)


def main():
    import argparse
    import os
    from PIL import Image
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="tests/out/duke_sign.png")
    args = ap.parse_args()
    sheet = Image.new("RGB", (3 * 276, 360), (60, 56, 50))
    for k, sign in enumerate(SIGNS):
        sheet.paste(picture(sign, 256), (k * 276 + 10, 10))
        sheet.paste(picture(sign, 48), (k * 276 + 114, 290))
    os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
    sheet.save(args.out)
    print(args.out, "left to right:", ", ".join(SIGNS), "- chosen:", CHOSEN)


if __name__ == "__main__":
    main()
