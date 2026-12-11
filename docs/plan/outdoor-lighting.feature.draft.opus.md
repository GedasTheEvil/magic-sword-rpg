# Sun, sky and distance fog for outdoor maps

Status: draft 2026-12-11, size M, needs nothing first.

## Idea

`src/render/lighting.cpp` lights dungeon-crawl's dark tombs: point lights over a dark ambient. Outdoors needs a sun (a
directional light with a day colour), a sky (a gradient or a dome) and distance fog to hide the far clip. Indoors keeps
the point lights. Shadows from the sun: `shadow_maps.cpp` has the machinery for point lights.

## Plan

* A directional sun term in the lit shader, its direction and colour from the time of day (a constant first).
* A sky gradient drawn before the world; fog towards the sky colour.
* The monsters and the ground lit by it in the bootstrap scene.

## Play-test

* `bin/game`: the monsters are lit from one side by the sun, the ground fades into the sky in the distance.
