# Modelling

How a new model gets made. Every model is a Python script in `tools/blender/models/` that builds the mesh, rig,
texture and clips from code: the script is the source. The scripts and models came over from dungeon-crawl (plan engine-bootstrap); how they were built there, and notes per
model: [remodeling.md](remodeling.md) (history, read it for a model's notes only).

## Blender
Always use Blender 5: `/home/gediminas.skucas/Apps/blender-5.2.2-linux-x64/blender`. Run it headless only as
`tools/render.sh BLENDER-ARGS...` (`blender` below means that): one at a time over all worktrees, 4 threads
(`RENDER_THREADS`), niced, so builds keep their cores (plan gate-renders). Never use the system `blender` (5.0.1, not the pinned 5.2.2). The `blender` MCP server needs Blender 5 running with the MCP add-on
started (port 9876). When it runs, use it for all work on models (the user, 2026-12-21): build, look and iterate
there (`exec` the script, `build(bake=False)`, its screenshots), headless only when it is down.

## Steps
1. Reference images in `docs/plan/references/<model>/` (not in git).
2. Copy the closest script (table below): its docstring header (MCP / CLI usage, Blender space, facing, clips,
   textures), `build()`, `export()` and CLI flags. Shared helpers come from `common.py`.
3. Iterate in live Blender (MCP) or headless with `render_sheet.py`; check the motion (`--onion`, `--paths`, `MINZ`,
   `SEAM`, `SLIDE`).
4. `-- --export`, then `md3_stats.py` and `bin/model-viewer` on the files (a new animated model: the skinned `.glb`
   only, [Skeletal models](#skeletal-models); `.md3` for static props and items).
5. Wire it in: a row in `content/tables/monsters.tsv`, `decor.tsv` or `items/<kind>.tsv` (plan data-tables; maps
   place it by its row's id; an item's inventory picture by `tools/item_pictures.py ID`; `bin/tablecheck`), sounds in `media/sounds/<category>/<name>_{wake,att,die}.wav`, a look in the game.
6. A monster with a boss: the boss texture on the same UVs (`--boss-texture`, `<NAME>_TEX=<boss>` in review renders).
7. Notes on the model (clips, frame counts, numbers the engine reads from it) go in the script's docstring, not here;
   add a row to the table below.

## Tools
* `tools/blender/md3.py` - MD3 reader/writer (plain Python, no Blender needed); documents the game's MD3 conventions.
* `tools/blender/md3_import.py` - load a `.md3` into Blender (welded mesh, one shape key per frame, texture from `media/textures/<category>/<name>.png`).
* `tools/blender/md3_export.py` - `export_md3(obj, path, frame_start=None, frame_end=None)`; bakes armature/shape keys per frame.
* `tools/blender/gltf_export.py` - `export_glb(obj, rig, clips, path)`: the skinned `.glb` ([Skeletal models](#skeletal-models));
  a model script calls `common.export_glb(obj, rig, base, CLIPS, category)`.
* `tools/blender/glb.py` - `.glb` reader (plain Python): its clips and frame counts, `posed(clip, frame)` the skinned
  vertices (`tools/map/render.py` takes a monster's box from it).
* `tools/blender/render_sheet.py` - headless review renders and motion checks.
  `blender -b --python tools/blender/render_sheet.py -- <model.py> /tmp/frames "worm_walk@90:0,8" "worm_attack@40#3~0,-0.6,1:9"`
  (spec `action[@yaw][^elevation][#ortho][~x,y,z target]:frames`, frames `all` for the whole clip; camera defaults from the
  model's `REVIEW_VIEW`), tile with `montage`. Motion as images (stills show poses, not timing):
  `--onion` adds `<spec>_onion.png` (the spec's frames over each other, older ones bluer and fainter), `--paths[=bone,...]`
  adds `<spec>_paths.png` (the bone tips' paths over the whole clip, a dot per frame so the spacing shows the speed, the
  first frame dimmed under them; default the deforming leaf bones: feet, hands, tail tip, jaw). A top view (`^89`) shows
  foot placement and sway. Printed per clip: `MINZ` (lowest point per frame: floor penetration), `SEAM` (last frame ->
  frame 0 jump against the median frame step; about 1 for a loop, a die clip is expected high), `SLIDE` (median horizontal
  step of the vertices on the floor per frame; an in-place walk wants an even step, `-` = nothing on the floor), with
  `--intersect` also `INTERSECT` (self-intersecting face pairs per frame; rigid parts overlap by design, so watch the
  jumps, not the baseline).
* `tools/blender/rebake.py` - re-bake a model's textures into a temp dir and check them and its `.md3` files against the
  committed ones (RGB drift, metal share, corner positions, UVs); `--apply` copies only what changed for a reason
  (the metal mask, `--rgb` the colours; changed UVs need `--with-models`), never an `.md3` whose geometry moved.
  `python3 tools/blender/rebake.py tools/blender/models/items.py --only sword --apply`, a boss texture
  `--palette COL_RINGED --stem worm_ringed`, a monster's own `--tex-path camel_spider`.
* `tools/blender/turn_sails.py` - split a whole windmill (`windmill`, `windmill_post`: `village.py`'s export, placed
  nowhere) into `<name>_still` and `<name>_sails`, the sails a whole turn in 48 frames, on the mill's texture (plan
  windmill-sails). Run it after a new `.md3` or `.detail` of the whole mill: `python3 tools/blender/turn_sails.py`
* `tools/blender/normal_maps.py` - bake a building's normal map `<name>_n.png` beside its texture, from its materials'
  `relief()` (`common.py`; plan building-normal-maps); texture and `.md3` untouched:
  `python3 tools/blender/normal_maps.py tools/blender/models/village.py izba`
  A new building needs its map (`tools/media_check.py` fails without): 1. its materials call `common.relief(nt, (height
  output, metres), ...)`, for what the paint shows and the mesh does not (joints, courses, grain; `joints`, `row_steps`,
  `along` help; logs 0.01, brick joints 0.014; `village.py`'s and `order_castle.py`'s materials have it); 2. export
  model and texture, then run the tool; 3. place it on `content/maps/test/test-buildings/` and look at it from 2 m in the
  sun: specks or lumps mean less metres. Changed model or UVs: run the tool again.
* `tools/blender/detail_maps.py` - write a building's detail map `<name>.detail` beside its `.md3` (which tiling picture
  each face shows from close by, in which direction; which faces' backs can be seen, the game culls the others) and, with
  fieldstones, `<name>_e.png` beside its texture (the distance to their joints); plan building-detail-textures; mesh and
  texture untouched, refused when the script no longer makes the committed mesh:
  `python3 tools/blender/detail_maps.py tools/blender/models/village.py izba` (`--no-bake`: without the edges, quick).
  A new building needs its map (`tools/media_check.py` fails without), after the normal map: 1. its materials call
  `common.detail(mat, layer, ...)`, the layers in `common.DETAIL`: brick, tile, plank and shingle give the cell their
  pattern has, so the sharp joints lie on the baked ones; wood runs along the log or board by itself; plain colours get
  theirs by name (`flat_detail` in `village.py`); 2. run the tool; its "no detail" line should name glass, water and
  gold only, its "panes" line count the windows' faces (materials named `pane` or `glass`: they glow at night when the
  building's decor.tsv row has `windows`, plan night-lights); 3. look at it on `content/maps/test/test-buildings/` from 1, 2 and 5 m, in the sun and in the shade.
  Changed model, UVs or texture: run it again. A new material: a picture in `tools/textures/details.py`, its layer in
  `common.DETAIL` and `render/detail.cpp`.
* `tools/black_texels.py` - black faces: the share of each building's surface whose texels are pure black (`make check`
  fails above a small limit). The bake paints a texel only where a face covers its middle, so a UV island under a texel
  wide got none; `common.fill_black` (in `bake_texture`) now gives it its material's mean colour. A building it names was
  baked before that, or not by `common.py`: `rebake.py SCRIPT --only NAME --apply --rgb`. For grain and shade on a thin
  edge: `raised` and `carved` parts (`village.py`), a tag's `BOOST`, a bigger `TEX_SIZE`.
* `tools/blender/md3_stats.py` - frames, triangles, bytes and extents (frame 0, all frames) of exported files; `--diff [REV]`
  compares with the files at a git revision (default `HEAD`): extents change and the largest corner move.
  `python3 tools/blender/md3_stats.py --diff media/models/monsters/bat*.md3` after an `--export`. A `.glb`: bytes,
  triangles, joints, its clips' frames and the base clip's frame 0 extents (no `--diff`).
* `tools/blender/md3_stride.py` - a walk clip's stride (plain Python, no Blender): how far a planted foot goes back in
  one round, the number `MonsterKind::walkStride` takes (plan walk-clip-stride).
  `python3 tools/blender/md3_stride.py media/models/monsters/animals/baboon.md3`
* `docs/plan/references/<model>/` - reference images (photos, concept art) to compare renders against for shape and
  proportions; kept out of git (its `.gitignore`), like `docs/plan/screenshots/`.
* `tools/paper_doll.py` - the paper doll's pictures: runs `paper_doll.py` headless (Cycles, CPU), files the room, the
  figures and fists (`media/textures/doll/`) and the worn items' pictures (cropped to cells, their `doll_offset`
  written to the item tables); `--only sword,figure_3`, `--sheet tmp/doll.png` a contact sheet.
* `tools/weapon_render.py` - a range of weapons in one batch: models, textures, pictures and `doll_offset`, new files into their
  group, then a sheet of them side by side (`tmp/weapon_render.png`): `--skill axe` makes what is missing, `--force` all,
  `--pictures` the pictures only. All 13 weapons' pictures take 14 s, for they need no body; its help says what a new weapon needs first.
  A range has a script of its own (`tools/blender/models/swords.py`, `maces.py`, `daggers.py`, `axes.py`, `staves.py`, `spears.py`), built from the shared parts of `weapon_parts.py`: blades from rows and a
  section (notches, a broken point, waves), guards, pommels, rust, fur.
* `tools/interiors.py` - the buildings' insides behind the building screen: runs `interiors.py` headless (Cycles, CPU) into
  `media/textures/interiors/`; `--only home_baltic`, `--draft DIR` a small quick one (a full one takes 5 to 15 minutes), `--sheet OUT.png` a contact sheet.
* MPFB2 (MakeHuman for Blender, extension `bl_ext.blender_org.mpfb`, CC0 base mesh and targets; installed in
  Blender 5's user extensions, logs in `~/.config/blender/5.2/mpfb`) builds human bodies headless:
  `HumanService.create_human(macro_detail_dict=...)` (the keyword: a positional dict is taken for another argument
  and every human comes out the default) with `TargetService.get_default_macro_info_dict()` changed (gender, age,
  muscle, weight, height, cupsize, firmness, race), `TargetService.load_target(human, path, weight=w)` for more
  targets (`data/targets/`: head shapes, `expression/units/<race>/` faces), `HumanService.add_builtin_rig(human,
  "default")`. The mesh keeps its helpers (eyes, tights, skirt) as vertex groups: select parts by group, never by
  vertex numbers. Asset packs installed (the user, 2026-12-14; CC0 only, from static.makehumancommunity.org/assets/
  assetpacks.html, extracted into `~/.config/blender/5.2/extensions/.user/blender_org/mpfb/data/`): MakeHuman system
  assets (eyes, teeth, eyebrows, eyelashes, proxies), skins01-02, hair01, shirts01, pants01, shoes01, skirts01,
  dress01, bodyparts05 (beards), system clothes and hair materials; added 2026-12-21 (the user's go, for plans
  mpfb-hair, mpfb-brows-walkers): eyebrows01 and eyelashes01 (Mindfront's high-res, CC0), the hair editor (functional,
  CC0: `hair/haireditor/hair.blend`, `fur.blend`, MPFB's curve hair), hair02 (Elvaerwyn's high-poly hair, CC-BY),
  hair03 (CC-BY) and bodyparts06 (beards and moustaches, CC-BY). `create_human` adds none of them by itself. Never
  download another pack without the user. **Licence per asset**: `data/packs/<pack>.json` (asset name -> license,
  author, source); trust it over the pack's name (shoes01 holds one CC-BY). A CC-BY asset may ship only with its
  author in the credits (plan credits).
  **Hair is an asset, not a shell** (design.md [Looks of the peoples](design/setting.md#looks-of-the-peoples), Hair): a human's
  hair, beard, brows and lashes come from these packs. `tools/blender/models/doll_hair.py` (plan mpfb-hair) fits an
  asset by its `.mhclo` (MPFB's own formula: a base mesh triangle and a scaled offset per vertex) straight onto the
  posed body, which keeps the base mesh vertex for vertex: the offsets turn with the head, no rig weights needed. A
  face names its assets in FACES (`villagers.py`'s ROSTER for the people): `hair_asset`, `beard_asset` (a name or a
  list: a beard and a moustache). The material: the texture's luminance (to the power `CONTRAST`, its streaks softer)
  over its mean, times the face's hair colour; rough 0.5, low specular, alpha from the texture, its normal map;
  Cycles `transparent_max_bounces` 32 (`setup_scene`). A tonsure cuts the crown out of a short asset (`drop`). Never
  grow a new hair or beard as a solid shell (`scalp` and `shell` for hair, `beard_objects`: the old way, left only for
  what no asset gives (a bald man's fringe), matte; `scalp` stays for a hood's cloth).
  **Cloth on a woman's head** (`doll_cloth.py`, plan women-headdress): headgear `scarf` (tied at the nape; `tie="chin"`:
  under the chin, a Slavic woman's; `scarf_band=False`: no woven border) and `veil` (over a `wimple` when it names one)
  are thin sheets laid as taut linen lies (hoops through the knot, each the convex hull of the head's section), with
  folds, never grown from the skin; the ears are tucked under (`tuck`). A walker gets a coarse sheet of its own after the
  decimation, the fine one baked onto it, no skin beneath; `tools/headdress_test.py` looks for holes in every shipped one.
  **Age** (`doll_body.lines_of`): from about 52 years on MPFB's age alone looks smooth, so the face takes the `AGED`
  targets and the lines of MakeHuman's old skins (CC0; `paper_doll.skin_lines`); a body's own `lines=` 0 to 1 overrides.
  Hidden hair (under a scarf, veil or hood) names no asset. Brows and lashes (plan mpfb-brows-walkers): Mindfront's
  eyebrows01 and eyelashes01 (CC0), every hair a strand of the mesh, no texture (`doll_hair.material` gives them the
  colour alone): `paper_doll.brow_objects` fits them as the hair, on the posed body, so an expression's `eyebrows-*`
  units move them; `doll_hair.brows_of` picks by sex, age (an old man's unkempt) and the face's `brow` thickness
  (`BROWS`, or the face's `brows=`), `lashes_of` by sex (`lashes=`); the brows the hair's colour times 0.75, the lashes
  times 0.3. The skin paints no brows any more.
  The walkers (`villager.py`) wear the assets as cards, whole (a collapse decimate folds a beard's thin cards away):
  each asset's texture, tinted (`doll_hair.tile`), is a 256 px tile in the top quarter of the walker's 1024 texture
  (the baked body's UVs squeezed below it), its alpha raised until as many texels pass the cutoff as the full texture
  has opaque; the `.glb` gets one material of alphaMode MASK (`gltf_export.mask_material`, cutoff `CARD_ALPHA`), which
  the engine reads as `SkinnedMesh::alphaCutoff`: the model is drawn alpha-tested, its alpha no metal mask. The brows
  and lashes are only baked onto the skin. A walker without asset hair keeps an RGB texture and no material.
  Pick an asset by its `.thumb`, and try it on our heads (its fringe may fall over the face; several hair01 braids
  do): a render of one face with the asset beats the thumbnail. Assets in use (mpfb-hair): short01, short02, short04,
  afro01 (MakeHuman system, CC0), culturalibre_hair_01, _02 (CC0), rehmanpolanski_hair_bun_brown (CC0),
  wdg_scruffy_beard, rehmanpolanski_beard_viking, rehmanpolanski_moustache_viking, grinsegold_beard_sigmund_wip
  (bodyparts05, CC0), mindfront_eyebrows_02, _04, _07, _09 to _13 and mindfront_eyelashes_01, _02 (eyebrows01,
  eyelashes01, by Mindfront, CC0; plan mpfb-brows-walkers); **CC-BY, credits owed**: elvs_braid_bun, elvs_braided_rows (hair02, by Elvaerwyn,
  makehumancommunity.org nodes 2177, 1659), elvs_scruffy_beard1 (bodyparts06, by Elvaerwyn, node 2611; the nykštukai's beard): plan credits lists them.
* `tools/blender/models/common.py` - shared helpers: loft/tube/ellipsoid, chain_weights, Builder, make_material,
  finish_mesh, uv_unwrap, bake_texture, metal, export_files. Model scripts import it (with `importlib.reload` for live iteration).
* Rebuild all game files of a model: `blender -b --python tools/blender/models/<name>.py -- --export`
  (writes `media/models/<category>/<name>{,_att,_die,...}.md3`, `media/textures/<category>/<name>.png`, saves `tools/blender/models/<name>.blend`;
  the rig-less `lotus.py`, `rings.py` and `trees.py` save none).
  In live Blender (MCP): `exec(open(p).read(), g); g["build"](bake=False)` for quick iteration.
* `bin/model-viewer <file.md3|file.glb> [seconds] [options]` (`make model-viewer`, or `make run-model-viewer ARGS="..."`) - check exported files in the real engine.
  Space cycles the model's clips (a `.glb`'s animations; `--clip att` starts on one), T its textures (always lit as in the game, a light in front), + / - change the loop speed, left-drag turns the model, Escape quits. Screenshots in the game's renderer (texture
  filtering, int16 steps, `Centrify`, lighting), headless: `xvfb-run -a -s "-screen 0 1280x1024x24" bin/model-viewer
  media/models/monsters/animals/rat.glb --clip att --shot /tmp/shots --frames 0,6,12 --yaw 90 --texture rat_giant --size 480x480`
  writes `<stem>_<frame>.png` (a `.glb`: `<stem>_<clip>_<frame>.png`) and exits (`--frames` default all; `--pitch`; `--background r,g,b` the clear colour;
  `--texture` also takes any texture of the model's category, e.g. a potion's on the shared flask; `--shot` opens the
  window on X11, so it stays on Xvfb under a Wayland desktop). `tools/item_pictures.py` renders the items' inventory
  pictures this way (plan data-tables). The model in a map, among the
  others: a scenario that stands next to it and takes a `shot` ([testing.md](testing.md#scenario-tests)).

## Format and engine conventions
* **Main rule: even detail** (the user, 2027-01-02): the parts of a model have their detail in the same ballpark, never a very
  fine part beside a crude one (a card beard of thousands of triangles over a hand of 20). Hair may have about 3 times the
  triangles of the rest of the body, not more. Out of balance: make the crude part finer. Look at the whole model and close
  up at each part before the export.
* **Polygon budget of a person** (walkers, guards; the user, 2027-01-02): a soft target of about 12,000 triangles for the
  whole model as exported, with the hair cards, hands, gear and props; go over it where the look needs it. Above 50,000:
  a warning, ask the user. No hard limit. Never thin an existing model to meet it: girl_1 has 45,700 and the user sees no
  lag. Neither the format nor the engine sets a number (`.glb`, 32-bit indices).
* Models are Quake 3 MD3 (binary, int16 positions, 16-bit normals in every frame, <= 4096 verts per surface,
  exporter splits surfaces). Game space Y-up, counter-clockwise triangles, each file scaled to fill the int16 range
  (header name holds `;unit=`, which the loader applies so all files of a model share real units). Loader: `Md3Mesh::Load` in `src/model/md3_mesh.cpp`.
* Blender space: Z-up. The models face the way their dungeon-crawl `rotA` turned them: the baboon (180) faces +Y, worm (0)
  faces -Y (the scripts' docstrings say which). The monster table (plan data-tables) gets a facing column for it.
* The engine normalizes a monster by its reference clip's frame 0 (the walk-slot file `<name>.md3`; `_idle` for the mimics, `AMBUSH_CLIPS`, `AMBUSH_HOP_CLIPS`): largest dimension -> 1, centred in x/z,
  min Y on the floor (`Centrify`); the attack and die files get the same transform (`Normalize`, `LoadClips` in `src/model/model_info.cpp`),
  so their frame 0 may differ. Keeping frame 0 the same pose in all three files still gives the smoothest switches.
  Single-file models (items, props) are centred on their own frame 0.
* Animation states (`ModelState`): Idle, Move, Attack, Die, Jump, Climb, Rise, AttackRanged, Crouch, CrouchWalk, CrouchDown, one file per clip. The file list (`ClipFiles` in
  `src/model/model_info.h`) names each file's suffix and whether it loops; its first file is the reference: required, normalizes all
  clips and stands in for a missing optional clip. The lists (`MONSTER_CLIPS`, `COILED_CLIPS`, ...) are dungeon-crawl's; a monster's list comes from its table row.
  `MONSTER_CLIPS`: `<name>.md3` Move, `_att` Attack, `_die` Die, optional `_idle` Idle, optional `_jump` Jump (plays once), optional `_climb` Climb.
  `PLAYER_CLIPS`: `<name>.md3` Idle, `_walk` Move, `_die`, optional `_jump`, `_climb`, `_crouch`, `_crouch_walk`, `_crouch_down`, `_drag`, `_drag_pull`, `_drag_push`, `_drag_down`.
* `model-viewer` looks in `media/textures/<category>/` (the model's sub-directory under `media/models/`) for `<stem>.png`, then the
  base model's `<base>.png` (`baboon_att` -> `baboon`; the base is the shortest `_` cut with its own `.md3`), then the
  variants `<base>_*.png` (`cobra_giant`), which T cycles through.
* Monsters need three files: `<name>.md3` move (loops), `<name>_att.md3` attack (loops), `<name>_die.md3` die (plays once, holds last frame),
  plus an optional `<name>_idle.md3` (loops; the bat hanging on the ceiling, a standing rat sniffing). Without it the move
  clip stands in and the monster walks on the spot, so every monster has one (`tests/unit/model_info_test.cpp`).
  The mimic (`AMBUSH_CLIPS`) requires `_idle` (the closed chest) and uses it as the reference clip; the cursed mimic
  (`AMBUSH_HOP_CLIPS`, files `mimic_cursed*`) the same, its move clip a hop, plus an optional `_jump`.
  Optional `<name>_jump.md3` (plays once, holds the last frame; the giant rat's, cursed mimic's and baboon king's leap) and `media/sounds/<category>/<name>_jump.wav`.
  Optional `<name>_climb.md3` (loops, back to the camera; rat, scorpion, baboon, baboon king, camel spider).
  The cobra (`COILED_CLIPS`) and the blue lotus (`FLOATING_CLIPS`) require `_idle` and `_rise` (`ModelState::Rise`, plays once:
  the wake clip; its last frame is walk frame 0).
  The sand burrowers (`SAND_BURROWER_CLIPS`, `MonsterKind::sandBurrow`: the sand worms) have an optional `_rise` (bursting
  out of the sand, played backwards to dive).
  A ranged attack: the cobra (`COILED_CLIPS`) and the baboon (`THROWER_CLIPS`, `RangedRules::ownClip`) have their own `_att_ranged` (plays once). Sound `media/sounds/<category>/<name>_att_ranged.wav`.
* Any frame count per file; the engine plays ~14 fps. Loops: key frame N = frame 0, export 0..N-1.
* Textures: PNG (`bake_texture` in `common.py` saves with Blender `file_format="PNG"`, RGB), 1024x1024 for monsters and the player (the chest mimics 1024x512; the lotus 512x512).
  Loaded by `Texture::LoadPNG` (`src/render/textures.cpp`, stb_image); an alpha channel is kept if present, rows are flipped so UV v=0 is the image bottom.
* Metal (plan metallic-shading): a palette colour wrapped in `common.metal((r, g, b)[, strength])` is metal. `make_material`
  keeps the strengths on the material, `bake_texture` bakes them in a second pass and writes them to the alpha
  (255 matte, 255 - 255 x strength metal; the texture is RGBA then, RGB without metal). The game's shader shines it
  (`uMetalMask`, set by `AnimatedModel::Show`): less diffuse, a Blinn-Phong highlight per light tinted by the colour.
  So a model's alpha is never see-through: a model draw's alpha is its colour's.
  A script's own node material (not `make_material`): build it again on `common.metal_palette(palette)` (each colour
  its strength in grey) and name that material in the first one's `"metal_mask_material"`.
  A lit bake (`mechanism.py`'s `bake_lit`) saves through `save_texture` with `bake_metal_mask` too.
  Metal so far: gold, bronze and the blades of `items.py`, the ring bands (`rings.py`), gold, bronze and the polished
  mirror of `mechanism.py`, the potions' glass shells (`items.py` `glass_shell`, 0.8: the faint shine), the scorpion queen (`scorpion.py` `COL_QUEEN`,
  the carapace at 0.6).
  Re-bake with `tools/blender/rebake.py` (Tools), not a plain `--export`: Cycles adds a little noise, and `uv_unwrap`
  may lay the UVs out anew since the last export (then the `.md3` must go with its new texture).
* Engine side: `src/model/md3_mesh.cpp` (MD3 loader), `src/model/model_info.cpp` (clip files, normalization), `src/render/animated_model.cpp` (drawing), `src/render/textures.cpp` (PNG textures).
* Lighting: `src/render/lighting.cpp` (GLSL per-pixel point lights over an ambient, normal maps, metal, shadows). Built for dungeon-crawl's dark tombs; outdoor
  daylight needs a sun (plan outdoor-lighting).

## Model scripts
Start from the one closest to the new model. Details per model: its docstring and [remodeling.md](remodeling.md).

| Script | Builds | Technique to copy |
|---|---|---|
| `worm.py` | worm, ringed worm | surface of revolution, spine posed from a curve, hinged jaws |
| `cobra.py` | cobra, giant cobra, red cobra | tube along a spine chain posed by heading / elevation / roll, ranged clip |
| `animal_set.py`, `animal_coat.py` | wolf, cow (plan cows-from-set), bull (plan bull: the crest and the dewlap by `puff`), laika, village spitz, donkey (plan animal-models), horse and horse_harnessed (plan town-horses), deer, stag and fox (plan forest-wildlife) | from a ready-made set, [Animals from the set](#animals-from-the-set): cage fattened and subdivided, fur cards, the coat painted hair by hair |
| `farm_animals.py` | goat (plan village-animals); the old bear (plan promotion-quests: shaggy, claws, rears up to strike) | one quadruped build per `SPECS` row: three-segment legs (the cannon upright, two-bone IK above it), the body's back and belly lines, the parts' soft ones voxel-remeshed into one smoothed, decimated skin (`organic`: weights from the parts, materials by nearest face), thin parts (ears, horns, hooves, tail) kept as built, one bake (`finish`, `bake_from`) |
| `birds.py` | hen, hooded crow, sparrow (plan village-animals) | `farm_animals.py`'s organic skin and helpers on a bird: folded wing plates that turn level and flap (fly clip), a teardrop body, a hop for the sparrow |
| `rat.py` | rat, giant rat | quadruped: one loft over bones, trot with two-bone IK, FK tail on the floor, jump, climb |
| `scorpion.py` | scorpion, giant, queen | eight legs, FK tail blended between poses, climb |
| `camel_spider.py` | camel spider, Mother of Webs, tiny spider | `scorpion.py`'s legs and palps (IK), sawing chelicerae on hinged jaws, cone bristles, idle clip, climb |
| `baboon.py` | baboon, baboon king (`--boss`: reshaped, own files) | `rat.py` style quadruped (loft over bones, two-bone IK legs, FK tail, climb) with world-point hand targets (rearing, raised hands), a mane loft with flat locks, a prop bone scaled to zero (the coal); ranged clip `--measure` |
| `bat.py` | bat, giant, vampire | flying: FK deformation matrices, membrane grids, hanging idle |
| `mimic.py` | mimic, cursed mimic | ambush monster built on an item's mesh (`items.build_chest`); `--cursed`: own move (hop) and jump clips, the texture recoloured by colour class |
| `egg_cluster.py` | egg cluster | rooted monster, a rigid bone per part |
| `lotus.py` | blue lotus | no rig: every frame rebuilt from pose numbers, written with `md3.py` |
| `plant.py` | plant | static monster, FK chains, poses eased off the floor by bisection |
| `paper_doll.py` | the character screen's paper doll (plan inventory-screen): a figure per portrait on its MPFB body (`doll_body.py`), the worn items fitted on the envelope, the room; rendered, not exported (`tools/paper_doll.py` runs it and files the layers) | clothes from MPFB's tights and skirt helpers (`cloth_region`), hair and beards grown from the head above a hairline (`scalp`, `beard_objects`; the old way: hair becomes MPFB asset cards, plan mpfb-hair), armour lofted on the envelope's measured trunk (`TRUNK`, `ring`), one camera, layers with holdouts |
| `doll_body.py` | the paper doll's human bodies (MPFB2): a reference rig in the doll's pose, each portrait's MPFB human (`MACROS`) posed by it, the envelope | MPFB from script (below), shared limbs lerped to the reference, `region` (a body part by its vertex groups, grown, its edges smoothed) |
| `portrait_bust.py` | the party's portraits (plan portraits): each doll figure's head and shoulders with an expression or as an idle frame (plan living-portraits: `--looks idle`, a blink, a turned head, a yawn; the camera stays where the neutral face put it); `tools/portraits.py` runs it and finishes the pictures; `--npcs` the village's people (`villagers.py`), neutral only (`python3 tools/portraits.py --npcs [--only id,...]`: `media/textures/npcs/<id>.png`, plan village-npcs) | MPFB expression targets (`LOOKS`, `IDLE`), the head tilted and turned by the rig's neck (`tilt_head`; MPFB has no gaze units, so a glance turns the head; its garments cut by the neutral head: `CUT_BY`), one framing |
| `villagers.py` | the village's people (plans village-npcs, village-walkers): per id the MPFB macros, the look (as `FACES`), the real height, walker or not | plain data, no Blender: the one source of the NPC portraits and the walkers' models |
| `doll_strands.py` | short hair and beards hair by hair (plan family-easter-egg): a face's `strands` | the portrait shows the blades; a walker has them baked onto a shell (`villager.strand_caps`) |
| `villager.py` | the walkers (plan village-walkers): `media/models/villagers/<model>.glb` (named for the look, `villagers.py`'s `model`: `old_man_1`, so people can share one; skinned, plan skeletal-models: clips `base` the walk, the reference, `idle`, and the fight's `att` and `die`, a guard's also `att_ranged` (plan village-guards: `guard="fur"` in the ROSTER gives him the fur, the bow and an axe on its own bone, `AXE_BONE`: at the belt, in the hand in `att`; `"leitis"` and `"order"`: mail, a surcoat with a sign, a shield, a spear on that bone; a metal part is baked with Metallic 0, else it comes out black); the other grown villagers a knife in a sheath, in the hand in `att`, `unarmed=True` none (plan villager-hands); 56 of MPFB's 163 bones as joints, `KEEP_BONES` and the right hand's, the rest folded), one 1024 texture; `--all --export` (`--export-glb`: no bake, but the UVs come out new: bake with it) | an MPFB human with its own default rig at rest dressed by `paper_doll.py`'s parts (`WalkerBody` stands in for `doll_body.Bodies`), skinned by the regions' MPFB vertices (else the nearest), decimated part by part (`PART_TRIS`; the face less), baked selected-to-active (what is held or hung apart from the body); clips keyed in Python: a two-bone leg solve, feet pivoting on heel and toe, pelvis bob and sway |
| `bog_dead.py` | the bog's dead (plan bog-dead): drowned man, bog walker, bog ghost | `villager.py`'s MPFB body, weights and bake with torn rags (a region dropped by noise), moss, weed ribbons and roots added after the decimate; clips from pose dicts mixed by `blend`; the `rise` clip; review with `BOG=<id>` and `render_sheet.py` |
| `nykstukai.py` | the nykštukai (plan nykstukai): digger, fighter, wire-smith, one `.glb` with three textures | an MPFB body bent into another build before its rig is fitted (`warped`: short legs, broad trunk, big head); the gear of every tier in the mesh, each set in its own rectangle of the UVs, cut away by a texture that leaves it clear; tools held along the fist (`Poser.grip`, `wr`, `wl`); caps laid on the skull by rays (`cap`); each part decimated on its own; review with `NYK=<tier>` and `render_sheet.py` |
| `outlaws.py` | the bandits and the thieves (plan bandits-thieves) and the devil worshippers (plan saturn-signs): three `.glb`, three textures each | `nykstukai.py`'s `build` with a `KIND` of one's own (looks, gear, poses) on a man's body: another family of people is such a table; a cape on a bone that hangs (`CAPE_BONE`), hoods, straps laid on the trunk, `draw_bow` and `fling` made from any stance; review with `OUTLAW=<family> NYK=<tier>` and `render_sheet.py` |
| `proving_grounds.py` | the fire proving grounds' decor (plan fire-proving-grounds): dry roots and what a Fire Bolt leaves of them, fire bowl, fire keeper's post, the Proof's stone, the Proof of fire (and its inventory picture) | headless with `-- --export` |
| `mine.py` | the old mine's decor (plan vilkakalnis-mine): the shut gate, the draw-bench, the black stone's husk, the clues as they lie (black wire, black cube, tally) and their inventory pictures | `proving_grounds.py`'s materials and build; headless with `-- --export` |
| `chests.py` | the dungeons' chest, shut and open (plan dungeon-chests) | `proving_grounds.py`'s materials and build; both share one box in decor.tsv; headless with `-- --export` |
| `traps.py` | a floor trap's stone plate, the crack round a secret door (plan traps-secret-doors) | 1.04 m; 1.6 x 2.1 m, hung on the wall; headless with `-- --export` |
| `items.py` | weapons, missiles, potions, chest, amulets | static items in metres; bow draw and chest opening frames from shape keys |
| `rings.py` | ring band and gem (all 18 rings) | two models from one origin, the second drawn see-through over the first (`Item::loadPart`); a texture per metal, the gem baked pale and tinted by the engine |
| `containers.py` | treasure containers: coffer, basket, sealed jar, offering table, linen bundle | items in metres, the opening clip as shape keys: rigid parts moved per frame (lids, shards), a cloth surface |
| `decor.py` | corridor props and the helpers the other scripts use (`box`, `prism`, `rod`, `rock`, `bake_lit`) | static, tile units, lighting baked in |
| `map_items.py` | apple, dried, smoked and salted fish (pictures alone), the lucky horseshoe (picture and decor) (plan map-items) | `mine.py`'s picture, `proving_grounds.py`'s build; headless with `-- --export` |
| `trees.py` | outdoor trees: oak (`tree_oak`), pine (`tree_pine`), apple tree and its apples apart (`tree_apple`, `tree_apple_fruit`, plan map-items) in `decor/` | static decor in metres at file scale (not normalized), origin at the trunk base; noise-displaced crown blobs, a revolved jagged tier per bough layer; noise node materials in object space |
| `flora.py` | forest and bog flora (plan forest-flora): old oak, birch, spruce, linden, dead tree (`tree_*`), the young birch of old fields (`tree_birch_young`, plan vilkakalnis-region), `reeds`, `bush_hazel`, `fern`, `roots_hanging` (plan bog-cave: from a cave's ceiling, its origin there) in `decor/` | `trees.py`'s technique and helpers; noise pushed through the trunk (`gnarl`), flat ribbon tubes for blades and fronds, a height factor in the materials (birch foot, moss, dry reed tips) |
| `forage.py` | forage plants and their reagents (plan foraging): `plant_chanterelle`, `plant_fly_agaric`, `plant_bilberry`, `plant_lingonberry`, `plant_st_johns_wort`, `plant_wormwood`, `plant_linden_blossom` in `decor/`; the items `chanterelle`, `fly_agaric`, `bilberry`, `lingonberry`, `st_johns_wort`, `wormwood`, `linden_blossom` in `items/` | `flora.py`'s structure at a mushroom's scale: revolved caps (wavy rims, raised spots), cheap leaf whorls (a flat star per whorl) for foliage, berry heaps, tied bunches; flat items laid diagonally for the inventory's view from above |
| `village.py` | village buildings and decor (plan village-buildings): log houses (`log_house`, `_small`, `_shingle`, `_elder`), `smithy`, `tavern`, `granary`, `barn`, `well_sweep`, `altar`, `pier`, `palisade`, `palisade_gate`, `haystack` in `decor/`; a timber castle's (plan duke-castle): `castle_gate`, `castle_tower`; the bajoras' hall `chief_hall` (plan pagan-chief); the plank door in the rock (plan cave-doors): `cave_door`, `cellar_door`; the other peoples' (plan peoples-houses): `timber_frame_house`, `izba`, `wooden_church`; the magic guilds (plans magic-guilds, guild-houses): `guild_fire`, `guild_air`, `guild_water`, `guild_earth`, `guild_body`, `guild_spirit`, `guild_mind` (`sheet` hanging cloth, `school_sign` a school's sign, `roofed_pole`) (`raised` and `carved` parts: unwrapped pressed flat, front and edges one island, or edges under a texel wide get one plain colour); `cart_broken`, `bell_broken` (plan promotion-quests) | `field.py`'s static decor in metres; part builders (log walls with cut openings, a gable roof with wind boards and horse heads, frames, shutters) from `slab` (a box on any axes, a bumped top) and `extrude` (a flat polygon); an angular rock (`crag`: a blob cut flat by random planes); wood grain, plank seams (Wave bands) and shingle rows (Brick) by the axis a part runs along |
| `ruins.py` | what a fire left 35 years ago (plan vilkakalnis-region): `hall_ruin`, `house_ruin`, `house_ruin_low`, `palisade_burnt`, `palisade_burnt_low`, `gate_burnt` in `decor/buildings/`; the strangers' `camp_fire_old`, `belt_foreign` in `decor/village/` | `village.py`'s helpers; charred logs, moss pads on what lies; the scene is reset before each group (a second build in one Blender crashed in the unwrap); headless with `-- --export` |
| `town_props.py` | the towns' props (plan town-props; fences and the horse rail: belozersk-town-life): `market_stall_{cloth,food,wares}`, `market_table`, fourteen `sign_*`, `boat`, `river_boat`, `trade_scales`, `net_rack`, `woodpile`; plan medvegalis-fort-life: `spear_rack`, `horn_post`, `bench`, `amber_table`, `iron_heap`, `charcoal_pile`; plan ritterburg-quarters: `market_cross`, `hide_rack`, `market_table_eggs` in `decor/village/` | `village.py`'s helpers and materials; the models of a sheet share one 1024 texture (`town_signs`, `town_market`, `town_boats`, `town_yard`, `hill_fort`, `town_fences`, `town_order`): built as one mesh, unwrapped and baked once, then picked apart (`pick`), a sign's post and a stall's frame on the same texels; export a whole sheet, its UVs change together |
| `folded_tent.py` | the folded tent's item picture (plan fort-steward) |
| `order_church.py` | the Order's brick church `stone_church` (plan stone-church) | `village.py`'s parts; brick courses along the "pattern" uv in metres (`wall`, `solid`), a stepped gable with niches (`stepped_gable`), only the faces that show, a 2048 texture |
| `kremlin.py` | the Slavic kremlin (plan slavic-kremlin): `kremlin_wall`, `kremlin_tower`, `kremlin_gate`, `kremlin_terem`, `kremlin_church` in `decor/` | `village.py`'s materials, log parts, bake and export on its own models; a rampart in stretches that butt end to end, corners on a round mound of the same profile (its docstring: how the pieces join); tent roofs, `barrel` (bochka), `onion` |
| `outbuildings.py` | the Germanic and Slavic towns' outbuildings and second houses (plan peoples-outbuildings): `stable_germanic`, `barn_germanic`, `storehouse_germanic`, `timber_frame_cottage`, `merchant_house`, `stable_slavic`, `ambar`, `izba_long` in `decor/buildings/` | `village.py`'s and `order_church.py`'s materials and parts, bake and export on its own models; walls as single faces (`panel`), a bay to look into (`stalls`), a gable across a roof (`cross_gable`), a `hoist` |
| `order_castle.py` | the Order's red-brick castle (plan order-castle): `order_wall`, `order_wall_short`, `order_tower`, `order_gate`, `order_convent` in `decor/`; how the pieces join: its docstring | `village.py`'s helpers; real brick courses by pattern uvs in the model's metres (`metric`), the diaper of burnt headers (`brick_material`), blind arches (`niche`), stepped gables, corbels, the Order's mark on a shield; textures of 2048 for the big ones (`TEX_SIZE`) |
| `duke_castle.py` | the duke's castle of stone and brick (plan duke-stone-castle): `duke_gate`, `duke_tower`, `duke_hall`, `duke_house` in `decor/buildings/`; how the pieces join: its docstring | `order_castle.py`'s parts, bricks (`brick_material` with other colours), build (`build_kit`) and CLI; round walls (`drum`) and roofs (`cone`), a part turned round a tower (`spin`), glazed roofs in two colours (`glazed_material`), the duke's sign (`sign`) and banners |
| `plots.py` | what stands on a building plot besides its building (plan map-stages): `plot_ruin`, `plot_scaffold`, `plot_burnt` in `decor/buildings/` | `village.py`'s parts, bake and export on its own models; its logs in other colours (`wood_as`) |
| `fort_church.py` | the church of Vilkakalnis (plan fort-church): `fort_church`, bare, `fort_church_scaffold`, in `decor/buildings/`; `BELL`, `RIDGE`, `SIGN`: where plan fort-temple's signs go | `village.py`'s parts, bake and export; `order_church.py`'s walls, `plots.py`'s fresh wood |
| `looks.py` | the houses' looks (plan house-looks): the same models with other materials by a part's material and tag (fresh and weathered wood, new roofs, fresh and flaked paint, stained plaster), another picture each | not a model: `python3 tools/blender/rebake.py --look NAME,... --apply` bakes them (half a minute each), after a check that the mesh is still the committed `.md3`'s |
| `interiors.py` | the buildings' insides (plans building-screen, building-pictures): a scene a function (`SCENES`), the homes here, more in `interior_trades.py` and `interior_halls.py`; materials and small parts in `interior_parts.py`; rooms of the three peoples, stoves, forges, wares, arms, rune stones, and the game's own models and beasts (`model`, `animal`) in `interior_props.py`; `tools/interiors.py` runs it | not exported: a picture rendered in Cycles, 1920 x 1080 |
| `ui_icons.py` | the UI's icons (plan talk-tile-icons): the gold coin, the sealed scroll; `tools/ui_icons.py` runs it and finishes the pictures | not exported: a small scene rendered orthographic in Cycles on a transparent background |
| `rune_stones.py` | the rune stones' inventory pictures (plan rune-stone-looks): one stone per rank, the school's symbol and the rank's signs painted and sunk into its face from a mask; `tools/rune_stones.py` paints the masks, runs it and finishes the pictures (`--sheet`: all 25 side by side) | not exported: the stage of `item_stage.py` (empty scene, light, orthographic camera, Cycles on a transparent background), shared with the books (`spell_books.py`) |
| `spell_scrolls.py` | the spell scrolls' inventory pictures (plan spell-scroll-looks): one sheet wound round X (a spiral, its loose edge lifting), the rank's rods, ribbon and seal rim or case, the school's touch in the parchment; the seal's symbol pressed in from a mask; `tools/spell_scrolls.py` paints the masks, runs it in one batch and finishes the pictures, 128 x 64 (`--sheet`: all 24) | not exported: the stage of `item_stage.py` |
| `rune_sticks.py` | the rune sticks' inventory pictures (plan rune-stick-looks): a stick of rings round a bent axis, the school's wood and shape (`WOODS`: twist, bend, knots, char, the spirit's bird), the rank's finish and end rings (`FINISH`), the face cut flat with the symbol and the stone's signs painted and cut in from a mask (its UV); `tools/rune_sticks.py` paints the masks, runs it in one batch and finishes the pictures, 64 x 128 (`--sheet`: all 20) | not exported: the stage of `item_stage.py` |
| `spell_books.py` | the spell books' inventory pictures (plan spell-book-looks): a closed book, the leather in the school's colour, the rank in the binding (spine bands, corners, clasps, a gold frame with amber), the cover's symbol and tooled lines painted and pressed in from a mask; `tools/spell_books.py` paints the masks, runs it and finishes the pictures (`--sheet`: all 24, the rune stones beside) | not exported: the stage of `item_stage.py` |
| `ladder.py` | ladder pieces | stackable pieces in tile units |
| `mechanism.py` | key, gate, lever, rock, crack, dart trap (pressure plate, dart holes), wall spikes and their slots, fire vent, sun disc, mirror (stand, mirror, pointer), ring platform, its housing and ring | static, one texture per lock colour |

A building in another colour (plan order-town): a decor row with the same model and a `texture` `<model>_<colour>`; it shares the
model's normal map, edges and detail map. `tools/textures/house_colours.py` tints the timber-framed house's plaster and tiles.

Generated textures (no model), in `tools/textures/`: `surfaces.py` (also the surfaces' normal maps `<name>_n.png`,
plan surface-normal-maps), `terrain.py` (the regions' surface kinds), `ui.py` (the UI skins' panels, fields, bands,
condition icons; plan party-ui), `spells.py` (spell icons, school pictures, the spellbook page),
`letters.py` (readable letters and the prayer book; plans invitation-letter, letters-runes), `runes.py` (the rune
signs' atlas, the rune staff and painted cloth; plan letters-runes) and `title.sh` (the main menu's still, a headless shot; plan
main-menu). Once written, their PNGs are the source (repainted by hand); run one again only to start a picture over.

## A new NPC's portrait
The rules: [design/people.md](design/people.md#portraits). In the person's `villagers.py` row, beside the macros and the look:

| Key | Use |
|---|---|
| `pose=dict(yaw=, pitch=, tilt=, gaze=1)` | the head's turn, other values than the neighbours' |
| `soft=True, room=1.1` | soft light, air above the hair |
| face `scene` | `"tavern_baltic"` (an interior), `"doll/room"`, `"scenes/lake"`; or `dict(name=, at=(x, y), size=, light=, blur=)` for another crop; `light` 0.3 to 0.42 |
| face `pupil=True` | a pupil and no grey gleam on the iris; `iris`, `glint`, `part` finer |
| face `skin_asset`, `skin_mix` | MPFB's photo skin over the painted tone: pores, lids, nostrils |
| face `philtrum`, `folds` | the groove under the nose (0.3 to 0.55), the smile folds (they age: 0 to 0.05) |
| face `brow_hair`, `lip`, `lip_tint`, `blush`, `lashes` | brows of another colour than the hair, lips, a child's cheeks, no lashes for a child |
| face `strands` | a short haircut or beard no MPFB asset has (`doll_strands.py`) |
| `baked=dict(skin=, hair=)` | the walker's lighter colours with `strands`: the bake darkens them |

Try: `python3 tools/portraits.py --npcs --only ID --samples 8 --no-write --sheet tmp/npc.png`; done: without `--samples`, `--no-write`. A new
outdoor scene: a scenario script with `shot` at the place, the party bar cut off (the upper 566 of 720 rows), saved to `media/textures/scenes/`.

## A real person's face
How the family by the lake was made (plan family-easter-egg). A face reads as "the same kind of person", close relatives may
know it; nobody else names it unprompted. Settle that with the user first.

Setup, once (a venv, git-ignored; the system has none of these packages): `python3 -m venv tmp/facetools/venv`, its `pip install mediapipe dlib
scipy pillow`, and into `tmp/facetools/models/`: mediapipe's `face_landmarker.task`, dlib's
`shape_predictor_5_face_landmarks.dat` and `dlib_face_recognition_resnet_model_v1.dat`.

1. **Photos.** Three or more, the face 300 pixels or larger, level, calm, near to frontal, of the same age, taken from 1.5 m or more: a selfie
   swells the nose and the lower face. They stay out of git and on this machine, and are never a texture.
2. **Row.** In `villagers.py`, the macros first. MPFB's age is not linear: 0.1875 is 10 to 11 years, 0.5 is 25; 12 years are
   0.23. A wrong age spoils a face more than any slider.
3. **Fit.** `tools/face_fit.py sheet FACE.json` (the crops right?), then `fit` (about 40 s a round, 2 or 3 rounds), then `score`. Look at
   `tmp/faces/ID/sheet.png`; copy the targets into the row only if the face is better to the eye.
4. **Skin, hair, eyes.** As [above](#a-new-npcs-portrait). Without the philtrum a face looks too long. A child: `young_caucasian_female` at
   `skin_mix` 0.5 (a man's skin ages it), `lashes=False`, `blush`, `iris` 0.9.
5. **Judge.** The user decides; the recogniser's number only tells two tries apart.
6. **Walker.** `villager.py --export`, then look at it in the game in daylight.

What failed: freeing the vertices beyond the sliders (lumps), pushing sliders by hand until the feature "shows" (a caricature), fitting a
turned photo directly (depth and width trade places), smile folds (they age), `ModeFilter` on a child (`dabs=1` turns it off).

## Skeletal models

Rule (2026-12-15): every new animated model is a skinned `.glb`, never MD3. Plan skeletal-models: a rigged model
ships as one skinned `.glb` (glTF 2.0 binary) instead of an `.md3` file per clip. The mesh is stored once in its bind pose with up to 4 bone weights a vertex, and every clip as the bones' poses,
one a frame (frames 0 .. N-1, as the MD3 files have them); the GPU skins the mesh (`render/gl/skin.h`) and slerps the
bones between frames. The rat measured (2026-12-14): 6.45 MB of MD3 on disk -> 0.59 MB, 18.0 MB of vertex buffers ->
0.35 MB, `LoadClips` 28-41 ms -> 5-6 ms; the pictures and the hitbox extents the same.

* Export: `common.export_glb(obj, rig, base, CLIPS, category)` (`tools/blender/gltf_export.py`, Blender's own glTF
  exporter) writes `media/models/<category>/<base>.glb`, every `(action, suffix, frames)` of `CLIPS` an animation
  named by its suffix without the `_` (`att`, `die`, `att_ranged`), the reference clip's (suffix "") `base`. The
  active UV layer only, no material: the texture stays `media/textures/<category>/<name>.png`. `rat.py -- --export`
  writes it (`--export-glb` without baking the textures).
* The game: `LoadClips` takes `<name>.glb` before the MD3 files, its clips by those names (`SkinClipName`); a
  required clip missing is an error, as a missing file is (`bin/tablecheck` checks them). The model is normalized by
  the reference clip's posed frame 0 (`SkinnedMesh::Centrify`), the same numbers as the MD3 rat's.
* Limits: at most 64 joints (`SkinnedMesh::MAX_JOINTS`; MPFB's `game_engine` rig has about 53), 4 weights a vertex,
  joints with translation, rotation and scale (no matrices). One mesh node with a skin; its triangle primitives.
* Attachments: `SkinnedMesh::JointMatrices` gives every joint's matrix of a pose, `JointIndex("hand.R")` picks one: a
  held item follows it. Nothing uses it yet.
* Stay MD3: the existing models whose shape the bones do not drive (meshes rebuilt per frame such as the worm's,
  `md3.py`-written ones, verlet cloth, shape keys) and props and items without animation.
  A new animated model whose motion bones cannot carry is rigged so they can (cloth and strips on bone chains), not
  shipped as MD3. The other monsters move over to `.glb` only when someone remodels them; no mass conversion.
* Sharing clips between bodies on one rig (the villagers) is the next step: today each `.glb` carries its own clips
  (small: the rat's six are about 0.25 MB).

## Animals from the set

Plan animal-models: four-legged animals are made from Quaternius' **Ultimate Animated Animals**
(https://quaternius.com/packs/ultimateanimatedanimals.html), as people are from MPFB. Licence: CC0 1.0 by the pack's
page (seen 2026-12-23); the user downloaded the `.blend` files (its Google Drive refused with "quota exceeded"), the
pack's own `License.txt` was not among them and has not been read. The files lie in
`docs/plan/references/animals/` of the main folder, out of git: read them only, open them with `--disable-autoexec`. In
the pack: alpaca, bull, cow, deer, donkey, fox, two horses, husky, shiba, stag, wolf. No other pack without the user.

`tools/render.sh -b --factory-startup --disable-autoexec --python tools/blender/models/animal_set.py -- --source DIR
--only wolf --export` writes the `.glb` and the texture (15 to 25 s an animal). Another animal:

1. Look at the `.blend`: its mesh, materials, bones, actions. The set's rigs share their bone names (`Neck1`,
   `FrontUpperLeg.L`, `Tail1`...), so regions go by bone prefix.
2. A row in `SPECS`: the height at the withers in metres and in the file's units, the materials' parts, `puff` (volume
   by region), the fur `cards`, the clips. A coat in `animal_coat.py` (`COATS`): colours by place on the body.
3. `ANIMAL=wolf ANIMAL_SOURCE=DIR` with `render_sheet.py --bake` (the script's head has the call), then the game:
   `content/maps/test/test-animals/`.
4. The monsters.tsv row: `size` is `md3_stats.py`'s largest frame 0 extent, `speed` the spec's: the walk and run clips
   are timed so that the feet do not slide at it (a wander is 0.4 of the speed). At least 6 frames a round, so a small
   fast dog still slides a little.

What made them look right: the source's flat colours and big flat eyes go (eyeballs of a natural size); fur is painted
as strokes along a flow field, not as noise; tufts only where fur is long, their normals the skin's (the `.glb`'s
material is named `fur`, and the game then does not turn normals to the eye, which drew black specks along the back).
Both halves share the texture, so a coat is symmetrical: patches as of a pied cow need a texture of the whole animal.
About 9,000 to 11,500 triangles, a villager's (the horse 12,100, harnessed 15,800).

The deer, the stag and the fox (plan forest-wildlife): `walk` is the spec's wander pace where 0.4 of the speed would be a trot
(monsters.tsv's `walk` the same); the stag's antlers are a second mesh in the source (`antlers`, taken as they are, tips pale where
thin) and its ears have no bones (`stiff_ears` makes them); the nose of a deer shares its hooves' material and is told by the head's bone.

The horse (plan town-horses): its mane is a closed sheet traced down the neck (`hang_mane`), cards only break up its edge, so
it does not thin out from afar. `coats` paints more textures on the same UVs (`horse_bay.png`, `horse_dark.png`; a new
coat: a function and a `COATS` row, a `coats` entry, a monsters.tsv row with its `texture`). The harness (`put_harness`,
straps laid on the skin by rays) is built and unwrapped with the horse, the plain one leaves its faces out: both models wear
every coat, there is no `horse_harnessed.png`; export both together (`--only horse,horse_harnessed`). A taller horse is
the row's `size`, its `speed` in the same ratio. `ANIMAL_COAT=_bay` shows a coat in `render_sheet.py`.
