# Morning mist: low mist in valleys and over water at dawn

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-17, size M, prio low, needs first [weather-sunlight](weather-sunlight.feature.md).

## Idea

The user, 2026-12-17, split from plan weather-sunlight: weather is visual only, the simplest calculations. Some
mornings a low mist lies in the valleys and over water, and burns off as the sun climbs.

## Plan

* Mist mornings picked by the same seeded weather hash as the sky states (plan weather-sunlight), more often in spring
  and autumn; none at noon.
* The simplest look: a height fog in the lit shader (thick under a height a little over the lowest ground and water,
  thin above it), its strength from dawn to about two hours after sunrise, fading out.
* A `--weather mist` flag / scenario command; unit tests: strength by hour, 0 at noon, same day same mist.

## Built, and the decisions taken (2026-12-26)

* The layer's foot is the region's water height (0 m on every map), not the lowest ground: the villages on high ground
  (Medvėgalis, 14 m) have next to none. To change: `MIST_FALL`, `MIST_DENSITY`.
* `--weather mist` is a clear day with a misty morning, its strength still by the hour, so that waiting shows it going.
* Fair to the party: none within 12 m, under half hidden at 30 m (a unit test holds it).
* The flames' and the smoke's sprites are not misted (their shader knows only the haze): a fire shines through.
* The cost: one branch a pixel without mist; with it one dot product and two exponentials.

## Play-test

* `bin/game --play tests/play/morning-mist.txt` (the lake by Laumkiemis at sunrise, a mist morning): the low
  ground and the water sit in white mist, the higher ground clear; wait two hours (R, the rest screen): it is gone.
* `bin/game --play tests/play/morning-mist.belozersk.txt`: the white lake before sunrise, the mist thickening.
