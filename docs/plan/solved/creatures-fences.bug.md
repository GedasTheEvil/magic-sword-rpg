# Animals, walkers and monsters pass fences or push at them

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size M, needs nothing first.

Reported by several lanes, 2026-12: horses leave their paddock, hens walk through fences.

## Repro

1. Kernavė, the duke's paddock (304 to 330, 241 to 254): hit a horse, run after it to the fence, away from the gap.
2. Belozersk, the yards behind board fences: chase a hen.
3. Kernavė, the walker Mechtild (326, 293), left alone for some minutes.

## Expected

A fence stops an animal, a walker and a monster as it stops the party. They go round through a gap or a gate; where
there is none they stop and stand.

## Actual

Measured on the four towns before the fix (each farm animal chased for 40 s): a third of them went through a fence, a
palisade or a house wall. Left alone, none did.

* The step itself (`moveBody` over `ObstacleGround`) is stopped by the boxes. What is not: the push that keeps the
  creatures apart from the party and from each other (`Monsters::update`'s end) moves them straight, through anything.
  The party running at 7 m/s presses a fleeing animal through the fence.
* `WalkGrid` closes a 2 m cell only when its middle lies in a box. A fence is 0.2 m thin: no cell sees it. So `straight`
  and `path` lead through it, and the creature pushes at it for ever: an animal on its way home (most of them never came
  back), a walker (Mechtild: 6 minutes at one wall), a hunter that does not go round.
* A fleeing one with a wall ahead turned left and right at every frame.

## Plan

1. `WalkGrid` knows the walls (the boxes that stop a body): 1 m cells outdoors, so a gap of 2 m has a way through; the
   step between two cells shut where the line between their middles passes a wall nearer than a body's radius; `straight`
   exact against the walls.
2. No way to the goal: found at once (areas that hang together), then the nearest place in its own area; it stands there.
3. The push apart moves with `moveBody`, so walls stop it.
4. The flight: straight away where that is free (as before), else the way that gets it farthest, kept for a while;
   cornered it stands.
5. `mapcheck`: a walker's way between two of its points that no gap opens is an error with the place it is shut.

## Done, and the choices (open to change)

* The grid is its own file now (`world/walk_grid.*`), one for monsters, animals and walkers, outdoors and indoors.
  `path` ends at the nearest place in reach when there is no way; `reaches` tells the two apart.
* Ground too steep to walk up is shut for ways in both directions; the party cannot press one over a cliff's edge.
* One held a second off its way by another that stands there goes for the next point; a walker held a second stands and
  goes for its next one. Two path searches at most in one update, a pack shares them out.
* No creature of a group is placed in a wall or behind it. `mapcheck` also reports one whose line stands in a wall.
* Maps: Medvėgalis, the crows out of an altar post's box and the hens out of a house's wall; Belozersk, the boy
  Tretyak's path 2 m south of Putyata's (they met on one line, each turned back, neither round ever closed).
  Ritterburg and Laumkiemis: nothing found.
* Scenario fields `monster_x`, `monster_z`: the living monster nearest the party.
* Not changed: a bite in reach goes through a fence (reach 1.5 to 2 m), as before.

Cost, before and after (own bench, the machine half busy): the grid 1 to 2 ms, now 19 to 25 ms, built twice at a
region's load. An update of all creatures: Kernavė (42 monsters, 15 walkers) 1.65, now 1.38 ms; Belozersk 1.51, now
1.34 ms. Every monster of the map hunting at once: Kernavė 2.6, now 1.9 ms, the worst frame 29, now 19 ms; Belozersk 1.9, now
1.2 ms, the worst 17, now 11 ms. Most of an update is `ObstacleGround`, which looks at every box of the map for each step.

## Fixed when

* A test that names the plan fails before the fix and passes after it.
* A horse chased inside Kernavė's paddock stays inside (scenario).
* Every walker's round in every town closes; the harnessed horses come back between the shafts.
* A pack of wolves in the open behaves as before; the grid's cost at load and per frame is measured.

## Play-test

* Kernavė, in the duke's paddock: hit a horse (Q) and run after it to the fence. It runs along the fence or stands in the
  corner, it never passes through; by the gap it may leave.
* Walk off towards the square and come back: the horses are at their place again, through the gap.
* The hens behind the fences: the same.
