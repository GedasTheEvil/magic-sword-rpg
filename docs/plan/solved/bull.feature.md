# A bull beside the cows

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size S, prio low, needs [animals-fight-back](animals-fight-back.feature.md), [cows-from-set](cows-from-set.feature.md) first.

## Idea

The user, 2026-12-26: a bull next to the cows, just a flavour. An addition to plan
[animal-models](animal-models.feature.md); it replaces nothing.
The user, same day: the bull attacks back.

## Source

`docs/plan/references/animals/Bull.blend` (main folder, out of git, read only): the same Quaternius set as the wolf and
the donkey, already in `content/credits.txt` (add "bull" to its row). Seen in the file, 2026-12-26:

* The set's cow with small changes: same height (withers at 4.0 units), horns, bones and actions; no udder; broader
  (2.51 against 2.31 units), the legs set wider. No hump or heavy neck: that is ours to sculpt.
* Materials and actions end in `.001`. `load_source` cuts that off the actions, not off the materials: the `mats` keys
  need it (`Muzzle.001`, `Hooves.001`, `Horns.001`, `Eye_Black.001`, `Eye_White.001`, `Main_Light.001`).

## Plan

* `animal_set.py`: a `SPECS` row `bull`, from the cow's: no `udder`, `puff` for a thick neck, a crest over the
  shoulders and a deep chest. About 1.4 m at the withers, a little over the cow. Clips as the cow's (walk, run, die, idle) and `_att`
  from `Attack_Headbutt`.
  Steps: [modeling.md](../../modeling.md#animals-from-the-set).
* `animal_coat.py`: `coat_bull`, the old red cattle's bull: dark chestnut, near black on head, neck and lower legs, no
  white star. It must read as a bull and not a cow from 10 m.
* `monsters.tsv`: a row `bull` as `cow`'s: `timid`, so it starts no fight, but attacked it fights back while at half
  health or more, then flees (the rule of [animals-fight-back](animals-fight-back.feature.md)). The
  strongest of the farm animals: about 55 hit points, attack and damage above the horse's (2d4 as a start); `size` and
  `speed` from the model.
* Maps: a `monster bull` line at one herd in Pagirys (in the pen, inside the fence), Kernavė, Ritterburg and Belozersk,
  and at one of the two in Medvėgalis; count 1, the herd's `wander`. One on `content/maps/test/test-animals/` beside
  the cow. The herds have the new cow by then ([cows-from-set](cows-from-set.feature.md)).
* Tests: `bull` in the list of `animal-click-no-attack` (`tests/unit/fight_state_test.cpp`); `bin/mapcheck` clean.
* Docs: the animal lists in design.md (Monsters, Animals), glossary.md, modeling.md, where-is-x.md.
* Sound: none here. If [animal-sounds](animal-sounds.feature.md) is done by then, the bull lows as the cows.

## Play-test

* `bin/game --play tests/play/bull.txt`: Pagirys, at the pen. One bull grazes among the cows, told from them at a
  glance: bigger, darker, heavy in the neck.
* Walk up to it and click it: "Bull can't talk", it stays calm.
* Hit it: it lowers its head and butts you, harder than a cow. Below half health it gallops away, inside the fence.
