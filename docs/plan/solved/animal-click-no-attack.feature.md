# Clicking a village animal does not attack it: animals cannot talk

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-18, size S, needs nothing first.

## Idea

The user's ask (2026-12-18): a click on a village animal (dog, cow, hen, goat, crow, sparrow: a `timid` monster, plan
village-animals) no longer attacks it. It shows a message instead: "<Name> can't talk" (animals can't talk), the way a
click on a villager talks to them.

## Plan

* `Exploration::clickView` (`src/game/exploration.cpp`): a click on a living monster whose temper is `Temper::Timid`
  puts `ui::message(name + " can't talk")` and does not call `fight.attack`. Corpses still loot, aimed spells still
  aim (an aimed spell is a deliberate act).
* Q (`attackKey`) still attacks the closest monster, timid ones too: the deliberate way to hit an animal stays. Check
  Q's pick skips nothing new.
* Free look (crosshair): same rule for the crosshair click.
* The decision (click on an animal: no attack, "can't talk"; Q still hits it) into docs/design.md next to the timid
  rule.
* Test: the click's choice as a pure function if one fits (monster temper -> attack or message), unit-tested; else a
  scenario `tests/scenarios/animal-click-no-attack.txt` that clicks a cow and expects it unhurt and not fleeing.

## Play-test

* `bin/game --play tests/play/animal-click-no-attack.txt` (in Pagirys by the pen): click a cow, a goat, a hen, a dog:
  each says "... can't talk", none is hit or runs.
* Press Q near one: it is attacked and flees, as before.
* You start in the pen (cows, goats); the hens and the dog are in the yard south-east of its gate.
