# MPFB hair and beards: card hair from the installed packs instead of clay shells

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-21, size M, prio high, needs nothing first.

## Idea

The user, 2026-12-21: the portraits' hair looks shiny, like glazed clay. The cause: `paper_doll.py`'s hair and beards
are solid shells grown from the scalp (`scalp`, `shell`, `beard_objects`), one flat colour with a stripe bump and a
sheen: no strands, no see-through edges. The MPFB asset packs installed on 2026-12-14 (docs/modeling.md: hair01,
bodyparts05 beards, system assets) have card hair: a mesh of strips with an alpha texture, fitted to the body by its
`.mhclo`. Use them. Rule from now on: design.md [Looks of the peoples](../../design.md#looks-of-the-peoples), Hair.

## Plan

* Fit: `HumanService.add_mhclo_asset(mhclo, human, asset_type="Hair")` (`services/humanservice.py`) on each body's
  MPFB human in `doll_body.rest_coords` before its shape is taken, so the hair follows that head's targets; scale it as
  the body (HEIGHT) and pose it by the reference rig (copy the rig weights from the base mesh to the proxy: MPFB's
  rigging/weights helpers, or nearest-vertex weights from the body). The same for beards (`asset_type="Clothes"`, they
  are in `data/clothes/`).
* A style table: each FACES `hair_style` names an asset (a module-level dict in `paper_doll.py`, plain data):
  short `short02` (or `short04`, `cortu_short_messy_hair` for variety), braids `braid01` / `elvs_double_mh_braid`,
  bun `rehmanpolanski_hair_bun_brown` / `elvs_reverse_french_braid_bun`, long `long01` / `o4saken_long01`, curls
  `afro01`. Beards: full `rehmanpolanski_beard_viking`, long `grinsegold_beard_sigmund_wip` or
  `culturalibre_faun_beard`, moustache `rehmanpolanski_moustache_viking`. The implementer may swap for better fits
  (look at the `.thumb` files); a face may name its own asset (`hair_asset=`).
* Kept our own: tonsure (a short asset with the crown cut away: faces whose centre is inside `tonsure()` dropped, or
  the shell as today if that looks wrong), bald's fringe, stubble (painted), hidden hair under scarf, veil, hood.
* Colour: the face's `hair` hex. Either the pack's colour variant nearest to it (`toigo_braid01_golden`, ...) or the
  grey/brown diffuse multiplied to the hex (one node group: luminance of the texture times the colour); the brow
  paint follows the same hex.
* Material: Principled BSDF, base colour from the texture (tinted), alpha from the texture's alpha (Cycles: the
  material's alpha, no blend mode needed), roughness about 0.45, specular low (IOR level about 0.3), no sheen, the
  normal map where the asset has one (`short02_normal.png`). Scene: `cycles.transparent_max_bounces` at least 32
  (`setup_scene`), else the stacked cards render black.
* `tools/portraits.py`: check the brush filter (`ModeFilter(5)`) does not smear the strands into a lump again; a
  smaller size for the hair's pixels (a mask from the render's alpha, or the filter after a hair layer) if it does.
* More hair installed 2026-12-21 (docs/modeling.md): hair02 (Elvaerwyn's high-poly: `elvs_braid_bun`,
  `elvs_braided_rows`, `elvs_grump_hair`, ...), hair03 (`culturalibre_hair_11` to `_18`, `o4saken_curly01`, ...),
  bodyparts06 beards (`elvs_scruffy_beard1`, `grinsegold_full_beard`, `grinsegold_moustache`,
  `culturalibre_dal_moustache`). Prefer CC0 where it looks as good; a CC-BY one is fine with its author in the credits.
* Also look at the hair editor (`data/hair/haireditor/hair.blend`, MPFB's curve hair: real strands, Cycles renders
  them): the portraits and the doll are only rendered, never in the engine, so curve hair may beat cards there. Try
  one face both ways and pick (the implementer's choice, written into modeling.md); the walkers need cards either way
  (plan mpfb-brows-walkers).
* Licences: per asset in `data/packs/<pack>.json` (license, author). List each asset used with its licence and
  author in docs/modeling.md; every CC-BY one goes into the credits (plan credits: a line per author).
* Doll: the helmet over long hair (no poking through: hide hair below a helmet's line in the helmet layer's holdout,
  or the helm drawn over it as today); the hood and scarf still hide the hair.
* Render anew: all 24 portraits (7 expressions), all 24 doll figures, every NPC portrait (`tools/portraits.py
  --npcs`). Before and after sheets side by side for the commit (tmp/).
* docs/modeling.md: the hair section (how a body gets its hair, the style table, the material, the licence list).

## Play-test

* `bin/game --play tests/play/mpfb-hair.txt` (the creation screen): step through the 24 portraits: hair and beards
  made of strands, soft at the edges, matte; no glazed caps.
* Open a character screen (I): the doll's hair matches its portrait; a helmet sits over it cleanly.
* Talk to a few villagers: their portraits have the new hair too.
