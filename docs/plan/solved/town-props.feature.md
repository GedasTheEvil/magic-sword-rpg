# Market stalls, hanging signs, boats and the prince's scales

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs nothing first.

Found by the town audit of 2026-12-24 (docs/queue.md, step 6).
No decision of the user is needed: all of it is named by the towns' own talk; no new trade and no new rule.
Coordinates are X Z in metres.

## Idea

What the people talk of is not there:

* **No market.** Kernavė's square (296 to 324, 296 to 324) holds a well and a dog, Ritterburg's a cart and a well. Dobrava
  is "a market woman" without a stall; Ramunė, Gisela and Milena speak of the market.
* **No boat in the whole game.** Tauras: "my boat will wait"; Saulius and Dobrava wait for the boats; Belozersk has five
  piers, a fisherman and "the boats unload at first light"; Laumkiemis has a pier and the nets of Gaudrimas.
* **Nothing tells a shop from a house.** 26 of Ritterburg's 30 timber houses look like the armoury, the inn and the writing room.
* **The scales on the square** that Mstislav is proud of ("I built the scales on the square") do not exist.

## Plan

Models by `village.py` (512 textures, `.detail` where the others have it), rows in `decor.tsv`, all on `test-buildings` first:

* `market_stall` with three loads (cloth; bread, eggs and mushrooms; pots and fish) and awnings in linen, red and blue;
  `market_table` without a roof.
* `sign_post`: a post with an arm and a hanging board, the picture a texture per row: mug (inn), anvil (smith),
  crossed keys (Kunigunde's), helm (armourer), book (writing room), scales (merchant), horseshoe (stable), pelt (furs),
  star (charm house). Pictures, never letters: few can read. The Balts and Slavs hang the thing itself or a carved
  board on the same post.
* `boat` (a log boat with oars), `river_boat` (a broad planked Slavic river boat, 9 m, mast down, cargo under hides); they
  float: placed at the water's height. A region's `decor` line has no Y (it stands on the bed), so a `decor.tsv`
  mark for "floats" is the one engine change (a unit test for it).
* `net_rack`, `woodpile`, `trade_scales` (a beam on a post, two pans, stone weights).

Placed by this plan, in **Kernavė** only, after plan [kernave-north-wall](../kernave-north-wall.feature.md) is merged:

* five stalls in a loose ring on the square, 12 m round 310,310, the roads and the walkers' paths free;
* signs at the inn (309.4,282), market house (282.2,320), smithy (287.2,328), Skaistė (298.2,283.6), Wendel (360,303.2),
  Hartwig (375,303.2), Radko (333.5,325.5), the stable (288,363.4);
* two log boats at the pier by the pirtis (325,162), a net rack, and a track from the north road to it: Tauras' boats.

The other towns' drafts place theirs. Behind the stalls nobody trades: a tile stays with its door.

## As built

* Script `tools/blender/models/town_props.py`, not `village.py`: 23 models on four shared 1024 textures (one per sheet). A sign has 500 to
  750 triangles, a stall 1600 to 2700, the river boat 3600. The village props have no normal map and no `.detail`, so these have none.
* The three loads are three models, `market_stall_cloth` (blue), `_food` (linen), `_wares` (red: pots and fish).
* A sign is a shape of its own, 1.2 m across, not one board with a picture per row: it must be read from over the square.
  Fourteen: mug, boot, loaf, horseshoe, pelt, star, flame, cross, anvil, keys, helm, sword, book, scales.
* Kernavė: the market house has the boot (it sells cloaks, boots, belts), Wendel the scales, Hartwig's drill hall the sword; the temple a flame, the
  church a cross. No sign: the bakery (nothing to buy there), Milena (a teacher), the pirtis, the guilds (their school's sign is on the front).
  The loaf, keys, helm and book wait for the other towns, as do the table, the scales, the woodpile and the river boat.
* `floats` in `decor.tsv`: the boat lies at the water's height, on dry land on the ground (`decorHeight`; `mapcheck` uses it too).

Measured on the AMD Radeon (renoir), 1920 x 1080, offscreen, old map against new, alternating, other lanes running, GPU ms a frame:
turning round on the square, median of five runs 13.7 / 13.3 (runs from 12.2 to 19.4: the difference is under the noise); walking the
Germanic street, two runs with the machine less busy 12.0 / 11.6 and 12.3. Counted: 13 more draw calls for the decor and 37 for the sun's shadows
on the square (604 and 886 before), 1 to 2.5 % more triangles.

## Play-test

* Kernavė's square by day: a market, room to walk, the frame rate as before or close to it.
* From the square, without the message line, find the inn, the smith and the charm seller by their signs.
* The pier by the pirtis: boats on the water, not in it and not over it.
