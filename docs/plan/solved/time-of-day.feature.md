# Passage of time: a clock, day and night, sunrise and sunset

Status: solved 2026-12-15 (play-tested by the user). Was: implemented 2026-12-15, waiting for the user's play-test. Was: draft 2026-12-13, size L, needs nothing first.

## Idea

Time passes as in Might and Magic 6 to 8 (user, 2026-12-13): one game minute per real second (a day lasts 24 real
minutes). It gets dark at night; the sun rises and sets. Now the sun is fixed: `fairDay` in `world/daylight.*`
(plan outdoor-lighting) lights every region with an afternoon sun in the south-west, "a time of day replaces it
later". Partly answers design.md's open question 2 (time); days, rest and food stay open.

## Plan

* **The game clock**: minutes since the start (a day number and hh:mm from it), GL-free in `world/`, advanced by the
  game's frame time (`core/timer.*`: the virtual clock in scenarios) at 60 game seconds per real second. Paused on
  the menus and screens that pause the world; in turn mode it moves per turn, not per real second (pick a fair amount,
  say a few game seconds per action). Starts at a morning hour (9:00, implementer's choice).
* **The sun's path**: rises in the east at 6:00, highest in the south at noon, sets in the west at 18:00 (a fixed
  path, no seasons yet). `Daylight` from the hour: sun direction and colour, sky ambient, zenith and horizon colours,
  haze. Dawn and dusk: a warm, low sun and a red-orange horizon, a blend over about an hour each side. Night: a dark
  blue sky and ambient, dark enough to need light but never black (the player still sees the terrain near by); stars
  and a moon are welcome, implementer's choice. `fairDay` stays as the fixed day for tests and shots.
* Indoors: no change (no sky); the clock keeps running.
* **Showing the time**: the hour on the HUD (a small clock or sun/moon dial, [ui.md](../../ui.md) look).
* **Scenarios**: a `time HH:MM` setup command (and in play scripts) so a test or a play-test starts at night or dawn;
  `make shot` and existing scenarios start at a fixed hour so their pictures do not change.
* Travel between regions passes its travel days on the clock (design.md Maps: "pass no time yet").
* The lights of the night (the party's light, the village's windows and fire altar) are welcome if cheap; else a
  follow-up draft.
* Write the decisions into [design.md](../../design.md) (a Time section; open question 2 narrowed to calendar, rest and
  food).
* Unit tests: the clock (minutes to day and hh:mm, pause, turn steps), the sun's direction at 6:00, 12:00, 18:00 and
  midnight, the light's colours at dawn, noon, dusk and night.

With plan [realistic-shadows](realistic-shadows.feature.md) the sun's shadows turn with the hour; the
two play-test well together but neither needs the other first.

Open: the start hour; the turn mode's time per action; a moon and stars; the HUD clock's look; how fast travel days
pass on screen.

## Implemented

* `GameTime` (`world/game_time.*`): minutes since day 1's midnight, a game minute per real second, held while a
  screen is open (the world's `still`); a frame passes at most 0.25 s (a map's loading passes no time). Start 9:00.
* `dayAt` (`world/daylight.*`): the sun's path 6:00 east, noon south at 46.4°, 18:00 west (fairDay's 215°/38° is
  14:20 on it: `fairDay` is now `dayAt(14:20)`, the same light as before). The colours blend by the sun's height:
  night, twilight, sunset, low sun, day. The sun's light fades out down to 5° under the horizon, the moon's (across the
  sky from the sun) comes in down to 12°; it casts the shadows at night. Haze closer at night.
* The sky draws a sun disc, a moon disc and 450 stars (fading in with the dusk).
* HUD: a dial right of the minimap (the sun or the moon on its arc over a ground strip, east left), hh:mm under it;
  hover: "Day N, hh:mm". Calendar makes it the sundial.
* Scenario runs and `--shot` start at 14:20 (pictures as before), the game and play scripts at 9:00; `time HH:MM` and
  `--time HH:MM` set it; `expect clock`.
* Travel: the trip's days pass on the clock, at once (no fast clock on screen: the loading screen shows).
* Left out: the turn mode's time per action (no turn mode yet: plan [turn-mode](../turn-mode.feature.draft.opus.md)
  sets it); the lights of the night: plan [night-lights](../night-lights.feature.draft.opus.md).

## Play-test

* `bin/game --play tests/play/time-of-day.txt` (17:30 in the village, looking west): within a few real minutes the
  sun sinks in the west, the sky turns orange, then night falls: dark blue, stars, the moon, the terrain still visible
  near by.
* The clock right of the minimap counts one minute per second; it stops while the character's screen (I) is open.
* `bin/game --play tests/play/time-of-day.dawn.txt` (5:45, looking east): the sun rises in the east, the sky brightens.
