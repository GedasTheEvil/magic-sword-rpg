# Where is X

Feature → files, the first place to look. One row per feature: don't read the whole file, ask
`tools/where.py <term>...` (the rows that hold every term, case-insensitive; `--list` prints the features only).
Paths without a top directory are under `src/`. Keep a row up to date in the commit that moves the code; a new feature
gets its row. Terms in [glossary.md](glossary.md).

| Feature | Files |
|---|---|
| Game start, window, main loop, first-person camera, the bootstrap scene, `--shot` | `game/main.cpp`, `game/gl_window.*` |
| MD3 loading, normalization (`Centrify`), frames | `model/md3_mesh.*` |
| Animation clips, their files and playback (`ModelState`, `ClipFiles`, `AdvancePlayback`, `BlendOf`) | `model/model_info.*` |
| Drawing a model (`AnimatedModel`: load, compile to a vertex array, show a frame blend) | `render/animated_model.*` |
| Textures (PNG through stb_image), fonts (sheet and TrueType) | `render/textures.*`, `render/font.*`, `render/truetype.*` |
| Lighting (point lights, metal mask), shadows, toon ink, motion effects, brightness | `render/lighting.*`, `render/shadow_maps.*`, `render/ink.*`, `render/motion_fx.*`, `render/brightness.*` |
| GL core path (matrices, immediate-mode `Batch`, default shaders, GL state, wide lines) | `render/gl/` |
| UI parts (panels, tiles, text, tooltip) and their layout | `render/ui_draw.*`, `core/ui_layout.*` |
| Audio mixer (SDL3 streams, music fades) | `audio/mixer.*`, `audio/sound.*` |
| Game clock (real or virtual), logger, data paths, RNG, worker pool | `core/timer.*`, `core/logger.*`, `core/paths.*`, `core/rng.h`, `core/worker_pool.h` |
| Model viewer | `tools/model-viewer/viewer.cpp` |
| Blender model scripts and MD3 export | `tools/blender/models/*.py`, `tools/blender/md3*.py`, `tools/blender/models/common.py` |
| Plans: lifecycle, version, release notes | `tools/plan.py`, [plans.md](plans.md) |
| Checks: stages, tidy, format, layers, legacy GL | `tools/check_stages.sh`, `tools/tidy.sh`, `tools/check_format.sh`, `tools/check_layers.sh`, `tools/gl_legacy.py` |
