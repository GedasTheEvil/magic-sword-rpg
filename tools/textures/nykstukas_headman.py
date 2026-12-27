"""The nykštukai's headman (plan vilkakalnis-region): the fighter's texture (tools/blender/models/nykstukai.py) recoloured, the
model is the same. His iron is bronze, his red cloth nearly black, his beard white.

    python3 tools/textures/nykstukas_headman.py

Writes media/textures/monsters/people/nykstukas_headman.png from nykstukas_fighter.png, the alpha (beard cards, the other
tiers' gear cut away) kept. Run it again after a change to the fighter's.
"""

import os

import numpy as np
from PIL import Image

PEOPLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "media", "textures", "monsters", "people")
HAIR = 0.25  # the part of the picture, from its top, that holds the beard's cards


def main():
    img = Image.open(os.path.join(PEOPLE, "nykstukas_fighter.png")).convert("RGBA")
    a = np.asarray(img, np.float32) / 255
    rgb = a[..., :3].copy()
    light = rgb.mean(-1, keepdims=True)
    red, blue = rgb[..., 0], rgb[..., 2]
    iron = np.clip((blue - red - 0.005) / 0.03, 0, 1)[..., None]
    cloth = np.clip((red - 1.9 * np.maximum(rgb[..., 1], blue)) / 0.06, 0, 1)[..., None]
    rows = int(a.shape[0] * HAIR)
    iron[:rows], cloth[:rows] = 0, 0
    bronze = np.clip(light * 1.35, 0, 1) * np.array([1.25, 0.86, 0.38], np.float32)
    dark = light * np.array([0.42, 0.34, 0.50], np.float32)
    rgb = rgb * (1 - iron) + bronze * iron
    rgb = rgb * (1 - cloth) + dark * cloth
    rgb[:rows] = np.clip(light[:rows] ** 0.75 * 1.75, 0, 0.95) * np.array([1.0, 0.98, 0.93], np.float32)
    out = np.concatenate([np.clip(rgb, 0, 1), a[..., 3:]], -1)
    Image.fromarray((out * 255 + 0.5).astype(np.uint8)).save(os.path.join(PEOPLE, "nykstukas_headman.png"), optimize=True)
    print("wrote nykstukas_headman.png")


if __name__ == "__main__":
    main()
