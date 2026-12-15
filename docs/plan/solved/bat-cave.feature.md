# The bat cave near the first village

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-13, size L, needs first: [village-map](village-map.feature.md).

## Idea

The first map's small indoor map ([design.md](../../design.md#first-map)): a cave whose mouth is the rock outcrop at the
hill fort's foot in the village region (Pagirys) (plan village-map). The bats of the village quests live here.

## Plan

* `content/maps/<cave>/indoor.map` (plan map-indoor's format): a mouth passage, two or three rough chambers at
  different floor heights, a low crawl or a ledge to make it more than a corridor, a dead end with a chest spot for
  the quest's reward (the chest: later). Small: walked through in two or three minutes.
* Rock textures for walls, floor and ceiling (textures.tsv; new ones if dungeon-crawl's stone looks built, not
  natural). Dim: one or two light spots (daylight at the mouth, a glowing fungus or a torch an earlier visitor left).
* Bats placed: `bat` in the first chambers, `bat_giant` deeper.
* The link: `door X Z map <cave> entrance mouth` at the outcrop in the region, the cave's `exit` back to it.
* `bin/mapcheck` without error or warning on both maps.
* Tests: a scenario through the region's door into the cave and back out.

## As built

* Grew from M to L: indoor maps had no monsters. `monster ID X Y Z [count N] [radius R]` in indoor.map (y: the room's
  height, where rooms overlap), checked as decor (its id, in a sector) and by the map checker (in reach on its floor).
  `MonsterGround` (src/world/monsters.h) is the map the monsters live on, a region or an indoor map: the floor under a
  point, the room's top, the line of sight (indoors every 0.25 m inside a sector: the rock between rooms hides),
  the placed monsters. `WalkGrid` indoors: half-metre cells over the sectors' floors (the lowest where rooms overlap:
  one level, galleries later), a step or a slope between two. Indoors flyers do not fly straight: they path on the
  grid and move as walkers (walls stop them), under the ceiling. `FightState` holds a `MonsterGround` instead of a
  region; the villagers still join outdoors only. Unit tests: tests/unit/monsters_indoor_test.cpp.
* `content/maps/bat-cave/indoor.map`: the mouth (daylight, the exit west), a slope 1.5 m down to the first chamber
  (3 bats, a glowing fungus light), a 2.1 m high crawl a metre down to the second chamber (2 giant bats, a torch), a
  step up to the nook at the dead end (a bat; the chest's spot at 38.5, 25.5, the chest later). Ambient 0.25.
* Textures `cave_wall`, `cave_floor`, `cave_ceiling` (tools/textures/surfaces.py): natural grey-brown rock with damp
  streaks, earth and grit with bare rock and pebbles; dungeon-crawl's stone looked built.
* Pagirys: `door 59 119 map bat-cave entrance mouth yaw 90`, at the foot of the outcrop's cliff. No cave-mouth model:
  the door is a spot at the rock face (its name shows when in reach).
* tools/map/render.py draws an indoor map's monsters. Scenario: tests/scenarios/solved/bat-cave.txt.

## Play-test

`bin/game --play tests/play/bat-cave.txt` (in front of the outcrop at the hill fort's west foot)

* F enters the bat cave; the mouth is lit by daylight, the cave dim, the walls natural rock.
* Walk east down into the first chamber: three bats come for the party, fly under the ceiling, bite; kill them.
* Through the low crawl in the chamber's south side, down to the second chamber (giant bats, a torch), then the nook.
* Back to the mouth: F at its west wall leads out to the outcrop.
