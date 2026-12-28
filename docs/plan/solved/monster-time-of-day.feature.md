# Monsters stronger or weaker by the time of day

Status: solved 2026-12-28 (play-tested by the user). Was: implemented 2026-12-27, waiting for the user's play-test. Was: draft 2026-12-20, size M, needs nothing first.

## Idea

The user, 2026-12-20 (an idea for later, outside the scope then): monsters are always on their map, day and night
([design.md](../../design.md#monsters), No hidden monsters), but the time of day may make them stronger or weaker.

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

## Decided by the agent

Open to change; the rule as built: [design.md](../../design.md#monsters), By the time of day.

* Two columns in monsters.tsv, `stronger` and `weaker` (`night`, `day`, `dusk`, `daylight`; empty: no change), and
  `content/tables/monster_hours.tsv` with one row for each: stronger +30 % sight, +20 % attack, +15 % damage; weaker
  -25, -20, -15 %. One set of steps for all: a percentage suits a rat-sized number and a ghost's alike.
* Night is the clock's "night" (from 45 minutes after sunset to 45 before sunrise), day the sun fully up. Dawn and dusk belong to
  neither: the table's own numbers. No shipped monster uses `dusk` yet.
* Indoors night and day go by the clock: a bat sleeps in its cave by day, the dead of the bog cave and the fire proving
  grounds are stronger at night. `daylight` needs the open sky: down there the dead are never weaker.
* Damage is a bonus on the dice (2d4 at night 2d4+1), so the info box can tell it; shots and spells too. A small one may
  round to nothing (a bat's 1d4).
* Sight also scales `rise`, else the lying dead would notice nobody from farther.
* Speed and resistances have no step: speed also sets a monster's recovery and its feet, and a resistance would change the
  party's hits.
* The info box: "Stronger: at night", "Weaker: in daylight" from expert Identify monster, as the attack and the damage,
  which it shows as they are at this hour.

## Play-test

* Noon (the first command): a wolf stands 21 m to the north and does not mind you. Hold the right button on it
  (character 2 is an expert at Identify monster, key 2): "Stronger: at night", attack 8, damage 2d4. Walk up: it comes at
  about 18 m.
* Midnight (the second): the same wolf notices you at once and comes; its box says attack 10, damage 2d4+1, and it hits a little
  harder and more often.
* By night in Raganų raistas (Pagirys) the dead stand up from about 12 m, by day only from about 7.
