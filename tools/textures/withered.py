"""The withered dead of the fire proving grounds (plan fire-proving-grounds): the bog's dead (tools/blender/models/bog_dead.py)
dried out in ash and smoke instead of the bog's water, their textures recoloured; the models are the same.

    python3 tools/textures/withered.py

Writes media/textures/monsters/undead/withered.png (from drowned.png) and withered_keeper.png (from bog_walker.png), the
alpha (hair, weed: now dry root hair) kept. Run it again after a change to theirs.
"""

import os

import numpy as np
from PIL import Image, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
UNDEAD = os.path.join(HERE, "..", "..", "media", "textures", "monsters", "undead")
# Dark to light: soot, scorched bark, dry wood, ash.
RAMP = [(0.0, (0.035, 0.028, 0.024)), (0.25, (0.20, 0.125, 0.075)), (0.55, (0.47, 0.34, 0.22)), (1.0, (0.80, 0.70, 0.56))]


def withered(source, out, seed):
    img = Image.open(os.path.join(UNDEAD, source)).convert("RGBA")
    a = np.asarray(img, np.float32) / 255
    grey = a[..., :3] @ np.array([0.35, 0.45, 0.20], np.float32)
    # Its own contrast over a wide blur, stretched: dry skin and bark show every crease.
    wide = np.asarray(Image.fromarray((grey * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(14)), np.float32) / 255
    lit = np.clip(0.40 + 1.15 * (wide - wide.mean()) + 1.9 * (grey - wide), 0, 1)
    tone = np.stack([np.interp(lit, [t for t, _ in RAMP], [c[k] for _, c in RAMP]) for k in range(3)], -1)
    # Scorched in patches.
    rng = np.random.default_rng(seed)
    patch = np.asarray(Image.fromarray((rng.random((20, 20)) * 255).astype(np.uint8)).resize(img.size, Image.BICUBIC), np.float32) / 255
    soot = np.clip((patch - 0.58) / 0.22, 0, 1)[..., None]
    tone = tone * (1 - 0.62 * soot)
    rgb = 0.88 * tone + 0.12 * a[..., :3]
    rgb = np.clip(rgb, 0, 1) ** 0.78  # lifted: they stand in torchlight, not under the sky
    done = np.concatenate([np.clip(rgb, 0, 1), a[..., 3:]], -1)
    Image.fromarray((done * 255 + 0.5).astype(np.uint8)).save(os.path.join(UNDEAD, out), optimize=True)
    print("wrote", out)


if __name__ == "__main__":
    withered("drowned.png", "withered.png", 5)
    withered("bog_walker.png", "withered_keeper.png", 6)
