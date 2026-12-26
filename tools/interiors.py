#!/usr/bin/env python3
"""The buildings' insides (plan building-screen, design.md People "The building screen"): renders the scenes of
tools/blender/models/interiors.py headless in Blender 5 into media/textures/interiors/<name>.png (1920 x 1080, RGB),
the pictures content/tables/buildings.tsv names in its `picture` column.

    python3 tools/interiors.py [--only home_baltic,...] [--samples 32] [--draft DIR]
    python3 tools/interiors.py --sheet OUT.png [--only stable_baltic,...] [--draft DIR]

A picture takes 5 to 15 minutes: run it with tools/job.sh. --draft renders a third of the size with few samples into
DIR (a minute) and leaves media/ alone: for work on a scene. --sheet renders nothing: the pictures there are (or DIR's)
side by side with their names, dimmed where a 4:3 or a 21:9 window cuts them.
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
RENDER = os.path.join(ROOT, "tools", "render.sh")  # Blender 5, one render at a time (plan gate-renders)
SCRIPT = os.path.join(ROOT, "tools", "blender", "models", "interiors.py")
INTERIORS = os.path.join(ROOT, "media", "textures", "interiors")


def render(out, only, samples, scale):
    subprocess.run([RENDER, "-b", "--python-exit-code", "1", "--python", SCRIPT, "--", "--out", out, "--only", only,
                    "--samples", str(samples), "--scale", str(scale)], check=True)


def scenes():
    """Every picture the game shows: `picture` in buildings.tsv."""
    with open(os.path.join(ROOT, "content", "tables", "buildings.tsv"), encoding="utf-8") as f:
        rows = [line.rstrip("\n").split("\t") for line in f if line.strip() and not line.startswith("#")]
    return sorted({row[rows[0].index("picture")] for row in rows[1:]})


def sheet(folder, only, out, columns=3, width=760):
    from PIL import Image, ImageDraw

    names = only.split(",") if only else sorted(n[:-4] for n in os.listdir(folder) if n.endswith(".png"))
    h, columns = width * 9 // 16, min(columns, len(names))
    page = Image.new("RGB", (width * columns, (h + 18) * -(-len(names) // columns)), (24, 24, 28))
    draw = ImageDraw.Draw(page)
    for i, name in enumerate(names):
        im = Image.open(os.path.join(folder, name + ".png")).convert("RGB").resize((width, h), Image.LANCZOS)
        safe = (int(width * 0.175), int(h * 0.15), int(width * 0.825), int(h * 0.85))
        dim = im.point(lambda v: v * 3 // 4)
        dim.paste(im.crop(safe), safe)
        x, y = i % columns * width, i // columns * (h + 18)
        page.paste(dim, (x, y + 18))
        draw.text((x + 6, y + 3), name, fill=(240, 230, 200))
    page.save(out)
    print(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", default="", help="scenes, comma-separated (default: all)")
    ap.add_argument("--samples", type=int, default=32)
    ap.add_argument("--draft", metavar="DIR", help="small and quick, into DIR")
    ap.add_argument("--sheet", metavar="OUT.png", help="no render: a contact sheet of the pictures")
    args = ap.parse_args()
    if args.sheet:
        sheet(args.draft or INTERIORS, args.only, args.sheet)
        return 0
    if args.draft:
        os.makedirs(args.draft, exist_ok=True)
        render(os.path.abspath(args.draft), args.only, min(args.samples, 24), 35)
        return 0
    os.makedirs(INTERIORS, exist_ok=True)
    for name in args.only.split(",") if args.only else scenes():  # each alone: another render may take its turn between
        with tempfile.TemporaryDirectory() as tmp:
            render(tmp, name, args.samples, 100)
            shutil.copyfile(os.path.join(tmp, name + ".png"), os.path.join(INTERIORS, name + ".png"))
        print(os.path.relpath(os.path.join(INTERIORS, name + ".png"), ROOT), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
