"""Export a rigged Blender (5.x) mesh and its clips to the game's skinned .glb (plan skeletal-models).

One file per model: the mesh once in its bind pose with up to 4 bone weights a vertex, the armature, and every clip as
a named animation sampled once a frame, frames 0 .. N-1 as the MD3 files have them (a loop's key N, its frame 0 again,
is left out). The animation of the clip with file suffix "_att" is named "att"; the reference clip's (suffix "") is
"base" (src/model/skinned_mesh.h, ClipName). Axes and units: the exporter's Y-up is the game's (md3.py: x, z, -y), the
engine scales the model (Centrify) as it does an MD3. No material and no texture inside: the game binds
media/textures/<category>/<name>.png as for the MD3 files (UVs stored with v flipped, as there).

Only what the bones move: shape keys, cloth and rebuilt meshes stay MD3 (docs/modeling.md, Skeletal models).

Usage:
    From a model script (common.export_glb), or MCP / Blender console:
        p = ".../tools/blender/gltf_export.py"; g = {"__file__": p, "__name__": "gltf_export"}
        exec(open(p).read(), g); g["export_glb"](obj, rig, [("rat_walk", "", 24), ...], "media/models/monsters/rat.glb")
"""

import os

import bpy


def clip_name(suffix):
    return suffix[1:] if suffix else "base"


def export_glb(obj, rig, clips, path):
    """clips = [(action_name, file_suffix, frame_count)]: each becomes the animation clip_name(suffix), frame_count
    samples from its frame 0. Writes path; returns its size in bytes."""
    scene = bpy.context.scene
    saved = (rig.animation_data.action, scene.frame_current, scene.frame_start, scene.frame_end, scene.render.fps)
    tracks = rig.animation_data.nla_tracks
    old_tracks = [(t, t.mute) for t in tracks]
    for t, _ in old_tracks:
        t.mute = True
    made = []
    # A copy of the mesh with the active UV layer alone (the one the texture is baked on, as md3_export reads it): the
    # exporter writes every layer, TEXCOORD_0 the first.
    copy = obj.copy()
    copy.data = obj.data.copy()
    for coll in obj.users_collection:
        coll.objects.link(copy)
    active = obj.data.uv_layers.active.name if obj.data.uv_layers.active else None
    for layer in [l for l in copy.data.uv_layers if l.name != active]:
        copy.data.uv_layers.remove(layer)
    try:
        rig.animation_data.action = None
        for action, suffix, frames in clips:
            t = tracks.new()
            t.name = clip_name(suffix)
            strip = t.strips.new(t.name, 0, bpy.data.actions[action])
            strip.action_frame_start, strip.action_frame_end = 0, frames - 1
            strip.frame_start, strip.frame_end = 0, frames - 1
            made.append(t)
        for o in bpy.context.view_layer.objects:
            o.select_set(o in (copy, rig))
        bpy.context.view_layer.objects.active = rig
        os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
        bpy.ops.export_scene.gltf(
            filepath=path,
            export_format="GLB",
            use_selection=True,
            export_yup=True,
            export_apply=False,
            export_materials="NONE",
            export_texcoords=True,
            export_normals=True,
            export_tangents=False,
            export_attributes=False,
            export_skins=True,
            export_influence_nb=4,
            export_all_influences=False,
            export_def_bones=False,
            export_animations=True,
            export_animation_mode="NLA_TRACKS",
            export_force_sampling=True,
            export_frame_step=1,
            export_optimize_animation_size=False,
            export_optimize_animation_keep_anim_armature=True,
            export_anim_slide_to_zero=True,
            export_morph=False,
            export_morph_animation=False,
            export_extras=False,
            export_cameras=False,
            export_lights=False,
        )
    finally:
        mesh = copy.data
        bpy.data.objects.remove(copy)
        bpy.data.meshes.remove(mesh)
        for t in made:
            tracks.remove(t)
        for t, mute in old_tracks:
            t.mute = mute
        rig.animation_data.action = saved[0]
        scene.frame_start, scene.frame_end, scene.render.fps = saved[2], saved[3], saved[4]
        scene.frame_set(saved[1])
    size = os.path.getsize(path)
    print("Exported {} + {} -> {}: {} clips, {} bytes".format(obj.name, rig.name, path, len(clips), size))
    return size
