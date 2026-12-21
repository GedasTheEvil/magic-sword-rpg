# Identify Monster skill: the monster info screen shows what the party knows

Status: solved 2026-12-21 (play-tested by the user). Was: implemented 2026-12-21, waiting for the user's play-test. Was: draft 2026-12-15, size M, prio high, needs [monster-info](monster-info.feature.md) first.

## Idea

The user, 2026-12-15 (monster-info's open question): MM6-8's Identify Monster, a misc skill. Until it comes the
monster info screen shows every value; with it, a value the party does not know shows "?".

## Plan

* A skill `identify_monster` (SKILL_NAMES, `party_tables`, the classes that learn it, a trainer; design.md Party), as
  Identify item: the party's best level and rank counts.
* What it shows by rank (MM's): none: the name and the health bar; normal: hit points, armour; expert: attack,
  damage, spells; master: resistances; grandmaster: effects too. Or a power check as Identify item's (the monster's
  level against skill level x rank): the implementer's choice, write it into design.md.
* **Decided** (the user, 2026-12-21): by rank (MM's table above), of the **active (selected) character**, not the
  party's best. Classes (tier 1 / tier 2 / Light / Dark): Hunter expert / master / grandmaster / grandmaster;
  Herbalist expert / master / master / grandmaster; Sorcerer expert / master / master / master; Fighter normal /
  expert / expert / expert; Missionary normal / expert / expert / expert.
* The info screen (plan monster-info) draws "?" for each value not known; the rule a pure function (a unit test per
  rank).
* Left out (implemented 2026-12-21): a look trains nothing, no sound and no portrait reaction; the trainer who teaches
  the skill comes with plan [skill-teachers](../skill-teachers.feature.draft.opus.md); until then the Hunter and the
  Herbalist may pick it at creation.
* Open: does a failed look train anything, a sound or a portrait reaction as MM's (a character grins when it learns
  something)?

## Play-test

* `bin/game --play tests/play/identify-monster.txt` (rats in view, one character with Identify Monster): hold the
  right button on a rat: the numbers its rank allows, "?" for the rest.
