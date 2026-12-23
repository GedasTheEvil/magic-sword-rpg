# Horses and a covered wagon at the stables

Status: draft 2026-12-24, size M, needs nothing first.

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
  [kernave-north-wall](kernave-north-wall.feature.draft.opus.md) is merged: the harnessed horse and coach by the south gate
  (door 288,363; the coach about 293,357, clear of the road), two horses at the stable's rail, three in the paddock.
  The other four towns' drafts place their own.

Check: triangles and FPS with four horses in view; feet do not slide; the collision box leaves the stable's door free.

## Play-test

* The test map: the three horses, a harnessed one before the coach, a donkey and a villager side by side: the sizes fit.
* Kernavė's stable: a coach ready to leave, horses at the rail; the ride still works.
* Hit the harnessed horse: it bolts, the wagon stands.
