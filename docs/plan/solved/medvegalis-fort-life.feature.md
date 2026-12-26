# Medvėgalis: the bailey's wall closed with a gate, warriors on the fort, a lived-in green

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs [town-props](town-props.feature.md), [town-horses](town-horses.feature.md) first.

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
* **Doors** as plan [kernave-north-wall](kernave-north-wall.feature.md) does it. The kitchen gardens' fences (13 of
  them, two sides only) closed to the house's wall.

## As built

Choices of the implementer (Opus), nearly all in the tables and at the end of `region.map`, so easy to undo. No terrain edit was needed.

* The bailey had three holes, not one. The second gate stands at 213.7,235 on flat ground, one piece from it to the old south end, one
  up into the slope. The old north arm could be walked round: one piece more into the slope. By the lower gate the wall ended 2.6 m short
  of the tower: that piece is turned to it. `medvegalis_fort_test.cpp` walks the body over the bailey: with both gates shut there is no
  way out. (The fort's own wall has no hole.)
* Warriors, with own portraits: Sirvydas, Bugaila (fort's gate), Norvilas (the wall), Eidmantas, Tolvydas (the hall), Ginvilas, Vainoras
  (the bailey's gates). They use what is there for every village guard: calm until one of the town is attacked or the Balts hate the party.
* Children: Mažvydas and Eglė (new model `girl_1`, about 10, braids, a madder dress).
* Models: a sheet `hill_fort` in `town_props.py`, one 1024 texture: `spear_rack`, `horn_post`, `bench`, `amber_table`, `iron_heap`,
  `charcoal_pile`, 130 to 2900 triangles. The spears stand by the west wall: by the south one they are always in the shade.
* A horseshoe sign by the road's stable too, as in Kernavė.
* 19 doors: five with a text of their own (the warriors, Kantautas, the belt weaver, the bog iron digger, the charcoal burner), the others
  share `hill_house`, `fort_house`, `gate_house`.
* The 13 gardens: one fence piece left out as the way in; where the house's own wall is the side, no fence.

Measured on the AMD Radeon (renoir), 1920 x 1080, offscreen, old map against new, alternating, turning round and walking; 2026-12-26, the
three runs with the machine idle at the start (load 0.3, growing), GPU ms a frame, median: the green 13.5 / 12.0, the fort's yard
10.4 / 11.7; the whole frame 13.3 / 14.1 and 11.2 / 14.8 ms (75 / 71 and 89 / 67 frames a second). The two later runs, load up to 17,
were too noisy to compare.

An old save with Medvėgalis visited loads: the 14 walkers there, nobody hostile.

## Play-test

* Up the ramp: the bailey is shut but for its two gates; its wall meets the slope.
* On the fort: warriors at the gate and before the hall answer in Baltic; attack one and all come.
* The green: people, children, iron and amber, horses by the stable.
