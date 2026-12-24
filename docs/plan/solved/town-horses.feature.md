# Horses and a covered wagon at the stables

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs nothing first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6).
No decision of the user is needed: the user asked for horses and donkeys for the coaches (2026-12-23) and has the files.
Coordinates are X Z in metres.

## Idea

The user, 2026-12-23: "Feel free to use the animals as well for coaches and things like that. Horses and donkeys should be
readily available from the blend files."

What is wrong: five towns sell a coach ride and no town has a horse or a coach. The stables are shut log houses. Their
texts (`buildings.tsv`) promise "a covered wagon", "a dozen horses", "a wagon stands harnessed by the door"; Ratibor talks
of the prince's horses, Putyata of oats for his, Lutz of the horse in the castle's yard.

## Plan

* **The horse** from `docs/plan/references/animals/Horse.blend` (main folder only, read only, CC0) by
  `tools/blender/models/animal_set.py`: a row in `SPECS`, coats in `animal_coat.py`, as modeling.md, "Animals from the
  set", says. Three coats, two sizes: a small shaggy dun and a bay for Balts and Slavs (1.35 m at the withers, the
  forest horse of these lands), a dark, taller one for the Order (1.55 m). Mane and tail as fur cards.
* `monsters.tsv` rows as the donkey's: timid, `wander 0` or a few metres in a paddock. No riding, no horse to buy.
* **A harness** as a part of a second model (`horse_harnessed`: collar, traces, a bit): it stands between the shafts.
* **The coach**, decor `coach`: a covered wagon with four wheels, a linen cover on hoops, a seat for the driver, a
  box behind. The shafts lie level on a prop, so it still looks right when the horse has bolted. The Slavic one has a shaft
  bow with bells (its text names them): a second model or a part.
* The horse is a monster row, so a party can hit it: it gallops off and the wagon stays. Old saves: new monster lines are
  appended (`region.map` order; development.md, Save games).
* **Placed first on `content/maps/test/test-animals/`**, then in Kernavė once plan
  [kernave-north-wall](../kernave-north-wall.feature.md) is merged: the harnessed horse and coach by the south gate
  (door 288,363; the coach about 293,357, clear of the road), two horses at the stable's rail, three in the paddock.
  The other four towns' drafts place their own.

Check: triangles and FPS with four horses in view; feet do not slide; the collision box leaves the stable's door free.

## Done

`animal_set.py` (`horse`, `horse_harnessed`: `hang_mane`, `put_harness`), `animal_coat.py`, `village.py` (`coach`,
`coach_bow`); [modeling.md](../../modeling.md#animals-from-the-set), [design.md](../../design.md#monsters), Horses and coaches.
Rows `horse`, `horse_bay`, `horse_dark`, `horse_harnessed` (`_dun`, `_dark`). 12,060 and 15,832 triangles, a coach 6,560
or 7,888. Walk and gallop are timed to the row's speed (1.4 and 3.5 m/s: whole frames, no slide).

* **New: `monster ... yaw DEG`**, one that stands: it looks that way, the party does not push it out of its place, it comes
  back after a flight. The horse in the shafts needs it. Timid animals now walk home at their wander's pace: the
  faster one slid their feet.
* The mane is a closed sheet with cards at its edge only, so it does not look ragged from 5 m as the dogs' fur does.
* Choices, open to change: the harness is worn by all three coats, for the other towns; the shafts do not block (the horse
  must get out of them, the party can walk through the poles once it has bolted); Kernavė's donkey went back from
  the paddock to the carter's cart; the duke's three are two bays and a dun, as the dark one is the Order's.
* **Cost** by the stable, all of it in view: AMD Renoir, 1920x1080, VSync off, no window, `region.map` without and with this
  plan's lines, alternating, other jobs running: FPS 102 to 97, 95 to 80, 40 to 39, 40 to 38; GPU about 0.6 to 1.4 ms.

## Play-test

* The test map: the three horses, a harnessed one before the coach, a donkey and a villager side by side: the sizes fit.
* Kernavė's stable: a coach ready to leave, horses at the rail; the ride still works.
* Hit the harnessed horse: it bolts, the wagon stands.
* `bin/game --play tests/play/town-horses.txt`: Kernavė's stable. `bin/game --play tests/play/town-horses.test-map.txt`: the
  test map, the Slavic coach with its shaft bow too.
