# Medvėgalis: the bailey's wall closed with a gate, warriors on the fort, a lived-in green

Status: draft 2026-12-24, size M, needs [town-props](town-props.feature.draft.opus.md), [town-horses](town-horses.feature.draft.opus.md) first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6).
No decision of the user is needed: the chief's own words ask for it.
Coordinates are X Z in metres.

## Idea

The second wall that ends in nothing, and a fort without a soul:

* The bailey's palisade: its north arm meets the fort's slope at 232,218, its south arm ends in the air at 209,245. The way up
  to the fort leaves through that open side, 7 m wide, with no gate, so the bailey guards nothing.
* On the fort and in the bailey nobody stands. Skirmantas: "You came up my road, through my gate, and nobody stopped you: I
  told them not to", and "three sieges in my lifetime". There is nobody he could have told. Medvėgalis has four walkers.
* The green (306 to 330, 296 to 316) is a bare circle with a well and a tree; nothing shows bog iron or amber, of
  which the town lives.
* The bailey's stable (237.8,224.2) and the coach's (424,330.6) have no horse.
* 19 of 23 houses have a door that does nothing.

## Plan

* **Bailey**: a `palisade_gate` across the way up at about 208,241, turned to the ledge road, its north tower against the fort's
  slope, its south one joined to the end at 209,245 (one more piece if it leaves a gap). It is about 7 m wide, the gate with
  its towers 8.4 m: `terrain.py flatten` a small shelf, or move the last two pieces. The road stays walkable (`mapcheck`).
* **Warriors** with the models `baltic_guard_1` to `_3` (fur, bow, axe), new names, one talk file, Baltic only: two at the fort's
  gate (150,199; 151,204), one walking the wall (171,196 to 205,199), two before the hall, one at each bailey gate. They
  fight as `baltic_guard`.
* **Fort yard**: spears in a rack, an `archery_target` by the north wall, a woodpile, the horn's post by the gate (Ringailė:
  "When the horn blows we take the children up the ramp").
* **Green**: benches round the tree, a table of amber by Rimtautas' door (350,290), a heap of bog iron and a charcoal pile
  by the smithy (288,298), signs at the smithy, tavern and trader, two children (`boy_1`, one new girl model `girl_1`).
* **Horses**: three small shaggy ones in the bailey by its stable, the coach and two at the road's stable, clear of the fence.
* **Doors** as plan [kernave-north-wall](kernave-north-wall.feature.draft.opus.md) does it. The kitchen gardens' fences (13 of
  them, two sides only) closed to the house's wall.

## Play-test

* Up the ramp: the bailey is shut but for its two gates; its wall meets the slope.
* On the fort: warriors at the gate and before the hall answer in Baltic; attack one and all come.
* The green: people, children, iron and amber, horses by the stable.
