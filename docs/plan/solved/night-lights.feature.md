# Lights of the night: the party's light, lit windows, the fire altar

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-15, size M, prio low, needs nothing first.

## Idea

Left out of plan [time-of-day](time-of-day.feature.md) ("welcome if cheap; else a follow-up draft"). Since that plan
the outdoor night is dark blue under the moon (`dayAt` in `world/daylight.*`), the flames' point lights already shine
(`addFlameLights` in `game/main.cpp`), but nothing else lights the village after dusk.

## Plan

* **The party's light**: a warm point light a little above and ahead of the eye outdoors, its strength following the
  dark (0 by day, full once the sun is well under the horizon: `Daylight::stars` or the sun's elevation). Radius a
  few metres: the ground near by readable, the far stays dark. Implementer's choice whether it is a torch (an item, the
  Torchlight spell of plan magic-normal-spells later) or always on.
* **Lit windows**: the houses' window faces glow warm at night (an emissive tint by the hour on the window material,
  or small point lights inside the doors); the tavern and the elder's house at least.
* **The fire altar** (and any `decor` fire): its flame light stronger at night, as the flames are now.
* Unit tests: the party light's strength at noon, dusk and midnight.

## Built, and the decisions taken (2026-12-26)

* Torchlight exists since the draft (15 to 30 m). The party's light is a lantern, always on outdoors at night, for free,
  10 m and weaker than Torchlight's first rank, which takes its place; none indoors. To undo: `lanternOf` returns 0.
* Windows: a glow added in the lit shader to the panes' faces only, marked in each building's `.detail`; no point
  lights. Its shader variant draws only lit buildings at night, by day nothing more is drawn or computed.
* decor.tsv `windows`: home, late, dim. The castle gate and tower of the Balts, the Guild of Earth and the smithy have no
  panes: they stay dark.
* 22:00 is still dusk in a new game's late May (the sun sets about 21:45): the play scripts take 14 September.

## Play-test

* `bin/game --play tests/play/night-lights.txt` (Laumkiemis at 22:00): the ground round the party lit warm, windows
  glowing, the altar's fire by the Guild of Fire throwing light on the house behind it. Z: Torchlight, clearly brighter.
* `bin/game --play tests/play/night-lights.ritterburg.txt`: the main street's windows lit; stay (a minute is a second)
  from 22:30 on: one house after the other goes dark, the Order's castle does not.
