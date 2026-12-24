"""Houses in other colours, so that a street of one model is not a row of twins: the baked colour picture of a model with
some of its paint changed. The Germanic timber-framed ones in other limewashes (plan order-town; the cottage: plan
peoples-outbuildings), the plaster between the beams tinted; the izba (plan peoples-outbuildings) with its blue
shutters and porch gable painted anew. The variants share the model, its detail map, its normal map and its edge picture
(src/game/world_scene.cpp loadShared: a texture without its own takes the model's).

    python3 tools/textures/house_colours.py      # writes media/textures/decor/buildings/<model>_<colour>.png

Run it again after a new bake of one of the models (tools/blender/models/village.py, outbuildings.py).
"""

import os

import numpy as np
from PIL import Image

DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "media", "textures", "decor", "buildings")
# colour: what the lime white and the roof tiles are multiplied by.
WASHES = {
    "ochre": ((1.0, 0.80, 0.48), (0.88, 0.84, 0.84)),
    "red": ((0.70, 0.47, 0.40), (0.72, 0.70, 0.74)),
}
FRAMED = {"timber_frame_house": ("ochre", "red"), "timber_frame_cottage": ("ochre",)}
# The izba's paint instead of its blue, sRGB, at the brightness the blue has where it is BLUE strong.
PAINTS = {"green": (0.36, 0.50, 0.30), "red": (0.62, 0.27, 0.19)}
BLUE = 0.68


def masks(rgb):
    """The plaster (a warm pale grey; the window frames are a neutral one, the beams dark) and the roof tiles (orange),
    each 0 to 1."""
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    warm = np.clip((r - b - 0.035) / 0.03, 0, 1)
    pale = np.clip((r - 0.50) / 0.12, 0, 1) * np.clip((0.24 - (r - b) / np.maximum(r, 1e-3)) / 0.05, 0, 1)
    tiles = np.clip(((r - b) / np.maximum(r, 1e-3) - 0.48) / 0.08, 0, 1) * np.clip((r - 0.28) / 0.08, 0, 1)
    return warm * pale, tiles


def limewashed(rgb, colour):
    plaster, tiles = masks(rgb)
    wash, roof = WASHES[colour]
    return rgb * (1 + plaster[..., None] * (np.array(wash) - 1)) * (1 + tiles[..., None] * (np.array(roof) - 1))


def repainted(rgb, colour):
    """The blue paint (the only blue on it) in another colour, its grain and shade kept."""
    r, b = rgb[..., 0], rgb[..., 2]
    blue = np.clip(((b - r) / np.maximum(b, 1e-3) - 0.2) / 0.12, 0, 1)[..., None]
    return rgb * (1 - blue) + np.array(PAINTS[colour]) * (b / BLUE)[..., None] * blue


def main():
    jobs = [(model, colour, limewashed) for model, colours in FRAMED.items() for colour in colours]
    for model, colour, paint in jobs + [("izba", colour, repainted) for colour in PAINTS]:
        rgb = np.asarray(Image.open(os.path.join(DIR, model + ".png")).convert("RGB"), np.float64) / 255
        out = np.round(np.clip(paint(rgb, colour), 0, 1) * 255).astype(np.uint8)
        Image.fromarray(out).save(os.path.join(DIR, f"{model}_{colour}.png"), optimize=True)


if __name__ == "__main__":
    main()
