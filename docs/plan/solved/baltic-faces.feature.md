# Baltic faces: the default portraits and villagers look Baltic

Status: solved 2026-12-18 (play-tested by the user). Was: implemented 2026-12-18, waiting for the user's play-test. Was: draft 2026-12-17, size L, needs nothing first.

## Idea

From the user (2026-12-17): every portrait has full, tall lips and a broad, flat nose. The cause: MPFB's default race mix
is a third each of African, Asian and Caucasian (`TargetService.get_default_macro_info_dict`), and `doll_body.macro_dict`
keeps it when a face names no race: portraits 0, 1, 2, 4, 5, 7 and every villager (`villagers.py`) get it. Only 3 and 6
set one (`AFRICAN`).

The game is set in a Baltic land, so its people should look Baltic. Reference: the user's photo with their kids,
`docs/plan/references/me-and-kids.jpg` (local, gitignored, never commit it). What it shows: thin lips and a narrow
mouth, a straight, fairly narrow nose, a marked brow, broad high cheekbones, faces from round and broad (the man) to
long and narrow (the young one); fair skin, light brown to dark blonde hair, light eyes.

Decided with the user (2026-12-17): the 8 faces of today stay, for variety, but are not the default. Each face gets a
people (Baltic, Slavic, Germanic, or none for the 8 of today); new Baltic faces are the default party's and the
villagers'. Slavic and Germanic faces follow: [slavic-faces](../slavic-faces.feature.draft.opus.md),
[germanic-faces](../germanic-faces.feature.draft.opus.md). This plan builds the shared parts they reuse.

## Plan

* A people's look as data in `tools/blender/models/doll_body.py`: `PEOPLES = {"baltic": dict(race=..., targets=...)}`,
  a race mix (start from `caucasian=0.9, asian=0.05, african=0.05`; the Baltic peoples have a small Finno-Ugric/east
  share, so a touch of `asian` is fine, check the eyes) and the face targets every face of that people starts from
  (MPFB `data/targets/`: `mouth/mouth-upperlip-volume-decr`, `mouth-lowerlip-volume-decr`, `mouth-scale-horiz-decr`,
  `nose/nose-width*-decr`, `nose/nose-hump`/bridge targets, `eyebrows/` and `forehead/` brow ridge, `cheek/` bones up
  and out). A face's own `targets` add to its people's, so faces differ (not 8 copies of one).
* `macro_dict` default: Caucasian-leaning (the Baltic mix), never MPFB's third-each mix; a face of today that names no
  people keeps exactly the look it renders now (pin its race to the old mix explicitly), so the variety faces don't
  change by accident. Compare old and new renders of 0 to 7 (`tools/baseline.sh`).
* New Baltic portraits: 4 men and 4 women, ages spread (a youth, two grown, one old each), hair from flaxen to light
  brown, one red at most, light eyes (blue, grey, green-grey), Baltic clothes (men: white linen shirts, design.md
  Setting). Each needs its paper-doll figure (doll_body.MACROS, FACES in `tools/portraits.py`, `portraits.tsv`: one row
  each, the same order), all 7 expressions. Rendered with `portrait_bust.py` then `tools/portraits.py`.
* `portraits.tsv` gets a `people` column (`baltic`, `slavic`, `germanic`, empty for the old 8); its loader and test
  (`portrait_test.cpp`) follow. The Baltic faces come first in the list.
* Party creation: the portrait step cycles the character's homeland's faces first, then the rest (others' peoples,
  then the variety faces). The default party (`party_default.tsv`) uses Baltic faces for its Baltic members; the
  Missionary (Germanic) keeps a variety face until germanic-faces lands. Open: whether a homeland's faces are the
  only ones offered by default with the others behind a toggle; the implementer's choice, cycling all is fine.
* Every output built from these bodies follows (the user, 2026-12-17), all four checked:
  1. the party's portraits (`portrait_bust.py`, `tools/portraits.py`, `media/textures/portraits/`);
  2. the paper doll's figures (`paper_doll.py`, the character's screen: the head matches the face);
  3. the villagers' avatars, their talk-box and building-screen portraits (`villagers.py` ROSTER, every resident
     Baltic: a Baltic village; `portrait_bust.py --npcs`, `media/textures/portraits/npcs` or wherever they lie);
  4. the villagers' 3D models, the walkers (`villager.py --all --export`: `.glb` and baked texture).
* design.md: a new section **Looks of the peoples** (under Setting or Party): per people (Baltic, Slavic, Germanic)
  the face (shape, nose, lips, brow, cheeks), colouring (skin, hair, eyes), dress, and where `PEOPLES` lives; the
  variety faces; that portraits, paper doll, villager avatars and villager models all take a person's look from it.
  This plan writes it with the Baltic row and the shared rules; slavic-faces and germanic-faces add their rows. The
  Party section's "any of the 8" and the portraits paragraph link to it. Glossary: "people (of a face)".

## Play-test

* `bin/game --play tests/play/baltic-faces.txt` (party creation): Darius, Rūta and Eglė have new faces: thin lips,
  straight noses, fair; Bruno keeps his.
* Cycle a Sorcerer's portrait: Baltic faces first, then the 8 old ones, unchanged.
* In the village, talk to a few residents: their faces look Baltic too, not like today's.
* Watch the walkers in the street, and open a character's screen (I): the 3D villagers and the paper doll match the new faces.
