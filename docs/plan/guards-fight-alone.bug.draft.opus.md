# A town guard attacked fights alone, and it costs no reputation

Status: draft 2026-12-30, size S, needs nothing first.

Found by the release run for 0.63.0 (2026-12-30), which it blocks: the version is on `main`, not tagged.

## Repro

`tools/run_scenarios.sh tests/scenarios/solved/leitis-guards-fight.txt`: at Kernavė's castle gate, Q at a Leitis. Fails every time. The end of
`medvegalis-fort-life` fails the same way.

## Expected

Every walker turns hostile, the other guards too, the map remembers it, and the reputation falls (plans leitis-guards,
village-guards, fort-guards; [combat.md](../design/combat.md)). Only an outlaw, Kiaunė before the bandit lair, fights alone at no cost
(plan [bandit-lair](solved/bandit-lair.feature.md)).

## Actual

The one guard turns hostile, 16 walkers stay as they are, no reputation is lost. So a town's guards can be killed one by one for nothing.

## Cause

Since bandit-lair (b5010ff4) the attack on a walker in `src/game/exploration.cpp` takes whoever `fights` as a monster of the temper `Hostile` for an outlaw
(`leaveAlone`). The guards' rows are hostile too: `baltic_guard` (13 people), `leitis_guard` (4), `order_guard` (5), `slav_guard` (3);
`bandit` (Kiaunė) is the only outlaw.

## Fix

Say who is an outlaw in the data, not by the temper: a column or flag in `npcs.tsv`, or one in `monsters.tsv` for the bandits' and thieves'
families. The question is a function in `src/rules/`, so that a unit test reaches it.

## Fixed when

* A unit test (names the plan): of all walkers with `fights`, only Kiaunė is an outlaw; it fails before the fix.
* `leitis-guards-fight`, `bandit-lair-door` pass, and `medvegalis-fort-life` once its count on line 11 is 15 instead of 14
  (that part is out of date: Kiaunė walks on that map since bandit-lair).

## Play-test

* Kernavė's castle gate, shoot at a Leitis: the others come too, the people turn, the Stats page shows the lost reputation.
