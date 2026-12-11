# Sun, sky and distance fog for outdoor maps

Status: solved 2026-12-11 (play-tested by the user). Was: implemented 2026-12-11, waiting for the user's play-test. Was: draft 2026-12-11, size M, needs nothing first.

## Idea

`src/render/lighting.cpp` lights dungeon-crawl's dark tombs: point lights over a dark ambient. Outdoors needs a sun (a
directional light with a day colour), a sky (a gradient or a dome) and distance fog to hide the far clip. Indoors keeps
the point lights. Shadows from the sun: `shadow_maps.cpp` has the machinery for point lights.

## Plan

* A directional sun term in the lit shader, its direction and colour from the time of day (a constant first).
* A sky gradient drawn before the world; fog towards the sky colour.
* The monsters and the ground lit by it in the region (`bin/game`, the test region). Plan map-outdoor left a stand-in:
  a bright ambient, a far point light as the sun (radius 30 km) and a haze, in `DrawScene` (`src/game/main.cpp`);
  replace it. The terrain's ambient relief (`ambientRelief` in the shader) lights its normal maps from a fixed
  tangent-space direction, which differs per surface orientation outdoors: check it under the sun.

## Implemented

* `world/daylight.*`: `Daylight` (sun direction and colour, sky ambient, zenith and horizon colours, haze) and
  `fairDay(farClip)`, a fixed afternoon sun in the south-west (bearing 215, 38 degrees up); the haze reaches 98.5 % at
  the far clip. A time of day replaces `fairDay` later. Unit tests: `tests/unit/daylight_test.cpp`.
* `Lighting::Atmosphere::sun`/`sunDir`: a directional term in the lit shader (no wrap, metal shine too); black
  indoors, so the dungeons draw as before.
* `render/sky.*`: a dome round the eye in the gradient, drawn first; the haze's colour is the horizon's.
* The stand-in in `DrawScene` is gone. `ambientRelief` under the sun lights the relief from straight out of the
  surface (the sky's light from every side), the same on any orientation; the sun term draws the light side.
* Left out: shadows from the sun (the shadow maps are cube maps for point lights; a directional map is its own plan
  when wanted).

## Play-test

* `bin/game --no-sound`: a blue sky, paler at the horizon; the far hills fade into it, no hard edge at the far clip.
* `bin/game --no-sound --yaw 180` (facing the sun): the trees and rocks are dark on the side towards you; turn round
  (`--yaw 0`): they are lit.
* `bin/game --no-sound --map content/maps/test-dungeon`: the dungeon looks as before (torches only, no sun).
