# Lights of the night: the party's light, lit windows, the fire altar

Status: draft 2026-12-15, size M, prio low, needs nothing first.

## Idea

Left out of plan [time-of-day](solved/time-of-day.feature.md) ("welcome if cheap; else a follow-up draft"). Since that plan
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

## Play-test

* `bin/game --play tests/play/night-lights.txt` (Laumkiemis at 22:00): the ground round the party lit warm, windows
  glowing, the altar's fire throwing light on the houses near it.
