# Monsters stronger or weaker by the time of day

Status: draft 2026-12-20, size M, needs nothing first.

## Idea

The user, 2026-12-20 (an idea for later, outside the scope then): monsters are always on their map, day and night
([design.md](../design.md#monsters), No hidden monsters), but the time of day may make them stronger or weaker.

## Plan

* `monsters.tsv`: a column naming when a monster is at its best and its worst (`night`, `day`, `dusk`; empty: no
  change), and a table of what that does (MM-like steps: attack, damage, sight, speed, a resistance), balanced there.
  Agent's first set: wolves and the dead stronger at night (sight and attack), bats weaker by day, the dead weaker in
  full daylight.
* The time of day is the game's clock (plan time-of-day); the bonus is read when a monster attacks or sees, no saved
  state.
* The right-click info on a monster (Identify Monster, plan identify-monster) names it ("stronger at night").
* Unit tests: the numbers by hour, the empty column changes nothing.

## Decided

With the user, 2026-12-27: wolves and the dead stronger at night, bats weaker by day, the dead weaker in full daylight. Mild numbers.

## Play-test

* A play script with wolves at noon and at midnight: at night they notice the party from farther and hit harder.
