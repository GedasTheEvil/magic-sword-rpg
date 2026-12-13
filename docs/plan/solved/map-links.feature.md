# Doors, entrances, building screens and region travel

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size M, needs [map-indoor](map-indoor.feature.md) first.

## Idea

Connect the maps, as decided in [design.md](../../design.md#maps): doors lead to a building screen or an indoor map's entrance, indoor exits lead
back, region edges lead to the neighbour region after a travel prompt.

## Plan

* `door X Z screen BUILDING` and `door X Z map NAME entrance ID` (outdoor), the same on an indoor sector wall; an
  `exit` back. Using a door (click in fixed camera mode, the use key in free mode) loads the target.
* Building screen: a stub (the building's name, a picture, a Leave option); its real content is its own plan with the
  building table.
* Region edges: walking off an edge asks "Travel to X? It takes N days."; yes loads the neighbour with the party at the
  matching edge position, moved to the nearest walkable ground.
* Unit tests: link resolution, the arrival position.

## Choices (the implementer's, 2026-12-11)

* Maps name each other by their directory in `content/maps/`. The indoor way back is its own keyword, `exit SECTOR
  EDGE map REGION [entrance ID]`: regions have no named entrances, so the party comes out at the region's door that
  leads to this map (to that entrance, if named). Region doors got `[yaw DEG]`, the way out: the party stands 2 m in
  front of the door that way.
* Use: F or Enter (Space jumps, E strafes), and a left click on the view in the fixed mode; the door in reach (2.5 m)
  and in view (60 degrees either side), not a pick under the pointer. Its name shows on the message line as it comes
  in reach ("Smithy test: F to enter").
* The edge asks within 0.6 m of it, once; after a no, again after 3 m away. The arrival is 2 m inside the opposite
  edge, as far along it, the same yaw. All arrivals go to the nearest walkable ground (a ring search: footing, no wall
  or box, no water deeper than wading). The days pass no time yet (no calendar).
* The building screen and the prompt share one dialog page (`ui::dialogLayout`), drawn apart from the party bar
  (`game/link_screens.*`). The building's name comes from its id; its picture is a drawn house.
* A map that fails to load, or an arrival without ground, keeps the party where it is with a message (and the errors
  in game.log). The unit test walks every door, exit and edge of the shipped maps to an arrival: a first piece of
  map-check's "link without its way back".
* Content: test-region's mine door (between standing stones at the west hill's foot, 118 212) into test-dungeon's
  `south` entrance; test-dungeon's doorway alcove behind it with a plank door (`door_wood`, new texture) out; test-north
  (region_gen.py, seed 11) on the north edge with an inn door (`inn_north`); test-region's stand-in east edge is gone.
* Found and fixed on the way: `--at` indoors never found a floor (its feet were so high no sector had headroom).

## Play-test

`bin/game --map content/maps/test-region --at 118 222 --yaw 0`

* Walk north between the two standing stones: "Test dungeon: F to enter"; F (or a click) takes you into the dungeon's
  entry room.
* Turn round, walk into the doorway behind you to the plank door, F: you come out south of the mine door, looking south.
* Walk east to the smithy door by the lake shore (240 240), F: the smithy's screen; Leave (or Escape) closes it.
* Walk north off the map's north edge: "Travel to Test north? It takes 1 day." No keeps you; Yes takes you to
  test-north's south edge; its inn door works, its south edge leads back.
