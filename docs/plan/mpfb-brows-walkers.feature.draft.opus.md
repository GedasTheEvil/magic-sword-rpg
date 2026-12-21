# MPFB brows and lashes on the portraits, card hair on the walkers

Status: draft 2026-12-21, size M, prio high, needs [mpfb-hair](mpfb-hair.feature.draft.opus.md) first.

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

## Play-test

* `bin/game --play tests/play/mpfb-brows-walkers.txt`: the portraits have real brows and lashes.
* In the village: the walkers' hair has strands and see-through edges, not a helmet of clay, and no black blocks
  round it.
