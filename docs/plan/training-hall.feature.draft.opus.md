# Training hall: levels for gold, skill points, health and mana

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

Found 2026-12-20 (the project's gaps): experience piles up and the Stats page says "a training hall trains it", but
nothing raises a character's level, and skill points come only from the debug option. With no level-ups, nothing
else in the progression (skills, ranks, promotions) can happen in play. The rule is decided in
[design.md](../design.md#party) (Levels at a training hall); this plan builds it.

## Plan

* A training hall is a building screen (`buildings.tsv`) with a `trains MAX` line or column: it trains the next
  level of a character with enough experience (the table's threshold, `canTrain`) for gold, up to MAX.
* Price per level: a table (MM's: grows with the level), balanced there.
* A level up: `level + 1`; skill points (MM's: a table per level, e.g. 5 plus a step every 10 levels); health and mana
  maxima by the class gain and the endurance or casting bonus ([design.md](../design.md#party)); the message line and
  the face's smile. One level per click; a character with experience for several needs several.
* Where: Laumkiemis gets a small one (agent's default: the elder's house or a new "training ground" by the fire
  altar, trains up to level 5), so the first village has progress; Kernavė's hall trains higher (a row now, its
  building with plan kernave-districts).
* Save: level, skill points and maxima are saved already; check, a new tag only if something new is kept.
* Unit tests: the level, points, health and mana after training; the hall's cap; not enough gold or experience.

## Open questions

* The first hall: where in Laumkiemis, and its cap (5?).
* Skill points per level (MM6 gave 5 + level / 10).

## Play-test

* A play script with a character at enough experience in Laumkiemis: the hall trains a level for gold; skill points,
  health and mana go up; the next level refuses without the experience.
