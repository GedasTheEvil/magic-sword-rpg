# Rank trainers: expert, master and grandmaster taught for gold

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio high, needs nothing first.

## Idea

Found 2026-12-20: `canRaiseRank` exists but no one in the game teaches a rank; a skill's rank changes only by the
debug gift. The rule is decided ([design.md](../../design.md#party), Skills; `skill_ranks.tsv`): a town's trainer
teaches the next rank for gold once the skill's level reaches the rank's (expert 4, master 7, grandmaster 10), up to
the class's maximum; masters of the magic schools by the path (plan [path-choice](../path-choice.feature.draft.opus.md)).

## Plan

* A person's talk file teaches a rank as it teaches a knowledge (`teaches` lines): `trains SKILL RANK` (a tile per
  skill and rank, for the selected character; the refusal says why: level too low, class cannot, the rank before is
  missing, gold).
* Prices per rank (a column of `skill_ranks.tsv`), balanced there.
* Laumkiemis has three expert teachers, no more (the user, 2026-12-20): fire (the fire keeper Ugnė, Guild of Fire),
  air (the wind reader Audrius, Guild of Air), alchemy (the herb woman Žieda). Every other skill's trainers, and
  every master and grandmaster, come with the town plans (plan kernave-guilds names them); the play scripts use the
  three.
* Master of a magic school checks the path (plan path-choice); until it exists, master of a magic school is refused
  ("not before the party chooses its path").
* Unit tests: each refusal; the rank and gold after; the class's maximum.

## Play-test

`bin/game --play tests/play/rank-trainers.txt` (Ugnė), `bin/game --play tests/play/rank-trainers.zieda.txt` (Žieda),
`bin/game --play tests/play/rank-trainers.audrius.txt` (Audrius).

* F at the guild's door, 4 for Eglė, More: her tile is grey, "Expert needs Fire magic level 4".
* Leave, raise Fire magic to 4 on her Skills page, talk again: "Expert Fire magic for 500"; a click takes 500 gold, the
  Skills page says Expert, the tile "Eglė is an expert in Fire magic".
* 1 for Darius (a Fighter): no fire tiles at all.
* Audrius: 4 (Eglė, Air magic 4), More: expert for 500 gold.
* Žieda the same with 2 (Rūta, Alchemy 3, points for 4); for 4 (Eglė) "No Sorcerer is an expert in Alchemy".

## As built

* Prices: expert 500, master 2000, grandmaster 5000 (`skill_ranks.tsv`, `price`), fixed: nothing makes
  them cheaper or dearer, not Merchant either (the user, 2026-12-22).
* A skill the class cannot learn at all has no tile (as Learn); a rank above the class's maximum has a greyed one.
* A guild's trainer teaches only its members (Ugnė, Audrius), as a new skill.
* Grandmaster of a magic school is refused as master is, until plan path-choice.
