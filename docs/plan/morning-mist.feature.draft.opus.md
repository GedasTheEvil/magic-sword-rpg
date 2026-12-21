# Morning mist: low mist in valleys and over water at dawn

Status: draft 2026-12-17, size M, prio low, needs first [weather-sunlight](solved/weather-sunlight.feature.md).

## Idea

The user, 2026-12-17, split from plan weather-sunlight: weather is visual only, the simplest calculations. Some
mornings a low mist lies in the valleys and over water, and burns off as the sun climbs.

## Plan

* Mist mornings picked by the same seeded weather hash as the sky states (plan weather-sunlight), more often in spring
  and autumn; none at noon.
* The simplest look: a height fog in the lit shader (thick under a height a little over the lowest ground and water,
  thin above it), its strength from dawn to about two hours after sunrise, fading out.
* A `--weather mist` flag / scenario command; unit tests: strength by hour, 0 at noon, same day same mist.

## Play-test

* `bin/game --play tests/play/morning-mist.txt` (Laumkiemis at dawn, a mist morning): the low ground and the water
  sit in white mist, hilltops clear; wait two hours (rest screen): it is gone.
