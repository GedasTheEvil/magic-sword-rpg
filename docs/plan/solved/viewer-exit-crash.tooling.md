# The model viewer no longer crashes on exit after a shot

Status: solved 2026-12-24. Was: draft 2026-12-24, size S, needs nothing first.

The game does not change; the check below covers it: may be implemented without the user.

## Problem

`bin/model-viewer --shot` writes its pictures, then often dies with 139 (sometimes 134), so scripts take the run for
failed. With animated `.glb` models it is the rule, not the exception: on 2026-12-24 `wolf.glb` crashed in 13 of 15
runs, `farmer_1.glb` in 1 of 16, `banya.md3` in 1 of 16, `dagger.md3` in none of 57.

Repro:

    xvfb-run -a timeout -k 5 20 bin/model-viewer media/models/monsters/animals/wolf.glb --shot /tmp/shots --frames 0,3; echo $?

Cause (gdb, three times the same): `exit` -> `Font::~Font` -> `Texture::~Texture` -> `Texture::free`, which calls
`mipmapped.erase(...)`. `mipmapped` is a file static of `src/render/textures.cpp:14`; the fonts, the texture and the
model are file statics of `tools/model-viewer/viewer.cpp:89-115`. C++ does not order statics of different files: here
the set is destroyed first, and erasing from it reads freed memory. Whether that crashes depends on what the heap
holds.

The game escapes only because it calls `window.close()` before the statics go (`src/game/main.cpp:629`): `free` does
nothing once no context is live (`glContextCurrent`). The viewer relies on the opposite, on purpose (its comment at
the end of `main`), and leaves through `std::exit` in `WriteShots`.

## Plan

* `mipmapped` becomes a function-local static that is never destroyed (`static auto& set = *new
  std::unordered_set<GLuint>;`), with a line why. This removes the fault for every static texture, whoever owns it.
* Nothing else: no new shutdown order in the viewer.

## Must not change

Which textures get a new anisotropy when the option changes (the set's only use), the viewer's pictures.

## Check

* The command above 30 times each with `wolf.glb`, `farmer_1.glb` and `banya.md3`: always 0. Once under `valgrind`: no
  invalid read or write in `Texture::free`.
* No unit test: it needs a GL context. A line for it in the plan when solved, with the counts.

## Saves

Retries in every plan with a new model (monk-walker, orthodox-priest-walker, vaidila-walker, windmill-sails,
monsters), and `tools/item_pictures.py` runs that stop halfway.

## Risk

None known; the set lives until the process ends.

## Done

As planned (2026-12-24). The command 30 times each with `wolf.glb`, `farmer_1.glb` and `banya.md3`: exit 0 in all 90. Once
under `valgrind` with `wolf.glb`: exit 0, no errors at all. No unit test: it needs a GL context.
