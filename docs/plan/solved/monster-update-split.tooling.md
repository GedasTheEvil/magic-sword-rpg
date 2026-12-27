# Split Monsters::update and think: one function a state

Status: solved 2026-12-27. Was: draft 2026-12-27, size M, needs nothing first.

From the architecture review of 2026-12-27.

## Problem

`Monsters::update` (189 lines, complexity 164) and `Monsters::think` (190 lines, 124) in `src/world/monsters.cpp` are the two most complex functions of
the game by `make complexity`; the next is a file loader. Every behaviour so far (flyers, birds, the bog's dead, hunting wolves, monsters that fight
each other, conditions, standing horses) went into both as another branch. The file changed in 32 commits since 2026-12-12, and planned work goes
there again: `monster-time-of-day`, `nykstukai`, `fort-raid`.

## Plan

* `update` becomes a short list of steps, each a function of its own: the timers and the wasting, a corpse's fall or float, the foe and the hunt,
  `think`, the movement by state (one function each for `Chase`, `Attack`, `Shoot`, `Wander`, `Home`, `Rise`), the height of a flyer, keeping apart.
* `think` the same: one function a state that says which state comes next.
* What the steps pass on (`ground0`, `aimHeight`, `bird`, `free`) goes into one small struct a monster and frame.
* Pure moves. The order of the events and of the random draws stays: the scenarios replay the same fights.

## Must not change

Any behaviour, any number, the saves. The 65 monster and wolf unit tests stay as they are.

## Check

* `make check`; every fight scenario, the solved ones too (`tools/release_scenarios.sh`), before and after.
* `make complexity`: nothing in the file above 50.

## As built (2026-12-27)

* `Monsters::Step` (`src/world/monsters.cpp`): one monster in one update, what its steps share as members, the steps as methods; `monsters.h` only
  names it. `run` lists the steps, `think` picks the next state (`thinkFighting`, `thinkFleeing`, ...), `act` does the state (`chase`, `attack`, ...);
  `keepApart` is the pass over all of them at the end.
* Complexity: `update` 164 and `think` 124 are gone; in the file only `hit` (37) and `keepApart` (35) are above 25.
* Checked beyond the draft: a throwaway program replayed 78 seeded fights with the old and the new code (every monster row on a meadow, all
  shipped and test maps; hits, conditions, drains, an unseen party) and compared every monster's whole state, the events and the dice each tick:
  identical. Three deliberate slips (two steps swapped, a flag kept, the pack not called) were each caught.
