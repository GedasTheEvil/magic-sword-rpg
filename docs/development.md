# Development

Terms used in the game, the code and the docs: [glossary.md](glossary.md). Git workflow: [version-control.md](version-control.md). Hanging shells and waits: [stuck-processes.md](stuck-processes.md).

## Requirements

* Make, GCC 14 or newer (C++23)
* OpenGL 3.3 core profile (the game and the model viewer ask for a forward-compatible 3.3 core context; no GLU)
* SDL3 (`libsdl3-dev`, found by `pkg-config sdl3`): the window, input and audio
* FreeType (`libfreetype-dev`, found by `pkg-config freetype2`): the TrueType text
* Python 3 (`tools/plan.py` and the other tools, the Blender scripts)
* clang-format, clang-tidy (`make format`, `make tidy`); `xvfb-run` (`xvfb`) for headless runs; `ccache` (optional)
* Blender 5 for the models ([modeling.md](modeling.md#blender))

Bundled in `external/`: [stb](https://github.com/nothings/stb) (`stb_image`, `stb_image_write`, `stb_vorbis`; their
implementations compiled once in `external/stb/stb.cpp`), the [glad 2](https://github.com/Dav1dde/glad) GL loader
(GL 3.3 core with `KHR_debug`, so a legacy call does not compile), [doctest](https://github.com/doctest/doctest) and
[cgltf](https://github.com/jkuhlmann/cgltf) v1.15 (the skinned `.glb` models, plan skeletal-models; MIT, its
implementation compiled once in `external/cgltf/cgltf.cpp`, into the model library).

## Build and run

Data paths are relative to the repo root (`MEDIA_DIR`, `CONTENT_DIR` in `src/core/paths.h`). The game and the model
viewer move there themselves (the parent of `bin/`), so `bin/game` also starts from elsewhere.

* `make` builds the game, the model viewer, `bin/tablecheck`, `bin/mapcheck` and the unit tests, in parallel (as many jobs as the load gate's cap;
  `make -j1` builds serially). Game: `./Play` (or `bin/game` from the repo root).
* ccache is used in front of the compiler when installed; `make NO_CCACHE=1` opts out. The load gate sits behind it
  (`tools/gate_compiler.sh`): a cached object does not queue, and the "build load" line counts only real compiles and
  links.
* `make shot`: the game's first frames, headless, to `tests/out/shot.png` ([testing.md](testing.md#headless-shots)).
* `make test [SCENARIO=...]`: the unit tests, then the scenario scripts ([testing.md](testing.md#scenario-tests)).
* Model viewer: `make model-viewer`, `make run-model-viewer ARGS="media/models/monsters/animals/baboon.md3"`
  ([modeling.md](modeling.md#tools)).
* Version: `.version` in the repo root, [pride versioning](https://pridever.org/) `PROUD.DEFAULT.SHAME`: PROUD for a
  release we are proud of, DEFAULT for a normal one, SHAME for fixing something embarrassing; a lower part resets to
  0. `-dev` after it while a plan waits for its play-test. Who bumps what: [AGENTS.md](../AGENTS.md#version).
* A release zip (dungeon-crawl's `tools/release.sh`: a portable Linux build in the Steam Runtime container, a Windows
  cross-build) is ported when there is something to release.

### C++23

The build uses C++23 (`-std=c++23` in `CXXFLAGS` and `TIDY_CPPFLAGS`, `makefile`). In new code:

* An enum as an index: `std::to_underlying(e)`, never `static_cast<size_t>(e)`.
* `string::contains` (and `std::ranges::contains`, `std::ranges::any_of`) for a membership test, never `find(...) !=
  end()`.
* `std::ranges::fold_left(v, 0, std::plus{})` for a sum, not `std::accumulate` (in `.cpp` files: `<ranges>` views cost
  build time in a header).
* `std::unreachable()` after a switch in which every enumerator returns, only when the value cannot come unchecked
  from a file, a save or a scenario script (those keep a real fallback: reaching `std::unreachable()` is undefined
  behaviour).
* `std::views::enumerate` only when the loop reads the element and its index and the signed index needs no new cast
  (not when `i` is written, steps by more than 1, is compared with a `size()` or stored as a `size_t`); not in the
  per-frame paths (`src/graphics/`, `src/render/`, the simulation step). Plan cpp23-idioms found too few loops that fit
  to convert the old ones.
* Tools (`tools/`) print with `std::println` / `std::print` (`stderr` first for errors), not `printf`: `{}` needs no
  length modifier and no `.c_str()`; `%5d` is `{:5}`, `%-12s` is `{:<12}`, `%5s` is `{:>5}` (a string aligns left by
  default, a number right). `snprintf` into a buffer stays. The game (`src/`) stays on `printf`: `<print>` made the
  one measured file (`tools/balance/balance.cpp`) 1.7x slower to compile (plan cpp23-print).

## Project layout

* `src/` - one directory per library, then the game ([Libraries](#libraries)): `core` (base), `model`, `world`,
  `rules` (the game's rules, GL-free), `render`; the game's own `game` (`main`, the window, `terrain_view`: the ground drawn), `audio` (the `Mixer` on SDL3 audio streams; the `Soundscape` in `game` drives it).
* `bin/` - the game, the tools and the unit test runner (not tracked by git).
* `build/` - object files and libraries (not tracked by git).
* `content/` - the game's data (maps, tables, texts), as plans add it: `maps/<group>/<name>/` a map (plan map-outdoor;
  [Media groups](#media-groups)), `talk/<village>/` the people's talk,
  `tables/` the data tables (plan data-tables: `monsters.tsv`, `decor.tsv`, `enchantments.tsv`, `items/<kind>.tsv`).
* `media/` - models, textures, sounds, fonts ([Assets](#assets)).
* `tools/` - model viewer (`model-viewer/`), the table check (`tablecheck/`: `bin/tablecheck`, every table, map and
  file they name; `make check` runs it), the map check (`mapcheck/`: `bin/mapcheck [-v] MAPDIR...`, every map playable,
  plan map-check; `make check` runs it on `content/maps/*/*`, broken test maps in `tests/maps/`), `table.py` (`show FILE`: a table aligned; its tests `table_test.py`),
  `balance.py` (what each map pays in experience and gold and how hard it is at the party's level; its numbers from
  `bin/balance`, `balance/balance.cpp`, on the game's rules; the maps' order and levels in `balance/order.tsv`; its tests
  `balance_test.py`),
  `fight_sim.py` (how often a party wins an indoor map, where it loses, how many rests it needs: many tries by the game's
  own fight, played by a simple bot; its help says what the bot does and takes for granted; `bin/fightsim`, `fightsim/`;
  `balance/party.cpp` is the plain party of both; its tests `fight_sim_test.py`),
  `quest_graph.py` (what unlocks what among the quests and the dead ends, a text tree or `--dot`; its tests
  `quest_graph_test.py`),
  `item_pictures.py` (the items' inventory pictures from their models), `media_paths.py` and `media_check.py` (files
  in their [group folders](#media-groups): found, and the rules checked; its tests `media_check_test.py`), `black_texels.py` (no building shows unpainted, black faces; `black_texels_test.py`), Blender model scripts (`blender/`), plan bookkeeping (`plan.py`, its tests
  `plan_test.py`, [plans.md](plans.md)), waits (`job.sh`, the wait-loop hook in `hooks/`), the doc-hint hook
  (`hooks/doc_hints.py`: the doc to read before the first change of UI, save code, maps, models), the before-vs-after
  runs on HEAD in `tmp/baseline` (`baseline.sh`), a commit and push by the rules (`commit.sh`, its tests `commit_test.sh`; what a push must pass, `push_check.sh`), a
  worktree task started and finished (`lane.sh`, its tests `lane_test.sh`), the unit test shards (`unit_shards.sh`), the size of `tmp/` (`tmp_size.sh`: a cache that stays, under 10 GB;
  warns over 8 GB, also at the end of `lane.sh finish`; `--trim` deletes down to 8 GB; its tests `tmp_size_test.sh`), the docs drift check
  (`docs_check.py`), the map picture (`map/render.py`, its test `map/render_test.py`), a region's first draft and its terrain
  edits (`map/region_gen.py`, `map/terrain.py`), a dungeon's first draft (`map/dungeon_gen.py`), a region's decor scattered by surface and area or placed as a set
  (`map/decor.py`, the sets in `map/sets/`; their tests `map/*_test.py`), the terrain textures
  (`textures/terrain.py`), the indoor textures (`textures/surfaces.py`), the UI pictures
  (`textures/ui.py`, first painting only), the spell pictures (`textures/spells.py`), the letters (`textures/letters.py`), the furs (`textures/fur.py`), the wax and honey (`textures/wares.py`), the garnets and coins (`textures/hoard.py`), the rune signs (`textures/runes.py`), the duke's sign (`textures/duke_sign.py`),
  the title still (`textures/title.sh`), the world map (`textures/world_map.py`), the scouts' clues (`textures/clues.py`), the bandit leader's and Butvilė's brooch (`textures/bandit_leader.py`, `textures/brooch.py`), the sealed chest and the captain's note (`textures/lair.py`), the nykštukai headman's texture (`textures/nykstukas_headman.py`), the sounds (`audio/footsteps.py`, `audio/weather.py`, `audio/actions.py`, `audio/bog_dead.py`, `audio/nykstukai.py`, `audio/outlaws.py`, `audio/nature.py`, `audio/animals.py`), the portraits and the
  paper doll (`portraits.py`, its tests `portraits_test.py`; a face after photos, `face_fit.py`, its tests `face_fit_test.py`; `paper_doll.py`; the weapons in one batch, `weapon_render.py`, its tests `weapon_render_test.py`; a range's balance, `weapon_range.py`, its tests `weapon_range_test.py`), the buildings' insides (`interiors.py`), the UI's icons (`ui_icons.py`), the rune stones', spell books', scrolls' and rune sticks' pictures (`rune_stones.py`, `spell_books.py`, `spell_scrolls.py`, `rune_sticks.py`), the scenario runs (`run_scenarios.sh`),
  the check scripts (`check_*.sh`, `tidy.sh`, `load_gate.sh`, its tests `load_gate_test.sh`), headless Blender (`render.sh`: one at a time, niced), `friction_report.py` (what the
  checks and rules cost agents, from the Claude Code transcripts), `where.py` (the rows of
  [where-is-x.md](where-is-x.md) for a term), `gl_legacy.py` (the legacy-GL ban), `code_map.py` (includes between
  directories, headers apart from their users, functions nothing calls; a report), `move_src.py` (moves source files
  with `git mv` and rewrites the includes and the path mentions).
* `tests/` - unit tests (`unit/`), scenario tests (`scenarios/`, parked ones in `scenarios/solved/`), play-test starts
  (`play/`), save fixtures (`saves/`), broken test maps (`maps/`), results (`out/`, not tracked).
* `external/` - third-party code: glad, stb, doctest, cgltf.
* `Play` - root launcher: starts `bin/game` from the repo root.

## Libraries

The game and the tools share static libraries, so every program builds the shared code the same way. Each sits on top
of the ones above it in the table.

| Library | Sources | Rules | Linked by |
|---|---|---|---|
| `build/libbase.a` | `src/core/`: `timer` (the game clock), `logger`, `paths`, `worker_pool.h`, `rng.h`, `rgb.h`, `utf8`, `settings_ini`, `scenario_script`, `ui_layout`, `dialog_layout`, `loading_layout` (the UI's rects without GL); stb (PNG and Ogg decoding) | no GL; every library may include it | everything below |
| `build/libmodel.a` | `src/model/`: `md3_mesh` (the model files), `skinned_mesh` (the skinned `.glb` models: mesh, joints, poses), `model_info` (the clips, their playback, frame 0 extents), `render_config.h`; cgltf | no GL | game, model viewer, unit tests |
| `build/libworld.a` | `src/world/` (every file; the main ones): `region` (outdoor regions: region.map, the heightmap and surface map, height and surface lookups), `map_lines` (the map files' line format, errors by line), `png_grid` (16-bit grey and indexed PNGs as numbers), `tsv` (the data tables' format, typed cells), `tables` (monsters, decor, items, enchantments), `map_check` (the map checker) | no GL | game, `bin/tablecheck`, `bin/mapcheck`, unit tests |
| `build/librules.a` | `src/rules/` (every file; the main ones): `party_tables` (classes, skills, ranks, conditions, attribute bonus, default party), `character` (characters, the party and their rules), `inventory` (the grid), `combat` and `fight_state`, `magic`, `quests`, `shops`, `training`, `save_game` | no GL | game, `bin/tablecheck`, unit tests |
| `build/librender.a` | `src/render/`: `textures`, `font`, `truetype`, `animated_model`, `skinned_model`, `lighting`, `shadow_maps`, `sun_shadow`, `render_target`, `motion_fx`, `brightness`, `ui_draw`, `glyphs`, `sky`, `fire`, `flame_light`, `precipitation`; `gl/`: the GL core path (`gl_context`, `mat4`, `matrix_stack`, `batch`, `default_shaders`, `gl_state`, `wide_lines`, `shader`, `skin`); glad | GL allowed | game, model viewer; unit tests (the GL-free parts) |

The directory is the library: the makefile picks up `src/<library>/*.cpp` and `*.h` (and one level of topic
sub-directories), so a new file there is part of it, and `make layers` reads the layer from the path. No library uses
SDL, and a library file only includes headers of its own library and of the ones under it. `make layers`
(`tools/check_layers.sh`) checks this; `make tidy` runs it first. Includes are relative to the including file
(`"../core/logger.h"`).

The rules of the game (party, combat, skills, items, maps) go in new GL-free libraries between `model` and `render`
(`world` is the first, `rules` the party's (plan party-stats); `sim` next; a row in the makefile and in `make layers` each), so the unit tests and the tools reach them
without a window. The drawing of the world stays in the game, reading the sim's state (dungeon-crawl's `sim` and
`graphics` split, plan sim-library there).

## Saved data

What a save game holds (plan save-load, [Save games](#save-games)) is the `GameState` (`src/rules/game_state.h`), all of the game's mutable
state, nothing of it kept elsewhere (plan game-state-complete): a new thing that changes in play and must outlive a
trip or a load goes there, not into a screen, a view or a static. Per map it holds a `MapState`
(`src/world/map_state.h`, `GameState::maps` by map name): its first visit and last arrival (`visits`, plan region-monster-reset), kills, forage picks, explored grid and movers. The parts
that play on a map (`FightState`, `ForageState`, `MapMovers`) read it on entering the map (`EnterMap`, `LoadWorld`)
and write it back on leaving (`StoreMap`); they keep no memory of other maps.

Saved data names things so that a content change keeps old saves loading (AGENTS.md, Save games):

* enums by their names (`SKILL_NAMES`, `CONDITION_NAMES`, `RANK_NAMES`), never by their number: `Character::skills`
  and `conditions` are indexed by the enum, and a value added mid-enum (a new skill) moves the ones after it;
* table rows by their ids (`items/*.tsv`, `monsters.tsv`, `npcs.tsv`), never by their row's index;
* things placed on a map by their stable key: a fruit tree by its line's `id` (`fruit`: the year, how many, the last day; plan map-items); a `monster`, `forage` or `item` line's `id KEY` when given, else its row id and
  its ordinal among that row's lines (`rat:2`), and `#N` its number in the line's group (`rat:2#0`; `lineKey`,
  `groupKey`, `src/world/map_lines.h`); a villager by its walker line (`walker:villager:2`); a mover by its sector
  and part (`gate:ceil`, `moverKey`); a struck spell mark by its id (`mark`, plan fire-proving-grounds); an opened chest by its id (`chest`, `chest-item` what is left in it, plan dungeon-chests; `chest-gold`, plan chest-screen); a trap or a secret door seen or spent by `chest:ID`, `floor:ID` or `door:SECTOR` (`trap`, plan traps-secret-doors). Never by the place in a vector or the line number.

## Save games

A save game (plan save-load, `src/rules/save_game.h`) is text: the head (`MAGIC-SWORD-SAVE <version>`, then name,
map, title, times, portraits up to `head-end`), then one line per thing saved, a tag and its fields apart by tabs,
`END` last (a file cut short is refused). The lines after `member N` are that character's, after `map-state NAME`
that map's. Ten slots and the quick save in `$XDG_DATA_HOME/magic-sword-rpg/saves/` (else
`~/.local/share/magic-sword-rpg/saves/`; a scenario run's in `tests/out/<name>/saves/`, emptied at its start), each
written to a temp file and renamed over the old one.

Since this plan old saves must keep loading (AGENTS.md, Save games). A change to what is saved:

* new data gets a new tag (or a new field at the end of a line), read with a default when it is missing: a save made
  before it loads as before. `readSave` skips a tag it does not know (a warning in `game.log`), so an older build
  reads a newer save too;
* a thing the tables no longer have (an item, a spell, an award, a quest) is dropped with a warning, never a failure;
  only a class the tables lack, a bad number, a missing member or map, or a cut file breaks a save;
* an old tag never changes its meaning; if it must, raise `SAVE_VERSION` and read the old meaning for the old
  version;
* each version keeps a fixture in `tests/saves/` (`v1.sav` and on, written by `MSR_WRITE_SAVE_FIXTURE=tests/saves/vN.sav
  bin/unit -tc='*fixture*'`) and a unit test that loads it (`save_game_test.cpp`): `make check` then catches a change
  that breaks an old save. Never rewrite an old fixture.

What is saved and what starts anew on a load: `save_game.h`'s head comment.

## GL core path

The drawing moved from OpenGL 1.x fixed function to OpenGL 3.3 core, file by file
(`gl-core-foundation`, then
`gl-core-world`, `gl-core-ui`,
`gl-core-tools`, `gl-core-profile`).
The context is a forward-compatible 3.3 core one (`GlWindow::open`, `src/game/gl_window.cpp`; a dev build adds the
debug flag), so no fixed-function call works any more. Every draw binds its own program and vertex array (a core
context has none by default): `Batch`, `drawScreenQuad`, a model's vertex array. The parts, in `src/render/gl/`:

* `gl_includes.h`: the GL API, through glad. Include it, never `<GL/gl.h>` or `<GL/glext.h>`. `initGlContext`
  (`gl_context.h`) loads it once a context is current (`SDL_GL_GetProcAddress`; `GlWindow` in
  `src/game/gl_window.h` opens the window and the context of the game and of the tools) and, in a dev build (one
  without `GAME_RELEASE` defined; no make target defines it yet), sends GL errors (`KHR_debug`) to the log under `graphics`.
* `mat4.h`: `Mat4` (column-major, as GL), `translation`, `rotation`, `scaling`, `perspective` (GLU's),
  `ortho`, `frustum`, and `project` (`gluProject`). They compute what Mesa and GLU computed, step by step, so a
  ported view gives the same pixels. Our own, not glm: glm's headers cost 0.3 s per translation unit.
* `matrix_stack.h`: `MatrixStack`, the CPU twin of the GL matrix stack with the same verbs (`push`, `pop`,
  `translate`, `rotate`, `scale`, `mult`, `load`, `loadIdentity`, `top`); `gMv` and `gProj` are the model view and the
  projection.
* `batch.h`: `Batch`, immediate mode for the core path: `begin(Primitive::Quads)`, `colour`, `texCoord`, `normal`,
  `vertex`, `end()`. The current values stay across vertices and draws as GL's did; quads (and quad strips,
  polygons) become triangles in the order llvmpipe splits them. `end()` draws with `gProj` and `gMv`'s tops and the
  default program of `batch.style`. A batch is long-lived (a file's static). `drawScreenQuad()` is the full-screen
  quad of a pass with its own program (brightness, motion effects).
* `default_shaders.h`: the GLSL 330 core programs (`DefaultShader::Kind`: `Colour`, `Texture`, `AlphaTest` for
  `glAlphaFunc(GL_GREATER)`, `Lit` for the journal page's one directional light) and their attribute locations
  (position 0, normal 1, colour 6, texture coordinate 7: off NVIDIA's aliases of the legacy attributes). `Style`
  carries the tint (a `glColor4f` before a VBO draw), the alpha reference, the haze (`Lighting::emissiveFog`) and the
  light.
* `gl_state.h`: `GlState` (blend, depth test and write, culling): `read()` before a draw, `apply()` the saved copy
  after; it replaces `glPushAttrib` / `glPopAttrib`.
* `wide_lines.h`: what a core context does not draw as the legacy one did (plan
  `gl-core-profile`): lines wider than a pixel (`glLineWidth` above 1 is
  an error), smooth lines (`GL_LINE_SMOOTH`), a model's back face edges (`glPolygonMode` of the back faces as lines, with front
  culling: the trap contour, the journal's sketch) and points bigger than a pixel (core draws sprites). A draw's
  `Style::line` (`WideLines::LineStyle`: width, smooth, backEdges with its depth offset, pointSize) picks a variant of
  its program with a geometry shader that turns each line or point into a quad. The quads follow Mesa's llvmpipe step
  by step (`lp_setup_line.c` for a plain line: whole pixels, the diamond exit rule at the ends; the draw module's
  aaline, unfilled, offset and cull stages for smooth lines and back edges; `lp_setup_point.c` for a legacy point), so
  the render snapshots keep their pixels. A `Batch` passes a primitive only its part (a width left set does not reach
  a quad); the world's model outline is `Lighting::setOutline`.

Shaders are GLSL 330 core with explicit attribute locations (`layout(location = N) in`), `in`/`out`, `texture()`
and their matrices as uniforms.

The world (plan `gl-core-world` in dungeon-crawl) draws on the core path: the frame sets `gProj` and `gMv`
(`DrawScene` in `src/game/world_scene.cpp`), the HUD after it sets its canvas. Nothing calls legacy GL.

* The world shader (`Lighting::use`, `render/lighting.cpp`) is the lighting shader in GLSL 330 core: the frame's
  lights and fog, the toggles (`setEmissive`, `setMetalMask`, `setBlend`), the alpha test of a `Style` of kind
  `AlphaTest`, the matrices and the normal matrix as uniforms. A `Batch` draws with it when its `program` is
  `Lighting::use` (added to `Batch`; outside `Lighting::begin`..`end` it falls back to the default program).
* The world batch, `Lighting::batch()`: the world's immediate mode. Its current
  colour, normal and texture coordinate are the world's as GL's current values were: a `glColor` before a model draw
  is `world().colour(...)`, and `AnimatedModel::Show` draws in it.
* A model (`AnimatedModel`) draws from one vertex array over its buffers; the key frame blend stays in the vertex
  shader (next key frame at attributes 2 and 3). `Show(playback, texture, style)` draws it with a default program
  instead (the journal's photo and sketch). The inventory and the model viewer tint a model with
  `Lighting::batch().colour(...)`.
* `mat4.o` is built with `-ffp-contract=off` and `Mat4::rotation` takes `sinf`/`cosf` of the float angle: with both,
  every matrix the world builds has the bits GL's stack had (checked op by op), so no edge pixel moves.

The legacy-GL ban, `tools/gl_legacy.py`: `make layers` (so every `make tidy`, `make check`, `make tidy-push`) fails
on any fixed-function GL (immediate mode, the matrix stack and its readbacks, GLU, display lists, client arrays,
`glPushAttrib`, fixed-function light and alpha test, quads, the GLSL 1.x built-ins) and on what a core context rejects
or draws otherwise (`glLineWidth`, `GL_LINE_SMOOTH`, `glPolygonMode` of one side, `glPointSize`: draw them with
`WideLines`). Most of it does not compile anyway (glad has the core profile only); the ban catches shader sources and
the calls core still has. `tools/gl_legacy.py report` lists the counts, `show FILE` the counted lines.

Render snapshots (dungeon-crawl's `make snapshots`: scenario shots diffed against references) come after the
scenario runner.

Proof ports: `src/render/brightness.cpp`; the
full-screen pass of `motion_fx.cpp` uses `drawScreenQuad`.

The UI is ported (`gl-core-ui`): `src/render/ui_draw.cpp` and `font.cpp` draw
only through `Batch` under `gMv` / `gProj` (a screen sets them with `ui::beginCanvas`, `ui::beginSquareCanvas` or
`ui::beginOrtho`). A font is glyph quads in one batch, transformed on the CPU as the old display lists were, split as Mesa split a display
list's quads (a, b, d / b, c, d). The draft map clips with a scissor box (no user clip planes in a GLSL 330 program).
The journal's creature photo draws the model's vertex array with the `Lit` default program
(`AnimatedModel::Show` with a `Style`, plan gl-core-world), its sketch with `Colour`.

**Mipmaps** (plan mipmap-audit): every texture the 3D view samples is `TexFilter::Mipmapped` (trilinear and the
anisotropy of Options): models' PNGs, terrain and indoor surfaces with their normal maps, the flames' sprite; buildings' normal maps are `Relief`, compressed (BC5) with
their own mipmaps; the fieldstones' edges are `Edge` (one channel, BC4); the buildings' tiling detail pictures are two texture arrays
(`render/detail.cpp`). `Flat` is
for the UI and the glyph atlases (and the water's one white texel). No texture: the sky, the water's colour, rain and
snow. The cut-out textures (`alphaMode` MASK: card hair) need no scaled alpha per mip: with the cutoff at 0.3 their
coverage grows a little down the levels; `tests/unit/mipmap_audit_test.cpp` fails on a new one that thins out.

## Performance

Measure first, then cut where it pays (plan perf-tools). Two tools over the same timers (`src/render/frame_timer.*`; the
numbers, texts and layout without GL: `src/core/perf_stats.*`):

* **The FPS overlay** (F3 in the game, Options' Show FPS, `--fps`): frames a second, the average and the worst frame
  of the last second; F3 again adds a row per pass, the costliest one red; again: off. With VSync on the frame time is
  the display's (the rest is the row "Wait (swap)"): judge the passes, or turn VSync off.
* **The benchmark**: `make bench` (`SIZE=2560x1440` for another window) plays every script of `tests/bench/`
  (`village`, `forest`, `hills`, `dungeon`) in a window, VSync off, and writes `tests/out/bench/summary.txt`: a line a
  spot, then each spot's passes with min, average, 95th percentile (p95) and max; `<spot>.csv` has the same. At most
  about two minutes: 1500 frames a spot, the first 60 (5 s at most) not counted, a spot cut after 25 s (marked CUT SHORT: only a part
  of the path, no fair comparison). The new towns by name: `tools/bench.sh medvegalis belozersk ritterburg`; `night` (Ritterburg, windows lit) and `mist` (Belozersk at dawn). One spot: `tools/bench.sh forest`, or `bin/game --bench tests/bench/forest.txt`.
  The settings are the defaults, not the player's. Every run draws the same frames (the scenario's virtual clock).

Reading them: each moment of a frame belongs to one pass, so the rows add up. CPU and GPU work side by side: the larger
of the two sums ("All but the wait") is what limits the FPS. "Sun glare" reads the depth back into a
ring of pixel buffers, one to three frames late (`src/render/sun_open.*`), so it waits for nothing; a scenario run and
`--shot` read it at once, so the GPU's pace never changes their picture. Where the swap never
waits (SDL's `offscreen` driver) this row takes the wait for the frames piled up instead. GPU times are `GL_TIME_ELAPSED` queries read a few frames late.

Before and after a change: `make bench` on both (the old one: `tools/baseline.sh 'make bench'`), the same `SIZE`, an idle
machine. Agents: `HEADLESS=1 make bench` runs in software (llvmpipe) and says so in the file: good for checking that it
works and for draw calls and triangles, never as findings; real times come from the user's GPU.

A new pass: `Perf::Pass` and its row in `PASS_NAMES`, then a `FrameTimer::Scope` round its drawing. A new GL draw
call: `FrameTimer::drew(vertices)` after it. Off, each is one test of a bool.

## Assets

* `media/models/<category>/<group>/` - Quake 3 MD3 models (`monsters`, `characters`, `items`, `decor`, `villagers`), from dungeon-crawl
  ([design/monsters.md](design/monsters.md)). Monsters use `<name>.md3` (move), `<name>_att.md3` (attack), `<name>_die.md3`
  (death), optional `<name>_idle.md3` and, by kind, `_jump`, `_climb`, `_rise`, `_att_ranged` (`src/model/model_info.h`).
  A skinned model is one `<name>.glb` with every clip in it instead (plan skeletal-models; the rat so far): the game
  takes it before the MD3 files ([modeling.md](modeling.md#skeletal-models)).
* `media/textures/<category>/<group>/`, `media/textures/fonts/` - PNG textures, the same categories and groups as
  `media/models/`.
* `media/sounds/<category>/<group>/` - WAV effects in the same `<name>_<clip>.wav` layout (`_att`, `_die`, `_wake`, ...);
  `music/<type>_<n>.ogg` and `music/menu.ogg`: the maps' music (plan map-music), all CC0 (`music/CREDITS.md`), written by
  `tools/audio/map_music.py` (`list`, `play`, `fetch`, `check`): never edit them by hand. `nature/<loop>.ogg`: the ambience's
  loops (plan nature-ambience), CC0 or synthesized (`nature/CREDITS.md`), by `tools/audio/nature.py`, the same commands.
  `monsters/animals/<voice>_idle_N.wav`, `<voice>_flee.wav`: the animals' voices (plan animal-sounds), CC0 or
  synthesized (`animals/CREDITS.md`), by `tools/audio/animals.py`, the same commands.
* `media/fonts/` - DejaVu Sans Condensed Bold (its licence beside it).

Models are built procedurally with Blender Python scripts in `tools/blender/`; see [modeling.md](modeling.md).

### Media groups

A folder of many things is split into group folders, one level deep (plan media-groups):
`media/textures/inventory/weapons/dagger.png`, `media/textures/villagers/baltic/woman_basket_1.png`,
`content/maps/regions/pagirys/`. Code, tables, maps and scenarios name a file without its group (`dagger`,
`map pagirys`): `Paths::find` (`src/core/paths.h`) and `tools/media_paths.py` find it anywhere below its folder, so
a regroup is a `git mv` and nothing else. The rules (`tools/media_check.py`, run by `make check`, enforces them):

* A grouped folder holds no loose file, only its groups. A name lies once below a folder (two `dagger.png` in two
  groups: an error).
* One thing, one group: a model, its clips, its textures (variants too: `rat_giant.png` with `rat`) and
  its sounds lie in the same group name in `models/`, `textures/` and `sounds/`.
* A new file lands loose (a tool writes `media/models/items/dagger.md3` when there is none): `git mv` it to its group;
  the tools write the next export over the grouped file (`media_paths.placed`).
* A new group: add it to `GROUPS` in `tools/media_check.py` and to the table below.

| Folders | Groups by | Groups |
|---|---|---|
| `textures/inventory`, `textures/items`, `models/items`, `sounds/items`, `content/texts` | the item's kind | `weapons` (melee, ranged, ammunition, their sounds), `armour`, `jewellery` (rings, amulets), `alchemy` (reagents, potions), `magic` (spell books, runes), `quest` (keys, notes), `containers` (chests, jars, their lids), `food`, `misc` |
| `textures/monsters`, `models/monsters`, `sounds/monsters` | the monster's kind | `animals`, `vermin` (insects, spiders, worms, ooze), `undead`, `constructs` (statues, figures), `mimics`, `plants`, `people` (who fight with tools and arms: the nykštukai, bandits, thieves) |
| `textures/decor`, `models/decor` | what it is | `buildings`, `village` (fences, pier, well, altar, lights), `trees` (trees, bushes, stumps), `plants` (forage plants, ferns, reeds), `rocks`, `dungeons` (what stands only indoors: the proving grounds' roots, bowls, posts) |
| `textures/villagers`, `models/villagers` | the people's culture | `baltic`, `germanic`, `slavic` |
| `sounds/characters` | whose | `party` (its jump and landings) |
| `textures/npcs`, `content/talk` | the person's village | `laumkiemis`, `kernave`, `medvegalis`, `belozersk`, `ritterburg`, `vilkakalnis` |
| `textures/spells` | the spell's school | `fire`, `air`, `water`, `earth`, `spirit`, `mind`, `body`; `book` (the page, the school pictures) |
| `content/maps` | the map's kind | `regions`, `dungeons`, `test` (the maps the tests play) |

Not grouped (their sub-folders are not groups, or they hold few things of one kind): `textures/ui` (skins; `icons/`: a picture per icon, plan talk-tile-icons),
`textures/interiors` (a picture per building's inside, plan building-screen),
`textures/scenes` (outdoor pictures behind NPC portraits, `scene` in `villagers.py`, plan family-easter-egg),
`textures/runes` (`signs/`: a picture per rune sign, plans letters-runes, baltic-folk-signs),
`textures/doll` and `textures/portraits` (by portrait number), `textures/fonts`, `textures/terrain`,
`textures/indoor` (one picture per surface), `sounds/steps`, `sounds/music`, `sounds/nature`, `sounds/ui`, `sounds/weather`, `content/tables` (one
table per kind; `items/` holds the item tables by kind: a kind that grows to several tables gets such a folder).

## Where is X

Feature → files: [where-is-x.md](where-is-x.md), one row per feature. Ask `tools/where.py <term>...` for the rows that
match instead of reading it all.

## Code quality tools

* `make check`: builds, rewrites markdown links to plans that moved (`tools/plan.py links`), checks the plans' names
  and Status lines (`plan.py lint`) and runs the plan tool's tests, checks the docs' `#anchor` links and backticked
  code names (`tools/docs_check.py`: a name that is only an example goes in its `ALLOWED` list), tests `tools/job.sh`,
  `tools/baseline.sh`, `tools/commit.sh`, `tools/lane.sh`, `tools/tmp_size.sh` and the wait-loop hook (`tools/job_test.sh`, `tools/baseline_test.sh`, `tools/commit_test.sh`, `tools/lane_test.sh`, `tools/tmp_size_test.sh`, `tools/hooks/test_no_wait_loops.sh`, `tools/hooks/doc_hints_test.py`), these all at
  the same time (`tools/run_checks.sh`, its tests `run_checks_test.sh`; `check_stages.sh` lists them one a line, in
  alphabetical order), then `format`, the stability check of
  `format-check` on the changed files only (`tools/check_format.sh --changed`), then `tidy` and `unit` at the same time
  (output printed after both end, tidy first; a failure of either fails the run). Run it before each commit.
* `make format` formats the code. Formatting is the tool's job only: never align or wrap by hand, never think about
  it. `.clang-format` aligns nothing across lines (trailing comments, line continuations), so a diff shows only the
  lines that changed. A call too long for one line gets one argument per line and the `)` on its own line (the same
  for parameters).
  The layout is settled: don't tune `.clang-format` further. Whitespace layout does not change how well a model
  works with code (arXiv 2508.13666); names and structure do (arXiv 2605.20049, 2605.26177). One argument per line
  costs about 3% more lines and no bytes (tabs). Effort on code quality goes to names (`identifier-naming` stays),
  small functions and clear file names, not layout.
* `make format-check` fails on a file `make format` would change, and on code clang-format does not leave stable (a
  file that flips between two layouts on every `make format`, often a long trailing comment that wraps onto a second
  line: move the comment above the line). Every file, in parallel (the load gate's job cap).
* `make complexity [THRESHOLD=N]`: the functions above a cognitive complexity (default 25), most complex first, as
  refactor candidates (`tools/code_map.py complexity`; a report, not a check; plan complexity-hotspots).
* `make tidy` (clang-tidy, `.clang-tidy`, and the layer checks): the sources changed since the merge base with
  main, and per changed header one source that includes it, its own `.cpp` if any (a header's warnings show in any
  of them; plan tidy-header-fanout). `make tidy-push`, before a push from main: the changes since `origin/main`
  with every source that includes a changed header (`TIDY_FANOUT=all`), so a warning a header change causes in a
  caller is caught too. `make tidy-all` checks every source (about 2.5 minutes). All
  run one clang-tidy per file through the load gate (`tools/load_gate.sh`, as the build:
  `JOBS`, `RESERVE_CORES`, `MIN_FREE_MB`, `MIN_SWAP_FREE_MB`; a job held back over 30 s says once what it waits for), check the project's
  headers too, not `external/`, and fail on any warning (`tools/tidy.sh`). `make tidy-fix` applies clang-tidy's fixes
  to every source. A clean source is cached by a hash of its text and headers (`TIDY_CACHE=0` turns it off), so a re-run
  tidies only what changed. `make check` logs the time of each stage (`tools/check_stages.sh`, read by
  `tools/friction_report.py`).

The tree is kept free of warnings: every warning `make tidy` prints is the change's own. Fix it; a false positive
gets a `NOLINTNEXTLINE(check): reason`. Naming rules (only these are checked; method and function
names are mixed in the code base and are not):

* classes, structs and enums: `CamelCase` (`AnimatedModel`, `ModelInfo`, `TexFilter`)
* variables and parameters: `camelBack`; local constants too (`const float dx`)
* global, `constexpr` and `static` local constants: `UPPER_CASE` (`MODEL_STATE_COUNT`, `static const char KEY_CHARS[]`)
* enum values: `CamelCase` (`ModelState::Die`, `ModelState::AttackRanged`)
