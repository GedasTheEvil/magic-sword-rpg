# Rank trainers: expert, master and grandmaster taught for gold

Status: draft 2026-12-20, size M, needs nothing first.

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
* First trainers in Laumkiemis (expert only; agent's default): the smith Tautvydas (sword, axe, mace, light and medium
  armour, shield, repair), the hunter Eitvilas (bow, spear, dagger), the herb woman Žieda (alchemy, body), the
  guilds' people (Ugnė fire, Audrius air), Brother Anselm (spirit, mind, identify item). Master and grandmaster
  trainers come with the town plans (plan kernave-guilds names them).
* Master of a magic school checks the path (plan path-choice); until it exists, master of a magic school is refused
  ("not before the party chooses its path").
* Unit tests: each refusal; the rank and gold after; the class's maximum.

## Play-test

* A play script with a character at skill level 4 in sword: Tautvydas teaches expert for gold; at level 3 he refuses
  and says why.
