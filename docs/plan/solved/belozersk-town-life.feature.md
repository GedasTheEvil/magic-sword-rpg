# Belozersk: boats, the scales, guards at the kremlin, yards with fences

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs [peoples-outbuildings](peoples-outbuildings.feature.md), [town-props](town-props.feature.md), [town-horses](town-horses.feature.md) first.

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
* **Doors** as plan [kernave-north-wall](kernave-north-wall.feature.md) does it; signs at the stores, tavern, forge, stable.
* **People**: up to four more (a boy, a fisherman's wife, a trader, a carter) on the west and south streets.
* The kremlin's yard and the south street are the slowest places of the town already: measure before and after, and take
  things out before the frame rate falls by more than a tenth.

## As built

Own choices, all in `region.map`, the tables and the scripts, easy to undo:

* **Fences** of their own (`town_props.py`, sheet `town_fences`): `board_fence` (4 m; `_short` 2 m, `_long` 8 m), `rail_fence` for the
  fields, `horse_rail` with a trough. 4 m of boards have 328 triangles; the old `fence` has 356 for 2 m. The 1.25 m boards are not
  jumped over; every yard has one gap of 2.8 m or more. The fields' strips next to the west yards gave 6 m to them.
* **Houses**: of 28 izbas 7 have red and 6 green shutters, 3 are longer. A long one's yard gate is shut, so its yard has a gap too.
* **The lake pier** stood on a meadow 2 m over the water, 17 m from the shore: moved to 168.6,212 on the lake, with a log boat.
* **Guards** Vyshata and Radim (the gate, beside the road), Stanil (before the terem): model `slav_guard_1`, row `slav_guard`, as
  strong as an `order_guard`. The party's standing changes nothing: they talk, and fight only when somebody of the town is attacked.
* **People**: Nezhdana at the landing, Gleb between the landing and the square, Khoten on the south street, the boy Tretyak on the
  west one. They wear models the town or the villages have (no new mesh but the guard's).
* **Putyata's cart**: the shafts of `cart` lie on the ground, a horse between them looks wrong; his horse stands harnessed beside it.
* Doors: 24 new, seven with a text of their own, the rest `slavic_house`. Signs: mug, pelt, anvil, horseshoe.
* Dobrava's and Putyata's greetings changed: a stall full of goods and a cart now stand beside them.
* Left out for the frame rate: 27 of the 33 old carts and hay carts (they paid for the fences), a fence round the five yards of the landing's lane
  and the three houses at the square, `woodpile`s everywhere, a second stall row.

Measured on the AMD Radeon (renoir), 1920 x 1080, offscreen, old map against new, alternating, two to three runs each, other
lanes running (load 10 to 19). The GPU's clock moved by a factor of 3 between runs, so its time is given as a multiple of the same run's
ground pass, which this plan does not change:

| Spot | GPU old / new | Draw calls old / new | Triangles |
|---|---|---|---|
| kremlin's yard | 5.0 / 5.2 (+3 %) | 1426 / 1658 | +9 % |
| south street | 3.06 / 3.25 (+6 %) | 1466 / 1876 | +6 % |
| west street | 3.64 / 3.95 (+9 %) | 1524 / 1936 | +7 % |
| square | 3.88 / 4.06 (+5 %) | 1531 / 1912 | +7 % |
| landing | 2.58 / 2.71 (+5 %) | 1377 / 1569 | +8 % |

The CPU's least frame went from 5 to 6 ms to 5.3 to 8.4 ms (the fences' draw calls, mostly in the sun's shadows): still below the
GPU's.

## Play-test

* The landing: boats, nets, barrels, someone at work.
* Up to the kremlin: guards at the gate who answer in Slavic; the prince's horses in the yard.
* The square: the scales, stalls, Dobrava at hers.
* Look down the west street: fenced yards and houses of several kinds, not one house 28 times.
* Three starts: `tests/play/belozersk-town-life.txt` (the west street), `.kremlin.txt`, `.landing.txt`.
