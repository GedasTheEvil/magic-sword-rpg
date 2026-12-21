# Ambient nature sounds: wind, birdsong, water, night, by place and hour

Status: draft 2026-12-19, size M, prio low, needs [soundscape](solved/soundscape.tooling.md), [map-common](solved/map-common.tooling.md) first.

## Idea

Outdoors is silent but for footsteps and rain. A quiet nature bed under the music: birdsong and wind in the leaves by
day, crickets and an owl at night, the lake's lapping and the river's murmur near water, the bog's frogs, wind on the
hill fort's top. Caves: drips and a low draught.

## Plan

* Loops in a new media group `media/sounds/nature/` (`tools/media_check.py` and development.md's media groups know
  it): `day_meadow.wav`, `day_forest.wav`, `night.wav`, `wind_high.wav`, `cave.wav`, and point loops `river.wav`,
  `lake.wav`, `bog.wav`. Seamless loops (end crossfaded into start, as `tools/audio/weather.py` makes rain). Source:
  CC0 field recordings (Freesound CC0 filter, OpenGameArt "Loopable Dungeon Ambience" by JaggedStone for the cave),
  credits file per group; synthesize where a recording is hard to find (wind, water noise synthesize well; birdsong
  partly).
* Bed: one loop by where the party stands and the hour: the surface under it (forest vs open), the height (the hill
  fort's top: wind), day or night from `Daylight` (plan time-of-day), crossfaded at dawn and dusk. Indoor maps: a
  map line (`ambience cave`), none in houses.
* Sources at places: water by distance to the river and lake (surfaces.png water, or `sound` points in region.map:
  `sound river X Z radius R`), gain by distance; the bog the same.
* Mixing: today one `Ambience` channel (src/audio/sound.h), used by the rain (exploration.cpp). Rain must layer over
  the bed, not replace it: a second channel for the bed, or an `Ambience` per layer (bed, water, rain), each its own
  channel and gain. Rain lowers the birds (they hush in rain).
* Volume: the effects volume, or a third "Ambience volume" in Options > Sound (settings.ini `ambience_volume`) if the
  bed needs its own; the implementer decides after hearing it.
* Unit test: the bed choice (surface, height, hour, indoor) and the source gains by distance, pure functions.
* `--no-sound` stays silent. design.md: a line on the ambience where the weather and rain sounds are.

## Play-test

* `bin/game --play tests/play/nature-ambience.txt`: the village by day: birds, a light wind; walk into the forest:
  denser birdsong, leaves.
* Walk to the river: its murmur grows, fades as you leave; the lake shore: lapping.
* Wait until night (rest): crickets, an owl now and then, no birds; a rain shower: rain over the bed, birds hushed.
* Enter the bat cave: drips and a draught; out again: the outdoor bed returns.
