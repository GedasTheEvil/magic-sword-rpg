# Rain and snow: falling rain, snow in winter

Status: draft 2026-12-17, size M, needs first [weather-sunlight](weather-sunlight.feature.draft.opus.md).

## Idea

The user, 2026-12-17, split from plan weather-sunlight: weather is visual only (no effect on play), the simplest
calculations. Rain falls from an overcast sky; at about 55° N the winter months bring snow instead.

## Plan

* Rain only under the overcast sky state (plan weather-sunlight), on part of those hours (seeded hash, same day same
  weather); snow instead of rain in the winter months (`world/calendar.*` seasons).
* The simplest look: streaks (rain) or flakes (snow) in a box round the camera, moved by the wind of the day, drawn
  after the scene; none indoors. The haze a little nearer while it falls.
* Sound (rain loop) only if cheap; `--no-sound` stays silent.
* Snow on the ground: not here (a later draft if wanted).
* A `--weather rain|snow` flag / scenario command; unit tests: rain only when overcast, snow only in winter.

## Play-test

* `bin/game --play tests/play/rain.txt` (Laumkiemis, overcast, rain): streaks fall, slanted by the wind; enter a
  building: none inside.
* `tests/play/rain.snow.txt` (the same, a winter `date`): snowflakes drift slowly instead.
