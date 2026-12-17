# Rain and snow: falling rain, snow in winter

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-17, size M, needs first [weather-sunlight](weather-sunlight.feature.md).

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

## Done

* `SkyKind::Rain` and `Snow` (`world/weather.*`): RAIN_SHARE (60%) of the overcast blocks fall, snow when the date's
  season is winter; `Weather::falling` fades with the blocks like the overcast; `dimDay` brings the haze nearer by it.
* `render/precipitation.*`: 4500 streaks (9 m/s down, 3 m/s with the wind) or 2200 flakes (1.1 m/s, swinging) in a
  28 x 14 m box round the eye, world-anchored, each from its number and the clock (no state); depth tested, drawn
  after the scene outdoors (`Exploration::draw`).
* `--weather rain|snow`, the script's `weather rain|snow`; unit tests (rain only from overcast, snow only in winter,
  the haze); scenarios `rain`, `rain-snow`.
* The rain's sound (asked for by the user after the first implementation): `tools/audio/weather.py` synthesizes
  `media/sounds/weather/rain.wav` (a seamless 10 s stereo loop: hiss, rumble, drops ticking, plinks in puddles); the
  game loops it on the ambience channel outdoors while rain falls, its level by `Weather::falling`
  (`Ambience::Play`'s gain, which also steps the mixer's fades); snow is silent; `--no-sound` stays silent.

## Play-test

* `bin/game --play tests/play/rain.txt` (Laumkiemis, overcast, rain): streaks fall, slanted by the wind; walk round:
  the rain stays round you, and you hear it; enter a building: none inside.
* `bin/game --play tests/play/rain.snow.txt` (the same in January): snowflakes drift slowly, swinging, instead.
