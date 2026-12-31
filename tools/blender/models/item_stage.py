"""The stage for an inventory picture rendered from a small model (plans rune-stone-looks,
spell-book-looks): an empty scene, materials, soft light from the top left as the item pictures, an
orthographic camera on -Y and a Cycles render on a transparent background. The host tool crops and scales the result
(tools/ui_icons.py `fit`).

    sys.path.insert(0, HERE); import item_stage
    item_stage.clear(); ...build into item_stage.collection()...; item_stage.render(path, 512, width=2.6)
"""

import math

import bpy
from mathutils import Vector as V

COLL = "item_stage"


def clear():
    """An empty scene with the stage's collection."""
    for data in (bpy.data.objects, bpy.data.meshes, bpy.data.materials, bpy.data.lights, bpy.data.cameras,
                 bpy.data.images, bpy.data.node_groups, bpy.data.textures):
        for block in list(data):
            data.remove(block)
    if COLL not in bpy.data.collections:
        bpy.context.scene.collection.children.link(bpy.data.collections.new(COLL))


def collection():
    return bpy.data.collections[COLL]


def linear(rgb):
    """An sRGB colour of 0..255 as Blender's linear 0..1."""
    return tuple((c / 255) / 12.92 if c / 255 <= 0.04045 else ((c / 255 + 0.055) / 1.055) ** 2.4 for c in rgb)


def material(name, rgb, rough=0.6, metallic=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    shader = m.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = (*rgb, 1.0)
    shader.inputs["Roughness"].default_value = rough
    shader.inputs["Metallic"].default_value = metallic
    return m


def mesh_object(name, verts, faces, mat, smooth=True):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([tuple(v) for v in verts], [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    collection().objects.link(obj)
    mesh.materials.append(mat)
    if smooth:
        for p in mesh.polygons:
            p.use_smooth = True
    return obj


def node(nodes, kind, **inputs):
    n = nodes.new(kind)
    for key, value in inputs.items():
        n.inputs[key].default_value = value
    return n


def mix(nodes, links, a, b, factor, data_type="RGBA"):
    """b over a by factor (each a socket or a value). The Mix node's sockets by index: 0 the factor, 2 and 3 the
    floats, 6 and 7 the colours."""
    m = nodes.new("ShaderNodeMix")
    m.data_type = data_type
    ia, ib, out = (6, 7, 2) if data_type == "RGBA" else (2, 3, 0)
    for i, value in ((0, factor), (ia, a), (ib, b)):
        if isinstance(value, bpy.types.NodeSocket):
            links.new(value, m.inputs[i])
        else:
            m.inputs[i].default_value = value
    return m.outputs[out]


def light(name, at, size, energy, mirrored=True):
    data = bpy.data.lights.new(name, "AREA")
    data.shape, data.size, data.energy = "DISK", size, energy  # round: a polished face mirrors it
    obj = bpy.data.objects.new(name, data)
    obj.location = at
    obj.rotation_euler = (-V(at)).to_track_quat("-Z", "Y").to_euler()
    obj.visible_glossy = mirrored  # a large soft light mirrored on a polished face greys it all
    collection().objects.link(obj)


def render(path, size, width=3.0, elevation=10.0, samples=128, height=None):
    """The scene seen from -Y, `elevation` degrees from above, to a size x size PNG (size x height: `width` the
    longer side)."""
    scene = bpy.context.scene
    up = math.radians(elevation)
    cam = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    collection().objects.link(cam)
    cam.data.type, cam.data.ortho_scale = "ORTHO", width
    cam.location = (0, -20 * math.cos(up), 20 * math.sin(up))
    cam.rotation_euler = (math.pi / 2 - up, 0, 0)
    scene.camera = cam
    light("key", (-3, -4, 5), 3.0, 420)
    light("fill", (4, -5, 0), 5.0, 90, mirrored=False)
    light("rim", (2, 4, 4), 2.0, 160)  # a bright edge on the top right, so a polished stone shows its curve
    world = scene.world or bpy.data.worlds.new("world")
    scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.75, 0.80, 0.90, 1)
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.45
    scene.render.engine = "CYCLES"
    scene.cycles.device, scene.cycles.samples = "CPU", samples
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = "Standard"
    scene.render.film_transparent = True
    scene.render.resolution_x, scene.render.resolution_y = size, height or size
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
