"""The bigger wolves' coats (plan wolves): the wolf's texture (tools/blender/models/animal_set.py) recoloured, the model
is the same. The grey wolf darker and colder, the pack's leader pale as frost with a dark back.

    python3 tools/textures/wolves.py

Writes media/textures/monsters/animals/wolf_grey.png and wolf_leader.png from wolf.png, the alpha (fur cards) kept.
Eyes, mouth and nose keep their colours. Run it again after a change to the wolf's.
"""

import os

import numpy as np
from PIL import Image, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
ANIMALS = os.path.join(HERE, "..", "..", "media", "textures", "monsters", "animals")


def coat(ramp, out):
    """Every hair's lightness through `ramp` (lightness, colour), what is not fur left alone."""
    img = Image.open(os.path.join(ANIMALS, "wolf.png")).convert("RGBA")
    a = np.asarray(img, np.float32) / 255
    rgb = a[..., :3]
    light = rgb @ np.array([0.30, 0.55, 0.15], np.float32)
    # The gums (red) and the iris (yellow) are far more saturated than any hair; the pupil and nose are black.
    vivid = (rgb.max(-1) - rgb.min(-1)) / np.maximum(rgb.max(-1), 0.05)
    keep = np.clip((vivid - 0.42) / 0.14, 0, 1) * (rgb.max(-1) > 0.16)
    keep = np.asarray(Image.fromarray((keep * 255).astype(np.uint8)).filter(ImageFilter.MedianFilter(5)), np.float32) / 255
    fur = np.stack([np.interp(light, [t for t, _ in ramp], [c[k] for _, c in ramp]) for k in range(3)], -1)
    fur = 0.82 * fur + 0.18 * rgb * (fur.mean(-1, keepdims=True) / np.maximum(light[..., None], 0.04)).clip(0, 2)
    done = fur * (1 - keep[..., None]) + rgb * keep[..., None]
    done = np.concatenate([np.clip(done, 0, 1), a[..., 3:]], -1)
    Image.fromarray((done * 255 + 0.5).astype(np.uint8)).save(os.path.join(ANIMALS, out), optimize=True)
    print("wrote", out)


if __name__ == "__main__":
    coat([(0, (0.02, 0.02, 0.025)), (0.3, (0.13, 0.135, 0.15)), (0.55, (0.30, 0.31, 0.33)), (0.8, (0.52, 0.52, 0.52)),
          (1, (0.78, 0.77, 0.74))], "wolf_grey.png")
    coat([(0, (0.05, 0.045, 0.045)), (0.22, (0.24, 0.235, 0.24)), (0.42, (0.60, 0.595, 0.59)), (0.65, (0.83, 0.82, 0.79)),
          (1, (0.97, 0.96, 0.93))], "wolf_leader.png")
