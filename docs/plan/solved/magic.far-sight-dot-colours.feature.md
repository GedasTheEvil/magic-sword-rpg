# Far Sight: dots by colour for friends, enemies, the dead, items, traps and chests

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2026-12-31, size S, needs nothing first.

## Idea

The user, 2026-12-31: Far Sight shows light-green dots instead of red for monsters and walkers that are friendly. Red
remains for enemies only. Yellow for dead bodies.

The same day: items show blue, traps and chests light blue, once the rank of Air is reached: expert adds the items, master
the traps and chests.

## Today

* `Fight::minimapDots` (`src/game/fight.cpp`): every living monster is red; from master the not hostile ones are yellow;
  from expert the unlooted corpses are grey-brown. Colours: `MONSTER_DOT`, `PEACEFUL_DOT`, `CORPSE_DOT`
  (`src/game/party_hud.cpp`).
* At grandmaster `Exploration::followMinimap` (`src/game/exploration.cpp`) adds the armed traps (red, `MONSTER_DOT`) and
  the shut secret doors (white). Items and chests have no dot.
* Walkers (villagers in the streets) have no dot at all: they are no monsters until attacked.

## Plan

Points marked (assumed) are the agent's reading, not the user's word.

| Dot | Who | From rank |
|---|---|---|
| red | living monsters that `threatens` (`world/monsters.h`): hostile, or on the party just now | normal |
| light green | the other living monsters (calm animals, those fighting for the party), and all walkers | normal (assumed) |
| yellow | unlooted corpses | normal (the user; expert today) |
| blue | items on the ground: lying ones (`ForageSpot::lying`), and plants to forage (assumed) while `canForage(party)` | expert |
| light blue | armed traps, and chests not `empty` (`ChestState`) | master (traps: grandmaster today) |
| white | shut secret doors | grandmaster, as today |

* The friendly colour comes at every rank (assumed): at master only, as today, red would still mean a deer at normal.
* Use `threatens`, not `Monster::hostile`: an animal that fights back turns red while it is on the party, a monster that
  fights for the party (`fightsFor`) is green.
* Walkers: `Exploration::followMinimap` adds each of `p_.villagers` (`count()`, `walker(i)`) to the green dots while Far
  Sight is on. Once attacked they join the fight as hostile monsters and turn red by themselves.
* Colours: `PEACEFUL_DOT` light green (say 0.55, 0.95, 0.45), `CORPSE_DOT` the old yellow (0.95, 0.85, 0.2). The green must
  read on grass and forest tones and beside the dark green `DECOR_DOT`: check a shot, brighten it if it does not.
* Items: `g.forage.spots()` not `picked(i)`. Later things to pick up (plan map-items) join by the same list.
* Chests: `g.chests.chests()`, shut or with something left in; an emptied one has no dot. A chest with an armed trap gets
  one dot, not two. One behind a shut secret door shows too (assumed), as the traps do, perceived or not.
* New colours `ITEM_DOT` blue (say 0.2, 0.4, 1) and `TRAP_DOT` light blue (say 0.55, 0.85, 1), for traps and chests; traps no
  longer use `MONSTER_DOT`. The blue must read on the minimap's water, the light blue apart from the white secret doors:
  check shots outdoors by a lake and in a dungeon.
* Draw order, the last on top: items, corpses, traps and chests, secret doors, friendly, enemies.
* The choice of the dot (monster, rank: red, green, yellow, none) goes to a GL-free function in `src/rules/` or
  `src/world/`, with unit tests: hostile, calm, an animal fighting back, one fighting for the party, a corpse at normal,
  a looted corpse; an item, a plant without Foraging, a picked one; a trap armed and spent; a chest shut,
  half emptied, empty, trapped (one dot); those from expert up
  each at the rank below its own and at its own.
* Docs: `design/magic.md` (As built, the minimap line), `design/maps.md` (Far Sight at grandmaster: traps now at master), the comments in `fight.h` and `party_hud.*`. The text in
  `spells.tsv` ("more by rank") stays true.
* Plan [minimap-zoom](ui.minimap-zoom.feature.md) touches the same dots (how far they show); neither needs the other.

## Play-test

* Cast Far Sight in Laumkiemis: the villagers in the street and the hens are light green; by the
  granary the giant rats are red, the small ones (`temper` peaceful) green until attacked.
* Kill a rat (Air magic at normal is enough): its body is a yellow dot until looted.
* Expert, with a herbalist: the plants are blue, gone once picked.
* Master, in a dungeon with traps and chests: both light blue; a chest emptied or a trap disarmed loses its dot.
* Grandmaster: the secret doors white, as before.
* Attack a calm animal that fights back: its dot turns from green to red.
