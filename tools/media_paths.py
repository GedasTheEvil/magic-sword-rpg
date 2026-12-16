"""Media and content files in their group folders, for the tools (plan media-groups; the rules: docs/development.md,
Media groups). Code and tables name a file without its group (dagger.png); it lies in one group folder below its
folder (media/textures/inventory/weapons/dagger.png). The game's twin: src/core/paths.h, Paths::find.

    find(folder, name)  the file (or directory) of that name anywhere below folder, else folder/name
    model_stem(folder, model)  a model's path without extension, in its group: where its .glb is, else its .md3
    placed(path)        where a tool writes path (media/models/items/dagger.md3): the file of that name already in a
                        group below its folder, else path as given (a new file: tools/media_check.py then asks
                        for its group)

Stdlib only: Blender's Python imports it too (sys.path.insert(0, <repo>/tools); import media_paths)."""
import os


def find(folder, name):
    sub, base = os.path.split(name)
    root = os.path.join(folder, sub)
    direct = os.path.join(root, base)
    if os.path.exists(direct):
        return direct
    for d, dirs, files in os.walk(root):
        dirs.sort()
        if base in files or base in dirs:
            return os.path.join(d, base)
    return direct


def model_stem(folder, model):
    path = find(folder, model + ".glb")
    if not os.path.exists(path):
        path = find(folder, model + ".md3")
    return os.path.splitext(path)[0]


def placed(path):
    folder, base = os.path.split(path)
    return find(folder, base)
