# Guild houses of water, earth, body, spirit and mind

Status: solved 2026-12-22 (play-tested by the user). Was: implemented 2026-12-22, waiting for the user's play-test. Was: draft 2026-12-20, size M, prio medium, needs nothing first.

## Idea

Split from [kernave-city](kernave-city.feature.md) (2026-12-20). Each guild has its own house (its own
model; design.md Magic guilds): Fire and Air exist (Laumkiemis); Kernavė holds every school's guild (plan
kernave-guilds).

## Plan

* Five new models (Blender 5, docs/modeling.md; as `build_guild_fire`, `build_guild_air` in
  `tools/blender/models/village.py`), each telling its school at a glance (the implementer's look, e.g. water: by the
  river, a well and blue cloth; earth: half sunk in the ground, stone; body: herbs drying under the eaves; spirit:
  carved posts, a high roof; mind: a quiet house with a closed yard), `decor.tsv` rows with boxes and doors, and
  their `buildings.tsv` texts.

## Decided by the agent

* `guild_water` (7 x 5 m), `guild_earth` (9 m across, 3.4 m high), `guild_body` (7.4 x 4.8 m), `guild_spirit` (5 x 7 m, 9.5 m
  high), `guild_mind` (9 x 10 m with its yard); doors at X 0 on the front of the first box. The Guild of Mind's door is
  the gate of its yard.
* Each wears its school's sign from the spellbook on the front, in the school's colour.
* Shown in a row with the Guilds of Fire and Air in the test region's south (its ground flattened to 2.1 m), the five
  new doors open their screens (texts, nobody inside).

## Play-test

`bin/game --play tests/play/guild-houses.txt`

* You stand south of seven houses, left to right: the Guilds of Fire, Air, Water, Earth, Body, Spirit and Mind. Each
  tells its school at a glance.
* Walk round them: no holes, no flicker, nothing floating; walls, wells, posts and poles stop you.
* Go up to a new house's door (Mind: the yard's gate) and press Space: its screen shows its name and text. Fire's and
  Air's doors do not open here (they do in Laumkiemis).
