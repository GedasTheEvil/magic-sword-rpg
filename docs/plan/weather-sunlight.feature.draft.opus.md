# Weather and sunlight: sun glare, drifting clouds

Status: draft 2026-12-17, size M, needs nothing first.

## Idea

The user, 2026-12-17: looking straight at the sun should not show just a white disc on a blue sky: the whole view
fills with white (glare). Clouds float over the sky from time to time; they cast no shadows, they only dim the
sunlight by a coefficient.

Now (plans outdoor-lighting, time-of-day, calendar): `Sky::draw` (`render/sky.*`) draws a gradient dome, stars, the
moon and the sun as a 1.8° disc; `Daylight` (`world/daylight.*`, `dayAt`) gives the sun's direction and colour, the
ambient and the haze. The sun's shadows (plan realistic-shadows) scale with the sun's term.

## Plan

* **Glare**: a full-screen white (sun-coloured) wash over the 3D view, after the scene, before the UI. Its strength
  rises steeply as the view turns towards the sun (0 beyond ~35° off the view axis, full near 0°), times the sun's
  height (0 under the horizon, weak and warm at dawn and dusk), times what the clouds leave of the sun (below).
  Looking right at a high sun washes the view almost fully white; a little off it, a bright haze on that side.
  * Hidden sun, no glare: test the depth buffer at the sun's screen point (a few samples round it, their share open)
    so a hill, a house or a tree in front of the sun stops it. Off screen: no test, the angle alone fades it.
  * Eased in and out over ~0.3 s (the eye adapting), not switched per frame.
  * Indoors and at night (the moon): none.
* **Clouds**: soft white-grey cloud sprites on the sky dome, drifting with one wind direction per day, drawn after the
  sky's gradient and the sun (a cloud covers the sun), before the scene; tinted by the sky's light (orange at dusk,
  dark grey at night).
  * Cover by the weather: a sky state per few game hours (clear, few clouds, cloudy), picked from the date and hour by
  a seeded hash, so the same day always has the same sky (scenarios, shots).
  * Sunlight factor: how much of the sun's disc the clouds cover (0..1), smoothed: `sun *= 1 - k * covered` (k about
    0.7) in the `Daylight` the scene lights with; the sun's shadows fade with it on their own. The ambient stays (or
    rises a little: implementer's choice). The glare takes the same factor.
  * The rule (cover, factor, drift) GL-free in `world/` (a `Weather` next to `Daylight`), unit-tested; the sprites in
    `render/`.
* **Tests and tools**: `fairDay` and shots keep a clear sky (no cloud unless asked). A scenario command and a
  `--weather clear|few|cloudy` flag set the sky state; `expect sunlight <share>` checks the factor. Unit tests: glare
  strength by angle and sun height, 0 under the horizon; cover factor for a cloud over and off the sun; the same date
  and hour give the same weather.
* design.md: a Weather line under the clock and the sun.

## Play-test

* `bin/game --play tests/play/weather-sunlight.txt` (Laumkiemis, a clear afternoon): turn to the sun: the view fills
  white; turn away: it fades. Step behind a house: no glare.
* Same with `--weather few`: clouds drift; when one crosses the sun, the ground and shadows dim, the glare drops.
