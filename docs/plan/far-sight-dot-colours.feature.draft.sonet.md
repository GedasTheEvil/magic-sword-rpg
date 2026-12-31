# Far Sight: light-green dots for the friendly, red for enemies, yellow for the dead

Status: draft 2026-12-31, size S, needs nothing first.

## Idea

The user, 2026-12-31: Far Sight shows light-green dots instead of red for monsters and walkers that are friendly. Red
remains for enemies only. Yellow for dead bodies.

## Today

* `Fight::minimapDots` (`src/game/fight.cpp`): every living monster is red; from master the not hostile ones are yellow;
  from expert the unlooted corpses are grey-brown. Colours: `MONSTER_DOT`, `PEACEFUL_DOT`, `CORPSE_DOT`
  (`src/game/party_hud.cpp`).
* Walkers (villagers in the streets) have no dot at all: they are no monsters until attacked.

## Plan

Points marked (assumed) are the agent's reading, not the user's word.

| Dot | Who | From rank |
|---|---|---|
| red | living monsters that `threatens` (`world/monsters.h`): hostile, or on the party just now | normal |
| light green | the other living monsters (calm animals, those fighting for the party), and all walkers | normal (assumed) |
| yellow | unlooted corpses | expert, as today |

* The friendly colour comes at every rank (assumed): at master only, as today, red would still mean a deer at normal.
  Master then adds nothing of its own to Far Sight.
* Use `threatens`, not `Monster::hostile`: an animal that fights back turns red while it is on the party, a monster that
  fights for the party (`fightsFor`) is green.
* Walkers: `Exploration::followMinimap` adds each of `p_.villagers` (`count()`, `walker(i)`) to the green dots while Far
  Sight is on. Once attacked they join the fight as hostile monsters and turn red by themselves.
* Colours: `PEACEFUL_DOT` light green (say 0.55, 0.95, 0.45), `CORPSE_DOT` the old yellow (0.95, 0.85, 0.2). The green must
  read on grass and forest tones and beside the dark green `DECOR_DOT`: check a shot, brighten it if it does not.
* Unchanged: armed traps red, shut secret doors white (grandmaster).
* The choice of the dot (monster, rank: red, green, yellow, none) goes to a GL-free function in `src/rules/` or
  `src/world/`, with unit tests: hostile, calm, an animal fighting back, one fighting for the party, a corpse at normal
  and at expert, a looted corpse.
* Docs: `design/magic.md` (As built, the minimap line), the comments in `fight.h` and `party_hud.*`. The text in
  `spells.tsv` ("more by rank") stays true.
* Plan [minimap-zoom](minimap-zoom.feature.draft.opus.md) touches the same dots (how far they show); neither needs the other.

## Play-test

* Cast Far Sight in Laumkiemis: the villagers in the street and the hens are light green; by the
  granary the giant rats are red, the small ones (`temper` peaceful) green until attacked.
* Kill a rat (Air magic at expert): its body is a yellow dot until looted.
* Attack a calm animal that fights back: its dot turns from green to red.
