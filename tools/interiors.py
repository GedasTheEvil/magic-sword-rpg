#!/usr/bin/env python3
"""The buildings' insides (plan building-screen, design.md People "The building screen"): renders the scenes of
tools/blender/models/interiors.py headless in Blender 5 into media/textures/interiors/<name>.png (1920 x 1080, RGB),
the pictures content/tables/buildings.tsv names in its `picture` column.

    python3 tools/interiors.py [--only home_baltic,...] [--samples 96] [--draft DIR]

A picture takes 10 to 20 minutes: run it with tools/job.sh. --draft renders a third of the size with few samples into
DIR (a minute or two) and leaves media/ alone: for work on a scene.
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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", default="", help="scenes, comma-separated (default: all)")
    ap.add_argument("--samples", type=int, default=96)
    ap.add_argument("--draft", metavar="DIR", help="small and quick, into DIR")
    args = ap.parse_args()
    if args.draft:
        os.makedirs(args.draft, exist_ok=True)
        render(os.path.abspath(args.draft), args.only, min(args.samples, 24), 35)
        return 0
    with tempfile.TemporaryDirectory() as tmp:
        render(tmp, args.only, args.samples, 100)
        os.makedirs(INTERIORS, exist_ok=True)
        for name in sorted(os.listdir(tmp)):
            shutil.copyfile(os.path.join(tmp, name), os.path.join(INTERIORS, name))
            print(os.path.relpath(os.path.join(INTERIORS, name), ROOT))
    return 0


if __name__ == "__main__":
    sys.exit(main())
