# Ambient nature sounds: wind, birdsong, water, night, by place and hour

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-19, size M, prio low, needs [soundscape](soundscape.tooling.md), [map-common](map-common.tooling.md) first.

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

## Decisions (2026-12-26)

* A region says `ambience nature`; the place, the sun's hours and the season choose the loops. All five regions have it,
  not the test maps. The waters are `sound river|lake|bog X Z [radius] [path]` lines (nothing in surfaces.png tells a
  river from a lake), checked by mapcheck against the water and the moss.
* Nine layers, each a channel of its own: meadow, forest, night, wind, river, lake, bog, indoor, rain. The loops are Ogg,
  decoded as they play (4.4 MB for nine files); a layer that comes back goes on where it stopped.
* Caves: `cave` (drips, a draught) for the bat and the bog cave, `cave_dry` for the fire proving grounds.
* Seasons (not in the draft): autumn thin, winter only a breeze; the calendar begins in May.
* No volume slider of its own: the effects volume. To be added if the user wants it.
* Sources: field recordings from archive.org (Albert Murillo) and Wikimedia Commons, each CC0 on its own page
  (`media/sounds/nature/CREDITS.md`). The crickets, the owl and the caves are synthesized: the CC0 crickets found are
  southern cicadas and tree crickets, the only CC0 owl an American one.
* Not used, though they have CC0 sounds: OpenGameArt, Freesound, xeno-canto (their robots.txt shuts AI agents out) and
  BigSoundBank (asks AI assistants not to fetch its files). So not the draft's "Loopable Dungeon Ambience" either.
* Nobody has heard it: chosen by the recordists' words, spectrograms and levels. For the ear: `python3
  tools/audio/nature.py play`.

## Play-test

* `python3 tools/audio/nature.py play`: every loop in turn with its name (`q`: the next): keep or change each.
* `bin/game --play tests/play/nature-ambience.txt`: the village by day: birds, a light wind; east past the river into the
  forest: a denser song, leaves. On the way the river's murmur grows and fades; at the lake south-west: lapping.
* `bin/game --play tests/play/nature-ambience.night.txt`: the river at sunset; then crickets, an owl now and then, no
  birds.
* `bin/game --play tests/play/nature-ambience.cave.txt`: F into the bat cave: drips and a draught; out: the birds return.
* Any house: nature falls silent, and returns outside. In rain: the rain over it, the birds hushed.
