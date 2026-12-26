"""The looks of the peoples' houses (plan house-looks; design.md, Buildings of the peoples): fresh wood or old, painted or bare.
A look is another baked picture of the same model: the model is built as ever, only each part's material is another
(Swapped), so mesh, UVs, normal map and detail map stay the model's. Baked by

    python3 tools/blender/rebake.py --look NAME,... | all [--apply]

The four looks: `new` (fresh wood, a new roof, no paint), `new_<paint>`, `old` (weathered, an old roof, never painted),
`old_<paint>` (painted long ago: pale, cracked, flaked off). The model's own picture is one of them (a Baltic house's: `old`; an
izba's and a timber-framed house's: painted, new). A look's name is its picture's (media/textures/decor/buildings/<name>.png) and its row in decor.tsv.
"""

import os
import sys
from collections import namedtuple

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

Look = namedtuple("Look", "model people age paint")  # paint: a key of PAINT, None: bare

LOOKS = {
    "log_house_new": Look("log_house", "baltic", "new", None),
    "log_house_new_red": Look("log_house", "baltic", "new", "red"),
    "log_house_new_blue": Look("log_house", "baltic", "new", "blue"),
    "log_house_old_ochre": Look("log_house", "baltic", "old", "ochre"),
    "log_house_small_new": Look("log_house_small", "baltic", "new", None),
    "log_house_small_new_ochre": Look("log_house_small", "baltic", "new", "ochre"),
    "log_house_small_new_red": Look("log_house_small", "baltic", "new", "red"),
    "log_house_small_old_blue": Look("log_house_small", "baltic", "old", "blue"),
    "log_house_shingle_new": Look("log_house_shingle", "baltic", "new", None),
    "log_house_shingle_new_blue": Look("log_house_shingle", "baltic", "new", "blue"),
    "log_house_shingle_new_ochre": Look("log_house_shingle", "baltic", "new", "ochre"),
    "log_house_shingle_old_red": Look("log_house_shingle", "baltic", "old", "red"),
    "log_house_elder_new_red": Look("log_house_elder", "baltic", "new", "red"),
    "tavern_new_ochre": Look("tavern", "baltic", "new", "ochre"),
    "tavern_old_blue": Look("tavern", "baltic", "old", "blue"),
    "smithy_new": Look("smithy", "baltic", "new", None),
    "smithy_old_red": Look("smithy", "baltic", "old", "red"),
    "granary_new": Look("granary", "baltic", "new", None),
    "barn_new": Look("barn", "baltic", "new", None),
    "stable_new": Look("stable", "baltic", "new", None),
    "izba_new": Look("izba", "slavic", "new", None),
    "izba_old": Look("izba", "slavic", "old", None),
    "izba_old_blue": Look("izba", "slavic", "old", "sky"),
    "izba_old_red": Look("izba", "slavic", "old", "red"),
    "izba_long_old": Look("izba_long", "slavic", "old", None),
    "izba_long_old_blue": Look("izba_long", "slavic", "old", "sky"),
    "stable_slavic_old": Look("stable_slavic", "slavic", "old", None),
    "ambar_old": Look("ambar", "slavic", "old", None),
    "timber_frame_house_old": Look("timber_frame_house", "germanic", "old", None),
    "timber_frame_house_old_ochre": Look("timber_frame_house", "germanic", "old", "ochre"),
    "timber_frame_house_old_red": Look("timber_frame_house", "germanic", "old", "red"),
    "timber_frame_cottage_old": Look("timber_frame_cottage", "germanic", "old", None),
    "timber_frame_cottage_old_ochre": Look("timber_frame_cottage", "germanic", "old", "ochre"),
    "merchant_house_old": Look("merchant_house", "germanic", "old", None),
}

# Linear colours. The Balts' paints are earths and a coastal blue; `sky` the izbas' own blue.
PAINT = {"red": (0.30, 0.055, 0.030), "ochre": (0.52, 0.265, 0.050), "blue": (0.085, 0.175, 0.245), "sky": (0.13, 0.22, 0.42),
         "white": (0.74, 0.70, 0.60), "green": (0.085, 0.16, 0.075)}
WASH = {None: (0.52, 0.475, 0.385), "ochre": (0.56, 0.40, 0.205), "red": (0.40, 0.235, 0.165)}  # an old wall's limewash
COL = {
    "thatch_new": (0.64, 0.47, 0.20), "thatch_new_dark": (0.36, 0.24, 0.09), "thatch_new_pale": (0.80, 0.64, 0.32),
    "shingle_new": (0.50, 0.36, 0.20), "shingle_new_pale": (0.64, 0.49, 0.29), "shingle_new_dark": (0.15, 0.09, 0.045),
    "board_old": (0.25, 0.235, 0.21), "board_old_dark": (0.09, 0.085, 0.075), "board_old_pale": (0.38, 0.365, 0.335),
    "tile_old": (0.20, 0.085, 0.055), "tile_old_pale": (0.27, 0.125, 0.08), "tile_old_dark": (0.05, 0.028, 0.02),
    "split": (0.155, 0.135, 0.115), "split_dark": (0.045, 0.038, 0.032), "split_pale": (0.27, 0.245, 0.21),
}
MOSS = (0.085, 0.11, 0.035)
CLAY = (0.24, 0.165, 0.10)  # under fallen plaster


def _village():
    import village

    village.COL.update(COL)
    return village


def _mix(nt, amount, a, b):
    """b over a where `amount` (a grey socket) is 1; a, b: sockets or colours."""
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(amount, sep.inputs[0])
    nt.links.new(sep.outputs[0], mix.inputs["Factor"])
    for value, at in ((a, "A"), (b, "B")):
        socket = next(s for s in mix.inputs if s.name == at and s.type == "RGBA")
        if isinstance(value, tuple):
            socket.default_value = (*value, 1)
        else:
            nt.links.new(value, socket)
    return next(s for s in mix.outputs if s.type == "RGBA")


def _base(mat):
    """A material's nodes, its coordinates and the socket its colour comes from."""
    nt = mat.node_tree
    colour = nt.nodes["Principled BSDF"].inputs["Base Color"]
    return nt, nt.nodes.new("ShaderNodeTexCoord"), colour.links[0].from_socket, colour


def painted(mat, rgb, age, axis="z"):
    """Paint on a wood of its own: new, whole, the grain and the seams showing through; old, pale, cracked along the grain (`axis`)
    and flaked off to the wood in patches."""
    v = _village()
    nt, coord, wood, colour = _base(mat)
    fine = tuple(0.7 if a == axis else 12.0 for a in "xyz")
    if age == "new":
        grain = v.noise_ramp(nt, coord, 2.5, 6.0, (0.35, 0.80), (0.65, 1.10), stretch=fine, rough=0.65)
        paint = v.multiply(nt, grain.outputs["Color"], [_rgb(nt, rgb)])
        bare = v.noise_ramp(nt, coord, 2.5, 6.0, (0.24, 0.45), (0.33, 0.0), stretch=fine, rough=0.65)  # the deepest grain
    else:
        grey = sum(rgb) / 3
        pale = tuple(0.95 * c + 0.10 * grey + 0.03 for c in rgb)
        wood = v.multiply(nt, wood, [_rgb(nt, (0.66, 0.70, 0.76))])  # bare for years: greyer and darker than the paint
        grain = v.noise_ramp(nt, coord, 2.0, 5.0, (0.3, 0.72), (0.7, 1.12), stretch=fine, rough=0.6)
        paint = v.multiply(nt, grain.outputs["Color"], [_rgb(nt, pale)])
        patch = v.noise_ramp(nt, coord, 3.2, 8.0, (0.49, 0.0), (0.52, 1.0), stretch=tuple(1.0 if a == axis else 2.6 for a in "xyz"), rough=0.72)
        crack = v.noise_ramp(nt, coord, 3.0, 3.0, (0.36, 1.0), (0.39, 0.0), stretch=tuple(0.55 if a == axis else 15.0 for a in "xyz"))
        most = nt.nodes.new("ShaderNodeVectorMath")
        most.operation = "MAXIMUM"
        nt.links.new(patch.outputs["Color"], most.inputs[0])
        nt.links.new(crack.outputs["Color"], most.inputs[1])
        nt.links.new(_mix(nt, most.outputs[0], paint, wood), colour)
        return mat
    nt.links.new(_mix(nt, bare.outputs["Color"], paint, wood), colour)
    return mat


def _rgb(nt, rgb):
    node = nt.nodes.new("ShaderNodeRGB")
    node.outputs[0].default_value = (*rgb, 1)
    return node.outputs[0]


def _height(nt, coord, stops):
    """A grey by the height over the ground, stops (metres, grey), the building's own frame."""
    v = _village()
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(coord.outputs["Object"], sep.inputs[0])
    top = stops[-1][0]
    div = nt.nodes.new("ShaderNodeMath")
    div.operation = "DIVIDE"
    div.use_clamp = True
    div.inputs[1].default_value = top
    nt.links.new(sep.outputs["Z"], div.inputs[0])
    return v.colour_ramp(nt, div.outputs[0], [(z / top, (g,) * 3) for z, g in stops])


def old_plaster(rgb, broken):
    """Limewash never renewed: rain streaks, damp near the ground; `broken`: fallen off in patches there, to the clay."""
    v = _village()
    mat, nt = v.fresh("look_plaster")
    coord = nt.nodes.new("ShaderNodeTexCoord")
    streak = v.noise_ramp(nt, coord, 2.2, 5.0, (0.35, 0.70), (0.62, 1.05), stretch=(3.0, 3.0, 0.35), rough=0.6)
    blotch = v.noise_ramp(nt, coord, 0.9, 4.0, (0.35, 0.80), (0.65, 1.06))
    out = v.multiply(nt, _rgb(nt, rgb), [streak.outputs["Color"], blotch.outputs["Color"], _height(nt, coord, [(0.0, 0.55), (1.3, 0.95), (4.0, 1.0)])])
    if broken:
        # Fallen where the noise is over a limit that rises with the height: most of the foot, a spot here and there above.
        noise = v.noise_ramp(nt, coord, 1.5, 7.0, (0.3, 0.0), (0.7, 1.0), rough=0.62)
        low = _height(nt, coord, [(0.0, 1.0), (1.6, 0.86), (3.0, 0.62), (8.0, 0.55)])
        gone = v.colour_ramp(nt, v.multiply(nt, noise.outputs["Color"], [low]), [(0.545, (0.0,) * 3), (0.56, (1.0,) * 3)])
        clay = v.multiply(nt, _rgb(nt, CLAY), [v.noise_ramp(nt, coord, 9.0, 4.0, (0.3, 0.65), (0.7, 1.2)).outputs["Color"]])
        out = _mix(nt, gone, out, clay)
    nt.links.new(out, nt.nodes["Principled BSDF"].inputs["Base Color"])
    return mat


def mossy(mat, share):
    """Moss in patches over a roof's material, up to `share` strong."""
    v = _village()
    nt, coord, out, colour = _base(mat)
    patch = v.noise_ramp(nt, coord, 0.8, 7.0, (0.50, 0.0), (0.62, share), rough=0.68)
    nt.links.new(_mix(nt, patch.outputs["Color"], out, MOSS), colour)
    return mat


class Materials:
    """What a look puts instead of a part's material: by the material's name, and the part's tag where paint goes on it."""

    def __init__(self, look):
        self.look, self.made = look, {}

    def of(self, mat, tag):
        name = mat.name.removeprefix("village_")
        key = (name, tag if tag in ("shutter", "horse") else "")
        if key not in self.made:
            new = getattr(self, self.look.people)(name, key[1])
            if new is not None and "detail" in mat:
                new["detail"] = mat["detail"]
            self.made[key] = new or mat
        return self.made[key]

    # Each returns None where the part keeps its own.

    def baltic(self, name, tag):
        v, new, paint = _village(), self.look.age == "new", self.look.paint
        kind, _, axis = name.rpartition("_")
        if paint and (tag == "shutter" and kind == "planks" or tag == "horse"):
            wood = v.planks_material(axis, "honey" if new else "plank", "look_shutter") if tag == "shutter" else v.wood_material(axis, "honey" if new else "wood")
            return painted(self.own(wood, "look_painted_" + tag), PAINT[paint], self.look.age)
        if not new:
            return None
        return {"wood": lambda: v.wood_material(axis, "honey"), "planks": lambda: v.planks_material(axis, "honey", "look_planks"),
                "shingle": lambda: v.shingle_material(axis, "shingle_new"), "": lambda: v.straw_material("look_thatch", "thatch_new") if name == "thatch" else None
                }.get(kind, lambda: None)()

    def slavic(self, name, tag):
        v, new, paint = _village(), self.look.age == "new", self.look.paint
        kind, _, axis = name.rpartition("_")
        wood = "honey" if new else "wood"
        if name in ("paint_blue", "paint_red", "carved"):
            bare = self.own(v.wood_material("z", wood), "look_board_" + name)
            if not paint:
                return bare
            return painted(bare, PAINT[{"paint_blue": paint, "paint_red": "red", "carved": "white"}[name]], self.look.age)
        if new:
            return None
        return {"honey": lambda: v.wood_material(axis, "wood"), "honey_planks": lambda: v.planks_material(axis, "plank", "look_planks"),
                "tarred_planks": lambda: v.planks_material(axis, "plank", "look_door"),
                "roof": lambda: mossy(v.roof_board_material("board_old", "look_roof_board"), 0.45)}.get(kind, lambda: None)()

    def germanic(self, name, tag):
        v, paint = _village(), self.look.paint
        kind, _, axis = name.rpartition("_")
        if name == "paint_green":  # the cottage's shutters
            bare = self.own(v.wood_material("z", "wood"), "look_shutter")
            return painted(bare, PAINT["green"], "old") if paint else bare
        return {"lime": lambda: old_plaster(WASH[paint], broken=paint is not None), "roof_tile": lambda: mossy(v.roof_tile_material("tile_old", "look_tile"), 0.7),
                "ridge_tile": lambda: v.flat_material("look_ridge_tile", "tile_old", 0.25)}.get(
                    name, (lambda: v.wood_material(axis, "split")) if kind == "timber" else lambda: None)()

    @staticmethod
    def own(mat, name):
        """A copy to paint, the bare wood stays."""
        copy = mat.copy()
        copy.name = name
        return copy


def build(name, tex_dir):
    """The look's model built with its materials and baked to tex_dir/<name>.png; the objects, and the script's export."""
    import bpy

    look = LOOKS[name]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for m in ("village", "outbuildings", "order_church", "order_castle"):
        sys.modules.pop(m, None)
    import village

    script = village
    if look.model not in village.BUILDERS:
        import outbuildings as script
    swap = Materials(look)

    class Swapped(village.Builder):
        def add(self, geo, mat, weights, tag="body"):
            super().add(geo, swap.of(mat, tag), weights, tag)

    objs = script.build(bake=True, tex_dir=tex_dir, only=[look.model], builder=Swapped, picture=name)
    return objs, script.export
