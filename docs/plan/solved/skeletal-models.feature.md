# Skeletal models: rigged meshes in glTF next to MD3

Status: solved 2026-12-14 (play-tested by the user). Was: implemented 2026-12-14, waiting for the user's play-test. Was: draft 2026-12-14, size L, needs nothing first.

## Idea

Today every animated model is Quake 3 MD3 (vertex animation): each frame stores every vertex again. A skeletal format
stores the mesh once in a T-pose (bind pose) with bone weights, and per frame only the bones' transforms; the GPU
skins the mesh. The models are already built on armatures in Blender (`md3_export.py` bakes the armature to vertices
per frame), so the rigs exist: only the export and the engine side change.

Why now: the village plans (village-walkers, village-npcs, village-animals) want many MPFB humans and animals on screen,
each its own look. With MD3 every look needs every clip baked again; with bones one rig's clips play on any body built
on it.

### Measured (2026-12-14)

* `media/models/`: 252 MD3 files, 244 MB (monsters 175 MB, characters 63 MB).
* Rat: 5836 triangles, 6 clips, 136 frames, 6.4 MB on disk (`md3_stats.py`). `AnimatedModel::Compile` uploads every
  frame as float positions + normals (24 bytes a vertex a frame): about 19 MB of GPU memory for one rat.
* Skeletal, the same rat: the mesh once (~6k vertices × ~40 bytes with 4 joint indices and weights ≈ 0.25 MB) plus
  136 poses × ~40 bones × ~40 bytes ≈ 0.2 MB. Roughly 15× smaller on disk and 40× less GPU memory. (Estimates: check
  them with the first ported model.)

### Benefits

* Disk, GPU memory and load time (plan fast-loading measured the model loads as one of the slow phases).
* One rig, many looks: villagers, the party's own bodies, armour variants share the clips (MPFB's rig, as
  `doll_body.py` and `humanoid_player.py` already do in Blender).
* Smoother motion: bones are interpolated by rotation (quaternion slerp); MD3's straight vertex lerp between frames
  shrinks limbs that swing fast, and the ~14 fps clips show it.
* Attachments: a weapon, a torch or a held item on a hand bone at run time, not baked into each clip.
* Blending clips later (walk into idle, a head turning to look at the party) without new files.

### Costs

* A new loader, a skinning shader path (lit, shadow maps, the model viewer) and per-model bone palettes each frame.
* Normalization (`Centrify`, frame 0 extents in `model_info.cpp`) must read the posed mesh of the reference clip's
  frame 0, not the bind pose.
* Models whose shape is not bone-driven stay MD3: per-frame rebuilt meshes (worm, `md3.py`-written models), verlet
  cloth (mummy strips), props and items without animation.

### Format: research

* **glTF 2.0 (`.glb`)**, recommended. Blender 5 ships the official exporter (Khronos, maintained in Blender);
  `bpy.ops.export_scene.gltf` with `export_animation_mode='ACTIONS'` writes every stashed action as a named animation
  in one file, skins with up to 4 weights a vertex by default. Loader: cgltf (one C header, MIT, like `external/stb`).
  The `.glb` also imports back into Blender for checks, and any glTF viewer opens it. Morph targets are in the format
  too (faces, cloth) if needed later.
* **IQM (Inter-Quake Model)**: binary, made for Quake-style engines, tiny loader, baked poses per frame (fits the
  ~14 fps clips), GPU skinning demo in the kit, public domain. Its Blender exporter is a third-party script
  (lsalzman/iqm, has a `blender-5.0` folder), one person's upkeep. Fallback if glTF's loader turns out too heavy.
* **MD5 (Doom 3)**: text, no maintained Blender 5 exporter. Not considered.

## Plan

* Format: `.glb` (glTF 2.0 binary), one file per model with every clip as a named animation (`move`, `att`, `die`,
  `idle`, `jump`, ... the MD3 suffixes), next to MD3: `ClipFiles` / `model_info` pick `<name>.glb` when it is there,
  else the MD3 files as today. The `ModelState` lists (`MONSTER_CLIPS`, ...) stay; only where a clip comes from changes.
* Vendor `cgltf.h` in `external/` (the same way as stb). Ask the user before the download.
* Loader in `src/model/` (no GL, unit-testable): mesh (positions, normals, UVs, joints, weights), joint hierarchy,
  inverse bind matrices, per clip its sampled bone poses (translation, rotation, scale). Sample on export
  (`export_force_sampling`) at the clip's frame rate so a clip is N poses as MD3 is N frames; the engine plays them
  at the same ~14 fps with slerp between poses.
* Render: a skinned path in `animated_model` (GL 3.3 core): joints and weights as vertex attributes, the bone palette
  as a uniform block (64 joints is enough: MPFB's `game_engine` rig has about 53; check). Same lighting, normal maps,
  metal, tint and shadow maps (`ShadowMaps::capture`) as the MD3 path. The bounding sphere from the reference clip's
  frame 0 posed, with today's `POSE_REACH`.
* Exporter: `tools/blender/gltf_export.py` next to `md3_export.py`: stash each clip's action on the armature, export
  the mesh and armature only, units and axes as the MD3 conventions (`md3.py` docstring), texture stays
  `media/textures/<category>/<name>.png` (not embedded). A `-- --export-glb` switch in the model scripts.
* Tools: `md3_stats.py` (or a `model_stats.py`) reads `.glb` too (bytes, triangles, joints, clips, frames, extents);
  `bin/model-viewer` opens `.glb` (Space cycles its clips); `render_sheet.py` works from the Blender scene as today.
* First port: the rat (`rat.py`, two-bone IK and FK tail baked to keys): compare `.glb` vs MD3 side by side in
  `model-viewer --shot` (same frames, same yaw), bytes on disk and GPU memory, load time in the `[load]` log. Write
  the numbers into this plan. The rat's MD3 files go once the `.glb` matches.
* Then: the MPFB human rig with walk and idle for plan village-walkers (one rig, two bodies to prove the sharing).
  The other monsters move over only when someone touches them; no mass conversion in this plan.
* An attachment point: a named bone (`hand.R`) whose matrix the game can read, for a held item. Only the API and a
  unit test here; using it is a later plan.
* Unit tests (name the plan): the loader on a small test `.glb` (joint count, clip names, frame counts, a vertex
  skinned at a known pose), clip lookup falls back to MD3, normalization from the posed frame 0.
* Docs: modeling.md (format, exporter, which models stay MD3), development.md (media), glossary (bind pose, bone
  palette, skinned model), where-is-x.

## Done (2026-12-14)

* cgltf v1.15 in `external/cgltf/` (the user said yes to the download); `SkinnedMesh` (`src/model/skinned_mesh.*`)
  loads a `.glb`: mesh, joints ordered parent first, inverse bind matrices, every clip sampled at its longest
  channel's keys (one pose a frame). Poses blend by lerp and slerp (`JointMatrices`, `Palette`).
* `LoadClips` takes `<name>.glb` before the MD3 files; clips named by `SkinClipName` (`""` is `base`, `_att` is
  `att`). Normalized by the reference clip's posed frame 0. `bin/tablecheck` checks a `.glb`'s required clips.
* GPU skinning: `render/gl/skin.*` (attributes 4 and 5, a `Bones` uniform block of 64 `mat4`, `uSkinned`) in the lit,
  default and both shadow programs; `SkinnedModel` (`render/skinned_model.*`) holds the buffers, one per model, every
  clip's `AnimatedModel` shares it (`AdoptSkinned`). Shadow casters keep a copy of their palette
  (`ShadowMaps::capture`).
* Exporter `tools/blender/gltf_export.py` (`common.export_glb`): an NLA track per clip, frames 0 .. N-1, the active UV
  layer only (the rat has a second layer, `pattern`: the exporter wrote it as `TEXCOORD_0` and the texture came out
  speckled). Python reader `tools/blender/glb.py`; `md3_stats.py` and `tools/map/render.py` read `.glb`.
* `bin/model-viewer` opens `.glb` (Space cycles its clips, `--clip NAME`). `AnimatedModel::Load` of a `.glb` too.
* The rat ported: `rat.py -- --export` writes `rat.glb`; its six `.md3` files are gone.
* Attachment API: `SkinnedMesh::JointIndex` + `JointMatrices`, unit-tested; nothing uses it yet.
* Unit tests `tests/unit/skinned_mesh_test.cpp` on `tests/unit/data/skin.glb` (`make_glb_fixture.py`).

Measured, the rat (2026-12-14):

| | MD3 (6 files) | `.glb` |
|---|---|---|
| disk | 6.45 MB | 0.59 MB (11x) |
| GPU vertex + index buffers | 18.0 MB | 0.35 MB (52x) |
| `LoadClips` (CPU, warm cache) | 28-41 ms | 5-6 ms |
| frame 0 extents, `referenceTop`, `halfX`, `halfZ` | 0.444 x 0.510 x 2.125; 0.2400, 0.1044, 0.5000 | the same |

`bin/model-viewer --shot` of `base`, `att`, `die` at frames 0, 10, 20 against the MD3 files: 0 to 2 pixels differ.
In the test region the rats look, move and cast shadows as before (`tests/scenarios/solved/skeletal-rat.txt` against the
MD3 baseline).

Left for later: the MPFB human rig with walk and idle (one rig, two bodies sharing clips) belongs with plan
village-walkers, whose villager models were being made at the same time in another task; sharing clips between two
`.glb` bodies needs the clips found by joint name in another file (not done: each `.glb` carries its own clips, the
rat's six about 0.25 MB).

## Play-test

* `bin/model-viewer media/models/monsters/rat.glb`: Space through the clips (base, att, die, jump, climb, idle); they
  look as the MD3 rat's did, the tail and legs move smoothly, no stretched or collapsing vertices.
* `bin/game --play tests/play/skeletal-models.txt`: the test region's rats ahead; they wander, attack and die as
  before, lit and shadowed as other monsters (`K` kills the nearest).
* The numbers above (disk, GPU, load time) are in this plan.
