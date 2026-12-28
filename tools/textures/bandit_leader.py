"""The leader of the bandit camp (plan bandit-camp): the bandit's texture (tools/blender/models/outlaws.py) recoloured, the model is
the same. His fleece is a bear's, nearly black, his beard dark with grey in it.

    python3 tools/textures/bandit_leader.py

Writes media/textures/monsters/people/bandit_leader.png from bandit.png, the alpha (beard cards, the other tiers' gear cut
away) kept. Run it again after a change to the bandit's.
"""

import os

import numpy as np
from PIL import Image

PEOPLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "media", "textures", "monsters", "people")
HAIR = 0.25  # the part of the picture, from its top, that holds the hair's and beard's cards


def main():
    img = Image.open(os.path.join(PEOPLE, "bandit.png")).convert("RGBA")
    a = np.asarray(img, np.float32) / 255
    rgb = a[..., :3].copy()
    light = rgb.mean(-1, keepdims=True)
    saturation = (rgb.max(-1) - rgb.min(-1)) / np.maximum(rgb.max(-1), 1e-3)
    pale = (np.clip((0.42 - saturation) / 0.12, 0, 1) * np.clip((light[..., 0] - 0.24) / 0.1, 0, 1))[..., None]
    rows = int(a.shape[0] * HAIR)
    pale[:rows] = 0
    bear = light**1.3 * np.array([0.46, 0.33, 0.24], np.float32)
    rgb = rgb * (1 - pale) + bear * pale
    rgb[:rows] = light[:rows] ** 1.25 * np.array([0.62, 0.58, 0.55], np.float32)
    out = np.concatenate([np.clip(rgb, 0, 1), a[..., 3:]], -1)
    Image.fromarray((out * 255 + 0.5).astype(np.uint8)).save(os.path.join(PEOPLE, "bandit_leader.png"), optimize=True)
    print("wrote bandit_leader.png")


if __name__ == "__main__":
    main()
