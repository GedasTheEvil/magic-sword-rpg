"""Export a rigged Blender (5.x) mesh and its clips to the game's skinned .glb (plan skeletal-models).

One file per model: the mesh once in its bind pose with up to 4 bone weights a vertex, the armature, and every clip as
a named animation sampled once a frame, frames 0 .. N-1 as the MD3 files have them (a loop's key N, its frame 0 again,
is left out). The animation of the clip with file suffix "_att" is named "att"; the reference clip's (suffix "") is
"base" (src/model/skinned_mesh.h, ClipName). Axes and units: the exporter's Y-up is the game's (md3.py: x, z, -y), the
engine scales the model (Centrify) as it does an MD3. No texture inside: the game binds
media/textures/<category>/<name>.png as for the MD3 files (UVs stored with v flipped, as there). No material either,
but for a texture whose alpha cuts the mesh out (card hair, plan mpfb-brows-walkers): `alpha_cutoff` writes one
material of alphaMode MASK on every primitive (SkinnedMesh::alphaCutoff).

A rig with more bones than the game's 64 joints (MPFB's 163): `keep` names the bones that move, fold_bones folds the
others (fixed relative to a kept one in every frame) into the mesh and their kept ancestors.

Only what the bones move: shape keys, cloth and rebuilt meshes stay MD3 (docs/modeling.md, Skeletal models).

Usage:
    From a model script (common.export_glb), or MCP / Blender console:
        p = ".../tools/blender/gltf_export.py"; g = {"__file__": p, "__name__": "gltf_export"}
        exec(open(p).read(), g); g["export_glb"](obj, rig, [("rat_walk", "", 24), ...], "media/models/monsters/animals/rat.glb")
"""

import os

import bpy
from mathutils import Matrix


def clip_name(suffix):
    return suffix[1:] if suffix else "base"


def _depth(bone):
    d = 0
    while bone.parent:
        bone, d = bone.parent, d + 1
    return d


def fold_bones(mesh_obj, rig, keep, action):
    """Folds every bone not in keep (an ancestor-closed set) into its nearest kept ancestor, for mesh_obj (a copy): the
    game's joints stay under SkinnedMesh::MAX_JOINTS. A folded bone must hold one pose relative to that ancestor in
    every frame of every clip (fingers curled, toes, face, eyes): its pose at action's frame 0 is baked into the mesh,
    which is then taken as the bind pose, and its weights go to the ancestor. Returns the folded bones' names."""
    keep = set(keep)
    bones = rig.data.bones

    def kept_ancestor(b):
        p = b.parent
        while p is not None and p.name not in keep:
            p = p.parent
        return p

    dropped = sorted((b for b in bones if b.name not in keep), key=_depth)
    rig.animation_data.action = bpy.data.actions[action]
    bpy.context.scene.frame_set(0)
    pose = rig.pose.bones
    rel = {}
    for b in dropped:
        a = kept_ancestor(b)
        rel[b.name] = (pose[a.name].matrix.inverted() if a else Matrix()) @ pose[b.name].matrix
    # Every kept bone at rest, the folded ones at their pose round their kept ancestor at rest.
    rig.animation_data.action = None
    for pb in pose:
        pb.matrix_basis = Matrix()
    bpy.context.view_layer.update()
    for b in dropped:
        a = kept_ancestor(b)
        pose[b.name].matrix = (a.matrix_local if a else Matrix()) @ rel[b.name]
        bpy.context.view_layer.update()
    ev = mesh_obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    me = ev.to_mesh()
    coords = [c for v in me.vertices for c in v.co]
    ev.to_mesh_clear()
    if len(coords) != 3 * len(mesh_obj.data.vertices):
        raise ValueError("the armature changed the vertex count")
    mesh_obj.data.vertices.foreach_set("co", coords)
    mesh_obj.data.update()
    for pb in pose:
        pb.matrix_basis = Matrix()
    # The folded bones' weights to their kept ancestors.
    groups = mesh_obj.vertex_groups
    target = {}
    for b in dropped:
        a = kept_ancestor(b)
        if a is not None and b.name in groups:
            target[groups[b.name].index] = groups.get(a.name) or groups.new(name=a.name)
    for v in mesh_obj.data.vertices:
        for ge in list(v.groups):
            if ge.group in target and ge.weight > 0:
                target[ge.group].add([v.index], ge.weight, "ADD")
    for b in dropped:
        if b.name in groups:
            groups.remove(groups[b.name])
    return [b.name for b in dropped]


def mask_material(path, cutoff, name="cutout"):
    """Rewrites the .glb at path with one material, alphaMode MASK at cutoff, on every primitive; its name "fur": the
    game never turns the normals to the eye (SkinnedMesh::furNormals)."""
    import json
    import struct

    with open(path, "rb") as f:
        data = f.read()
    size, _ = struct.unpack_from("<I4s", data, 12)
    gltf = json.loads(data[20:20 + size])
    rest = data[20 + size:]
    gltf["materials"] = [{"name": name, "alphaMode": "MASK", "alphaCutoff": cutoff, "doubleSided": True}]
    for mesh in gltf["meshes"]:
        for prim in mesh["primitives"]:
            prim["material"] = 0
    text = json.dumps(gltf, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    out = struct.pack("<I4s", len(text), b"JSON") + text + rest
    with open(path, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, 12 + len(out)) + out)


def export_glb(obj, rig, clips, path, keep=None, alpha_cutoff=None, material="cutout"):
    """clips = [(action_name, file_suffix, frame_count)]: each becomes the animation clip_name(suffix), frame_count
    samples from its frame 0. keep: the bones to export as joints (fold_bones folds the others; None: all);
    alpha_cutoff: the texture's alpha cuts the mesh out at it (mask_material). Writes path (into its group folder,
    plan media-groups); returns its size in bytes."""
    import sys
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
    import media_paths
    path = media_paths.placed(path)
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
    deform = {b.name: b.use_deform for b in rig.data.bones}
    try:
        if keep is not None:
            for name in fold_bones(copy, rig, keep, clips[0][0]):
                rig.data.bones[name].use_deform = False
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
            export_def_bones=keep is not None,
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
        for name, on in deform.items():
            rig.data.bones[name].use_deform = on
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
    if alpha_cutoff is not None:
        mask_material(path, alpha_cutoff, material)
    size = os.path.getsize(path)
    print("Exported {} + {} -> {}: {} clips, {} bytes".format(obj.name, rig.name, path, len(clips), size))
    return size
