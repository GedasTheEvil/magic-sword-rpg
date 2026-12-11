# Doors, entrances, building screens and region travel

Status: draft 2026-12-11, size M, needs [map-indoor](map-indoor.feature.draft.opus.md) first.

## Idea

Connect the maps, as decided in [design.md](../design.md#maps): doors lead to a building screen or an indoor map's entrance, indoor exits lead
back, region edges lead to the neighbour region after a travel prompt.

## Plan

* `door X Z screen BUILDING` and `door X Z map NAME entrance ID` (outdoor), the same on an indoor sector wall; an
  `exit` back. Using a door (click in fixed camera mode, the use key in free mode) loads the target.
* Building screen: a stub (the building's name, a picture, a Leave option); its real content is its own plan with the
  building table.
* Region edges: walking off an edge asks "Travel to X? It takes N days."; yes loads the neighbour with the party at the
  matching edge position, moved to the nearest walkable ground.
* Unit tests: link resolution, the arrival position.

## Play-test

* `bin/game --map content/maps/test-region`: walk to the mine door and in, come back out at the same door; walk off
  the north edge and travel.
