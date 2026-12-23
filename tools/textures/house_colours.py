"""The Germanic timber-framed house in other limewash colours (plan order-town): its baked colour picture with the
plaster between the beams tinted, so that a street of one model is not a row of twins. The variants share the model, its
detail map, its normal map and its edge picture (src/game/world_scene.cpp loadShared: a texture without its own takes the
model's).

    python3 tools/textures/house_colours.py      # writes media/textures/decor/buildings/timber_frame_house_<colour>.png

Run it again after a new bake of timber_frame_house (tools/blender/models/village.py).
"""

import os

import numpy as np
from PIL import Image

DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "media", "textures", "decor", "buildings")
MODEL = "timber_frame_house"
# colour: what the lime white and the roof tiles are multiplied by.
COLOURS = {
    "ochre": ((1.0, 0.80, 0.48), (0.88, 0.84, 0.84)),
    "red": ((0.70, 0.47, 0.40), (0.72, 0.70, 0.74)),
}


def masks(rgb):
    """The plaster (a warm pale grey; the window frames are a neutral one, the beams dark) and the roof tiles (orange),
    each 0 to 1."""
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    warm = np.clip((r - b - 0.035) / 0.03, 0, 1)
    pale = np.clip((r - 0.50) / 0.12, 0, 1) * np.clip((0.24 - (r - b) / np.maximum(r, 1e-3)) / 0.05, 0, 1)
    tiles = np.clip(((r - b) / np.maximum(r, 1e-3) - 0.48) / 0.08, 0, 1) * np.clip((r - 0.28) / 0.08, 0, 1)
    return warm * pale, tiles


def main():
    rgb = np.asarray(Image.open(os.path.join(DIR, MODEL + ".png")).convert("RGB"), np.float64) / 255
    plaster, tiles = masks(rgb)
    for name, (wash, roof) in COLOURS.items():
        out = rgb * (1 + plaster[..., None] * (np.array(wash) - 1)) * (1 + tiles[..., None] * (np.array(roof) - 1))
        Image.fromarray(np.round(np.clip(out, 0, 1) * 255).astype(np.uint8)).save(
            os.path.join(DIR, f"{MODEL}_{name}.png"), optimize=True
        )


if __name__ == "__main__":
    main()
