# Weather and sunlight: sun glare, drifting clouds

Status: solved 2026-12-17 (play-tested by the user). Was: implemented 2026-12-17, waiting for the user's play-test. Was: draft 2026-12-17, size M, needs nothing first.

## Idea

The user, 2026-12-17: looking straight at the sun should not show just a white disc on a blue sky: the whole view
fills with white (glare). Clouds float over the sky from time to time; they cast no shadows, they only dim the
sunlight by a coefficient.

Decided (the user, 2026-12-17): visual only, no gameplay effect; go with the simplest calculations. Overcast (a full
grey sky, common in the Baltics) is one of the skies, not the default: a fantasy world wants blue sky most days.
Morning mist and rain are separate drafts ([morning-mist](../morning-mist.feature.draft.opus.md),
[rain](../rain.feature.draft.opus.md)).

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
  * Cover by the weather: a sky state per few game hours, picked from the date and hour by a seeded hash, so the same
    day always has the same sky (scenarios, shots). Weights about: clear 35%, few clouds 35%, cloudy 20%, overcast
    10%; blue sky shows in all but overcast.
  * Sunlight factor, kept simple: per cloud, its angular distance to the sun against its radius gives a 0..1 cover
    with a soft edge (no pixel coverage); the largest wins: `sun *= 1 - 0.7 * cover` in the `Daylight` the scene
    lights with. The sun's shadows fade with it on their own. The ambient stays. The glare takes the same factor.
  * **Overcast**: no sprites; the dome a flat grey (the day's light dimmed: grey-blue at dusk, dark at night), no sun
    or moon disc, no stars, `sun *= 0.3` (shadows almost gone), the haze a little greyer and nearer. No glare. Sky
    states change by a fade of a few game minutes, not a cut.
  * The rule (cover, factor, drift) GL-free in `world/` (a `Weather` next to `Daylight`), unit-tested; the sprites in
    `render/`.
* **Tests and tools**: `fairDay` and shots keep a clear sky (no cloud unless asked). A scenario command and a
  `--weather clear|few|cloudy|overcast` flag set the sky state; `expect sunlight <share>` checks the factor. Unit tests: glare
  strength by angle and sun height, 0 under the horizon; cover factor for a cloud over and off the sun; the same date
  and hour give the same weather.
* design.md: the Weather paragraph (Time) says what was built.

## Done

* `world/weather.*`: `SkyKind`, `weatherAt` (hashed per 3-hour block, 10-minute fade, or forced), `puffsOf` (32 clouds
  at most on a 8 km field 1 km up, wrapping as they drift), `sunCover`, `sunlightOf`, `cloudsOver`, `dimDay`, `glareOf`,
  `glareLeft`; unit tests `tests/unit/weather_test.cpp`.
* `render/sky.*`: the puffs after the sun (a cloud covers it), the sun and moon gone under overcast.
* `game/exploration.cpp` (`draw`): the weather over the day, the glare eased; `SunOpen` (`world_scene.cpp`) samples the
  depth round the sun's point; the wash drawn first in the HUD (`PartyHudFrame::glare`).
* `--weather`, the script's `weather`, `expect sunlight`; scenarios `weather-sunlight`, `weather-sunlight-overcast`.
* Glare by angle: squared, not cubed (cubed left almost nothing 20° off).

## Play-test

* `bin/game --play tests/play/weather-sunlight.txt` (Laumkiemis, a clear afternoon): turn to the sun: the view fills
  white; turn away: it fades. Walk south-west behind the tavern, look up to the sun: no glare.
* `bin/game --play tests/play/weather-sunlight.few.txt`: clouds drift; when one crosses the sun, the ground and
  shadows dim, the glare drops.
* `bin/game --play tests/play/weather-sunlight.overcast.txt`: a grey sky, no sun, soft light, shadows almost gone; no
  glare.
* Any start without `weather` (a plain `bin/game`): the sky changes every 3 game hours, fading over 10 minutes.
