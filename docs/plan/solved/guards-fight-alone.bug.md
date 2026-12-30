# Anybody of a town attacked fights alone, and it costs no reputation

Status: solved 2026-12-30 (play-tested by the user). Was: implemented 2026-12-30, waiting for the user's play-test. Was: draft 2026-12-30, size S, needs nothing first.

Version 2 of this draft (2026-12-30): not the guards only, as the slug says, but every person who walks outside. Found by the run of the
solved scenarios for 0.63.0, whose version is on `main`, not tagged.

## Repro

Each fails every time (`tools/run_scenarios.sh tests/scenarios/solved/NAME.txt`):

| Scenario | Attacked | Seen |
|---|---|---|
| `village-walkers-attack` | a villager in Laumkiemis | the other 11 walkers stay |
| `reputation` | a villager in Laumkiemis | 11 walkers stay, reputation 0 instead of -20 |
| `village-guards` | Norbutas, a village guard | 11 walkers stay |
| `leitis-guards-fight` | a Leitis at Kernavė's castle gate | 16 walkers stay, 1 hostile |
| `medvegalis-fort-life` (its end) | Medvėgalis' people | 14 walkers stay, 1 hostile |

## Expected

All walkers of the map turn hostile, the map remembers it, the reputation with its faction falls by 20
(`REPUTATION_ATTACK`; plans village-walkers, village-guards, leitis-guards, reputation). Only an outlaw, Kiaunė before the bandit lair, fights alone at
no cost (plan [bandit-lair](bandit-lair.feature.md)).

## Actual

Only the one attacked turns hostile, nothing is remembered, no reputation is lost: a town can be killed one by one for nothing.

## Cause

Since bandit-lair (b5010ff4), `Exploration::attackKey` (`src/game/exploration.cpp`) takes a walker for an outlaw when the monster they fight as has the
temper `Hostile`. An empty `fights` cell means `villager` (`src/world/tables.cpp`), and that row is hostile, as are `baltic_guard`, `leitis_guard`,
`order_guard` and `slav_guard`. So the test is true for everybody.

## Fix

1. Say it in the data: a column `outlaw` (`yes`) in `monsters.tsv`, on the bandits' and thieves' rows (families `bandit`, `bandit_leader`,
   `thief`); its line in the table's comment and its reader.
2. The question as a function in `src/rules/` (is this walker an outlaw), which `attackKey` asks instead of the temper. The rest of `attackKey` stays.

Look also at `FightState::join` when a town is hated or was provoked (`villagers.leave()`): Kiaunė then joins Medvėgalis' people. Not checked
whether that shows in play; leave it unless it is wrong.

## Fixed when

* A unit test that names the plan, on the shipped tables: of all rows of npcs.tsv only `kiaune` is an outlaw; a villager with an empty `fights` and one
  guard of each people are not. It must fail with the old test (the temper).
* The five scenarios above and `bandit-lair-door` pass. In `medvegalis-fort-life` line 11 expects 14 walkers and there are 15: out of date,
  Kiaunė walks on that map since bandit-lair.

## Play-test

`tests/play/guards-fight-alone.txt`: the village street of Laumkiemis, a bow on Darius.

* Q at a villager: everybody turns on the party, the message tells of the reputation, the Stats page shows it.
* The same before Kernavė's castle gate (a second start, `guards-fight-alone.kernave.txt`): all the Leitis come.
* Kiaunė before the lair south of Medvėgalis (a third start, `guards-fight-alone.kiaune.txt`): he alone fights, the reputation stays.
