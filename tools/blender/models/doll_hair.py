"""Hair and beards from the MPFB asset packs (plan mpfb-hair; design.md Looks of the peoples, Hair): card meshes with
an alpha texture, never a solid shell. An asset's `.mhclo` places each of its vertices on a triangle of MPFB's base
mesh (three vertex numbers, their weights, an offset scaled by the body's size); every body here keeps that mesh
vertex for vertex (doll_body.Bodies), so the fit is MPFB's own (ClothesService.fit_clothes_to_human) on the posed body:
the triangle from the posed coordinates, the offset's size from the body at rest, turned as the head is.

The colour is the face's: the asset's texture keeps its strands' light and dark (its luminance, over its mean), times
the face's hair colour. Matte (rough, low specular), the alpha from the texture, its normal map if it has one.
"""

import os

import bmesh
import bpy
import numpy as np
from mathutils import Vector as V

from bl_ext.blender_org.mpfb.entities.clothes.mhclo import Mhclo

DATA = os.path.expanduser("~/.config/blender/5.2/extensions/.user/blender_org/mpfb/data")
KINDS = ("hair", "clothes", "eyebrows", "eyelashes")
LUMA = (0.2126, 0.7152, 0.0722)  # Blender's RGB to BW weights (linear)
# An asset with no scale lines: the head's usual ones (MakeHuman's hair assets: x, z, y; base mesh vertices, size).
HEAD_SCALES = ((5399, 11998, 1.4340), (962, 5320, 2.0001), (791, 881, 2.4098))
CONTRAST = 0.8  # the texture's luminance to this power: its streaks softer


def find(name):
    """The asset's .mhclo path (data/<kind>/<name>/<name>.mhclo, or the one .mhclo in its folder)."""
    for kind in KINDS:
        folder = os.path.join(DATA, kind, name)
        if os.path.isdir(folder):
            files = [f for f in os.listdir(folder) if f.endswith(".mhclo")]
            if files:
                return os.path.join(folder, name + ".mhclo" if name + ".mhclo" in files else files[0])
    raise FileNotFoundError("MPFB asset %s not in %s" % (name, DATA))


def _mhmat(path):
    """The .mhmat's textures: {"diffuseTexture": path, "normalmapTexture": path, ...}."""
    out = {}
    folder = os.path.dirname(path)
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            parts = line.split()
            if len(parts) >= 2 and parts[0].endswith("Texture"):
                out[parts[0]] = os.path.join(folder, parts[1])
    return out


def _srgb_to_linear(c):
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def _mean_colour(img):
    """The texture's mean linear colour where it is opaque."""
    px = np.empty(len(img.pixels), np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(-1, 4)
    keep = px[:, 3] > 0.5
    rgb = px[keep, :3] if keep.any() else px[:, :3]
    if img.colorspace_settings.name == "sRGB" and not img.is_float:
        rgb = _srgb_to_linear(rgb)
    return np.maximum(rgb.mean(axis=0), 1e-3)


def material(name, mhmat, colour):
    """A matte card material: the texture's strands tinted to `colour` (linear RGB), its alpha, its normal map."""
    tex = _mhmat(mhmat)
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.5
    bsdf.inputs["Specular IOR Level"].default_value = 0.25
    bsdf.inputs["Subsurface Weight"].default_value = 0.0
    img = bpy.data.images.load(tex["diffuseTexture"], check_existing=True)
    img.alpha_mode = "STRAIGHT"
    node = nt.nodes.new("ShaderNodeTexImage")
    node.image = img
    mean = float(_mean_colour(img) @ np.array(LUMA, np.float32))
    bw = nt.nodes.new("ShaderNodeRGBToBW")  # the strands' light and dark, not their own hue
    nt.links.new(node.outputs["Color"], bw.inputs["Color"])
    soft = nt.nodes.new("ShaderNodeMath")  # their contrast softened: some textures have near black streaks
    soft.operation = "POWER"
    soft.inputs[1].default_value = CONTRAST
    nt.links.new(bw.outputs["Val"], soft.inputs[0])
    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.blend_type = "MULTIPLY"
    mix.inputs["Factor"].default_value = 1.0
    nt.links.new(soft.outputs["Value"], mix.inputs["A"])
    mix.inputs["B"].default_value = tuple(float(c) / mean ** CONTRAST for c in colour[:3]) + (1.0,)
    nt.links.new(mix.outputs["Result"], bsdf.inputs["Base Color"])
    nt.links.new(node.outputs["Alpha"], bsdf.inputs["Alpha"])
    if "normalmapTexture" in tex and os.path.exists(tex["normalmapTexture"]):
        nimg = bpy.data.images.load(tex["normalmapTexture"], check_existing=True)
        nimg.colorspace_settings.name = "Non-Color"
        nnode = nt.nodes.new("ShaderNodeTexImage")
        nnode.image = nimg
        nmap = nt.nodes.new("ShaderNodeNormalMap")
        nmap.inputs["Strength"].default_value = 0.6
        nt.links.new(nnode.outputs["Color"], nmap.inputs["Color"])
        nt.links.new(nmap.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def fitted(name, rest, posed, turn, colour, label=None, drop=None):
    """The asset `name` fitted to a body: `rest` its coordinates at rest (the offsets' size), `posed` posed (the
    triangles), `turn` the head's turn (a 3x3: the offsets turn with it); in `colour` (linear RGB); its faces whose
    centre is where drop(point) is true cut away (a tonsure). A new object."""
    path = find(name)
    mh = Mhclo()
    mh.load(path)
    for ob in list(bpy.context.selected_objects):
        ob.select_set(False)
    ob = mh.load_mesh(bpy.context)
    ob.name = label or name
    ob.matrix_world.identity()
    n = len(rest)
    sizes = []
    for (a, b, ref), axis in ((mh.x_scale or HEAD_SCALES[0], 0), (mh.z_scale or HEAD_SCALES[1], 1),
                              (mh.y_scale or HEAD_SCALES[2], 2)):
        sizes.append(abs(rest[a][axis] - rest[b][axis]) / ref if a < n and b < n else 1.0)
    xs, ys, zs = sizes  # MPFB's x, z (Blender y), y (Blender z) sizes
    for i, v in enumerate(ob.data.vertices):
        info = mh.verts.get(i)
        if info is None:
            continue
        (a, b, c), (wa, wb, wc), off = info["verts"], info["weights"], info["offsets"]
        o = V((off[0] * xs, off[1] * ys, off[2] * zs))
        v.co = posed[a] * wa + posed[b] * wb + posed[c] * wc + turn @ o
    ob.data.update()
    if drop:
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if drop(f.calc_center_median())], context="FACES")
        bm.to_mesh(ob.data)
        bm.free()
    ob.data.materials.clear()
    ob.data.materials.append(material("hair_" + (label or name), mh.material, colour))
    for p in ob.data.polygons:
        p.use_smooth = True
    return ob
