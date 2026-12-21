# Rank trainers: expert, master and grandmaster taught for gold

Status: draft 2026-12-20, size M, prio high, needs nothing first.

## Idea

Found 2026-12-20: `canRaiseRank` exists but no one in the game teaches a rank; a skill's rank changes only by the
debug gift. The rule is decided ([design.md](../design.md#party), Skills; `skill_ranks.tsv`): a town's trainer
teaches the next rank for gold once the skill's level reaches the rank's (expert 4, master 7, grandmaster 10), up to
the class's maximum; masters of the magic schools by the path (plan [path-choice](path-choice.feature.draft.opus.md)).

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

* A play script with a Sorcerer at fire level 4 in Laumkiemis: Ugnė teaches expert for gold; at level 3 she refuses
  and says why. Žieda teaches alchemy expert the same way.
