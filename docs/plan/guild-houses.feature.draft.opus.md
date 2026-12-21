# Guild houses of water, earth, body, spirit and mind

Status: draft 2026-12-20, size M, prio medium, needs nothing first.

## Idea

Split from [kernave-city](solved/kernave-city.feature.md) (2026-12-20). Each guild has its own house (its own
model; design.md Magic guilds): Fire and Air exist (Laumkiemis); Kernavė holds every school's guild (plan
kernave-guilds).

## Plan

* Five new models (Blender 5, docs/modeling.md; as `build_guild_fire`, `build_guild_air` in
  `tools/blender/models/village.py`), each telling its school at a glance (the implementer's look, e.g. water: by the
  river, a well and blue cloth; earth: half sunk in the ground, stone; body: herbs drying under the eaves; spirit:
  carved posts, a high roof; mind: a quiet house with a closed yard), `decor.tsv` rows with boxes and doors, and
  their `buildings.tsv` texts.

## Play-test

* `bin/model-viewer` on each, or a scenario shot of the seven guild houses: each school tells itself.
