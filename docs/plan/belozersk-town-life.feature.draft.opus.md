# Belozersk: boats, the scales, guards at the kremlin, yards with fences

Status: draft 2026-12-24, size M, needs [peoples-outbuildings](peoples-outbuildings.feature.draft.opus.md), [town-props](town-props.feature.draft.opus.md), [town-horses](town-horses.feature.draft.opus.md) first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6).
No decision of the user is needed: the trading quarter stays open, without a wall (plan slavic-town says so).
Coordinates are X Z in metres.

## Idea

The kremlin is complete, the town round it is 28 equal izbas on a lawn:

* The landing (226 to 257, 161 to 171) and the lake pier (160,238) have piers and no boat, though the town lives by them.
* No scales on the square, though the prince boasts of them, and no market round Dobrava.
* The kremlin's gate (303,209) and yard have no guard: a prince's fortress anyone walks into. Six walkers in the town.
* The stable (197,264) and all 12 granaries are Baltic. No horse anywhere; Ratibor, "the groom", looks after nothing.
* Houses stand in grass, no yard has a fence. The two field fences (328,375 to 328,411 and 288,375 to 288,405) are single
  lines along one side of the fields.
* 24 of 28 houses have a door that does nothing.

## Plan

* **Landing**: two river boats at the piers 241,167 and 257,161, log boats at 226,171 and 160,238, net racks and barrels on the
  bank, a storehouse (ambar) at about 246,184.
* **Square**: the scales at about 300,266, three stalls by the well, Dobrava beside the first.
* **Kremlin**: two guards at the gate (300.5,212 and 305.5,212) and one in the yard; a new walker model `slav_guard_1` (the
  prince's druzhina: a pointed helm, a mail shirt over a red kaftan, a long shield, a spear), a row in `monsters.tsv`
  near the Order's man-at-arms, a talk file with lines at random. Old saves: new walkers only.
* **Horses**: a rail with two of the prince's horses in the yard by the granary (296,204), Ratibor beside them; the coach with
  the shaft bow by the stable; Putyata's harnessed horse and cart at 283,276.
* **Swap by id**: the Slavic stable, ambars for the granaries, a third of the izbas in the other colours and the longer shape.
* **Yards**: board or rail fences from house to house along the west (z 262 and 284), east (z 270 and 291) and south streets,
  a gap for the carts; kitchen gardens behind. The field fences closed round the fields.
* **Doors** as plan [kernave-north-wall](kernave-north-wall.feature.draft.opus.md) does it; signs at the stores, tavern, forge, stable.
* **People**: up to four more (a boy, a fisherman's wife, a trader, a carter) on the west and south streets.
* The kremlin's yard and the south street are the slowest places of the town already: measure before and after, and take
  things out before the frame rate falls by more than a tenth.

## Play-test

* The landing: boats, nets, barrels, someone at work.
* Up to the kremlin: guards at the gate who answer in Slavic; the prince's horses in the yard.
* The square: the scales, stalls, Dobrava at hers.
* Look down the west street: fenced yards and houses of several kinds, not one house 28 times.
