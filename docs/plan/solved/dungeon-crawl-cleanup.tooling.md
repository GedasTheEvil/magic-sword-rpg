# Drop the Egyptian dungeon-crawl leftovers, keep the desert animals for the south-east land

Status: solved 2026-12-26. Was: draft 2026-12-20, size M, needs nothing first.

## Problem

The engine and its media came from dungeon-crawl, an Egyptian tomb game. Its gods, tomb furniture, Egyptian weapons
and the 20th-century expedition people do not belong in a 13th-century Baltic world. The desert animals do: they live
in the devil worshippers' land far to the south-east ([game-lore.md](../../game-lore.md#the-south-east-land)), which the
party reaches later in the game. No shipped map uses any of this (only `content/maps/test/test-region` places a
scorpion, a crocodile, a mummy and a clay figure).

## Checked again 2026-12-24 (architecture check)

Still right and still ready: the list of what goes matches the tree, no shipped map or quest has begun to use any of it. The files to
remove are 144 MB of `media/`. Corrections to the text below:

* **The jump and landing sounds are in use**: `src/game/party_move.cpp:60-62` loads `archeologist_jump.wav`, `_land_soft` and
  `_land_hard`. Move these three to a new name and group first (`sounds/characters/<group>/party_jump.wav`, ...; the group also in
  `tools/media_check.py`), then remove the rest of `expedition`.
* `tests/unit/md3_mesh_test.cpp` also loads `archeologist.md3` (line 63), and `model_info_test.cpp` names Anubis.
* The mummies are no longer the only undead: the bog's dead and the withered dead are (their models are `drowned` and `bog_walker`), so
  Turn Undead keeps its targets.
* `test-region` places mummy, ushabti, crocodile and scorpion (lines 27 to 32): put kept monsters there, at the same spots.
* The withered dead, wolves and bears came after this plan: keep all of them.

It changes no behaviour of a shipped map and the decision is the user's already (below): may be implemented without asking again. It
touches `tables.h`, `tables.cpp` and `monsters.tsv`: not beside
[tables-header-split](../tables-header-split.tooling.draft.opus.md); before it is best, there is less to move then.

## Decisions (the user, 2026-12-20)

Keep (as animals of the south-east land, new names of our own, no Egyptian ones):

* cobra (cobra, giant, Apep's texture as the third tier): an ordinary desert snake, it keeps its spit and blinding;
* scorpion (scorpion, giant, queen);
* camel spider (tiny, camel spider, mother) and the egg cluster as its nest;
* baboon (baboon, Babi's model as the third tier);
* sand worm (worm, Rerek's texture as the third tier);
* blue lotus / water lily;
* rat, bat, thorn bush, ooze, the chest mimics (unchanged).

Remove (model, clips, textures, sounds, table rows, map lines):

* Anubis / jackal statue (both textures) and its ranged attack code (plan anubis-ranged-attack);
* ushabti / clay figure;
* mummy and mummy priest (the only `undead: yes` rows; Turn Undead then has no target in the tables until the bog
  dead, skeletons, zombies or vampires of [Creatures](../../game-lore.md#creatures) come; its unit tests set `undead`
  by hand and stay);
* crocodile and Sobek; hippo and Seth;
* scarab, giant scarab, Khepri, and the dung ball item model;
* mimic jar;
* all of `media/models/characters/expedition` (archeologist, guard, hunter, guide, lector), their textures and sounds;
* weapon models khopesh, was sceptre, duckbill axe, epsilon axe, throwing stick, stinger;
* potion models ankh, canopic, cobra (and glass), lotus (and glass), hes, pilgrim (bottle, flask, empty bottle stay);
* container models canopic and coffin.

## Plan

* Delete the files above with `git rm` (models, `media/textures/...`, `media/sounds/...`); grep every id first
  (`content/`, `src/`, `tests/`, `tools/`, `docs/`) and drop each reference: `monsters.tsv` rows, `test-region`'s
  monster lines (place a kept monster instead where a test needs one), `textures.tsv`, `decor.tsv`, sound tables.
* Code only the removed monsters need goes: the clip sets `Roller`, `Entombed`, `EntombedRanged`
  (`src/world/tables.h`, `tables.cpp`, `model_info.h`) and their rules (RollRules, the entombed rise, Anubis's ranged
  release) with their unit tests and solved scenarios. Kept: sand burrower (worm), coiled with spit (cobra), floating
  (lotus), thrower (baboon), climbers.
* `tests/unit/md3_mesh_test.cpp` loads `ushabti.md3`: switch it to a kept MD3.
* Kept monsters: new names in `monsters.tsv` (no Egyptian or god names), the third-tier rows from the boss textures
  where a family has one; comments in code that name Apep, Rerek, Babi, Khepri, Sobek renamed to the kept names.
* Docs: design.md [Monsters](../../design.md#monsters) and the Characters line, game-lore.md Creatures, modeling.md,
  remodeling.md, development.md: drop the removed ones, no Egyptian names left. glossary.md rows of removed things go.
* `tools/media_check.py` and `make check` clean; `bin/mapcheck` clean on every map.

## Done when

`git grep -iE 'anubis|ushabti|mummy|khopesh|canopic|ankh|scarab|sobek|khepri|apep|rerek|babi\b|hippo|crocodile|archeolog'`
finds only solved and won't-do plans and the release notes.

## As built (2026-12-26)

* Removed as listed; `media/` 751 MB to 602 MB. Also gone: the textures of the potions in the removed vessels, the scripts only
  the removed models used (`humanoid_player.py`, `player_parts.py`, `props.py`), the Egyptian builders in `decor.py`,
  `items.py`, `containers.py` and `mechanism.py` (none of those models was in this game), and the clip set `ranged`, which
  only Anubis had. `RollRules` and the other rules had never been ported.
* The jump and landings: `sounds/characters/party/party_*.wav`. The cast sound was `sceptre_raise.wav`: now `items/magic/spell_cast.wav`.
* New names (the agent's, open to change): `cobra_giant`, `cobra_red` (was Apep), `scorpion_giant`, `scorpion_queen`, `worm_ringed` (was
  Rerek), `baboon_king` (was Babi, its own model). Camel spider: a family's first tier must carry its name, so `camel_spider` is
  the small one, `camel_spider_grown` the old row, `camel_spider_mother` the third. Their numbers are guesses, on no map.
* The test region: a cobra for the crocodile, a withered man for the mummy (Turn Undead's scenario), a withered keeper for the
  clay figure (35 % physical resistance).
* Kept though it looks Egyptian, as the list above does not name it: `treasure_chest` (ankh plaques; no map uses it, but `mimic.py` builds
  the mimics from it, which keep the plaques), the spare amulets (scarab, eye of Horus, djed, Montu's khopesh...; of the
  sixteen only `amulet_health` is an item), `container_table`. So the grep below still finds `items.py`, `game-lore.md`'s "no pharaohs, mummies"
  and the old-save tests.
* Old saves: kills of removed monsters stay in the state and match nothing, a removed item is dropped with a warning (tests in
  `save_game_test.cpp`, `fight_state_test.cpp`).
