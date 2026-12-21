# MPFB brows and lashes on the portraits, card hair on the walkers

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-21, size M, prio high, needs [mpfb-hair](mpfb-hair.feature.md) first.

## Idea

The user, 2026-12-21: realistic hair instead of glazed clay (plan mpfb-hair does the hair and beards of the portraits
and the doll). This one finishes the face and takes the hair to the 3D villagers: the brows are painted on the skin
today (`paint_skin`), with no lashes; at the portrait's size real brows and lashes matter about as much as the hair.

## Plan

* Brows: Mindfront's high-res `mindfront_eyebrows_01` to `_14` (eyebrows01, CC0, installed 2026-12-21; else
  MPFB's `eyebrow001` to `eyebrow012`) (`data/eyebrows/`, alpha cards) through
  `add_mhclo_asset(..., asset_type="Eyebrows")`, fitted and posed as mpfb-hair's hair; a face picks one (`brows=` in
  FACES, a default per sex), tinted to the `hair` hex; the face's `brow` thickness maps to the choice. The painted
  brows go (`paint_skin`), the expressions' brow targets still move them (they are fitted to the mesh: check they
  follow `eyebrows-*` units).
* Lashes: Mindfront's `mindfront_eyelashes_01` to `_05` (eyelashes01, CC0; `data/eyelashes/`), dark, on every face.
* Walkers (`villager.py`: skinned `.glb`, one baked 1024 texture): card hair needs alpha testing in the engine.
  Check the skinned-model shader (`src/render/gl/skin.h` and the model shader) for an alpha cutout; add one if it is
  missing (a material flag from the glb's alphaMode MASK, discard under the cutoff), and keep the hair cards in their
  own texture region with alpha. If the cost is too high, walkers keep a shell, but matte (no sheen, rough 0.8):
  the implementer's choice, written into design.md.
* Render anew: portraits, doll figures, NPC portraits, walker models (`villager.py --all --export`).
* Unit test: a glb with alphaMode MASK loads with the cutout flag (if the engine part is done).

## Done

* Brows: `doll_hair.brows_of` (women 02, 10, 09; men 04, 12, 11, 07 by `brow`; an old man's 13; a face's `brows=`),
  fitted by `paper_doll.brow_objects` on the posed body: the expressions' brow units move them (checked: afraid, hurt).
  The Mindfront assets have no texture (strands of the mesh): `doll_hair.material` gives them the colour alone. The
  painted brows are gone from `paint_skin`.
* Lashes: `lashes_of` (women 02, men 01), the hair's colour times 0.3.
* Walkers: the engine had alpha test in its lit shader but no way to ask for it; a `.glb` material of alphaMode MASK now
  sets `SkinnedMesh::alphaCutoff`, and `AnimatedModel` draws such a model alpha-tested without the metal mask (which
  reads the texture's alpha). `villager.py`: the asset cards kept whole (a collapse decimate folded the viking beard
  away; 1000 to 10000 vertices an asset), each asset's tinted texture a 256 px tile in the texture's top quarter, the
  body's UVs below; the brows and lashes baked onto the skin. Shadows of the cards stay solid (the shadow pass reads no
  texture): small, under the head.
* Rendered anew: 24 portraits (7 looks), 24 doll figures and fists, the NPC portraits, the 6 walker models.
* Unit test: `skinned_mesh_test.cpp`, the MASK fixture `tests/unit/data/skin_mask.glb`.

## Play-test

* `bin/game --play tests/play/mpfb-brows-walkers.txt`: step through the portraits: real brows (strands, in the hair's
  colour) and dark lashes; an expression (hurt in a fight) moves the brows.
* `bin/game --play tests/play/mpfb-brows-walkers.village.txt`: old Butrimas by the well: a white beard of strands. The
  walkers passing (farmer, boy, young woman): hair with see-through edges, not a helmet of clay, no black blocks.
