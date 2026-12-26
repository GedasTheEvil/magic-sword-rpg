# A bull beside the cows

Status: draft 2026-12-26, size S, prio low, needs nothing first.

## Idea

The user, 2026-12-26: a bull next to the cows, just a flavour. An addition to plan
[animal-models](solved/animal-models.feature.md); it replaces nothing, today's cows stay as they are.

## Source

`docs/plan/references/animals/Bull.blend` (main folder, out of git, read only): the same Quaternius set as the wolf and
the donkey, already in `content/credits.txt` (add "bull" to its row). Seen in the file, 2026-12-26:

* The set's cow with small changes: same height (withers at 4.0 units), horns, bones and actions; no udder; broader
  (2.51 against 2.31 units), the legs set wider. No hump or heavy neck: that is ours to sculpt.
* Materials and actions end in `.001`. `load_source` cuts that off the actions, not off the materials: the `mats` keys
  need it (`Muzzle.001`, `Hooves.001`, `Horns.001`, `Eye_Black.001`, `Eye_White.001`, `Main_Light.001`).

## Plan

* `animal_set.py`: a `SPECS` row `bull`, from `cow_set`'s: no `udder`, `puff` for a thick neck, a crest over the
  shoulders and a deep chest. About 1.4 m at the withers, a little over the cow. Clips as the cow's: walk, run, die, idle.
  Steps: [modeling.md](../modeling.md#animals-from-the-set).
* `animal_coat.py`: `coat_bull`, the old red cattle's bull: dark chestnut, near black on head, neck and lower legs, no
  white star. It must read as a bull and not a cow from 10 m.
* `monsters.tsv`: a row `bull` as `cow`'s: `timid`, so it never attacks and flees a hit like every farm animal; more
  hit points (about 55), `size` and `speed` from the model.
* Maps: a `monster bull` line at one herd in Pagirys (in the pen, inside the fence), Kernavė, Ritterburg and Belozersk,
  and at one of the two in Medvėgalis; count 1, the herd's `wander`. One on `content/maps/test/test-animals/` beside
  both cows. The herds are today's `cow` (`farm_animals.py`), not `cow_set`: check that the two styles go together there.
* Tests: `bull` in the list of `animal-click-no-attack` (`tests/unit/fight_state_test.cpp`); `bin/mapcheck` clean.
* Docs: the animal lists in design.md (Monsters, Animals), glossary.md, modeling.md, where-is-x.md.
* Sound: none here. If [animal-sounds](animal-sounds.feature.draft.opus.md) is done by then, the bull lows as the cows.

## Not in this plan

A bull that charges who comes near (the set has an `Attack_Headbutt` clip): a design question for the user.

## Play-test

* `bin/game --play tests/play/bull.txt`: Pagirys, at the pen. One bull grazes among the cows, told from them at a
  glance: bigger, darker, heavy in the neck.
* Walk up to it and click it: "Bull can't talk", it stays calm.
* Hit it: it gallops away and stays inside the fence.
