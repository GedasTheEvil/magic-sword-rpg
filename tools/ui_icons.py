"""The UI's icons (plan talk-tile-icons, docs/ui.md): rendered from the models of tools/blender/models/ui_icons.py.

    python3 tools/ui_icons.py [NAME...]

Renders each icon (all of them, or the NAMEs) headless in Blender 5 on a transparent background, crops it and fits it
into SIZE x SIZE: media/textures/ui/icons/<name>.png, one file per icon. The game shows a repainted one at its next
start.
"""

import os
import subprocess
import sys
import tempfile

from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT = os.path.join(ROOT, "media", "textures", "ui", "icons")
SCRIPT = os.path.join(ROOT, "tools", "blender", "models", "ui_icons.py")
RENDER = os.path.join(ROOT, "tools", "render.sh")  # Blender 5, one render at a time (plan gate-renders)
SIZE = 128
MARGIN = 3


def fit(image):
    """The image cropped to what shows, scaled into SIZE x SIZE with the margin, centred."""
    image = image.crop(image.getchannel("A").point(lambda a: 255 if a > 8 else 0).getbbox())
    scale = (SIZE - 2 * MARGIN) / max(image.size)
    # Premultiplied while scaling, so the edge keeps its colour.
    image = image.convert("RGBa").resize([max(1, round(s * scale)) for s in image.size], Image.LANCZOS).convert("RGBA")
    canvas = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    canvas.paste(image, ((SIZE - image.width) // 2, (SIZE - image.height) // 2))
    return canvas


def main(names):
    os.makedirs(OUT, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        only = ["--only", ",".join(names)] if names else []
        subprocess.run([RENDER, "-b", "--factory-startup", "--python-exit-code", "1", "--python", SCRIPT, "--", tmp, *only],
                       check=True, stdout=subprocess.DEVNULL)
        for name in sorted(os.listdir(tmp)):
            path = os.path.join(OUT, name)
            fit(Image.open(os.path.join(tmp, name)).convert("RGBA")).save(path)
            print(f"wrote {os.path.relpath(path, ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
