# The cows of the maps take the new cow model

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size S, needs nothing first.

## Idea

Plan [animal-models](animal-models.feature.md) made a new cow from the ready-made set as a trial that replaced nothing;
a good verdict was to bring a draft that replaces the old one. The plan was solved 2026-12-24, that draft never came: every
map still shows the old procedural cow, the new one (`cow_set`) stands on the test map only. The user asked about it 2026-12-26.

## Plan

* The id `cow` stays (maps and old saves name it), its row takes the new cow's model and size. The row `cow_set` goes, its
  lines on `content/maps/test/test-animals/region.map` become `cow`. No region.map of a town needs a change.
* Files: the old `cow.glb` and `cow.png` go (`media/models/monsters/animals/`, `media/textures/monsters/animals/`), the new
  ones take their name (`git mv`); `animal_set.py`'s `SPECS` row `cow_set` becomes `cow`.
* `farm_animals.py`: the cow's part goes. The goat stays there (the set has none), the old bear too.
* Check in every herd (Pagirys, Kernavė, Ritterburg, Belozersk, Medvėgalis): feet on the ground, none stuck in the pen's fence;
  the goats beside them do not look out of place (report it if they do).
* An old save with cows on its map loads. `bin/mapcheck` clean.
* Docs: modeling.md (both script rows), design.md, where-is-x.md ("the trial cow").

## Play-test

* `bin/game --play tests/play/cows-from-set.txt`: Pagirys, at the pen: the new red cows graze, walk, and gallop off when hit.
