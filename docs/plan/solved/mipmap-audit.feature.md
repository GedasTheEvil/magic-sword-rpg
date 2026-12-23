# Mipmaps: every texture drawn in the 3D world mipmapped, measured

Status: solved 2026-12-23 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-21, size S, needs [perf-tools](perf-tools.tooling.md) first.

## Idea

Most world textures already load `TexFilter::Mipmapped` (trilinear + anisotropic, `src/render/textures.h`). Check
every texture the 3D view draws is mipmapped (model textures from `.glb`/MD3, terrain surfaces, water, sky, decor
cards, hair cards), fix the ones that are not, and measure with [perf-tools](perf-tools.tooling.md).

## Plan

* List every texture load path (`LoadPNG`, glTF image loads, generated textures) and its filter; any 3D one without
  mipmaps gets them. UI textures stay `Flat`.
* Alpha-cut textures (hair cards, leaves; alpha cutout): mipmaps thin them out at distance; keep coverage (alpha to
  coverage or scaled alpha per mip level) if they visibly vanish.
* Benchmark before and after (perf-tools); write the numbers here. Expect less shimmer more than more FPS.

## As built

The audit, every texture the 3D view samples:

| Texture | Load | Filter |
|---|---|---|
| decor, monster (MD3 and `.glb`), villager, arrow models | `world_scene.cpp`, `fight.cpp`, `villagers.cpp` (`LoadPNG`) | mipmapped already |
| terrain and indoor surfaces, their normal maps | `terrain_view.cpp`, `indoor_view.cpp` | mipmapped already |
| flames' and spell glows' sprite (generated) | `fire.cpp` | was plain linear: **now mipmapped** |
| water | 1x1 white `Flat` | one texel, nothing to mip |
| sky, rain, snow | none | - |

* Only fix: the fire sprite goes through `Texture::LoadPixels(Mipmapped)` (so it also follows Options' texture
  filtering) and is clamped to its edge.
* Alpha cut-outs (card hair: nine villagers, the three drowned): measured on the PNGs with a box filter, the coverage
  of the card region does not fall down to mip level 5 (32 texels); with the cutoff at 0.3 it grows a little (25% to
  33% for the farmer). No alpha scaling, no alpha-to-coverage; `tests/unit/mipmap_audit_test.cpp` guards it.
* The draft's "hair cards, leaves": leaves and grass are not cut-outs. Tree and decor textures have no alpha; foliage
  is geometry and grass a terrain texture (mipmapped already). Far shimmer on tree crowns, if seen, is edge aliasing of
  that geometry, which mipmaps cannot cure (MSAA or far-lod would).
* Benchmark, `HEADLESS=1 tools/bench.sh --size 1280x720 dungeon forest`, software rendering on a busy machine, both
  spots cut short: only relative, no finding. Before / after: dungeon 18.9 / 20.2 FPS, Effects GPU 3.11 / 3.11 ms,
  draw calls 242 / 242; forest (no flame) 2.1 / 2.8 FPS, the noise of this machine. The change costs nothing that
  shows; real numbers need the user's GPU (`make bench`).

## Play-test

* `bin/game --play tests/play/mipmap-audit.txt`: the fire altar's flame 30 m off is steady, no sparkling while you
  walk towards it and back; near, it looks as before.
* Walk in a forest and across a field: grass and ground far off do not shimmer, the trees look as before.
* Villagers seen from afar keep their hair and beards.
